/* float_wide: an expression's in-between results are held as the x87 holds them, in 80 bits (C99's
   FLT_EVAL_METHOD 2, which is what GCC does for this machine), and a value is rounded to its type
   when it is assigned. So what would overflow or lose its last bits as a double on the way comes
   out right, and an assignment in between changes the answer. */
#include <stdio.h>

static double scale(double x, double up, double down) { return x * up / down; }
static double scale_kept(double x, double up, double down) { double t = x * up; return t / down; }
static double sum3(double a, double b, double c) { return a + b + c; }
static double sum3_kept(double a, double b, double c) { double t = a + b; return t + c; }
static float fscale(float x, float up, float down) { return x * up / down; }

int main(void) {
    double big = 1e308, r1, r2;
    float f;

    r1 = scale(big, 10.0, 10.0);
    r2 = scale_kept(big, 10.0, 10.0);
    printf("%g %g\n", r1, r2);
    /* 2^53 + 1 + 1: the first 1 is lost in a double, not in 80 bits */
    r1 = sum3(9007199254740992.0, 1.0, 1.0);
    r2 = sum3_kept(9007199254740992.0, 1.0, 1.0);
    printf("%.0f %.0f\n", r1, r2);
    f = fscale(3e38f, 10.0f, 10.0f);
    printf("%g\n", (double)f);
    return 0;
}
