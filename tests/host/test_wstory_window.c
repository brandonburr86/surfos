/* Host tests for the Text Adventure's window (user/wstory/window.c; 12/10/26, the games pack) on the fake desktop
   (tests/host/gk_fake.c), driven as a person drives it, with "The Tide Pool" from tools/zstory.py (its directory the
   argument): no desktop here; the window's size and its screen model's; the story's first text and its status line in
   the upper window, in reverse; lines typed, edited (Left, Backspace, Home) and brought back (Up); a save through the
   desktop's chooser (the name offered, the file a Quetzal FORM) and its replacement, a cancelled save, a restore and a
   cancelled one; Page Up scrolling back and typing returning; the end of the story; Restart; a file that is no story
   and a story that breaks; no story at all; a smaller window and the header's new width; Esc and the close button
   asking once lines were typed, Cancel first, Close ending it. Built and run by `make unittest`. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <gk.h>
#include "gk_fake.h"
#include "window.h"
#define WPH_NAMES_ONLY
#include "wpaint_host.h"                /* files.c's calls, made to fail on request */

int wph_at[WPH_CALLS], wph_errno[WPH_CALLS], wph_count[WPH_CALLS], wph_short;

static int checks, failed;
#define CHECK(x) do { checks++; if(!(x)) { failed++; printf("FAIL %s line %d: %s\n", __FILE__, __LINE__, #x); } } while(0)

static struct twin w;
static int closed;
static char dir[512], stories[512] = "build/host/stories";
static char text[65536];

static int run(void) {
    struct gk_event ev;
    while(gk_next(w.ui, &ev, 0) > 0) if(!wt_event(&w, &ev)) return !(closed = 1);
    return 1;
}

static const char *at(const char *name) {
    static char path[4][600];
    static int k;
    k = (k + 1) % 4;
    snprintf(path[k], sizeof(path[k]), "%s/%s", dir, name);
    return path[k];
}

static const char *story(const char *name) {
    static char path[600];
    snprintf(path, sizeof(path), "%s/%s", stories, name);
    return path;
}

static int says(const char *s) {
    scr_text(&w.scr, text, sizeof(text));
    return strstr(text, s) != NULL;
}

static int status_says(const char *s) {
    return gkf_text(10, gkf_h() - GK_STATUS_H + 3, s, GW_INK);
}

static void type(const char *s) {
    for(; *s; s++) {
        gkf_key(*s == '\n' ? '\r' : (unsigned char)*s, 0);
        run();
    }
}

static int file_starts(const char *path, const char *with) {
    char b[16] = "";
    int fd = open(path, O_RDONLY), n;
    if(fd < 0) return 0;
    n = (int)read(fd, b, sizeof(b) - 1);
    close(fd);
    return n > 0 && !strncmp(b, with, strlen(with));
}

static void write_file(const char *path, const void *d, size_t n) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if(fd >= 0) { if(write(fd, d, n) != (ssize_t)n) printf("short write\n"); close(fd); }
}

static void window(void) {
    int width, height, x, y;
    gkf_reset(0, 0);
    gkf_refuse(ENODEV);
    CHECK(wt_open(&w, story("tidepool.z5"), 1) < 0 && errno == ENODEV);
    CHECK(wt_open(&w, story("tidepool.z5"), 5) == 0 && gkf_resizable());
    wt_window(&width, &height);
    CHECK(gkf_w() == width && gkf_h() == height && height <= 457);
    gkf_focus(1);
    CHECK(run() && w.loaded && w.z.state == ZM_LINE && w.scr.cols == WT_COLS && w.scr.rows == WT_ROWS);
    CHECK(!strcmp(gkf_title(), "tidepool.z5") && status_says("tidepool.z5"));
    CHECK(says("THE TIDE POOL") && says("Wet sand runs north"));
    CHECK(gkf_find("Beach", GW_PAPER, &x, &y) && gkf_pixel(x - 4, y + 2) == GW_INK);   /* the status line, reversed */
    CHECK(gkf_menu_find("Open story...") >= 0 && gkf_menu_find("Playing a story") >= 0);
    /* a line typed, edited and sent */
    type("nroth");
    CHECK(w.scr.ilen == 5 && gkf_find("nroth", GW_INK, &x, &y));
    gkf_key(WIN_KEY_HOME, 0);
    run();
    gkf_key(WIN_KEY_DELETE, 0);
    gkf_key(WIN_KEY_DELETE, 0);
    gkf_key(WIN_KEY_DELETE, 0);
    run();
    type("nor");
    gkf_key(WIN_KEY_END, 0);
    run();
    CHECK(w.scr.ilen == 5 && w.scr.input[3] == 't');
    type("\n");
    CHECK(says(">north\nTide Pool") && gkf_find("Tide Pool", GW_PAPER, &x, &y));
    /* Up brings it back; Backspace and Esc edit */
    gkf_key(WIN_KEY_UP, 0);
    CHECK(run() && w.scr.ilen == 5 && w.scr.input[0] == 'n');
    gkf_key(27, 0);
    CHECK(run() && w.scr.ilen == 0 && !gk_box_open(w.ui));
    type("take shellx");
    gkf_key(127, 0);
    run();
    type("\n");
    CHECK(says("Taken. It is cool"));
    /* a save: the chooser, the name offered; the file a Quetzal FORM */
    type("save\n");
    CHECK(gkf_dialog() && gkf_dialog()->kind == WIN_DLG_SAVE && gkf_dialog()->id == CHOOSE_SAVE &&
          !strcmp(gkf_dialog()->name, "tidepool.qzl"));
    gkf_dialog_answer(at("game.qzl"));
    CHECK(run() && says("Saved.") && file_starts(at("game.qzl"), "FORM") && status_says("Saved in game.qzl"));
    CHECK(w.turns == 0);
    /* and again over it: replaced */
    type("drop shell\n");
    type("save\n");
    gkf_dialog_answer(at("game.qzl"));
    CHECK(run() && file_starts(at("game.qzl"), "FORM") && access(at("game.qzl.tmp"), F_OK) != 0);
    /* a save the disk refuses: the story hears it failed, the file is as it was */
    type("save\n");
    wph_at[WPH_WRITE] = 1;
    wph_errno[WPH_WRITE] = ENOSPC;
    memset(wph_count, 0, sizeof(wph_count));
    gkf_dialog_answer(at("game.qzl"));
    CHECK(run() && says("Failed.") && gkf_find("Not saved: ", GW_INK, &x, &y) && file_starts(at("game.qzl"), "FORM"));
    wph_at[WPH_WRITE] = 0;
    CHECK(access(at("game.qzl.tmp"), F_OK) != 0);
    /* a save cancelled */
    type("save\n");
    gkf_dialog_answer(NULL);
    CHECK(run() && says("Failed."));
    /* a restore: back to the saved game */
    type("take shell\n");
    type("restore\n");
    CHECK(gkf_dialog() && gkf_dialog()->kind == WIN_DLG_OPEN && gkf_dialog()->id == CHOOSE_RESTORE);
    gkf_dialog_answer(at("game.qzl"));
    CHECK(run() && says("Restored.\nTide Pool") && says("There is a spiral shell here."));
    type("restore\n");
    gkf_dialog_answer(NULL);
    CHECK(run() && w.z.state == ZM_LINE);
    /* Page Up scrolls back; typing returns */
    {
        int i;
        for(i = 0; i < 12; i++) type("look\n");
    }
    gkf_key(WIN_KEY_PGUP, 0);
    CHECK(run() && w.scroll > 0 && status_says("Scrolled back: Page Down or typing returns"));
    type("l");
    CHECK(w.scroll == 0);
    gkf_key(127, 0);
    run();
    /* Esc with nothing typed asks to close, Cancel first; Enter keeps it */
    gkf_key(27, 0);
    CHECK(run() && gk_box_open(w.ui) && gkf_find("Close the story?", GW_PAPER, &x, &y));
    gkf_key('\r', 0);
    CHECK(run() && !closed && !gk_box_open(w.ui));
    /* a smaller window: fewer columns, the header says so */
    gkf_resize(400, 300);
    CHECK(run() && w.scr.cols == (400 - 2 * WT_PAD) / 8 && w.z.mem[0x21] == w.scr.cols);
    /* the end, and Restart */
    type("quit\n");
    CHECK(w.z.state == ZM_QUIT && says("Goodbye.") && status_says("tidepool.z5 has ended"));
    CHECK(gkf_menu_choose(MENU_RESTART) && run() && w.z.state == ZM_LINE && w.turns == 0);
    /* Help */
    CHECK(gkf_menu_choose(MENU_HELP) && run() && gkf_find("Playing a story", GW_PAPER, &x, &y));
    gkf_key('\r', 0);
    run();
    /* a file that is no story: refused, the story kept */
    write_file(at("notes.z5"), "hello there, this is no story at all, and it is long enough to be read in full here",
               84);
    CHECK(gkf_menu_choose(MENU_OPEN) && run() && gkf_dialog() && gkf_dialog()->kind == WIN_DLG_OPEN);
    gkf_dialog_answer(at("notes.z5"));
    CHECK(run() && status_says("notes.z5: not a story file"));
    /* a story that breaks: it stops, the window says so */
    {
        unsigned char b[256];
        memset(b, 0, sizeof(b));
        b[0] = 5; b[0x0F] = 0x40; b[0x07] = 0x80;
        b[0x80] = 0x17; b[0x81] = 5;                    /* div 5 0 */
        write_file(at("broken.z5"), b, sizeof(b));
    }
    CHECK(gkf_menu_choose(MENU_OPEN) && run());
    gkf_dialog_answer(at("broken.z5"));
    CHECK(run() && w.z.state == ZM_ERROR && gk_box_open(w.ui) && gkf_find("The story stopped", GW_PAPER, &x, &y));
    gkf_key('\r', 0);
    CHECK(run() && status_says("broken.z5 stopped: division by zero"));
    /* the close button with nothing played closes at once */
    gkf_close();
    CHECK(!run() && closed);
    wt_close(&w);
    CHECK(!gkf_open());
    /* a game under way: the close button asks; Close ends it */
    gkf_reset(0, 0);
    closed = 0;
    CHECK(wt_open(&w, story("tidepool.z3"), 2) == 0);
    gkf_focus(1);
    CHECK(run() && w.scr.has_status);
    type("n\n");
    gkf_close();
    CHECK(run() && gk_box_open(w.ui));
    gkf_key(WIN_KEY_RIGHT, 0);
    gkf_key('\r', 0);
    CHECK(!run() && closed);
    wt_close(&w);
    /* no story: it says how to open one */
    gkf_reset(0, 0);
    closed = 0;
    CHECK(wt_open(&w, NULL, 3) == 0 && run() && !w.loaded && says("No story is open"));
    CHECK(status_says("No story: File > Open story (Ctrl+O)"));
    gkf_key(23, 0);
    CHECK(!run() && closed);
    wt_close(&w);
}

int main(int argc, char **argv) {
    const char *tmp = getenv("TMPDIR");
    setvbuf(stdout, NULL, _IOLBF, 0);
    if(argc > 1) snprintf(stories, sizeof(stories), "%s", argv[1]);
    snprintf(dir, sizeof(dir), "%s/wstoryw.XXXXXX", tmp && tmp[0] ? tmp : "/tmp");
    if(!mkdtemp(dir)) {
        printf("test_wstory_window: no folder of its own: %s\n", strerror(errno));
        return 1;
    }
    window();
    unlink(at("game.qzl"));
    unlink(at("notes.z5"));
    unlink(at("broken.z5"));
    rmdir(dir);
    printf("test_wstory_window: %d checks, %d failed\n", checks, failed);
    return failed != 0;
}
