/*
SurfOS C toolchain: the assembler
----------------------
File: as.c      Date: 11/22/26
----------------------
as_run(): the text a statement at a time. A statement ends at a newline or a ';'. Comments go
here, before anything parses: a '#' to the end of its line and C's comments, but never inside a
string or after the quote of a character constant. What is left is labels (name: or a number:),
then a directive, an assignment or an instruction, each in a file of its own (as.h).

Line numbers are the text's own, and a preprocessor's markers are obeyed (# 12 "file.S"), so a
message names the line someone wrote. GCC's compiler brackets inline assembly with #APP and
#NO_APP and names the C line inside: after #NO_APP the lines count as the text's again.

Nothing here prints, exits or keeps anything between runs: all that a run allocates hangs off its
struct as and goes in as_free(), whatever happened.
*/

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "as.h"

#define AS_FILES_MAX 64         /* file names from line markers; later ones keep the last name */

/* --- messages and memory ------------------------------------------------------------------ */

static void say(struct as *a, int kind, int file, int line, const char *fmt, va_list ap) {
    const char *name = file >= 0 && file < a->nfiles ? a->files[file] : NULL;

    tc_vsay(a->d, kind, name, line, fmt, ap);
    if(tc_too_many(a->d)) a->stop = 1;
}

void as_err(struct as *a, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    say(a, TC_ERROR, a->file, a->line, fmt, ap);
    va_end(ap);
}

void as_err_at(struct as *a, int file, int line, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    say(a, TC_ERROR, file, line, fmt, ap);
    va_end(ap);
}

void as_warn(struct as *a, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    say(a, TC_WARNING, a->file, a->line, fmt, ap);
    va_end(ap);
}

void as_warn_at(struct as *a, int file, int line, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    say(a, TC_WARNING, file, line, fmt, ap);
    va_end(ap);
}

void as_nomem(struct as *a) {
    if(!a->d->fatal) tc_say(a->d, TC_FATAL, a->nfiles ? a->files[0] : NULL, 0, "out of memory");
    a->stop = 1;
}

void *as_alloc(struct as *a, size_t n) {
    void *p = tc_malloc(n);

    if(!p) as_nomem(a);
    return p;
}

/* Room for need elements of elem bytes in the array p, which has *cap: the array, moved if it had to be, or
   NULL (said) with p as it was. */
void *as_grow(struct as *a, void *p, long *cap, long need, size_t elem) {
    long max = (long)(0x7ffffffful / elem), ncap;
    void *q;

    if(need <= *cap) return p;
    if(need > max) { as_nomem(a); return NULL; }
    ncap = *cap < 8 ? 8 : *cap;
    while(ncap < need) ncap = ncap > max / 2 ? max : ncap * 2;
    q = tc_realloc(p, (size_t)ncap * elem);
    if(!q) { as_nomem(a); return NULL; }
    *cap = ncap;
    return q;
}

/* A number for a message: decimal while it fits 32 bits, hexadecimal beyond, so that no 64-bit division is
   needed to print it. */
void as_fmt(char *buf, as_val v) {
    as_uval u = (as_uval)v;

    if(v >= -2147483647 - 1 && v <= 2147483647) snprintf(buf, 24, "%ld", (long)v);
    else snprintf(buf, 24, "0x%lx%08lx", (unsigned long)(u >> 32) & 0xfffffffful, (unsigned long)u & 0xfffffffful);
}

int as_fits(as_val v, int size) {
    if(size == 1) return v >= -128 && v <= 255;
    if(size == 2) return v >= -32768 && v <= 65535;
    if(size == 4) return v >= -2147483647 - 1 && v <= 2147483647 + (as_val)2147483647 + 1;
    return 1;
}

void as_le(unsigned char *b, as_val v, int size) {
    as_uval u = (as_uval)v;
    int i;

    for(i = 0; i < size; i++) {
        b[i] = (unsigned char)(u & 0xff);
        u >>= 8;
    }
}

const char *as_skip(const char *p) {
    while(*p == ' ' || *p == '\t' || *p == '\r' || *p == '\f' || *p == '\v') p++;
    return p;
}

int as_at_end(const char *p) {
    return !*as_skip(p);
}

int as_isname0(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '.';
}

int as_isname(int c) {
    return as_isname0(c) || (c >= '0' && c <= '9') || c == '$';
}

/* --- the text into statements ------------------------------------------------------------- */

/* The number of name[0..len) among the files, added if it is new and there is room; the file at hand if not. */
static int file_number(struct as *a, const char *name, size_t len) {
    char **q;
    long cap = a->cfiles;
    int i;

    for(i = 0; i < a->nfiles; i++)
        if(a->files[i] && strlen(a->files[i]) == len && !memcmp(a->files[i], name, len)) return i;
    if(a->nfiles >= AS_FILES_MAX) return a->file;
    q = as_grow(a, a->files, &cap, a->nfiles + 1, sizeof(*a->files));
    if(!q) return a->file;
    a->files = q;
    a->cfiles = (int)cap;
    a->files[a->nfiles] = tc_strndup(name, len);
    if(!a->files[a->nfiles]) { as_nomem(a); return a->file; }
    return a->nfiles++;
}

/* A '#' that starts a line, at p: a marker (# 12 "file"), #NO_APP, or only a comment. */
static void marker(struct as *a, const char *p, const char *end) {
    const char *name;
    long n = 0;
    int digits = 0;

    p++;
    if(end - p >= 6 && !memcmp(p, "NO_APP", 6)) {
        a->lineno = a->phys;
        a->file = 0;
        return;
    }
    while(p < end && (*p == ' ' || *p == '\t')) p++;
    while(p < end && *p >= '0' && *p <= '9') {
        if(n < 100000000) n = n * 10 + (*p - '0');
        digits++;
        p++;
    }
    if(!digits) return;
    while(p < end && (*p == ' ' || *p == '\t')) p++;
    if(p >= end || *p != '"') return;
    name = ++p;
    while(p < end && *p != '"' && *p != '\n') p++;
    if(p >= end || *p != '"' || p == name) return;      /* # 0 "" 2 ends GCC's bracket: #NO_APP follows */
    a->file = file_number(a, name, (size_t)(p - name));
    a->lineno = (int)n - 1;                             /* the newline that ends this line makes it n */
}

/* The next statement into a->stmt, a 0 after it: 1, or 0 when the text has ended. */
static int read_stmt(struct as *a) {
    const char *p = a->p, *end = a->end;
    int any = 0, bol = a->bol, nul = 0, c;

    a->stmt.len = 0;
    a->line = a->lineno;
    if(p >= end) return 0;
    for(;;) {
        if(p >= end) { a->bol = 1; break; }
        c = (unsigned char)*p;
        if(c == '\n') {
            p++;
            a->lineno++;
            a->phys++;
            a->bol = 1;
            break;
        }
        if(c == ';') {
            p++;
            a->bol = 0;
            break;
        }
        if(c == '/' && end - p >= 2 && p[1] == '*') {
            int file0 = a->file, line0 = a->lineno;

            p += 2;
            for(;;) {
                if(p >= end) { as_err_at(a, file0, line0, "a comment that never ends"); break; }
                if(*p == '*' && end - p >= 2 && p[1] == '/') { p += 2; break; }
                if(*p == '\n') { a->lineno++; a->phys++; }
                p++;
            }
            tc_buf_putc(&a->stmt, ' ');
            continue;
        }
        if(c == '#') {
            if(bol && !any) marker(a, p, end);
            while(p < end && *p != '\n') p++;
            continue;
        }
        if(!any && c != ' ' && c != '\t' && c != '\r' && c != '\f' && c != '\v') {
            any = 1;
            a->line = a->lineno;
        }
        if(c == '"') {
            tc_buf_putc(&a->stmt, c);
            p++;
            while(p < end && *p != '"' && *p != '\n') {
                if(*p == '\\' && end - p >= 2 && p[1] != '\n') tc_buf_putc(&a->stmt, *p++);
                if(!*p) nul = 1;
                tc_buf_putc(&a->stmt, *p ? *p : ' ');
                p++;
            }
            if(p < end && *p == '"') tc_buf_putc(&a->stmt, *p++);      /* a string cut by its line is said later */
            continue;
        }
        if(c == '\'') {                                 /* 'c: the next character is no comment and no quote */
            tc_buf_putc(&a->stmt, c);
            p++;
            if(p < end && *p == '\\' && end - p >= 2 && p[1] != '\n') tc_buf_putc(&a->stmt, *p++);
            if(p < end && *p != '\n') {
                if(!*p) nul = 1;
                tc_buf_putc(&a->stmt, *p ? *p : ' ');
                p++;
            }
            continue;
        }
        if(!c) { nul = 1; c = ' '; }
        tc_buf_putc(&a->stmt, c);
        p++;
    }
    a->p = p;
    if(tc_buf_terminate(&a->stmt)) { as_nomem(a); return 0; }
    if(nul) {
        as_err(a, "a NUL byte in the text");
        a->stmt.len = 0;
        a->stmt.p[0] = 0;
    }
    return 1;
}

static void label(struct as *a, const char *name, size_t len) {
    struct as_sym *s;

    if(len == 1 && name[0] == '.') { as_err(a, "`.' cannot be a label"); return; }
    s = as_sym_get(a, name, len);
    if(s) as_sym_define(a, s);
}

static void do_stmt(struct as *a) {
    const char *p = a->stmt.p, *s, *q;

    while(!a->stop) {
        p = as_skip(p);
        if(!*p) return;
        if(*p >= '0' && *p <= '9') {                    /* 1: */
            as_val n = 0;

            for(q = p; *q >= '0' && *q <= '9'; q++)
                if(n < 1000000000) n = n * 10 + (*q - '0');
            q = as_skip(q);
            if(*q != ':') { as_err(a, "a statement cannot start with a number"); return; }
            if(n >= 1000000000) { as_err(a, "a numeric label over 999999999"); return; }
            as_num_label(a, n);
            p = q + 1;
            continue;
        }
        if(!as_isname0((unsigned char)*p)) {
            if(*p > ' ' && *p < 127) as_err(a, "a statement cannot start with `%c'", *p);
            else as_err(a, "a statement cannot start with the byte 0x%02x", (unsigned char)*p);
            return;
        }
        s = p;
        while(as_isname((unsigned char)*p)) p++;
        q = as_skip(p);
        if(*q == ':') {
            label(a, s, (size_t)(p - s));
            p = q + 1;
            continue;
        }
        if(*q == '=' && q[1] != '=') {
            as_assign(a, s, (size_t)(p - s), q + 1);
            return;
        }
        if(*s == '.') as_directive(a, s, (size_t)(p - s), p);
        else as_insn(a, s, (size_t)(p - s), p);
        return;
    }
}

/* --- a run -------------------------------------------------------------------------------- */

static void as_free(struct as *a) {
    long i;

    for(i = 0; i < a->nsec; i++) {
        struct as_sec *s = a->sec[i];

        tc_free(s->name);
        tc_buf_free(&s->data);
        tc_free(s->ins);
        tc_free(s->fix);
        tc_free(s->rel);
        tc_free(s->grow);
        tc_free(s);
    }
    tc_free(a->sec);
    for(i = 0; i < a->nsym; i++) {
        tc_free(a->sym[i]->name);
        tc_free(a->sym[i]);
    }
    tc_free(a->sym);
    tc_free(a->num);
    for(i = 0; i < a->nfiles; i++) tc_free(a->files[i]);
    tc_free(a->files);
    tc_free(a->hsym.slot);
    tc_free(a->hsec.slot);
    tc_free(a->hop.slot);
    tc_buf_free(&a->stmt);
    tc_buf_free(&a->str);
    tc_buf_free(&a->symtab);
    tc_buf_free(&a->strtab);
    tc_buf_free(&a->shstr);
}

/* The files' first name, the three sections every object has, and where each instruction's rows start. */
static void as_start(struct as *a, const struct as_opts *o) {
    long cap = 0, i;

    a->files = as_grow(a, NULL, &cap, 1, sizeof(*a->files));
    if(!a->files) return;
    a->cfiles = (int)cap;
    a->files[0] = NULL;
    a->nfiles = 1;
    if(o && o->name && o->name[0]) {
        a->files[0] = tc_strdup(o->name);
        if(!a->files[0]) { as_nomem(a); return; }
        a->name = a->files[0];
    }
    if(as_sec_get(a, ".text", 5, 0, 0, 0, 0) != 0 || as_sec_get(a, ".data", 5, 0, 0, 0, 0) != 1 ||
       as_sec_get(a, ".bss", 4, 0, 0, 0, 0) != 2) return;
    a->cur = a->prev = 0;
    for(i = 0; i < as_noptab && !a->stop; i++)
        if(i == 0 || strcmp(as_optab[i].name, as_optab[i - 1].name)) as_hash_add(a, &a->hop, H_OP, i);
}

int as_run(const struct as_opts *o, const char *text, size_t len, struct tc_buf *out, struct tc_diag *d) {
    struct as a;
    size_t start = out->len;
    int errors = d->errors, status;

    if(!text) {
        text = "";
        len = 0;
    }
    memset(&a, 0, sizeof(a));
    a.d = d;
    a.p = text;
    a.end = text + len;
    a.lineno = a.phys = 1;
    a.bol = 1;
    tc_buf_init(&a.stmt);
    tc_buf_init(&a.str);
    tc_buf_init(&a.symtab);
    tc_buf_init(&a.strtab);
    tc_buf_init(&a.shstr);
    as_start(&a, o);
    if(!a.stop && len > TC_FILE_MAX) {
        a.line = 0;
        as_err(&a, "the text is over %lu MB", (unsigned long)(TC_FILE_MAX >> 20));
        a.stop = 1;
    }
    while(!a.stop && read_stmt(&a)) do_stmt(&a);
    if(!a.stop && d->errors == errors) as_finish(&a, out);
    as_free(&a);
    if(d->fatal || out->failed) status = 2;
    else status = d->errors != errors ? 1 : 0;
    if(status && !out->failed) out->len = start;        /* no half an object */
    return status;
}
