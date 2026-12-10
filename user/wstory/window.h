/*
SurfOS user program: wstory
--------------------
File: window.h  Date: 12/10/26
--------------------
The Text Adventure's window (window.c) on the toolkit (gk.h): the story's screen in an area the
program draws (screen.h's model, character cells of the console's 8 x 16 font) and a status bar;
the File menu and a line in the desktop's Help. Its logic is apart from its loop (main.c), so
tests/host/test_wstory_window.c drives it on the fake desktop. The machine is zmachine.c.
*/
#ifndef _WSTORY_WINDOW_H
#define _WSTORY_WINDOW_H

#include <gk.h>
#include "zmachine.h"
#include "screen.h"

enum {
    ID_TEXT = 1,
    BOX_CLOSE = 100, BOX_HELP, BOX_ERROR,
    CHOOSE_OPEN = 200, CHOOSE_SAVE, CHOOSE_RESTORE,
    TIMER_RUN = 300,
    MENU_OPEN = 400, MENU_RESTART, MENU_CLOSE, MENU_HELP,
};

#define WT_COLS 80
#define WT_ROWS 25
#define WT_PAD 6
#define WT_MIN_W 360
#define WT_MIN_H 240
#define WT_SLICE 400000UL               /* instructions run for one event; then a timer runs the next */
#define WT_HISTORY 16                   /* lines typed, Up and Down bring them back */
#define WT_LINE (ZS_INPUT * 3 + 1)
#define WT_STORY "/initrd/share/stories/tidepool.z5"   /* the story with SurfOS, opened when none is named */

#define WT_HELP_1 "Type what to do and press Enter. Up and Down bring back lines."
#define WT_HELP_2 "Page Up and Down scroll back. File > Open story opens .z3 .z5 .z8."

struct twin {
    struct gk *ui;
    struct gk_widget *text, *status;
    struct screen scr;
    struct zm z;
    unsigned char *story;               /* the file's bytes, while the machine has them */
    unsigned story_len;
    int loaded;
    char path[256];
    char name[64];                      /* the file's name, for the title and the status bar */
    int turns;                          /* lines typed since it was opened, restored or saved */
    int asking;                         /* BOX_CLOSE while asked */
    int choose_due;                     /* ZM_SAVE or ZM_RESTORE came while no person's action was being answered */
    int choosing;                       /* a chooser is up: its id */
    int scroll;                         /* rows scrolled back from the newest */
    char hist[WT_HISTORY][WT_LINE];
    int nhist, hpos;
    char msg[128];                      /* the status bar's word for the moment */
    unsigned seed;
};

int wt_open(struct twin *w, const char *path, unsigned seed);   /* path NULL: WT_STORY if it is there */
int wt_event(struct twin *w, const struct gk_event *ev);       /* 0 once the window is to close */
void wt_close(struct twin *w);
void wt_window(int *w, int *h);
int wt_load(struct twin *w, const char *path);                 /* 0, or -1 and w->msg says why */
int wt_read_file(const char *path, unsigned char **data, unsigned *n, unsigned max, char *why, int cap);
int wt_write_file(const char *path, const unsigned char *data, unsigned n, char *why, int cap);

#endif
