/*
SurfOS C toolchain: the assembler
----------------------
File: dir.c     Date: 11/22/26
----------------------
The directives: sections, symbols' attributes, data, space, alignment, and name = expression.
What GNU as has and this does not is an error with its name, never a line silently passed over,
with the exceptions the brief lists: .ident, .note and every .cfi_ directive say nothing that an
object without debug information holds, and are dropped. .file "name" names the object's
STT_FILE symbol, as in GNU as; the caller's name for the text is for messages only, so that the
same text gives the same object wherever it came from.

.align and .balign count bytes, .p2align a power of two, as GNU's do for ELF on the i386. A
common symbol's default alignment follows GNU's as well, measured through its objects: .comm
without one takes the smallest power of two that holds the size, 16 at most; .lcomm takes the
largest that the size holds, 8 at most; a .comm made local by .local is not aligned at all.
*/

#include <string.h>
#include "as.h"

enum {
    D_TEXT, D_DATA, D_BSS, D_SECTION, D_PUSHSECTION, D_POPSECTION, D_PREVIOUS,
    D_GLOBL, D_LOCAL, D_WEAK, D_HIDDEN, D_INTERNAL, D_PROTECTED,
    D_COMM, D_LCOMM, D_TYPE, D_SIZE, D_SET,
    D_ALIGN, D_P2ALIGN,
    D_BYTE, D_SHORT, D_LONG, D_QUAD,
    D_ZERO, D_SKIP, D_FILL,
    D_ASCII, D_ASCIZ,
    D_FILE, D_DROP, D_SYNTAX
};

static const struct {
    const char *name;
    int what;
} dirs[] = {
    { ".text", D_TEXT }, { ".data", D_DATA }, { ".bss", D_BSS }, { ".section", D_SECTION },
    { ".pushsection", D_PUSHSECTION }, { ".popsection", D_POPSECTION }, { ".previous", D_PREVIOUS },
    { ".globl", D_GLOBL }, { ".global", D_GLOBL }, { ".local", D_LOCAL }, { ".weak", D_WEAK },
    { ".hidden", D_HIDDEN }, { ".internal", D_INTERNAL }, { ".protected", D_PROTECTED },
    { ".comm", D_COMM }, { ".lcomm", D_LCOMM }, { ".type", D_TYPE }, { ".size", D_SIZE },
    { ".set", D_SET }, { ".equ", D_SET },
    { ".align", D_ALIGN }, { ".balign", D_ALIGN }, { ".p2align", D_P2ALIGN },
    { ".byte", D_BYTE }, { ".short", D_SHORT }, { ".word", D_SHORT }, { ".value", D_SHORT }, { ".hword", D_SHORT },
    { ".2byte", D_SHORT }, { ".long", D_LONG }, { ".int", D_LONG }, { ".4byte", D_LONG }, { ".quad", D_QUAD },
    { ".8byte", D_QUAD },
    { ".zero", D_ZERO }, { ".skip", D_SKIP }, { ".space", D_SKIP }, { ".fill", D_FILL },
    { ".ascii", D_ASCII }, { ".asciz", D_ASCIZ }, { ".string", D_ASCIZ },
    { ".file", D_FILE }, { ".ident", D_DROP }, { ".note", D_DROP },
    { ".code32", D_DROP }, { ".att_syntax", D_SYNTAX }
};

/* --- pieces of a directive's line --------------------------------------------------------- */

static int comma(const char **pp) {
    const char *p = as_skip(*pp);

    if(*p != ',') return 0;
    *pp = p + 1;
    return 1;
}

static int need_comma(struct as *a, const char **pp) {
    if(comma(pp)) return 0;
    as_err(a, "a `,' is missing");
    return -1;
}

static int line_ends(struct as *a, const char *p) {
    p = as_skip(p);
    if(!*p) return 0;
    as_err(a, "this does not belong at the end of the line: `%.30s'", p);
    return -1;
}

static struct as_sym *symbol(struct as *a, const char **pp) {
    const char *p = as_skip(*pp), *s = p;

    if(!as_isname0((unsigned char)*p)) {
        as_err(a, "a symbol's name is missing");
        return NULL;
    }
    while(as_isname((unsigned char)*p)) p++;
    *pp = p;
    if(p - s == 1 && *s == '.') { as_err(a, "`.' is not a symbol's name here"); return NULL; }
    return as_sym_get(a, s, (size_t)(p - s));
}

static int octal(int c) {
    return c >= '0' && c <= '7';
}

static int hex_of(int c) {
    if(c >= '0' && c <= '9') return c - '0';
    if(c >= 'a' && c <= 'f') return c - 'a' + 10;
    if(c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* A string in quotes at *pp, with C's escapes, into a->str (appended): 0, or -1 said. An escape that is none is
   an error in data; in a name (lenient) it is the character itself, as in GNU as, and said. */
static int string(struct as *a, const char **pp, int lenient) {
    const char *p = as_skip(*pp);
    int c, n;

    if(*p != '"') { as_err(a, "a string in quotes is missing"); return -1; }
    p++;
    for(;;) {
        c = (unsigned char)*p++;
        if(!c) { as_err(a, "a string that does not end on its line"); return -1; }
        if(c == '"') break;
        if(c == '\\') {
            c = (unsigned char)*p++;
            if(!c) { as_err(a, "a string that does not end on its line"); return -1; }
            if(octal(c)) {
                c -= '0';
                for(n = 1; n < 3 && octal((unsigned char)*p); n++) c = c * 8 + (*p++ - '0');
                c &= 0xff;
            }
            else if(c == 'x' || c == 'X') {
                if(hex_of((unsigned char)*p) < 0) { as_err(a, "\\x with no hexadecimal digit after it"); return -1; }
                for(c = 0; hex_of((unsigned char)*p) >= 0; p++) c = ((c << 4) | hex_of((unsigned char)*p)) & 0xff;
            }
            else switch(c) {
            case 'n': c = '\n'; break;
            case 't': c = '\t'; break;
            case 'r': c = '\r'; break;
            case 'b': c = '\b'; break;
            case 'f': c = '\f'; break;
            case 'v': c = '\v'; break;
            case 'a': c = 7; break;
            case '\\': case '"': case '\'': break;
            default:
                if(!lenient) {
                    as_err(a, "`\\%c' is not an escape this assembler knows", c);
                    return -1;
                }
                if(c > ' ' && c < 127) as_warn(a, "`\\%c' is not an escape: taken as `%c'", c, c);
                else as_warn(a, "a backslash before the byte 0x%02x is dropped", c);
                break;
            }
        }
        if(tc_buf_putc(&a->str, c)) { as_nomem(a); return -1; }
    }
    *pp = p;
    return 0;
}

/* a number that must be in [0, max] */
static int count(struct as *a, const char **pp, unsigned long max, const char *what, unsigned long *out) {
    char buf[24];
    as_val v;

    if(as_expr_abs(a, pp, &v)) return -1;
    if(v < 0 || v > (as_val)max) {
        as_fmt(buf, v);
        as_err(a, "%s cannot be %s", what, buf);
        return -1;
    }
    *out = (unsigned long)v;
    return 0;
}

static int power_of_two(unsigned long v) {
    return v && !(v & (v - 1));
}

/* --- sections ----------------------------------------------------------------------------- */

static void enter(struct as *a, int sec) {
    a->prev = a->cur;
    a->cur = sec;
}

/* .text, .data, .bss: GNU's subsection number may follow, and only 0 is taken */
static void plain_section(struct as *a, int sec, const char *p) {
    unsigned long sub = 0;

    if(!as_at_end(p)) {
        if(count(a, &p, 0x7ffffffful, "a subsection", &sub) || line_ends(a, p)) return;
        if(sub) { as_err(a, "subsections are not supported"); return; }
    }
    enter(a, sec);
}

/* .section name[, "flags"[, @type[, entsize]]] */
static void section(struct as *a, const char *p, int push) {
    unsigned long flags = 0, type = 0, entsize = 0;
    const char *name, *q;
    size_t len;
    int have = 0, quoted, sec;

    p = as_skip(p);
    a->str.len = 0;
    quoted = *p == '"';
    if(quoted) {
        if(string(a, &p, 0)) return;
        name = a->str.p;
        len = a->str.len;
    }
    else {
        name = p;
        while(*p && *p != ',' && *p != ' ' && *p != '\t' && *p != '\r') p++;
        len = (size_t)(p - name);
    }
    if(!len || memchr(name, 0, len)) { as_err(a, "a section's name is missing"); return; }
    if(comma(&p)) {
        size_t at = a->str.len;
        int isbss = len >= 4 && !memcmp(name, ".bss", 4) && (len == 4 || name[4] == '.');

        if(string(a, &p, 0)) return;
        if(quoted) name = a->str.p;                     /* the buffer may have moved */
        have = 1;
        for(; at < a->str.len; at++) {
            q = a->str.p + at;
            switch(*q) {
            case 'a': flags |= SHF_ALLOC; break;
            case 'w': flags |= SHF_WRITE; break;
            case 'x': flags |= SHF_EXECINSTR; break;
            case 'M': flags |= SHF_MERGE; break;
            case 'S': flags |= SHF_STRINGS; break;
            default:
                if(*q > ' ' && *q < 127) as_err(a, "the section flag `%c' is not supported", *q);
                else as_err(a, "a section flag that is no letter");
                return;
            }
        }
        type = isbss ? SHT_NOBITS : SHT_PROGBITS;
        if(comma(&p)) {
            p = as_skip(p);
            if(*p != '@' && *p != '%') { as_err(a, "a section's type is written @progbits, @nobits or @note"); return; }
            p++;
            for(q = p; as_isname((unsigned char)*p); p++) ;
            if(p - q == 8 && !memcmp(q, "progbits", 8)) type = SHT_PROGBITS;
            else if(p - q == 6 && !memcmp(q, "nobits", 6)) type = SHT_NOBITS;
            else if(p - q == 4 && !memcmp(q, "note", 4)) type = SHT_NOTE;
            else { as_err(a, "the section type `%.*s' is not supported", (int)(p - q > 30 ? 30 : p - q), q); return; }
            if(comma(&p)) {
                if(!(flags & SHF_MERGE)) { as_err(a, "only a section with the flag M has an entry size"); return; }
                if(count(a, &p, 0x10000ul, "an entry's size", &entsize)) return;
            }
        }
        if((flags & SHF_MERGE) && !entsize) { as_err(a, "a section with the flag M needs its entry size"); return; }
    }
    if(line_ends(a, p)) return;
    if(push && a->nstack >= AS_STACK_MAX) {
        as_err(a, ".pushsection nested more than %d deep", AS_STACK_MAX);
        return;
    }
    sec = as_sec_get(a, name, len, have, flags, type, entsize);
    if(sec < 0) return;
    if(push) a->stack[a->nstack++] = a->cur;
    enter(a, sec);
}

/* --- symbols ------------------------------------------------------------------------------ */

static void attribute(struct as *a, const char *p, int what) {
    struct as_sym *s;

    do {
        s = symbol(a, &p);
        if(!s) return;
        switch(what) {
        case D_GLOBL: if(s->bind != B_WEAK) s->bind = B_GLOBAL; break;
        case D_WEAK: s->bind = B_WEAK; break;
        case D_LOCAL:
            if(s->sec == SEC_COMMON) { as_err(a, "`%s' is a common symbol already", s->name); return; }
            s->bind = B_LOCAL;
            break;
        case D_INTERNAL: s->vis = 1; s->used = 1; break;
        case D_HIDDEN: s->vis = 2; s->used = 1; break;
        default: s->vis = 3; s->used = 1; break;
        }
    } while(comma(&p));
    line_ends(a, p);
}

/* size bytes for s in .bss, aligned */
static void local_common(struct as *a, struct as_sym *s, unsigned long size, unsigned long align) {
    struct as_sec *bss = a->sec[2];

    if(size > AS_SEC_MAX - bss->len) { as_err(a, "section `.bss' would pass %lu MB", (AS_SEC_MAX >> 20) + 1); return; }
    if(as_align(a, 2, align, -1, 0)) return;
    s->sec = 2;
    s->off = bss->len;
    s->nins = bss->nins;
    s->value = 0;
    s->file = a->file;
    s->line = a->line;
    bss->len += size;
    if(s->type == STT_NOTYPE) s->type = STT_OBJECT;
    s->has_size = 1;
    s->size.add = s->size.sub = NULL;
    s->size.val = (as_val)size;
}

static void common(struct as *a, const char *p, int lcomm) {
    unsigned long size, align = 0;
    struct as_sym *s = symbol(a, &p);

    if(!s || need_comma(a, &p) || count(a, &p, 0x7ffffffful, "a size", &size)) return;
    if(comma(&p)) {
        if(count(a, &p, AS_ALIGN_MAX, "an alignment", &align)) return;
        if(!power_of_two(align)) { as_err(a, "an alignment must be a power of two"); return; }
    }
    if(line_ends(a, p)) return;
    if(s->sec == SEC_COMMON && !lcomm) {                /* said twice: the first stands, as in GNU as */
        if((as_val)size != s->size.val)
            as_warn(a, "`%s' is a common symbol of %lu bytes already (line %d): that stays", s->name,
                    (unsigned long)s->size.val, s->line);
        return;
    }
    if(s->sec != SEC_UNDEF || s->equ) { as_err(a, "`%s' is already defined (line %d)", s->name, s->line); return; }
    if(lcomm) {
        if(!align) for(align = 1; align < 8 && align * 2 <= size; align *= 2) ;
        local_common(a, s, size, align);
    }
    else if(s->bind == B_LOCAL) local_common(a, s, size, align ? align : 1);
    else {
        if(!align) for(align = 1; align < 16 && align < size; align *= 2) ;
        s->sec = SEC_COMMON;
        s->value = (as_val)align;
        s->file = a->file;
        s->line = a->line;
        if(s->type == STT_NOTYPE) s->type = STT_OBJECT;
        s->has_size = 1;
        s->size.add = s->size.sub = NULL;
        s->size.val = (as_val)size;
    }
}

/* .type name, @function: also %function, "function" and STT_FUNC, as GNU takes them */
static void type(struct as *a, const char *p) {
    struct as_sym *s = symbol(a, &p);
    const char *w;
    size_t n;
    int quote;

    if(!s || need_comma(a, &p)) return;
    p = as_skip(p);
    quote = *p == '"';
    if(*p == '@' || *p == '%' || quote) p++;
    for(w = p; as_isname((unsigned char)*p); p++) ;
    n = (size_t)(p - w);
    if(quote) {
        if(*p != '"') { as_err(a, "a string that does not end on its line"); return; }
        p++;
    }
    if((n == 8 && !memcmp(w, "function", 8)) || (n == 8 && !memcmp(w, "STT_FUNC", 8))) s->type = STT_FUNC;
    else if((n == 6 && !memcmp(w, "object", 6)) || (n == 10 && !memcmp(w, "STT_OBJECT", 10))) s->type = STT_OBJECT;
    else if((n == 6 && !memcmp(w, "notype", 6)) || (n == 10 && !memcmp(w, "STT_NOTYPE", 10))) s->type = STT_NOTYPE;
    else { as_err(a, "the symbol type `%.*s' is not supported", (int)(n > 30 ? 30 : n), w); return; }
    s->used = 1;                                        /* in the object's table even if nothing defines it: GNU's way */
    line_ends(a, p);
}

static void size(struct as *a, const char *p) {
    struct as_sym *s = symbol(a, &p);
    struct as_expr e;

    if(!s || need_comma(a, &p) || as_expr(a, &p, &e) || line_ends(a, p)) return;
    s->size = e;
    s->has_size = 1;
    s->used = 1;
}

/* name = expr and .set name, expr. A number is the symbol's value from here on; anything else is settled when the
   whole text is read (out.c). A name may be set again: what used it before keeps the value it had (the text
   before the first setting uses that first one), and the object's table has the last, where the name first stood.
   Only a value that some expression holds costs a symbol of its own: a counter set a million times is one. */
void as_assign(struct as *a, const char *name, size_t len, const char *rest) {
    struct as_sym *s;
    struct as_expr e;

    if(len == 1 && name[0] == '.') {
        as_err(a, "the place cannot be assigned to: use .skip or .align");
        return;
    }
    s = as_sym_get(a, name, len);
    if(!s || as_expr(a, &rest, &e) || line_ends(a, rest)) return;
    if((s->sec != SEC_UNDEF || s->equ) && !s->redef) {
        as_err(a, "`%s' is already defined (line %d)", s->name, s->line);
        return;
    }
    if(!s->redef) {
        if(e.add == s || e.sub == s) { as_err(a, "`%s' cannot be set to itself", s->name); return; }
    }
    else if(s->held) {                                  /* x = x + 1 is the old x and one more */
        s = as_sym_again(a, s);
        if(!s) return;
    }                                                   /* else nothing holds the old value: it is set in place */
    s->redef = 1;
    s->file = a->file;
    s->line = a->line;
    if(!e.add && !e.sub) {
        s->equ = s->late = 0;
        s->sec = SEC_ABS;
        s->value = e.val;
    }
    else {
        s->equ = 1;
        s->late = e.sub != NULL;
        s->sec = SEC_UNDEF;
        s->e = e;
    }
}

/* .file "name": an STT_FILE symbol, one for each, where the text has it among the symbols (the first goes to
   the table's front: out.c). GCC's other form, .file 1 "name", belongs to the debug information this assembler
   does not write, and is dropped. */
static void file(struct as *a, const char *p) {
    p = as_skip(p);
    if(*p != '"') return;
    a->str.len = 0;
    if(string(a, &p, 1) || line_ends(a, p)) return;
    if(memchr(a->str.p ? a->str.p : "", 0, a->str.len)) { as_err(a, "a NUL in a file's name"); return; }
    as_sym_file(a, a->str.p ? a->str.p : "", a->str.len);
}

/* --- data and space ----------------------------------------------------------------------- */

static void data(struct as *a, const char *p, int size) {
    struct as_expr e;

    if(as_at_end(p)) return;
    do {
        if(as_expr(a, &p, &e) || as_put_expr(a, &e, size, 1)) return;
    } while(comma(&p));
    line_ends(a, p);
}

static void strings(struct as *a, const char *p, int zero) {
    if(as_at_end(p)) return;
    do {
        a->str.len = 0;
        if(string(a, &p, 0)) return;
        if(zero && tc_buf_putc(&a->str, 0)) { as_nomem(a); return; }
        if(as_put(a, a->str.p, (unsigned long)a->str.len)) return;
    } while(comma(&p));
    line_ends(a, p);
}

/* .zero n; .skip n[, byte]; .space n[, byte] */
static void skip(struct as *a, const char *p, int may_fill) {
    unsigned long n;
    as_val fill = 0;

    if(count(a, &p, AS_SEC_MAX, "a size", &n)) return;
    if(may_fill && comma(&p) && as_expr_abs(a, &p, &fill)) return;
    if(line_ends(a, p)) return;
    if(fill < -128 || fill > 255) { as_err(a, "the fill is one byte"); return; }
    as_put_fill(a, n, (int)fill);
}

/* .fill repeat[, size[, value]]: repeat times the low size bytes of value; a size over 4 has zeros above */
static void fill(struct as *a, const char *p) {
    unsigned long repeat, size = 1, i;
    unsigned char unit[8];
    as_val value = 0;

    if(count(a, &p, AS_SEC_MAX, "a count", &repeat)) return;
    if(comma(&p)) {
        if(count(a, &p, 8, "a size", &size)) return;
        if(comma(&p) && as_expr_abs(a, &p, &value)) return;
    }
    if(line_ends(a, p)) return;
    if(!size || !repeat) return;
    as_le(unit, (as_val)((as_uval)value & 0xfffffffful), (int)size);
    if(size == 1) { as_put_fill(a, repeat, unit[0]); return; }
    if(repeat > AS_FILL_MAX / size) {
        as_err(a, ".fill of more than %lu MB in units wider than a byte", AS_FILL_MAX >> 20);
        return;
    }
    for(i = 0; i < repeat; i++)
        if(as_put(a, unit, size)) return;
}

/* .align n[, fill[, max]] in bytes, .p2align as a power of two */
static void align(struct as *a, const char *p, int p2) {
    unsigned long n, max = 0;
    as_val fill = -1;

    if(count(a, &p, p2 ? 31 : 0x7ffffffful, "an alignment", &n)) return;
    if(comma(&p)) {
        p = as_skip(p);
        if(*p && *p != ',') {
            if(as_expr_abs(a, &p, &fill)) return;
            if(fill < -128 || fill > 255) { as_err(a, "the fill is one byte"); return; }
            fill &= 0xff;
        }
        if(comma(&p) && count(a, &p, 0x7ffffffful, "the most to skip", &max)) return;
    }
    if(line_ends(a, p)) return;
    if(p2) n = n > 30 ? AS_ALIGN_MAX + 1 : 1ul << n;
    if(n > AS_ALIGN_MAX) { as_err(a, "an alignment over %lu MB is not supported", AS_ALIGN_MAX >> 20); return; }
    if(n && !power_of_two(n)) { as_err(a, "an alignment must be a power of two"); return; }
    as_align(a, a->cur, n, (int)fill, max);
}

/* --- the directive ------------------------------------------------------------------------ */

void as_directive(struct as *a, const char *name, size_t len, const char *rest) {
    size_t i;
    int what = -1;

    for(i = 0; i < sizeof(dirs) / sizeof(dirs[0]); i++)
        if(strlen(dirs[i].name) == len && !memcmp(dirs[i].name, name, len)) { what = dirs[i].what; break; }
    if(what < 0 && len > 5 && !memcmp(name, ".cfi_", 5)) what = D_DROP;
    switch(what) {
    case D_TEXT: plain_section(a, 0, rest); break;
    case D_DATA: plain_section(a, 1, rest); break;
    case D_BSS: plain_section(a, 2, rest); break;
    case D_SECTION: section(a, rest, 0); break;
    case D_PUSHSECTION: section(a, rest, 1); break;
    case D_POPSECTION:
        if(line_ends(a, rest)) break;
        if(!a->nstack) { as_err(a, ".popsection without a .pushsection"); break; }
        enter(a, a->stack[--a->nstack]);
        break;
    case D_PREVIOUS:
        if(!line_ends(a, rest)) enter(a, a->prev);
        break;
    case D_GLOBL: case D_LOCAL: case D_WEAK: case D_HIDDEN: case D_INTERNAL: case D_PROTECTED:
        attribute(a, rest, what);
        break;
    case D_COMM: common(a, rest, 0); break;
    case D_LCOMM: common(a, rest, 1); break;
    case D_TYPE: type(a, rest); break;
    case D_SIZE: size(a, rest); break;
    case D_SET: {
        const char *p = as_skip(rest), *s = p;

        if(!as_isname0((unsigned char)*p)) { as_err(a, "a symbol's name is missing"); break; }
        while(as_isname((unsigned char)*p)) p++;
        i = (size_t)(p - s);
        if(!need_comma(a, &p)) as_assign(a, s, i, p);
        break;
    }
    case D_ALIGN: align(a, rest, 0); break;
    case D_P2ALIGN: align(a, rest, 1); break;
    case D_BYTE: data(a, rest, 1); break;
    case D_SHORT: data(a, rest, 2); break;
    case D_LONG: data(a, rest, 4); break;
    case D_QUAD: data(a, rest, 8); break;
    case D_ZERO: skip(a, rest, 0); break;
    case D_SKIP: skip(a, rest, 1); break;
    case D_FILL: fill(a, rest); break;
    case D_ASCII: strings(a, rest, 0); break;
    case D_ASCIZ: strings(a, rest, 1); break;
    case D_FILE: file(a, rest); break;
    case D_DROP: break;
    case D_SYNTAX: {
        const char *p = as_skip(rest);

        if(*p && (strncmp(p, "prefix", 6) || !as_at_end(p + 6))) as_err(a, "registers are written with their `%%' here");
        break;
    }
    default:
        as_err(a, "the directive `%.*s' is not known", (int)(len > 40 ? 40 : len), name);
        break;
    }
}
