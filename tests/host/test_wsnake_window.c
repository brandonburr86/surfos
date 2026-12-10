/* Host tests for Snake's window (user/wsnake/window.c; 12/10/26, the games pack) on the fake desktop
   (tests/host/gk_fake.c), driven as a person drives it: no desktop here; the window's size; the field, its band and
   the panel drawn; an arrow starting the game, the head drawn and the timer moving it, only a few cells presented a
   step; a fish eaten, the score shown; P and the menu pausing, the focus lost pausing; the wall ending a game, its band,
   the status and the session's best; Enter starting again; Esc and the close button asking during a game, Cancel
   first, Close ending it; New game asking; Open edges from the menu; Help. Built and run by `make unittest`. */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <gk.h>
#include "gk_fake.h"
#include "window.h"

static int checks, failed;
#define CHECK(x) do { checks++; if(!(x)) { failed++; printf("FAIL %s line %d: %s\n", __FILE__, __LINE__, #x); } } while(0)

#define C_WATER 0x0F2F3B                /* window.c's colours */
#define C_EEL   0x3FB8AF
#define C_HEAD  0x7ED4C8
#define C_FOAM  0xE8F6F1

static struct snwin w;
static int closed;

static int run(void) {
    struct gk_event ev;
    while(gk_next(w.ui, &ev, 0) > 0) if(!ws_event(&w, &ev)) return !(closed = 1);
    return 1;
}

static unsigned middle(int x, int y) {
    int bx, by, bw, bh;
    gk_bounds(w.field, &bx, &by, &bw, &bh);
    return gkf_pixel(bx + w.fx + x * w.cell + w.cell / 2, by + w.fy + y * w.cell + w.cell - 4);
}

static int find_text(const char *s, unsigned color) {
    int x, y;
    return gkf_find(s, color, &x, &y);
}

static int status_says(const char *s) {
    return gkf_text(10, gkf_h() - GK_STATUS_H + 3, s, GW_INK);
}

static int presented_area(void) {
    int x, y, pw, ph, i, n, area = 0;
    n = gkf_presented(&x, &y, &pw, &ph);
    for(i = 0; i < n; i++) {
        gkf_presented_rect(i, &x, &y, &pw, &ph);
        area += pw * ph;
    }
    return area;
}

static void clear_fish(void) {
    if(w.game.fish >= 0) w.game.grid[w.game.fish / SN_W][w.game.fish % SN_W] = SN_EMPTY;
    w.game.fish = -1;
}

int main(void) {
    int width, height, hx, hy, cx, cy;
    char b[96];
    setvbuf(stdout, NULL, _IOLBF, 0);
    gkf_reset(0, 0);
    gkf_refuse(ENODEV);
    CHECK(ws_open(&w, 1) < 0 && errno == ENODEV);
    CHECK(ws_open(&w, 2026) == 0 && !strcmp(gkf_title(), "Snake") && gkf_resizable());
    ws_window(&width, &height);
    CHECK(gkf_w() == width && gkf_h() == height);
    gkf_focus(1);
    CHECK(run() && w.cell == WS_CELL);
    CHECK(find_text("Enter or an arrow starts", C_FOAM) && find_text("Score", GW_MUTED) && find_text("Best", GW_MUTED));
    CHECK(status_says("Steer with the arrows"));
    CHECK(gkf_menu_find("New game") >= 0 && gkf_menu_find("Open edges") >= 0 && gkf_menu_find("Playing Snake") >= 0);
    CHECK(gkf_menu_entry(gkf_menu_find("Pause"))->flags & WIN_MENU_DISABLED);
    /* an arrow starts it, turned that way */
    hx = w.game.body[w.game.head] % SN_W;
    hy = w.game.body[w.game.head] / SN_W;
    CHECK(middle(hx, 0) == C_WATER);                    /* (the band covers the snake while it waits) */
    clear_fish();
    gkf_key(WIN_KEY_UP, 0);
    CHECK(run() && w.game.state == SN_PLAYING && !find_text("Enter or an arrow starts", C_FOAM));
    presented_area();
    gkf_advance(SN_STEP_MS);
    CHECK(run() && w.game.body[w.game.head] == (hy - 1) * SN_W + hx && middle(hx, hy - 1) == C_HEAD);
    CHECK(middle(hx - SN_START_LEN + 1, hy) == C_WATER && middle(hx, hy) == C_EEL);
    CHECK(presented_area() < width * height / 4);       /* a step paints a few cells */
    /* a fish eaten: the score */
    w.game.fish = (hy - 2) * SN_W + hx;
    w.game.grid[hy - 2][hx] = SN_FISH;
    gkf_advance(SN_STEP_MS);
    CHECK(run() && w.game.score == 10 && w.game.len == SN_START_LEN + 1 && find_text("10", GW_INK));
    clear_fish();
    /* P pauses, the menu goes on; the focus lost pauses */
    gkf_key('p', 0);
    CHECK(run() && w.game.state == SN_PAUSED && find_text("Paused", C_FOAM));
    CHECK(gkf_menu_entry(gkf_menu_find("Pause"))->flags & WIN_MENU_CHECKED);
    CHECK(gkf_menu_choose(MENU_PAUSE) && run() && w.game.state == SN_PLAYING);
    gkf_focus(0);
    CHECK(run() && w.game.state == SN_PAUSED);
    gkf_focus(1);
    gkf_key('\r', 0);
    CHECK(run() && w.game.state == SN_PLAYING);
    /* Esc asks, Cancel first; Enter keeps it */
    gkf_key(27, 0);
    CHECK(run() && gk_box_open(w.ui) && w.game.state == SN_PAUSED && find_text("Close Snake?", GW_PAPER));
    gkf_find("Cancel", GW_PAPER, &cx, &cy);
    {
        int ox, oy;
        CHECK(gkf_find("Close", GW_INK, &ox, &oy) && cx < ox);
    }
    gkf_key('\r', 0);
    CHECK(run() && !gk_box_open(w.ui) && w.game.state == SN_PAUSED && !closed);
    gkf_key(' ', 0);
    CHECK(run() && w.game.state == SN_PLAYING);
    /* the wall: over, the band, the best */
    while(w.game.state == SN_PLAYING) { gkf_advance(w.game.interval); run(); clear_fish(); }
    CHECK(w.game.ended == SN_HIT_WALL && find_text("Game over", C_FOAM) && w.games == 1 && w.best == 10);
    snprintf(b, sizeof(b), "Into the wall: %u points, the best yet. Enter: again", w.game.score);
    CHECK(status_says(b));
    gkf_key('\r', 0);
    CHECK(run() && w.game.state == SN_PLAYING && w.game.score == 0 && w.game.len == SN_START_LEN);
    /* N during a game asks; New game ends it */
    gkf_key('n', 0);
    CHECK(run() && gk_box_open(w.ui) && find_text("Start a new game?", GW_PAPER));
    gkf_key(WIN_KEY_RIGHT, 0);
    gkf_key('\r', 0);
    CHECK(run() && !gk_box_open(w.ui) && w.game.state == SN_READY && w.games == 2);
    /* Open edges from the menu, in a game that waits: at once */
    CHECK(gkf_menu_choose(MENU_WRAP) && run() && w.wrap && w.game.wrap);
    CHECK(gkf_menu_entry(gkf_menu_find("Open edges"))->flags & WIN_MENU_CHECKED);
    clear_fish();
    gkf_key(WIN_KEY_RIGHT, 0);
    run();
    while(w.game.body[w.game.head] % SN_W != 0) { gkf_advance(w.game.interval); run(); clear_fish(); }
    CHECK(w.game.state == SN_PLAYING);                 /* through the wall */
    /* Help */
    CHECK(gkf_menu_choose(MENU_HELP) && run() && find_text("Playing Snake", GW_PAPER) && find_text(WS_HELP_1, GW_INK));
    gkf_key('\r', 0);
    run();
    /* the close button during a game asks; Close ends it */
    gkf_close();
    CHECK(run() && gk_box_open(w.ui) && find_text("Close Snake?", GW_PAPER));
    gkf_key(WIN_KEY_RIGHT, 0);
    gkf_key('\r', 0);
    CHECK(!run() && closed);
    ws_close(&w);
    CHECK(!gkf_open());
    /* the smallest window: the panel's lines within the board */
    gkf_reset(0, 0);
    closed = 0;
    CHECK(ws_open(&w, 3) == 0);
    gkf_resize(WS_MIN_W, WS_MIN_H);
    CHECK(run() && gkf_w() == WS_MIN_W && w.cell >= WS_CELL_MIN && w.fy + SN_H * w.cell <= w.bh);
    CHECK(w.px + 40 <= w.bw && w.py + 4 * 40 + 24 <= w.bh);
    ws_close(&w);
    printf("test_wsnake_window: %d checks, %d failed\n", checks, failed);
    return failed != 0;
}
