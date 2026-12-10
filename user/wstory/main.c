/*
SurfOS user program: wstory
--------------------
File: main.c    Date: 12/10/26
--------------------
The Text Adventure in a window (window.c, on the toolkit gk.h; the machine is zmachine.c, its
screen screen.c): interactive fiction's story files for the Z-machine, versions 1 to 5, 7 and 8.
The desktop's Apps menu starts it (rootfs/apps/wstory.app), Files' Open with, or the Terminal:
`wstory &` opens The Tide Pool, the story that comes with SurfOS (/initrd/share/stories), and
`wstory FILE &` another. Its loop is the toolkit's: gk_next() until the window closes. The
story's random numbers are seeded from the PC's clock and the milliseconds since boot.

wstory [FILE]     the window, on the desktop of the terminal it was started from

Status: 0 when the window closed, 2 for trouble (more than one word, or no window here).
*/
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <surf.h>
#include "window.h"

int main(int argc, char **argv) {
    static struct twin w;
    struct gk_event ev;
    if(argc > 2) {
        fprintf(stderr, "usage: wstory [FILE]\n");
        return 2;
    }
    if(wt_open(&w, argc > 1 ? argv[1] : NULL, (unsigned)time(NULL) ^ uptime() * 2654435761u) < 0) {
        fprintf(stderr, "wstory: no window: %s\n", errno == ENODEV ? "this terminal is no desktop's" : strerror(errno));
        return 2;
    }
    while(gk_next(w.ui, &ev, -1) > 0) if(!wt_event(&w, &ev)) break;
    wt_close(&w);
    return 0;
}
