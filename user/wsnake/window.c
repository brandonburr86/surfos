/*
SurfOS user program: wsnake
--------------------
File: window.c  Date: 12/10/26
--------------------
Snake's window (window.h), built on the toolkit (gk.h): the field is an area this file draws, the
panel at its right (the score, the length, the time, the session's best), the status bar under it.

The look is SurfOS's own: the field is deep water with a faint grid, the snake a sea-green eel
with a lighter head and two eyes looking the way it goes, a fish a small coral fish, a pearl a
pale round with a light. A band across the field says when a game waits to start, is paused, or
is over. Nothing is drawn but what changed: the window keeps each cell's look as shown and marks
only the cells that changed (gk_damage()). One timer of the toolkit wakes the game for its next
step or the pearl's end.

Keys: the arrows or W A S D steer (a game that waits starts with the first); Enter or Space start
a game or go on from a pause; P pauses; N and Game > New game start anew; Esc, Ctrl+W and the close
button close. While a game is under way those last two ask first, Cancel first, the game paused
meanwhile. Game > Open edges lets the snake through the walls, from the next game on. A window
that loses the focus pauses its game. The session's best lasts while the program runs.
*/
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <surf.h>
#include "window.h"

#define C_WATER  0x0F2F3B
#define C_GRID   0x15394A
#define C_EEL    0x3FB8AF
#define C_EEL_LO 0x2A8A83
#define C_HEAD   0x7ED4C8
#define C_EYE    0x102E3B
#define C_FISH   0xEE906D
#define C_FISH_D 0xB8664A
#define C_PEARL  0xE8F0EA
#define C_PEARL_L 0xFFFFFF
#define C_PEARL_D 0xB9C4BE
#define C_BANNER 0x0A2029
#define C_FOAM   0xE8F6F1
#define C_WALL   0xD0B056               /* the field's rim with walls; open edges show none */

static const char *const panel_names[4] = { "Score", "Length", "Time", "Best" };

/**** layout ****/

void ws_window(int *w, int *h) {
    *w = SN_W * WS_CELL + WS_PANEL + 3 * WS_MARGIN;
    *h = SN_H * WS_CELL + 2 * WS_MARGIN + GK_STATUS_H;
    if(*w < WS_MIN_W) *w = WS_MIN_W;
    if(*h < WS_MIN_H) *h = WS_MIN_H;
}

void ws_layout(struct snwin *w, int bw, int bh) {
    int rw = (bw - WS_PANEL - 3 * WS_MARGIN) / SN_W, rh = (bh - 2 * WS_MARGIN) / SN_H, cell, x, y;
    cell = rw < rh ? rw : rh;
    if(cell < WS_CELL_MIN) cell = WS_CELL_MIN;
    if(cell > WS_CELL_MAX) cell = WS_CELL_MAX;
    x = (bw - (SN_W * cell + WS_MARGIN + WS_PANEL)) / 2;
    y = (bh - SN_H * cell) / 2;
    w->cell = cell;
    w->fx = x > WS_MARGIN ? x : WS_MARGIN;
    w->fy = y > WS_MARGIN ? y : WS_MARGIN;
    w->px = w->fx + SN_W * cell + WS_MARGIN;
    w->py = w->fy;
    w->bw = bw;
    w->bh = bh;
}

/**** drawing ****/

static unsigned isqrt(unsigned n) {
    unsigned r = 0, b = 1u << 30;
    while(b > n) b >>= 2;
    while(b) {
        if(n >= r + b) { n -= r + b; r = (r >> 1) + b; } else r >>= 1;
        b >>= 2;
    }
    return r;
}

/* a filled round of radius r about cx, cy */
static void disc(struct gw *win, int cx, int cy, int r, unsigned c) {
    int dy;
    for(dy = -r; dy <= r; dy++) {
        int half = (int)isqrt((unsigned)(r * r - dy * dy));
        gw_rect(win, cx - half, cy + dy, 2 * half + 1, 1, c);
    }
}

/* a cell's look: what is there, and for the head the way it faces (SN_HEAD + 8 * dir) */
static int look_of(const struct snwin *w, int x, int y) {
    int c = snake_cell(&w->game, x, y);
    if(c == SN_HEAD) c += 8 * snake_head_dir(&w->game);
    return c;
}

static void cell(struct gw *win, const struct snwin *w, int cx, int cy, int look) {
    int s = w->cell, x = w->fx + cx * s, y = w->fy + cy * s, kind = look & 7, dir = look >> 3, e = s / 5 > 1 ? s / 5 : 1;
    gw_rect(win, x, y, s, s, C_GRID);
    gw_rect(win, x + 1, y + 1, s - 1, s - 1, C_WATER);
    switch(kind) {
    case SN_BODY:
        gw_rect(win, x + 1, y + 1, s - 2, s - 2, C_EEL);
        gw_rect(win, x + 1, y + s - 3, s - 2, 2, C_EEL_LO);
        break;
    case SN_TAIL:
        gw_rect(win, x + 3, y + 3, s - 6, s - 6, C_EEL);
        break;
    case SN_HEAD: {
        int ex1, ey1, ex2, ey2, m = s / 2;
        gw_rect(win, x + 1, y + 1, s - 2, s - 2, C_HEAD);
        /* the eyes, toward the way it goes */
        if(dir == SN_UP || dir == SN_DOWN) {
            ey1 = ey2 = dir == SN_UP ? y + s / 4 : y + s - s / 4 - e;
            ex1 = x + s / 4;
            ex2 = x + s - s / 4 - e;
        } else {
            ex1 = ex2 = dir == SN_LEFT ? x + s / 4 : x + s - s / 4 - e;
            ey1 = y + s / 4;
            ey2 = y + s - s / 4 - e;
        }
        gw_rect(win, ex1, ey1, e, e, C_EYE);
        gw_rect(win, ex2, ey2, e, e, C_EYE);
        (void)m;
        break;
    }
    case SN_FISH: {
        int r = s / 4 > 2 ? s / 4 : 2, cx0 = x + s / 2 - s / 8, cy0 = y + s / 2, i;
        disc(win, cx0, cy0, r, C_FISH);
        for(i = 0; i < r; i++) gw_rect(win, cx0 + r + i - 1, cy0 - i, 1, 2 * i + 1, C_FISH_D);  /* the tail */
        gw_rect(win, cx0 - r / 2, cy0 - r / 3, 1, 1, C_EYE);
        break;
    }
    case SN_PEARL: {
        int r = s / 3 > 2 ? s / 3 : 2, cx0 = x + s / 2, cy0 = y + s / 2;
        disc(win, cx0, cy0, r, C_PEARL_D);
        disc(win, cx0, cy0, r - 1, C_PEARL);
        disc(win, cx0 - r / 3, cy0 - r / 3, r / 4 > 0 ? r / 4 : 1, C_PEARL_L);
        break;
    }
    }
}

static void panel_text(const struct snwin *w, int i, unsigned now, char *out, int n) {
    unsigned t;
    switch(i) {
    case 0: snprintf(out, (size_t)n, "%u", w->game.score); break;
    case 1: snprintf(out, (size_t)n, "%d", w->game.len); break;
    case 2:
        t = snake_ms(&w->game, now) / 1000;
        snprintf(out, (size_t)n, "%u:%02u", t / 60, t % 60);
        break;
    default: snprintf(out, (size_t)n, "%u", w->best); break;
    }
}

static void banner(struct gw *win, const struct snwin *w) {
    static const char *const says[] = { "Enter or an arrow starts", "", "Paused", "Game over" };
    const char *s = w->game.state == SN_OVER && w->game.ended == SN_FULL ? "The field is yours!" : says[w->game.state & 3];
    int fw = SN_W * w->cell, y = w->fy + SN_H * w->cell / 2 - 20;
    if(!*s) return;
    gw_rect(win, w->fx, y, fw, 40, C_BANNER);
    gw_text(win, w->fx + (fw - gw_text_width(s)) / 2, y + 12, s, C_FOAM);
}

static void draw(struct gk_widget *area, struct gw *win, const struct gk_view *vw, void *data) {
    struct snwin *w = data;
    const struct gk_theme *t = gk_theme(w->ui);
    unsigned now = uptime();
    char b[24];
    int x, y, i, s;
    (void)area;
    if(vw->w != w->bw || vw->h != w->bh) ws_layout(w, vw->w, vw->h);
    s = w->cell;
    gw_rect(win, vw->cx, vw->cy, vw->cw, vw->ch, t->paper);
    gw_frame(win, w->fx - 2, w->fy - 2, SN_W * s + 4, SN_H * s + 4, w->game.wrap ? t->frame : C_WALL);
    gw_frame(win, w->fx - 1, w->fy - 1, SN_W * s + 2, SN_H * s + 2, w->game.wrap ? C_GRID : C_WALL);
    for(y = 0; y < SN_H; y++) for(x = 0; x < SN_W; x++) {
        int px = w->fx + x * s, py = w->fy + y * s;
        if(px + s <= vw->cx || py + s <= vw->cy || px >= vw->cx + vw->cw || py >= vw->cy + vw->ch) continue;
        cell(win, w, x, y, look_of(w, x, y));
    }
    banner(win, w);
    for(i = 0; i < 4; i++) {
        int ly = w->py + i * 40;
        gw_text(win, w->px, ly, panel_names[i], t->muted);
        panel_text(w, i, now, b, sizeof(b));
        gw_text(win, w->px, ly + 16, b, t->ink);
    }
    gw_text(win, w->px, w->py + 4 * 40 + 8, w->game.wrap ? "Open edges" : "Walls", t->muted);
}

/**** what changed ****/

static void status_line(const struct snwin *w, char *out, int n) {
    const struct snake *g = &w->game;
    if(w->msg[0]) snprintf(out, (size_t)n, "%s", w->msg);
    else if(g->state == SN_READY) snprintf(out, (size_t)n, "Steer with the arrows: eat the fish, miss the walls");
    else if(g->state == SN_PAUSED) snprintf(out, (size_t)n, "Paused: P or Enter goes on");
    else if(g->state == SN_PLAYING && g->pearl >= 0) snprintf(out, (size_t)n, "A pearl! Worth %u now", snake_pearl_points(g, uptime()));
    else snprintf(out, (size_t)n, "Arrows steer, P pauses");
}

static void refresh(struct snwin *w, unsigned now) {
    struct gk_view vw;
    char b[WS_STATUS + 16];
    int x, y, i, all = 0, look;
    unsigned wait;
    gk_area_view(w->field, &vw);
    if(vw.w != w->bw || vw.h != w->bh) {
        ws_layout(w, vw.w, vw.h);
        gk_redraw(w->field);
        all = 1;
    }
    if(w->shown_state != w->game.state) {
        w->shown_state = w->game.state;
        if(!all) gk_damage(w->field, w->fx - 2, w->fy - 2, SN_W * w->cell + 4, SN_H * w->cell + 4);
    }
    for(y = 0; y < SN_H; y++) for(x = 0; x < SN_W; x++) {
        look = look_of(w, x, y);
        if(look == w->shown[y][x] && !all) continue;
        w->shown[y][x] = (unsigned char)look;
        if(!all) gk_damage(w->field, w->fx + x * w->cell, w->fy + y * w->cell, w->cell, w->cell);
    }
    for(i = 0; i < 4; i++) {
        char line[24];
        panel_text(w, i, now, line, sizeof(line));
        if(!strcmp(line, w->panel[i]) && !all) continue;
        memcpy(w->panel[i], line, sizeof(line));
        if(!all) gk_damage(w->field, w->px, w->py + i * 40 + 16, WS_PANEL, 16);
    }
    status_line(w, b, sizeof(b));
    if(strcmp(gk_text(w->status), b)) gk_set_text(w->status, b);
    gk_menu_check(w->ui, MENU_PAUSE, w->game.state == SN_PAUSED);
    gk_menu_enable(w->ui, MENU_PAUSE, w->game.state == SN_PLAYING || w->game.state == SN_PAUSED);
    gk_menu_check(w->ui, MENU_WRAP, w->wrap);
    wait = snake_wait(&w->game, now);
    if(w->game.state == SN_PLAYING) {                   /* the clock's second too */
        unsigned ms = snake_ms(&w->game, now) % 1000, sec = 1000 - ms;
        if(sec < wait) wait = sec;
    }
    if(wait == ~0u) gk_timer_stop(w->ui, TIMER_STEP);
    else gk_timer(w->ui, TIMER_STEP, wait < 1 ? 1 : wait > 60000 ? 60000 : (int)wait, 0);
}

/**** the session ****/

static int under_way(const struct snwin *w) {
    return w->game.state == SN_PLAYING || w->game.state == SN_PAUSED;
}

/* a game ended, over or given up: counted */
static void count(struct snwin *w) {
    w->games++;
    if(w->games == 1 || w->game.score > w->best) w->best = w->game.score;
}

static void new_game(struct snwin *w) {
    if(under_way(w)) count(w);
    snake_new(&w->game, w->wrap, snake_next(&w->rng));
    w->msg[0] = 0;
    w->asking = 0;
}

static void ended(struct snwin *w) {
    int best = w->games == 0 || w->game.score > w->best;
    const char *how = w->game.ended == SN_HIT_WALL ? "Into the wall" : w->game.ended == SN_HIT_SELF ? "Bitten" :
                      "The field is full";
    count(w);
    if(best) snprintf(w->msg, sizeof(w->msg), "%s: %u points, the best yet. Enter: again", how, w->game.score);
    else snprintf(w->msg, sizeof(w->msg), "%s: %u points (best %u). Enter: again", how, w->game.score, w->best);
}

/* after the game moved: its end said once */
static void after(struct snwin *w, int state) {
    if(state != SN_OVER && w->game.state == SN_OVER) ended(w);
    else if(w->game.state == SN_PLAYING && w->game.grew == 2 && w->game.last_points) {
        snprintf(w->msg, sizeof(w->msg), "A pearl: %u points", w->game.last_points);
        w->game.last_points = 0;
    } else if(w->game.state == SN_PLAYING && w->game.grew == 1) w->msg[0] = 0;
}

static void ask(struct snwin *w, int which, unsigned now) {
    snake_pause(&w->game, 1, now);
    w->asking = which;
}

static int request_close(struct snwin *w, unsigned now) {
    if(!under_way(w)) return 0;
    if(!w->asking) ask(w, WS_ASK_CLOSE, now);
    return 1;
}

static void request_new(struct snwin *w, unsigned now) {
    if(w->asking) return;
    if(under_way(w)) ask(w, WS_ASK_NEW, now);
    else new_game(w);
}

static int dir_of(int key) {
    switch(key) {
    case WIN_KEY_UP: case 'w': case 'W': return SN_UP;
    case WIN_KEY_RIGHT: case 'd': case 'D': return SN_RIGHT;
    case WIN_KEY_DOWN: case 's': case 'S': return SN_DOWN;
    case WIN_KEY_LEFT: case 'a': case 'A': return SN_LEFT;
    }
    return -1;
}

/* a key: 0 when the window is to close */
static int key(struct snwin *w, int k, unsigned mods, unsigned now) {
    int d = dir_of(k), state = w->game.state;
    if(d >= 0) {
        if(w->game.state == SN_OVER) return 1;
        if(w->game.state == SN_PAUSED) {
            if(mods & WIN_MOD_REPEAT) return 1;
            snake_pause(&w->game, 0, now);
        }
        snake_turn(&w->game, d);
        if(w->game.state == SN_READY) snake_start(&w->game, now);
        return 1;
    }
    if(mods & WIN_MOD_REPEAT) return 1;                 /* the other keys act once a press */
    switch(k) {
    case '\r': case ' ':
        if(state == SN_READY) snake_start(&w->game, now);
        else if(state == SN_PAUSED) snake_pause(&w->game, 0, now);
        else if(state == SN_OVER) { new_game(w); snake_start(&w->game, now); }
        break;
    case 'p': case 'P':
        if(state == SN_PLAYING) snake_pause(&w->game, 1, now);
        else if(state == SN_PAUSED) snake_pause(&w->game, 0, now);
        break;
    case 'n': case 'N':
        request_new(w, now);
        break;
    case 27: case 23:                                   /* Esc, Ctrl+W */
        if(!request_close(w, now)) return 0;
        break;
    }
    after(w, state);
    return 1;
}

static void put_question(struct snwin *w) {
    if(w->asking == WS_ASK_NEW)
        gk_confirm(w->ui, BOX_NEW, "Start a new game?", "A game is under way: a new one ends it.", "", "Cancel",
                   "New game", NULL);
    else gk_confirm(w->ui, BOX_CLOSE, "Close Snake?", "A game is under way: it ends with the window.", "", "Cancel",
                    "Close", NULL);
}

int ws_event(struct snwin *w, const struct gk_event *ev) {
    unsigned now = uptime();
    int state = w->game.state;
    switch(ev->type) {
    case GK_EV_CLOSE:
        if(!request_close(w, now)) return 0;
        break;
    case GK_EV_ANSWER:
        if(!w->asking || ev->id != (w->asking == WS_ASK_NEW ? BOX_NEW : BOX_CLOSE)) break;
        if(ev->value == 1) {
            if(w->asking == WS_ASK_CLOSE) return 0;
            new_game(w);
        }
        w->asking = 0;
        w->asked = 0;
        break;
    case GK_EV_MENU:
        switch(ev->id) {
        case MENU_NEW: request_new(w, now); break;
        case MENU_PAUSE: if(!key(w, 'p', 0, now)) return 0; break;
        case MENU_WRAP:
            w->wrap = !w->wrap;
            if(w->game.state == SN_READY) { w->game.wrap = w->wrap; gk_redraw(w->field); }
            else snprintf(w->msg, sizeof(w->msg), "%s from the next game on", w->wrap ? "Open edges" : "Walls");
            break;
        case MENU_CLOSE: if(!request_close(w, now)) return 0; break;
        case MENU_HELP: gk_message(w->ui, BOX_HELP, "Playing Snake", WS_HELP_1, WS_HELP_2); break;
        }
        break;
    case GK_EV_KEY:
        if(ev->w && ev->w != w->field) break;
        if(!key(w, ev->value, ev->mods, now)) return 0;
        break;
    case GK_EV_POINTER:
        if(ev->w == w->field && (ev->value & WIN_BUTTON_LEFT)) {
            if(w->game.state == SN_READY) snake_start(&w->game, now);
            else if(w->game.state == SN_OVER) { new_game(w); snake_start(&w->game, now); }
        }
        break;
    case GK_EV_TIMER:
        if(ev->id == TIMER_STEP) {
            snake_tick(&w->game, now);
            after(w, state);
        }
        break;
    case GK_EV_FOCUS:
        if(ev->w == w->field && !ev->value) snake_pause(&w->game, 1, now);
        break;
    case GK_EV_THEME:
        gk_redraw(w->field);
        break;
    }
    if(w->asking != w->asked) {
        w->asked = w->asking;
        if(w->asked) put_question(w);
    }
    refresh(w, now);
    return 1;
}

int ws_open(struct snwin *w, unsigned seed) {
    struct gk_widget *root;
    int width, height, i;
    memset(w, 0, sizeof(*w));
    w->rng = snake_seed(seed);
    snake_new(&w->game, 0, snake_next(&w->rng));
    ws_window(&width, &height);
    w->ui = gk_open_limits("Snake", width, height, WS_MIN_W, WS_MIN_H, 0, 0, WIN_RESIZABLE);
    if(!w->ui) return -1;
    root = gk_root(w->ui);
    w->field = gk_area(root, ID_FIELD, GK_FOCUSABLE, draw, w);
    gk_grow(w->field, 1, 1);
    w->status = gk_status(root);
    i = gk_menu(w->ui, "Game");
    gk_menu_item(w->ui, i, MENU_NEW, "New game", GK_CTRL | 'N', 0);
    gk_menu_item(w->ui, i, MENU_PAUSE, "Pause", 'P', GK_ITEM_CHECK | GK_ITEM_OFF);
    gk_menu_item(w->ui, i, MENU_WRAP, "Open edges", 0, GK_ITEM_CHECK);
    gk_menu_line(w->ui, i);
    gk_menu_item(w->ui, i, MENU_CLOSE, "Close", GK_CTRL | 'W', 0);
    i = gk_menu(w->ui, "Help");
    gk_menu_item(w->ui, i, MENU_HELP, "Playing Snake", 0, 0);
    gk_focus(w->field);
    w->shown_state = -1;
    memset(w->shown, 0xFF, sizeof(w->shown));
    refresh(w, uptime());
    if(!gk_ok(w->ui)) {
        gk_close(w->ui);
        w->ui = NULL;
        errno = ENOMEM;
        return -1;
    }
    return 0;
}

void ws_close(struct snwin *w) {
    gk_close(w->ui);
    w->ui = NULL;
}
