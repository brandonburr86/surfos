/*
SurfOS user program: wchess
--------------------
File: window.c  Date: 12/10/26
--------------------
Chess's window (window.h), built on the toolkit (gk.h). The toolbar has New, Undo and Flip and
says the level; the board is drawn with the files' letters under it and the ranks' figures beside
it, the moves written down at its right, two to a line, the newest at the bottom. The squares
are sand and sea green; the last move's two squares are tinted, a king in check is coral, the
chosen piece's square gold with a dot on each square it may go to (a ring where it takes). The
pieces are this program's own, drawn here as 16 x 16 silhouettes and scaled: a cream piece with
a dark outline for White, a dark one with a pale outline for Black.

The person moves by clicking a piece and then its square, by dragging it, or by the arrows and
Enter (or Space) on the square the cursor frames. A pawn that reaches the last rank asks its piece
on the board itself: the queen, the rook, the bishop and the knight in the file it reached,
clicked or picked by Q, R, B or N (Esc takes the pawn back). Against the computer, its move comes
after a short timer (so the person's move shows first), searched to its level's depth and time
(Easy plays a little at random). Game > New game as White or as Black, Two players (no computer),
Undo (the person's last move and the computer's answer), Flip board, Easy, Medium and Hard; Esc,
Ctrl+W and the close button close, asking first while a game is under way, Cancel first.
*/
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <surf.h>
#include "window.h"

#define C_LIGHT  0xEDE3C8
#define C_DARK   0x6F9C94
#define C_LAST_L 0xF2E7A2
#define C_LAST_D 0xA9BF7E
#define C_SEL    0xF3C969
#define C_CHECK  0xEE906D
#define C_DOT    0x2E4E49
#define C_CURSOR 0x197D83
#define C_W_FILL 0xFFFDF5
#define C_W_LINE 0x153D49
#define C_B_FILL 0x24363D
#define C_B_LINE 0xDDE6E0
#define C_BANNER 0x0A2029
#define C_FOAM   0xE8F6F1

/* the pieces' silhouettes, by kind (1 pawn .. 6 king): x the piece; its outline is drawn around it */
static const char *const art[7][16] = {
    { 0 },
    { "................", "................", "................", "................",
      "......xxxx......", ".....xxxxxx.....", ".....xxxxxx.....", "......xxxx......",
      ".....xxxxxx.....", "......xxxx......", "......xxxx......", ".....xxxxxx.....",
      "....xxxxxxxx....", "....xxxxxxxx....", "................", "................" },
    { "................", "................", "......x.x.......", ".....xxxxx......",
      "....xxxxxxx.....", "...xxx.xxxxx....", "..xxxxxxxxxxx...", "..xxxxx.xxxxx...",
      "...xx..xxxxxx...", ".......xxxxxx...", "......xxxxxxx...", ".....xxxxxxx....",
      "....xxxxxxxxx...", "...xxxxxxxxxxx..", "................", "................" },
    { "................", ".......xx.......", "......xxxx......", ".....xxx.xx.....",
      ".....xx.xxx.....", ".....xxxxxx.....", "......xxxx......", ".......xx.......",
      "......xxxx......", ".....xxxxxx.....", "......xxxx......", ".....xxxxxx.....",
      "....xxxxxxxx....", "...xxxxxxxxxx...", "................", "................" },
    { "................", "................", "...xx.xxxx.xx...", "...xx.xxxx.xx...",
      "...xxxxxxxxxx...", "....xxxxxxxx....", ".....xxxxxx.....", ".....xxxxxx.....",
      ".....xxxxxx.....", ".....xxxxxx.....", ".....xxxxxx.....", "....xxxxxxxx....",
      "...xxxxxxxxxx...", "...xxxxxxxxxx...", "................", "................" },
    { "................", "..x....xx....x..", "..xx..xxxx..xx..", "..xxx.xxxx.xxx..",
      "..xxxxxxxxxxxx..", "...xxxxxxxxxx...", "...xxxxxxxxxx...", "....xxxxxxxx....",
      ".....xxxxxx.....", ".....xxxxxx.....", "....xxxxxxxx....", "...xxxxxxxxxx...",
      "...xxxxxxxxxx...", "..xxxxxxxxxxxx..", "................", "................" },
    { ".......xx.......", "......xxxx......", ".......xx.......", "....xx.xx.xx....",
      "...xxxxxxxxxx...", "..xxxxxxxxxxxx..", "..xxxxxxxxxxxx..", "...xxxxxxxxxx...",
      "....xxxxxxxx....", ".....xxxxxx.....", ".....xxxxxx.....", "....xxxxxxxx....",
      "...xxxxxxxxxx...", "..xxxxxxxxxxxx..", "................", "................" },
};

static int lit(int kind, int x, int y) {
    return x >= 0 && y >= 0 && x < 16 && y < 16 && art[kind][y][x] == 'x';
}

static void piece(struct gw *win, int x0, int y0, int size, int pc) {
    int k = size / 16 > 0 ? size / 16 : 1, kind = CH_KIND(pc), x, y, dx, dy, off = (size - 16 * k) / 2;
    unsigned fill = CH_COLOR(pc) ? C_B_FILL : C_W_FILL, line = CH_COLOR(pc) ? C_B_LINE : C_W_LINE;
    if(!kind) return;
    for(y = 0; y < 16; y++) for(x = 0; x < 16; x++) {
        int edge = 0;
        if(lit(kind, x, y)) { gw_rect(win, x0 + off + x * k, y0 + off + y * k, k, k, fill); continue; }
        for(dy = -1; dy <= 1 && !edge; dy++) for(dx = -1; dx <= 1; dx++) if(lit(kind, x + dx, y + dy)) { edge = 1; break; }
        if(edge) gw_rect(win, x0 + off + x * k, y0 + off + y * k, k, k, line);
    }
}

/**** layout ****/

void wc_window(int *w, int *h) {
    *w = WC_MARGIN + WC_LABEL + 8 * WC_CELL + 2 * WC_MARGIN + WC_PANEL + WC_MARGIN;
    *h = GK_BUTTON_H + 10 + WC_MARGIN + 8 * WC_CELL + WC_LABEL + WC_MARGIN + GK_STATUS_H;
    if(*w < WC_MIN_W) *w = WC_MIN_W;
    if(*h < WC_MIN_H) *h = WC_MIN_H;
}

void wc_layout(struct cwin *w, int bw, int bh) {
    int rw = (bw - 4 * WC_MARGIN - WC_LABEL - WC_PANEL) / 8, rh = (bh - 2 * WC_MARGIN - WC_LABEL) / 8, cell;
    cell = rw < rh ? rw : rh;
    if(cell < WC_CELL_MIN) cell = WC_CELL_MIN;
    if(cell > WC_CELL_MAX) cell = WC_CELL_MAX;
    w->cell = cell;
    w->bx = WC_MARGIN + WC_LABEL;
    w->by = (bh - 8 * cell - WC_LABEL) / 2;
    if(w->by < WC_MARGIN) w->by = WC_MARGIN;
    w->px = w->bx + 8 * cell + 2 * WC_MARGIN;
    w->py = w->by;
    w->bw = bw;
    w->bh = bh;
}

void wc_square_xy(const struct cwin *w, int sq, int *x, int *y) {
    int f = CH_FILE(sq), r = CH_RANK(sq);
    if(w->flipped) f = 7 - f; else r = 7 - r;
    *x = w->bx + f * w->cell;
    *y = w->by + r * w->cell;
}

int wc_square_at(const struct cwin *w, int x, int y) {
    int f, r;
    if(x < w->bx || y < w->by || x >= w->bx + 8 * w->cell || y >= w->by + 8 * w->cell) return -1;
    f = (x - w->bx) / w->cell;
    r = (y - w->by) / w->cell;
    if(w->flipped) f = 7 - f; else r = 7 - r;
    return CH_SQ(f, r);
}

void wc_limits(int level, struct en_limits *lim) {
    memset(lim, 0, sizeof(*lim));
    switch(level) {
    case WC_EASY: lim->depth = 2; lim->ms = 400; lim->noise = 150; break;
    case WC_MEDIUM: lim->depth = 4; lim->ms = 1200; lim->noise = 12; break;
    default: lim->depth = 40; lim->ms = 3000; break;
    }
}

/**** the state ****/

static const char *const level_names[3] = { "Easy", "Medium", "Hard" };

static int over(const struct cwin *w) {
    return cgame_status(&w->game) != CH_GOING;
}

static int persons_turn(const struct cwin *w) {
    return !over(w) && (w->two || w->game.pos.side == w->human);
}

static int under_way(const struct cwin *w) {
    return w->game.n > 0 && !over(w);
}

/* the legal move from the chosen square to sq (a promotion's piece aside): 1 */
static int target(const struct cwin *w, int sq, struct cmove *m) {
    return w->sel >= 0 && chess_find(&w->game.pos, w->sel, sq, 0, m);
}

/**** drawing ****/

static void disc(struct gw *win, int cx, int cy, int r, unsigned c) {
    int dy;
    for(dy = -r; dy <= r; dy++) {
        int half = 0;
        while((half + 1) * (half + 1) + dy * dy <= r * r) half++;
        gw_rect(win, cx - half, cy + dy, 2 * half + 1, 1, c);
    }
}

static void draw_square(struct gw *win, const struct cwin *w, int sq) {
    const struct cpos *p = &w->game.pos;
    int x, y, light = (CH_FILE(sq) + CH_RANK(sq)) & 1, pc = p->sq[sq], s = w->cell;
    unsigned c = light ? C_LIGHT : C_DARK;
    struct cmove m;
    wc_square_xy(w, sq, &x, &y);
    if(w->has_last && (sq == w->last.from || sq == w->last.to)) c = light ? C_LAST_L : C_LAST_D;
    if(sq == w->sel) c = C_SEL;
    if(CH_KIND(pc) == CH_KING && CH_COLOR(pc) == p->side && chess_in_check(p)) c = C_CHECK;
    gw_rect(win, x, y, s, s, c);
    piece(win, x, y, s, pc);
    if(w->sel >= 0 && w->promo_from < 0 && target(w, sq, &m)) {
        if(pc || (m.flags & CM_EP)) {                   /* a capture: the corners */
            int k = s / 5;
            gw_rect(win, x, y, k, 3, C_DOT); gw_rect(win, x, y, 3, k, C_DOT);
            gw_rect(win, x + s - k, y, k, 3, C_DOT); gw_rect(win, x + s - 3, y, 3, k, C_DOT);
            gw_rect(win, x, y + s - 3, k, 3, C_DOT); gw_rect(win, x, y + s - k, 3, k, C_DOT);
            gw_rect(win, x + s - k, y + s - 3, k, 3, C_DOT); gw_rect(win, x + s - 3, y + s - k, 3, k, C_DOT);
        } else disc(win, x + s / 2, y + s / 2, s / 8, C_DOT);
    }
    if(sq == w->cursor && gk_focused(w->ui) == w->board) {
        gw_frame(win, x, y, s, s, C_CURSOR);
        gw_frame(win, x + 1, y + 1, s - 2, s - 2, C_CURSOR);
    }
}

/* the promotion's choice: four squares down (or up) from the square reached */
static int promo_square(const struct cwin *w, int i) {
    int r = CH_RANK(w->promo_to), step = r == 7 ? -1 : 1;
    return CH_SQ(CH_FILE(w->promo_to), r + i * step);
}

static const int promo_kinds[4] = { CH_QUEEN, CH_ROOK, CH_BISHOP, CH_KNIGHT };

static void draw_moves(struct gw *win, const struct cwin *w, const struct gk_theme *t) {
    int black_first = w->game.start.side == CH_BLACK, lines = (w->game.n + black_first + 1) / 2, room, first, i;
    int y0 = w->py + 20;
    char b[32];
    gw_text(win, w->px, w->py, "Moves", t->muted);
    room = (w->bh - y0 - WC_MARGIN) / 18;
    if(room < 1) room = 1;
    first = lines > room ? lines - room : 0;
    for(i = first; i < lines; i++) {
        int white_half = i * 2 - black_first, y = y0 + (i - first) * 18;
        snprintf(b, sizeof(b), "%d.", w->game.start.fullmove + i);
        gw_text(win, w->px, y, b, t->muted);
        if(white_half >= 0 && white_half < w->game.n) gw_text(win, w->px + 40, y, w->game.san[white_half], t->ink);
        else if(white_half < 0) gw_text(win, w->px + 40, y, "...", t->muted);
        if(white_half + 1 < w->game.n) gw_text(win, w->px + 112, y, w->game.san[white_half + 1], t->ink);
    }
}

static void draw(struct gk_widget *area, struct gw *win, const struct gk_view *vw, void *data) {
    struct cwin *w = data;
    const struct gk_theme *t = gk_theme(w->ui);
    int sq, i;
    char lab[2] = { 0, 0 };
    (void)area;
    if(vw->w != w->bw || vw->h != w->bh) wc_layout(w, vw->w, vw->h);
    gw_rect(win, vw->cx, vw->cy, vw->cw, vw->ch, t->paper);
    gw_frame(win, w->bx - 1, w->by - 1, 8 * w->cell + 2, 8 * w->cell + 2, C_W_LINE);
    for(sq = 0; sq < 128; sq++) if(CH_ON(sq)) draw_square(win, w, sq);
    for(i = 0; i < 8; i++) {                            /* the files and ranks */
        int f = w->flipped ? 7 - i : i, r = w->flipped ? i : 7 - i;
        lab[0] = (char)('a' + f);
        gw_text(win, w->bx + i * w->cell + (w->cell - 8) / 2, w->by + 8 * w->cell + 1, lab, t->muted);
        lab[0] = (char)('1' + r);
        gw_text(win, w->bx - WC_LABEL + 2, w->by + i * w->cell + (w->cell - 16) / 2, lab, t->muted);
    }
    if(w->promo_from >= 0) {                            /* the choice of piece over the file */
        for(i = 0; i < 4; i++) {
            int x, y;
            wc_square_xy(w, promo_square(w, i), &x, &y);
            gw_rect(win, x, y, w->cell, w->cell, C_FOAM);
            gw_frame(win, x, y, w->cell, w->cell, C_CURSOR);
            piece(win, x, y, w->cell, promo_kinds[i] | w->game.pos.side);
        }
    }
    if(over(w)) {
        static const char *const says[] = { "", "Checkmate", "Stalemate: a draw", "Fifty moves: a draw",
                                            "Third repetition: a draw", "No mate possible: a draw" };
        int st = cgame_status(&w->game), y = w->by + 4 * w->cell - 20;
        char b[48];
        if(st == CH_MATE) snprintf(b, sizeof(b), "Checkmate: %s wins", w->game.pos.side ? "White" : "Black");
        else snprintf(b, sizeof(b), "%s", says[st]);
        gw_rect(win, w->bx, y, 8 * w->cell, 40, C_BANNER);
        gw_text(win, w->bx + (8 * w->cell - gw_text_width(b)) / 2, y + 12, b, C_FOAM);
    }
    draw_moves(win, w, t);
}

/**** the moves ****/

static void status_text(const struct cwin *w, char *b, int n) {
    const char *who = w->game.pos.side ? "Black" : "White";
    int st = cgame_status(&w->game);
    if(w->msg[0]) snprintf(b, (size_t)n, "%s", w->msg);
    else if(st == CH_MATE) snprintf(b, (size_t)n, "Checkmate. Ctrl+N: a new game");
    else if(st != CH_GOING) snprintf(b, (size_t)n, "A draw. Ctrl+N: a new game");
    else if(w->thinking) snprintf(b, (size_t)n, "Thinking (%s)...", level_names[w->level]);
    else if(w->promo_from >= 0) snprintf(b, (size_t)n, "Promote to: Q, R, B or N (Esc: back)");
    else if(w->two) snprintf(b, (size_t)n, "%s to move%s", who, chess_in_check(&w->game.pos) ? ": check" : "");
    else snprintf(b, (size_t)n, "Your move%s (%s)", chess_in_check(&w->game.pos) ? ": check" : "", who);
}

static void refresh(struct cwin *w) {
    char b[WC_STATUS + 16];
    gk_redraw(w->board);
    status_text(w, b, sizeof(b));
    if(strcmp(gk_text(w->status), b)) gk_set_text(w->status, b);
    snprintf(b, sizeof(b), "%s", w->two ? "Two players" : level_names[w->level]);
    if(strcmp(gk_text(w->level_lbl), b)) gk_set_text(w->level_lbl, b);
    gk_enable(w->undo_btn, w->game.n > 0 && !w->thinking);
    gk_menu_enable(w->ui, MENU_UNDO, w->game.n > 0 && !w->thinking);
    gk_menu_check(w->ui, MENU_TWO, w->two);
    gk_menu_check(w->ui, MENU_FLIP, w->flipped);
    gk_menu_check(w->ui, MENU_EASY, w->level == WC_EASY);
    gk_menu_check(w->ui, MENU_MEDIUM, w->level == WC_MEDIUM);
    gk_menu_check(w->ui, MENU_HARD, w->level == WC_HARD);
}

static void computer_due(struct cwin *w) {
    if(w->two || over(w) || w->game.pos.side == w->human) { w->thinking = 0; return; }
    w->thinking = 1;
    gk_timer(w->ui, TIMER_THINK, WC_THINK_DELAY, 0);
}

static void played(struct cwin *w, const struct cmove *m) {
    w->last = *m;
    w->has_last = 1;
    w->sel = -1;
    w->promo_from = w->promo_to = -1;
    w->msg[0] = 0;
    computer_due(w);
}

static void try_move(struct cwin *w, int from, int to, int promo) {
    struct cmove m;
    if(!chess_find(&w->game.pos, from, to, promo, &m)) return;
    if((m.flags & CM_PROMO) && !promo) {                /* the piece is asked for on the board */
        w->promo_from = from;
        w->promo_to = to;
        return;
    }
    if(cgame_play(&w->game, &m)) played(w, &m);
}

static void computer(struct cwin *w) {
    struct en_limits lim;
    struct en_result r;
    w->thinking = 0;
    if(w->two || over(w) || w->game.pos.side == w->human) return;
    wc_limits(w->level, &lim);
    lim.now = w->clock;
    lim.seed = w->seed = w->seed * 1103515245u + 12345u;
    if(engine_think(&w->game, &lim, &r) && cgame_play(&w->game, &r.move)) {
        w->last = r.move;
        w->has_last = 1;
    }
}

static void choose(struct cwin *w, int sq) {
    const struct cpos *p = &w->game.pos;
    if(w->promo_from >= 0) {
        int i;
        for(i = 0; i < 4; i++) if(promo_square(w, i) == sq) { try_move(w, w->promo_from, w->promo_to, promo_kinds[i]); return; }
        w->promo_from = w->promo_to = -1;               /* elsewhere: the pawn goes back */
        w->sel = -1;
        return;
    }
    if(!persons_turn(w) || sq < 0) return;
    if(p->sq[sq] && CH_COLOR(p->sq[sq]) == p->side) { w->sel = sq == w->sel ? -1 : sq; return; }
    if(w->sel >= 0) {
        struct cmove m;
        if(target(w, sq, &m)) try_move(w, w->sel, sq, 0);
        else w->sel = -1;
    }
}

static void new_game(struct cwin *w, int side) {
    cgame_new(&w->game, NULL);
    w->human = side;
    w->flipped = side == CH_BLACK;
    w->sel = -1;
    w->press = -1;
    w->promo_from = w->promo_to = -1;
    w->has_last = 0;
    w->cursor = side == CH_BLACK ? CH_SQ(4, 6) : CH_SQ(4, 1);
    w->msg[0] = 0;
    gk_timer_stop(w->ui, TIMER_THINK);
    computer_due(w);
}

static void ask_new(struct cwin *w, int side) {
    if(w->asking) return;
    if(!under_way(w)) { new_game(w, side); return; }
    w->asking = BOX_NEW;
    w->ask_side = side;
}

static int ask_close(struct cwin *w) {
    if(!under_way(w)) return 0;
    if(!w->asking) w->asking = BOX_CLOSE;
    return 1;
}

static void undo(struct cwin *w) {
    if(w->thinking || !w->game.n) return;
    cgame_takeback(&w->game);
    /* against the computer: back to the person's own move */
    if(!w->two && w->game.pos.side != w->human && w->game.n) cgame_takeback(&w->game);
    w->sel = -1;
    w->promo_from = w->promo_to = -1;
    w->has_last = 0;
    if(w->game.n) {
        w->last = w->game.undo[w->game.n - 1].m;
        w->has_last = 1;
    }
    w->msg[0] = 0;
    computer_due(w);                                    /* a take-back to the computer's turn (it began as White) */
}

static void set_level(struct cwin *w, int level) {
    w->level = level;
    w->two = 0;
    computer_due(w);
}

static void move_cursor(struct cwin *w, int df, int dr) {
    int f = CH_FILE(w->cursor), r = CH_RANK(w->cursor);
    if(w->flipped) { df = -df; dr = -dr; }
    f += df;
    r += dr;
    if(f < 0) f = 0;
    if(f > 7) f = 7;
    if(r < 0) r = 0;
    if(r > 7) r = 7;
    w->cursor = CH_SQ(f, r);
}

static int key(struct cwin *w, int k, unsigned mods) {
    switch(k) {
    case WIN_KEY_UP: move_cursor(w, 0, 1); return 1;
    case WIN_KEY_DOWN: move_cursor(w, 0, -1); return 1;
    case WIN_KEY_LEFT: move_cursor(w, -1, 0); return 1;
    case WIN_KEY_RIGHT: move_cursor(w, 1, 0); return 1;
    }
    if(mods & WIN_MOD_REPEAT) return 1;
    if(w->promo_from >= 0) {
        int i, c = k | 0x20;
        for(i = 0; i < 4; i++) if(c == "qrbn"[i]) { try_move(w, w->promo_from, w->promo_to, promo_kinds[i]); return 1; }
        if(k == 27) { w->promo_from = w->promo_to = -1; w->sel = -1; return 1; }
        if(k == '\r' || k == ' ') { choose(w, w->cursor); return 1; }
        return 1;
    }
    switch(k) {
    case '\r': case ' ': choose(w, w->cursor); break;
    case 'f': case 'F': w->flipped = !w->flipped; break;
    case 26: case 'u': case 'U': undo(w); break;
    case 14: ask_new(w, w->human); break;
    case 27:
        if(w->sel >= 0) { w->sel = -1; break; }
        /* fall through */
    case 23:
        if(!ask_close(w)) return 0;
        break;
    }
    return 1;
}

int wc_event(struct cwin *w, const struct gk_event *ev) {
    switch(ev->type) {
    case GK_EV_CLOSE:
        if(!ask_close(w)) return 0;
        break;
    case GK_EV_ANSWER:
        if(!w->asking || ev->id != w->asking) break;
        if(ev->value == 1) {
            if(w->asking == BOX_CLOSE) return 0;
            new_game(w, w->ask_side);
        }
        w->asking = w->asked = 0;
        gk_focus(w->board);
        break;
    case GK_EV_CLICK:
        switch(ev->id) {
        case ID_NEW: ask_new(w, w->human); break;
        case ID_UNDO: undo(w); break;
        case ID_FLIP: w->flipped = !w->flipped; break;
        }
        gk_focus(w->board);
        break;
    case GK_EV_MENU:
        switch(ev->id) {
        case MENU_NEW_WHITE: ask_new(w, CH_WHITE); break;
        case MENU_NEW_BLACK: ask_new(w, CH_BLACK); break;
        case MENU_TWO:
            w->two = !w->two;
            if(!w->two) w->human = w->game.pos.side;    /* the computer takes the side not to move */
            computer_due(w);
            break;
        case MENU_UNDO: undo(w); break;
        case MENU_FLIP: w->flipped = !w->flipped; break;
        case MENU_EASY: set_level(w, WC_EASY); break;
        case MENU_MEDIUM: set_level(w, WC_MEDIUM); break;
        case MENU_HARD: set_level(w, WC_HARD); break;
        case MENU_CLOSE: if(!ask_close(w)) return 0; break;
        case MENU_HELP: gk_message(w->ui, BOX_HELP, "Playing Chess", WC_HELP_1, WC_HELP_2); break;
        }
        break;
    case GK_EV_KEY:
        if(ev->w && ev->w != w->board) break;
        if(!key(w, ev->value, ev->mods)) return 0;
        break;
    case GK_EV_POINTER:
        if(ev->w != w->board) break;
        if(ev->value & WIN_BUTTON_LEFT) {               /* a press: chosen, and maybe a drag begins */
            int sq = wc_square_at(w, ev->x, ev->y);
            int had = w->sel;
            choose(w, sq);
            w->press = sq >= 0 && w->sel == sq && had != sq ? sq : -1;
            if(sq >= 0) w->cursor = sq;
        } else if(!ev->buttons && w->press >= 0) {      /* let go: on another square, the drag's move */
            int sq = wc_square_at(w, ev->x, ev->y);
            if(sq >= 0 && sq != w->press && w->sel == w->press) choose(w, sq);
            w->press = -1;
        }
        break;
    case GK_EV_TIMER:
        if(ev->id == TIMER_THINK && w->thinking) computer(w);
        break;
    case GK_EV_FOCUS:
    case GK_EV_THEME:
        break;
    }
    if(w->asking != w->asked) {
        w->asked = w->asking;
        if(w->asking == BOX_NEW)
            gk_confirm(w->ui, BOX_NEW, "Start a new game?", "A game is under way: a new one ends it.", "", "Cancel",
                       "New game", NULL);
        else if(w->asking == BOX_CLOSE)
            gk_confirm(w->ui, BOX_CLOSE, "Close Chess?", "A game is under way: it ends with the window.", "", "Cancel",
                       "Close", NULL);
    }
    refresh(w);
    return 1;
}

int wc_open(struct cwin *w, unsigned seed) {
    struct gk_widget *root, *bar;
    int width, height, m;
    memset(w, 0, sizeof(*w));
    w->seed = seed;
    w->level = WC_MEDIUM;
    w->clock = uptime;
    wc_window(&width, &height);
    w->ui = gk_open_limits("Chess", width, height, WC_MIN_W, WC_MIN_H, 0, 0, WIN_RESIZABLE);
    if(!w->ui) return -1;
    root = gk_root(w->ui);
    bar = gk_hbox(root, 10);
    gk_pad(bar, 5);
    gk_button(bar, "New", ID_NEW);
    w->undo_btn = gk_button(bar, "Undo", ID_UNDO);
    gk_button(bar, "Flip", ID_FLIP);
    gk_spacer(bar);
    w->level_lbl = gk_label(bar, "Two players");
    w->board = gk_area(root, ID_BOARD, GK_FOCUSABLE, draw, w);
    gk_grow(w->board, 1, 1);
    w->status = gk_status(root);
    m = gk_menu(w->ui, "Game");
    gk_menu_item(w->ui, m, MENU_NEW_WHITE, "New game as White", GK_CTRL | 'N', 0);
    gk_menu_item(w->ui, m, MENU_NEW_BLACK, "New game as Black", 0, 0);
    gk_menu_item(w->ui, m, MENU_TWO, "Two players", 0, GK_ITEM_CHECK);
    gk_menu_line(w->ui, m);
    gk_menu_item(w->ui, m, MENU_UNDO, "Undo move", GK_CTRL | 'Z', 0);
    gk_menu_item(w->ui, m, MENU_FLIP, "Flip board", 'F', GK_ITEM_CHECK);
    gk_menu_line(w->ui, m);
    gk_menu_item(w->ui, m, MENU_EASY, "Easy", 0, GK_ITEM_RADIO);
    gk_menu_item(w->ui, m, MENU_MEDIUM, "Medium", 0, GK_ITEM_RADIO | GK_ITEM_ON);
    gk_menu_item(w->ui, m, MENU_HARD, "Hard", 0, GK_ITEM_RADIO);
    gk_menu_line(w->ui, m);
    gk_menu_item(w->ui, m, MENU_CLOSE, "Close", GK_CTRL | 'W', 0);
    m = gk_menu(w->ui, "Help");
    gk_menu_item(w->ui, m, MENU_HELP, "Playing Chess", 0, 0);
    gk_focus(w->board);
    new_game(w, CH_WHITE);
    refresh(w);
    if(!gk_ok(w->ui)) {
        gk_close(w->ui);
        w->ui = NULL;
        errno = ENOMEM;
        return -1;
    }
    return 0;
}

void wc_close(struct cwin *w) {
    gk_close(w->ui);
    w->ui = NULL;
}
