/*
SurfOS user program: wsudoku
--------------------
File: window.h  Date: 12/10/26
--------------------
Sudoku's window (window.c) on the toolkit (gk.h): a toolbar (New, Undo, Hint, Notes, the level and
the clock), the board and a pad of digits beside it in an area the program draws, and a status
bar; the Game menu and a line in the desktop's Help. Its logic is apart from its loop (main.c), so
tests/host/test_wsudoku_window.c drives it on the fake desktop. The rules are sudoku.c.
*/
#ifndef _WSUDOKU_WINDOW_H
#define _WSUDOKU_WINDOW_H

#include <gk.h>
#include "sudoku.h"

enum {
    ID_BOARD = 1, ID_NEW, ID_UNDO, ID_HINT, ID_NOTES,
    BOX_NEW = 100, BOX_CLOSE, BOX_HELP,
    TIMER_CLOCK = 200,
    MENU_NEW = 300, MENU_EASY, MENU_MEDIUM, MENU_HARD, MENU_UNDO, MENU_HINT, MENU_NOTES, MENU_MISTAKES,
    MENU_CLOSE, MENU_HELP,
};

#define WD_CELL 40                      /* a cell's side in a new window */
#define WD_CELL_MIN 28
#define WD_CELL_MAX 64
#define WD_MARGIN 12
#define WD_PAD_KEY 40                   /* a key of the digit pad, 3 x 4 of them beside the board */
#define WD_PAD_W (3 * WD_PAD_KEY + 2 * 6)
#define WD_BAR_H 34
#define WD_MIN_W 448
#define WD_MIN_H 372
#define WD_STATUS 112

#define WD_HELP_1 "Fill each row, column and box with 1 to 9."
#define WD_HELP_2 "Digits fill, N notes, H hints, Ctrl+Z undoes."

/* the pad's keys: 0-8 the digits 1-9, then these */
#define WD_KEY_ERASE 9
#define WD_KEY_NOTES 10
#define WD_KEY_HINT 11

struct sdwin {
    struct gk *ui;
    struct gk_widget *board, *status, *notes_btn, *undo_btn, *level_lbl, *clock_lbl;
    struct sudoku game;
    unsigned rng;
    int level;                          /* the level of the next new puzzle */
    int sel;                            /* the cell chosen, 0-80 */
    int notes;                          /* digits typed are notes */
    int mistakes;                       /* wrong digits shown (against the solution) */
    int solved;
    unsigned played, since;             /* ms played, and since when the clock runs (0: stopped) */
    int focused;
    unsigned best[SD_LEVELS];           /* the session's best times by level (0: none yet) */
    int asking, asked, ask_level;       /* the question up, and the level a New game asked for */
    int cell, bx, by, px, py, bw, bh;   /* the layout: a cell's side, the board's and the pad's top left */
    char msg[WD_STATUS];
};

int wd_open(struct sdwin *w, unsigned seed);
int wd_event(struct sdwin *w, const struct gk_event *ev);  /* 0 once the window is to close */
void wd_close(struct sdwin *w);
void wd_layout(struct sdwin *w, int bw, int bh);
void wd_window(int *w, int *h);
unsigned wd_ms(const struct sdwin *w, unsigned now);       /* the time on the puzzle */
int wd_pad_key(const struct sdwin *w, int x, int y);        /* the pad's key under a point of the board's, -1 */

#endif
