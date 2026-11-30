/*
SurfOS C toolchain: reading and writing archives
----------------------
File: archive.c Date: 11/22/26
----------------------
ar.h says what the format is and what is promised. The reader never moves backwards: a member's
size is held against what is left before anything else of it is believed, so a damaged archive
ends the walk with a message and never loops. The writer makes the same bytes GNU's ar makes in
its deterministic mode (ar rcsD) for the same members, which tests/host/test_ld.c holds it to.

Written from the format's description in the System V and BSD manuals (ar(4), ar(5)) and from what
GNU's ar writes, looked at with od. No other tool's source was read for it.
*/

#include <stdio.h>
#include <string.h>
#include "ar.h"

/* --- reading ------------------------------------------------------------------------------ */

int ar_is_archive(const void *data, size_t len) {
    return len >= AR_MAGIC_LEN && !memcmp(data, AR_MAGIC, AR_MAGIC_LEN);
}

static void say(struct tc_diag *d, const char *file, const char *fmt, ...) TC_PRINTF(3, 4);

static void say(struct tc_diag *d, const char *file, const char *fmt, ...) {
    va_list ap;

    if(!d) return;
    va_start(ap, fmt);
    elf_vsay(d, TC_ERROR, file, fmt, ap);               /* a member's name in it is written without its controls */
    va_end(ap);
}

int ar_open(struct ar_reader *r, const char *file, const void *data, size_t len, struct tc_diag *d) {
    memset(r, 0, sizeof(*r));
    r->file = file;
    r->data = data;
    r->len = len;
    if(len > LD_INPUT_MAX) {
        say(d, file, "the archive is larger than %lu MB", (unsigned long)(LD_INPUT_MAX >> 20));
        return 1;
    }
    if(len >= 8 && !memcmp(data, "!<thin>\n", 8)) {
        say(d, file, "a thin archive, which only names its members: not supported");
        return 1;
    }
    if(!ar_is_archive(data, len)) {
        say(d, file, "not an archive");
        return 1;
    }
    r->pos = AR_MAGIC_LEN;
    return 0;
}

/* The number in the n characters at p: digits of the base, then spaces to the end. All spaces is 0.
   -1 when it is anything else, or does not fit 32 bits. */
static int field(const unsigned char *p, int n, unsigned base, u32 *out) {
    u32 v = 0;
    int i = 0;

    while(i < n && p[i] >= '0' && p[i] < '0' + base) {
        unsigned digit = (unsigned)(p[i] - '0');

        if(v > (U32_MAX - digit) / base) return -1;
        v = v * base + digit;
        i++;
    }
    while(i < n) if(p[i++] != ' ') return -1;
    *out = v;
    return 0;
}

static int all_spaces(const unsigned char *p, int n) {
    while(n > 0) if(p[--n] != ' ') return 0;
    return 1;
}

static int is_symdef(const char *name, size_t len) {
    return (len == 9 && !memcmp(name, "__.SYMDEF", 9)) || (len == 16 && !memcmp(name, "__.SYMDEF SORTED", 16));
}

int ar_next(struct ar_reader *r, struct ar_member *m, struct tc_diag *d) {
    const unsigned char *h;
    size_t left = r->len - r->pos, len;
    unsigned long at = (unsigned long)r->pos;
    u32 size, n;

    if(!left) return 0;
    if(left == 1 && r->data[r->pos] == '\n') return 0;          /* a pad that some tools leave after the last member */
    if(left < AR_HDR) {
        say(d, r->file, "the archive ends inside a member's header (byte %lu)", at);
        return -1;
    }
    h = r->data + r->pos;
    if(h[58] != '`' || h[59] != '\n') {
        say(d, r->file, "no member header where one should be (byte %lu): the archive is damaged", at);
        return -1;
    }
    if(field(h + 48, 10, 10, &size)) {
        say(d, r->file, "the member at byte %lu has no size that can be read", at);
        return -1;
    }
    if(size > left - AR_HDR) {
        say(d, r->file, "the member at byte %lu says %lu bytes, and %lu are left", at, size, (unsigned long)(left - AR_HDR));
        return -1;
    }
    memset(m, 0, sizeof(*m));
    m->kind = AR_FILE;
    m->hdr = r->pos;
    m->data = h + AR_HDR;
    m->size = size;
    if(field(h + 16, 12, 10, &m->date)) m->date = 0;            /* nothing depends on these four: a field that */
    if(field(h + 28, 6, 10, &m->uid)) m->uid = 0;               /* cannot be read is 0 */
    if(field(h + 34, 6, 10, &m->gid)) m->gid = 0;
    if(field(h + 40, 8, 8, &m->mode)) m->mode = 0;
    r->pos += AR_HDR + size;
    if((size & 1) && r->pos < r->len) r->pos++;                 /* the pad to an even place */

    if(h[0] == '/') {
        if(all_spaces(h + 1, 15)) {
            m->kind = AR_INDEX;
            m->name = "/";
            m->name_len = 1;
            return 1;
        }
        if(h[1] == '/' && all_spaces(h + 2, 14)) {
            m->kind = AR_NAMES;
            m->name = "//";
            m->name_len = 2;
            r->names = m->data;
            r->names_len = m->size;
            return 1;
        }
        if(!memcmp(h, "/SYM64/", 7) && all_spaces(h + 7, 9)) {
            m->kind = AR_INDEX;
            m->name = "/SYM64/";
            m->name_len = 7;
            return 1;
        }
        if(field(h + 1, 15, 10, &n) || h[1] == ' ' || !r->names || n >= r->names_len) {
            say(d, r->file, "the member at byte %lu has a name that is not in the archive's name table", at);
            return -1;
        }
        m->name = (const char *)r->names + n;
        for(len = 0; n + len < r->names_len && m->name[len] != '\n' && m->name[len] != 0; len++) ;
        if(len && m->name[len - 1] == '/') len--;
    }
    else if(h[0] == '#' && h[1] == '1' && h[2] == '/') {        /* BSD: the name is the first n bytes */
        if(field(h + 3, 13, 10, &n) || h[3] == ' ' || n > size) {
            say(d, r->file, "the member at byte %lu has a name longer than the member", at);
            return -1;
        }
        m->name = (const char *)m->data;
        m->data += n;
        m->size -= n;
        for(len = n; len && m->name[len - 1] == 0; len--) ;
    }
    else {
        m->name = (const char *)h;
        for(len = 16; len && h[len - 1] == ' '; len--) ;
        if(len && h[len - 1] == '/') len--;
    }
    if(!len || len > AR_NAME_MAX) {
        say(d, r->file, len ? "the member at byte %lu has a name of more than %d characters"
                            : "the member at byte %lu has no name", at, AR_NAME_MAX);
        return -1;
    }
    m->name_len = len;
    if(is_symdef(m->name, len)) m->kind = AR_INDEX;
    return 1;
}

int ar_name_is(const struct ar_member *m, const char *name) {
    size_t n = strlen(name);

    return n == m->name_len && !memcmp(m->name, name, n);
}

int ar_name_safe(const char *name, size_t len) {
    size_t i;

    if(!len || len > AR_NAME_MAX) return 0;
    if(name[0] == '.' && (len == 1 || (len == 2 && name[1] == '.'))) return 0;
    for(i = 0; i < len; i++) {
        unsigned char c = (unsigned char)name[i];

        if(c < 32 || c == 127 || c == '/' || c == '\\') return 0;
    }
    return elf_name_plain(name, len);                   /* no C1 control either, and nothing that is not UTF-8 */
}

const char *ar_base_name(const char *path) {
    const char *s = strrchr(path, '/');

    return s ? s + 1 : path;
}

int ar_sym_indexed(const struct elf_sym *s) {
    return s->bind != STB_LOCAL && s->shndx != SHN_UNDEF && s->name[0];
}

/* --- writing ------------------------------------------------------------------------------ */

/* v in digits of the base, then spaces up to width characters (a value too long for its field is cut at the
   field's end, which the sizes this file writes never reach) */
static void put_field(struct tc_buf *out, u32 v, unsigned base, int width) {
    char digits[12], text[16];
    int n = 0, k = 0;

    do { digits[n++] = (char)('0' + v % base); v /= base; } while(v);
    while(n && k < width) text[k++] = digits[--n];
    while(k < width) text[k++] = ' ';
    tc_buf_put(out, text, (size_t)width);
}

static void put_be32(struct tc_buf *out, u32 v) {
    unsigned char c[4];

    c[0] = (unsigned char)((v >> 24) & 0xff);
    c[1] = (unsigned char)((v >> 16) & 0xff);
    c[2] = (unsigned char)((v >> 8) & 0xff);
    c[3] = (unsigned char)(v & 0xff);
    tc_buf_put(out, c, 4);
}

/* a header: the 16 characters of the name's field, the member's four numbers (the "//" member has none: it is
   NULL), the size */
static void put_header(struct tc_buf *out, const char *name16, const struct ar_item *it, u32 size) {
    tc_buf_put(out, name16, 16);
    if(it) {
        put_field(out, it->date, 10, 12);
        put_field(out, it->uid > 999999ul ? 0 : it->uid, 10, 6);
        put_field(out, it->gid > 999999ul ? 0 : it->gid, 10, 6);
        put_field(out, it->mode & 077777777ul, 8, 8);
    }
    else tc_buf_put(out, "                                ", 32);
    put_field(out, size, 10, 10);
    tc_buf_put(out, "`\n", 2);
}

static int name_writable(const char *name, size_t len) {
    size_t i;

    if(!len || len > AR_NAME_MAX) return 0;
    for(i = 0; i < len; i++) if(name[i] == '/' || name[i] == '\n' || name[i] == 0) return 0;
    return 1;
}

/* 1 when the member is an object whose symbols go into the index, with v open on it */
static int indexed_object(const struct ar_item *it, struct elf_view *v) {
    return elf_is_elf(it->data, it->size) && !elf_open(v, "", it->data, it->size, NULL) && v->type == ET_REL;
}

int ar_write(const struct ar_item *items, size_t n, struct tc_buf *out, struct tc_diag *d) {
    static const struct ar_item zero = { NULL, 0, NULL, 0, 0, 0, 0, 0 };
    struct elf_view v;
    struct elf_sym s;
    u32 nsyms = 0, symbytes = 0, longbytes = 0, index_size, long_size, pos, i, off;
    size_t k;
    char name16[16];

    if(n > AR_MEMBERS_MAX) {
        say(d, NULL, "more than %d members", AR_MEMBERS_MAX);
        return 1;
    }
    for(k = 0; k < n; k++) {
        const struct ar_item *it = &items[k];

        if(!name_writable(it->name, it->name_len)) {
            say(d, NULL, "a member's name is empty, has a / in it or is longer than %d characters", AR_NAME_MAX);
            return 1;
        }
        if(it->size > LD_INPUT_MAX) {
            say(d, NULL, "%.*s: larger than %lu MB", (int)it->name_len, it->name, (unsigned long)(LD_INPUT_MAX >> 20));
            return 1;
        }
        if(it->name_len > 15) longbytes += (u32)it->name_len + 2;
        if(d && elf_is_elf(it->data, it->size) && !indexed_object(it, &v)) {
            /* an ELF file that the index will not have: said, since a linker will not find its symbols */
            char why[160], name[AR_NAME_MAX + 1];

            memcpy(name, it->name, it->name_len);
            name[it->name_len] = 0;
            if(!elf_why_not(it->data, it->size, why, sizeof(why))) snprintf(why, sizeof(why), "not an object (a program, or a shared library)");
            elf_say(d, TC_WARNING, name, "left out of the index: %s", why);
        }
        if(indexed_object(it, &v)) {
            for(i = 1; i < v.nsym; i++) {
                elf_sym(&v, i, &s);
                if(!ar_sym_indexed(&s)) continue;
                nsyms++;
                symbytes += (u32)strlen(s.name) + 1;    /* all inside one member: far below 32 bits */
            }
        }
        if(nsyms > 0x1000000ul || symbytes > 0x10000000ul) {
            say(d, NULL, "more symbols than an archive's index holds");
            return 1;
        }
    }
    index_size = nsyms ? 4 + 4 * nsyms + symbytes : 0;
    index_size += index_size & 1;
    long_size = longbytes + (longbytes & 1);

    pos = AR_MAGIC_LEN;
    if(index_size) pos += AR_HDR + index_size;
    if(long_size) pos += AR_HDR + long_size;
    tc_buf_put(out, AR_MAGIC, AR_MAGIC_LEN);

    if(index_size) {
        memcpy(name16, "/               ", 16);
        put_header(out, name16, &zero, index_size);
        put_be32(out, nsyms);
        off = pos;
        for(k = 0; k < n; k++) {                        /* each symbol's member, by the place of its header */
            if(indexed_object(&items[k], &v)) {
                for(i = 1; i < v.nsym; i++) {
                    elf_sym(&v, i, &s);
                    if(ar_sym_indexed(&s)) put_be32(out, off);
                }
            }
            if(off > TC_BUF_MAX) break;                 /* too large: the buffer says so below */
            off += AR_HDR + (u32)items[k].size + ((u32)items[k].size & 1);
        }
        for(k = 0; k < n; k++) {
            if(!indexed_object(&items[k], &v)) continue;
            for(i = 1; i < v.nsym; i++) {
                elf_sym(&v, i, &s);
                if(ar_sym_indexed(&s)) tc_buf_put(out, s.name, strlen(s.name) + 1);
            }
        }
        if((4 + 4 * nsyms + symbytes) & 1) tc_buf_putc(out, 0);
    }
    if(long_size) {
        memcpy(name16, "//              ", 16);
        put_header(out, name16, NULL, long_size);
        for(k = 0; k < n; k++) {
            if(items[k].name_len <= 15) continue;
            tc_buf_put(out, items[k].name, items[k].name_len);
            tc_buf_put(out, "/\n", 2);
        }
        if(longbytes & 1) tc_buf_putc(out, '\n');
    }
    off = 0;                                            /* now: the next long name's place in "//" */
    for(k = 0; k < n; k++) {
        const struct ar_item *it = &items[k];

        memset(name16, ' ', 16);
        if(it->name_len <= 15) {
            memcpy(name16, it->name, it->name_len);
            name16[it->name_len] = '/';
        }
        else {                                          /* "/" and its place in "//" */
            char digits[12];
            int nd = 0, at = 1;
            u32 place = off;

            do { digits[nd++] = (char)('0' + place % 10); place /= 10; } while(place);
            name16[0] = '/';
            while(nd) name16[at++] = digits[--nd];
            off += (u32)it->name_len + 2;
        }
        put_header(out, name16, it, (u32)it->size);
        tc_buf_put(out, it->data, it->size);
        if(it->size & 1) tc_buf_putc(out, '\n');
        if(out->failed) break;
    }
    if(out->failed) {
        if(d) tc_say(d, TC_FATAL, NULL, 0, "out of memory writing the archive, or it would pass %lu MB",
                     (unsigned long)(TC_BUF_MAX >> 20));
        return 2;
    }
    return 0;
}

/* --- what ar does ------------------------------------------------------------------------- */

static void said_line(struct tc_buf *said, const char *what, const char *name) {
    tc_buf_puts(said, what);
    elf_put_name(said, name, strlen(name));
    tc_buf_putc(said, '\n');
}

static int same_name(const struct ar_item *it, const char *name) {
    size_t n = strlen(name);

    return n == it->name_len && !memcmp(it->name, name, n);
}

int ar_update(int op, const char *file, const void *old, size_t old_len, const struct ar_file *files, int nfiles,
              int verbose, struct tc_buf *out, struct tc_buf *said, struct tc_diag *d) {
    struct ar_reader r;
    struct ar_member m;
    struct ar_item *v = NULL, *grown;
    size_t n = 0, cap = 0, k;
    int i, status = 0, got;

    if(old) {
        if(ar_open(&r, file, old, old_len, d)) return 1;
        while((got = ar_next(&r, &m, d)) > 0) {
            if(m.kind != AR_FILE) continue;             /* "/" and "//" are made again */
            if(n == cap) {
                if(n >= AR_MEMBERS_MAX) {
                    say(d, file, "more than %d members", AR_MEMBERS_MAX);
                    tc_free(v);
                    return 1;
                }
                cap = cap ? cap * 2 : 64;
                grown = tc_realloc(v, cap * sizeof(*v));
                if(!grown) goto nomem;
                v = grown;
            }
            v[n].name = m.name;
            v[n].name_len = m.name_len;
            v[n].data = m.data;
            v[n].size = m.size;
            v[n].date = m.date;
            v[n].uid = m.uid;
            v[n].gid = m.gid;
            v[n].mode = m.mode;
            n++;
        }
        if(got < 0) {
            tc_free(v);
            return 1;
        }
    }
    for(i = 0; i < nfiles; i++) {
        const char *name = files[i].name;

        for(k = 0; k < n; k++) if(same_name(&v[k], name)) break;
        if(op == AR_OP_DELETE) {
            if(k == n) {
                say(d, file, "no member %s", name);
                status = 1;
                continue;
            }
            memmove(&v[k], &v[k + 1], (n - k - 1) * sizeof(*v));
            n--;
            if(verbose && said) said_line(said, "d - ", name);
            continue;
        }
        if(op != AR_OP_REPLACE) continue;
        if(k == n) {
            if(n == cap) {
                if(n >= AR_MEMBERS_MAX) {
                    say(d, file, "more than %d members", AR_MEMBERS_MAX);
                    tc_free(v);
                    return 1;
                }
                cap = cap ? cap * 2 : 64;
                grown = tc_realloc(v, cap * sizeof(*v));
                if(!grown) goto nomem;
                v = grown;
            }
            n++;
            if(verbose && said) said_line(said, "a - ", name);
        }
        else if(verbose && said) said_line(said, "r - ", name);
        v[k].name = name;
        v[k].name_len = strlen(name);
        v[k].data = files[i].data;
        v[k].size = files[i].len;
        v[k].date = v[k].uid = v[k].gid = 0;
        v[k].mode = 0644;
    }
    if(!status) status = ar_write(v, n, out, d);
    tc_free(v);
    if(!status && said && said->failed) goto nomem2;
    return status;

nomem:
    tc_free(v);
nomem2:
    if(d) tc_say(d, TC_FATAL, NULL, 0, "out of memory");
    return 2;
}

int ar_pick_init(struct ar_pick *p, const char *const *names, int n) {
    p->names = names;
    p->n = n;
    p->hit = NULL;
    if(n <= 0) return 0;
    p->hit = tc_malloc((size_t)n);
    if(!p->hit) return 2;
    memset(p->hit, 0, (size_t)n);
    return 0;
}

int ar_pick_take(struct ar_pick *p, const struct ar_member *m) {
    int i;

    if(m->kind != AR_FILE) return 0;
    if(p->n <= 0) return 1;
    for(i = 0; i < p->n; i++) {
        if(!p->hit[i] && ar_name_is(m, p->names[i])) {
            p->hit[i] = 1;
            return 1;
        }
    }
    return 0;
}

int ar_pick_done(struct ar_pick *p, const char *file, struct tc_diag *d) {
    int i, status = 0;

    for(i = 0; i < p->n; i++) {
        if(p->hit && !p->hit[i]) {
            say(d, file, "no member %s", p->names[i]);
            status = 1;
        }
    }
    tc_free(p->hit);
    p->hit = NULL;
    return status;
}

/* the date of a member as ls -l would write an old file's: "Jan  1 00:00 1970", in UTC */
static void put_date(struct tc_buf *out, u32 t) {
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    static const unsigned char mdays[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    u32 days = t / 86400ul, secs = t % 86400ul, year = 1970, len;
    unsigned month = 0;

    for(;;) {
        len = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) ? 366 : 365;
        if(days < len) break;
        days -= len;
        year++;
    }
    for(;;) {
        len = mdays[month];
        if(month == 1 && (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))) len = 29;
        if(days < len) break;
        days -= len;
        month++;
    }
    tc_buf_put(out, months + 3 * month, 3);
    tc_buf_printf(out, " %2lu %02lu:%02lu %lu", days + 1, secs / 3600, secs / 60 % 60, year);
}

int ar_list(const char *file, const void *data, size_t len, const char *const *names, int n, int verbose,
            struct tc_buf *out, struct tc_diag *d) {
    struct ar_reader r;
    struct ar_member m;
    struct ar_pick p;
    int got, i;

    if(ar_open(&r, file, data, len, d)) return 1;
    if(ar_pick_init(&p, names, n)) goto nomem;
    while((got = ar_next(&r, &m, d)) > 0) {
        if(!ar_pick_take(&p, &m)) continue;
        if(verbose) {
            for(i = 8; i >= 0; i--) tc_buf_putc(out, (m.mode >> i) & 1 ? "xwr"[i % 3] : '-');
            tc_buf_printf(out, " %lu/%lu %6lu ", m.uid, m.gid, (unsigned long)m.size);
            put_date(out, m.date);
            tc_buf_putc(out, ' ');
        }
        elf_put_name(out, m.name, m.name_len);
        tc_buf_putc(out, '\n');
    }
    if(got < 0) {
        tc_free(p.hit);
        return 1;
    }
    got = ar_pick_done(&p, file, d);
    if(out->failed) goto nomem;
    return got;

nomem:
    if(d) tc_say(d, TC_FATAL, NULL, 0, "out of memory");
    return 2;
}

int ar_print(const char *file, const void *data, size_t len, const char *const *names, int n, int verbose,
             struct tc_buf *out, struct tc_diag *d) {
    struct ar_reader r;
    struct ar_member m;
    struct ar_pick p;
    int got;

    if(ar_open(&r, file, data, len, d)) return 1;
    if(ar_pick_init(&p, names, n)) goto nomem;
    while((got = ar_next(&r, &m, d)) > 0) {
        if(!ar_pick_take(&p, &m)) continue;
        if(verbose) {
            tc_buf_put(out, "\n<", 2);
            elf_put_name(out, m.name, m.name_len);
            tc_buf_put(out, ">\n\n", 3);
        }
        tc_buf_put(out, m.data, m.size);
    }
    if(got < 0) {
        tc_free(p.hit);
        return 1;
    }
    got = ar_pick_done(&p, file, d);
    if(out->failed) goto nomem;
    return got;

nomem:
    if(d) tc_say(d, TC_FATAL, NULL, 0, "out of memory");
    return 2;
}
