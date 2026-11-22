/* float_arith: float and double: the four operations, comparisons, infinities and NaN, the sign
   of zero, the conversions between the two and to and from int. Each result is kept in a
   variable before it is used again, so that it is rounded to its type as the standard has it,
   whatever the registers hold in between. */
#include <stdio.h>

static double dadd(double a, double b) { double r = a + b; return r; }
static double dsub(double a, double b) { double r = a - b; return r; }
static double dmul(double a, double b) { double r = a * b; return r; }
static double ddiv(double a, double b) { double r = a / b; return r; }
static float fadd(float a, float b) { float r = a + b; return r; }
static float fmul(float a, float b) { float r = a * b; return r; }
static float fdiv(float a, float b) { float r = a / b; return r; }

static int relations(double a, double b) {
    return (a < b) + 2 * (a <= b) + 4 * (a == b) + 8 * (a != b) + 16 * (a > b) + 32 * (a >= b);
}

/* the bits, without counting on how printf rounds */
static void show(const char *what, double d) {
    union { double d; unsigned long long u; } v;
    v.d = d;
    printf("%-12s %016llx\n", what, v.u);
}

static void showf(const char *what, float f) {
    union { float f; unsigned u; } v;
    v.f = f;
    printf("%-12s %08x\n", what, v.u);
}

int main(void) {
    static const double v[] = { 0.0, 1.0, -1.0, 0.5, 0.1, 3.0, 1e10, 1e-10, 1.5e300, -2.5e-300, 123456789.0, 0.3 };
    double zero = 0.0, one = 1.0, inf, nan, minus_zero, d, t;
    float f, g;
    int i, j, n;
    unsigned long long sum = 0;

    for(i = 0; i < (int)(sizeof(v) / sizeof(v[0])); i++)
        for(j = 0; j < (int)(sizeof(v) / sizeof(v[0])); j++) {
            union { double d; unsigned long long u; } r;
            r.d = dadd(v[i], v[j]);
            sum = (sum << 3 | sum >> 61) ^ r.u;
            r.d = dsub(v[i], v[j]);
            sum = (sum << 3 | sum >> 61) ^ r.u;
            r.d = dmul(v[i], v[j]);
            sum = (sum << 3 | sum >> 61) ^ r.u;
            if(v[j] != 0.0) {
                r.d = ddiv(v[i], v[j]);
                sum = (sum << 3 | sum >> 61) ^ r.u;
            }
            sum = (sum << 3 | sum >> 61) ^ (unsigned)relations(v[i], v[j]);
        }
    printf("pairs: %016llx\n", sum);

    show("0.1 + 0.2", dadd(0.1, 0.2));
    show("1 / 3", ddiv(1.0, 3.0));
    show("2 / 3", ddiv(2.0, 3.0));
    show("0.1 * 3", dmul(0.1, 3.0));
    show("1e308 * 10", dmul(1e308, 10.0));
    show("1e-308 / 1e10", ddiv(1e-308, 1e10));
    showf("0.1f + 0.2f", fadd(0.1f, 0.2f));
    showf("1f / 3f", fdiv(1.0f, 3.0f));
    showf("16777216f+1", fadd(16777216.0f, 1.0f));
    showf("1e38f * 10f", fmul(1e38f, 10.0f));

    /* infinities, NaN, the two zeros */
    inf = ddiv(one, zero);
    minus_zero = dmul(zero, -1.0);
    nan = dsub(inf, inf);
    show("inf", inf);
    show("-inf", ddiv(-1.0, zero));
    show("-0.0", minus_zero);
    show("1 / -0.0", ddiv(one, minus_zero));
    printf("nan: %d %d %d %d %d %d\n", nan == nan, nan != nan, nan < one, nan > one, nan <= nan, !(nan >= one));
    printf("inf: %d %d %d\n", inf > 1e308, -inf < -1e308, inf == dadd(inf, one));
    printf("zeros: %d %d %d\n", zero == minus_zero, zero < minus_zero, relations(zero, minus_zero));

    /* a truth value: any number but zero, NaN too */
    printf("truth: %d %d %d %d %d\n", zero ? 1 : 0, minus_zero ? 1 : 0, 1e-300 ? 1 : 0, nan ? 1 : 0, !one);
    printf("truth: %d %d\n", zero || 0.5, one && zero);

    /* to int: toward zero */
    {
        static const double c[] = { 0.0, 0.5, 0.99, 1.0, 1.5, 2.5, -0.5, -0.99, -1.5, -2.5, 1e9, -1e9, 32767.75, -32768.25, 65535.75 };
        for(i = 0; i < (int)(sizeof(c) / sizeof(c[0])); i++) {
            n = (int)c[i];
            f = (float)c[i];
            printf("%d %d ", n, (int)f);
        }
        printf("\n");
        d = 2147483647.0;
        t = -2147483648.0;
        printf("%d %d %d %d\n", (int)d, (int)t, (short)-32768.9, (short)32767.9);
        printf("%u %u %u\n", (unsigned)3e9, (unsigned)4294967295.0, (unsigned)0.9);
        printf("%d %d %d\n", (char)65.9, (unsigned char)200.5, (signed char)-100.9);
    }
    /* from int */
    n = -7;
    d = n;
    f = n;
    printf("%g %g %g %g\n", d, (double)f, (double)2147483647, (double)(-2147483647 - 1));
    d = 4294967295u;
    f = 16777217;
    showf("16777217", f);
    printf("%.1f %.1f\n", d, (double)(unsigned char)255);

    /* float and double */
    f = 0.1f;
    d = f;
    show("(double)0.1f", d);
    d = 0.1;
    f = (float)d;
    showf("(float)0.1", f);
    f = (float)1e-46;
    showf("(float)1e-46", f);
    g = 3.0f;
    f = g / 2;
    d = g / 2;
    printf("%g %g %d\n", (double)f, d, (int)sizeof(g * 2.0) + 10 * (int)sizeof(g * 2) + 100 * (int)sizeof(g * 2.0f));

    /* the assignments that work on a number in place */
    d = 10.0;
    d += 2.5;
    d -= 0.5;
    d *= 4.0;
    d /= 3.0;
    printf("%g", d);
    d++;
    ++d;
    d--;
    t = -d;
    printf(" %g %g\n", d, t);
    f = 1.5f;
    f *= 2;
    f += 1;
    n = 7;
    n *= 1.5;
    printf("%g %d\n", (double)f, n);
    n = 10;
    n /= 4.0;
    n += 0.9;
    printf("%d\n", n);

    /* how printf shows them */
    printf("%f %e %g\n", 3.14159, 3.14159, 3.14159);
    printf("%.2f %.10f %8.3f|%-8.3f|%+.1f\n", 2.675, 0.1, 3.14159, 3.14159, 2.0);
    printf("%g %g %g %g %g\n", 100000.0, 1000000.0, 0.0001, 0.00001, 1e100);
    printf("%.17g %.17g\n", 0.1, 1.0 / 3.0);
    printf("%.0f %.0f %.0f %.0f\n", 0.5, 1.5, 2.5, 1e15);
    return 0;
}
