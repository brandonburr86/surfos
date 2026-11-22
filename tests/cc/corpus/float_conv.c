/* float_conv: floating point to and from the 64-bit integers, where the machine has no single
   instruction for the unsigned ones: at the top bit, at the largest values, where a number has
   more digits than a double or a float holds and must be rounded once, to the nearest. */
#include <stdio.h>

static unsigned long long dbits(double d) {
    union { double d; unsigned long long u; } v;
    v.d = d;
    return v.u;
}

static unsigned fbits(float f) {
    union { float f; unsigned u; } v;
    v.f = f;
    return v.u;
}

static double u2d(unsigned long long v) { double d = v; return d; }
static double s2d(long long v) { double d = v; return d; }
static float u2f(unsigned long long v) { float f = v; return f; }
static float s2f(long long v) { float f = v; return f; }
static unsigned long long d2u(double d) { return (unsigned long long)d; }
static long long d2s(double d) { return (long long)d; }
static unsigned long long f2u(float f) { return (unsigned long long)f; }
static long long f2s(float f) { return (long long)f; }

int main(void) {
    static const unsigned long long u[] = {
        0ull, 1ull, 0xFFFFFFFFull, 0x100000000ull, 0x1FFFFFFFFFFFFFull, 0x20000000000000ull, 0x20000000000001ull,
        0x20000000000002ull, 0x20000000000003ull, 0x7FFFFFFFFFFFFFFFull, 0x8000000000000000ull, 0x8000000000000001ull,
        0x8000000000000400ull, 0x8000000000000401ull, 0x8000000000000C00ull, 0xFFFFFFFFFFFFF800ull, 0xFFFFFFFFFFFFFBFFull,
        0xFFFFFFFFFFFFFC00ull, 0xFFFFFFFFFFFFFFFFull, 0x0000008000000000ull, 0x000000FFFFFF8000ull, 0x000000FFFFFF8001ull,
        0x8000008000000000ull, 0x8000008000000001ull, 0xFFFFFF7FFFFFFFFFull, 0xFFFFFF8000000000ull, 12345678901234567890ull
    };
    static const double d[] = {
        0.0, 0.5, 0.999, 1.0, 1.5, 4294967295.0, 4294967296.0, 4294967296.5, 9007199254740992.0, 9007199254740993.0,
        9223372036854774784.0, 9223372036854775808.0, 9223372036854777856.0, 1.2345678901234567e19, 18446744073709549568.0
    };
    static const double s[] = {
        -0.5, -0.999, -1.0, -1.5, -4294967296.5, -9007199254740992.0, -9223372036854774784.0, -9223372036854775808.0,
        9223372036854774784.0, 123456789012345.678, -123456789012345.678
    };
    int i;

    for(i = 0; i < (int)(sizeof(u) / sizeof(u[0])); i++)
        printf("%016llx: %016llx %08x  %016llx %08x\n", u[i], dbits(u2d(u[i])), fbits(u2f(u[i])),
               dbits(s2d((long long)u[i])), fbits(s2f((long long)u[i])));
    for(i = 0; i < (int)(sizeof(d) / sizeof(d[0])); i++)
        printf("%016llx: %llu\n", dbits(d[i]), d2u(d[i]));
    for(i = 0; i < (int)(sizeof(s) / sizeof(s[0])); i++)
        printf("%016llx: %lld\n", dbits(s[i]), d2s(s[i]));
    printf("%llu %llu %llu\n", f2u(0.75f), f2u(16777216.0f), f2u(18446742974197923840.0f));
    printf("%lld %lld %lld\n", f2s(-0.75f), f2s(-16777216.0f), f2s(-9223372036854775808.0f));

    /* in an expression, and through printf's own conversions */
    {
        unsigned long long big = 0xC000000000000000ull, back;
        long long neg = -4611686018427387904ll;
        double x = big, y;
        y = x / 2;
        back = (unsigned long long)y;
        printf("%.0f %.0f %llu %d\n", x, s2d(neg), back, back == big / 2);
        x = big + 0.0;
        printf("%.0f %g\n", x, (double)(float)big);
        big = 3000000000ull;
        printf("%.1f %.1f\n", (double)big, (double)(unsigned)big);
    }
    /* long double: the machine's 80 bits, 12 bytes of memory */
    {
        long double a = 1.0L, b = 3.0L, c, m;
        unsigned long long whole = 0xFFFFFFFFFFFFFFFFull, round_trip;
        c = a / b;
        m = whole;                              /* every bit of 64 fits */
        round_trip = (unsigned long long)m;
        printf("%d %d %d\n", (int)sizeof(long double), (int)sizeof(c * 2), round_trip == whole);
        m = 0.5L;
        m = m + 0.25L;
        printf("%Lg %g %d\n", m, (double)c > 0.333 && (double)c < 0.334 ? 1.0 : 0.0, c * b == a);
        m = (long double)(long long)-5;
        printf("%Lg %lld %d\n", m, (long long)(m * 2), (int)(m / 2));
    }
    return 0;
}
