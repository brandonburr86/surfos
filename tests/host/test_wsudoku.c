/* Host tests for Sudoku's rules (user/wsudoku/sudoku.c; 12/10/26, the games pack): the solver on a known puzzle, on
   one with two solutions and on a broken grid; singles; new puzzles at each level for many seeds: a valid full
   solution, one solution only, the givens symmetric and within the level's bounds, Easy and Medium solvable by
   singles; the same seed the same puzzle; moves (a digit, a note, clearing), givens refused; a digit taking itself
   out of the notes it sees, and undo putting them back in one step; conflicts and wrong digits; hints; solving; a
   puzzle loaded from text. Built and run by `make unittest`. */
#include <stdio.h>
#include <string.h>
#include "sudoku.h"

static int checks, failed;
#define CHECK(x) do { checks++; if(!(x)) { failed++; printf("FAIL %s line %d: %s\n", __FILE__, __LINE__, #x); } } while(0)

/* a puzzle with one solution: the example printed in many places (Wikipedia's "Sudoku" article among them), its
   digits a fact of the puzzle */
static const char *puzzle = "53..7....6..195....98....6.8...6...34..8.3..17...2...6.6....28....419..5....8..79";
static const char *answer = "534678912672195348198342567859761423426853791713924856961537284287419635345286179";

static void grid_of(const char *t, unsigned char *g) {
    int i;
    for(i = 0; i < SD_N; i++) g[i] = t[i] == '.' ? 0 : (unsigned char)(t[i] - '0');
}

static int valid_full(const unsigned char *g) {
    int u, k, seen;
    for(u = 0; u < 27; u++) {
        seen = 0;
        for(k = 0; k < 9; k++) {
            int c = u < 9 ? u * 9 + k : u < 18 ? k * 9 + (u - 9) : (u - 18) / 3 * 27 + (u - 18) % 3 * 3 + k / 3 * 9 + k % 3;
            if(g[c] < 1 || g[c] > 9) return 0;
            seen |= 1 << g[c];
        }
        if(seen != 0x3FE) return 0;
    }
    return 1;
}

static void test_solver(void) {
    unsigned char g[SD_N], out[SD_N], want[SD_N];
    grid_of(puzzle, g);
    grid_of(answer, want);
    CHECK(sudoku_count(g, 2, out) == 1 && !memcmp(out, want, SD_N));
    g[0] = 0; g[1] = 0;                                 /* fewer givens, still checked up to two */
    CHECK(sudoku_count(g, 2, NULL) >= 1);
    memset(g, 0, SD_N);
    CHECK(sudoku_count(g, 2, NULL) == 2);               /* an empty grid has many */
    grid_of(puzzle, g);
    g[2] = 5;                                           /* two 5s in the top row */
    CHECK(sudoku_count(g, 2, NULL) == 0);
    grid_of(puzzle, g);
    CHECK(sudoku_singles(g) && !memcmp(g, want, SD_N)); /* this one falls to singles */
}

static void test_new(void) {
    struct sudoku s, t;
    int level, seed, i, ok;
    unsigned char g[SD_N];
    for(level = 0; level < SD_LEVELS; level++) for(seed = 1; seed <= 12; seed++) {
        sudoku_new(&s, level, (unsigned)(seed * 7919 + level));
        ok = valid_full(s.solution) && sudoku_count(s.value, 2, NULL) == 1;
        for(i = 0; i < SD_N; i++) {
            if(s.given[i] != (s.value[i] != 0)) ok = 0;
            if(s.value[i] && s.value[i] != s.solution[i]) ok = 0;
            if(s.given[i] != s.given[SD_N - 1 - i]) ok = 0;    /* symmetric about the middle */
        }
        CHECK(ok);
        CHECK(sudoku_givens(&s) >= (level == SD_EASY ? 36 : level == SD_MEDIUM ? 30 : 24) - 1);
        CHECK(sudoku_givens(&s) <= (level == SD_EASY ? 45 : level == SD_MEDIUM ? 40 : 36));
        if(level != SD_HARD) {
            memcpy(g, s.value, SD_N);
            CHECK(sudoku_singles(g));
        }
    }
    sudoku_new(&s, SD_MEDIUM, 4242);
    sudoku_new(&t, SD_MEDIUM, 4242);
    CHECK(!memcmp(s.value, t.value, SD_N) && !memcmp(s.solution, t.solution, SD_N));
    sudoku_new(&t, SD_MEDIUM, 4243);
    CHECK(memcmp(s.value, t.value, SD_N));
}

static void test_moves(void) {
    struct sudoku s;
    int c;
    CHECK(sudoku_load(&s, puzzle) && sudoku_givens(&s) == 30);
    CHECK(!sudoku_load(&s, "53..7"));
    CHECK(!sudoku_set(&s, 0, 1));                       /* a given */
    c = 2;                                              /* the top row's third cell: 4 */
    CHECK(sudoku_candidates(&s, c) == ((1 << 1) | (1 << 2) | (1 << 4)));
    CHECK(sudoku_note(&s, c, 1) && sudoku_note(&s, c, 4) && s.notes[c] == ((1 << 1) | (1 << 4)));
    CHECK(sudoku_note(&s, 3, 4) && sudoku_note(&s, 3, 2));  /* cell 3 sees cell 2 */
    CHECK(sudoku_note(&s, 30, 4));                     /* cell 30 does not */
    CHECK(sudoku_set(&s, c, 4) && s.value[c] == 4 && s.notes[c] == 0);
    CHECK(s.notes[3] == (1 << 2) && s.notes[30] == (1 << 4));
    CHECK(!sudoku_note(&s, c, 5));                      /* no notes in a filled cell */
    CHECK(sudoku_undo(&s) && s.value[c] == 0 && s.notes[c] == ((1 << 1) | (1 << 4)) && s.notes[3] == ((1 << 2) | (1 << 4)));
    CHECK(sudoku_undo(&s) && s.notes[30] == 0);
    /* conflicts and wrong digits */
    CHECK(sudoku_set(&s, c, 5) && sudoku_conflict(&s, c) && sudoku_wrong(&s, c));
    CHECK(sudoku_set(&s, c, 1) && !sudoku_conflict(&s, c) && sudoku_wrong(&s, c));
    CHECK(sudoku_set(&s, c, 0) && s.value[c] == 0 && !sudoku_wrong(&s, c));
    CHECK(!sudoku_set(&s, c, 0));                       /* nothing to clear */
    /* hints: the cell asked for, a wrong one first, else the most constrained */
    CHECK(sudoku_hint(&s, c) == c && s.value[c] == 4 && s.hints == 1);
    sudoku_set(&s, 3, 1);
    CHECK(sudoku_hint(&s, -1) == 3 && s.value[3] == 6);
    CHECK(!sudoku_solved(&s));
    while(sudoku_hint(&s, -1) >= 0) {}
    CHECK(sudoku_solved(&s) && sudoku_count_digit(&s, 7) == 9);
    /* undo goes far back */
    while(sudoku_undo(&s)) {}
    CHECK(sudoku_givens(&s) == 30 && sudoku_count_digit(&s, 5) == 3);
}

static void test_load(void) {
    struct sudoku s;
    char two[82];
    CHECK(!sudoku_load(&s, "123"));
    strcpy(two, puzzle);
    two[0] = '.'; two[1] = '.'; two[4] = '.'; two[9] = '.'; two[13] = '.'; two[14] = '.';
    two[20] = '.'; two[19] = '.'; two[27] = '.'; two[31] = '.';
    two[36] = '.'; two[40] = '.'; two[44] = '.'; two[49] = '.';
    CHECK(sudoku_load(&s, puzzle) && !strcmp(sudoku_level_names[s.level], "Medium"));
    {
        unsigned char g[SD_N];
        grid_of(two, g);
        CHECK(sudoku_load(&s, two) == (sudoku_count(g, 2, NULL) == 1));
    }
}

int main(void) {
    test_solver();
    test_new();
    test_moves();
    test_load();
    printf("test_wsudoku: %d checks, %d failed\n", checks, failed);
    return failed != 0;
}
