/*
SurfOS C toolchain: reading an ELF32 file that may be anything
----------------------
File: elfread.c Date: 11/22/26
----------------------
ldelf.h says what elf_open() promises. Everything it refuses is refused here, once, with the
section or the symbol named, so that ld, ar and nm walk a file's tables afterwards without a
check of their own.

Written from the ELF specification (Tool Interface Standard, version 1.2) and the System V ABI's
i386 supplement. No other tool's source was read for it.
*/

#include <stdio.h>
#include <string.h>
#include "ldelf.h"

int span_ok(u32 off, u32 size, size_t total) {
    return size <= total && off <= total - size;
}

int elf_is_elf(const void *data, size_t len) {
    return len >= 4 && !memcmp(data, "\177ELF", 4);
}

int elf_says_i386_object(const void *data, size_t len) {
    const unsigned char *p = data;

    return len >= 20 && !memcmp(p, "\177ELF\1\1", 6) && tc_get16(p + 16) == ET_REL && tc_get16(p + 18) == EM_386;
}

static int bad(struct tc_diag *d, const char *name, const char *fmt, ...) TC_PRINTF(3, 4);

static int bad(struct tc_diag *d, const char *name, const char *fmt, ...) {
    va_list ap;

    if(d) {
        va_start(ap, fmt);
        elf_vsay(d, TC_ERROR, name, fmt, ap);
        va_end(ap);
    }
    return 1;
}

/* --- names from a file, on their way to a terminal ---------------------------------------- */

unsigned long ld_steps;

/* How many bytes at p (left of them) go to a terminal as they are: 1 for a printable ASCII character, 2 to 4
   for a well-formed UTF-8 sequence of a character that is no control (SurfOS's console draws UTF-8), and 0 when
   the byte at p is to be written \xNN: a C0 control or DEL, a C1 control (U+0080 to U+009F: U+009B alone starts
   an escape sequence, as ESC [ does) however it is written, and any byte that is no part of a well-formed
   sequence: a stray continuation byte, a lead byte without what must follow, an overlong form, a surrogate,
   anything past U+10FFFF. The well-formed sequences are the Unicode Standard's (its table of well-formed UTF-8
   byte sequences, chapter 3): the second byte's range depends on the first. */
static size_t passes(const unsigned char *p, size_t left) {
    unsigned char c = p[0], lo = 0x80, hi = 0xbf;
    size_t n, i;

    if(c < 0x80) return c >= 32 && c != 127;
    if(c >= 0xc2 && c <= 0xdf) n = 2;
    else if(c >= 0xe0 && c <= 0xef) n = 3;
    else if(c >= 0xf0 && c <= 0xf4) n = 4;
    else return 0;
    if(c == 0xe0) lo = 0xa0;                            /* nothing overlong */
    if(c == 0xed) hi = 0x9f;                            /* no surrogates */
    if(c == 0xf0) lo = 0x90;
    if(c == 0xf4) hi = 0x8f;                            /* nothing past U+10FFFF */
    if(left < n || p[1] < lo || p[1] > hi) return 0;
    for(i = 2; i < n; i++) if(p[i] < 0x80 || p[i] > 0xbf) return 0;
    if(c == 0xc2 && p[1] <= 0x9f) return 0;             /* U+0080 to U+009F */
    return n;
}

int elf_name_plain(const char *name, size_t len) {
    const unsigned char *p = (const unsigned char *)name;
    size_t i = 0, n;

    while(i < len) {
        n = passes(p + i, len - i);
        if(!n) return 0;
        i += n;
    }
    return 1;
}

void elf_put_name(struct tc_buf *b, const char *name, size_t len) {
    static const char hex[] = "0123456789abcdef";
    const unsigned char *p = (const unsigned char *)name;
    size_t i = 0, from = 0, n;
    char e[4];

    while(i < len) {
        n = passes(p + i, len - i);
        if(n) {
            i += n;
            continue;
        }
        tc_buf_put(b, name + from, i - from);
        e[0] = '\\';
        e[1] = 'x';
        e[2] = hex[p[i] >> 4];
        e[3] = hex[p[i] & 15];
        tc_buf_put(b, e, 4);
        from = ++i;
    }
    tc_buf_put(b, name + from, len - from);
}

/* elf_escape(), and *used is how many of the name's bytes were written */
static size_t escape_some(char *out, size_t size, const char *name, size_t len, size_t *used) {
    static const char hex[] = "0123456789abcdef";
    const unsigned char *p = (const unsigned char *)name;
    size_t i = 0, n = 0, k;

    *used = 0;
    if(!size) return 0;
    while(i < len) {
        k = passes(p + i, len - i);
        if(n + (k ? k : 4) >= size) break;              /* a character whole, or not at all */
        if(k) {
            memcpy(out + n, p + i, k);
            n += k;
            i += k;
            continue;
        }
        out[n++] = '\\';
        out[n++] = 'x';
        out[n++] = hex[p[i] >> 4];
        out[n++] = hex[p[i] & 15];
        i++;
    }
    out[n] = 0;
    *used = i;
    return n;
}

size_t elf_escape(char *out, size_t size, const char *name, size_t len) {
    size_t used;

    return escape_some(out, size, name, len, &used);
}

/* tc_vsay() cuts a message at 512 bytes, at a fixed byte, which may be the middle of a character. So a message
   is cut here first, between characters (and never inside a \xNN), short enough that tc_vsay() takes it whole:
   SAID_MAX bytes of it and "..." when there was more. The text is formatted into twice that and more, so the
   place where vsnprintf() itself may cut (in a character too) is never reached by what is kept. */
#define SAID_MAX 504

void elf_vsay(struct tc_diag *d, int kind, const char *file, const char *fmt, va_list ap) {
    char raw[1200], text[SAID_MAX + 4], where[600];
    size_t used;
    int n, cut = 0;

    if(!d) return;
    n = vsnprintf(raw, sizeof(raw), fmt, ap);
    if(n < 0) n = 0;
    if((size_t)n >= sizeof(raw)) {
        n = (int)sizeof(raw) - 1;
        cut = 1;
    }
    escape_some(text, SAID_MAX + 1, raw, (size_t)n, &used);
    if(cut || used < (size_t)n) strcat(text, "...");
    if(file) elf_escape(where, sizeof(where), file, strlen(file));
    tc_say(d, kind, file ? where : NULL, 0, "%s", text);
}

void elf_say(struct tc_diag *d, int kind, const char *file, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    elf_vsay(d, kind, file, fmt, ap);
    va_end(ap);
}

/* a sink that keeps the first message it is given */
struct kept_text {
    char *text;
    size_t size;
};

static void keep_text(void *ctx, int kind, const char *file, int line, const char *text) {
    struct kept_text *k = ctx;
    size_t n = strlen(text);

    (void)kind;
    (void)file;
    (void)line;
    if(!k->size || k->text[0]) return;
    if(n >= k->size) n = k->size - 1;
    memcpy(k->text, text, n);
    k->text[n] = 0;
}

int elf_why_not(const void *data, size_t len, char *text, size_t size) {
    struct elf_view v;
    struct kept_text k;
    struct tc_diag d;

    memset(&d, 0, sizeof(d));
    k.text = text;
    k.size = size;
    if(size) text[0] = 0;
    d.say = keep_text;
    d.ctx = &k;
    return elf_open(&v, NULL, data, len, &d);
}

/* a section header's ten words, as they are in the file */
static void raw_sec(const struct elf_view *v, unsigned i, u32 w[10]) {
    const unsigned char *p = v->data + v->shoff + (u32)i * SH_SIZE;
    int k;

    for(k = 0; k < 10; k++) w[k] = tc_get32(p + 4 * k);
}

void elf_sec(const struct elf_view *v, unsigned i, struct elf_sec *s) {
    u32 w[10];

    raw_sec(v, i, w);
    s->name = (const char *)v->shstr + w[0];
    s->type = w[1];
    s->flags = w[2];
    s->addr = w[3];
    s->offset = w[4];
    s->size = w[5];
    s->link = w[6];
    s->info = w[7];
    s->align = w[8] ? w[8] : 1;
    s->entsize = w[9];
}

void elf_sym(const struct elf_view *v, u32 i, struct elf_sym *s) {
    const unsigned char *p = v->syms + i * SYM_SIZE;
    u32 name = tc_get32(p);

    s->name = name ? (const char *)v->strtab + name : "";
    s->value = tc_get32(p + 4);
    s->size = tc_get32(p + 8);
    s->bind = (unsigned)p[12] >> 4;
    s->type = (unsigned)p[12] & 15;
    s->shndx = tc_get16(p + 14);
}

static int power_of_two(u32 x) {
    return x && !(x & (x - 1));
}

/* the symbol table at section si: its strings, then every symbol */
static int open_symtab(struct elf_view *v, unsigned si, struct tc_diag *d) {
    struct elf_sec s, str;
    u32 i;

    elf_sec(v, si, &s);
    if(s.entsize != SYM_SIZE || s.size % SYM_SIZE)
        return bad(d, v->name, "the symbol table's entries are not %d bytes each", SYM_SIZE);
    elf_sec(v, (unsigned)s.link, &str);                 /* link is a section's number: checked with the headers */
    if(str.type != SHT_STRTAB) return bad(d, v->name, "the symbol table's names are not in a string table");
    if(str.size && v->data[str.offset + str.size - 1] != 0)
        return bad(d, v->name, "the symbol names' table does not end with a 0");
    v->symtab = si;
    v->syms = v->data + s.offset;
    v->nsym = s.size / SYM_SIZE;
    v->strtab_size = str.size;
    v->strtab = str.size ? v->data + str.offset : NULL;
    for(i = 0; i < v->nsym; i++) {
        const unsigned char *p = v->syms + i * SYM_SIZE;
        u32 name = tc_get32(p);
        unsigned bind = (unsigned)p[12] >> 4, shndx = tc_get16(p + 14);

        if(name && name >= v->strtab_size) return bad(d, v->name, "symbol %lu: its name lies outside the string table", i);
        if(bind > STB_WEAK)
            return bad(d, v->name, "symbol %lu (%s): a binding this linker does not know (%u)", i,
                       name ? (const char *)v->strtab + name : "", bind);
        if(shndx >= v->shnum && shndx != SHN_ABS && shndx != SHN_COMMON)
            return bad(d, v->name, "symbol %lu (%s): it is in section %u, and there are %u", i,
                       name ? (const char *)v->strtab + name : "", shndx, v->shnum);
    }
    return 0;
}

int elf_open(struct elf_view *v, const char *name, const void *data, size_t len, struct tc_diag *d) {
    const unsigned char *p = data;
    unsigned shentsize, shnum, shstrndx, i, symtab = 0;
    u32 shoff, w[10];

    memset(v, 0, sizeof(*v));
    v->name = name;
    v->data = p;
    v->len = len;
    if(len > LD_INPUT_MAX) return bad(d, name, "the file is larger than %lu MB", (unsigned long)(LD_INPUT_MAX >> 20));
    if(len < EH_SIZE || !elf_is_elf(p, len)) return bad(d, name, "not an ELF file");
    if(p[4] != 1 || p[5] != 1) return bad(d, name, "not a 32-bit little-endian ELF file");
    v->type = tc_get16(p + 16);
    if(tc_get16(p + 18) != EM_386) return bad(d, name, "not for the i386 (machine %u)", tc_get16(p + 18));
    if(v->type != ET_REL && v->type != ET_EXEC && v->type != ET_DYN)
        return bad(d, name, "neither an object nor a program (ELF type %u)", v->type);
    v->entry = tc_get32(p + 24);
    shoff = tc_get32(p + 32);
    shentsize = tc_get16(p + 46);
    shnum = tc_get16(p + 48);
    shstrndx = tc_get16(p + 50);
    if(!shoff) {
        if(shnum) return bad(d, name, "section headers without a place in the file");
        return 0;                                       /* a program stripped of its section headers */
    }
    if(!shnum || shnum >= SHN_LORESERVE) return bad(d, name, "more sections than this linker reads (65279)");
    if(shentsize != SH_SIZE) return bad(d, name, "section headers of %u bytes, not %d", shentsize, SH_SIZE);
    if(!span_ok(shoff, (u32)shnum * SH_SIZE, len)) return bad(d, name, "the section headers lie outside the file");
    v->shoff = shoff;
    v->shnum = shnum;

    /* the names first: every header's name is held against them */
    if(shstrndx == SHN_UNDEF || shstrndx >= shnum) return bad(d, name, "no table of section names");
    raw_sec(v, shstrndx, w);
    if(w[1] != SHT_STRTAB || !w[5] || !span_ok(w[4], w[5], len) || p[w[4] + w[5] - 1] != 0)
        return bad(d, name, "the table of section names is damaged");
    v->shstr = p + w[4];
    v->shstr_size = w[5];

    for(i = 0; i < shnum; i++) {
        raw_sec(v, i, w);
        if(w[0] >= v->shstr_size) return bad(d, name, "section %u: its name lies outside the name table", i);
        if(w[1] != SHT_NOBITS && w[1] != SHT_NULL && !span_ok(w[4], w[5], len))
            return bad(d, name, "section %u (%s): its contents lie outside the file", i, (const char *)v->shstr + w[0]);
        if(w[6] >= shnum)
            return bad(d, name, "section %u (%s): it is linked to section %lu, and there are %u", i,
                       (const char *)v->shstr + w[0], w[6], shnum);
        if(w[8] && !power_of_two(w[8]))
            return bad(d, name, "section %u (%s): an alignment of %lu is no power of two", i,
                       (const char *)v->shstr + w[0], w[8]);
        if(w[1] == SHT_SYMTAB) {
            if(symtab) return bad(d, name, "two symbol tables");
            symtab = i;
        }
        if(w[1] == SHT_SYMTAB_SHNDX) return bad(d, name, "more sections than this linker reads (65279)");
    }
    if(symtab) return open_symtab(v, symtab, d);
    return 0;
}

const char *elf_reloc_name(u32 type, char *buf) {
    static const char *const names[] = {
        "R_386_NONE", "R_386_32", "R_386_PC32", "R_386_GOT32", "R_386_PLT32", "R_386_COPY", "R_386_GLOB_DAT",
        "R_386_JMP_SLOT", "R_386_RELATIVE", "R_386_GOTOFF", "R_386_GOTPC", "R_386_32PLT", NULL, NULL,
        "R_386_TLS_TPOFF", "R_386_TLS_IE", "R_386_TLS_GOTIE", "R_386_TLS_LE", "R_386_TLS_GD", "R_386_TLS_LDM",
        "R_386_16", "R_386_PC16", "R_386_8", "R_386_PC8", "R_386_TLS_GD_32", "R_386_TLS_GD_PUSH",
        "R_386_TLS_GD_CALL", "R_386_TLS_GD_POP", "R_386_TLS_LDM_32", "R_386_TLS_LDM_PUSH", "R_386_TLS_LDM_CALL",
        "R_386_TLS_LDM_POP", "R_386_TLS_LDO_32", "R_386_TLS_IE_32", "R_386_TLS_LE_32", "R_386_TLS_DTPMOD32",
        "R_386_TLS_DTPOFF32", "R_386_TLS_TPOFF32", "R_386_SIZE32", "R_386_TLS_GOTDESC", "R_386_TLS_DESC_CALL",
        "R_386_TLS_DESC", "R_386_IRELATIVE", "R_386_GOT32X"
    };
    static const char digits[] = "0123456789";
    char tmp[12];
    int n = 0, k = 5;

    if(type < sizeof(names) / sizeof(names[0]) && names[type]) return names[type];
    memcpy(buf, "type ", 5);
    do { tmp[n++] = digits[type % 10]; type /= 10; } while(type && n < 11);
    while(n) buf[k++] = tmp[--n];
    buf[k] = 0;
    return buf;
}
