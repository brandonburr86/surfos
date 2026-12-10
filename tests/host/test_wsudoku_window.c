/* Host tests for Sudoku's window (user/wsudoku/window.c; 12/10/26, the games pack) on the fake desktop
   (tests/host/gk_fake.c): no desktop here; the window's size; an Easy puzzle drawn, the middle cell chosen; the arrows
   and a click choosing cells; a digit typed shown in teal, a clash in coral and said; notes by N and the pad, drawn
   small; undo by Ctrl+Z and the button; a hint; Show mistakes washing a wrong cell; the clock running only with the
   focus; solving: the band, the status, the session's best; Ctrl+N and the menu's levels asking while a puzzle is
   begun, Cancel first; Esc asking, Close ending it; Help; the smallest window. Built and run by `make unittest`. */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <gk.h>
#include "gk_fake.h"
#include "window.h"

static int checks, failed;
#define CHECK(x) do { checks++; if(!(x)) { failed++; printf("FAIL %s line %d: %s\n", __FILE__, __LINE__, #x); } } while(0)

#define C_SEL   0xB8E9D9                /* window.c's colours */
#define C_WASH  0xE7F1EC
#define C_CELL  0xFFFDF5
#define C_WRONG 0xF6D2C4
#define C_MINE  0x197D83
#define C_CLASH 0xD0603E
#define C_NOTE  0x6C888C
#define C_FOAM  0xE8F6F1

static struct sdwin w;
static int closed;

static int run(void) {
    struct gk_event ev;
    while(gk_next(w.ui, &ev, 0) > 0) if(!wd_event(&w, &ev)) return !(closed = 1);
    return 1;
}

static void board_origin(int *x, int *y) {
    int bw, bh;
    gk_bounds(w.board, x, y, &bw, &bh);
}

/* a cell's top left on the window, as window.c lays it out */
static void cell_win(int c, int *x, int *y) {
    int ox, oy;
    board_origin(&ox, &oy);
    *x = ox + w.bx + 1 + c % 9 * w.cell + c % 9 / 3;
    *y = oy + w.by + 1 + c / 9 * w.cell + c / 9 / 3;
}

static unsigned corner(int c) {          /* a pixel near a cell's top left: its background */
    int x, y;
    cell_win(c, &x, &y);
    return gkf_pixel(x + 2, y + 2);
}

static int digit_in(int c, int d, unsigned color) {
    int x, y;
    char t[2] = { (char)('0' + d), 0 };
    cell_win(c, &x, &y);
    /* scale 2: each pixel of the 8x16 glyph doubled; look for any of its lit pixels in the colour */
    {
        int i, j, n = 0;
        for(j = 0; j < w.cell; j++) for(i = 0; i < w.cell; i++) n += gkf_pixel(x + i, y + j) == color;
        (void)t;
        return n > 20;
    }
}

static int find_text(const char *s, unsigned color) {
    int x, y;
    return gkf_find(s, color, &x, &y);
}

static int status_says(const char *s) {
    return gkf_text(10, gkf_h() - GK_STATUS_H + 3, s, GW_INK);
}

static int open_cell(int after) {
    int c;
    for(c = after; c < SD_N; c++) if(!w.game.given[c]) return c;
    return -1;
}

static void click_cell(int c) {
    int x, y;
    cell_win(c, &x, &y);
    gkf_click(x + w.cell / 2, y + w.cell / 2);
    gkf_advance(600);
}

static void click_pad(int k) {
    int ox, oy;
    board_origin(&ox, &oy);
    gkf_click(ox + w.px + k % 3 * (WD_PAD_KEY + 6) + 10, oy + w.py + k / 3 * (WD_PAD_KEY + 6) + 10);
    gkf_advance(600);
}

int main(void) {
    int width, height, c, d, wrong, other, i;
    unsigned t0;
    char b[96];
    setvbuf(stdout, NULL, _IOLBF, 0);
    gkf_reset(0, 0);
    gkf_refuse(ENODEV);
    CHECK(wd_open(&w, 1) < 0 && errno == ENODEV);
    CHECK(wd_open(&w, 77) == 0 && !strcmp(gkf_title(), "Sudoku") && gkf_resizable());
    wd_window(&width, &height);
    CHECK(gkf_w() == width && gkf_h() == height);
    gkf_focus(1);
    CHECK(run() && w.cell == WD_CELL && w.game.level == SD_EASY && w.sel == 40);
    snprintf(b, sizeof(b), "Easy, %d given: pick a cell, type a digit", sudoku_givens(&w.game));
    CHECK(status_says(b) && find_text("Easy", GW_INK) && find_text("Notes off", GW_INK));
    CHECK(corner(40) == C_SEL && corner(36) == C_WASH && corner(4) == C_WASH);
    CHECK(gkf_menu_find("Show mistakes") >= 0 && gkf_menu_find("Playing Sudoku") >= 0);
    /* the arrows, and a click */
    gkf_key(WIN_KEY_LEFT, 0);
    gkf_key(WIN_KEY_UP, WIN_MOD_REPEAT);
    CHECK(run() && w.sel == 30 && corner(30) == C_SEL);
    gkf_key(WIN_KEY_RIGHT, 0);
    CHECK(run() && w.sel == 31);
    c = open_cell(0);
    click_cell(c);
    CHECK(run() && w.sel == c && corner(c) == C_SEL);
    /* the right digit typed: teal; a clash: coral, and said */
    d = w.game.solution[c];
    gkf_key('0' + d, 0);
    CHECK(run() && w.game.value[c] == d && digit_in(c, d, C_MINE));
    other = -1;
    for(i = 0; i < SD_N; i++) if(i / 9 == c / 9 && w.game.given[i]) { other = w.game.value[i]; break; }
    gkf_key('0' + other, 0);
    CHECK(run() && w.game.value[c] == other && digit_in(c, other, C_CLASH));
    snprintf(b, sizeof(b), "%d is already in that row, column or box", other);
    CHECK(status_says(b));
    /* undo by Ctrl+Z and the button */
    gkf_key(26, WIN_MOD_CTRL);
    CHECK(run() && w.game.value[c] == d);
    {
        int bx, by, bw2, bh2;
        gk_bounds(w.undo_btn, &bx, &by, &bw2, &bh2);
        gkf_click(bx + 5, by + 5);
        gkf_advance(600);
        CHECK(run() && w.game.value[c] == 0 && gk_focused(w.ui) == w.board);
    }
    /* notes: N, then digits; the pad's Notes too */
    gkf_key('n', 0);
    CHECK(run() && w.notes && find_text("Notes on", GW_INK));
    gkf_key('1', 0);
    gkf_key('5', 0);
    CHECK(run() && w.game.notes[c] == ((1 << 1) | (1 << 5)) && w.game.value[c] == 0);
    {
        int x, y, n = 0, j, k;
        cell_win(c, &x, &y);
        for(j = 0; j < w.cell; j++) for(k = 0; k < w.cell; k++) n += gkf_pixel(x + k, y + j) == C_NOTE;
        CHECK(n > 10);
    }
    click_pad(WD_KEY_NOTES);
    CHECK(run() && !w.notes);
    click_pad(d - 1);                                   /* the pad's digit */
    CHECK(run() && w.game.value[c] == d && w.game.notes[c] == 0);
    /* a hint fills a cell */
    c = open_cell(c + 1);
    w.sel = c;
    gkf_key('h', 0);
    CHECK(run() && w.game.value[c] == w.game.solution[c] && w.game.hints == 1);
    /* Show mistakes washes a wrong cell */
    c = open_cell(c + 1);
    click_cell(c);
    wrong = w.game.solution[c] % 9 + 1;
    gkf_key('0' + wrong, 0);
    CHECK(run() && corner(c) == C_SEL);
    gkf_key(WIN_KEY_RIGHT, 0);
    run();
    CHECK(gkf_menu_choose(MENU_MISTAKES) && run() && w.mistakes && corner(c) == C_WRONG);
    gkf_menu_choose(MENU_MISTAKES);
    run();
    /* the clock runs with the focus only */
    t0 = wd_ms(&w, gkf_clock());
    gkf_advance(2000);
    run();
    CHECK(wd_ms(&w, gkf_clock()) >= t0 + 2000);
    gkf_focus(0);
    run();
    t0 = wd_ms(&w, gkf_clock());
    gkf_advance(5000);
    run();
    CHECK(wd_ms(&w, gkf_clock()) == t0);
    gkf_focus(1);
    run();
    /* Ctrl+N while begun asks, Cancel first; Cancel keeps it */
    gkf_key(14, WIN_MOD_CTRL);
    CHECK(run() && gk_box_open(w.ui) && find_text("Start a new puzzle?", GW_PAPER));
    gkf_key('\r', 0);
    CHECK(run() && !gk_box_open(w.ui) && w.game.moves > 0);
    /* solving: every cell right; the band and the best */
    w.sel = c;
    for(i = 0; i < SD_N; i++) if(!w.game.given[i] && w.game.value[i] != w.game.solution[i]) {
        w.sel = i;
        gkf_key('0' + w.game.solution[i], 0);
        run();
    }
    CHECK(w.solved && find_text("Solved in", C_FOAM) && status_says("Solved, with 1 hint"));
    /* a solved puzzle: New from the menu's Hard at once */
    CHECK(gkf_menu_choose(MENU_HARD) && run() && !gk_box_open(w.ui) && w.game.level == SD_HARD && !w.solved);
    CHECK(find_text("Hard", GW_INK));
    CHECK(gkf_menu_entry(gkf_menu_find("Hard"))->flags & WIN_MENU_RADIO);
    /* solved without hints: the best time */
    gkf_advance(3000);
    for(i = 0; i < SD_N; i++) if(!w.game.given[i]) { w.sel = i; gkf_key('0' + w.game.solution[i], 0); run(); }
    CHECK(run() && w.solved && w.best[SD_HARD] > 0 && status_says("Solved: the best Hard time yet"));
    /* Help */
    CHECK(gkf_menu_choose(MENU_HELP) && run() && find_text("Playing Sudoku", GW_PAPER) && find_text(WD_HELP_1, GW_INK));
    gkf_key('\r', 0);
    run();
    /* Esc on a solved puzzle closes at once; on a begun one it asks */
    gkf_key(14, WIN_MOD_CTRL);
    run();
    c = open_cell(0);
    w.sel = c;
    gkf_key('0' + w.game.solution[c], 0);
    gkf_key(27, 0);
    CHECK(run() && gk_box_open(w.ui) && find_text("Close Sudoku?", GW_PAPER));
    gkf_key(WIN_KEY_RIGHT, 0);
    gkf_key('\r', 0);
    CHECK(!run() && closed);
    wd_close(&w);
    CHECK(!gkf_open());
    /* the smallest window */
    gkf_reset(0, 0);
    closed = 0;
    CHECK(wd_open(&w, 5) == 0);
    gkf_resize(WD_MIN_W, WD_MIN_H);
    CHECK(run() && gkf_w() == WD_MIN_W && w.cell >= WD_CELL_MIN && w.by + 9 * w.cell + 4 <= w.bh);
    CHECK(w.px + WD_PAD_W <= w.bw && w.py + 4 * (WD_PAD_KEY + 6) + 12 <= w.bh);
    gkf_key(27, 0);
    CHECK(!run() && closed);                            /* nothing begun: closes at once */
    wd_close(&w);
    printf("test_wsudoku_window: %d checks, %d failed\n", checks, failed);
    return failed != 0;
}
