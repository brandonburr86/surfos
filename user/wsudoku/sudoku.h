/*
SurfOS user program: wsudoku
--------------------
File: sudoku.h  Date: 12/10/26
--------------------
Sudoku's rules (sudoku.c): a 9 x 9 grid in nine boxes of 3 x 3, some cells given; the player fills
the rest so that every row, column and box holds 1 to 9 once. Puzzles are made here from a seed:
a full grid filled at random, then cells taken away in pairs symmetric about the middle while the
puzzle keeps one solution, down to a number of givens by level; Easy and Medium puzzles are also
kept solvable by singles alone (a cell with one candidate, or a digit with one place in a unit),
Hard ones need not be. The player's moves (a digit, a note, a cell cleared) go on an undo list; a
digit placed takes that digit out of the notes it sees. No system calls and no drawing:
tests/host/test_wsudoku.c runs it on the host as it is; window.c is the window's side.
*/
#ifndef _WSUDOKU_SUDOKU_H
#define _WSUDOKU_SUDOKU_H

#define SD_N 81
#define SD_UNDO 512                     /* changes kept for undo (a digit and the notes it took out are one move) */

#define SD_EASY 0
#define SD_MEDIUM 1
#define SD_HARD 2
#define SD_LEVELS 3
extern const char *const sudoku_level_names[SD_LEVELS];

struct sd_change { short cell, move; unsigned char value; unsigned short notes; };

struct sudoku {
    unsigned char given[SD_N];          /* 1 where the puzzle gives the cell */
    unsigned char value[SD_N];          /* 0 empty, 1-9 */
    unsigned char solution[SD_N];
    unsigned short notes[SD_N];         /* bit d (1-9) for a pencilled d */
    int level;
    int moves;                          /* moves made (undone ones taken off) */
    struct sd_change undo[SD_UNDO];     /* a ring of the last changes, each with its move's number */
    int undo_n, undo_top;
    int hints;
    unsigned rng;
};

unsigned sudoku_seed(unsigned seed);    /* Marsaglia's xorshift32, as the other games */
unsigned sudoku_next(unsigned *rng);

/* a solver over a grid of 81 values (0 empty): how many solutions, counted up to max (a full grid's in out when one
   was found, out may be NULL) */
int sudoku_count(const unsigned char *grid, int max, unsigned char *out);
/* how far singles alone take a grid: the cells they fill are written; 1 when the grid is full after */
int sudoku_singles(unsigned char *grid);

void sudoku_new(struct sudoku *s, int level, unsigned seed);    /* a new puzzle */
int sudoku_load(struct sudoku *s, const char *givens);  /* 81 characters, 1-9 or '.'/'0': 0 when it has no single
                                                           solution (s untouched) */
int sudoku_givens(const struct sudoku *s);
/* the player's: 1 when the grid changed */
int sudoku_set(struct sudoku *s, int cell, int d);      /* d 1-9, or 0 to clear (notes too) */
int sudoku_note(struct sudoku *s, int cell, int d);     /* a note on or off in an empty cell */
int sudoku_undo(struct sudoku *s);
int sudoku_hint(struct sudoku *s, int prefer);          /* the right digit in a cell (prefer it when it is open): the
                                                           cell, -1 for none */
int sudoku_conflict(const struct sudoku *s, int cell);  /* its digit is also in its row, column or box */
int sudoku_wrong(const struct sudoku *s, int cell);     /* its digit is not the solution's */
int sudoku_solved(const struct sudoku *s);
int sudoku_candidates(const struct sudoku *s, int cell); /* the digits not seen from it (bits 1-9) */
int sudoku_count_digit(const struct sudoku *s, int d);  /* cells holding d */

#endif
