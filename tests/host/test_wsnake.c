/* Host tests for Snake's rules (user/wsnake/snake.c; 12/10/26, the games pack): a new snake in the middle going
   right with a fish on a free cell; a step forward; turns kept two at a time, never back onto itself; eating grows it
   and scores; the speed rises every five fish; a pearl after five fish, its worth falling with time and its end; the
   wall ends a game, open edges let it through; biting itself ends it, but following its own tail does not; pauses
   stop the clock and the steps; a stalled clock takes at most three steps; the same seed plays the same game. Built
   and run by `make unittest`. */
#include <stdio.h>
#include <string.h>
#include "snake.h"

static int checks, failed;
#define CHECK(x) do { checks++; if(!(x)) { failed++; printf("FAIL %s line %d: %s\n", __FILE__, __LINE__, #x); } } while(0)

static struct snake s;

static int head_x(void) { return s.body[s.head] % SN_W; }
static int head_y(void) { return s.body[s.head] / SN_W; }

static int count(int what) {
    int x, y, n = 0;
    for(y = 0; y < SN_H; y++) for(x = 0; x < SN_W; x++) if(s.grid[y][x] == what) n++;
    return n;
}

/* the fish moved to the cell ahead of the head */
static void fish_ahead(int dir) {
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    int x = head_x() + dx[dir], y = head_y() + dy[dir];
    s.grid[s.fish / SN_W][s.fish % SN_W] = SN_EMPTY;
    s.fish = y * SN_W + x;
    s.grid[y][x] = SN_FISH;
}

static void test_new(void) {
    snake_new(&s, 0, 42);
    CHECK(s.state == SN_READY && s.len == SN_START_LEN && s.dir == SN_RIGHT);
    CHECK(count(SN_BODY) == SN_START_LEN && count(SN_FISH) == 1 && count(SN_PEARL) == 0);
    CHECK(head_y() == SN_H / 2 && snake_cell(&s, head_x(), head_y()) == SN_HEAD);
    CHECK(snake_cell(&s, head_x() - SN_START_LEN + 1, head_y()) == SN_TAIL);
    CHECK(snake_cell(&s, head_x() - 1, head_y()) == SN_BODY);
    CHECK(snake_wait(&s, 1000) == ~0u);
    CHECK(!snake_step(&s, 1000));                       /* nothing moves before the start */
    CHECK(snake_start(&s, 1000) && !snake_start(&s, 1000));
    CHECK(snake_wait(&s, 1000) == SN_STEP_MS);
}

static void test_steps_and_turns(void) {
    int x, y;
    snake_new(&s, 0, 7);
    snake_start(&s, 0);
    if(s.fish == s.body[s.head] + 1) fish_ahead(SN_UP);  /* nothing to eat straight ahead */
    x = head_x();
    y = head_y();
    CHECK(!snake_tick(&s, SN_STEP_MS - 1));
    CHECK(snake_tick(&s, SN_STEP_MS) && head_x() == x + 1 && head_y() == y && s.len == SN_START_LEN);
    CHECK(count(SN_BODY) == SN_START_LEN);
    CHECK(!snake_turn(&s, SN_LEFT));                    /* back onto itself */
    CHECK(!snake_turn(&s, SN_RIGHT));                   /* the way it goes */
    CHECK(snake_turn(&s, SN_UP));
    CHECK(!snake_turn(&s, SN_DOWN));                    /* back onto the queued way */
    CHECK(snake_turn(&s, SN_LEFT));                     /* up then left, between two steps */
    CHECK(!snake_turn(&s, SN_DOWN));                    /* two kept at most */
    snake_step(&s, 0);
    CHECK(head_y() == y - 1 && s.dir == SN_UP);
    snake_step(&s, 0);
    CHECK(head_x() == x && s.dir == SN_LEFT && s.queued == 0);
}

static void test_eat(void) {
    int i;
    unsigned score;
    snake_new(&s, 0, 9);
    snake_start(&s, 0);
    fish_ahead(SN_RIGHT);
    CHECK(snake_step(&s, 0) && s.len == SN_START_LEN + 1 && s.score == 10 && s.eaten == 1 && s.grew == 1);
    CHECK(count(SN_FISH) == 1 && count(SN_BODY) == SN_START_LEN + 1);
    CHECK(s.fish != s.body[s.head]);
    /* five fish: faster, and a pearl */
    for(i = 0; i < 4; i++) {
        snake_turn(&s, i % 2 ? SN_RIGHT : SN_UP);
        fish_ahead(s.queue[0]);
        snake_step(&s, 1000);
    }
    CHECK(s.eaten == 5 && s.interval == SN_STEP_MS - SN_STEP_LESS);
    CHECK(s.pearl >= 0 && count(SN_PEARL) == 1 && s.pearl_until == 1000 + SN_PEARL_MS);
    CHECK(snake_pearl_points(&s, 1000) == 50);
    CHECK(snake_pearl_points(&s, 1000 + SN_PEARL_MS / 2) == 30);
    /* the pearl eaten halfway */
    score = s.score;
    s.grid[s.pearl / SN_W][s.pearl % SN_W] = SN_EMPTY;
    {
        int ahead = s.body[s.head] + (s.dir == SN_RIGHT ? 1 : s.dir == SN_LEFT ? -1 : s.dir == SN_UP ? -SN_W : SN_W);
        if(ahead == s.fish) { s.grid[s.fish / SN_W][s.fish % SN_W] = SN_EMPTY; s.fish = -1; }
        s.pearl = ahead;
        s.grid[ahead / SN_W][ahead % SN_W] = SN_PEARL;
    }
    CHECK(snake_step(&s, 1000 + SN_PEARL_MS / 2) && s.grew == 2 && s.score == score + 30 && s.pearl < 0);
    CHECK(s.pearls == 1 && count(SN_PEARL) == 0 && count(SN_FISH) == 1);
}

static void test_pearl_goes(void) {
    snake_new(&s, 0, 11);
    snake_start(&s, 0);
    s.pearl = 0;
    s.grid[0][0] = SN_PEARL;
    s.pearl_until = 500;
    s.step_at = 10000;
    CHECK(snake_wait(&s, 100) == 400);
    CHECK(snake_tick(&s, 500) && s.pearl < 0 && count(SN_PEARL) == 0);
}

static void test_walls(void) {
    int i;
    snake_new(&s, 0, 3);
    snake_start(&s, 0);
    s.grid[s.fish / SN_W][s.fish % SN_W] = SN_EMPTY;     /* no fish in the way */
    s.fish = -1;
    for(i = 0; i < SN_W && s.state == SN_PLAYING; i++) snake_step(&s, 0);
    CHECK(s.state == SN_OVER && s.ended == SN_HIT_WALL && head_x() == SN_W - 1);
    snake_new(&s, 1, 3);
    snake_start(&s, 0);
    s.grid[s.fish / SN_W][s.fish % SN_W] = SN_EMPTY;
    s.fish = -1;
    for(i = 0; i < SN_W / 2 - SN_START_LEN / 2 + 1; i++) snake_step(&s, 0);
    CHECK(s.state == SN_PLAYING && head_x() == 0);    /* through the right wall, in at the left */
    snake_turn(&s, SN_UP);
    for(i = 0; i < SN_H / 2 + 1; i++) snake_step(&s, 0);
    CHECK(s.state == SN_PLAYING && head_y() == SN_H - 1);
}

static void test_self(void) {
    /* a snake of 5 turning in a tight square bites itself; one of 4 follows its own tail */
    snake_new(&s, 0, 5);
    snake_start(&s, 0);
    s.grid[s.fish / SN_W][s.fish % SN_W] = SN_EMPTY;
    s.fish = -1;
    snake_turn(&s, SN_DOWN); snake_step(&s, 0);
    snake_turn(&s, SN_LEFT); snake_step(&s, 0);
    snake_turn(&s, SN_UP); snake_step(&s, 0);
    CHECK(s.state == SN_PLAYING);                       /* into the cell the tail just left */
    snake_new(&s, 0, 5);
    snake_start(&s, 0);
    fish_ahead(SN_RIGHT);
    snake_step(&s, 0);                                  /* 5 long */
    s.grid[s.fish / SN_W][s.fish % SN_W] = SN_EMPTY;
    s.fish = -1;
    snake_turn(&s, SN_DOWN); snake_step(&s, 0);
    snake_turn(&s, SN_LEFT); snake_step(&s, 0);
    snake_turn(&s, SN_UP); snake_step(&s, 0);
    CHECK(s.state == SN_OVER && s.ended == SN_HIT_SELF);
}

static void test_pause_and_stall(void) {
    int x;
    snake_new(&s, 0, 13);
    snake_start(&s, 1000);
    s.grid[s.fish / SN_W][s.fish % SN_W] = SN_EMPTY;
    s.fish = -1;
    CHECK(snake_pause(&s, 1, 1100) && s.state == SN_PAUSED && !snake_pause(&s, 1, 1100));
    x = head_x();
    CHECK(!snake_tick(&s, 9000) && head_x() == x && snake_wait(&s, 9000) == ~0u);
    CHECK(snake_ms(&s, 9000) == 100);
    CHECK(snake_pause(&s, 0, 9000) && snake_wait(&s, 9000) == SN_STEP_MS - 100);
    CHECK(snake_ms(&s, 9050) == 150);
    x = head_x();
    snake_tick(&s, 60000);                              /* a long stall: three steps, then from now */
    CHECK(head_x() == x + 3 && snake_wait(&s, 60000) == SN_STEP_MS);
}

static void test_repeat(void) {
    struct snake a, b;
    int i;
    snake_new(&a, 0, 99);
    snake_new(&b, 0, 99);
    CHECK(!memcmp(&a, &b, sizeof(a)));
    snake_new(&b, 0, 100);
    for(i = 0; i < 20 && a.fish == b.fish; i++) snake_new(&b, 0, 100 + i);
    CHECK(a.fish != b.fish);
}

int main(void) {
    test_new();
    test_steps_and_turns();
    test_eat();
    test_pearl_goes();
    test_walls();
    test_self();
    test_pause_and_stall();
    test_repeat();
    printf("test_wsnake: %d checks, %d failed\n", checks, failed);
    return failed != 0;
}
