/* greet.c: a first program with a window of its own, built on SurfOS itself.

       cc greet.c -o greet          or: make
       ./greet

   Run it from the desktop's Terminal (Apps > Terminal): a program's window opens on the desktop
   of the terminal it was started from. On a console with no desktop it says so and stops.

   It is built with the window toolkit (gk.h, in libsurf, which every program is linked with):
   a field, two buttons and a line of text, laid out in boxes so the window keeps its shape at any
   size. gk_next() paints what changed and waits for what the program must hear. Esc, Ctrl+W and
   the window's close button end it.

   /initrd cannot be written: copy this folder to a disk first (cp -r /initrd/share/cc/window
   /usb1p1/window) and build in the copy. */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <gk.h>

enum { ID_NAME = 1, ID_GREET, ID_COUNT };

int main(void) {
    struct gk *ui = gk_open("Greet", 420, 170, WIN_RESIZABLE);
    struct gk_widget *col, *row, *name, *said;
    struct gk_event ev;
    char line[160];
    int count = 0;

    if(!ui) {
        fprintf(stderr, "greet: no window: %s\n",
                errno == ENODEV ? "start it from the desktop's Terminal" : strerror(errno));
        return 1;
    }
    col = gk_vbox(gk_root(ui), 10);
    gk_pad(col, 12);
    gk_label(col, "A program built on SurfOS, with SurfOS's own cc.");
    row = gk_hbox(col, 8);
    gk_label(row, "Name:");
    name = gk_field(row, ID_NAME, 40, 0);
    gk_grow(name, 1, 0);
    gk_button(row, "Greet", ID_GREET);
    gk_button(row, "Count", ID_COUNT);
    said = gk_label(col, "Type a name and press Greet.");
    gk_focus(name);                                 /* the keys go to the field first */
    if(!gk_ok(ui)) {
        fprintf(stderr, "greet: out of memory\n");
        gk_close(ui);
        return 1;
    }

    while(gk_next(ui, &ev, -1) > 0) {
        if(ev.type == GK_EV_CLOSE) break;
        if(ev.type == GK_EV_KEY && (ev.value == WIN_KEY_ESC || ev.value == 23)) break;    /* Esc, Ctrl+W */
        if((ev.type == GK_EV_CLICK && ev.id == ID_GREET) || (ev.type == GK_EV_ACTIVATE && ev.id == ID_NAME)) {
            const char *who = gk_text(name);
            snprintf(line, sizeof line, "Hello, %s!", who[0] ? who : "whoever you are");
            gk_set_text(said, line);
        } else if(ev.type == GK_EV_CLICK && ev.id == ID_COUNT) {
            count++;
            snprintf(line, sizeof line, "Count pressed %d time%s.", count, count == 1 ? "" : "s");
            gk_set_text(said, line);
        }
    }
    gk_close(ui);
    return 0;
}
