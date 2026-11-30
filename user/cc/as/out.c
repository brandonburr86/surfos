/*
SurfOS C toolchain: the assembler
----------------------
File: out.c     Date: 11/22/26
----------------------
What happens once the whole text is read: .set's names are settled, each section is laid out,
every field that waited gets its bytes or a relocation, and the object is written.

The layout. Every jump to a label starts short. A pass adds up what the insertions take (an
alignment's padding is exactly what its address then asks for) and looks for short jumps that do
not reach. Between a jump and its target the bytes can only become more, but for the padding of
alignments there, which may shrink to nothing as what stands before it grows. So a jump that is
out of reach by more than all the padding in between will never reach, and is made long at
once, with all its like. One that is out of reach by less may reach again once the jumps before
it have their sizes: of those, a pass makes long only the first, and lays out again. That
repeats until every short jump reaches. It finds GNU as's sizes for whatever has no alignment
between a jump and its target, and never longer ones in what GCC writes at -O2, where the two
differ in a few jumps (tests/host/as/oracle.py). Text built to need a pass a jump is cut short:
after AS_WORK_MAX steps every jump out of reach grows in each pass, and after AS_PASSES_MAX more
passes all that are still short do, which is right, if not the smallest.

Relocations follow GNU as for ELF on the i386, found by reading its objects: R_386_32 and
R_386_PC32 only, the addend in the field (SHT_REL). One against a local symbol names its
section's symbol and puts the symbol's address in the field, so local names need not be in the
object; in a section with the flag M a reference that has an addend keeps the symbol, since the
linker may move its string. One against a global symbol names it, also for a call inside its
own section, though a jump there is settled here. A symbol nothing defines is global.

The object: the ELF header, each section's bytes, .symtab (locals first), .strtab, the SHT_REL
sections, .shstrtab, the section headers. .text, .data and .bss are always there, the rest in
the order the text named them, a section's relocations right after it; .note.GNU-stack is a
section like any other (GNU ld warns of an object without it). Every size is added up in 64
bits and checked before a byte is written.
*/

#include <string.h>
#include "as.h"

static int is_global(const struct as_sym *s) {
    return s->bind == B_GLOBAL || s->bind == B_WEAK;
}

static const char *name_of(const struct as_sym *s) {
    return s->name ? s->name : "a label";
}

/* --- .set --------------------------------------------------------------------------------- */

/* A name set to another symbol plus a number takes that symbol's place; the chain may be long, never endless. */
static void settle(struct as *a) {
    struct as_sym *s, *cur;
    as_uval val;
    long i;
    int steps;

    for(i = 0; i < a->nsym && !a->stop; i++) {
        s = a->sym[i];
        if(!s->equ || s->late) continue;
        cur = s;
        val = 0;
        for(steps = 0; cur->equ && !cur->late && steps <= AS_DEPTH_MAX; steps++) {
            val += (as_uval)cur->e.val;
            cur = cur->e.add;
        }
        if(cur->equ && cur->late) {                     /* a number once the layout stands, as cur is: value() */
            s->late = 1;
            s->e.add = cur;
            s->e.sub = NULL;
            s->e.val = (as_val)val;
            continue;
        }
        s->equ = 0;
        s->sec = SEC_ABS;
        s->value = 0;
        if(cur->equ)
            as_err_at(a, s->file, s->line, "`%s' is set to itself, or through more than %d names", name_of(s),
                      AS_DEPTH_MAX);
        else if(cur->sec == SEC_UNDEF || cur->sec == SEC_COMMON)
            as_err_at(a, s->file, s->line, "`%s' is set to `%s', which has no place in this file", name_of(s),
                      name_of(cur));
        else {
            s->sec = cur->sec;
            s->off = cur->off;
            s->nins = cur->nins;
            s->value = (as_val)((as_uval)cur->value + val);
            if(s->type == STT_NOTYPE) s->type = cur->type;      /* what it names is still a function, an object */
            if(!s->has_size && cur->has_size) {
                s->has_size = 1;
                s->size = cur->size;
            }
        }
    }
}

/* e as a number, now that addresses stand: 0, or -1 when it is none */
static int constant(const struct as_expr *e, as_val *v) {
    struct as_sym *add = e->add, *sub = e->sub;
    as_uval val = (as_uval)e->val;

    if(add && add->sec == SEC_ABS && !add->equ) { val += (as_uval)add->value; add = NULL; }
    if(sub && sub->sec == SEC_ABS && !sub->equ) { val -= (as_uval)sub->value; sub = NULL; }
    if(add && sub && add->sec >= 0 && add->sec == sub->sec) {
        val += (as_uval)add->addr - (as_uval)sub->addr;
        add = sub = NULL;
    }
    if(add || sub) return -1;
    *v = (as_val)val;
    return 0;
}

/* A name set to a difference of labels, or to another such name and a number: its number, now that addresses
   stand. What it is made of may be such names too, set anywhere in the text; depth bounds the chain. */
static void value(struct as *a, struct as_sym *s, int depth) {
    as_val v = 0;

    if(!s->late) return;
    if(s->busy || depth > AS_DEPTH_MAX)
        as_err_at(a, s->file, s->line, "`%s' is set to itself, or through more than %d names", name_of(s), AS_DEPTH_MAX);
    else {
        s->busy = 1;
        if(s->e.add) value(a, s->e.add, depth + 1);
        if(s->e.sub) value(a, s->e.sub, depth + 1);
        s->busy = 0;
        if(!s->late) return;                            /* it is part of a circle, which was said and made 0 */
        if(constant(&s->e, &v)) {
            if(s->e.add && s->e.sub && s->e.add->sec >= 0 && s->e.sub->sec >= 0)
                as_err_at(a, s->file, s->line, "`%s' is set to a difference of labels that are not in one section",
                          name_of(s));
            else
                as_err_at(a, s->file, s->line, "`%s' is set to what is neither a number nor a place: a difference "
                          "needs two labels of one section", name_of(s));
            v = 0;
        }
    }
    s->late = s->equ = 0;
    s->sec = SEC_ABS;
    s->value = v;
}

/* --- the layout --------------------------------------------------------------------------- */

static int jump_local(const struct as_ins *ins, int si) {
    const struct as_sym *t = ins->to.add;

    return t && t->sec == si && t->bind != B_WEAK;
}

/* grow[] from the sizes as they stand; an alignment takes what its address asks for. pads[i]: the padding among
   insertions 0..i-1. 0, or when the section is too large the insertion that made it so, counted from 1. */
static long sums(struct as_sec *s, unsigned long *pads) {
    unsigned long g = 0, p = 0, addr, pad;
    struct as_ins *ins;
    long over = 0, i;

    for(i = 0; i < s->nins; i++) {
        ins = &s->ins[i];
        s->grow[i] = g;
        pads[i] = p;
        if(ins->kind == INS_ALIGN) {
            addr = ins->at + g;
            pad = (ins->align - (addr & (ins->align - 1))) & (ins->align - 1);
            if(ins->max && pad > ins->max) pad = 0;
            ins->size = pad;
            p += pad;
        }
        if(ins->size > AS_SEC_MAX - g || s->len > AS_SEC_MAX - g - ins->size) {
            if(!over) over = i + 1;
            g = AS_SEC_MAX - s->len;
        }
        else g += ins->size;
    }
    s->grow[s->nins] = g;
    pads[s->nins] = p;
    return over;
}

static void layout(struct as *a, int si) {
    struct as_sec *s = a->sec[si];
    struct as_ins *ins;
    const struct as_sym *t;
    unsigned long *pads;
    unsigned long work = 0;
    as_val d, slack;
    long i, held, over;
    int pass = 0, grew, careful = 1;

    s->grow = as_alloc(a, (size_t)(s->nins + 1) * sizeof(*s->grow));
    if(!s->grow) return;
    pads = as_alloc(a, (size_t)(s->nins + 1) * sizeof(*pads));
    if(!pads) return;
    for(;;) {
        over = sums(s, pads);
        grew = 0;
        held = -1;
        for(i = 0; i < s->nins && !over; i++) {
            ins = &s->ins[i];
            if(ins->kind != INS_JMP || ins->lng) continue;
            if(!jump_local(ins, si) || pass >= AS_PASSES_MAX) ins->lng = 1;
            else {
                t = ins->to.add;
                d = (as_val)((as_uval)t->off + s->grow[t->nins] + (as_uval)t->value + (as_uval)ins->to.val
                             - ins->at - s->grow[i] - 2);   /* unsigned: the text's numbers may wrap, never trap */
                if(d >= -128 && d <= 127) continue;
                /* the padding between the two: all that the way may still lose */
                slack = t->nins > i ? (as_val)(pads[t->nins] - pads[i + 1]) : (as_val)(pads[i] - pads[t->nins]);
                if(careful && (d > 0 ? d - slack <= 127 : d + slack >= -128)) {
                    if(held < 0) held = i;
                    continue;
                }
                ins->lng = 1;
            }
            ins->size = ins->cc < 0 ? 5 : 6;
            grew = 1;
        }
        if(!grew && held >= 0) {
            s->ins[held].lng = 1;
            s->ins[held].size = s->ins[held].cc < 0 ? 5 : 6;
            grew = 1;
        }
        if(!grew) break;
        work += (unsigned long)s->nins;
        if(careful && work > AS_WORK_MAX) careful = 0;
        if(!careful) pass++;
    }
    tc_free(pads);
    if(over) {                                          /* at the alignment or the jump that took it over */
        as_err_at(a, s->ins[over - 1].file, s->ins[over - 1].line, "section `%s' would pass %lu MB", s->name,
                  (AS_SEC_MAX >> 20) + 1);
        return;
    }
    s->total = s->len + s->grow[s->nins];
}

/* --- fields and jumps: bytes, or a relocation --------------------------------------------- */

/* A relocation at address P of s against sym (NULL: against nothing), addend the expression's number. The field
   gets what the linker adds the symbol's value to; back is taken off it (a PC-relative field counts from the end
   of its instruction). */
static void reloc(struct as *a, struct as_sec *s, unsigned long P, int type, struct as_sym *sym, as_val addend,
                  int back, unsigned char *field, int file, int line) {
    struct as_rel *r = as_grow(a, s->rel, &s->crel, s->nrel + 1, sizeof(*s->rel));
    struct as_sec *t;
    as_uval v = (as_uval)addend;

    if(!r) return;
    s->rel = r;
    r = &s->rel[s->nrel++];
    r->off = P;
    r->type = type;
    r->sym = NULL;
    r->sec = -1;
    if(sym && sym->sec >= 0 && !is_global(sym)) {
        t = a->sec[sym->sec];
        if((t->flags & SHF_MERGE) && addend != 0 && sym->name) {
            if(sym->past)                               /* the name is another symbol by now; GNU as refuses it too */
                as_err_at(a, file, line, "`%s' is set again further down: with an addend into a mergeable section "
                          "the relocation would have to name it", sym->name);
            r->sym = sym;
            sym->keep = 1;
        }
        else {
            r->sec = sym->sec;
            t->need_sym = 1;
            v += sym->addr;
        }
    }
    else if(sym) {
        r->sym = sym;
        sym->keep = 1;
    }
    as_le(field, (as_val)(v - (as_uval)back), 4);
}

static void fixup(struct as *a, int si, const struct as_fix *f, unsigned long P) {
    struct as_sec *s = a->sec[si];
    unsigned char *field = (unsigned char *)s->data.p + f->at;
    struct as_expr e = f->e;
    int pcrel = f->pcrel, end = f->end;
    char num[24];
    as_val v;

    if(e.add && e.add->sec == SEC_ABS) { e.val = (as_val)((as_uval)e.val + (as_uval)e.add->value); e.add = NULL; }
    if(e.sub && e.sub->sec == SEC_ABS) { e.val = (as_val)((as_uval)e.val - (as_uval)e.sub->value); e.sub = NULL; }
    if(e.sub) {
        if(e.sub->sec < 0) {
            as_err_at(a, f->file, f->line, "`%s' cannot be subtracted: it has no place in this file", name_of(e.sub));
            return;
        }
        if(e.add && e.add->sec == e.sub->sec) {
            e.val = (as_val)((as_uval)e.val + e.add->addr - e.sub->addr);
            e.add = e.sub = NULL;
        }
        else if(e.add && e.sub->sec == si && !pcrel) {  /* x - here: relative to this place */
            e.val = (as_val)((as_uval)e.val + P - e.sub->addr);
            e.sub = NULL;
            pcrel = 1;
            end = 0;
        }
        else {
            as_err_at(a, f->file, f->line, "a difference of two labels needs both in one section");
            return;
        }
    }
    if(!e.add && !pcrel) {
        if(!as_fits(e.val, f->size)) {
            as_fmt(num, e.val);
            if(!f->data) {
                as_err_at(a, f->file, f->line, "%s does not fit %d byte%s", num, f->size, f->size == 1 ? "" : "s");
                return;
            }
            as_warn_at(a, f->file, f->line, "%s does not fit %d byte%s: its high bits are dropped", num, f->size,
                       f->size == 1 ? "" : "s");
        }
        as_le(field, e.val, f->size);
        return;
    }
    if(pcrel && e.add && e.add->sec == si && (f->size == 1 || !is_global(e.add))) {
        v = (as_val)((as_uval)e.val + e.add->addr - P - (as_uval)end);
        if(f->size == 1 && (v < -128 || v > 127)) {
            as_fmt(num, v);
            as_err_at(a, f->file, f->line, "the label is %s bytes away, and this jump reaches -128 to 127", num);
            return;
        }
        as_le(field, v, f->size);
        return;
    }
    if(f->size != 4) {
        if(f->pcrel) as_err_at(a, f->file, f->line, "this jump has only a short form: its label must be in this section");
        else if(pcrel)
            as_err_at(a, f->file, f->line, "the distance to `%s', which is not in this section, takes 4 bytes, and "
                      "this field has %d", name_of(e.add), f->size);
        else as_err_at(a, f->file, f->line, "an address takes 4 bytes, and this field has %d", f->size);
        return;
    }
    reloc(a, s, P, pcrel ? R_386_PC32 : R_386_32, e.add, e.val, pcrel ? end : 0, field, f->file, f->line);
}

/* A jump's displacement, once the layout stands. at: the jump's address. */
static void jump(struct as *a, int si, struct as_ins *ins, unsigned long at) {
    struct as_sec *s = a->sec[si];
    struct as_expr e = ins->to;
    unsigned char b[4];
    unsigned long P;

    if(!ins->lng) {
        ins->disp = (unsigned long)(((as_uval)e.val + e.add->addr - at - 2) & 0xff);
        return;
    }
    if(e.add && e.add->sec == SEC_ABS) { e.val = (as_val)((as_uval)e.val + (as_uval)e.add->value); e.add = NULL; }
    P = at + (ins->cc < 0 ? 1 : 2);
    if(jump_local(ins, si)) {
        ins->disp = (unsigned long)(((as_uval)e.val + e.add->addr - P - 4) & 0xfffffffful);
        return;
    }
    reloc(a, s, P, R_386_PC32, e.add, e.val, 4, b, ins->file, ins->line);
    ins->disp = tc_get32(b);
    ins->rel = 1;
}

/* Every field and jump of section si, in the order of their addresses, so that relocations come out sorted. */
static void resolve(struct as *a, int si) {
    struct as_sec *s = a->sec[si];
    unsigned long fa, ja;
    long i = 0, j = 0;

    while((i < s->nfix || j < s->nins) && !a->stop) {
        fa = i < s->nfix ? s->fix[i].at + s->grow[s->fix[i].nins] : 0;
        ja = j < s->nins ? s->ins[j].at + s->grow[j] : 0;
        if(j < s->nins && (i >= s->nfix || ja <= fa)) {
            if(s->ins[j].kind == INS_JMP) jump(a, si, &s->ins[j], ja);
            j++;
        }
        else {
            fixup(a, si, &s->fix[i], fa);
            i++;
        }
    }
}

/* --- the symbol table --------------------------------------------------------------------- */

static int in_table(const struct as_sym *s) {
    if(!s->name || s->past) return 0;
    if(is_global(s) || s->sec == SEC_COMMON) return 1;
    if(s->sec == SEC_UNDEF) return s->used;
    return !s->temp || s->keep;
}

static int is_local(const struct as_sym *s) {
    if(is_global(s)) return 0;
    return s->sec != SEC_UNDEF && s->sec != SEC_COMMON;
}

static void put_sym(struct as *a, unsigned long name, unsigned long value, unsigned long size, int info, int other,
                    unsigned shndx) {
    tc_buf_put32(&a->symtab, name);
    tc_buf_put32(&a->symtab, value);
    tc_buf_put32(&a->symtab, size);
    tc_buf_putc(&a->symtab, info);
    tc_buf_putc(&a->symtab, other);
    tc_buf_put16(&a->symtab, shndx);
}

static unsigned long put_name(struct tc_buf *b, const char *name) {
    unsigned long at = (unsigned long)b->len;

    tc_buf_put(b, name, strlen(name) + 1);
    return at;
}

static void one_symbol(struct as *a, struct as_sym *s) {
    unsigned long value = 0, size = 0;
    unsigned shndx = 0;
    as_val v;
    int bind;

    if(s->has_size) {
        if(constant(&s->size, &v)) as_err_at(a, s->file, s->line, "the size of `%s' is not a number", s->name);
        else size = (unsigned long)((as_uval)v & 0xfffffffful);
    }
    if(s->sec >= 0) {
        value = s->addr;
        shndx = (unsigned)a->sec[s->sec]->shndx;
    }
    else if(s->sec == SEC_ABS) {
        value = (unsigned long)((as_uval)s->value & 0xfffffffful);
        shndx = SHN_ABS;
    }
    else if(s->sec == SEC_COMMON) {
        value = (unsigned long)((as_uval)s->value & 0xfffffffful);
        shndx = SHN_COMMON;
    }
    bind = s->bind == B_WEAK ? STB_WEAK : is_local(s) ? STB_LOCAL : STB_GLOBAL;
    put_sym(a, put_name(&a->strtab, s->name), value, size, (bind << 4) | s->type, s->vis, shndx);
}

/* Numbers for the symbols, and the table itself: the first .file's symbol, the sections' symbols, the local
   symbols and then the others, each kind in the order the text first named them, a later .file's symbol among
   the locals where it stood. That is GNU as's order, but that GNU's section symbols stand among its locals. The
   first global's number comes back. */
static long symbols(struct as *a) {
    struct as_sym *s, *file = NULL;
    long n = 1, i, first;
    int pass, k;

    for(i = 0; i < a->nsym && !file; i++)
        if(a->sym[i]->isfile) file = a->sym[i];
    if(file) file->index = n++;
    for(k = 0; k < a->nsec; k++)
        if(a->sec[k]->need_sym) a->sec[k]->symidx = n++;
    for(pass = 0; pass < 2; pass++)
        for(i = 0; i < a->nsym; i++) {
            s = a->sym[i];
            if(s != file && in_table(s) && is_local(s) == !pass) s->index = n++;
        }
    if(n > AS_SYMS_MAX) { as_err(a, "more than %ld symbols", AS_SYMS_MAX); return 0; }     /* at the text's end */

    tc_buf_putc(&a->strtab, 0);
    put_sym(a, 0, 0, 0, 0, 0, 0);
    if(file) one_symbol(a, file);
    for(k = 0; k < a->nsec; k++)
        if(a->sec[k]->need_sym) put_sym(a, 0, 0, 0, (STB_LOCAL << 4) | STT_SECTION, 0, (unsigned)a->sec[k]->shndx);
    first = (long)(a->symtab.len / 16);
    for(pass = 0; pass < 2; pass++) {
        if(pass) first = (long)(a->symtab.len / 16);
        for(i = 0; i < a->nsym; i++) {
            s = a->sym[i];
            if(s != file && in_table(s) && is_local(s) == !pass) one_symbol(a, s);
        }
    }
    return first;
}

/* --- the object --------------------------------------------------------------------------- */

static const unsigned char nop1[] = { 0x90 };                                   /* nop */
static const unsigned char nop2[] = { 0x66, 0x90 };                             /* xchg %ax, %ax */
static const unsigned char nop3[] = { 0x8d, 0x76, 0x00 };                       /* lea 0(%esi), %esi */
static const unsigned char nop4[] = { 0x8d, 0x74, 0x26, 0x00 };                 /* the same with a SIB byte */
static const unsigned char nop6[] = { 0x8d, 0xb6, 0x00, 0x00, 0x00, 0x00 };     /* with a 32-bit displacement */
static const unsigned char nop7[] = { 0x8d, 0xb4, 0x26, 0x00, 0x00, 0x00, 0x00 };       /* and both */

/* n bytes that do nothing on an i486: instructions that leave every register and flag as it was, the longest
   first, and past 20 bytes a jump over the rest. GNU as pads code the same way. */
static void nops(struct tc_buf *out, unsigned long n) {
    if(n > 20) {
        if(n - 2 <= 127) {
            tc_buf_putc(out, 0xEB);
            tc_buf_putc(out, (int)(n - 2));
            n -= 2;
        }
        else {
            tc_buf_putc(out, 0xE9);
            tc_buf_put32(out, n - 5);
            n -= 5;
        }
    }
    for(; n >= 7; n -= 7) tc_buf_put(out, nop7, 7);
    switch(n) {
    case 6: tc_buf_put(out, nop6, 6); break;
    case 5: tc_buf_put(out, nop4, 4); tc_buf_put(out, nop1, 1); break;
    case 4: tc_buf_put(out, nop4, 4); break;
    case 3: tc_buf_put(out, nop3, 3); break;
    case 2: tc_buf_put(out, nop2, 2); break;
    case 1: tc_buf_put(out, nop1, 1); break;
    default: break;
    }
}

static void fill(struct tc_buf *out, unsigned long n, int byte) {
    unsigned char chunk[256];
    unsigned long k;

    if(!byte) { tc_buf_zero(out, n); return; }
    memset(chunk, byte, sizeof(chunk));
    for(; n && !out->failed; n -= k) {
        k = n < sizeof(chunk) ? n : sizeof(chunk);
        tc_buf_put(out, chunk, k);
    }
}

/* a section's bytes: the fixed ones, with each insertion where it stands */
static void contents(const struct as_sec *s, struct tc_buf *out) {
    const struct as_ins *ins;
    unsigned long pos = 0;
    long i;

    for(i = 0; i < s->nins && !out->failed; i++) {
        ins = &s->ins[i];
        if(ins->at > pos) tc_buf_put(out, s->data.p + pos, ins->at - pos);
        pos = ins->at;
        if(ins->kind == INS_JMP) {
            if(!ins->lng) {
                tc_buf_putc(out, ins->cc < 0 ? 0xEB : 0x70 + ins->cc);
                tc_buf_putc(out, (int)ins->disp);
            }
            else {
                if(ins->cc < 0) tc_buf_putc(out, 0xE9);
                else {
                    tc_buf_putc(out, 0x0F);
                    tc_buf_putc(out, 0x80 + ins->cc);
                }
                tc_buf_put32(out, ins->disp);
            }
        }
        else if(ins->kind == INS_ALIGN && (ins->fill < 0 || ins->fill == 0x90) && (s->flags & SHF_EXECINSTR))
            nops(out, ins->size);                       /* a fill of 0x90 asks for no-ops too, as in GNU as */
        else fill(out, ins->size, ins->fill < 0 ? 0 : ins->fill);
    }
    if(s->len > pos) tc_buf_put(out, s->data.p + pos, s->len - pos);
}

static void header(struct tc_buf *out, unsigned long name, unsigned long type, unsigned long flags, as_uval off,
                   unsigned long size, unsigned long link, unsigned long info, unsigned long align,
                   unsigned long entsize) {
    tc_buf_put32(out, name);
    tc_buf_put32(out, type);
    tc_buf_put32(out, flags);
    tc_buf_put32(out, 0);
    tc_buf_put32(out, (unsigned long)off);
    tc_buf_put32(out, size);
    tc_buf_put32(out, link);
    tc_buf_put32(out, info);
    tc_buf_put32(out, align);
    tc_buf_put32(out, entsize);
}

static as_uval up(as_uval v, unsigned long align) {
    return (v + align - 1) & ~(as_uval)(align - 1);
}

static void pad_to(struct tc_buf *out, size_t base, as_uval off) {
    if(base + (size_t)off > out->len) tc_buf_zero(out, base + (size_t)off - out->len);
}

static void write_object(struct as *a, struct tc_buf *out, long first_global) {
    static const unsigned char ident[16] = { 0x7f, 'E', 'L', 'F', 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    size_t base = out->len;
    as_uval off = 52, symoff, stroff, shstroff, shoff;
    unsigned long symname, strname, shstrname;
    struct as_sec *s;
    int shnum = 1, symndx, strndx, shstrndx, k;
    long i;

    tc_buf_putc(&a->shstr, 0);
    for(k = 0; k < a->nsec; k++) {                      /* the section names, and where each part will be */
        s = a->sec[k];
        if(!s->shndx) continue;
        shnum++;
        s->shname = put_name(&a->shstr, s->name);
        if(s->type != SHT_NOBITS) {
            off = up(off, s->align < 16 ? s->align : 16);
            s->fileoff = (unsigned long)off;
            off += s->total;
        }
        else s->fileoff = (unsigned long)off;
        if(s->relshndx) {
            shnum++;
            s->relname = (unsigned long)a->shstr.len;
            tc_buf_put(&a->shstr, ".rel", 4);
            put_name(&a->shstr, s->name);
        }
    }
    symndx = shnum++;
    strndx = shnum++;
    shstrndx = shnum++;
    symname = put_name(&a->shstr, ".symtab");
    strname = put_name(&a->shstr, ".strtab");
    shstrname = put_name(&a->shstr, ".shstrtab");
    if(a->symtab.failed || a->strtab.failed || a->shstr.failed) { as_nomem(a); return; }
    symoff = off = up(off, 4);
    off += a->symtab.len;
    stroff = off;
    off += a->strtab.len;
    for(k = 0; k < a->nsec; k++) {
        s = a->sec[k];
        if(!s->relshndx) continue;
        off = up(off, 4);
        s->reloff = (unsigned long)off;
        off += (as_uval)s->nrel * 8;
    }
    shstroff = off;
    off += a->shstr.len;
    shoff = off = up(off, 4);
    off += (as_uval)shnum * 40;
    if(off > TC_BUF_MAX - 1 || base > TC_BUF_MAX - (size_t)off) {
        as_err(a, "the object would pass %lu MB", (unsigned long)(TC_BUF_MAX >> 20));     /* at the text's end */
        return;
    }

    tc_buf_put(out, ident, 16);
    tc_buf_put16(out, 1);                               /* ET_REL */
    tc_buf_put16(out, 3);                               /* EM_386 */
    tc_buf_put32(out, 1);                               /* EV_CURRENT */
    tc_buf_put32(out, 0);                               /* no entry */
    tc_buf_put32(out, 0);                               /* no program headers */
    tc_buf_put32(out, (unsigned long)shoff);
    tc_buf_put32(out, 0);                               /* flags */
    tc_buf_put16(out, 52);
    tc_buf_put16(out, 0);
    tc_buf_put16(out, 0);
    tc_buf_put16(out, 40);
    tc_buf_put16(out, (unsigned)shnum);
    tc_buf_put16(out, (unsigned)shstrndx);

    for(k = 0; k < a->nsec && !out->failed; k++) {
        s = a->sec[k];
        if(!s->shndx || s->type == SHT_NOBITS) continue;
        pad_to(out, base, s->fileoff);
        contents(s, out);
    }
    pad_to(out, base, symoff);
    tc_buf_put(out, a->symtab.p, a->symtab.len);
    tc_buf_put(out, a->strtab.p, a->strtab.len);
    for(k = 0; k < a->nsec && !out->failed; k++) {
        s = a->sec[k];
        if(!s->relshndx) continue;
        pad_to(out, base, s->reloff);
        for(i = 0; i < s->nrel; i++) {
            const struct as_rel *r = &s->rel[i];
            long sym = r->sym ? r->sym->index : r->sec >= 0 ? a->sec[r->sec]->symidx : 0;

            tc_buf_put32(out, r->off);
            tc_buf_put32(out, ((unsigned long)sym << 8) | (unsigned long)r->type);
        }
    }
    pad_to(out, base, shstroff);
    tc_buf_put(out, a->shstr.p, a->shstr.len);
    pad_to(out, base, shoff);

    header(out, 0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0);
    for(k = 0; k < a->nsec; k++) {
        s = a->sec[k];
        if(!s->shndx) continue;
        header(out, s->shname, s->type, s->flags, s->fileoff, s->total, 0, 0, s->align, s->entsize);
        if(s->relshndx)
            header(out, s->relname, SHT_REL, SHF_INFO_LINK, s->reloff, (unsigned long)s->nrel * 8,
                   (unsigned long)symndx, (unsigned long)s->shndx, 4, 8);
    }
    header(out, symname, SHT_SYMTAB, 0, symoff, (unsigned long)a->symtab.len, (unsigned long)strndx,
           (unsigned long)first_global, 4, 16);
    header(out, strname, SHT_STRTAB, 0, stroff, (unsigned long)a->strtab.len, 0, 0, 1, 0);
    header(out, shstrname, SHT_STRTAB, 0, shstroff, (unsigned long)a->shstr.len, 0, 0, 1, 0);
    if(out->failed) as_nomem(a);
}

void as_finish(struct as *a, struct tc_buf *out) {
    struct as_sym *s;
    char num[24];
    long i, first;
    int errors = a->d->errors, k, n;

    for(k = 0; k < a->nnum; k++)
        if(a->num[k].next) {
            as_fmt(num, a->num[k].n);
            as_err_at(a, a->num[k].file, a->num[k].line, "`%sf' is used, and no `%s:' comes after it", num, num);
        }
    settle(a);
    for(i = 0; i < a->nsym && !a->stop; i++) {
        s = a->sym[i];
        if(s->sec != SEC_UNDEF || s->late || !s->used || !s->name) continue;
        if(s->temp) as_err_at(a, s->file, s->line, "the local label `%s' is used and never defined", s->name);
        else if(s->bind == B_LOCAL) as_err_at(a, s->file, s->line, "`%s' is .local and never defined", s->name);
    }
    if(a->stop || a->d->errors != errors) return;

    for(k = 0; k < a->nsec && !a->stop; k++) layout(a, k);
    if(a->stop || a->d->errors != errors) return;
    for(i = 0; i < a->nsym; i++) {
        s = a->sym[i];
        if(s->sec >= 0)
            s->addr = (unsigned long)(((as_uval)s->off + a->sec[s->sec]->grow[s->nins] + (as_uval)s->value) &
                                      0xfffffffful);
    }
    for(i = 0; i < a->nsym && !a->stop; i++) value(a, a->sym[i], 0);   /* a difference of labels is a number now */
    for(k = 0; k < a->nsec && !a->stop; k++) resolve(a, k);
    if(a->stop || a->d->errors != errors) return;

    n = 1;
    for(k = 0; k < a->nsec; k++) {
        a->sec[k]->shndx = n++;
        if(a->sec[k]->nrel) a->sec[k]->relshndx = n++;
    }
    first = symbols(a);
    if(a->stop || a->d->errors != errors) return;
    write_object(a, out, first);
}
