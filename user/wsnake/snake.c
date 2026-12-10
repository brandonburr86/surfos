/*
SurfOS user program: wsnake
--------------------
File: snake.c   Date: 12/10/26
--------------------
Snake's rules (snake.h). The snake is a ring of cells, its head at body[head] and its tail len - 1
cells behind; the grid marks every cell of it, so a step looks up the cell ahead at once. A step
takes the first queued turn (one that would turn the snake back onto itself was never queued),
moves the head, and lets the tail go unless the head ate; the tail's own cell is free to the head
in the step it leaves (moving into it is no bite). A fish goes on a free cell chosen evenly from
the generator; a pearl after every SN_PEARL_EVERY fish, worth 50 down to 10 as its time runs out.
Sources: the genre (a growing line that must not cross itself) is decades old and public; the
rules, numbers and names here are SurfOS's own. The generator is Marsaglia, "Xorshift RNGs",
Journal of Statistical Software 8(14), 2003.
*/
#include <string.h>
#include "snake.h"

unsigned snake_seed(unsigned seed) {
    return seed ? seed : 0x9E3779B9u;
}

unsigned snake_next(unsigned *rng) {
    unsigned x = *rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *rng = x;
}

static unsigned below(struct snake *s, unsigned n) {
    return n ? snake_next(&s->rng) % n : 0;
}

static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };

/* a free cell chosen evenly (not the snake, the fish or the pearl): -1 when none is left */
static int free_cell(struct snake *s) {
    int n = 0, i, pick;
    for(i = 0; i < SN_CELLS; i++) if(!s->grid[i / SN_W][i % SN_W]) n++;
    if(!n) return -1;
    pick = (int)below(s, (unsigned)n);
    for(i = 0; i < SN_CELLS; i++) if(!s->grid[i / SN_W][i % SN_W] && pick-- == 0) return i;
    return -1;
}

static void put(struct snake *s, int cell, int what) {
    s->grid[cell / SN_W][cell % SN_W] = (unsigned char)what;
}

void snake_new(struct snake *s, int wrap, unsigned seed) {
    int i, x0 = SN_W / 2 - SN_START_LEN / 2, y0 = SN_H / 2;
    memset(s, 0, sizeof(*s));
    s->wrap = wrap ? 1 : 0;
    s->rng = snake_seed(seed);
    s->len = SN_START_LEN;
    s->head = SN_START_LEN - 1;
    for(i = 0; i < SN_START_LEN; i++) {                 /* the tail at the left, the head at the right */
        s->body[i] = (short)(y0 * SN_W + x0 + i);
        put(s, s->body[i], SN_BODY);
    }
    s->dir = SN_RIGHT;
    s->pearl = -1;
    s->fish = free_cell(s);
    put(s, s->fish, SN_FISH);
    s->interval = SN_STEP_MS;
    s->state = SN_READY;
}

int snake_start(struct snake *s, unsigned now) {
    if(s->state != SN_READY) return 0;
    s->state = SN_PLAYING;
    s->since = now;
    s->step_at = now + s->interval;
    return 1;
}

int snake_turn(struct snake *s, int dir) {
    int last;
    if(dir < 0 || dir > 3 || (s->state != SN_PLAYING && s->state != SN_READY)) return 0;
    last = s->queued ? s->queue[s->queued - 1] : s->dir;
    if(dir == last || dir == (last + 2) % 4 || s->queued == SN_QUEUE) return 0;
    s->queue[s->queued++] = dir;
    return 1;
}

static int tail_cell(const struct snake *s) {
    return s->body[(s->head - (s->len - 1) + SN_CELLS) % SN_CELLS];
}

static void over(struct snake *s, int why, unsigned now) {
    s->state = SN_OVER;
    s->ended = why;
    s->played += now - s->since;
    s->pearl_until = 0;
}

unsigned snake_pearl_points(const struct snake *s, unsigned now) {
    unsigned left;
    if(s->pearl < 0) return 0;
    left = s->state == SN_PAUSED ? s->pearl_until - s->paused_at : now < s->pearl_until ? s->pearl_until - now : 0;
    return 10 + 40 * left / SN_PEARL_MS;
}

int snake_step(struct snake *s, unsigned now) {
    int hx, hy, nx, ny, cell, tail, ate;
    if(s->state != SN_PLAYING) return 0;
    if(s->queued) {
        s->dir = s->queue[0];
        s->queue[0] = s->queue[1];
        s->queued--;
    }
    hx = s->body[s->head] % SN_W;
    hy = s->body[s->head] / SN_W;
    nx = hx + dx[s->dir];
    ny = hy + dy[s->dir];
    if(nx < 0 || ny < 0 || nx >= SN_W || ny >= SN_H) {
        if(!s->wrap) { over(s, SN_HIT_WALL, now); return 0; }
        nx = (nx + SN_W) % SN_W;
        ny = (ny + SN_H) % SN_H;
    }
    cell = ny * SN_W + nx;
    tail = tail_cell(s);
    ate = cell == s->fish ? 1 : cell == s->pearl ? 2 : 0;
    /* the tail leaves its cell in this step unless the snake eats: then the head may take it */
    if(s->grid[ny][nx] == SN_BODY && (ate || cell != tail)) { over(s, SN_HIT_SELF, now); return 0; }
    s->grew = ate;
    s->last_points = 0;
    if(!ate) put(s, tail, SN_EMPTY);
    else s->len++;
    s->head = (s->head + 1) % SN_CELLS;
    s->body[s->head] = (short)cell;
    put(s, cell, SN_BODY);
    if(ate == 1) {
        s->eaten++;
        s->last_points = 10;
        s->score += 10;
        if(s->eaten % SN_FISH_LEVEL == 0 && s->interval > SN_STEP_MIN) {
            s->interval -= SN_STEP_LESS;
            if(s->interval < SN_STEP_MIN) s->interval = SN_STEP_MIN;
        }
        s->fish = free_cell(s);
        if(s->fish >= 0) put(s, s->fish, SN_FISH);
        if(s->eaten % SN_PEARL_EVERY == 0 && s->pearl < 0) {
            s->pearl = free_cell(s);
            if(s->pearl >= 0) {
                put(s, s->pearl, SN_PEARL);
                s->pearl_until = now + SN_PEARL_MS;
            }
        }
    } else if(ate == 2) {
        s->pearls++;
        s->last_points = snake_pearl_points(s, now);
        s->score += s->last_points;
        s->pearl = -1;
        s->pearl_until = 0;
    }
    if(s->len == SN_CELLS) { over(s, SN_FULL, now); return 0; }
    if(s->fish < 0 && s->pearl < 0 && free_cell(s) >= 0) {     /* never without something to eat while room is left */
        s->fish = free_cell(s);
        put(s, s->fish, SN_FISH);
    }
    return 1;
}

int snake_tick(struct snake *s, unsigned now) {
    int changed = 0, steps = 0;
    if(s->state != SN_PLAYING) return 0;
    if(s->pearl >= 0 && (int)(now - s->pearl_until) >= 0) {
        put(s, s->pearl, SN_EMPTY);
        s->pearl = -1;
        s->pearl_until = 0;
        changed = 1;
    }
    /* the steps due, but never a burst after a long stall: at most a few, then the clock starts from now */
    while(s->state == SN_PLAYING && (int)(now - s->step_at) >= 0) {
        snake_step(s, now);
        changed = 1;
        if(++steps == 3) { s->step_at = now + s->interval; break; }
        s->step_at += s->interval;
    }
    return changed;
}

unsigned snake_wait(const struct snake *s, unsigned now) {
    unsigned w;
    if(s->state != SN_PLAYING) return ~0u;
    w = (int)(s->step_at - now) > 0 ? s->step_at - now : 0;
    if(s->pearl >= 0) {
        unsigned p = (int)(s->pearl_until - now) > 0 ? s->pearl_until - now : 0;
        if(p < w) w = p;
    }
    return w;
}

int snake_pause(struct snake *s, int on, unsigned now) {
    if(on && s->state == SN_PLAYING) {
        s->state = SN_PAUSED;
        s->paused_at = now;
        s->played += now - s->since;
        return 1;
    }
    if(!on && s->state == SN_PAUSED) {
        unsigned away = now - s->paused_at;
        s->state = SN_PLAYING;
        s->since = now;
        s->step_at += away;
        if(s->pearl >= 0) s->pearl_until += away;
        return 1;
    }
    return 0;
}

int snake_cell(const struct snake *s, int x, int y) {
    int c;
    if(x < 0 || y < 0 || x >= SN_W || y >= SN_H) return SN_EMPTY;
    c = y * SN_W + x;
    if(s->grid[y][x] != SN_BODY) return s->grid[y][x];
    if(c == s->body[s->head]) return SN_HEAD;
    if(c == tail_cell(s)) return SN_TAIL;
    return SN_BODY;
}

int snake_head_dir(const struct snake *s) {
    return s->dir;
}

unsigned snake_ms(const struct snake *s, unsigned now) {
    return s->state == SN_PLAYING ? s->played + (now - s->since) : s->played;
}
