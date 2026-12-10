/*
SurfOS user program: wsudoku
--------------------
File: main.c    Date: 12/10/26
--------------------
Sudoku in a window (window.c, on the toolkit gk.h; the rules and the puzzle maker are sudoku.c):
fill the grid so each row, column and box holds 1 to 9. The desktop's Apps menu starts it
(rootfs/apps/wsudoku.app), or the Terminal: `wsudoku &`. Its loop is the toolkit's: gk_next() until
the window closes. Each puzzle is new: the generator is seeded from the PC's
clock and the milliseconds since boot.

wsudoku        the window, on the desktop of the terminal it was started from

Status: 0 when the window closed, 2 for trouble (a word given, or no window here).
*/
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <surf.h>
#include "window.h"

int main(int argc, char **argv) {
    static struct sdwin w;
    struct gk_event ev;
    (void)argv;
    if(argc > 1) {
        fprintf(stderr, "usage: wsudoku\n");
        return 2;
    }
    if(wd_open(&w, (unsigned)time(NULL) ^ uptime() * 2654435761u) < 0) {
        fprintf(stderr, "wsudoku: no window: %s\n", errno == ENODEV ? "this terminal is no desktop's" : strerror(errno));
        return 2;
    }
    while(gk_next(w.ui, &ev, -1) > 0) if(!wd_event(&w, &ev)) break;
    wd_close(&w);
    return 0;
}
