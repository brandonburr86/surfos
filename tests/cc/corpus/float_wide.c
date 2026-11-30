/* float_wide: how floating point is evaluated, which the toolchain fixes as C99's FLT_EVAL_METHOD 2: every
   operation is done in the x87's 80 bits, whatever its operands' types; a value that must wait (across a call,
   or because eight are already waiting) waits in 80 bits; and a value is rounded to its own type at exactly
   four places: an assignment, a cast, an argument, a return. GCC does the same under -std=c99
   -fexcess-precision=standard, which is how this test's expected output is made. Constants are part of it.

   The numbers are chosen so that a result is one thing when the value in between was kept in 80 bits and
   another when it was rounded on the way: 1e308 * 10 is a number an 80-bit register holds and a double does
   not, and 2^53 + 1 likewise. */
#include <stdio.h>
#include <float.h>

static double ten(void) { return 10.0; }
static double pass(double x) { return x; }                          /* its argument is a double: rounded as it is passed */
static double times(double x, double y) { return x * y; }           /* its result is a double: rounded as it is returned */
static float ftimes(float x, float y) { return x * y; }
static long double wide_times(long double x, long double y) { return x * y; }

/* nothing rounds in between: one expression */
static double scale(double x, double up, double down) { return x * up / down; }
static double sum3(double a, double b, double c) { return a + b + c; }
static float fscale(float x, float up, float down) { return x * up / down; }

/* each of the four places that round */
static double by_assignment(double x, double up, double down) { double t = x * up; return t / down; }
static double by_cast(double x, double up, double down) { return (double)(x * up) / down; }
static double by_argument(double x, double up, double down) { return pass(x * up) / down; }
static double by_return(double x, double up, double down) { return times(x, up) / down; }
static double sum3_by_assignment(double a, double b, double c) { double t = a + b; return t + c; }
static double sum3_by_cast(double a, double b, double c) { return (double)(a + b) + c; }
static float fscale_by_cast(float x, float up, float down) { return (float)(x * up) / down; }
static float fscale_by_return(float x, float up, float down) { return ftimes(x, up) / down; }

/* a value that waits while a function is called: it must come back as it was, 80 bits of it */
static double across_call(double x, double up) { return x * up / ten(); }
static double across_two(double x, double up) { return x * up / (ten() * pass(1.0)); }
static double across_wide(double x, double up) { return (double)(x * up / wide_times(2.0L, 5.0L)); }

/* More values waiting than the x87 has registers. Read from the left, each x * 10 waits for everything to its
   right: thirteen of them, and the machine holds eight. Each is too large for a double, and each difference is
   again: 1e309 - 9.5e308 is 5e307, 1e309 - 5e307 is 9.5e308, and so on down to a result a double holds. */
static double deep(double x) {
    return x * 10 - (x * 10 - (x * 10 - (x * 10 - (x * 10 - (x * 10 - (x * 10 - (x * 10 - (x * 10 - (x * 10 -
           (x * 10 - (x * 10 - (x * 10 - x * 9.5))))))))))));
}

/* the same with a call in the middle of the waiting ones */
static double deep_call(double x) {
    return x * 10 - (x * 10 - (x * 10 - (x * 10 - (x * 10 - (x * 10 - (x * 10 - (x * 10 - (x * 10 - (x * 10 -
           (x * 10 - (x * 10 - (x * ten() - x * 9.5))))))))))));
}

int main(void) {
    volatile double big = 1e308, edge = 9007199254740992.0, one = 1.0, up = 10.0;
    volatile float fbig = 3e38f;
    double r;
    float f;

    printf("FLT_EVAL_METHOD %d\n", (int)FLT_EVAL_METHOD);

    /* kept in 80 bits: the product comes back down */
    printf("one expression: %g %g\n", scale(big, up, up), (double)fscale(fbig, 10.0f, 10.0f));
    r = big * up / up;
    printf("in main: %g\n", r);
    /* rounded to a double on the way: the product is already infinite */
    printf("assignment: %g\n", by_assignment(big, up, up));
    printf("cast: %g %g\n", by_cast(big, up, up), (double)fscale_by_cast(fbig, 10.0f, 10.0f));
    printf("argument: %g\n", by_argument(big, up, up));
    printf("return: %g %g\n", by_return(big, up, up), (double)fscale_by_return(fbig, 10.0f, 10.0f));

    /* 2^53 + 1 + 1: the first 1 is lost in a double, not in 80 bits */
    printf("sums: %.0f %.0f %.0f\n", sum3(edge, one, one), sum3_by_assignment(edge, one, one), sum3_by_cast(edge, one, one));

    /* a comparison is made in 80 bits too: the sum is more than the double it becomes */
    r = edge + one;
    printf("compare: %d %d %d\n", edge + one > r, (double)(edge + one) == r, edge + one == edge);

    printf("across a call: %g %g %g\n", across_call(big, up), across_two(big, up), across_wide(big, up));
    printf("thirteen deep: %g %g\n", deep(big), deep_call(big));

    /* A constant is evaluated in 80 bits too (the standard's words for method 2 are "operations and constants"):
       0.1 in an expression is nearer a tenth than a double can be, and nearer than the double it becomes when it
       is assigned. So 0.1f and 0.1 are one number there, and a double that was given 0.1 is not equal to it. */
    r = 0.1;
    f = 0.1f;
    printf("constants: %d %d %d %d %d %d\n", 0.1f == 0.1, r == 0.1, r == (double)0.1, f == 0.1f, f == (float)0.1f, 0.5f == 0.5);

    /* a float's operations are done in 80 bits as well, and a float variable holds a float */
    f = fbig * 10.0f;
    printf("float: %g %g %d\n", (double)f, (double)(fbig * 10.0f / 10.0f), fbig * 10.0f > FLT_MAX);
    /* long double is what the register is: nothing to lose */
    printf("long double: %d\n", wide_times(big, up) / up == big);
    return 0;
}
