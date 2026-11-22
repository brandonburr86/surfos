/*
SurfOS C toolchain: the linker: the layout, the program's bytes, the map
----------------------
File: output.c  Date: 11/22/26
----------------------
ld_layout() gives every kept section its address, in the order ldint.h describes, and
ld_write() makes the file:

    the ELF header and the program headers
    the sections that have bytes, each at a place in the file that is its address modulo a page,
        so that a system which maps a program's pages from its file can (SurfOS reads them)
    .symtab and .strtab (unless -s), .shstrtab, the section headers

A program header covers the sections that follow each other with the same rights (.data and
.bss are one), and sections that share a page, with the rights of both: kernel/process.c maps
whole pages, so no page may belong to two headers that disagree about its bytes.

Between two sections of code the gap is filled as GNU's ld fills it, with the two-byte no-op
66 90 and a last 90 for an odd byte, and elsewhere with zeroes, so the bytes are GNU's.

The relocations are applied to the bytes in the output, each read again as link.c's walk
checked it: the value at the place is the addend (the System V ABI's "rel" relocations),
R_386_32 becomes symbol + addend and R_386_PC32 symbol + addend - place, in 32 bits that wrap.

The symbol table has the objects' local symbols under the name of each object's source file, as
the objects have them, then the shared ones in the order they were first met. Nothing depends
on an address in memory or on the host: the same inputs give the same file everywhere.
*/

#include <string.h>
#include "ldint.h"

static u32 align_up(u32 x, u32 a) {                     /* x is below LD_ADDR_TOP and a at most 1 MB: no wrap */
    return (x + a - 1) & ~(a - 1) & U32_MAX;
}

/* cur goes on by size bytes: 0, or 1 when the program would pass its top (said) */
static int advance(struct ld *l, u32 *cur, u32 size) {
    if(*cur > l->top || size > l->top - *cur) {
        ld_error(l, NULL, "the program is too large: it would pass 0x%lx%s", l->top,
                 l->top == LD_USER_TOP ? ", where SurfOS keeps a program's stack" : "");
        return 1;
    }
    *cur += size;
    return 0;
}

/* the output sections in the order of their addresses: each of user.ld's, then the others of its kind */
static int order_sections(struct ld *l) {
    int kind, i, n = 0;

    l->order = ld_array(l, (size_t)l->nosec, sizeof(*l->order));
    if(!l->order) return 2;
    for(kind = CL_CODE; kind <= CL_BSS; kind++) {
        l->order[n++] = kind;                           /* OS_TEXT .. OS_BSS have their kinds' numbers */
        for(i = OS_SCRIPT; i < l->nosec; i++) if(l->osec[i].kind == kind) l->order[n++] = i;
    }
    return 0;
}

/* one input section after another of a list: 0, or 1 when the program is too large */
static int lay_list(struct ld *l, struct ld_isec *is, u32 *cur) {
    struct elf_sec s;

    for(; is; is = is->next) {
        if(!is->keep) continue;
        elf_sec(&is->obj->v, is->ndx, &s);
        *cur = align_up(*cur, s.align);
        is->addr = *cur;
        if(advance(l, cur, s.size)) return 1;
    }
    return 0;
}

static void look_at_list(struct ld_osec *o, struct ld_isec *is) {
    struct elf_sec s;

    for(; is; is = is->next) {
        if(!is->keep) continue;
        elf_sec(&is->obj->v, is->ndx, &s);
        if(s.align > o->align) o->align = s.align;
        o->flags |= s.flags & (SHF_WRITE | SHF_ALLOC | SHF_EXECINSTR);
        if(s.type != SHT_NOBITS) o->nobits = 0;
    }
}

int ld_layout(struct ld *l) {
    struct ld_sym *g;
    u32 dot = l->base, last_end = l->base, start, cur;
    unsigned shndx = 1;
    int k, idx;

    if(order_sections(l)) return 2;
    for(k = 0; k < l->nosec; k++) {
        struct ld_osec *o;

        idx = l->order[k];
        o = &l->osec[idx];
        o->align = 1;
        o->nobits = 1;
        o->flags = 0;
        look_at_list(o, o->head);
        look_at_list(o, o->head2);
        if(idx == OS_BSS) {
            for(g = l->first_sym; g; g = g->later) {
                if(g->state != SY_COMMON) continue;
                if(g->align > o->align) o->align = g->align;
                o->flags |= SHF_WRITE | SHF_ALLOC;
            }
        }
        /* user.ld gives its four sections their starts (ALIGN(4096), and ALIGN(4) for .bss) from where the script
           has come to, and what is in them is aligned inside. A section of another name starts where the last
           section that has anything ended, as aligned as its most aligned part. */
        if(idx == OS_BSS) start = align_up(dot, 4);
        else if(idx < OS_SCRIPT) start = align_up(dot, LD_PAGE);
        else start = align_up(last_end, o->align);
        cur = start;
        if(idx == OS_BSS) {
            for(g = l->first_sym; g; g = g->later) {
                if(g->state != SY_COMMON) continue;
                cur = align_up(cur, g->align);
                g->addr = cur;
                if(advance(l, &cur, g->size)) return 1;
            }
        }
        if(lay_list(l, o->head, &cur) || lay_list(l, o->head2, &cur)) return 1;
        o->addr = start;
        o->size = cur - start;
        o->shndx = 0;
        if(o->size) {
            o->shndx = shndx++;
            dot = last_end = cur;
        }
        /* An empty section is left out. One of the script's still moves the place the script has come to, to
           where it would have started: GNU's ld places the next of the script's sections from there, and a
           section of another name from the end of the last one that has anything (found by trying it: the
           fixtures "commons" and "orphans" hold both). */
        else if(idx < OS_SCRIPT) dot = start;
        if(idx == OS_TEXT) l->end_text = dot;
        if(idx == OS_DATA) l->end_data = dot;
        if(idx == OS_BSS) l->start_bss = start;
    }
    l->end_all = dot;
    if(shndx == 1) {
        ld_error(l, NULL, "the program is empty: nothing the entry reaches has any bytes");
        return 1;
    }
    for(g = l->first_sym; g; g = g->later) {
        if(g->state != SY_SCRIPT) continue;
        if(strstr(g->name, "etext")) g->addr = l->end_text;
        else if(strstr(g->name, "edata")) g->addr = l->end_data;
        else if(strstr(g->name, "bss_start")) g->addr = l->start_bss;
        else g->addr = l->end_all;
    }
    return 0;
}

/* --- the file ----------------------------------------------------------------------------- */

struct seg {
    u32 addr, offset, filesz, memsz, flags;
};

static u32 rights(const struct ld_osec *o) {
    return PF_R | (o->flags & SHF_WRITE ? PF_W : 0) | (o->flags & SHF_EXECINSTR ? PF_X : 0);
}

/* zeroes, or in code GNU's fill, until the file is at offset to (never backwards) */
static void pad_to(struct tc_buf *out, u32 *pos, u32 to, int code) {
    u32 n;

    if(to <= *pos) return;
    n = to - *pos;
    if(code) {
        for(; n >= 2; n -= 2) tc_buf_put(out, "\x66\x90", 2);
        if(n) tc_buf_putc(out, 0x90);
    }
    else tc_buf_zero(out, n);
    *pos = to;
}

static void write_list(struct ld *l, const struct ld_osec *o, struct ld_isec *is, u32 *pos) {
    struct elf_sec s;

    for(; is; is = is->next) {
        if(!is->keep) continue;
        elf_sec(&is->obj->v, is->ndx, &s);
        pad_to(l->out, pos, o->offset + (is->addr - o->addr), (o->flags & SHF_EXECINSTR) != 0);
        if(s.type == SHT_NOBITS) tc_buf_zero(l->out, s.size);
        else tc_buf_put(l->out, is->obj->v.data + s.offset, s.size);
        *pos += s.size;
    }
}

static u32 symbol_address(const struct ld_sym *g) {
    switch(g->state) {
    case SY_DEF:    return (g->obj->sec[g->sec].addr + g->value) & U32_MAX;
    case SY_ABS:    return g->value;
    case SY_UNDEF:  return 0;
    default:        return g->addr;
    }
}

static u32 target_address(const struct ld_target *t) {
    if(t->kind == T_SEC) return (t->sec->addr + t->value) & U32_MAX;
    if(t->kind == T_SYM) return t->sym->addr;
    return t->value;
}

/* every kept section's relocations, onto its bytes in the output (image is where the file starts) */
static void relocate(struct ld *l, unsigned char *image) {
    struct ld_obj *o;
    struct ld_target t;
    struct elf_sec rs, sec;
    unsigned i, r;
    u32 k, n;

    for(o = l->objs; o; o = o->next) {
        for(i = 1; i < o->v.shnum; i++) {
            struct ld_isec *is = &o->sec[i];
            const struct ld_osec *os;
            unsigned char *bytes;

            if(!is->keep || !is->rel) continue;
            os = &l->osec[is->out];
            elf_sec(&o->v, i, &sec);
            if(os->nobits || sec.type == SHT_NOBITS) continue;
            bytes = image + os->offset + (is->addr - os->addr);
            for(r = is->rel; r; r = o->sec[r].rel) {
                elf_sec(&o->v, r, &rs);
                n = rs.size / REL_SIZE;
                for(k = 0; k < n; k++) {
                    const unsigned char *p = o->v.data + rs.offset + k * REL_SIZE;
                    u32 off = tc_get32(p), info = tc_get32(p + 4), type = info & 0xff, value;

                    /* link.c's walk refused what does not pass here; a write is never taken on trust */
                    if(type == R_386_NONE || !span_ok(off, 4, sec.size) || (info >> 8) >= o->v.nsym) continue;
                    ld_resolve(l, o, is, off, info >> 8, &t, 0);
                    value = target_address(&t) + tc_get32(bytes + off);
                    if(type != R_386_32) value -= (is->addr + off) & U32_MAX;
                    tc_set32(bytes + off, value & U32_MAX);
                }
            }
        }
    }
}

static void put_sym(struct tc_buf *syms, struct tc_buf *strs, const char *name, u32 value, u32 size, unsigned info,
                    unsigned shndx) {
    unsigned char e[SYM_SIZE];

    tc_set32(e, name[0] ? (u32)strs->len : 0);
    tc_set32(e + 4, value);
    tc_set32(e + 8, size);
    e[12] = (unsigned char)info;
    e[13] = 0;
    tc_set16(e + 14, shndx);
    tc_buf_put(syms, e, SYM_SIZE);
    if(name[0]) tc_buf_put(strs, name, strlen(name) + 1);
}

static unsigned out_shndx(struct ld *l, const struct ld_isec *is) {
    unsigned n = l->osec[is->out].shndx;

    return n ? n : SHN_ABS;                             /* its section was empty and is not in the file */
}

/* the symbol table into syms and strs; the number of local symbols, the null one among them, is returned */
static u32 make_symtab(struct ld *l, struct tc_buf *syms, struct tc_buf *strs) {
    struct ld_obj *o;
    struct ld_sym *g;
    struct elf_sym s;
    u32 i, locals = 1;
    unsigned k;

    tc_buf_zero(syms, SYM_SIZE);
    tc_buf_putc(strs, 0);
    for(o = l->objs; o; o = o->next) {
        int kept = 0;

        for(k = 1; k < o->v.shnum && !kept; k++) kept = o->sec[k].keep;
        if(!kept) continue;
        for(i = 1; i < o->v.nsym; i++) {
            elf_sym(&o->v, i, &s);
            if(s.bind != STB_LOCAL || s.type == STT_SECTION || !s.name[0]) continue;
            if(s.type == STT_FILE || s.shndx == SHN_ABS)
                put_sym(syms, strs, s.name, s.type == STT_FILE ? 0 : s.value, 0, s.type, SHN_ABS);
            else if(s.shndx != SHN_UNDEF && s.shndx != SHN_COMMON && o->sec[s.shndx].keep)
                put_sym(syms, strs, s.name, (o->sec[s.shndx].addr + s.value) & U32_MAX, s.size, s.type,
                        out_shndx(l, &o->sec[s.shndx]));
            else continue;
            locals++;
        }
    }
    for(g = l->first_sym; g; g = g->later) {
        unsigned bind = g->weak ? STB_WEAK : STB_GLOBAL, shndx = SHN_ABS;

        switch(g->state) {
        case SY_DEF:
            if(!g->obj->sec[g->sec].keep) continue;
            shndx = out_shndx(l, &g->obj->sec[g->sec]);
            break;
        case SY_COMMON:
            if(l->osec[OS_BSS].shndx) shndx = l->osec[OS_BSS].shndx;
            break;
        case SY_SCRIPT:                                 /* in the part it is an end of, as a script's symbol is */
            if(!g->used) continue;
            k = strstr(g->name, "etext") ? OS_TEXT : strstr(g->name, "edata") ? OS_DATA : OS_BSS;
            if(l->osec[k].shndx) shndx = l->osec[k].shndx;
            break;
        case SY_UNDEF:                                  /* a weak reference to nothing: it is 0, and names no place */
            continue;
        default:
            break;
        }
        put_sym(syms, strs, g->name, symbol_address(g), g->state == SY_SCRIPT ? 0 : g->size, (bind << 4) | g->type, shndx);
    }
    return locals;
}

static void put_shdr(struct tc_buf *out, u32 name, u32 type, u32 flags, u32 addr, u32 offset, u32 size, u32 link,
                     u32 info, u32 align, u32 entsize) {
    tc_buf_put32(out, name);
    tc_buf_put32(out, type);
    tc_buf_put32(out, flags);
    tc_buf_put32(out, addr);
    tc_buf_put32(out, offset);
    tc_buf_put32(out, size);
    tc_buf_put32(out, link);
    tc_buf_put32(out, info);
    tc_buf_put32(out, align);
    tc_buf_put32(out, entsize);
}

/* --- the map ------------------------------------------------------------------------------ */

static void map_list(struct tc_buf *m, struct ld_isec *is, int kept) {
    struct ld_obj *o;
    struct elf_sym s;
    struct elf_sec sec;
    u32 i;

    for(; is; is = is->next) {
        if(is->keep != kept) continue;
        o = is->obj;
        elf_sec(&o->v, is->ndx, &sec);
        if(!kept) {
            tc_buf_printf(m, " %-24s %10s 0x%-8lx %s\n", sec.name, "", sec.size, o->name);
            continue;
        }
        tc_buf_printf(m, " %-24s 0x%08lx 0x%-8lx %s\n", sec.name, is->addr, sec.size, o->name);
        for(i = 1; i < o->v.nsym; i++) {                /* the shared symbols it defines */
            if(!o->sym[i] || o->sym[i]->state != SY_DEF || o->sym[i]->obj != o) continue;
            elf_sym(&o->v, i, &s);
            if(s.shndx != is->ndx) continue;
            tc_buf_printf(m, " %-24s 0x%08lx            %s\n", "", (is->addr + s.value) & U32_MAX, s.name);
        }
    }
}

static void write_map(struct ld *l, struct tc_buf *m) {
    struct ld_sym *g;
    int k, dropped = 0;

    tc_buf_printf(m, "entry %s at 0x%08lx\n\n", l->entry, symbol_address(l->entry_sym));
    for(k = 0; k < l->nosec; k++) {
        const struct ld_osec *o = &l->osec[l->order[k]];

        if(!o->size) continue;
        tc_buf_printf(m, "%-25s 0x%08lx 0x%lx\n", o->name, o->addr, o->size);
        if(l->order[k] == OS_BSS) {
            for(g = l->first_sym; g; g = g->later)
                if(g->state == SY_COMMON)
                    tc_buf_printf(m, " %-24s 0x%08lx 0x%-8lx %s\n", "(common)", g->addr, g->size, g->name);
        }
        map_list(m, o->head, 1);
        map_list(m, o->head2, 1);
        tc_buf_putc(m, '\n');
    }
    for(g = l->first_sym; g; g = g->later) {
        if(g->state != SY_SCRIPT || !g->used) continue;
        tc_buf_printf(m, "%-25s 0x%08lx (defined by the linker)\n", g->name, g->addr);
    }
    for(k = 0; k < l->nosec; k++) {
        const struct ld_osec *o = &l->osec[l->order[k]];
        struct ld_isec *is;

        for(is = o->head; is && !dropped; is = is->next) dropped = !is->keep;
        for(is = o->head2; is && !dropped; is = is->next) dropped = !is->keep;
    }
    if(!dropped) return;
    tc_buf_puts(m, "\nsections nothing reaches, left out (--gc-sections)\n");
    for(k = 0; k < l->nosec; k++) {
        const struct ld_osec *o = &l->osec[l->order[k]];

        map_list(m, o->head, 0);
        map_list(m, o->head2, 0);
    }
}

int ld_write(struct ld *l) {
    struct tc_buf *out = l->out, syms, strs, names;
    struct seg *segs, *sg = NULL;
    int *segof;
    size_t start = out->len;
    u32 pos, shoff, symoff = 0, stroff = 0, namesoff, locals = 0;
    unsigned nsec = 1, shstrndx;
    int k, nseg = 0, emitted = 0;

    for(k = 0; k < l->nosec; k++) if(l->osec[k].shndx) emitted++;
    segs = ld_array(l, (size_t)emitted, sizeof(*segs));
    segof = ld_array(l, (size_t)l->nosec, sizeof(*segof));
    if(!segs || !segof) return 2;

    /* the program headers: sections that follow each other with the same rights, or that share a page */
    for(k = 0; k < l->nosec; k++) {
        const struct ld_osec *o = &l->osec[l->order[k]];
        u32 pf;

        if(!o->shndx) continue;
        pf = rights(o);
        if(!sg || (pf != sg->flags && ((sg->addr + sg->memsz - 1) & U32_MAX) / LD_PAGE != o->addr / LD_PAGE)) {
            sg = &segs[nseg++];
            sg->addr = o->addr;
            sg->flags = pf;
        }
        sg->flags |= pf;
        sg->memsz = o->addr + o->size - sg->addr;
        if(!o->nobits) sg->filesz = sg->memsz;
        segof[k] = nseg - 1;
    }
    /* each one's bytes at a place in the file that is its address modulo a page */
    pos = EH_SIZE + (u32)nseg * PH_SIZE;
    for(k = 0; k < nseg; k++) {
        segs[k].offset = pos + ((segs[k].addr - pos) & (LD_PAGE - 1));
        pos = segs[k].offset + segs[k].filesz;
    }
    for(k = 0; k < l->nosec; k++) {
        struct ld_osec *o = &l->osec[l->order[k]];

        if(o->shndx) o->offset = segs[segof[k]].offset + (o->addr - segs[segof[k]].addr);
    }

    /* the headers' room, then the sections' bytes */
    tc_buf_zero(out, EH_SIZE);
    for(k = 0; k < nseg; k++) {
        tc_buf_put32(out, PT_LOAD);
        tc_buf_put32(out, segs[k].offset);
        tc_buf_put32(out, segs[k].addr);
        tc_buf_put32(out, segs[k].addr);
        tc_buf_put32(out, segs[k].filesz);
        tc_buf_put32(out, segs[k].memsz);
        tc_buf_put32(out, segs[k].flags);
        tc_buf_put32(out, LD_PAGE);
    }
    pos = EH_SIZE + (u32)nseg * PH_SIZE;
    for(k = 0; k < l->nosec; k++) {
        const struct ld_osec *o = &l->osec[l->order[k]];

        if(!o->shndx) continue;
        sg = &segs[segof[k]];
        if(o->addr - sg->addr >= sg->filesz) continue;                  /* zeroes at a header's end: not in the file */
        pad_to(out, &pos, o->offset, 0);
        write_list(l, o, o->head, &pos);
        write_list(l, o, o->head2, &pos);
        pad_to(out, &pos, o->offset + o->size, 0);                      /* zeroes that bytes follow */
    }
    if(!out->failed) relocate(l, (unsigned char *)out->p + start);

    /* the symbols, the names, the section headers */
    tc_buf_init(&syms);
    tc_buf_init(&strs);
    tc_buf_init(&names);
    tc_buf_putc(&names, 0);
    if(!l->o->strip) {
        locals = make_symtab(l, &syms, &strs);
        pad_to(out, &pos, align_up(pos, 4), 0);
        symoff = pos;
        tc_buf_put(out, syms.p, syms.len);
        pos += (u32)syms.len;
        stroff = pos;
        tc_buf_put(out, strs.p, strs.len);
        pos += (u32)strs.len;
    }
    namesoff = pos;
    /* the names table is made as the headers are, so it is written after them in memory and before them in
       the file: the headers first into a buffer of their own */
    {
        struct tc_buf heads;

        tc_buf_init(&heads);
        tc_buf_zero(&heads, SH_SIZE);
        for(k = 0; k < l->nosec; k++) {
            const struct ld_osec *o = &l->osec[l->order[k]];

            if(!o->shndx) continue;
            put_shdr(&heads, (u32)names.len, o->nobits ? SHT_NOBITS : SHT_PROGBITS, o->flags, o->addr, o->offset,
                     o->size, 0, 0, o->align, 0);
            tc_buf_put(&names, o->name, strlen(o->name) + 1);
            nsec++;
        }
        if(!l->o->strip) {
            put_shdr(&heads, (u32)names.len, SHT_SYMTAB, 0, 0, symoff, (u32)syms.len, nsec + 1, locals, 4, SYM_SIZE);
            tc_buf_put(&names, ".symtab", 8);
            put_shdr(&heads, (u32)names.len, SHT_STRTAB, 0, 0, stroff, (u32)strs.len, 0, 0, 1, 0);
            tc_buf_put(&names, ".strtab", 8);
            nsec += 2;
        }
        shstrndx = nsec++;
        put_shdr(&heads, (u32)names.len, SHT_STRTAB, 0, 0, namesoff, (u32)names.len + 10, 0, 0, 1, 0);
        tc_buf_put(&names, ".shstrtab", 10);
        tc_buf_put(out, names.p, names.len);
        pos += (u32)names.len;
        pad_to(out, &pos, align_up(pos, 4), 0);
        shoff = pos;
        tc_buf_put(out, heads.p, heads.len);
        if(heads.failed) out->failed = 1;
        tc_buf_free(&heads);
    }
    if(syms.failed || strs.failed || names.failed) out->failed = 1;
    tc_buf_free(&syms);
    tc_buf_free(&strs);
    tc_buf_free(&names);

    if(!out->failed) {
        unsigned char *h = (unsigned char *)out->p + start;

        memcpy(h, "\177ELF\1\1\1", 7);
        tc_set16(h + 16, ET_EXEC);
        tc_set16(h + 18, EM_386);
        tc_set32(h + 20, 1);
        tc_set32(h + 24, symbol_address(l->entry_sym));
        tc_set32(h + 28, EH_SIZE);
        tc_set32(h + 32, shoff);
        tc_set16(h + 40, EH_SIZE);
        tc_set16(h + 42, PH_SIZE);
        tc_set16(h + 44, (unsigned)nseg);
        tc_set16(h + 46, SH_SIZE);
        tc_set16(h + 48, nsec);
        tc_set16(h + 50, shstrndx);
    }
    if(l->o->map) {
        write_map(l, l->o->map);
        if(l->o->map->failed) l->failed = 1;
    }
    return 0;
}
