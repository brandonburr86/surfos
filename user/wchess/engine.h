/*
SurfOS user program: wchess
--------------------
File: engine.h  Date: 12/10/26
--------------------
The computer's play (engine.c): a search of the moves ahead that keeps the best by a score of the
positions it reaches. Its strength is how deep and how long it may look, and how much noise it
adds to its first moves' scores (the Easy level's mistakes). The clock is a function main.c
hands in, so a test gives it a fake one; nothing here makes a system call.
*/
#ifndef _WCHESS_ENGINE_H
#define _WCHESS_ENGINE_H

#include "chess.h"

#define EN_MATE 30000                   /* a mate's score, less the half moves to it */
#define EN_INF 32000

struct en_limits {
    int depth;                          /* half moves ahead, at most (1 up) */
    unsigned ms;                        /* the time it may take; 0: no limit but the depth */
    unsigned (*now)(void);              /* the clock in ms (NULL: none, the depth alone limits it) */
    int noise;                          /* up to this many centipawns added at random to each first move's score */
    unsigned seed;                      /* for the noise */
    long max_nodes;                     /* 0: no limit */
};

struct en_result {
    struct cmove move;
    int score;                          /* for the side to move, in centipawns (a mate EN_MATE - plies) */
    int depth;                          /* the last depth searched to the end */
    long nodes;
};

int engine_eval(const struct cpos *p);  /* the position's score for the side to move */
/* the move to play in g's position: 1, or 0 when there is none (mate, stalemate). The game's earlier positions count
   for repetitions */
int engine_think(const struct cgame *g, const struct en_limits *lim, struct en_result *r);

#endif
