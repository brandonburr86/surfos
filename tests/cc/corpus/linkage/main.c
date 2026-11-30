/* linkage: one program from two files (main.c and other.c): names with external linkage found
   across them, static ones kept apart though they are spelt the same, an object defined without a
   value, an array whose size only the other file knows, structures, 64-bit numbers and doubles
   crossing as arguments and results, a call back into this file. */
#include <stdio.h>
#include "shared.h"

int shared_zero;                        /* a tentative definition: zero */
int shared_zero;                        /* said twice, still one object */

static int hidden = 111;                /* other.c has a hidden of its own */
static int helper(int v) { return v + 1; }
static int doubled(int v) { return twice(v); }

int main(void) {
    struct vec a = { 1, 2 }, b = { 30, 40 }, c;
    struct record r;
    int i, n;

    printf("%d %d %d\n", shared_count, shared_zero, hidden);
    shared_count += 5;
    shared_zero = 9;
    i = bump();
    n = bump();
    printf("%d %d\n", i, n);
    printf("%d %d\n", shared_count, *counter_address() == shared_count);

    n = table_size();
    for(i = 0; i < n; i++) printf("%d ", table[i]);
    table[0] = 100;
    printf("| %d %d\n", n, table[0]);

    c = vec_add(a, b);
    printf("%d %d %d %d\n", c.x, c.y, origin.x, origin.y);
    c = vec_add(c, origin);
    printf("%d %d\n", c.x, c.y);

    r = make_record(3);
    printf("%c %lld %g %s\n", r.tag, r.big, r.real, r.text);
    printf("%lld %g %lld\n", record_sum(r, 1000), halve(7.0), widen(-5));

    printf("%d %d %d\n", call_back(helper, 41), call_back(doubled, 21), helper(private_value()));
    printf("%d %d %d\n", total(0), total(3, 10, 20, 30), total(1, hidden));
    printf("%s %s %s %s\n", name_of(LOW), name_of(HIGH), level_names[MID], name_of((enum level)7));
    printf("%d %d\n", operations[0](6, 3), operations[1](6, 3));
    return 0;
}
