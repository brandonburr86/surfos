/*
SurfOS C toolchain: memory, growable bytes and messages for every stage
----------------------
File: tcbuf.c   Date: 11/22/26
----------------------
tc.h says what these are for. There is no system call here but malloc's, and tc_diag_stderr()'s
fprintf: a stage links this file and nothing else of the toolchain's that is not its own.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tc.h"

/* --- memory ------------------------------------------------------------------------------- */

long tc_alloc_live;
long tc_alloc_fail_at;

/* 1 when a test wants this allocation to fail: the n-th, and all after it until the test resets */
static int refused(void) {
    if(tc_alloc_fail_at <= 0) return 0;
    if(tc_alloc_fail_at == 1) return 1;
    tc_alloc_fail_at--;
    return 0;
}

void *tc_malloc(size_t n) {
    void *p;

    if(refused()) return NULL;
    p = malloc(n ? n : 1);
    if(p) tc_alloc_live++;
    return p;
}

void *tc_realloc(void *p, size_t n) {
    void *q;

    if(!p) return tc_malloc(n);
    if(refused()) return NULL;
    q = realloc(p, n ? n : 1);
    return q;
}

void tc_free(void *p) {
    if(!p) return;
    tc_alloc_live--;
    free(p);
}

char *tc_strndup(const char *s, size_t n) {
    char *p = tc_malloc(n + 1);

    if(!p) return NULL;
    memcpy(p, s, n);
    p[n] = 0;
    return p;
}

char *tc_strdup(const char *s) {
    return tc_strndup(s, strlen(s));
}

/* --- growable bytes ----------------------------------------------------------------------- */

void tc_buf_init(struct tc_buf *b) {
    b->p = NULL;
    b->len = b->cap = 0;
    b->failed = 0;
}

void tc_buf_free(struct tc_buf *b) {
    tc_free(b->p);
    tc_buf_init(b);
}

int tc_buf_reserve(struct tc_buf *b, size_t more) {
    size_t want, cap;
    char *p;

    if(b->failed) return -1;
    if(more > TC_BUF_MAX || b->len > TC_BUF_MAX - more) { b->failed = 1; return -1; }
    want = b->len + more;
    if(want <= b->cap) return 0;
    cap = b->cap ? b->cap : 256;
    while(cap < want) cap *= 2;                 /* at most 2 * TC_BUF_MAX, which fits 32 bits */
    p = tc_realloc(b->p, cap);
    if(!p) { b->failed = 1; return -1; }
    b->p = p;
    b->cap = cap;
    return 0;
}

int tc_buf_put(struct tc_buf *b, const void *data, size_t n) {
    if(tc_buf_reserve(b, n)) return -1;
    if(n) memcpy(b->p + b->len, data, n);
    b->len += n;
    return 0;
}

int tc_buf_putc(struct tc_buf *b, int c) {
    if(b->len == b->cap && tc_buf_reserve(b, 1)) return -1;
    if(b->failed) return -1;
    b->p[b->len++] = (char)c;
    return 0;
}

int tc_buf_puts(struct tc_buf *b, const char *s) {
    return tc_buf_put(b, s, strlen(s));
}

int tc_buf_zero(struct tc_buf *b, size_t n) {
    if(tc_buf_reserve(b, n)) return -1;
    if(n) memset(b->p + b->len, 0, n);
    b->len += n;
    return 0;
}

int tc_buf_terminate(struct tc_buf *b) {
    if(tc_buf_reserve(b, 1)) return -1;
    b->p[b->len] = 0;
    return 0;
}

int tc_buf_vprintf(struct tc_buf *b, const char *fmt, va_list ap) {
    va_list again;
    char small[128];
    int n;

    if(b->failed) return -1;
    va_copy(again, ap);
    n = vsnprintf(small, sizeof(small), fmt, ap);
    if(n < 0) { va_end(again); b->failed = 1; return -1; }
    if((size_t)n < sizeof(small)) {
        va_end(again);
        return tc_buf_put(b, small, (size_t)n);
    }
    if(tc_buf_reserve(b, (size_t)n + 1)) { va_end(again); return -1; }
    vsnprintf(b->p + b->len, (size_t)n + 1, fmt, again);        /* its 0 lands in the reserved byte */
    va_end(again);
    b->len += (size_t)n;
    return 0;
}

int tc_buf_printf(struct tc_buf *b, const char *fmt, ...) {
    va_list ap;
    int r;

    va_start(ap, fmt);
    r = tc_buf_vprintf(b, fmt, ap);
    va_end(ap);
    return r;
}

int tc_buf_put16(struct tc_buf *b, unsigned v) {
    unsigned char c[2];

    tc_set16(c, v);
    return tc_buf_put(b, c, 2);
}

int tc_buf_put32(struct tc_buf *b, unsigned long v) {
    unsigned char c[4];

    tc_set32(c, v);
    return tc_buf_put(b, c, 4);
}

unsigned tc_get16(const void *p) {
    const unsigned char *c = p;

    return (unsigned)c[0] | ((unsigned)c[1] << 8);
}

unsigned long tc_get32(const void *p) {
    const unsigned char *c = p;

    return (unsigned long)c[0] | ((unsigned long)c[1] << 8) | ((unsigned long)c[2] << 16) | ((unsigned long)c[3] << 24);
}

void tc_set16(void *p, unsigned v) {
    unsigned char *c = p;

    c[0] = (unsigned char)(v & 0xff);
    c[1] = (unsigned char)((v >> 8) & 0xff);
}

void tc_set32(void *p, unsigned long v) {
    unsigned char *c = p;

    c[0] = (unsigned char)(v & 0xff);
    c[1] = (unsigned char)((v >> 8) & 0xff);
    c[2] = (unsigned char)((v >> 16) & 0xff);
    c[3] = (unsigned char)((v >> 24) & 0xff);
}

/* --- what a stage has to say -------------------------------------------------------------- */

#define SAY_MAX 512             /* a message longer than this is cut, with ... at its end */

int tc_too_many(const struct tc_diag *d) {
    int max = d->max_errors > 0 ? d->max_errors : TC_MAX_ERRORS;

    return d->fatal || d->errors >= max;
}

void tc_vsay(struct tc_diag *d, int kind, const char *file, int line, const char *fmt, va_list ap) {
    char text[SAY_MAX];
    int max = d->max_errors > 0 ? d->max_errors : TC_MAX_ERRORS;
    int n;

    if(kind == TC_WARNING) {
        d->warnings++;
        if(d->quiet_warnings) return;
    }
    if(kind == TC_ERROR || kind == TC_FATAL) {
        if(d->errors >= max && kind != TC_FATAL) return;        /* said that it stops already */
        d->errors++;
        if(kind == TC_FATAL) d->fatal = 1;
    }
    n = vsnprintf(text, sizeof(text), fmt, ap);
    if(n < 0) strcpy(text, "(a message that could not be formatted)");
    else if((size_t)n >= sizeof(text)) {
        size_t k = sizeof(text) - 4;                    /* where the dots go */

        /* never inside a character: a name in a message may be UTF-8, and the console draws what it is given.
           11/30/26: the cut steps back to the start of the character it would have split */
        while(k > 0 && ((unsigned char)text[k] & 0xc0) == 0x80) k--;
        strcpy(text + k, "...");
    }
    if(d->say) d->say(d->ctx, kind, file, line, text);
    if(kind == TC_ERROR && d->errors == max && d->say)
        d->say(d->ctx, TC_NOTE, file, 0, "too many errors; stopping here");
}

void tc_say(struct tc_diag *d, int kind, const char *file, int line, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    tc_vsay(d, kind, file, line, fmt, ap);
    va_end(ap);
}

int tc_status(const struct tc_diag *d, const struct tc_buf *out) {
    if(d->fatal || (out && out->failed)) return 2;
    return d->errors ? 1 : 0;
}

static void say_stderr(void *ctx, int kind, const char *file, int line, const char *text) {
    static const char *const word[] = { "note", "warning", "error", "error" };
    const char *tool = ctx;

    if(kind < TC_NOTE || kind > TC_FATAL) kind = TC_ERROR;
    if(file && line > 0) fprintf(stderr, "%s:%d: %s: %s\n", file, line, word[kind], text);
    else if(file) fprintf(stderr, "%s: %s: %s\n", file, word[kind], text);
    else fprintf(stderr, "%s: %s: %s\n", tool ? tool : "cc", word[kind], text);
}

void tc_diag_stderr(struct tc_diag *d, const char *tool) {
    memset(d, 0, sizeof(*d));
    d->say = say_stderr;
    d->ctx = (void *)tool;
}
