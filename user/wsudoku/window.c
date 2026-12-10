/*
SurfOS user program: wsudoku
--------------------
File: window.c  Date: 12/10/26
--------------------
Sudoku's window (window.h), built on the toolkit (gk.h). The toolbar has New, Undo, Hint and Notes
(its label says whether digits typed are notes), the level and the clock. The board is drawn on
paper: the givens in ink, the player's digits in teal, a digit that meets its twin in its row,
column or box in coral (and with Show mistakes, one the solution does not have, on a coral
wash); the chosen cell foam, its row, column and box a lighter wash, and the cells holding its
digit a little darker, so a digit's places show at a glance. Notes are small digits in a 3 x 3
of the cell, drawn with a 3 x 5 figure set of this program's own. Beside the board, a pad: the
digits 1 to 9 (one placed nine times greyed), Erase, Notes and Hint, for the pointer.

Keys: the arrows (and Home, End) move the chosen cell; 1-9 put a digit (a note in Notes mode);
0, Backspace, Delete and Space clear; N switches Notes; H gives a hint; Ctrl+Z and U undo; Esc,
Ctrl+W and the close button close, asking first while a puzzle is begun and not solved, Cancel
first. Game > New game, and a level (Easy, Medium, Hard) start a new puzzle, also asking first.
The clock runs while the window has the focus and the puzzle is unsolved. The board repaints as
a whole on a change (a few hundred pixels square); the clock's second changes only its label.
*/
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <surf.h>
#include "window.h"

#define C_CELL   0xFFFDF5
#define C_WASH   0xE7F1EC               /* the chosen cell's row, column and box */
#define C_SAME   0xC9E6DD               /* cells holding the chosen cell's digit */
#define C_SEL    0xB8E9D9               /* the chosen cell */
#define C_WRONG  0xF6D2C4               /* a wrong digit's cell, with Show mistakes */
#define C_THIN   0xC9CFC4
#define C_THICK  0x153D49
#define C_GIVEN  0x153D49
#define C_MINE   0x197D83
#define C_CLASH  0xD0603E
#define C_NOTE   0x6C888C
#define C_KEY    0xDEE3D8
#define C_KEY_ON 0x197D83
#define C_KEY_TXT 0x153D49
#define C_KEY_OFF 0xA9B4B0
#define C_BANNER 0x0A2029
#define C_FOAM   0xE8F6F1

/* the notes' figures, 3 x 5, a row of 3 bits each (high bit at the left) */
static const unsigned char tiny[10][5] = {
    { 7, 5, 5, 5, 7 }, { 2, 6, 2, 2, 7 }, { 7, 1, 7, 4, 7 }, { 7, 1, 3, 1, 7 }, { 5, 5, 7, 1, 1 },
    { 7, 4, 7, 1, 7 }, { 7, 4, 7, 5, 7 }, { 7, 1, 2, 2, 2 }, { 7, 5, 7, 5, 7 }, { 7, 5, 7, 1, 7 },
};

/**** layout ****/

static int board_side(int cell) {
    return 9 * cell + 4;                                /* the cells and the boxes' thick lines between */
}

void wd_window(int *w, int *h) {
    *w = WD_MARGIN + board_side(WD_CELL) + WD_MARGIN + WD_PAD_W + WD_MARGIN;
    *h = WD_BAR_H + WD_MARGIN + board_side(WD_CELL) + WD_MARGIN + GK_STATUS_H;
    if(*w < WD_MIN_W) *w = WD_MIN_W;
    if(*h < WD_MIN_H) *h = WD_MIN_H;
}

void wd_layout(struct sdwin *w, int bw, int bh) {
    int rw = (bw - 3 * WD_MARGIN - WD_PAD_W - 4) / 9, rh = (bh - 2 * WD_MARGIN - 4) / 9, cell, x, y;
    cell = rw < rh ? rw : rh;
    if(cell < WD_CELL_MIN) cell = WD_CELL_MIN;
    if(cell > WD_CELL_MAX) cell = WD_CELL_MAX;
    x = (bw - (board_side(cell) + WD_MARGIN + WD_PAD_W)) / 2;
    y = (bh - board_side(cell)) / 2;
    w->cell = cell;
    w->bx = x > WD_MARGIN ? x : WD_MARGIN;
    w->by = y > WD_MARGIN ? y : WD_MARGIN;
    w->px = w->bx + board_side(cell) + WD_MARGIN;
    w->py = w->by;
    w->bw = bw;
    w->bh = bh;
}

/* a cell's top left in the board: a thick line before every third */
static void cell_xy(const struct sdwin *w, int c, int *x, int *y) {
    int col = c % 9, row = c / 9;
    *x = w->bx + 1 + col * w->cell + col / 3;
    *y = w->by + 1 + row * w->cell + row / 3;
}

static int cell_at(const struct sdwin *w, int x, int y) {
    int c;
    for(c = 0; c < SD_N; c++) {
        int cx, cy;
        cell_xy(w, c, &cx, &cy);
        if(x >= cx && y >= cy && x < cx + w->cell && y < cy + w->cell) return c;
    }
    return -1;
}

int wd_pad_key(const struct sdwin *w, int x, int y) {
    int col, row;
    x -= w->px;
    y -= w->py;
    if(x < 0 || y < 0) return -1;
    col = x / (WD_PAD_KEY + 6);
    row = y / (WD_PAD_KEY + 6);
    if(col > 2 || row > 3 || x % (WD_PAD_KEY + 6) >= WD_PAD_KEY || y % (WD_PAD_KEY + 6) >= WD_PAD_KEY) return -1;
    return row * 3 + col;
}

unsigned wd_ms(const struct sdwin *w, unsigned now) {
    return w->since ? w->played + (now - w->since) : w->played;
}

/**** drawing ****/

static void note(struct gw *win, int x, int y, int d, int k, unsigned c) {
    int r, b;
    for(r = 0; r < 5; r++) for(b = 0; b < 3; b++)
        if(tiny[d][r] & (4 >> b)) gw_rect(win, x + b * k, y + r * k, k, k, c);
}

static int sees(int a, int b) {
    return a / 9 == b / 9 || a % 9 == b % 9 || (a / 27 == b / 27 && a % 9 / 3 == b % 9 / 3);
}

static void draw_cell(struct gw *win, const struct sdwin *w, int c) {
    const struct sudoku *g = &w->game;
    int x, y, s = w->cell, d = g->value[c], seld = g->value[w->sel];
    unsigned bg = C_CELL, fg;
    char t[2];
    cell_xy(w, c, &x, &y);
    if(c == w->sel) bg = C_SEL;
    else if(d && seld && d == seld) bg = C_SAME;
    else if(sees(c, w->sel)) bg = C_WASH;
    if(w->mistakes && !g->given[c] && sudoku_wrong(g, c)) bg = C_WRONG;
    gw_rect(win, x, y, s, s, bg);
    if(d) {
        int scale = s >= 36 ? 2 : 1;
        t[0] = (char)('0' + d);
        t[1] = 0;
        fg = g->given[c] ? C_GIVEN : sudoku_conflict(g, c) ? C_CLASH : C_MINE;
        gw_text_scaled(win, x + (s - 8 * scale) / 2, y + (s - 16 * scale) / 2, t, fg, scale);
        if(g->given[c] && scale == 2) gw_text_scaled(win, x + (s - 16) / 2 + 1, y + (s - 32) / 2, t, fg, 2);
    } else if(g->notes[c]) {
        int k = s >= 40 ? 2 : 1, step = s / 3, i;
        for(i = 1; i <= 9; i++) if(g->notes[c] & (1 << i))
            note(win, x + (i - 1) % 3 * step + (step - 3 * k) / 2, y + (i - 1) / 3 * step + (step - 5 * k) / 2, i, k,
                 C_NOTE);
    }
}

static void draw_pad(struct gw *win, const struct sdwin *w, const struct gk_theme *t) {
    static const char *const words[3] = { "Erase", "Notes", "Hint" };
    int k;
    (void)t;
    for(k = 0; k < 12; k++) {
        int x = w->px + k % 3 * (WD_PAD_KEY + 6), y = w->py + k / 3 * (WD_PAD_KEY + 6);
        unsigned bg = C_KEY, fg = C_KEY_TXT;
        if(k < 9) {
            char s[2] = { (char)('1' + k), 0 };
            if(sudoku_count_digit(&w->game, k + 1) >= 9) fg = C_KEY_OFF;
            gw_rect(win, x, y, WD_PAD_KEY, WD_PAD_KEY, bg);
            gw_text_scaled(win, x + (WD_PAD_KEY - 16) / 2, y + (WD_PAD_KEY - 32) / 2, s, fg, 2);
        } else {
            if(k == WD_KEY_NOTES && w->notes) { bg = C_KEY_ON; fg = C_FOAM; }
            gw_rect(win, x, y, WD_PAD_KEY, WD_PAD_KEY, bg);
            /* five letters do not fit a key of 40: the word under it, a mark in it */
            if(k == WD_KEY_ERASE) gw_rect(win, x + 12, y + 18, 16, 4, fg);
            else if(k == WD_KEY_NOTES) {
                note(win, x + 8, y + 9, 1, 2, fg); note(win, x + 17, y + 9, 2, 2, fg); note(win, x + 26, y + 9, 3, 2, fg);
            } else gw_text_scaled(win, x + 12, y + 4, "?", fg, 2);
            gw_text(win, x + (WD_PAD_KEY - gw_text_width(words[k - 9])) / 2, y + WD_PAD_KEY + 2, words[k - 9],
                    C_NOTE);
        }
    }
}

static void draw(struct gk_widget *area, struct gw *win, const struct gk_view *vw, void *data) {
    struct sdwin *w = data;
    const struct gk_theme *t = gk_theme(w->ui);
    int c, side, i;
    (void)area;
    if(vw->w != w->bw || vw->h != w->bh) wd_layout(w, vw->w, vw->h);
    side = board_side(w->cell);
    gw_rect(win, vw->cx, vw->cy, vw->cw, vw->ch, t->paper);
    gw_rect(win, w->bx - 1, w->by - 1, side + 2, side + 2, C_THICK);
    gw_rect(win, w->bx + 1, w->by + 1, side - 2, side - 2, C_THIN);       /* the thin lines show between cells */
    for(i = 1; i < 3; i++) {                            /* the boxes' lines */
        int at = 1 + i * 3 * w->cell + (i - 1);
        gw_rect(win, w->bx + at, w->by, 1, side, C_THICK);
        gw_rect(win, w->bx, w->by + at, side, 1, C_THICK);
    }
    for(c = 0; c < SD_N; c++) {
        int x, y;
        cell_xy(w, c, &x, &y);
        /* each cell one pixel smaller than its pitch: the thin line is what shows between */
        draw_cell(win, w, c);
        if(c % 9 % 3 != 2) gw_rect(win, x + w->cell - 1, y, 1, w->cell, C_THIN);
        if(c / 9 % 3 != 2) gw_rect(win, x, y + w->cell - 1, w->cell, 1, C_THIN);
    }
    if(w->solved) {
        char b[48];
        unsigned s = w->played / 1000;
        int y = w->by + side / 2 - 20;
        snprintf(b, sizeof(b), "Solved in %u:%02u", s / 60, s % 60);
        gw_rect(win, w->bx, y, side, 40, C_BANNER);
        gw_text(win, w->bx + (side - gw_text_width(b)) / 2, y + 12, b, C_FOAM);
    }
    draw_pad(win, w, t);
}

/**** the clock, the bar and the status ****/

static void clock_run(struct sdwin *w, unsigned now) {
    int run = w->focused && !w->solved && !w->asking;
    if(run && !w->since) w->since = now ? now : 1;
    else if(!run && w->since) { w->played += now - w->since; w->since = 0; }
}

static void refresh(struct sdwin *w, unsigned now) {
    char b[WD_STATUS + 16];
    unsigned s;
    clock_run(w, now);
    s = wd_ms(w, now) / 1000;
    snprintf(b, sizeof(b), "%u:%02u", s / 60, s % 60);
    if(strcmp(gk_text(w->clock_lbl), b)) gk_set_text(w->clock_lbl, b);
    if(strcmp(gk_text(w->level_lbl), sudoku_level_names[w->game.level])) gk_set_text(w->level_lbl, sudoku_level_names[w->game.level]);
    if(strcmp(gk_text(w->notes_btn), w->notes ? "Notes on" : "Notes off"))
        gk_set_text(w->notes_btn, w->notes ? "Notes on" : "Notes off");
    gk_enable(w->undo_btn, w->game.undo_n > 0 && !w->solved);
    gk_menu_enable(w->ui, MENU_UNDO, w->game.undo_n > 0 && !w->solved);
    gk_menu_enable(w->ui, MENU_HINT, !w->solved);
    gk_menu_check(w->ui, MENU_NOTES, w->notes);
    gk_menu_check(w->ui, MENU_MISTAKES, w->mistakes);
    gk_menu_check(w->ui, MENU_EASY, w->level == SD_EASY);
    gk_menu_check(w->ui, MENU_MEDIUM, w->level == SD_MEDIUM);
    gk_menu_check(w->ui, MENU_HARD, w->level == SD_HARD);
    if(w->msg[0]) snprintf(b, sizeof(b), "%s", w->msg);
    else if(w->solved) snprintf(b, sizeof(b), "Solved. Ctrl+N: a new puzzle");
    else if(w->notes) snprintf(b, sizeof(b), "Notes: digits typed pencil in or out. N: back to digits");
    else snprintf(b, sizeof(b), "%s, %d given: pick a cell, type a digit", sudoku_level_names[w->game.level],
                  sudoku_givens(&w->game));
    if(strcmp(gk_text(w->status), b)) gk_set_text(w->status, b);
    if(w->since) gk_timer(w->ui, TIMER_CLOCK, (int)(1000 - wd_ms(w, now) % 1000), 0);
    else gk_timer_stop(w->ui, TIMER_CLOCK);
}

/**** the moves ****/

static int begun(const struct sdwin *w) {
    return w->game.moves > 0 && !w->solved;
}

static void new_puzzle(struct sdwin *w, int level) {
    w->level = level;
    sudoku_new(&w->game, level, sudoku_next(&w->rng));
    w->sel = 40;
    w->solved = 0;
    w->played = 0;
    w->since = 0;
    w->msg[0] = 0;
    if(w->board) gk_redraw(w->board);
}

static void check_solved(struct sdwin *w, unsigned now) {
    int lv = w->game.level;
    if(w->solved || !sudoku_solved(&w->game)) return;
    w->solved = 1;
    clock_run(w, now);
    if(w->game.hints) snprintf(w->msg, sizeof(w->msg), "Solved, with %d hint%s", w->game.hints, w->game.hints == 1 ? "" : "s");
    else if(!w->best[lv] || w->played < w->best[lv]) {
        w->best[lv] = w->played;
        snprintf(w->msg, sizeof(w->msg), "Solved: the best %s time yet", sudoku_level_names[lv]);
    } else {
        unsigned s = w->best[lv] / 1000;
        snprintf(w->msg, sizeof(w->msg), "Solved (best %s time %u:%02u)", sudoku_level_names[lv], s / 60, s % 60);
    }
}

static void put_digit(struct sdwin *w, int d, unsigned now) {
    if(w->solved) return;
    w->msg[0] = 0;
    if(w->game.given[w->sel]) {
        snprintf(w->msg, sizeof(w->msg), "That digit is given");
        return;
    }
    if(d && w->notes) {
        if(w->game.value[w->sel]) snprintf(w->msg, sizeof(w->msg), "Notes go in empty cells");
        else sudoku_note(&w->game, w->sel, d);
    } else if(sudoku_set(&w->game, w->sel, d) && d && sudoku_conflict(&w->game, w->sel))
        snprintf(w->msg, sizeof(w->msg), "%d is already in that row, column or box", d);
    check_solved(w, now);
    gk_redraw(w->board);
}

static void hint(struct sdwin *w, unsigned now) {
    int c;
    if(w->solved) return;
    c = sudoku_hint(&w->game, w->sel);
    if(c >= 0) {
        w->sel = c;
        snprintf(w->msg, sizeof(w->msg), "Hint: %d in row %d, column %d", w->game.value[c], c / 9 + 1, c % 9 + 1);
    }
    check_solved(w, now);
    gk_redraw(w->board);
}

static void undo(struct sdwin *w) {
    if(w->solved) return;
    if(sudoku_undo(&w->game)) w->msg[0] = 0;
    gk_redraw(w->board);
}

static void toggle_notes(struct sdwin *w) {
    w->notes = !w->notes;
    w->msg[0] = 0;
    gk_redraw(w->board);
}

static void ask_new(struct sdwin *w, int level) {
    if(w->asking) return;
    if(!begun(w)) { new_puzzle(w, level); return; }
    w->asking = BOX_NEW;
    w->ask_level = level;
}

static int ask_close(struct sdwin *w) {
    if(!begun(w)) return 0;
    if(!w->asking) w->asking = BOX_CLOSE;
    return 1;
}

static void move_sel(struct sdwin *w, int dx, int dy) {
    int x = w->sel % 9 + dx, y = w->sel / 9 + dy;
    x = (x + 9) % 9;
    y = (y + 9) % 9;
    w->sel = y * 9 + x;
    gk_redraw(w->board);
}

/* a key: 0 when the window is to close */
static int key(struct sdwin *w, int k, unsigned mods, unsigned now) {
    switch(k) {
    case WIN_KEY_UP: move_sel(w, 0, -1); return 1;
    case WIN_KEY_DOWN: move_sel(w, 0, 1); return 1;
    case WIN_KEY_LEFT: move_sel(w, -1, 0); return 1;
    case WIN_KEY_RIGHT: move_sel(w, 1, 0); return 1;
    case WIN_KEY_HOME: move_sel(w, -(w->sel % 9), 0); return 1;
    case WIN_KEY_END: move_sel(w, 8 - w->sel % 9, 0); return 1;
    }
    if(mods & WIN_MOD_REPEAT) return 1;
    if(k >= '1' && k <= '9') put_digit(w, k - '0', now);
    else if(k == '0' || k == ' ' || k == 127 || k == 8 || k == WIN_KEY_DELETE) put_digit(w, 0, now);
    else if(k == 'n' || k == 'N') toggle_notes(w);
    else if(k == 'h' || k == 'H') hint(w, now);
    else if(k == 'u' || k == 'U' || k == 26) undo(w);
    else if(k == 14) ask_new(w, w->level);              /* Ctrl+N */
    else if(k == 27 || k == 23) { if(!ask_close(w)) return 0; }
    return 1;
}

static void pad(struct sdwin *w, int k, unsigned now) {
    if(k < 0) return;
    if(k < 9) put_digit(w, k + 1, now);
    else if(k == WD_KEY_ERASE) put_digit(w, 0, now);
    else if(k == WD_KEY_NOTES) toggle_notes(w);
    else hint(w, now);
}

int wd_event(struct sdwin *w, const struct gk_event *ev) {
    unsigned now = uptime();
    switch(ev->type) {
    case GK_EV_CLOSE:
        if(!ask_close(w)) return 0;
        break;
    case GK_EV_ANSWER:
        if(!w->asking || ev->id != w->asking) break;
        if(ev->value == 1) {
            if(w->asking == BOX_CLOSE) return 0;
            new_puzzle(w, w->ask_level);
        }
        w->asking = w->asked = 0;
        gk_focus(w->board);
        break;
    case GK_EV_CLICK:
        switch(ev->id) {
        case ID_NEW: ask_new(w, w->level); break;
        case ID_UNDO: undo(w); break;
        case ID_HINT: hint(w, now); break;
        case ID_NOTES: toggle_notes(w); break;
        }
        gk_focus(w->board);
        break;
    case GK_EV_MENU:
        switch(ev->id) {
        case MENU_NEW: ask_new(w, w->level); break;
        case MENU_EASY: ask_new(w, SD_EASY); break;
        case MENU_MEDIUM: ask_new(w, SD_MEDIUM); break;
        case MENU_HARD: ask_new(w, SD_HARD); break;
        case MENU_UNDO: undo(w); break;
        case MENU_HINT: hint(w, now); break;
        case MENU_NOTES: toggle_notes(w); break;
        case MENU_MISTAKES: w->mistakes = !w->mistakes; gk_redraw(w->board); break;
        case MENU_CLOSE: if(!ask_close(w)) return 0; break;
        case MENU_HELP: gk_message(w->ui, BOX_HELP, "Playing Sudoku", WD_HELP_1, WD_HELP_2); break;
        }
        break;
    case GK_EV_KEY:
        if(ev->w && ev->w != w->board) break;
        if(!key(w, ev->value, ev->mods, now)) return 0;
        break;
    case GK_EV_POINTER:
        if(ev->w == w->board && (ev->value & WIN_BUTTON_LEFT)) {
            int c = cell_at(w, ev->x, ev->y);
            if(c >= 0) { w->sel = c; gk_redraw(w->board); }
            else pad(w, wd_pad_key(w, ev->x, ev->y), now);
        }
        break;
    case GK_EV_FOCUS:
        if(ev->w == w->board) w->focused = ev->value;
        break;
    case GK_EV_THEME:
        gk_redraw(w->board);
        break;
    }
    if(w->asking != w->asked) {
        w->asked = w->asking;
        if(w->asking == BOX_NEW)
            gk_confirm(w->ui, BOX_NEW, "Start a new puzzle?", "This one is begun: a new one ends it.", "", "Cancel",
                       "New puzzle", NULL);
        else if(w->asking == BOX_CLOSE)
            gk_confirm(w->ui, BOX_CLOSE, "Close Sudoku?", "This puzzle is begun: it ends with the window.", "",
                       "Cancel", "Close", NULL);
    }
    refresh(w, now);
    return 1;
}

int wd_open(struct sdwin *w, unsigned seed) {
    struct gk_widget *root, *bar;
    int width, height, m;
    memset(w, 0, sizeof(*w));
    w->rng = sudoku_seed(seed);
    w->level = SD_EASY;
    new_puzzle(w, SD_EASY);
    wd_window(&width, &height);
    w->ui = gk_open_limits("Sudoku", width, height, WD_MIN_W, WD_MIN_H, 0, 0, WIN_RESIZABLE);
    if(!w->ui) return -1;
    root = gk_root(w->ui);
    bar = gk_hbox(root, 10);
    gk_pad(bar, 5);
    gk_button(bar, "New", ID_NEW);
    w->undo_btn = gk_button(bar, "Undo", ID_UNDO);
    gk_button(bar, "Hint", ID_HINT);
    w->notes_btn = gk_button(bar, "Notes off", ID_NOTES);
    gk_spacer(bar);
    w->level_lbl = gk_label(bar, "Medium");
    w->clock_lbl = gk_label(bar, "0:00");
    gk_size(w->clock_lbl, 56, 0);
    w->board = gk_area(root, ID_BOARD, GK_FOCUSABLE, draw, w);
    gk_grow(w->board, 1, 1);
    w->status = gk_status(root);
    m = gk_menu(w->ui, "Game");
    gk_menu_item(w->ui, m, MENU_NEW, "New puzzle", GK_CTRL | 'N', 0);
    gk_menu_line(w->ui, m);
    gk_menu_item(w->ui, m, MENU_EASY, "Easy", 0, GK_ITEM_RADIO | GK_ITEM_ON);
    gk_menu_item(w->ui, m, MENU_MEDIUM, "Medium", 0, GK_ITEM_RADIO);
    gk_menu_item(w->ui, m, MENU_HARD, "Hard", 0, GK_ITEM_RADIO);
    gk_menu_line(w->ui, m);
    gk_menu_item(w->ui, m, MENU_UNDO, "Undo", GK_CTRL | 'Z', GK_ITEM_REPEAT);
    gk_menu_item(w->ui, m, MENU_HINT, "Hint", 'H', 0);
    gk_menu_item(w->ui, m, MENU_NOTES, "Notes", 'N', GK_ITEM_CHECK);
    gk_menu_item(w->ui, m, MENU_MISTAKES, "Show mistakes", 0, GK_ITEM_CHECK);
    gk_menu_line(w->ui, m);
    gk_menu_item(w->ui, m, MENU_CLOSE, "Close", GK_CTRL | 'W', 0);
    m = gk_menu(w->ui, "Help");
    gk_menu_item(w->ui, m, MENU_HELP, "Playing Sudoku", 0, 0);
    gk_focus(w->board);
    refresh(w, uptime());
    if(!gk_ok(w->ui)) {
        gk_close(w->ui);
        w->ui = NULL;
        errno = ENOMEM;
        return -1;
    }
    return 0;
}

void wd_close(struct sdwin *w) {
    gk_close(w->ui);
    w->ui = NULL;
}
