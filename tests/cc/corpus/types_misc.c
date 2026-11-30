/* types_misc: declarations: typedef, enum, union, the qualifiers, types not yet complete,
   declarators read from the inside out, a structure that points at itself, old-style
   function definitions. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef int number;
typedef number pair[2];
typedef struct point { number x, y; } point;
typedef point *point_ref;
typedef int (*compare)(const void *, const void *);
typedef char line[16];
typedef unsigned long long u64;
typedef void action(int);                       /* a function type, not a pointer */

enum state { IDLE, RUNNING = 5, DONE, FAILED = -1, LAST = DONE + 10 };
enum { ANON_A = 'a', ANON_Z = 'z' };

struct list;                                    /* not complete yet: pointers to it are fine */
static int count(const struct list *l);
struct list { int v; struct list *next; };
static int count(const struct list *l) { int n = 0; for(; l; l = l->next) n++; return n; }

struct tree { int v; struct tree *kid[2]; };
union number_bits { float f; unsigned u; unsigned char b[4]; };
union wide_bits { double d; u64 u; struct { unsigned lo, hi; } half; };
struct tagged { enum { T_INT, T_TEXT } kind; union { int i; const char *text; } as; };

static const int limit = 10;
static const char *const days[] = { "mon", "tue", "wed" };
static volatile int changing = 3;
extern int defined_below;
static int total;

static void add(int v) { total += v; }
static action *chosen = add;

/* the old way to say what the arguments are (C89): each call converts as for a variable list */
static int old_style(a, b, c)
    int a;
    char *b;
    double c;
{
    return a + (int)strlen(b) + (int)c;
}
static int old_none() { return 99; }

/* declarators inside out */
static int two_d[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } };
static int (*row_of(int r))[3] { return &two_d[r]; }            /* returns a pointer to an array of 3 ints */
static int *pointers[3];                                        /* an array of 3 pointers */
static int (*array_ptr)[3] = &two_d[1];                         /* a pointer to an array of 3 */
static int (*fn_table[2])();                                    /* an array of pointers to functions */
static const char *const (*namer(void))[3] { return &days; }

static int tree_sum(const struct tree *t) { return t ? t->v + tree_sum(t->kid[0]) + tree_sum(t->kid[1]) : 0; }
static int by_x(const void *a, const void *b) { return ((const point *)a)->x - ((const point *)b)->x; }

int main(void) {
    number n = 5;
    pair pr = { 1, 2 };
    point pt = { 3, 4 }, pts[3] = { { 9, 1 }, { 2, 2 }, { 5, 3 } };
    point_ref ref = &pt;
    compare cmp = by_x;
    line text = "typedef'd";
    enum state st = RUNNING;
    struct list c = { 3, 0 }, b = { 2, &c }, a = { 1, &b };
    struct tree leaves[2] = { { 10, { 0, 0 } }, { 20, { 0, 0 } } }, root = { 1, { &leaves[0], &leaves[1] } };
    union number_bits nb;
    union wide_bits wb;
    struct tagged tg[2] = { { T_INT, { 42 } }, { T_TEXT, { .text = "words" } } };
    const int local_const = n * 2;
    const point *cp = &pt;
    point *const fixed = &pt;
    int i;

    printf("%d %d %d %d %d %s %d\n", n, pr[1], pt.y, ref->x, (int)sizeof(pair), text, (int)sizeof(line));
    qsort(pts, 3, sizeof(point), cmp);
    printf("%d %d %d\n", pts[0].x, pts[1].x, pts[2].x);

    printf("%d %d %d %d %d %d %d\n", IDLE, RUNNING, DONE, FAILED, LAST, ANON_A, ANON_Z - ANON_A);
    st++;
    printf("%d %d %d %d\n", st, st == DONE, st > FAILED, (int)sizeof(st));
    st = (enum state)(st + 100);
    i = st;
    printf("%d %s\n", i, days[IDLE + 2]);

    printf("%d %d\n", count(&a), tree_sum(&root));

    nb.f = 1.0f;
    printf("%08x %d %d", nb.u, nb.b[3], nb.b[0]);
    nb.u = 0xC0000000u;
    printf(" %g\n", (double)nb.f);
    wb.d = -2.0;
    printf("%08x %08x %d\n", wb.half.hi, wb.half.lo, (int)sizeof(wb));
    wb.u = 0x3FF8000000000000ull;
    printf("%g\n", wb.d);
    for(i = 0; i < 2; i++) {
        if(tg[i].kind == T_INT) printf("int %d ", tg[i].as.i);
        else printf("text %s ", tg[i].as.text);
    }
    printf("%d\n", (int)sizeof(struct tagged));

    printf("%d %d %s %d %d %d\n", limit, local_const, days[1], changing, cp->x, fixed->y);
    changing = changing + 1;
    fixed->y = 40;
    cp = &pts[0];
    printf("%d %d %d %d\n", changing, pt.y, cp->x, defined_below);

    chosen(5);
    (*chosen)(6);
    add(7);
    printf("%d\n", total);

    fn_table[0] = old_style;
    fn_table[1] = old_none;
    printf("%d %d %d\n", old_style(1, "four", 2.9), fn_table[0](10, "", 0.5), fn_table[1]());
    pointers[0] = &two_d[0][0];
    pointers[2] = &two_d[1][2];
    printf("%d %d %d %d %d %s\n", (*row_of(1))[0], row_of(0)[1][2], *pointers[2], (*array_ptr)[1], (int)sizeof(*array_ptr),
           (*namer())[2]);
    {
        /* names in a block hide the ones outside, tags too */
        typedef char number;
        struct point { char only; };
        number small = 'x';
        printf("%d %d %c\n", (int)sizeof(number), (int)sizeof(struct point), small);
    }
    printf("%d %d\n", (int)sizeof(number), (int)sizeof(struct point));
    return 0;
}

int defined_below = 1234;
