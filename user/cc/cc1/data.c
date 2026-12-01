/*
SurfOS C toolchain: cc1's objects with static storage
----------------------
File: data.c    Date: 11/22/26
----------------------
An initialised object becomes directives: its bytes are first laid out in memory, with a list of
the places that hold an address (a symbol or a string's label, plus an offset), so that a later
initialiser of the same place replaces an earlier one and bit-fields share their unit; then the
image is written as .long, .byte, .ascii and .zero. An object whose image is all zeroes goes to
.bss, a const one to .rodata, the rest to .data. A tentative definition is a .comm.

What an initialiser of such an object may be is worked out by c1_static_value(): a number, or
the address of something static plus a constant.
*/

#include "cc1.h"

#define IMAGE_MAX (256 << 20)    /* bytes of an object that its initialiser reaches: more than SurfOS gives a program */

struct reloc {
    struct reloc *next;
    int off;
    const char *label;
    int lab;
    i64 add;
};

struct image {
    unsigned char *p;
    int len;
    struct reloc *relocs;       /* by offset */
    struct reloc *last;         /* the one with the highest offset: initialisers mostly come in order */
    int high;                   /* everything below it may have been written */
};

/* --- constants ---------------------------------------------------------------------------- */

static int static_addr(struct cc *c, struct node *n, struct sval *v) {
    switch(n->op) {
    case N_VAR:
        if(!n->sym->label) return 0;            /* in the frame: its address is not known until run time */
        v->label = n->sym->label;
        v->lab = 0;
        v->i = 0;
        v->is_fp = 0;
        return 1;
    case N_STR:
        v->label = NULL;
        v->lab = c1_string_label(c, n->s);
        v->i = 0;
        v->is_fp = 0;
        return 1;
    case N_DEREF:
        return c1_static_value(c, n->a, v);
    case N_MEMBER:
        if(!static_addr(c, n->a, v)) return 0;
        v->i += n->i;
        return 1;
    default:
        return 0;
    }
}

/* Whether a static value is other than zero: the address of something static always is. */
static int static_truth(const struct sval *v) {
    if(v->label || v->lab) return 1;
    return v->is_fp ? v->f.kind != FP_ZERO : v->i != 0;
}

/* As deep as e is high, which expr.c bounds. */
int c1_static_value(struct cc *c, struct node *e, struct sval *v) {
    struct type *to, *from;
    struct sval r;
    struct fpv f;
    i64 n;

    v->label = NULL;
    v->lab = 0;
    v->i = 0;
    v->is_fp = 0;
    switch(e->op) {
    case N_ICON:
        v->i = e->i;
        return 1;
    case N_FCON:
        v->is_fp = 1;
        v->f = *e->f;
        return 1;
    case N_ADDR:
        return static_addr(c, e->a, v);
    case N_CAST:
        if(!c1_static_value(c, e->a, v)) return 0;
        to = e->ty;
        from = e->a->ty;
        if(v->label || v->lab) {
            if(to->kind == TY_BOOL) {           /* the address of an object is not a null pointer */
                v->label = NULL;
                v->lab = 0;
                v->i = 1;
                return 1;
            }
            return to->kind == TY_PTR || (c1_is_int(to) && c1_size(to) == 4);
        }
        if(c1_is_fp(to)) {
            /* in the x87's precision, as at run time; a cast that was written rounds to its type */
            if(!v->is_fp) c1_fp_from_int(&v->f, v->i, c1_is_unsigned(from), c1_prec(to));
            else if(e->explicit_cast) {
                f = v->f;
                c1_fp_round(&v->f, &f, c1_prec(to));
            }
            v->is_fp = 1;
            return 1;
        }
        if(!c1_is_int(to) && to->kind != TY_PTR) return 0;
        if(v->is_fp) {
            v->i = to->kind == TY_BOOL ? v->f.kind != FP_ZERO : c1_fp_to_int(&v->f, to->kind == TY_ULLONG);
            v->is_fp = 0;
        }
        else v->i = c1_int_to_int(from, to, v->i);
        v->i = c1_wrap(to, v->i);
        return 1;
    case N_ADD: case N_SUB:
        if(!c1_static_value(c, e->a, v) || !c1_static_value(c, e->b, &r) || v->is_fp || r.is_fp) return 0;
        if(r.label || r.lab) {
            if(e->op == N_SUB) {
                /* two places in one object: their distance is a number */
                if(v->label != r.label || v->lab != r.lab) return 0;
                v->label = NULL;
                v->lab = 0;
                v->i = c1_wrap(e->ty, v->i - r.i);
                return 1;
            }
            if(v->label || v->lab) return 0;
            r.i += v->i;
            *v = r;
            return 1;
        }
        v->i = e->op == N_ADD ? v->i + r.i : v->i - r.i;
        if(!v->label && !v->lab) v->i = c1_wrap(e->ty, v->i);
        return 1;
    case N_MUL: case N_DIV: case N_MOD: case N_AND: case N_OR: case N_XOR: case N_SHL: case N_SHR:
    case N_LT: case N_LE: case N_GT: case N_GE:
        /* numbers that expr.c could not fold because one came out of two addresses */
        if(!c1_static_value(c, e->a, v) || !c1_static_value(c, e->b, &r)) return 0;
        if(v->label || v->lab || r.label || r.lab || v->is_fp || r.is_fp || !c1_is_int(e->a->ty)) return 0;
        if(!c1_fold_int(e->a->ty, e->op, v->i, r.i, &n)) return 0;
        v->i = c1_wrap(e->ty, n);
        return 1;
    case N_EQ: case N_NE:
        if(!c1_static_value(c, e->a, v) || !c1_static_value(c, e->b, &r) || v->is_fp || r.is_fp) return 0;
        if(v->label || v->lab || r.label || r.lab) {
            if(v->label == r.label && v->lab == r.lab) n = v->i == r.i;         /* in one object */
            else if(!(v->label || v->lab) && !v->i) n = 0;                      /* an address against a null pointer */
            else if(!(r.label || r.lab) && !r.i) n = 0;
            else return 0;
        }
        else n = v->i == r.i;
        v->label = NULL;
        v->lab = 0;
        v->i = e->op == N_EQ ? n : !n;
        return 1;
    case N_LNOT:
        if(!c1_static_value(c, e->a, v)) return 0;
        n = !static_truth(v);
        v->label = NULL;
        v->lab = 0;
        v->is_fp = 0;
        v->i = n;
        return 1;
    case N_LAND: case N_LOR:
        if(!c1_static_value(c, e->a, v) || !c1_static_value(c, e->b, &r)) return 0;
        n = e->op == N_LAND ? static_truth(v) && static_truth(&r) : static_truth(v) || static_truth(&r);
        v->label = NULL;
        v->lab = 0;
        v->is_fp = 0;
        v->i = n;
        return 1;
    case N_COND:
        if(!c1_static_value(c, e->c, v)) return 0;
        return c1_static_value(c, static_truth(v) ? e->a : e->b, v);
    default:
        return 0;
    }
}

/* --- the image ---------------------------------------------------------------------------- */

/* An initialiser that comes again for bytes already written replaces what was there. */
static void drop_relocs(struct image *im, int off, int n) {
    struct reloc **p = &im->relocs, *prev = NULL;

    while(*p && (*p)->off < off + n) {
        if((*p)->off + 4 > off) {
            if(*p == im->last) im->last = prev;
            *p = (*p)->next;
        }
        else {
            prev = *p;
            p = &(*p)->next;
        }
    }
}

static void put_le(struct image *im, int off, u64 v, int n) {
    int k;

    if(off < im->high) drop_relocs(im, off, n);
    for(k = 0; k < n && off + k < im->len; k++) im->p[off + k] = (unsigned char)((v >> (8 * k)) & 0xff);
    if(off + n > im->high) im->high = off + n;
}

static void add_reloc(struct cc *c, struct image *im, int off, const struct sval *v) {
    struct reloc *r = c1_talloc(c, sizeof(*r)), **p = &im->relocs;

    put_le(im, off, 0, 4);
    r->off = off;
    r->label = v->label;
    r->lab = v->lab;
    r->add = v->i;
    if(im->last && im->last->off < off) p = &im->last->next;
    else while(*p && (*p)->off < off) p = &(*p)->next;
    r->next = *p;
    *p = r;
    if(!r->next) im->last = r;
}

static int piece_size(struct init *i) {
    int size = c1_size(i->ty);

    if(i->bf) return i->bf->unit;
    if(i->e && i->e->op == N_STR && i->ty->kind == TY_ARRAY && i->e->s->len < size) return i->e->s->len;
    return size < 0 ? 0 : size;
}

static void fill_piece(struct cc *c, struct image *im, struct init *i) {
    struct type *t = i->ty;
    struct sval v;
    struct fpv f;
    u64 bits, unit;
    unsigned se;
    int n = piece_size(i), k;

    if(i->off < 0 || (i64)i->off + n > im->len) return;        /* refused where it was read */
    if(!i->e) {                                 /* a later initialiser takes this subobject over: zeroes again */
        if(i->off < im->high) drop_relocs(im, i->off, n);
        if(n) memset(im->p + i->off, 0, (size_t)n);
        return;
    }
    if(i->e->op == N_STR && t->kind == TY_ARRAY) {
        if(i->off < im->high) drop_relocs(im, i->off, n);
        if(n) memcpy(im->p + i->off, i->e->s->p, (size_t)n);
        if(i->off + n > im->high) im->high = i->off + n;
        return;
    }
    if(c1_is_agg(t) || !c1_static_value(c, i->e, &v)) {
        c1_error_at(c, i->e->line, "an initialiser that is not a constant, for an object that needs one");
        return;
    }
    if(i->bf) {
        if(v.label || v.lab || v.is_fp) {
            c1_error_at(c, i->e->line, "a bit-field's initialiser must be an integer constant");
            return;
        }
        unit = 0;
        for(k = 0; k < n; k++) unit |= (u64)im->p[i->off + k] << (8 * k);
        bits = i->bf->bits >= 32 ? 0xffffffffu : (((u64)1 << i->bf->bits) - 1);
        unit = (unit & ~(bits << i->bf->shift)) | (((u64)v.i & bits) << i->bf->shift);
        put_le(im, i->off, unit, n);
        return;
    }
    if(c1_is_fp(t)) {
        if(v.label || v.lab) {
            c1_error_at(c, i->e->line, "an address where a floating value is needed");
            return;
        }
        if(v.is_fp) c1_fp_round(&f, &v.f, c1_prec(t));
        else c1_fp_from_int(&f, v.i, 0, c1_prec(t));
        if(t->kind == TY_FLOAT) put_le(im, i->off, c1_fp_float_bits(&f), 4);
        else if(t->kind == TY_DOUBLE) put_le(im, i->off, c1_fp_double_bits(&f), 8);
        else {
            c1_fp_ldouble_bits(&f, &bits, &se);
            put_le(im, i->off, bits, 8);
            put_le(im, i->off + 8, se, 4);
        }
        return;
    }
    if(v.is_fp) {
        c1_error_at(c, i->e->line, "an initialiser that is not a constant, for an object that needs one");
        return;
    }
    if(v.label || v.lab) {
        if(n != 4) c1_error_at(c, i->e->line, "an address in an object too small to hold it");
        else add_reloc(c, im, i->off, &v);
        return;
    }
    put_le(im, i->off, (u64)v.i, n);
}

/* --- writing ------------------------------------------------------------------------------ */

/* len bytes as .ascii lines; what is not plain text as three octal digits */
void c1_emit_string(struct tc_buf *b, const char *p, int len) {
    int k = 0, col;

    while(k < len) {
        tc_buf_puts(b, "\t.ascii\t\"");
        for(col = 0; k < len && col < 64; k++) {
            unsigned ch = (unsigned char)p[k];

            if(ch == '"' || ch == '\\') {
                tc_buf_putc(b, '\\');
                tc_buf_putc(b, (int)ch);
                col += 2;
            }
            else if(ch >= 32 && ch < 127) {
                tc_buf_putc(b, (int)ch);
                col++;
            }
            else {
                tc_buf_putc(b, '\\');
                tc_buf_putc(b, (int)('0' + ((ch >> 6) & 7)));
                tc_buf_putc(b, (int)('0' + ((ch >> 3) & 7)));
                tc_buf_putc(b, (int)('0' + (ch & 7)));
                col += 4;
            }
        }
        tc_buf_puts(b, "\"\n");
    }
}

static int is_const(struct type *t) {
    int depth = 0;

    while(t->kind == TY_ARRAY && depth++ < MAX_NEST * 3) t = t->base;
    return (t->qual & Q_CONST) != 0;
}

static void header(struct cc *c, struct sym *s, const char *section, int size, int align) {
    tc_buf_printf(c->out, "\t%s\n", section);
    if(s->linkage == LINK_EXTERNAL) tc_buf_printf(c->out, "\t.globl\t%s\n", s->label);
    if(align > 1) tc_buf_printf(c->out, "\t.balign\t%d\n", align);
    if(s->label[0] != '.') tc_buf_printf(c->out, "\t.type\t%s,@object\n\t.size\t%s,%d\n", s->label, s->label, size);
    tc_buf_printf(c->out, "%s:\n", s->label);
}

static void flush_ro(struct cc *c) {
    if(c->ro.len && !c->ro.failed) {
        tc_buf_put(c->out, c->ro.p, c->ro.len);
        c->ro.len = 0;
    }
}

/* Room in a program for one more object of static storage: 0, and said with the object's line, when it is too
   large by itself or the file's objects are with it (MAX_STATIC in cc1.h says whose limits those are). The
   assembler and the linker would refuse the same, but without a source line. line: where to say it, or 0 for
   where the compiler is. */
static int static_room(struct cc *c, struct sym *s, int size, int align, int line) {
    const char *name = s->id ? s->id->name : "a compound literal", *q = s->id ? "'" : "";
    unsigned long mb = (unsigned long)(MAX_STATIC >> 20);
    i64 at = (c->statics + align - 1) / align * align;

    if(!line) line = c->tok.line;
    if((unsigned long)size > MAX_STATIC) {
        c1_error_at(c, line, "%s%s%s is too large for a program: %d bytes, and a program's objects have %lu MB in all",
                    q, name, q, size, mb);
        return 0;
    }
    if(at + size > (i64)MAX_STATIC) {
        c1_error_at(c, line, "the file's objects are too large together for a program: with %s%s%s they pass %lu MB",
                    q, name, q, mb);
        return 0;
    }
    c->statics = at + size;
    return 1;
}

void c1_emit_object(struct cc *c, struct sym *s, struct init *init) {
    struct image im;
    struct init *i;
    struct reloc *r;
    int size = c1_size(s->ty), align = c1_align(s->ty), pos, lim, z, text;
    i64 need = 0;

    if(size < 0 || c->stop) return;
    if(s->align > align) align = s->align;
    if(!static_room(c, s, size, align, 0)) return;
    for(i = init; i; i = i->next)
        if((i64)i->off + piece_size(i) > need) need = (i64)i->off + piece_size(i);
    if(need > size) need = size;
    if(need > IMAGE_MAX) {
        c1_error(c, "an initialised object of more than %d MB is not supported", IMAGE_MAX >> 20);
        return;
    }
    im.len = (int)need;
    im.relocs = im.last = NULL;
    im.high = 0;
    im.p = need ? c1_big(c, (size_t)need) : NULL;
    if(need && !im.p) return;
    for(i = init; i; i = i->next) fill_piece(c, &im, i);
    /* trailing zeroes need no bytes, but for an address's (its bytes here are zeroes too) */
    lim = 0;
    for(r = im.relocs; r; r = r->next)
        if(r->off + 4 > lim) lim = r->off + 4;
    while(im.len > lim && !im.p[im.len - 1]) im.len--;
    if(!im.len && !im.relocs) {
        header(c, s, ".bss", size, align);
        if(size) tc_buf_printf(c->out, "\t.zero\t%d\n", size);
        flush_ro(c);
        return;
    }
    header(c, s, is_const(s->ty) ? ".section\t.rodata" : ".data", size, align);
    text = s->ty->kind == TY_ARRAY && c1_size(s->ty->base) == 1 && c1_is_int(s->ty->base);
    r = im.relocs;
    pos = 0;
    while(pos < im.len) {
        if(r && r->off == pos) {
            if(r->label) tc_buf_printf(c->out, "\t.long\t%s", r->label);
            else tc_buf_printf(c->out, "\t.long\t.LC%d", r->lab);
            z = (int)c1_wrap(c->basic[TY_INT], r->add);
            if(z > 0) tc_buf_printf(c->out, "+%d", z);
            else if(z < 0) tc_buf_printf(c->out, "%d", z);
            tc_buf_putc(c->out, '\n');
            pos += 4;
            r = r->next;
            continue;
        }
        lim = r && r->off < im.len ? r->off : im.len;
        for(z = 0; pos + z < lim && !im.p[pos + z]; z++) continue;
        if(z >= 8) {
            tc_buf_printf(c->out, "\t.zero\t%d\n", z);
            pos += z;
        }
        else if(text) {
            /* up to the next address or the next long run of zeroes */
            int n = 0, zeros = 0;

            while(pos + n < lim && zeros < 8) {
                zeros = im.p[pos + n] ? 0 : zeros + 1;
                n++;
            }
            if(zeros >= 8) n -= zeros;
            c1_emit_string(c->out, (const char *)im.p + pos, n);
            pos += n;
        }
        else if(lim - pos >= 4) {
            tc_buf_printf(c->out, "\t.long\t%u\n", (unsigned)im.p[pos] | ((unsigned)im.p[pos + 1] << 8)
                          | ((unsigned)im.p[pos + 2] << 16) | ((unsigned)im.p[pos + 3] << 24));
            pos += 4;
        }
        else {
            tc_buf_printf(c->out, "\t.byte\t%u\n", (unsigned)im.p[pos]);
            pos++;
        }
    }
    if(size > im.len) tc_buf_printf(c->out, "\t.zero\t%d\n", size - im.len);
    flush_ro(c);
}

/* An object defined without an initialiser: common, so that several files may each say "int x;". */
void c1_emit_tentative(struct cc *c, struct sym *s) {
    int size = c1_size(s->ty), align = c1_align(s->ty);

    if(size < 0 || c->stop) return;
    if(s->align > align) align = s->align;
    if(!static_room(c, s, size, align, s->line)) return;
    if(s->linkage != LINK_EXTERNAL) tc_buf_printf(c->out, "\t.local\t%s\n", s->label);
    tc_buf_printf(c->out, "\t.comm\t%s,%d,%d\n", s->label, size ? size : 1, align);
}
