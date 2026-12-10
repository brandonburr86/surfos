/*
SurfOS user program: wchess
--------------------
File: window.h  Date: 12/10/26
--------------------
Chess's window (window.c) on the toolkit (gk.h): a toolbar, the board and the moves beside it in
an area the program draws, and a status bar; the Game menu and a line in the desktop's Help. Its
logic is apart from its loop (main.c), so tests/host/test_wchess_window.c drives it on the fake
desktop. The rules are chess.c, the computer's play engine.c.
*/
#ifndef _WCHESS_WINDOW_H
#define _WCHESS_WINDOW_H

#include <gk.h>
#include "chess.h"
#include "engine.h"

enum {
    ID_BOARD = 1, ID_NEW, ID_UNDO, ID_FLIP,
    BOX_NEW = 100, BOX_CLOSE, BOX_HELP,
    TIMER_THINK = 200,
    MENU_NEW_WHITE = 300, MENU_NEW_BLACK, MENU_TWO, MENU_UNDO, MENU_FLIP, MENU_EASY, MENU_MEDIUM, MENU_HARD,
    MENU_CLOSE, MENU_HELP,
};

#define WC_CELL 44
#define WC_CELL_MIN 28
#define WC_CELL_MAX 72
#define WC_MARGIN 10
#define WC_LABEL 14                     /* the files' letters under the board, the ranks' figures left of it */
#define WC_PANEL 184                    /* the moves beside the board */
#define WC_MIN_W 470                    /* the board at WC_CELL_MIN beside the moves */
#define WC_MIN_H 340
#define WC_STATUS 112
#define WC_THINK_DELAY 30               /* ms before the computer starts, so its opponent's move shows first */

#define WC_EASY 0
#define WC_MEDIUM 1
#define WC_HARD 2

#define WC_HELP_1 "Click a piece, then where it goes, or drag it."
#define WC_HELP_2 "Arrows and Enter too. Ctrl+Z takes back."

struct cwin {
    struct gk *ui;
    struct gk_widget *board, *status, *undo_btn, *level_lbl;
    struct cgame game;
    int human;                          /* the side the person plays: CH_WHITE or CH_BLACK (two players: both) */
    int two;                            /* two players at one board, no computer */
    int level;
    int flipped;                        /* Black at the bottom */
    int sel;                            /* the square chosen, -1 */
    int cursor;                         /* the keyboard's square */
    int press;                          /* the square a press began on, -1 (a drag) */
    int promo_from, promo_to;           /* a promotion waiting for its piece, -1 */
    int thinking;                       /* the computer's move is due */
    struct cmove last;                  /* the last move, shown */
    int has_last;
    unsigned seed;
    int asking, asked, ask_side;
    int cell, bx, by, px, py, bw, bh;
    unsigned (*clock)(void);            /* for the engine: uptime(), or the test's */
    char msg[WC_STATUS];
};

int wc_open(struct cwin *w, unsigned seed);
int wc_event(struct cwin *w, const struct gk_event *ev);   /* 0 once the window is to close */
void wc_close(struct cwin *w);
void wc_window(int *w, int *h);
void wc_layout(struct cwin *w, int bw, int bh);
void wc_square_xy(const struct cwin *w, int sq, int *x, int *y);   /* a square's top left in the board area */
int wc_square_at(const struct cwin *w, int x, int y);              /* -1 off the board */
void wc_limits(int level, struct en_limits *lim);

#endif
