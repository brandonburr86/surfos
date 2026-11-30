/*
SurfOS host test: the compiler's run-time library (user/cc/rt/, libcc.a)
----------------------
File: test_libcc.c  Date: 11/22/26
----------------------
The six division functions against the host's own 64-bit division: at the edges (every power of
two with its neighbours, the 32-bit boundary, the largest and smallest numbers, each against each)
and on a grid (every pair of bit lengths from 1 to 64, numbers drawn for each). Every answer is
also held to what a division is: q * d + r == n with r under d.

The functions are compiled under other names (the Makefile's -D__udivdi3=cc_udivdi3 and the
rest): on a 32-bit host the compiler's / is itself a call to __udivdi3, and it must reach the
host's library, not the code under test. By hand, on the Mac:

    cc -std=c99 -Wall -Wextra -fsanitize=address,undefined -Iuser/cc/rt -D__udivmoddi4=cc_udivmoddi4 \
        -D__divmoddi4=cc_divmoddi4 -D__udivdi3=cc_udivdi3 -D__umoddi3=cc_umoddi3 -D__divdi3=cc_divdi3 \
        -D__moddi3=cc_moddi3 tests/host/test_libcc.c user/cc/rt/[a-z]*.c -o test_libcc

Not tested here: a division by zero (the machine's divide error, which the host may not have), and
that GCC's objects and the linker find these names on the i486, which tests/cc/ does.
*/

#include <stdio.h>
#include <limits.h>
#include "libcc.h"

typedef unsigned long long u64;
typedef long long s64;

static long checks, failures;

#define CHECK(x) do { checks++; if(!(x)) { failures++; if(failures <= 20) printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); } } while(0)

static void fail_pair(const char *what, u64 n, u64 d) {
    if(failures <= 20) printf("     %s: n = 0x%llX, d = 0x%llX\n", what, n, d);
}

/* one pair, as unsigned numbers and as signed ones */
static void pair(u64 n, u64 d) {
    u64 q, r, r2;
    s64 sn = (s64)n, sd = (s64)d, sq, sr, sr2;
    long before = failures;

    if(d == 0) return;

    q = __udivmoddi4(n, d, &r);
    CHECK(q == n / d);
    CHECK(r == n % d);
    CHECK(r < d && q * d + r == n);
    CHECK(__udivmoddi4(n, d, 0) == q);
    CHECK(__udivdi3(n, d) == q);
    CHECK(__umoddi3(n, d) == r);
    r2 = n;                                                 /* the remainder may be asked for in the dividend's place */
    CHECK(__udivmoddi4(r2, d, &r2) == q && r2 == r);
    if(failures != before) fail_pair("unsigned", n, d);

    before = failures;
    if(sn == LLONG_MIN && sd == -1) {                       /* no long long holds the quotient: libcc.h says what it is */
        CHECK(__divdi3(sn, sd) == LLONG_MIN);
        CHECK(__moddi3(sn, sd) == 0);
        sr = 1;
        CHECK(__divmoddi4(sn, sd, &sr) == LLONG_MIN && sr == 0);
    }
    else {
        sq = __divmoddi4(sn, sd, &sr);
        CHECK(sq == sn / sd);
        CHECK(sr == sn % sd);
        CHECK(__divmoddi4(sn, sd, 0) == sq);
        CHECK(__divdi3(sn, sd) == sq);
        CHECK(__moddi3(sn, sd) == sr);
        CHECK((u64)sq * (u64)sd + (u64)sr == (u64)sn);     /* in unsigned arithmetic, which wraps as the bits do */
        CHECK(sr == 0 || (sr < 0) == (sn < 0));             /* the remainder has the dividend's sign */
        sr2 = sn;
        CHECK(__divmoddi4(sr2, sd, &sr2) == sq && sr2 == sr);
    }
    if(failures != before) fail_pair("signed", n, d);
}

/* the edges: each against each */
static void test_edges(void) {
    static u64 v[400];
    int n = 0, i, j;
    static const u64 more[] = {
        0, 3, 5, 7, 10, 100, 1000, 10000, 1000000007ull, 0xFFFFFFFFull, 0xFFFFFFFEull, 0x100000000ull,
        0x100000001ull, 0xFFFFFFFF00000000ull, 0xFFFFFFFF00000001ull, 0x00000001FFFFFFFFull, 0xFFFFFFFFFFFFFFFFull,
        0xFFFFFFFFFFFFFFFEull, 0x7FFFFFFFFFFFFFFFull, 0x8000000000000000ull, 0x8000000000000001ull,
        0x7FFFFFFF80000000ull, 0x0000000080000000ull, 0xFFFFFFFF80000000ull, 0xFFFFFFFF7FFFFFFFull,
        0x123456789ABCDEF0ull, 0xFEDCBA9876543210ull, 0x00000000DEADBEEFull, 0xDEADBEEF00000000ull,
        10000000000000000000ull, 9999999999999999999ull, 0xAAAAAAAAAAAAAAAAull, 0x5555555555555555ull
    };

    for(i = 0; i < 64; i++) {
        u64 p = (u64)1 << i;
        v[n++] = p - 1;
        v[n++] = p;
        v[n++] = p + 1;
        v[n++] = 0 - p;                                     /* the negative powers and their neighbours */
        v[n++] = 0 - p - 1;
    }
    for(i = 0; i < (int)(sizeof(more) / sizeof(more[0])); i++) v[n++] = more[i];
    for(i = 0; i < n; i++)
        for(j = 0; j < n; j++) pair(v[i], v[j]);
}

/* numbers that are the same wherever this runs: a 64-bit generator of xorshift's kind */
static u64 seed = 0x9E3779B97F4A7C15ull;

static u64 draw(void) {
    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;
    return seed;
}

/* a number of exactly bits bits: the top one set, the rest drawn */
static u64 of_length(int bits) {
    u64 v = draw();

    if(bits < 64) v &= ((u64)1 << bits) - 1;
    return v | ((u64)1 << (bits - 1));
}

/* the grid: every length of dividend against every length of divisor, both signs of each */
static void test_grid(void) {
    int nb, db, k;

    for(nb = 1; nb <= 64; nb++)
        for(db = 1; db <= 64; db++)
            for(k = 0; k < 12; k++) {
                u64 n = of_length(nb), d = of_length(db);
                pair(n, d);
                pair(0 - n, d);
                pair(n, 0 - d);
                pair(0 - n, 0 - d);
            }
    /* divisors close to the dividend, where the quotient is 0, 1 or 2 and a step too many shows */
    for(k = 0; k < 20000; k++) {
        u64 n = draw(), d = n - (draw() & 3) + 1;
        pair(n, d);
        pair(n, n / 2 + (draw() & 1));
    }
    /* quotients of every length from a 32-bit divisor: the path that divides the upper half first */
    for(k = 0; k < 20000; k++) pair(draw(), draw() >> 32);
}

int main(void) {
    test_edges();
    test_grid();
    printf("test_libcc: %ld checks, %ld failures\n", checks, failures);
    return failures ? 1 : 0;
}
