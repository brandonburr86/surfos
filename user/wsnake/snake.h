/*
SurfOS user program: wsnake
--------------------
File: snake.h   Date: 12/10/26
--------------------
Snake's rules (snake.c), SurfOS's own: a snake crawls over a field of cells a step at a time,
turned by the arrows; each fish it eats makes it a cell longer and scores; every fifth fish a
pearl shows for a while, worth more the sooner it is taken. Walls end the game, or with open
edges the snake comes in at the other side; its own body always ends it. It crawls faster every
five fish, down to a floor. Turns typed faster than the steps are kept, two at most, so that a
quick Up-then-Left between two steps is both. The time is what main.c hands in and the
generator is seeded, so a test repeats a game. No system calls and no drawing:
tests/host/test_wsnake.c runs this on the host as it is; window.c is the window's side.
*/
#ifndef _WSNAKE_SNAKE_H
#define _WSNAKE_SNAKE_H

#define SN_W 24                         /* the field's columns and rows */
#define SN_H 18
#define SN_CELLS (SN_W * SN_H)
#define SN_START_LEN 4
#define SN_QUEUE 2                      /* turns kept ahead of the steps */
#define SN_STEP_MS 160                  /* the first speed: a step every this many ms */
#define SN_STEP_MIN 70                  /* and the fastest */
#define SN_STEP_LESS 10                 /* this much faster every SN_FISH_LEVEL fish */
#define SN_FISH_LEVEL 5
#define SN_PEARL_EVERY 5                /* a pearl after every this many fish */
#define SN_PEARL_MS 6000                /* and it shows this long */

/* what a cell holds (snake_cell()) */
#define SN_EMPTY 0
#define SN_BODY 1
#define SN_HEAD 2
#define SN_TAIL 3
#define SN_FISH 4
#define SN_PEARL 5

/* the directions */
#define SN_UP 0
#define SN_RIGHT 1
#define SN_DOWN 2
#define SN_LEFT 3

/* the states */
#define SN_READY 0                      /* a new game waits for a key */
#define SN_PLAYING 1
#define SN_PAUSED 2
#define SN_OVER 3

/* how a game ended */
#define SN_HIT_WALL 1
#define SN_HIT_SELF 2
#define SN_FULL 3                       /* the snake fills the field: won */

struct snake {
    int wrap;                           /* open edges: off one side, in at the other */
    unsigned char grid[SN_H][SN_W];     /* SN_EMPTY, SN_BODY (the whole snake), SN_FISH, SN_PEARL */
    short body[SN_CELLS];               /* the snake's cells (y * SN_W + x), a ring: body[head] its head */
    int head, len;
    int dir;                            /* the way it went at its last step */
    int queue[SN_QUEUE], queued;        /* turns typed since, in order */
    int fish;                           /* the fish's cell, -1 for none */
    int pearl;                          /* the pearl's cell, -1 for none, */
    unsigned pearl_until;               /* and when it goes */
    int state, ended;                   /* SN_*, and SN_HIT_* once over */
    unsigned score;
    int eaten, pearls;                  /* fish and pearls eaten */
    unsigned interval;                  /* the ms between steps now */
    unsigned step_at;                   /* when the next step is */
    unsigned rng;
    unsigned paused_at, played, since;  /* the pause's start; the ms played, pauses not counted; when it went on */
    int grew;                           /* the last step ate: 1 a fish, 2 a pearl (for the window's status) */
    unsigned last_points;
};

unsigned snake_seed(unsigned seed);     /* Marsaglia's xorshift32, as Mines and Swell */
unsigned snake_next(unsigned *rng);

void snake_new(struct snake *s, int wrap, unsigned seed);   /* a snake of SN_START_LEN in the middle, going right */
int snake_start(struct snake *s, unsigned now);             /* 1 when it was ready and now plays */
int snake_turn(struct snake *s, int dir);                   /* a turn typed: 1 when kept (not back onto itself) */
int snake_step(struct snake *s, unsigned now);              /* one step now: 1 while the game goes on */
int snake_tick(struct snake *s, unsigned now);              /* the steps due by now: 1 when any was taken */
unsigned snake_wait(const struct snake *s, unsigned now);   /* ms until a tick has something to do (~0u: never) */
int snake_pause(struct snake *s, int on, unsigned now);     /* 1 when that changed anything */
int snake_cell(const struct snake *s, int x, int y);        /* SN_EMPTY .. SN_PEARL, the head and the tail told apart */
int snake_head_dir(const struct snake *s);                  /* the way the head faces (the queued turn not yet) */
unsigned snake_ms(const struct snake *s, unsigned now);     /* the time played */
unsigned snake_pearl_points(const struct snake *s, unsigned now);   /* what the pearl is worth now (0: none) */

#endif
