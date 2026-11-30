/*
SurfOS make: memory, names, words, patterns and a sort
----------------------
File: mkutil.c  Date: 11/22/26
----------------------
What the other files stand on. A makefile's names, rules and recipes live until make ends, so
they come from chunks that go all at once (mk_alloc()); only a macro's value, which is replaced
as often as the makefile sets it, is a block of its own.

Nothing here knows a file from a string: mk_glob_match() is the wildcard's matcher (as surfsh
matches: * ? [a-z] [!a], bytes as they are stored), and the folders are read in mkexpand.c
through the host.
*/

#include <stdarg.h>
#include <string.h>
#include "mk.h"

/* --- memory ------------------------------------------------------------------------------- */

#define CHUNK 16384

struct mk_chunk {
    struct mk_chunk *next;
    size_t used, cap;
};

/* What every block is rounded up to. The header's own size is rounded too, so that the data
   after it is aligned for anything the structures hold. */
#define ALIGN sizeof(void *)
#define ROUND(n) (((n) + ALIGN - 1) / ALIGN * ALIGN)

void mk_nomem(struct mk *m) {
    if(m->nomem) return;
    m->nomem = 1;
    m->stop = 1;
    tc_say(m->diag, TC_FATAL, NULL, 0, "*** out of memory.  Stop.");
}

void *mk_alloc(struct mk *m, size_t n) {
    struct mk_chunk *c = m->chunks;
    size_t head = ROUND(sizeof(struct mk_chunk)), cap;
    char *p;

    if(n > MK_FILE_MAX) { mk_nomem(m); return NULL; }
    n = ROUND(n ? n : 1);
    if(!c || c->cap - c->used < n) {
        cap = n > CHUNK ? n : CHUNK;
        c = tc_malloc(head + cap);
        if(!c) { mk_nomem(m); return NULL; }
        c->next = m->chunks;
        c->used = 0;
        c->cap = cap;
        m->chunks = c;
    }
    p = (char *)c + head + c->used;
    c->used += n;
    memset(p, 0, n);
    return p;
}

char *mk_strn(struct mk *m, const char *s, size_t n) {
    char *p = mk_alloc(m, n + 1);

    if(!p) return NULL;
    memcpy(p, s, n);
    p[n] = 0;
    return p;
}

void mk_chunks_free(struct mk *m) {
    struct mk_chunk *c = m->chunks, *next;

    for(; c; c = next) {
        next = c->next;
        tc_free(c);
    }
    m->chunks = NULL;
}

/* --- messages ----------------------------------------------------------------------------- */

void mk_error(struct mk *m, const char *fmt, ...) {
    va_list ap;

    m->stop = 1;
    va_start(ap, fmt);
    tc_vsay(m->diag, TC_ERROR, m->file, m->line, fmt, ap);
    va_end(ap);
}

void mk_warn(struct mk *m, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    tc_vsay(m->diag, TC_WARNING, m->file, m->line, fmt, ap);
    va_end(ap);
}

/* --- names and words ---------------------------------------------------------------------- */

/* FNV-1a over the bytes, kept to 32 bits so that every host has the same buckets. */
unsigned long mk_hash_whole(const char *s, size_t n) {
    unsigned long h = 2166136261ul;
    size_t i;

    for(i = 0; i < n; i++) {
        h ^= (unsigned char)s[i];
        h = (h * 16777619ul) & 0xfffffffful;
    }
    return h;
}

unsigned mk_hash(const char *s, size_t n) {
    return (unsigned)(mk_hash_whole(s, n) % MK_HASH);
}

int mk_blank(int c) {
    return c == ' ' || c == '\t';
}

int mk_space(int c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

int mk_word(const char **p, const char *end, struct mk_str *w) {
    const char *s = *p;

    while(s < end && mk_space((unsigned char)*s)) s++;
    if(s == end) { *p = s; return 0; }
    w->p = s;
    while(s < end && !mk_space((unsigned char)*s)) s++;
    w->n = (size_t)(s - w->p);
    *p = s;
    return 1;
}

size_t mk_trim(const char **p, size_t n) {
    const char *s = *p;

    while(n && mk_space((unsigned char)*s)) { s++; n--; }
    while(n && mk_space((unsigned char)s[n - 1])) n--;
    *p = s;
    return n;
}

/* --- % patterns --------------------------------------------------------------------------- */

/* Does w match pat, whose first % stands for any text, none included? stem is what it stood for
   (empty when pat has no %, and then w must be pat). */
int mk_pat_match(const char *pat, size_t pn, const char *w, size_t wn, struct mk_str *stem) {
    const char *pc = memchr(pat, '%', pn);
    size_t pre, post;

    if(!pc) {
        stem->p = w;
        stem->n = 0;
        return pn == wn && !memcmp(pat, w, pn);
    }
    pre = (size_t)(pc - pat);
    post = pn - pre - 1;
    if(wn < pre + post) return 0;
    if(memcmp(pat, w, pre) || memcmp(pc + 1, w + wn - post, post)) return 0;
    stem->p = w + pre;
    stem->n = wn - pre - post;
    return 1;
}

/* pat with its first % replaced by the stem */
int mk_pat_put(struct tc_buf *out, const char *pat, size_t pn, const char *stem, size_t sn) {
    const char *pc = memchr(pat, '%', pn);

    if(!pc) return tc_buf_put(out, pat, pn);
    tc_buf_put(out, pat, (size_t)(pc - pat));
    tc_buf_put(out, stem, sn);
    return tc_buf_put(out, pc + 1, pn - (size_t)(pc - pat) - 1);
}

/* --- wildcards ---------------------------------------------------------------------------- */

int mk_has_glob(const char *s, size_t n) {
    size_t i;

    for(i = 0; i < n; i++) if(s[i] == '*' || s[i] == '?' || s[i] == '[') return 1;
    return 0;
}

/* [ ... ] at pat[0]: its length when c is one of them, 0 when c is not, -1 when it is not closed
   (the [ is then itself). */
static int bracket(const char *pat, size_t pn, int c, size_t *len) {
    size_t i = 1;
    int neg = 0, hit = 0, first = 1;

    if(i < pn && (pat[i] == '!' || pat[i] == '^')) { neg = 1; i++; }
    for(; i < pn; first = 0) {
        int lo = (unsigned char)pat[i], hi;

        if(lo == ']' && !first) {
            *len = i + 1;
            return hit != neg;
        }
        hi = lo;
        if(i + 2 < pn && pat[i + 1] == '-' && pat[i + 2] != ']') {
            hi = (unsigned char)pat[i + 2];
            i += 2;
        }
        if(c >= lo && c <= hi) hit = 1;
        i++;
    }
    return -1;
}

/* One name against one part of a pattern, with no / in either. A * goes back to its last place
   when what follows fails, which needs no recursion: only the last * can ever need another try. */
int mk_glob_match(const char *pat, size_t pn, const char *name, size_t nn) {
    size_t p = 0, s = 0, star_p = (size_t)-1, star_s = 0, len;
    int r;

    while(s < nn) {
        if(p < pn && pat[p] == '*') {
            star_p = p++;
            star_s = s;
            continue;
        }
        if(p < pn && pat[p] == '?') { p++; s++; continue; }
        if(p < pn && pat[p] == '[' && (r = bracket(pat + p, pn - p, (unsigned char)name[s], &len)) >= 0) {
            if(r) { p += len; s++; continue; }
        } else if(p < pn && pat[p] == name[s]) { p++; s++; continue; }
        if(star_p == (size_t)-1) return 0;
        p = star_p + 1;
        s = ++star_s;
    }
    while(p < pn && pat[p] == '*') p++;
    return p == pn;
}

/* --- a sort ------------------------------------------------------------------------------- */

static int str_cmp(const struct mk_str *a, const struct mk_str *b) {
    size_t n = a->n < b->n ? a->n : b->n;
    int c = n ? memcmp(a->p, b->p, n) : 0;

    if(c) return c;
    return a->n < b->n ? -1 : a->n > b->n;
}

static void sift(struct mk_str *v, size_t i, size_t n) {
    struct mk_str t;
    size_t k;

    for(;;) {
        k = 2 * i + 1;
        if(k >= n) return;
        if(k + 1 < n && str_cmp(&v[k], &v[k + 1]) < 0) k++;
        if(str_cmp(&v[i], &v[k]) >= 0) return;
        t = v[i]; v[i] = v[k]; v[k] = t;
        i = k;
    }
}

/* By the bytes, the shorter of two that begin alike first. A heap sort of our own: the host's
   qsort is not the same everywhere, and this needs neither memory nor recursion. */
void mk_sort(struct mk_str *v, size_t n) {
    struct mk_str t;
    size_t i;

    if(n < 2) return;
    for(i = n / 2; i-- > 0; ) sift(v, i, n);
    for(i = n - 1; i > 0; i--) {
        t = v[0]; v[0] = v[i]; v[i] = t;
        sift(v, 0, i);
    }
}

/* --- parts of a file's name --------------------------------------------------------------- */

size_t mk_dir_len(const char *s, size_t n) {
    while(n && s[n - 1] != '/') n--;
    return n;
}

/* The last dot after the last /: the suffix starts there. */
int mk_suffix_at(const char *s, size_t n) {
    size_t i = n;

    while(i > 0 && s[i - 1] != '/') {
        i--;
        if(s[i] == '.') return (int)i;
    }
    return -1;
}

int mk_known_suffix(struct mk *m, const char *s, size_t n) {
    const char *p = m->suffixes.p, *end = p ? p + m->suffixes.len : NULL;

    while(p && p < end) {
        size_t k = strlen(p);

        if(k == n && !memcmp(p, s, n)) return 1;
        p += k + 1;
    }
    return 0;
}

/* The longest of .SUFFIXES that name ends with, leaving something before it. */
size_t mk_ends_with_suffix(struct mk *m, const char *name, size_t n) {
    const char *p = m->suffixes.p, *end = p ? p + m->suffixes.len : NULL;
    size_t best = 0;

    while(p && p < end) {
        size_t k = strlen(p);

        if(k > best && k < n && !memcmp(name + n - k, p, k)) best = k;
        p += k + 1;
    }
    return best;
}
