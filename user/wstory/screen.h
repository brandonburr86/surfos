/*
SurfOS user program: wstory
--------------------
File: screen.h  Date: 12/10/26
--------------------
The Z-machine's screen as a model (screen.c), apart from any window: what the story printed, so
the window (window.c) only paints it and tests read it. The standard's section 8 gives the
screen two windows: the upper one a grid of characters the story places with set_cursor (the
status line of versions 1 to 3 above it, a line of its own here), and the lower one text that
scrolls. The lower window is kept as paragraphs (what came between two new lines), up to
ZS_PARAS of them, wrapped at the width only when they are shown, so a window made narrower or
wider wraps them again; the line being typed shows after the last paragraph.

A character is a cell: its Unicode code point (the machine turns ZSCII into it), its style
(the standard's bits: 1 reverse, 2 bold, 4 italic, 8 fixed pitch) and its colours (the
standard's numbers, 2 black to 12 grey, 1 the default; foreground in the low four bits).
*/
#ifndef _WSTORY_SCREEN_H
#define _WSTORY_SCREEN_H

#define ZS_COLS_MAX 200
#define ZS_ROWS_MAX 80
#define ZS_PARAS 400
#define ZS_PARA_MAX 4000                /* characters a paragraph keeps: a longer one goes on as a new one */
#define ZS_INPUT 200                    /* a line typed */

#define ZS_REVERSE 1
#define ZS_BOLD 2
#define ZS_ITALIC 4
#define ZS_FIXED 8

struct zcell {
    unsigned short cp;
    unsigned char style, colour;
};

struct zpara {
    struct zcell *c;
    int n, cap;
};

struct zrow {                           /* a shown line of the lower window: part of a paragraph or of the input */
    int para;                           /* its index in paras[], or -1 for the input line's own rows */
    int start, len;
};

struct screen {
    int cols, rows;                     /* in characters */
    int version;
    /* the upper window */
    struct zcell upper[ZS_ROWS_MAX][ZS_COLS_MAX];
    int split;                          /* its lines */
    int ux, uy;                         /* its cursor, from 0 */
    /* the status line, versions 1 to 3 */
    struct zcell status[ZS_COLS_MAX];
    int has_status;
    /* the lower window: a ring of paragraphs, the last one open */
    struct zpara paras[ZS_PARAS];
    int first, count;                   /* the oldest paragraph's index; how many */
    int window;                         /* 0 the lower, 1 the upper */
    int style;
    int fg, bg;                         /* the colours now (2..12; 1 the default) */
    int buffered;                       /* buffer_mode: wrapped at words (always so here) */
    int fault;                          /* a paragraph could not grow: memory ran short */
    /* the line being typed */
    unsigned short input[ZS_INPUT];
    int ilen, icur, reading;
    unsigned long printed;              /* characters printed in all (tests, and the window's scrolling) */
};

void scr_init(struct screen *s, int cols, int rows, int version);
void scr_free(struct screen *s);
void scr_size(struct screen *s, int cols, int rows);
void scr_put(struct screen *s, unsigned cp);         /* to the window chosen; 10 or 13: a new line */
void scr_puts(struct screen *s, const char *ascii);
void scr_split(struct screen *s, int lines);
void scr_set_window(struct screen *s, int w);
void scr_erase(struct screen *s, int w);             /* -1: unsplit and clear both, -2: clear both, 0 or 1 */
void scr_erase_line(struct screen *s);               /* the upper window's line, from the cursor */
void scr_cursor(struct screen *s, int row, int col); /* from 1, as set_cursor */
void scr_style(struct screen *s, int style);         /* 0 roman; the others add */
void scr_colour(struct screen *s, int fg, int bg);   /* 0 keeps, 1 the default */
void scr_status(struct screen *s, const char *left, const char *right);   /* versions 1 to 3, UTF-8 */
int scr_wrap(const struct screen *s, int cols, struct zrow *rows, int max);   /* the last rows of the lower window
                                           (the input's with them while reading), oldest first: how many */
const struct zcell *scr_row_cells(const struct screen *s, const struct zrow *r);   /* the row's first cell */
int scr_text(const struct screen *s, char *out, int n);   /* the lower window as UTF-8, a paragraph a line (tests);
                                           the length it would have */
int scr_upper_text(const struct screen *s, int row, char *out, int n);    /* a row of the upper window, trailing
                                           spaces dropped */
int scr_status_text(const struct screen *s, char *out, int n);
int scr_utf8(unsigned cp, char *out);                /* the bytes written (1 to 3) */

#endif
