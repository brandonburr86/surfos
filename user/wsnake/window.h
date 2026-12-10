/*
SurfOS user program: wsnake
--------------------
File: window.h  Date: 12/10/26
--------------------
Snake's window (window.c) on the toolkit (gk.h): the field and a panel beside it in an area the
program draws, over a status bar; the Game menu and a line in the desktop's Help. Its logic is
apart from its loop (main.c), so tests/host/test_wsnake_window.c drives it on the fake desktop
(tests/host/gk_fake.c). The rules are snake.c.
*/
#ifndef _WSNAKE_WINDOW_H
#define _WSNAKE_WINDOW_H

#include <gk.h>
#include "snake.h"

enum {
    ID_FIELD = 1,
    BOX_CLOSE = 100, BOX_HELP, BOX_NEW,
    TIMER_STEP = 200,
    MENU_NEW = 300, MENU_PAUSE, MENU_WRAP, MENU_CLOSE, MENU_HELP,
};

#define WS_CELL 20                      /* a cell's side in a new window */
#define WS_CELL_MIN 10
#define WS_CELL_MAX 32
#define WS_MARGIN 10
#define WS_PANEL 150
#define WS_MIN_W 448                    /* a box's line of 50 characters fits (the games' rule, view.h of Swell) */
#define WS_MIN_H 260
#define WS_STATUS 112

#define WS_HELP_1 "Arrows or WASD steer; eat fish, not yourself."
#define WS_HELP_2 "Pearls score more the sooner. P pauses."

/* the questions asked while a game is under way (it is paused meanwhile), Cancel first */
#define WS_ASK_CLOSE 1
#define WS_ASK_NEW 2

struct snwin {
    struct gk *ui;
    struct gk_widget *field, *status;
    struct snake game;
    unsigned rng;                       /* each new game's seed */
    int wrap;                           /* open edges, for the next game too */
    int cell, fx, fy, px, py;           /* the layout: a cell's side, the field's and the panel's top left */
    int bw, bh;
    int asking, asked;
    int games;                          /* the session's games ended, and the best score */
    unsigned best;
    unsigned char shown[SN_H][SN_W];    /* each cell's look as shown: only what changed is painted */
    int shown_state;
    char panel[4][24];
    char msg[WS_STATUS];                /* the status bar's word of what happened, "" for the hint */
};

int ws_open(struct snwin *w, unsigned seed);    /* 0, or -1 with errno (ENODEV: no desktop here) */
int ws_event(struct snwin *w, const struct gk_event *ev);  /* 0 once the window is to close */
void ws_close(struct snwin *w);
void ws_layout(struct snwin *w, int bw, int bh);            /* the field in a board of bw x bh */
void ws_window(int *w, int *h);                             /* a new window's content */

#endif
