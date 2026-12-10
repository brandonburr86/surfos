/*
SurfOS user program: wstory
--------------------
File: screen.c  Date: 12/10/26
--------------------
The Z-machine's screen as a model (screen.h): the upper window's grid, the status line, and the
lower window's paragraphs wrapped when shown. The rules are the standard's section 8 (8.6 the
upper window's cursor and its clipping, 8.7 the split): text printed past the upper window's
right edge is lost, a split that grows keeps what the upper window held, and in version 3 a
split clears the new upper window. Wrapping breaks a row at its last space when there is one,
otherwise at the width; the space that broke it is not shown.
*/
#include <stdlib.h>
#include <string.h>
#include "screen.h"

static void blank(struct screen *s, struct zcell *c, int n) {
    int i;
    for(i = 0; i < n; i++) {
        c[i].cp = ' ';
        c[i].style = 0;
        c[i].colour = (unsigned char)(s->fg | s->bg << 4);
    }
}

void scr_init(struct screen *s, int cols, int rows, int version) {
    memset(s, 0, sizeof(*s));
    s->version = version;
    s->fg = s->bg = 1;
    s->buffered = 1;
    scr_size(s, cols, rows);
    for(rows = 0; rows < ZS_ROWS_MAX; rows++) blank(s, s->upper[rows], ZS_COLS_MAX);
    blank(s, s->status, ZS_COLS_MAX);
}

void scr_free(struct screen *s) {
    int i;
    for(i = 0; i < ZS_PARAS; i++) {
        free(s->paras[i].c);
        s->paras[i].c = NULL;
        s->paras[i].n = s->paras[i].cap = 0;
    }
    s->count = 0;
}

void scr_size(struct screen *s, int cols, int rows) {
    s->cols = cols < 20 ? 20 : cols > ZS_COLS_MAX ? ZS_COLS_MAX : cols;
    s->rows = rows < 4 ? 4 : rows > ZS_ROWS_MAX ? ZS_ROWS_MAX : rows;
    if(s->split > s->rows) s->split = s->rows;
}

static struct zpara *last(struct screen *s) {
    return s->count ? &s->paras[(s->first + s->count - 1) % ZS_PARAS] : NULL;
}

static struct zpara *new_para(struct screen *s) {
    struct zpara *p;
    if(s->count == ZS_PARAS) {                          /* the oldest goes */
        p = &s->paras[s->first];
        p->n = 0;
        s->first = (s->first + 1) % ZS_PARAS;
        s->count--;
    }
    p = &s->paras[(s->first + s->count) % ZS_PARAS];
    p->n = 0;
    s->count++;
    return p;
}

static void lower_put(struct screen *s, unsigned cp) {
    struct zpara *p = last(s);
    if(!p) p = new_para(s);
    if(cp == 10 || cp == 13) { new_para(s); return; }
    if(p->n >= ZS_PARA_MAX) p = new_para(s);
    if(p->n == p->cap) {
        int cap = p->cap ? p->cap * 2 : 64;
        struct zcell *c;
        if(cap > ZS_PARA_MAX) cap = ZS_PARA_MAX;
        c = realloc(p->c, (size_t)cap * sizeof(*c));
        if(!c) { s->fault = 1; return; }
        p->c = c;
        p->cap = cap;
    }
    p->c[p->n].cp = (unsigned short)cp;
    p->c[p->n].style = (unsigned char)s->style;
    p->c[p->n].colour = (unsigned char)(s->fg | s->bg << 4);
    p->n++;
}

static void upper_put(struct screen *s, unsigned cp) {
    struct zcell *c;
    if(cp == 10 || cp == 13) {
        s->ux = 0;
        if(s->uy < s->split) s->uy++;
        return;
    }
    if(s->uy >= s->split || s->ux >= s->cols) return;   /* off the window: lost (8.6.2) */
    c = &s->upper[s->uy][s->ux++];
    c->cp = (unsigned short)cp;
    c->style = (unsigned char)s->style;
    c->colour = (unsigned char)(s->fg | s->bg << 4);
}

void scr_put(struct screen *s, unsigned cp) {
    if(cp > 0xFFFF) cp = '?';
    s->printed++;
    if(s->window) upper_put(s, cp);
    else lower_put(s, cp);
}

void scr_puts(struct screen *s, const char *ascii) {
    while(*ascii) scr_put(s, (unsigned char)*ascii++);
}

void scr_split(struct screen *s, int lines) {
    int i;
    if(lines < 0) lines = 0;
    if(lines > s->rows - 1) lines = s->rows - 1;
    if(s->version == 3) for(i = 0; i < lines; i++) blank(s, s->upper[i], ZS_COLS_MAX);
    for(i = lines; i < ZS_ROWS_MAX; i++) blank(s, s->upper[i], ZS_COLS_MAX);   /* what the lower window takes */
    s->split = lines;
    if(s->uy >= lines) { s->uy = 0; s->ux = 0; }
}

void scr_set_window(struct screen *s, int w) {
    s->window = w ? 1 : 0;
    if(s->window) { s->ux = 0; s->uy = 0; }            /* 8.7.2: the cursor to the top left */
}

void scr_erase(struct screen *s, int w) {
    int i;
    if(w == -1) { s->split = 0; s->window = 0; }
    if(w == -1 || w == -2 || w == 1) {
        for(i = 0; i < ZS_ROWS_MAX; i++) blank(s, s->upper[i], ZS_COLS_MAX);
        s->ux = s->uy = 0;
    }
    if(w == -1 || w == -2 || w == 0) {
        for(i = 0; i < s->count; i++) s->paras[(s->first + i) % ZS_PARAS].n = 0;
        s->count = 0;
        s->first = 0;
    }
}

void scr_erase_line(struct screen *s) {
    if(s->window && s->uy < s->split) blank(s, &s->upper[s->uy][s->ux], ZS_COLS_MAX - s->ux);
}

void scr_cursor(struct screen *s, int row, int col) {
    if(!s->window) return;                              /* the lower window's cursor is the text's own */
    if(row < 1) row = 1;
    if(col < 1) col = 1;
    s->uy = row - 1 < ZS_ROWS_MAX ? row - 1 : ZS_ROWS_MAX - 1;
    s->ux = col - 1 < ZS_COLS_MAX ? col - 1 : ZS_COLS_MAX;
}

void scr_style(struct screen *s, int style) {
    s->style = style ? (s->style | style) & 15 : 0;
}

void scr_colour(struct screen *s, int fg, int bg) {
    if(fg == 1) s->fg = 1; else if(fg >= 2 && fg <= 12) s->fg = fg;
    if(bg == 1) s->bg = 1; else if(bg >= 2 && bg <= 12) s->bg = bg;
}

/* UTF-8 into code points, ASCII's and two- and three-byte forms; anything else a '?' */
static int next_cp(const char **p) {
    const unsigned char *u = (const unsigned char *)*p;
    unsigned cp;
    if(u[0] < 0x80) { *p += 1; return u[0]; }
    if((u[0] & 0xE0) == 0xC0 && (u[1] & 0xC0) == 0x80) { *p += 2; return (u[0] & 31) << 6 | (u[1] & 63); }
    if((u[0] & 0xF0) == 0xE0 && (u[1] & 0xC0) == 0x80 && (u[2] & 0xC0) == 0x80) {
        cp = (unsigned)(u[0] & 15) << 12 | (unsigned)(u[1] & 63) << 6 | (u[2] & 63);
        *p += 3;
        return (int)cp;
    }
    *p += 1;
    return '?';
}

void scr_status(struct screen *s, const char *left, const char *right) {
    int i, n = 0, rn = 0;
    const char *q;
    blank(s, s->status, ZS_COLS_MAX);
    for(i = 0; i < ZS_COLS_MAX; i++) s->status[i].style = ZS_REVERSE;
    s->has_status = 1;
    for(q = right; *q; rn++) next_cp(&q);
    s->status[0].cp = ' ';
    for(q = left, n = 1; *q && n < s->cols - rn - 2;) s->status[n++].cp = (unsigned short)next_cp(&q);
    for(q = right, n = s->cols - rn - 1; *q && n < s->cols; n++) if(n >= 0) s->status[n].cp = (unsigned short)next_cp(&q);
}

int scr_utf8(unsigned cp, char *out) {
    if(cp < 0x80) { out[0] = (char)cp; return 1; }
    if(cp < 0x800) { out[0] = (char)(0xC0 | cp >> 6); out[1] = (char)(0x80 | (cp & 63)); return 2; }
    out[0] = (char)(0xE0 | cp >> 12);
    out[1] = (char)(0x80 | (cp >> 6 & 63));
    out[2] = (char)(0x80 | (cp & 63));
    return 3;
}

/* a paragraph (or the last one and the input after it) cut into rows of at most cols */
static int wrap_one(const struct zcell *c, int n, int cols, int para, struct zrow *rows, int max, int skip_total) {
    int start = 0, k = 0;
    (void)skip_total;
    if(n == 0) {
        if(rows && k < max) { rows[k].para = para; rows[k].start = 0; rows[k].len = 0; }
        return 1;
    }
    while(start < n) {
        int len = n - start, brk;
        if(len > cols) {
            for(brk = start + cols; brk > start && c[brk].cp != ' '; brk--) {}
            len = brk > start ? brk - start : cols;
        }
        if(rows && k < max) { rows[k].para = para; rows[k].start = start; rows[k].len = len; }
        k++;
        start += len;
        if(start < n && c[start].cp == ' ') start++;        /* the space that broke the row */
    }
    return k;
}

int scr_wrap(const struct screen *s, int cols, struct zrow *rows, int max) {
    /* from the newest paragraph back, until max rows are found; then put them oldest first */
    struct zrow tmp[ZS_ROWS_MAX * 2];
    int got = 0, i, k, n;
    static struct zcell joined[ZS_PARA_MAX + ZS_INPUT];
    if(cols < 1) cols = 1;
    if(max > ZS_ROWS_MAX * 2) max = ZS_ROWS_MAX * 2;
    for(i = s->count - 1; i >= 0 && got < max; i--) {
        int idx = (s->first + i) % ZS_PARAS, all;
        const struct zpara *p = &s->paras[idx];
        const struct zcell *c = p->c;
        n = p->n;
        if(i == s->count - 1 && s->reading && s->ilen) {        /* the input after the last paragraph */
            int j;
            memcpy(joined, p->c, (size_t)p->n * sizeof(*joined));
            for(j = 0; j < s->ilen; j++) {
                joined[p->n + j].cp = s->input[j];
                joined[p->n + j].style = 0;
                joined[p->n + j].colour = (unsigned char)(s->fg | s->bg << 4);
            }
            c = joined;
            n = p->n + s->ilen;
            idx = -1;
        }
        all = wrap_one(c, n, cols, idx, NULL, 0, 0);
        {
            struct zrow mine[ZS_ROWS_MAX * 2];
            int want = all < max - got ? all : max - got;
            if(all <= ZS_ROWS_MAX * 2) {
                wrap_one(c, n, cols, idx, mine, ZS_ROWS_MAX * 2, 0);
                for(k = all - 1; k >= all - want; k--) tmp[got++] = mine[k];
            } else {                                        /* a paragraph longer than the screen: its end */
                struct zrow *big = malloc((size_t)all * sizeof(*big));
                if(!big) break;
                wrap_one(c, n, cols, idx, big, all, 0);
                for(k = all - 1; k >= all - want; k--) tmp[got++] = big[k];
                free(big);
            }
        }
    }
    for(k = 0; k < got && k < max; k++) rows[k] = tmp[got - 1 - k];
    return got;
}

const struct zcell *scr_row_cells(const struct screen *s, const struct zrow *r) {
    static struct zcell joined[ZS_PARA_MAX + ZS_INPUT];
    if(r->para >= 0) return s->paras[r->para].c ? s->paras[r->para].c + r->start : joined;
    {                                                   /* the last paragraph and the input */
        const struct zpara *p = &s->paras[(s->first + s->count - 1) % ZS_PARAS];
        int j;
        if(p->n) memcpy(joined, p->c, (size_t)p->n * sizeof(*joined));
        for(j = 0; j < s->ilen; j++) {
            joined[p->n + j].cp = s->input[j];
            joined[p->n + j].style = 0;
            joined[p->n + j].colour = (unsigned char)(s->fg | s->bg << 4);
        }
        return joined + r->start;
    }
}

static int cells_text(const struct zcell *c, int n, char *out, int cap, int at) {
    int i;
    char b[4];
    for(i = 0; i < n; i++) {
        int k = scr_utf8(c[i].cp, b), j;
        for(j = 0; j < k; j++, at++) if(at < cap - 1) out[at] = b[j];
    }
    return at;
}

int scr_text(const struct screen *s, char *out, int n) {
    int i, at = 0;
    for(i = 0; i < s->count; i++) {
        const struct zpara *p = &s->paras[(s->first + i) % ZS_PARAS];
        if(i) { if(at < n - 1) out[at] = '\n'; at++; }
        at = cells_text(p->c, p->n, out, n, at);
    }
    if(n > 0) out[at < n - 1 ? at : n - 1] = 0;
    return at;
}

static int trimmed(const struct zcell *c, int cols, char *out, int n) {
    int len = cols, at;
    while(len > 0 && c[len - 1].cp == ' ') len--;
    at = cells_text(c, len, out, n, 0);
    if(n > 0) out[at < n - 1 ? at : n - 1] = 0;
    return at;
}

int scr_upper_text(const struct screen *s, int row, char *out, int n) {
    if(row < 0 || row >= ZS_ROWS_MAX) { if(n > 0) out[0] = 0; return 0; }
    return trimmed(s->upper[row], s->cols, out, n);
}

int scr_status_text(const struct screen *s, char *out, int n) {
    return trimmed(s->status, s->cols, out, n);
}
