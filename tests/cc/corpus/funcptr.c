/* funcptr: pointers to functions: in variables, tables and structures, as arguments and results,
   called with and without the star, compared, handed to libsurf's qsort() and bsearch() (GCC's
   code calling back into this compiler's). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int (*binary)(int, int);
typedef double (*real_fn)(double);

struct shape {
    const char *name;
    int (*area)(const struct shape *);
    int w, h;
};

static int add(int a, int b) { return a + b; }
static int sub(int a, int b) { return a - b; }
static int mul(int a, int b) { return a * b; }
static double half(double d) { return d / 2; }
static double twice(double d) { return d * 2; }
static long long wide(long long a, int b) { return a * b; }
static void bump(int *p) { (*p)++; }

static int rect_area(const struct shape *s) { return s->w * s->h; }
static int tri_area(const struct shape *s) { return s->w * s->h / 2; }

static binary pick(char op) {
    switch(op) {
    case '+': return add;
    case '-': return sub;
    case '*': return &mul;
    }
    return 0;
}

static int apply(binary f, int a, int b) { return f(a, b); }
static int fold(binary f, const int *v, int n, int start) {
    int i;
    for(i = 0; i < n; i++) start = (*f)(start, v[i]);
    return start;
}

/* a function that returns a pointer to a function that takes one, written without the typedef */
static int (*choose(int (*first)(int, int), int (*second)(int, int), int which))(int, int) {
    return which ? second : first;
}

static real_fn compose_table[] = { half, twice, half };

static int by_number(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static int by_name(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static int by_area_down(const void *a, const void *b) {
    const struct shape *x = a, *y = b;
    return y->area(y) - x->area(x);
}

static int calls;
static int counting(int a, int b) { calls++; return a > b ? a : b; }

/* a function called through a pointer that calls itself through one; the pointer's type says nothing of the
   arguments, as C89 allowed */
typedef int (*any_fn)();
static int depth(any_fn self, int n) { return n ? 1 + self(self, n - 1) : 0; }

int main(void) {
    binary f = add, g;
    int (*h)(int, int) = &sub;
    int v[] = { 5, 3, 9, 1, 7, 2, 8 };
    const char *words[] = { "pear", "apple", "fig", "plum", "cherry" };
    struct shape shapes[] = { { "rect", rect_area, 3, 4 }, { "tri", tri_area, 10, 4 }, { "square", rect_area, 5, 5 } };
    binary table[3];
    void (*bumper)(int *) = bump;
    long long (*w)(long long, int) = wide;
    int i, n = 0, key, *found;
    double d = 10.0;

    printf("%d %d %d %d\n", f(2, 3), (*f)(2, 3), (**f)(2, 3), (&add)(2, 3));
    printf("%d %d %d\n", h(10, 4), apply(mul, 6, 7), apply(pick('-'), 6, 7));
    printf("%d %d %d\n", pick('+')(1, 2), pick('*') == mul, pick('?') == 0);
    g = pick('+');
    printf("%d %d %d\n", g == f, g != h, f != 0);
    printf("%d %d\n", fold(add, v, 7, 0), fold(counting, v, 7, -1));
    printf("%d %d\n", choose(add, mul, 0)(6, 7), choose(add, mul, 1)(6, 7));
    table[0] = add;
    table[1] = sub;
    table[2] = mul;
    for(i = 0; i < 3; i++) n = table[i](n + 10, 3);
    printf("%d\n", n);
    for(i = 0; i < 3; i++) d = compose_table[i](d);
    printf("%g\n", d);
    bumper(&n);
    (*bumper)(&n);
    printf("%d %lld\n", n, w(3000000000ll, -2));

    qsort(v, 7, sizeof(v[0]), by_number);
    for(i = 0; i < 7; i++) printf("%d ", v[i]);
    qsort(words, 5, sizeof(words[0]), by_name);
    for(i = 0; i < 5; i++) printf("%s ", words[i]);
    qsort(shapes, 3, sizeof(shapes[0]), by_area_down);
    for(i = 0; i < 3; i++) printf("%s=%d ", shapes[i].name, shapes[i].area(&shapes[i]));
    printf("\n");
    key = 7;
    found = bsearch(&key, v, 7, sizeof(v[0]), by_number);
    key = 4;
    printf("%d %d\n", found ? (int)(found - v) : -1, bsearch(&key, v, 7, sizeof(v[0]), by_number) == 0);
    printf("%d %d\n", calls, depth(depth, 25));
    return 0;
}
