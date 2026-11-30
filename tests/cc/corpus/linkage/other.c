/* linkage's second file: see main.c */
#include <stdarg.h>
#include <string.h>
#include "shared.h"

int shared_count = 10;
const char *const level_names[] = { "low", "mid", "high" };
int table[] = { 2, 3, 5, 7, 11, 13 };
struct vec origin = { -1, -2 };

static int hidden = 222;                /* not main.c's */
static int helper(int v) { return v * 1000; }
static int add(int a, int b) { return a + b; }
static int sub(int a, int b) { return a - b; }

int (*const operations[2])(int, int) = { add, sub };

int table_size(void) { return (int)(sizeof(table) / sizeof(table[0])); }
int bump(void) { return ++shared_count; }
int *counter_address(void) { return &shared_count; }
int private_value(void) { return hidden + helper(1) + shared_zero; }

struct vec vec_add(struct vec a, struct vec b) {
    struct vec r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    return r;
}

struct record make_record(int n) {
    struct record r;
    r.tag = (char)('A' + n);
    r.big = (long long)n << 40;
    r.real = n + 0.25;
    strcpy(r.text, "record");
    return r;
}

long long record_sum(struct record r, int extra) { return r.tag + r.big + (long long)r.real + (long long)strlen(r.text) + extra; }
double halve(double d) { return d / 2; }
long long widen(int v) { return (long long)v * 4000000000ll; }
int call_back(int (*fn)(int), int v) { return fn(v) + twice(1); }

int total(int count, ...) {
    va_list ap;
    int sum = 0;
    va_start(ap, count);
    while(count-- > 0) sum += va_arg(ap, int);
    va_end(ap);
    return sum;
}

const char *name_of(enum level l) { return l >= LOW && l <= HIGH ? level_names[l] : "none"; }
