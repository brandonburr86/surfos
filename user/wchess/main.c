/*
SurfOS user program: wchess
--------------------
File: main.c    Date: 12/10/26
--------------------
Chess in a window (window.c, on the toolkit gk.h; the rules are chess.c, the computer engine.c):
play the computer or a second person at the same board. The desktop's Apps menu starts it
(rootfs/apps/wchess.app), or the Terminal: `wchess &`. Its loop is the toolkit's: gk_next() until
the window closes. The computer's Easy play varies: its generator is seeded from the PC's
clock and the milliseconds since boot.

wchess        the window, on the desktop of the terminal it was started from

Status: 0 when the window closed, 2 for trouble (a word given, or no window here).
*/
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <surf.h>
#include "window.h"

int main(int argc, char **argv) {
    static struct cwin w;
    struct gk_event ev;
    (void)argv;
    if(argc > 1) {
        fprintf(stderr, "usage: wchess\n");
        return 2;
    }
    if(wc_open(&w, (unsigned)time(NULL) ^ uptime() * 2654435761u) < 0) {
        fprintf(stderr, "wchess: no window: %s\n", errno == ENODEV ? "this terminal is no desktop's" : strerror(errno));
        return 2;
    }
    while(gk_next(w.ui, &ev, -1) > 0) if(!wc_event(&w, &ev)) break;
    wc_close(&w);
    return 0;
}
