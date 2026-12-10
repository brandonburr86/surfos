/* Host tests for Chess's window (user/wchess/window.c; 12/10/26, the games pack) on the fake desktop
   (tests/host/gk_fake.c), driven as a person drives it: no desktop here; the window's size; the board, its squares'
   colours and the moves' list; a piece clicked (its square gold, a dot where it may go) and its square clicked, the
   computer answering after its timer; Undo taking back both; the arrows and Enter; a drag; Two players from the menu;
   a promotion asked on the board, answered by a key and by a click, and Esc taking the pawn back; a checkmate's banner
   and status; New game as Black (the computer opens, the board flipped); the levels; Esc and the close button asking
   during a game, Cancel first, Close ending it; the smallest window. Built and run by `make unittest`. */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <gk.h>
#include "gk_fake.h"
#include "window.h"

static int checks, failed;
#define CHECK(x) do { checks++; if(!(x)) { failed++; printf("FAIL %s line %d: %s\n", __FILE__, __LINE__, #x); } } while(0)

#define C_LIGHT  0xEDE3C8               /* window.c's colours */
#define C_DARK   0x6F9C94
#define C_SEL    0xF3C969
#define C_CHECK  0xEE906D
#define C_DOT    0x2E4E49
#define C_FOAM   0xE8F6F1

static struct cwin w;
static int closed;

static int run(void) {
    struct gk_event ev;
    while(gk_next(w.ui, &ev, 0) > 0) if(!wc_event(&w, &ev)) return !(closed = 1);
    return 1;
}

static int sq_of(const char *s) {
    return CH_SQ(s[0] - 'a', s[1] - '1');
}

/* a square's top left on the window */
static void square_win(const char *s, int *x, int *y) {
    int bx, by, bw, bh;
    gk_bounds(w.board, &bx, &by, &bw, &bh);
    wc_square_xy(&w, sq_of(s), x, y);
    *x += bx;
    *y += by;
}

static unsigned corner(const char *s) {
    int x, y;
    square_win(s, &x, &y);
    return gkf_pixel(x + 2, y + 2);
}

static unsigned centre(const char *s) {
    int x, y;
    square_win(s, &x, &y);
    return gkf_pixel(x + w.cell / 2, y + w.cell / 2);
}

static void click(const char *s) {
    int x, y;
    square_win(s, &x, &y);
    gkf_click(x + w.cell / 2, y + w.cell / 2);
    gkf_advance(600);
    run();
}

static void play(const char *from, const char *to) {
    click(from);
    click(to);
}

static void computer_moves(void) {
    gkf_advance(WC_THINK_DELAY + 1);
    run();
}

static int find_text(const char *s, unsigned color) {
    int x, y;
    return gkf_find(s, color, &x, &y);
}

static int status_says(const char *s) {
    return gkf_text(10, gkf_h() - GK_STATUS_H + 3, s, GW_INK);
}

static void set_position(const char *fen) {
    struct cpos p;
    chess_fen(&p, fen);
    cgame_new(&w.game, &p);
    w.has_last = 0;
    w.sel = -1;
    gk_redraw(w.board);
}

int main(void) {
    int width, height, x, y, cx, cy, n;
    setvbuf(stdout, NULL, _IOLBF, 0);
    gkf_reset(0, 0);
    gkf_refuse(ENODEV);
    CHECK(wc_open(&w, 1) < 0 && errno == ENODEV);
    CHECK(wc_open(&w, 77) == 0 && !strcmp(gkf_title(), "Chess") && gkf_resizable());
    wc_window(&width, &height);
    CHECK(gkf_w() == width && gkf_h() == height && height <= 457);
    gkf_focus(1);
    CHECK(run() && w.cell == WC_CELL && w.level == WC_MEDIUM && !w.two && w.human == CH_WHITE && !w.flipped);
    CHECK(status_says("Your move (White)") && find_text("Medium", GW_INK) && find_text("Moves", GW_MUTED));
    CHECK(corner("a1") == C_DARK && corner("h1") == C_LIGHT && corner("e4") == C_LIGHT && corner("d4") == C_DARK);
    square_win("a1", &x, &y);
    square_win("a8", &cx, &cy);
    CHECK(cy < y);                                      /* White at the bottom */
    CHECK(gkf_menu_find("New game as Black") >= 0 && gkf_menu_find("Playing Chess") >= 0);
    CHECK(gkf_menu_entry(gkf_menu_find("Medium"))->flags & WIN_MENU_RADIO);
    CHECK(gkf_menu_entry(gkf_menu_find("Undo move"))->flags & WIN_MENU_DISABLED);
    /* a piece clicked: gold, dots on e3 and e4; a black piece is not the person's */
    click("e7");
    CHECK(w.sel == -1);
    click("e2");
    CHECK(w.sel == sq_of("e2") && corner("e2") == C_SEL && centre("e3") == C_DOT && centre("e4") == C_DOT);
    CHECK(centre("d3") != C_DOT);
    click("e5");                                        /* nowhere it goes: let go */
    CHECK(w.sel == -1 && corner("e2") != C_SEL);
    play("e2", "e4");
    CHECK(w.game.n == 1 && w.thinking && status_says("Thinking (Medium)..."));
    computer_moves();
    CHECK(w.game.n == 2 && !w.thinking && w.game.pos.side == CH_WHITE && status_says("Your move (White)"));
    CHECK(find_text("1.", GW_MUTED) && find_text("e4", GW_INK) && find_text(w.game.san[1], GW_INK));
    CHECK(!(gkf_menu_entry(gkf_menu_find("Undo move"))->flags & WIN_MENU_DISABLED));
    /* Ctrl+Z takes back the person's move and the answer */
    gkf_key(26, 0);
    CHECK(run() && w.game.n == 0 && w.game.pos.sq[sq_of("e2")] == CH_PAWN && !w.has_last);
    /* the arrows and Enter: the cursor where the last click was, e4; down twice to e2 */
    CHECK(w.cursor == sq_of("e4"));
    gkf_key(WIN_KEY_DOWN, 0);
    gkf_key(WIN_KEY_DOWN, 0);
    CHECK(run() && w.cursor == sq_of("e2"));
    gkf_key('\r', 0);
    CHECK(run() && w.sel == sq_of("e2"));
    gkf_key(WIN_KEY_UP, 0);
    CHECK(run());
    gkf_key(WIN_KEY_UP, WIN_MOD_REPEAT);
    CHECK(run() && w.cursor == sq_of("e4"));
    gkf_key('\r', 0);
    CHECK(run() && w.game.n == 1 && w.game.pos.sq[sq_of("e4")] == CH_PAWN);
    computer_moves();
    CHECK(w.game.n == 2);
    /* a drag: g1 to f3 */
    square_win("g1", &x, &y);
    square_win("f3", &cx, &cy);
    gkf_drag(x + w.cell / 2, y + w.cell / 2, cx + w.cell / 2, cy + w.cell / 2);
    gkf_advance(600);
    CHECK(run() && w.game.n == 3 && w.game.pos.sq[sq_of("f3")] == CH_KNIGHT && w.thinking);
    computer_moves();
    CHECK(w.game.n == 4);
    /* two players: no computer */
    CHECK(gkf_menu_choose(MENU_TWO) && run() && w.two && find_text("Two players", GW_INK));
    CHECK(gkf_menu_entry(gkf_menu_find("Two players"))->flags & WIN_MENU_CHECKED);
    set_position("k7/4P3/8/8/8/8/8/4K3 w - - 0 1");
    play("e7", "e8");
    CHECK(w.promo_from == sq_of("e7") && w.game.n == 0 && status_says("Promote to: Q, R, B or N (Esc: back)"));
    gkf_key(27, 0);                                     /* back */
    CHECK(run() && w.promo_from < 0 && w.game.n == 0 && !gk_box_open(w.ui));
    play("e7", "e8");
    CHECK(w.promo_from == sq_of("e7"));
    gkf_key('n', 0);
    CHECK(run() && w.game.n == 1 && w.game.pos.sq[sq_of("e8")] == CH_KNIGHT && !strcmp(w.game.san[0], "e8=N"));
    set_position("k7/4P3/8/8/8/8/8/4K3 w - - 0 1");
    play("e7", "e8");
    click("e6");                                        /* the third choice down the file: a bishop */
    CHECK(w.game.n == 1 && w.game.pos.sq[sq_of("e8")] == CH_BISHOP);
    /* a checkmate between two players: its banner */
    set_position("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    play("f2", "f3");
    play("e7", "e5");
    CHECK(status_says("Black to move") || w.game.n == 2);
    play("g2", "g4");
    play("d8", "h4");
    CHECK(cgame_status(&w.game) == CH_MATE && find_text("Checkmate: Black wins", C_FOAM));
    CHECK(corner("e1") == C_CHECK && status_says("Checkmate. Ctrl+N: a new game"));
    n = w.game.n;
    click("e1");                                        /* over: nothing chosen */
    CHECK(w.sel == -1 && w.game.n == n);
    /* a new game after the end asks nothing; as Black the computer opens */
    CHECK(gkf_menu_choose(MENU_TWO) && run() && !w.two);
    CHECK(gkf_menu_choose(MENU_NEW_BLACK) && run() && !gk_box_open(w.ui) && w.human == CH_BLACK && w.flipped);
    square_win("a1", &x, &y);
    square_win("a8", &cx, &cy);
    CHECK(cy > y && w.game.n == 0 && w.thinking);       /* Black at the bottom */
    computer_moves();
    CHECK(w.game.n == 1 && w.game.pos.side == CH_BLACK && status_says("Your move (Black)"));
    /* the levels */
    CHECK(gkf_menu_choose(MENU_EASY) && run() && w.level == WC_EASY && find_text("Easy", GW_INK));
    CHECK(gkf_menu_entry(gkf_menu_find("Easy"))->flags & WIN_MENU_RADIO);
    CHECK(!(gkf_menu_entry(gkf_menu_find("Medium"))->flags & WIN_MENU_RADIO));
    /* New during a game asks, Cancel first */
    gkf_key(14, 0);
    CHECK(run() && gk_box_open(w.ui) && find_text("Start a new game?", GW_PAPER));
    gkf_key('\r', 0);
    CHECK(run() && !gk_box_open(w.ui) && w.game.n == 1);
    /* Esc asks to close, Cancel first, Enter keeps it */
    gkf_key(27, 0);
    CHECK(run() && gk_box_open(w.ui) && find_text("Close Chess?", GW_PAPER));
    gkf_find("Cancel", GW_PAPER, &cx, &cy);
    CHECK(gkf_find("Close", GW_INK, &x, &y) && cx < x);
    gkf_key('\r', 0);
    CHECK(run() && !closed && !gk_box_open(w.ui));
    /* Help */
    CHECK(gkf_menu_choose(MENU_HELP) && run() && find_text("Playing Chess", GW_PAPER) && find_text(WC_HELP_1, GW_INK));
    gkf_key('\r', 0);
    run();
    /* the close button asks; Close ends it */
    gkf_close();
    CHECK(run() && gk_box_open(w.ui) && find_text("Close Chess?", GW_PAPER));
    gkf_key(WIN_KEY_RIGHT, 0);
    gkf_key('\r', 0);
    CHECK(!run() && closed);
    wc_close(&w);
    CHECK(!gkf_open());
    /* no game under way: Ctrl+W closes at once */
    gkf_reset(0, 0);
    closed = 0;
    CHECK(wc_open(&w, 5) == 0 && run());
    gkf_key(23, 0);
    CHECK(!run() && closed);
    wc_close(&w);
    /* the smallest window: the board and the moves within it */
    gkf_reset(0, 0);
    closed = 0;
    CHECK(wc_open(&w, 3) == 0);
    gkf_resize(WC_MIN_W, WC_MIN_H);
    CHECK(run() && gkf_w() == WC_MIN_W && w.cell >= WC_CELL_MIN);
    CHECK(w.by + 8 * w.cell + WC_LABEL <= w.bh && w.px + 160 <= w.bw);
    wc_close(&w);
    printf("test_wchess_window: %d checks, %d failed\n", checks, failed);
    return failed != 0;
}
