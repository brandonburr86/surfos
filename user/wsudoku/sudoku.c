/*
SurfOS user program: wsudoku
--------------------
File: sudoku.c  Date: 12/10/26
--------------------
Sudoku's rules (sudoku.h). Each row, column and box keeps a bit mask of the digits in it; the
solver is a depth-first search that always fills the empty cell with the fewest candidates first
(the "most constrained variable" rule of constraint search), so counting a puzzle's solutions up
to two, which is how uniqueness is told, takes a few thousand steps at most. The same search with
its candidates in a shuffled order fills an empty grid at random for a new puzzle. Singles are the
two plainest deductions: a cell with one candidate left, and a digit with one cell left for it in
a row, column or box.
Sources: the puzzle's rules are public; search with the most constrained variable first is
textbook constraint satisfaction (Russell and Norvig, "Artificial Intelligence: A Modern
Approach", chapter 6). The generator is Marsaglia, "Xorshift RNGs", J. Stat. Software 8(14), 2003.
Written for SurfOS.
*/
#include <string.h>
#include "sudoku.h"

const char *const sudoku_level_names[SD_LEVELS] = { "Easy", "Medium", "Hard" };
static const int target_givens[SD_LEVELS] = { 36, 30, 24 };

#define ALL 0x3FE                       /* digits 1-9 */

unsigned sudoku_seed(unsigned seed) {
    return seed ? seed : 0x2545F491u;
}

unsigned sudoku_next(unsigned *rng) {
    unsigned x = *rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *rng = x;
}

static int box_of(int cell) {
    return cell / 27 * 3 + cell % 9 / 3;
}

static int popcount(unsigned v) {
    int n = 0;
    for(; v; v &= v - 1) n++;
    return n;
}

/**** the solver ****/

struct solver {
    unsigned char g[SD_N];
    unsigned short row[9], col[9], box[9];
    int found, max;
    unsigned char *out;
    unsigned *rng;                      /* NULL: digits in order; else shuffled */
    long steps, limit;                  /* a bound on the work (never met by a sound puzzle) */
};

static int setup(struct solver *v, const unsigned char *grid) {
    int i, d, bit;
    memset(v, 0, sizeof(*v));
    for(i = 0; i < SD_N; i++) {
        d = grid[i];
        v->g[i] = (unsigned char)d;
        if(!d) continue;
        bit = 1 << d;
        if((v->row[i / 9] | v->col[i % 9] | v->box[box_of(i)]) & bit) return 0;    /* two of a digit already */
        v->row[i / 9] |= (unsigned short)bit;
        v->col[i % 9] |= (unsigned short)bit;
        v->box[box_of(i)] |= (unsigned short)bit;
    }
    return 1;
}

static void search(struct solver *v) {
    int i, best = -1, bestn = 10, n, order[9], k, d, j;
    unsigned cand, bestc = 0;
    if(v->found >= v->max || ++v->steps > v->limit) return;
    for(i = 0; i < SD_N; i++) {
        if(v->g[i]) continue;
        cand = ALL & ~(v->row[i / 9] | v->col[i % 9] | v->box[box_of(i)]);
        n = popcount(cand);
        if(n < bestn) { best = i; bestn = n; bestc = cand; if(n <= 1) break; }
    }
    if(best < 0) {                                      /* full */
        if(!v->found++ && v->out) memcpy(v->out, v->g, SD_N);
        return;
    }
    if(!bestn) return;
    for(k = 0, d = 1; d <= 9; d++) if(bestc & (1u << d)) order[k++] = d;
    if(v->rng) for(j = k - 1; j > 0; j--) {             /* Fisher and Yates */
        int r = (int)(sudoku_next(v->rng) % (unsigned)(j + 1)), t = order[j];
        order[j] = order[r];
        order[r] = t;
    }
    for(j = 0; j < k && v->found < v->max; j++) {
        unsigned short bit = (unsigned short)(1 << order[j]);
        v->g[best] = (unsigned char)order[j];
        v->row[best / 9] |= bit; v->col[best % 9] |= bit; v->box[box_of(best)] |= bit;
        search(v);
        v->row[best / 9] &= (unsigned short)~bit; v->col[best % 9] &= (unsigned short)~bit;
        v->box[box_of(best)] &= (unsigned short)~bit;
        v->g[best] = 0;
    }
}

int sudoku_count(const unsigned char *grid, int max, unsigned char *out) {
    struct solver v;
    if(!setup(&v, grid)) return 0;
    v.max = max;
    v.out = out;
    v.limit = 2000000;
    search(&v);
    return v.found;
}

static void fill_random(unsigned char *out, unsigned *rng) {
    struct solver v;
    unsigned char empty[SD_N];
    memset(empty, 0, sizeof(empty));
    setup(&v, empty);
    v.max = 1;
    v.out = out;
    v.rng = rng;
    v.limit = 2000000;
    search(&v);
}

int sudoku_singles(unsigned char *g) {
    unsigned short row[9], col[9], box[9];
    int i, d, u, k, changed = 1, filled = 0;
    while(changed) {
        changed = 0;
        memset(row, 0, sizeof(row)); memset(col, 0, sizeof(col)); memset(box, 0, sizeof(box));
        for(i = 0; i < SD_N; i++) if(g[i]) {
            row[i / 9] |= (unsigned short)(1 << g[i]); col[i % 9] |= (unsigned short)(1 << g[i]);
            box[box_of(i)] |= (unsigned short)(1 << g[i]);
        }
        for(i = 0; i < SD_N; i++) {                     /* a cell with one candidate */
            unsigned c;
            if(g[i]) continue;
            c = ALL & ~(row[i / 9] | col[i % 9] | box[box_of(i)]);
            if(popcount(c) != 1) continue;
            for(d = 1; !(c & (1u << d)); d++) {}
            g[i] = (unsigned char)d;
            row[i / 9] |= (unsigned short)(1 << d); col[i % 9] |= (unsigned short)(1 << d);
            box[box_of(i)] |= (unsigned short)(1 << d);
            changed = 1;
        }
        for(u = 0; u < 27; u++) for(d = 1; d <= 9; d++) {  /* a digit with one place in a unit */
            int place = -1, n = 0;
            for(k = 0; k < 9; k++) {
                int c = u < 9 ? u * 9 + k : u < 18 ? k * 9 + (u - 9) : ((u - 18) / 3 * 27 + (u - 18) % 3 * 3 + k / 3 * 9 + k % 3);
                if(g[c] == d) { n = -1; break; }
                if(!g[c] && !((row[c / 9] | col[c % 9] | box[box_of(c)]) & (1 << d))) { place = c; n++; }
            }
            if(n != 1) continue;
            g[place] = (unsigned char)d;
            row[place / 9] |= (unsigned short)(1 << d); col[place % 9] |= (unsigned short)(1 << d);
            box[box_of(place)] |= (unsigned short)(1 << d);
            changed = 1;
        }
    }
    for(i = 0; i < SD_N; i++) if(g[i]) filled++;
    return filled == SD_N;
}

/**** puzzles ****/

static int keeps(const unsigned char *grid, int level) {
    unsigned char t[SD_N];
    if(sudoku_count(grid, 2, NULL) != 1) return 0;
    if(level == SD_HARD) return 1;
    memcpy(t, grid, SD_N);
    return sudoku_singles(t);
}

static void start(struct sudoku *s, int level) {
    int i;
    for(i = 0; i < SD_N; i++) s->given[i] = s->value[i] != 0;
    memset(s->notes, 0, sizeof(s->notes));
    s->level = level;
    s->moves = 0;
    s->undo_n = s->undo_top = 0;
    s->hints = 0;
}

void sudoku_new(struct sudoku *s, int level, unsigned seed) {
    int pairs[41], i, j, n, givens = SD_N;
    unsigned char g[SD_N];
    if(level < 0 || level >= SD_LEVELS) level = SD_MEDIUM;
    memset(s, 0, sizeof(*s));
    s->rng = sudoku_seed(seed);
    fill_random(s->solution, &s->rng);
    memcpy(g, s->solution, SD_N);
    for(i = 0; i < 41; i++) pairs[i] = i;              /* cell i and 80 - i (40 is the middle, alone) */
    for(i = 40; i > 0; i--) {
        int r = (int)(sudoku_next(&s->rng) % (unsigned)(i + 1)), t = pairs[i];
        pairs[i] = pairs[r];
        pairs[r] = t;
    }
    for(j = 0; j < 41 && givens > target_givens[level]; j++) {
        int a = pairs[j], b = SD_N - 1 - a;
        unsigned char va = g[a], vb = g[b];
        n = a == b ? 1 : 2;
        g[a] = g[b] = 0;
        if(keeps(g, level)) givens -= n;
        else { g[a] = va; g[b] = vb; }
    }
    memcpy(s->value, g, SD_N);
    start(s, level);
}

int sudoku_load(struct sudoku *s, const char *givens) {
    unsigned char g[SD_N], sol[SD_N];
    int i;
    for(i = 0; i < SD_N; i++) {
        char c = givens[i];
        if(c >= '1' && c <= '9') g[i] = (unsigned char)(c - '0');
        else if(c == '.' || c == '0') g[i] = 0;
        else return 0;
    }
    if(givens[SD_N]) return 0;
    if(sudoku_count(g, 2, sol) != 1) return 0;
    memset(s, 0, sizeof(*s));
    s->rng = sudoku_seed(1);
    memcpy(s->value, g, SD_N);
    memcpy(s->solution, sol, SD_N);
    start(s, SD_MEDIUM);
    return 1;
}

int sudoku_givens(const struct sudoku *s) {
    int i, n = 0;
    for(i = 0; i < SD_N; i++) n += s->given[i];
    return n;
}

/**** the player's moves ****/

static void record(struct sudoku *s, int cell) {
    struct sd_change *c = &s->undo[s->undo_top];
    c->cell = (short)cell;
    c->move = (short)s->moves;
    c->value = s->value[cell];
    c->notes = s->notes[cell];
    s->undo_top = (s->undo_top + 1) % SD_UNDO;
    if(s->undo_n < SD_UNDO) s->undo_n++;
}

static int sees(int a, int b) {
    return a != b && (a / 9 == b / 9 || a % 9 == b % 9 || box_of(a) == box_of(b));
}

int sudoku_set(struct sudoku *s, int cell, int d) {
    int i;
    if(cell < 0 || cell >= SD_N || d < 0 || d > 9 || s->given[cell]) return 0;
    if(s->value[cell] == d && (d || !s->notes[cell])) return 0;
    s->moves++;
    record(s, cell);
    s->value[cell] = (unsigned char)d;
    s->notes[cell] = 0;
    if(d) for(i = 0; i < SD_N; i++)                     /* the digit out of the notes it sees */
        if(sees(cell, i) && (s->notes[i] & (1 << d))) {
            record(s, i);
            s->notes[i] &= (unsigned short)~(1 << d);
        }
    return 1;
}

int sudoku_note(struct sudoku *s, int cell, int d) {
    if(cell < 0 || cell >= SD_N || d < 1 || d > 9 || s->given[cell] || s->value[cell]) return 0;
    s->moves++;
    record(s, cell);
    s->notes[cell] ^= (unsigned short)(1 << d);
    return 1;
}

int sudoku_undo(struct sudoku *s) {
    int move, any = 0;
    if(!s->undo_n) return 0;
    move = s->undo[(s->undo_top + SD_UNDO - 1) % SD_UNDO].move;
    while(s->undo_n) {
        int at = (s->undo_top + SD_UNDO - 1) % SD_UNDO;
        struct sd_change *c = &s->undo[at];
        if(c->move != move) break;
        s->value[c->cell] = c->value;
        s->notes[c->cell] = c->notes;
        s->undo_top = at;
        s->undo_n--;
        any = 1;
    }
    return any;
}

int sudoku_candidates(const struct sudoku *s, int cell) {
    int i, seen = 0;
    for(i = 0; i < SD_N; i++) if(sees(cell, i) && s->value[i]) seen |= 1 << s->value[i];
    return ALL & ~seen;
}

int sudoku_hint(struct sudoku *s, int prefer) {
    int i, cell = -1, best = 10;
    if(prefer >= 0 && prefer < SD_N && s->value[prefer] != s->solution[prefer]) cell = prefer;
    for(i = 0; i < SD_N && cell < 0; i++)               /* a wrong digit first: it is put right */
        if(s->value[i] && s->value[i] != s->solution[i]) cell = i;
    if(cell < 0) for(i = 0; i < SD_N; i++) {            /* else the open cell with the fewest candidates */
        int n;
        if(s->value[i]) continue;
        n = popcount((unsigned)sudoku_candidates(s, i));
        if(n < best) { best = n; cell = i; }
    }
    if(cell < 0) return -1;
    sudoku_set(s, cell, s->solution[cell]);
    s->hints++;
    return cell;
}

int sudoku_conflict(const struct sudoku *s, int cell) {
    int i, d = s->value[cell];
    if(!d) return 0;
    for(i = 0; i < SD_N; i++) if(sees(cell, i) && s->value[i] == d) return 1;
    return 0;
}

int sudoku_wrong(const struct sudoku *s, int cell) {
    return s->value[cell] && s->value[cell] != s->solution[cell];
}

int sudoku_solved(const struct sudoku *s) {
    return !memcmp(s->value, s->solution, SD_N);
}

int sudoku_count_digit(const struct sudoku *s, int d) {
    int i, n = 0;
    for(i = 0; i < SD_N; i++) n += s->value[i] == d;
    return n;
}
