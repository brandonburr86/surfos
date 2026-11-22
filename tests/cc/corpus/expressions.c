/* expressions: every operator, what binds tighter than what, the assignments that work in place on
   each size of integer, the type an expression has, and sizeof, which looks and does not touch. */
#include <stdio.h>

static int calls;
static int next(void) { return ++calls; }

struct box { int v; int a[3]; struct box *self; };

int main(void) {
    int a = 7, b = 3, c, i, arr[5] = { 10, 20, 30, 40, 50 }, *p;
    unsigned u = 0xF0F0F0F0u;
    char ch;
    signed char sc;
    unsigned char uc;
    short sh;
    unsigned short us;
    long long ll;
    struct box bx, *bp = &bx;

    /* precedence, from the tightest down */
    printf("%d %d %d %d\n", a + b * 2, (a + b) * 2, a - b - 1, a / b * b);
    printf("%d %d %d %d\n", a << 1 + 1, (a << 1) + 1, a + b >> 1, a < b == 0);
    printf("%d %d %d %d\n", a & 3 == 3, (a & 3) == 3, a | 8 & 1, a ^ b | 1);
    printf("%d %d %d %d\n", a > b && b > 0 || 0, 0 && 1 || 1, 1 || 0 && 0, !a == 0);
    printf("%d %d %d %d\n", -a * b, - -a, ~a + 1, !a + !!a);
    printf("%d %d %d\n", a ? b : 0 ? 1 : 2, 0 ? b : 0 ? 1 : 2, (a > b ? a : b) + 1);
    c = a = b + 1;
    printf("%d %d %d\n", a, c, a == c);
    a = 7;
    c = a += b -= 1;                            /* assignments group from the right */
    printf("%d %d %d\n", a, b, c);
    a = 7;
    b = 3;
    printf("%d %d %d %d\n", a % b, -a % b, a % -b, a * b % 5);
    c = a+++b;                                  /* a++ + b */
    printf("%d %d", c, a);
    c = a---b;                                  /* a-- - b */
    printf(" %d %d", c, a);
    c = -a - --b;
    printf(" %d %d\n", c, b);

    /* every assignment that works in place */
    c = 100;
    c += 5; c -= 3; c *= 2; c /= 3; c %= 50; c <<= 3; c >>= 1; c &= 0x3C; c |= 0x41; c ^= 0xFF;
    printf("%d\n", c);
    u += 0x10101010u; u >>= 4; u <<= 8; u ^= 0xFFu; u /= 3; u %= 1000000007u;
    printf("%u\n", u);
    /* on the small types: worked out as int, then cut to size */
    ch = 100; ch += 100; sc = -100; sc -= 100; uc = 200; uc += 100; sh = 30000; sh += 30000; us = 60000; us += 10000;
    printf("%d %d %d %d %d\n", ch, sc, uc, sh, us);
    uc = 0x81; uc <<= 1; sc = -128; sc >>= 1; us = 0xFFFF; us *= 3; ch = 7; ch *= 100; sh = 255; sh /= 2;
    printf("%d %d %d %d %d\n", uc, sc, us, ch, sh);
    uc = 250; uc++; uc++; uc++; uc++; uc++; uc++; sc = 126; ++sc; ++sc; sh = -32768; sh--; us = 0; --us;
    printf("%d %d %d %d\n", uc, sc, sh, us);
    ll = 1; ll <<= 40; ll += 0xFFFFFFFFu; ll *= -3; ll >>= 4; ll ^= 0x5555555555ll; ll |= 1; ll &= ~0xF0ll; ll -= 1ll << 50;
    printf("%lld\n", ll);
    ll = 5; ll *= 0.5; i = 9; i *= 1.5; i += 0.7; uc = 10; uc *= 25.5;
    printf("%lld %d %d\n", ll, i, uc);

    /* increments of every kind of place */
    p = arr;
    bx.v = 5; bx.a[0] = 1; bx.a[1] = 2; bx.a[2] = 3; bx.self = &bx;
    i = 1;
    arr[i]++; ++arr[i + 1]; (*p)--; p[4] += p[3]; bp->v++; ++bp->self->v; bp->a[i]--; bp->self->self->a[2] *= 7; (*bp).a[0] <<= 4;
    printf("%d %d %d %d %d | %d %d %d %d\n", arr[0], arr[1], arr[2], arr[3], arr[4], bx.v, bx.a[0], bx.a[1], bx.a[2]);
    c = arr[i++];
    c += arr[i--] * 2;
    printf("%d %d\n", c, i);

    /* a function is called once for each time it is written, left to right where the language says so */
    calls = 0;
    c = (next(), next(), next());
    c += next() && next();
    c += next() ? next() : next();
    printf("%d %d\n", c, calls);

    /* the type of an expression */
    printf("%d %d %d %d %d %d\n", (int)sizeof(ch + ch), (int)sizeof(sh * 2), (int)sizeof(a + ll), (int)sizeof(a + 1.0f),
           (int)sizeof(1 ? a : 1.0), (int)sizeof('a' + 0ll));
    printf("%d %d %d %d\n", (int)sizeof(a < b), (int)sizeof(!ll), (int)sizeof(ch = 1), (int)sizeof(p + 1));
    printf("%d %d %d\n", -1 < 0u, -1 < 0ll, (1 ? -1 : 0u) > 0);
    printf("%d %d %d\n", 1 ? 2 : 3.0 > 0, (int)(1 ? 2 : 3.9), (char)300 + (unsigned char)300);

    /* sizeof does not run what it is given */
    i = 5;
    c = (int)sizeof(i++) + (int)sizeof(next()) + (int)sizeof(arr[i = 0]);
    printf("%d %d %d %d %d %d\n", c, i, calls, (int)sizeof arr, (int)sizeof(arr) / (int)sizeof(arr[0]), (int)sizeof(struct box));

    /* casts */
    printf("%d %d %d %u %d\n", (char)0x1234, (short)0x12345678, (int)3.99, (unsigned)-1, (int)(char)(unsigned char)200);
    printf("%d %g %g %d\n", (int)-3.99, (double)7 / 2, (double)(7 / 2), (int)(unsigned char)-1);
    (void)next();
    printf("%d\n", calls);
    return 0;
}
