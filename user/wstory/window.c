/*
SurfOS user program: wstory
--------------------
File: window.c  Date: 12/10/26
--------------------
The Text Adventure's window (window.h), built on the toolkit (gk.h). The story's screen fills it:
the status line of a version 3 story at the top in reverse, the upper window's rows under it,
and the lower window's text from there to the bottom, its newest row last, the line being typed
after it with a caret. Page Up and Down (and the wheel) scroll back through what scrolled away;
typing goes back to the newest. The status bar names the story, or says what happened.

The machine runs in slices of WT_SLICE instructions: one for the event that let it go on (a line,
a key), then a timer for each next, so a long computation never stops the window. When the
story saves or restores, the desktop's chooser asks for the file; a chooser comes up only in
answer to a person's action (gk.h's rule), so a save reached in a later slice waits for the next
key, which the status bar asks for. A saved game is replaced through saveutil.h (a new file beside
it, fsynced and renamed over it), a new one made with O_EXCL (files.c); a story is read whole, at
most ZM_MAX_FILE bytes, and checked by the machine. File > Open story, Restart and Close (Esc, Ctrl+W,
the close button) ask first once lines have been typed since the last save, Cancel first.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <surf.h>
#include "window.h"

static const unsigned zpalette[13] = {
    0, 0, 0x000000, 0xC23B22, 0x2E8B57, 0xD4A017, 0x1F5FA8, 0x8E3A8E, 0x2A9D9D, 0xF4F4F0, 0xC8C8C8, 0x808080, 0x404040,
};

static const char *base_name(const char *p) {
    const char *s = strrchr(p, '/');
    return s ? s + 1 : p;
}

/**** layout ****/

void wt_window(int *w, int *h) {
    *w = WT_COLS * 8 + 2 * WT_PAD;
    *h = WT_ROWS * 16 + 2 * WT_PAD + GK_STATUS_H;
}

static void fit_to(struct twin *w, const struct gk_view *v) {
    int cols, rows;
    if(v->w <= 0 || v->h <= 0) return;
    cols = (v->w - 2 * WT_PAD) / 8;
    rows = (v->h - 2 * WT_PAD) / 16;
    if(cols != w->scr.cols || rows != w->scr.rows) {
        scr_size(&w->scr, cols, rows);
        if(w->loaded) zm_resized(&w->z);
    }
}

static void fit(struct twin *w) {
    struct gk_view v;
    gk_area_view(w->text, &v);
    fit_to(w, &v);
}

/**** drawing ****/

static unsigned colour(const struct gk_theme *t, int z, int fg) {
    if(z >= 2 && z <= 12) return zpalette[z];
    return fg ? t->ink : t->paper;
}

static void draw_cells(struct gw *win, const struct gk_theme *t, int x, int y, const struct zcell *c, int n, int rev) {
    int i;
    char u[4];
    for(i = 0; i < n; i++, x += 8) {
        int r = (c[i].style & ZS_REVERSE) != 0 ? !rev : rev;
        unsigned fg = colour(t, c[i].colour & 15, 1), bg = colour(t, c[i].colour >> 4, 0), k;
        if(r) { k = fg; fg = bg; bg = k; }
        if(r || (c[i].colour >> 4) >= 2) gw_rect(win, x, y, 8, 16, bg);
        if(c[i].cp != ' ') {
            u[scr_utf8(c[i].cp, u)] = 0;
            gw_text(win, x, y, u, fg);
            if(c[i].style & ZS_BOLD) gw_text(win, x + 1, y, u, fg);
        }
    }
}

static void draw(struct gk_widget *area, struct gw *win, const struct gk_view *vw, void *data) {
    struct twin *w = data;
    const struct gk_theme *t = gk_theme(w->ui);
    struct screen *s = &w->scr;
    struct zrow rows[ZS_ROWS_MAX * 2];
    int y = WT_PAD, i, n, avail, first;
    (void)area;
    fit_to(w, vw);                                      /* a new size: the model's and the header's too */
    gw_rect(win, vw->cx, vw->cy, vw->cw, vw->ch, t->paper);
    if(s->has_status && w->loaded) {
        gw_rect(win, WT_PAD, y, s->cols * 8, 16, t->ink);
        draw_cells(win, t, WT_PAD, y, s->status, s->cols, 0);
        y += 16;
    }
    for(i = 0; i < s->split && y + 16 <= vw->h; i++, y += 16) draw_cells(win, t, WT_PAD, y, s->upper[i], s->cols, 0);
    avail = (vw->h - WT_PAD - y) / 16;
    if(avail < 1) return;
    n = scr_wrap(s, s->cols, rows, avail + w->scroll < ZS_ROWS_MAX * 2 ? avail + w->scroll : ZS_ROWS_MAX * 2);
    if(w->scroll > n - avail) w->scroll = n - avail > 0 ? n - avail : 0;
    first = n - avail - w->scroll;
    if(first < 0) first = 0;
    for(i = first; i < n - w->scroll; i++, y += 16) {
        const struct zcell *c = scr_row_cells(s, &rows[i]);
        draw_cells(win, t, WT_PAD, y, c, rows[i].len, 0);
        if(rows[i].para == -1 && !w->scroll && w->z.state == ZM_LINE) {    /* the caret */
            const struct zpara *p = &s->paras[(s->first + s->count - 1) % ZS_PARAS];
            int at = p->n + s->icur - rows[i].start;
            if(at >= 0 && (at < rows[i].len || (at == rows[i].len && i == n - 1)))
                gw_rect(win, WT_PAD + at * 8, y + 1, 2, 14, t->ink);
        }
    }
    if(!w->scroll && w->z.state == ZM_KEY && n > 0) {
        y -= 16;
        gw_rect(win, WT_PAD + rows[n - 1].len * 8, y + 13, 8, 2, t->ink);
    }
}

/**** the machine ****/

static void refresh(struct twin *w) {
    char b[200];
    fit(w);
    if(w->msg[0]) snprintf(b, sizeof(b), "%s", w->msg);
    else if(!w->loaded) snprintf(b, sizeof(b), "No story: File > Open story (Ctrl+O)");
    else if(w->z.state == ZM_QUIT) snprintf(b, sizeof(b), "%s has ended. Ctrl+R: again; Ctrl+O: another story", w->name);
    else if(w->z.state == ZM_ERROR) snprintf(b, sizeof(b), "%s stopped: %s", w->name, zm_error(&w->z));
    else if(w->choose_due) snprintf(b, sizeof(b), "Press Enter to choose the file to %s",
                                    w->choose_due == ZM_SAVE ? "save to" : "restore");
    else if(w->scroll) snprintf(b, sizeof(b), "Scrolled back: Page Down or typing returns");
    else snprintf(b, sizeof(b), "%s", w->name);
    if(strcmp(gk_text(w->status), b)) gk_set_text(w->status, b);
    gk_menu_enable(w->ui, MENU_RESTART, w->loaded);
    gk_redraw(w->text);
}

static void ask_file(struct twin *w, int kind) {
    char dir[256], *slash;
    int r;
    snprintf(dir, sizeof(dir), "%s", w->path);
    slash = strrchr(dir, '/');
    if(slash && slash != dir) *slash = 0; else snprintf(dir, sizeof(dir), "/");
    if(!strncmp(dir, "/initrd", 7)) dir[0] = 0;         /* the initrd is read-only: the desktop's choice */
    if(dir[0] != '/') dir[0] = 0;                       /* so is a relative folder: a chooser takes only a path */
    if(kind == ZM_SAVE) {
        char name[80], *dot;
        snprintf(name, sizeof(name), "%s", w->name);
        dot = strrchr(name, '.');
        if(dot) *dot = 0;
        strncat(name, ".qzl", sizeof(name) - strlen(name) - 1);
        r = gk_choose(w->ui, CHOOSE_SAVE, WIN_DLG_SAVE, dir, name, "qzl sav");
    } else r = gk_choose(w->ui, CHOOSE_RESTORE, WIN_DLG_OPEN, dir, "", "qzl sav");
    if(r == 0) { w->choosing = kind == ZM_SAVE ? CHOOSE_SAVE : CHOOSE_RESTORE; w->choose_due = 0; return; }
    if(errno == EACCES) { w->choose_due = kind; return; }       /* asked again at the next key */
    w->choose_due = 0;
    if(kind == ZM_SAVE) zm_saved(&w->z, 0); else zm_restore(&w->z, NULL, 0);
}

/* the machine runs a slice; what it waits for is seen to. person: answering a person's action */
static void go(struct twin *w, int person) {
    int s;
    if(!w->loaded) return;
    s = zm_run(&w->z, WT_SLICE);
    if(s == ZM_RUNNING) gk_timer(w->ui, TIMER_RUN, 1, 0);
    else if(s == ZM_SAVE || s == ZM_RESTORE) {
        if(person) ask_file(w, s);
        else w->choose_due = s;
    } else if(s == ZM_ERROR)
        gk_message(w->ui, BOX_ERROR, "The story stopped", zm_error(&w->z), "File > Open story opens another.");
}

static void unload(struct twin *w) {
    if(w->loaded) zm_free(&w->z);
    free(w->story);
    w->story = NULL;
    w->loaded = 0;
    w->choose_due = w->choosing = 0;
    gk_timer_stop(w->ui, TIMER_RUN);
}

int wt_load(struct twin *w, const char *path) {
    unsigned char *data;
    unsigned n;
    char why[96];
    w->msg[0] = 0;
    if(wt_read_file(path, &data, &n, ZM_MAX_FILE, why, sizeof(why)) < 0) {
        snprintf(w->msg, sizeof(w->msg), "%s: %s", base_name(path), why);
        return -1;
    }
    unload(w);
    scr_free(&w->scr);
    scr_init(&w->scr, w->scr.cols, w->scr.rows, n ? data[0] : 3);
    if(zm_load(&w->z, data, n, &w->scr, w->seed) < 0) {
        snprintf(w->msg, sizeof(w->msg), "%s: %s", base_name(path), zm_error(&w->z));
        free(data);
        scr_puts(&w->scr, "No story is open. File > Open story chooses one (.z3, .z5, .z8).\n");
        return -1;
    }
    w->story = data;
    w->story_len = n;
    w->loaded = 1;
    w->turns = 0;
    w->scroll = 0;
    snprintf(w->path, sizeof(w->path), "%s", path);
    snprintf(w->name, sizeof(w->name), "%s", base_name(path));
    gw_title(gk_gw(w->ui), w->name);
    return 0;
}

/**** typing ****/

static void put_line(struct twin *w) {
    char line[WT_LINE];
    int i, at = 0;
    for(i = 0; i < w->scr.ilen; i++) at += scr_utf8(w->scr.input[i], line + at);
    line[at] = 0;
    if(at && (!w->nhist || strcmp(w->hist[(w->nhist - 1) % WT_HISTORY], line)))
        snprintf(w->hist[w->nhist++ % WT_HISTORY], WT_LINE, "%s", line);
    w->hpos = w->nhist;
    w->turns++;
    zm_line(&w->z, line, ZK_RETURN);
    go(w, 1);
}

static void recall(struct twin *w, int d) {
    const char *h;
    int oldest = w->nhist > WT_HISTORY ? w->nhist - WT_HISTORY : 0, n = 0;
    if(w->hpos + d < oldest || w->hpos + d > w->nhist) return;
    w->hpos += d;
    h = w->hpos < w->nhist ? w->hist[w->hpos % WT_HISTORY] : "";
    while(*h && n < ZS_INPUT) w->scr.input[n++] = (unsigned char)*h++;
    w->scr.ilen = w->scr.icur = n;
}

static int line_key(struct twin *w, int k) {
    struct screen *s = &w->scr;
    switch(k) {
    case '\r': case '\n': case WIN_KEY_ENTER: put_line(w); return 1;
    case 8: case 127: case WIN_KEY_BACKSPACE:
        if(s->icur > 0) {
            memmove(s->input + s->icur - 1, s->input + s->icur, (size_t)(s->ilen - s->icur) * sizeof(*s->input));
            s->icur--;
            s->ilen--;
        }
        return 1;
    case WIN_KEY_DELETE:
        if(s->icur < s->ilen) {
            memmove(s->input + s->icur, s->input + s->icur + 1, (size_t)(s->ilen - s->icur - 1) * sizeof(*s->input));
            s->ilen--;
        }
        return 1;
    case WIN_KEY_LEFT: if(s->icur > 0) s->icur--; return 1;
    case WIN_KEY_RIGHT: if(s->icur < s->ilen) s->icur++; return 1;
    case WIN_KEY_HOME: s->icur = 0; return 1;
    case WIN_KEY_END: s->icur = s->ilen; return 1;
    case WIN_KEY_UP: recall(w, -1); return 1;
    case WIN_KEY_DOWN: recall(w, 1); return 1;
    }
    if(k >= 32 && k < 127 && s->ilen < ZS_INPUT - 1) {
        memmove(s->input + s->icur + 1, s->input + s->icur, (size_t)(s->ilen - s->icur) * sizeof(*s->input));
        s->input[s->icur++] = (unsigned short)k;
        s->ilen++;
        return 1;
    }
    return 0;
}

static int zkey(int k) {                                /* a key as read_char gives it (10.7) */
    switch(k) {
    case '\r': case '\n': case WIN_KEY_ENTER: return ZK_RETURN;
    case 8: case 127: case WIN_KEY_BACKSPACE: case WIN_KEY_DELETE: return ZK_DELETE;
    case 27: case WIN_KEY_ESC: return ZK_ESCAPE;
    case WIN_KEY_UP: return ZK_UP;
    case WIN_KEY_DOWN: return ZK_DOWN;
    case WIN_KEY_LEFT: return ZK_LEFT;
    case WIN_KEY_RIGHT: return ZK_RIGHT;
    }
    if(k >= WIN_KEY_F(1) && k <= WIN_KEY_F(12)) return ZK_F1 + k - WIN_KEY_F(1);
    return k >= 32 && k < 127 ? k : 0;
}

static int ask_close(struct twin *w) {
    if(!w->loaded || !w->turns || w->z.state == ZM_QUIT || w->z.state == ZM_ERROR) return 0;
    if(!w->asking) {
        w->asking = BOX_CLOSE;
        gk_confirm(w->ui, BOX_CLOSE, "Close the story?", "What was played since the last save is lost.", "",
                   "Cancel", "Close", NULL);
    }
    return 1;
}

static void scroll_by(struct twin *w, int rows) {
    w->scroll -= rows;
    if(w->scroll < 0) w->scroll = 0;                    /* draw() keeps it within the text */
}

static int key(struct twin *w, int k, unsigned mods) {
    int page = w->scr.rows > 2 ? w->scr.rows - 2 : 1;
    if(k == WIN_KEY_PGUP) { scroll_by(w, -page); return 1; }
    if(k == WIN_KEY_PGDN) { scroll_by(w, page); return 1; }
    if(mods & WIN_MOD_CTRL) {
        if(k == 23 || k == 'w' || k == 'W') return !(ask_close(w) == 0);
        return 1;
    }
    if(w->choose_due && (k == '\r' || k == WIN_KEY_ENTER)) { ask_file(w, w->choose_due); return 1; }
    if(k == 23) return ask_close(w) ? 1 : 0;
    if(!w->loaded || w->z.state == ZM_QUIT || w->z.state == ZM_ERROR) {
        if(k == 27 || k == WIN_KEY_ESC) return ask_close(w) ? 1 : 0;
        return 1;
    }
    w->scroll = 0;
    if(w->z.state == ZM_LINE) {
        if(k == 27 || k == WIN_KEY_ESC) {
            if(w->scr.ilen) { w->scr.ilen = w->scr.icur = 0; return 1; }
            return ask_close(w) ? 1 : 0;
        }
        line_key(w, k);
    } else if(w->z.state == ZM_KEY && (mods & WIN_MOD_REPEAT) == 0) {
        int z = zkey(k);
        if(z) { zm_key(&w->z, z); go(w, 1); }
    }
    return 1;
}

/**** events ****/

static void open_chooser(struct twin *w) {
    if(gk_choose(w->ui, CHOOSE_OPEN, WIN_DLG_OPEN, "/initrd/share/stories", "", "z3 z4 z5 z7 z8") == 0)
        w->choosing = CHOOSE_OPEN;
}

static void chosen(struct twin *w, int id, int ok, const char *path) {
    char why[96];
    w->choosing = 0;
    if(id == CHOOSE_OPEN) {
        if(ok && wt_load(w, path) == 0) go(w, 1);
        return;
    }
    if(!w->loaded) return;
    if(id == CHOOSE_SAVE) {
        unsigned n;
        const unsigned char *d = zm_save_data(&w->z, &n);
        if(!ok) { zm_saved(&w->z, 0); go(w, 1); return; }
        if(wt_write_file(path, d, n, why, sizeof(why)) < 0) {
            snprintf(w->msg, sizeof(w->msg), "Not saved: %s", why);
            zm_saved(&w->z, 0);
        } else {
            snprintf(w->msg, sizeof(w->msg), "Saved in %s", base_name(path));
            zm_saved(&w->z, 1);
            w->turns = 0;
        }
        go(w, 1);
    } else if(id == CHOOSE_RESTORE) {
        unsigned char *d = NULL;
        unsigned n = 0;
        if(ok && wt_read_file(path, &d, &n, 1u << 20, why, sizeof(why)) < 0)
            snprintf(w->msg, sizeof(w->msg), "Not restored: %s", why);
        zm_restore(&w->z, d, n);
        free(d);
        if(ok && d) w->turns = 0;
        go(w, 1);
    }
}

int wt_event(struct twin *w, const struct gk_event *ev) {
    int was_msg = w->msg[0] != 0;
    switch(ev->type) {
    case GK_EV_CLOSE:
        if(!ask_close(w)) return 0;
        break;
    case GK_EV_ANSWER:
        if(ev->id == BOX_CLOSE && w->asking == BOX_CLOSE) {
            w->asking = 0;
            if(ev->value == 1) return 0;
        }
        gk_focus(w->text);
        break;
    case GK_EV_MENU:
        switch(ev->id) {
        case MENU_OPEN: open_chooser(w); break;
        case MENU_RESTART:
            if(w->loaded) {
                gk_timer_stop(w->ui, TIMER_RUN);
                w->choose_due = 0;
                zm_restart(&w->z);
                w->turns = 0;
                w->scroll = 0;
                go(w, 1);
            }
            break;
        case MENU_CLOSE: if(!ask_close(w)) return 0; break;
        case MENU_HELP: gk_message(w->ui, BOX_HELP, "Playing a story", WT_HELP_1, WT_HELP_2); break;
        }
        break;
    case GK_EV_CHOSEN:
        chosen(w, ev->id, ev->value == 1, ev->text ? ev->text : "");
        break;
    case GK_EV_KEY:
        if(ev->w && ev->w != w->text) break;
        w->msg[0] = 0;
        if(!key(w, ev->value, ev->mods)) return 0;
        break;
    case GK_EV_WHEEL:
        scroll_by(w, ev->value);
        break;
    case GK_EV_TIMER:
        if(ev->id == TIMER_RUN && w->loaded && w->z.state == ZM_RUNNING) go(w, 0);
        break;
    case GK_EV_RESIZE:
        fit(w);
        break;
    }
    (void)was_msg;
    refresh(w);
    return 1;
}

int wt_open(struct twin *w, const char *path, unsigned seed) {
    struct gk_widget *root;
    int width, height, m;
    memset(w, 0, sizeof(*w));
    w->seed = seed;
    wt_window(&width, &height);
    w->ui = gk_open_limits("Text Adventure", width, height, WT_MIN_W, WT_MIN_H, 0, 0, WIN_RESIZABLE);
    if(!w->ui) return -1;
    root = gk_root(w->ui);
    w->text = gk_area(root, ID_TEXT, GK_FOCUSABLE | GK_OWN_WHEEL, draw, w);
    gk_grow(w->text, 1, 1);
    w->status = gk_status(root);
    m = gk_menu(w->ui, "File");
    gk_menu_item(w->ui, m, MENU_OPEN, "Open story...", GK_CTRL | 'O', 0);
    gk_menu_item(w->ui, m, MENU_RESTART, "Restart", GK_CTRL | 'R', 0);
    gk_menu_line(w->ui, m);
    gk_menu_item(w->ui, m, MENU_CLOSE, "Close", GK_CTRL | 'W', 0);
    m = gk_menu(w->ui, "Help");
    gk_menu_item(w->ui, m, MENU_HELP, "Playing a story", 0, 0);
    gk_focus(w->text);
    scr_init(&w->scr, WT_COLS, WT_ROWS, 3);            /* the area's size before it is laid out */
    if(!gk_ok(w->ui)) {
        gk_close(w->ui);
        w->ui = NULL;
        errno = ENOMEM;
        return -1;
    }
    if(wt_load(w, path ? path : WT_STORY) == 0) go(w, 1);
    else if(!path) {
        w->msg[0] = 0;
        scr_puts(&w->scr, "No story is open. File > Open story chooses one (.z3, .z5, .z8).\n");
    }
    refresh(w);
    return 0;
}

void wt_close(struct twin *w) {
    unload(w);
    scr_free(&w->scr);
    gk_close(w->ui);
    w->ui = NULL;
}
