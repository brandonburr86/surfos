/* math_lib: math.h as the toolchain compiles it, and floating point numbers coming back from libsurf, which GCC
   compiled: a double returns in the x87's top register, and a compiler that looked for it elsewhere would agree
   with itself in every other test. HUGE_VAL, INFINITY, NAN, isnan(), isinf() and isfinite() are the compiler's
   own (math.h says __builtin_...); the functions are libsurf's. Only results that are exact, or that the
   standard pins to the nearest double (sqrt), are asked for: the last bit of the others is the library's own. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

static unsigned long long bits(double d) {
    union { double d; unsigned long long u; } v;
    v.d = d;
    return v.u;
}

static const char *kind(double d) {
    return isnan(d) ? "nan" : isinf(d) ? (d > 0 ? "inf" : "-inf") : isfinite(d) ? "finite" : "?";
}

int main(void) {
    double d, whole, part;
    float f;
    long double ld;
    char *end;

    /* the compiler's own */
    d = HUGE_VAL;
    f = INFINITY;
    printf("%s %s %s %s\n", kind(d), kind(-d), kind(f), kind(NAN));
    printf("%016llx %d %d %d\n", bits(HUGE_VAL), HUGE_VAL == INFINITY, NAN != NAN, -INFINITY < 0);
    f = NAN;
    ld = INFINITY;
    printf("%d %d %d %d %d %d\n", isnan(f), isinf(f), isfinite(f), isnan(ld), isinf(ld), isfinite(ld));
    f = 1.5f;
    ld = 1e4000L;
    printf("%d %d %d %d %d %d\n", isnan(f), isinf(f), isfinite(f), isnan(ld), isinf(ld), isfinite(ld));
    d = 0.0;
    printf("%d %d %d %d\n", isnan(d / d), isinf(1.0 / d), isfinite(d), isinf(HUGE_VAL - HUGE_VAL));
    printf("%d %d %d\n", M_PI > 3.14159 && M_PI < 3.1416, M_E > 2.71828 && M_E < 2.71829, M_SQRT2 * M_SQRT2 > 1.99999);

    /* doubles returned by libsurf: text to numbers */
    d = strtod("0.1", NULL);
    printf("%016llx", bits(d));
    d = atof("-2.5e-3");
    printf(" %016llx", bits(d));
    d = strtod("1.7976931348623157e308xyz", &end);
    printf(" %016llx %s", bits(d), end);
    d = strtod("0x1.8p1", NULL);
    printf(" %g %s %s\n", d, kind(strtod("inf", NULL)), kind(strtod("-1e999", NULL)));
    /* used at once in an expression, never stored */
    printf("%g %g %d\n", strtod("1.5", NULL) + atof("2.25"), atof("3") * atof("0.5"), strtod("8", NULL) > atof("7.5"));

    /* and from its math: exact results */
    printf("%g %g %g %g %g %g\n", sqrt(16.0), sqrt(2.25), floor(-1.5), ceil(-1.5), trunc(-1.5), round(-1.5));
    printf("%g %g %g %g %g %g\n", floor(2.5), ceil(2.5), round(2.5), round(0.49999999999999994), fabs(-0.0), fabs(-3.75));
    printf("%g %g %g %g\n", fmod(7.5, 2.0), fmod(-7.5, 2.0), fmod(1e300, 3.0), fmod(5.0, 0.75));
    part = modf(-3.75, &whole);
    printf("%g %g %g %g\n", whole, part, pow(2.0, 10.0), pow(-3.0, 3.0));
    printf("%g %g %g %g %g\n", exp(0.0), log(1.0), sin(0.0), cos(0.0), atan(0.0));
    d = sqrt(2.0);
    printf("%016llx %016llx %016llx\n", bits(d), bits(sqrt(1e300)), bits(sqrt(0.1)));
    /* the result of one call straight into the next, and into an integer */
    printf("%g %d %lld %u\n", sqrt(sqrt(65536.0)), (int)floor(sqrt(1000.0)), (long long)floor(1e15 + 0.5), (unsigned)ceil(3e9));
    printf("%s %s %s\n", kind(sqrt(-1.0)), kind(floor(HUGE_VAL)), kind(fmod(1.0, 0.0)));
    return 0;
}
