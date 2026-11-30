/*
SurfOS C toolchain: nm's listing
----------------------
File: nmlist.c  Date: 11/22/26
----------------------
nm.h says what is written. The file is read through elf_open(), which refuses anything that is
not sound, so this walks the symbols without a check of its own; an archive's members go
through ar_next(). Written from the ELF specification and nm's manual page.
*/

#include <stdlib.h>
#include <string.h>
#include "nm.h"
#include "ar.h"

struct line {
    const char *name;
    u32 value, index;
    char letter;
};

static int by_name(const void *a, const void *b) {
    const struct line *x = a, *y = b;
    int c = strcmp(x->name, y->name);

    if(c) return c;
    return x->index < y->index ? -1 : x->index > y->index;
}

static int undefined_letter(char c) {
    return c == 'U' || c == 'w' || c == 'v';
}

static int by_value(const void *a, const void *b) {
    const struct line *x = a, *y = b;
    int ux = undefined_letter(x->letter), uy = undefined_letter(y->letter);

    if(ux != uy) return uy - ux;
    if(x->value != y->value) return x->value < y->value ? -1 : 1;
    return by_name(a, b);
}

/* a section GNU nm takes for debug information by its name, as it was seen to: .debug*, .zdebug*, .stab*,
   .line and .gnu.linkonce.wi.* (.comment, .note.* and .gnu.debuglink are not) */
static int debug_name(const char *name) {
    return !strncmp(name, ".debug", 6) || !strncmp(name, ".zdebug", 7) || !strncmp(name, ".stab", 5) ||
           !strcmp(name, ".line") || !strncmp(name, ".gnu.linkonce.wi.", 17);
}

static char letter_of(const struct elf_view *v, const struct elf_sym *s) {
    struct elf_sec sec;
    char c;

    if(s->shndx == SHN_UNDEF) {
        if(s->bind == STB_WEAK) return s->type == STT_OBJECT ? 'v' : 'w';
        return 'U';
    }
    if(s->shndx == SHN_COMMON) return 'C';
    if(s->type == STT_GNU_IFUNC) return 'i';            /* an indirect function: local, global or weak */
    if(s->bind == STB_WEAK) return s->type == STT_OBJECT ? 'V' : 'W';
    if(s->shndx == SHN_ABS) c = 'A';
    else {
        /* in GNU nm's order (measured on sections of every right and name): code first, loaded or not, then
           zeroes whatever their rights (read-only zeroes are "b", not "r"); of what a program does not load,
           debug information is "N" for a local symbol too, anything that may be written is "?", the rest "n" */
        elf_sec(v, s->shndx, &sec);
        if(sec.flags & SHF_EXECINSTR) c = 'T';
        else if(sec.type == SHT_NOBITS) c = 'B';
        else if(!(sec.flags & SHF_ALLOC)) {
            if(debug_name(sec.name)) return 'N';
            if(sec.flags & SHF_WRITE) return '?';
            c = 'N';
        }
        else if(!(sec.flags & SHF_WRITE)) c = 'R';
        else c = 'D';
    }
    return s->bind == STB_LOCAL ? (char)(c + ('a' - 'A')) : c;
}

static int list_elf(const struct nm_opts *o, const char *name, const void *data, size_t len, struct tc_buf *out,
                    struct tc_diag *d) {
    static const char hex[] = "0123456789abcdef";
    struct elf_view v;
    struct elf_sym s;
    struct line *lines;
    u32 i, n = 0;
    char text[10];
    int k;

    if(elf_open(&v, name, data, len, d)) return 1;
    if(v.nsym <= 1) {
        elf_say(d, TC_NOTE, name, "no symbols");
        return 0;
    }
    lines = tc_malloc((size_t)v.nsym * sizeof(*lines));         /* nsym is at most the file's size / 16 */
    if(!lines) {
        tc_say(d, TC_FATAL, NULL, 0, "out of memory");
        return 2;
    }
    for(i = 1; i < v.nsym; i++) {
        elf_sym(&v, i, &s);
        if(s.type == STT_SECTION || s.type == STT_FILE || !s.name[0]) continue;
        if(o->externs_only && s.bind == STB_LOCAL) continue;
        lines[n].letter = letter_of(&v, &s);
        if(o->undefined_only && !undefined_letter(lines[n].letter)) continue;
        lines[n].name = s.name;
        lines[n].value = s.shndx == SHN_COMMON ? s.size : s.value;     /* a common symbol's value is its alignment */
        lines[n].index = i;
        n++;
    }
    if(n) qsort(lines, n, sizeof(*lines), o->numeric ? by_value : by_name);
    for(i = 0; i < n; i++) {
        if(undefined_letter(lines[i].letter)) memcpy(text, "        ", 8);
        else for(k = 0; k < 8; k++) text[k] = hex[(lines[i].value >> (28 - 4 * k)) & 15];
        text[8] = ' ';
        text[9] = lines[i].letter;
        tc_buf_put(out, text, 10);
        tc_buf_putc(out, ' ');
        elf_put_name(out, lines[i].name, strlen(lines[i].name));
        tc_buf_putc(out, '\n');
    }
    tc_free(lines);
    return 0;
}

int nm_list(const struct nm_opts *o, const char *name, const void *data, size_t len, int label, struct tc_buf *out,
            struct tc_diag *d) {
    struct ar_reader r;
    struct ar_member m;
    char member[AR_NAME_MAX + 1];
    int got, status = 0, one;

    if(!ar_is_archive(data, len) && !(len >= 8 && !memcmp(data, "!<thin>\n", 8))) {
        if(!elf_is_elf(data, len)) {
            elf_say(d, TC_ERROR, name, "neither an object, a program nor an archive");
            return 1;
        }
        if(label) {
            tc_buf_putc(out, '\n');
            elf_put_name(out, name, strlen(name));
            tc_buf_puts(out, ":\n");
        }
        status = list_elf(o, name, data, len, out, d);
    }
    else {
        if(ar_open(&r, name, data, len, d)) return 1;
        while((got = ar_next(&r, &m, d)) > 0) {
            if(m.kind != AR_FILE || !elf_is_elf(m.data, m.size)) continue;      /* a text file has no symbols */
            memcpy(member, m.name, m.name_len);
            member[m.name_len] = 0;
            tc_buf_putc(out, '\n');
            elf_put_name(out, m.name, m.name_len);
            tc_buf_puts(out, ":\n");
            one = list_elf(o, member, m.data, m.size, out, d);
            if(one == 2) return 2;
            if(one) status = 1;
        }
        if(got < 0) return 1;
    }
    if(status != 2 && out->failed) {
        tc_say(d, TC_FATAL, NULL, 0, "out of memory");
        return 2;
    }
    return status;
}
