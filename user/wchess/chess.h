/*
SurfOS user program: wchess
--------------------
File: chess.h   Date: 12/10/26
--------------------
Chess's rules (chess.c): the board, legal moves (castling, en passant and promotion with them),
check, mate, stalemate and the draws a player need not claim here (the fifty-move rule, a third
repetition, too little material to mate), moves written in standard algebraic notation, and
positions in Forsyth-Edwards Notation (FEN) for tests. The computer's play is engine.c. No
system calls and no drawing: tests/host/test_wchess.c runs these on the host as they are.

The board is the "0x88" layout: square = rank * 16 + file (a1 is 0, h1 7, a8 112), so a square
off the board has a bit of 0x88 set and a step off an edge is seen at once.
*/
#ifndef _WCHESS_CHESS_H
#define _WCHESS_CHESS_H

/* pieces: a kind, and BLACK for Black's */
#define CH_EMPTY 0
#define CH_PAWN 1
#define CH_KNIGHT 2
#define CH_BISHOP 3
#define CH_ROOK 4
#define CH_QUEEN 5
#define CH_KING 6
#define CH_BLACK 8
#define CH_KIND(p) ((p) & 7)
#define CH_COLOR(p) ((p) & CH_BLACK)

#define CH_WHITE 0
#define CH_SQ(file, rank) ((rank) * 16 + (file))
#define CH_FILE(sq) ((sq) & 7)
#define CH_RANK(sq) ((sq) >> 4)
#define CH_ON(sq) (!((sq) & 0x88))

/* castling rights */
#define CH_WK 1
#define CH_WQ 2
#define CH_BK 4
#define CH_BQ 8

/* a move's flags */
#define CM_CAPTURE 1
#define CM_EP 2
#define CM_CASTLE 4
#define CM_DOUBLE 8
#define CM_PROMO 16

struct cmove { unsigned char from, to, promo, flags; };

struct cpos {
    unsigned char sq[128];
    int side;                           /* CH_WHITE or CH_BLACK: who moves */
    int castle;                         /* CH_WK | ... */
    int ep;                             /* the square a pawn may take en passant onto, -1 for none */
    int halfmove, fullmove;             /* moves since a capture or a pawn's move (half moves); the move's number */
    int king[2];                        /* each side's king's square, [0] White's, [1] Black's */
    unsigned hash, hash2;               /* the position's Zobrist key (two words: 64 bits for the repetition test) */
};

/* what make() keeps to take the move back */
struct cundo { struct cmove m; unsigned char captured; int castle, ep, halfmove; unsigned hash, hash2; };

#define CH_MAXMOVES 256                 /* moves of one position, at most (218 is the known most) */
#define CH_HISTORY 1024                 /* half moves of a game kept */

/* a game's end */
#define CH_GOING 0
#define CH_MATE 1
#define CH_STALEMATE 2
#define CH_FIFTY 3
#define CH_THREEFOLD 4
#define CH_MATERIAL 5

struct cgame {
    struct cpos pos;
    struct cpos start;                  /* the position the game began from */
    struct cundo undo[CH_HISTORY];      /* each half move made */
    unsigned hashes[CH_HISTORY + 1], hashes2[CH_HISTORY + 1];  /* each position's key, the first the start's */
    int n;                              /* half moves made */
    char san[CH_HISTORY][8];            /* each written down */
};

void chess_init(void);                  /* the keys (once; every other call calls it) */
void chess_start(struct cpos *p);       /* the initial position */
int chess_fen(struct cpos *p, const char *fen);         /* 0 for a FEN that is not a legal position */
void chess_to_fen(const struct cpos *p, char *out, int n);
int chess_attacked(const struct cpos *p, int sq, int by);   /* by CH_WHITE or CH_BLACK */
int chess_in_check(const struct cpos *p);               /* the side to move */
int chess_pseudo(const struct cpos *p, struct cmove *out, int captures);   /* every move but whether the king is left
                                                                                in check; captures: only captures and
                                                                                promotions */
int chess_make(struct cpos *p, const struct cmove *m, struct cundo *u);    /* 0 (and nothing done) when it leaves the
                                                                                mover's king in check */
void chess_unmake(struct cpos *p, const struct cundo *u);
int chess_legal(const struct cpos *p, struct cmove *out);  /* every legal move */
int chess_find(const struct cpos *p, int from, int to, int promo, struct cmove *m);  /* the legal move: 1, else 0 */
void chess_san(const struct cpos *p, const struct cmove *m, char *out);  /* the move, legal in p, written: Nbd7,
                                                                            exd6, O-O, e8=Q+, Qh7# (8 bytes) */
int chess_parse(const struct cpos *p, const char *san, struct cmove *m);   /* "e4", "Nf3", "e7e8q" ... : 1 found */
long chess_perft(struct cpos *p, int depth);            /* the leaf count, the move generator's standard test */

void cgame_new(struct cgame *g, const struct cpos *from);  /* NULL: the initial position */
int cgame_play(struct cgame *g, const struct cmove *m);    /* a legal move made and written: 1 */
int cgame_takeback(struct cgame *g);                       /* the last half move undone: 1 */
int cgame_status(const struct cgame *g);                   /* CH_GOING, CH_MATE ... */
int cgame_repetitions(const struct cgame *g);              /* times the position now has stood (1: new) */

#endif
