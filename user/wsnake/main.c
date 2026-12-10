/*
SurfOS user program: wsnake
--------------------
File: main.c    Date: 12/10/26
--------------------
Snake in a window (window.c, on the toolkit gk.h; the rules are snake.c): steer a growing eel to
the fish, away from the walls and itself. The desktop's Apps menu starts it
(rootfs/apps/wsnake.app), or the Terminal: `wsnake &`. Its loop is the toolkit's: gk_next() until
the window closes. The fish fall differently each time: the generator is seeded from the PC's
clock and the milliseconds since boot.

wsnake        the window, on the desktop of the terminal it was started from

Status: 0 when the window closed, 2 for trouble (a word given, or no window here).
*/
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <surf.h>
#include "window.h"

int main(int argc, char **argv) {
    static struct snwin w;
    struct gk_event ev;
    (void)argv;
    if(argc > 1) {
        fprintf(stderr, "usage: wsnake\n");
        return 2;
    }
    if(ws_open(&w, (unsigned)time(NULL) ^ uptime() * 2654435761u) < 0) {
        fprintf(stderr, "wsnake: no window: %s\n", errno == ENODEV ? "this terminal is no desktop's" : strerror(errno));
        return 2;
    }
    while(gk_next(w.ui, &ev, -1) > 0) if(!ws_event(&w, &ev)) break;
    ws_close(&w);
    return 0;
}
