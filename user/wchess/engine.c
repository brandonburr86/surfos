/*
SurfOS user program: wchess
--------------------
File: engine.c  Date: 12/10/26
--------------------
The computer's play (engine.h). The search is negamax with alpha-beta pruning (Knuth and Moore,
"An Analysis of Alpha-Beta Pruning", Artificial Intelligence 6, 1975), deepened a half move at a
time until the depth or the time runs out (iterative deepening), the best move of each depth
tried first at the next. At the leaves a quiescence search plays out the captures, so that a
position is not scored in the middle of an exchange. Moves are tried in an order that makes the
pruning work: the move a transposition table remembers for the position, captures by the value
taken less the taker's (most valuable victim, least valuable attacker), two "killer" moves that
refuted a sibling at the same depth, then the rest by a history of what cut off before. A king
in check is searched a half move deeper. A position met again on the way, or after fifty
moves, is a draw.

The score is material (a pawn 100, a knight 320, a bishop 330, a rook 500, a queen 900) and
where each piece stands, by rules of thumb written here as formulas rather than tables: pawns
gain as they go up the board and in the middle; knights and bishops gain near the middle; rooks
on the seventh rank; a king stays home and to a side while the queens are on, and comes to the
middle once they are off; a pair of bishops adds 30. Written for SurfOS from the papers named
and common chess knowledge.
*/
#include <string.h>
#include "engine.h"

static const int value[7] = { 0, 100, 320, 330, 500, 900, 0 };

/**** the score ****/

static int centre(int sq) {           /* 0 at the edge to 3 in the middle four squares */
    int f = CH_FILE(sq), r = CH_RANK(sq);
    int df = f < 4 ? f : 7 - f, dr = r < 4 ? r : 7 - r;
    return df < dr ? df : dr;
}

static int place(int kind, int sq, int black, int endgame) {
    int f = CH_FILE(sq), r = black ? 7 - CH_RANK(sq) : CH_RANK(sq), c = centre(sq);
    switch(kind) {
    case CH_PAWN: {
        int v = (r - 1) * 6;                            /* up the board */
        if((f == 3 || f == 4) && (r == 3 || r == 4)) v += 15;
        if(endgame) v += (r - 1) * 6;                   /* a passed pawn's race matters more then */
        return v;
    }
    case CH_KNIGHT: return c * 10 - 15;
    case CH_BISHOP: return c * 5 - 5;
    case CH_ROOK: return r == 6 ? 20 : 0;
    case CH_QUEEN: return c * 2;
    case CH_KING:
        if(endgame) return c * 12 - 15;
        return (r == 0 ? 15 : -15 * r) + (f <= 2 || f >= 6 ? 10 : -5);
    }
    return 0;
}

int engine_eval(const struct cpos *p) {
    int s, score[2] = { 0, 0 }, bishops[2] = { 0, 0 }, queens = 0, heavy = 0;
    for(s = 0; s < 128; s++) {
        int k;
        if(!CH_ON(s) || !p->sq[s]) continue;
        k = CH_KIND(p->sq[s]);
        if(k == CH_QUEEN) queens++;
        if(k >= CH_KNIGHT && k <= CH_QUEEN) heavy += value[k];
    }
    for(s = 0; s < 128; s++) {
        int pc, side;
        if(!CH_ON(s) || !(pc = p->sq[s])) continue;
        side = CH_COLOR(pc) >> 3;
        score[side] += value[CH_KIND(pc)] + place(CH_KIND(pc), s, side, !queens || heavy <= 1300);
        if(CH_KIND(pc) == CH_BISHOP) bishops[side]++;
    }
    if(bishops[0] >= 2) score[0] += 30;
    if(bishops[1] >= 2) score[1] += 30;
    return p->side ? score[1] - score[0] : score[0] - score[1];
}

/**** the transposition table ****/

#define TT_BITS 15
#define TT_EXACT 1
#define TT_LOWER 2                      /* the score is at least this */
#define TT_UPPER 3                      /* at most */

struct tt { unsigned key; struct cmove m; short score; signed char depth; unsigned char kind; };
static struct tt table[1 << TT_BITS];

/**** the search ****/

#define MAX_PLY 64

static struct {
    const struct en_limits *lim;
    unsigned start;
    long nodes;
    int stop;
    unsigned path[CH_HISTORY + MAX_PLY + 2], path2[CH_HISTORY + MAX_PLY + 2];
    int path_n;
    struct cmove killer[MAX_PLY][2];
    int history[16][128];
} S;

static int same(const struct cmove *a, const struct cmove *b) {
    return a->from == b->from && a->to == b->to && a->promo == b->promo;
}

static int timed_out(void) {
    if(S.lim->max_nodes && S.nodes >= S.lim->max_nodes) return 1;
    if(!S.lim->ms || !S.lim->now) return 0;
    return S.lim->now() - S.start >= S.lim->ms;
}

/* each move's order: higher first */
static void order(const struct cpos *p, struct cmove *m, int *key, int n, const struct cmove *best, int ply) {
    int i;
    for(i = 0; i < n; i++) {
        int k;
        if(best && same(&m[i], best)) k = 1000000;
        else if(m[i].flags & CM_CAPTURE)
            k = 100000 + value[CH_KIND(p->sq[m[i].to]) ? CH_KIND(p->sq[m[i].to]) : CH_PAWN] * 10 - value[CH_KIND(p->sq[m[i].from])] / 10;
        else if(m[i].flags & CM_PROMO) k = 90000 + value[m[i].promo];
        else if(ply < MAX_PLY && same(&m[i], &S.killer[ply][0])) k = 80000;
        else if(ply < MAX_PLY && same(&m[i], &S.killer[ply][1])) k = 79000;
        else k = S.history[p->sq[m[i].from] & 15][m[i].to];
        key[i] = k;
    }
}

static void pick(struct cmove *m, int *key, int n, int i) {     /* the best of i.. to i */
    int j, b = i;
    for(j = i + 1; j < n; j++) if(key[j] > key[b]) b = j;
    if(b != i) {
        struct cmove t = m[i]; int tk = key[i];
        m[i] = m[b]; key[i] = key[b];
        m[b] = t; key[b] = tk;
    }
}

static int quiesce(struct cpos *p, int alpha, int beta, int ply) {
    struct cmove m[CH_MAXMOVES];
    int key[CH_MAXMOVES], n, i, stand;
    struct cundo u;
    S.nodes++;
    if((S.nodes & 1023) == 0 && timed_out()) S.stop = 1;
    if(S.stop) return 0;
    stand = engine_eval(p);
    if(stand >= beta) return stand;
    if(stand > alpha) alpha = stand;
    if(ply >= MAX_PLY) return stand;
    n = chess_pseudo(p, m, 1);
    order(p, m, key, n, NULL, MAX_PLY);
    for(i = 0; i < n; i++) {
        int score;
        pick(m, key, n, i);
        if(!chess_make(p, &m[i], &u)) continue;
        score = -quiesce(p, -beta, -alpha, ply + 1);
        chess_unmake(p, &u);
        if(S.stop) return 0;
        if(score >= beta) return score;
        if(score > alpha) alpha = score;
    }
    return alpha;
}

static int repeated(const struct cpos *p) {
    int i;
    for(i = S.path_n - 2; i >= 0 && i >= S.path_n - p->halfmove; i -= 2)
        if(S.path[i] == p->hash && S.path2[i] == p->hash2) return 1;
    return 0;
}

static int negamax(struct cpos *p, int depth, int alpha, int beta, int ply) {
    struct cmove m[CH_MAXMOVES], best_m;
    int key[CH_MAXMOVES], n, i, legal = 0, best = -EN_INF, alpha0 = alpha, check;
    struct cundo u;
    struct tt *e = &table[p->hash & ((1 << TT_BITS) - 1)];
    const struct cmove *tt_move = NULL;
    S.nodes++;
    if((S.nodes & 1023) == 0 && timed_out()) S.stop = 1;
    if(S.stop) return 0;
    if(ply && (repeated(p) || p->halfmove >= 100)) return 0;
    if(e->key == p->hash2 && e->kind) {
        tt_move = &e->m;
        if(ply && e->depth >= depth) {
            int sc = e->score;
            if(sc > EN_MATE - 1000) sc -= ply; else if(sc < -EN_MATE + 1000) sc += ply;
            if(e->kind == TT_EXACT) return sc;
            if(e->kind == TT_LOWER && sc >= beta) return sc;
            if(e->kind == TT_UPPER && sc <= alpha) return sc;
        }
    }
    check = chess_in_check(p);
    if(check) depth++;
    if(depth <= 0) return quiesce(p, alpha, beta, ply);
    if(ply >= MAX_PLY - 1) return engine_eval(p);
    n = chess_pseudo(p, m, 0);
    order(p, m, key, n, tt_move, ply);
    memset(&best_m, 0, sizeof(best_m));
    S.path[S.path_n] = p->hash;
    S.path2[S.path_n] = p->hash2;
    S.path_n++;
    for(i = 0; i < n; i++) {
        int score;
        pick(m, key, n, i);
        if(!chess_make(p, &m[i], &u)) continue;
        legal++;
        score = -negamax(p, depth - 1, -beta, -alpha, ply + 1);
        chess_unmake(p, &u);
        if(S.stop) break;
        if(score > best) { best = score; best_m = m[i]; }
        if(score > alpha) alpha = score;
        if(alpha >= beta) {
            if(!(m[i].flags & (CM_CAPTURE | CM_PROMO)) && ply < MAX_PLY) {
                if(!same(&m[i], &S.killer[ply][0])) { S.killer[ply][1] = S.killer[ply][0]; S.killer[ply][0] = m[i]; }
                S.history[p->sq[m[i].from] & 15][m[i].to] += depth * depth;
                if(S.history[p->sq[m[i].from] & 15][m[i].to] > 60000) memset(S.history, 0, sizeof(S.history));
            }
            break;
        }
    }
    S.path_n--;
    if(S.stop) return 0;
    if(!legal) return check ? -EN_MATE + ply : 0;
    {
        int sc = best;
        if(sc > EN_MATE - 1000) sc += ply; else if(sc < -EN_MATE + 1000) sc -= ply;
        e->key = p->hash2;
        e->m = best_m;
        e->score = (short)sc;
        e->depth = (signed char)(depth > 127 ? 127 : depth);
        e->kind = best <= alpha0 ? TT_UPPER : best >= beta ? TT_LOWER : TT_EXACT;
    }
    return best;
}

static unsigned noise_rng;
static int noise(int most) {
    unsigned x = noise_rng;
    if(most <= 0) return 0;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    noise_rng = x;
    return (int)(x % (unsigned)(most + 1));
}

int engine_think(const struct cgame *g, const struct en_limits *lim, struct en_result *r) {
    struct cmove root[CH_MAXMOVES];
    int rnoise[CH_MAXMOVES], key[CH_MAXMOVES], n, i, d, max_depth;
    struct cpos p = g->pos;
    struct cundo u;
    memset(r, 0, sizeof(*r));
    memset(&S, 0, sizeof(S));
    memset(table, 0, sizeof(table));
    S.lim = lim;
    S.start = lim->now ? lim->now() : 0;
    noise_rng = lim->seed ? lim->seed : 0x1234567u;
    for(i = 0; i <= g->n && i < CH_HISTORY + 1; i++) { S.path[i] = g->hashes[i]; S.path2[i] = g->hashes2[i]; }
    S.path_n = g->n;                                    /* the current position is pushed by the search itself */
    n = chess_legal(&p, root);
    if(!n) return 0;
    for(i = 0; i < n; i++) rnoise[i] = noise(lim->noise);
    r->move = root[0];
    max_depth = lim->depth > 0 ? lim->depth : 1;
    if(max_depth > MAX_PLY - 4) max_depth = MAX_PLY - 4;
    for(d = 1; d <= max_depth; d++) {
        int alpha = -EN_INF, best = -EN_INF, bi = 0;
        struct cmove prev = r->move;
        order(&p, root, key, n, &prev, 0);
        /* root moves sorted once by key, keeping the noise with its move */
        for(i = 0; i < n; i++) {
            int j, b = i;
            for(j = i + 1; j < n; j++) if(key[j] > key[b]) b = j;
            if(b != i) {
                struct cmove t = root[i]; int tk = key[i], tn = rnoise[i];
                root[i] = root[b]; key[i] = key[b]; rnoise[i] = rnoise[b];
                root[b] = t; key[b] = tk; rnoise[b] = tn;
            }
        }
        S.path[S.path_n] = p.hash;
        S.path2[S.path_n] = p.hash2;
        S.path_n++;
        for(i = 0; i < n; i++) {
            int score;
            chess_make(&p, &root[i], &u);
            score = -negamax(&p, d - 1, -EN_INF, -alpha, 1);
            chess_unmake(&p, &u);
            if(S.stop) break;
            if(score < EN_MATE - 1000 && score > -EN_MATE + 1000) score += rnoise[i];
            if(score > best) { best = score; bi = i; }
            if(score > alpha) alpha = score;
        }
        S.path_n--;
        if(S.stop) {
            /* a depth cut short: its best is kept only when the move searched first (the last depth's best) was
               searched to the end and something did better */
            if(i > 0 && bi != 0) { r->move = root[bi]; r->score = best; }
            break;
        }
        r->move = root[bi];
        r->score = best;
        r->depth = d;
        if(best > EN_MATE - 1000 || best < -EN_MATE + 1000) break;     /* a mate found: no deeper search needed */
        if(lim->ms && lim->now && lim->now() - S.start >= lim->ms / 2) break;  /* the next depth would not end */
    }
    r->nodes = S.nodes;
    return 1;
}
