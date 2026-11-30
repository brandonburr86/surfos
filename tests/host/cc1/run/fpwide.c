/* cc1 oracle: floating evaluation is C99's FLT_EVAL_METHOD 2. Operations are done in the x87's 80 bits; a value
   is rounded to its type exactly at an assignment, a cast, an argument and a return; an operand that waits
   across a call, or because the eight registers are full, waits in 80 bits; constants and what is folded at
   compile time are worked out the same way. GCC's -std=c99 (-fexcess-precision=standard) is the reference. */
int printf(const char *fmt, ...);

static double zero(void) { return 0; }
static double idd(double x) { return x; }
static float idf(float x) { return x; }
static double sum(double x, double y) { return x + y; }
static float fsum(float x, float y) { return x + y; }
static long double lsum(double x, double y) { return x + y; }
static double pass(double x) { return x; }
static double chain(double x, double y) { return pass(x + y); }
static void show(const char *what, long double v) { printf("%s %.21Lg\n", what, v); }

static double sd = 1.0 / 3, sd2 = 0.1 * 3, sd3 = 1e16 + 1;
static float sf = 0.1, sf2 = 16777216.0f + 1.0f;
static long double sl = 1.0 / 3, sl2 = 0.1;

int main(void) {
    volatile double big = 9007199254740992.0, one = 1, third = 3, tiny = 0.1, c1 = 0.5, c2 = 0.25;
    volatile float fbig = 16777216.0f, fone = 1;
    volatile long long ll = 9007199254740993LL;
    volatile int i = 16777217;
    double d;
    float f;
    long double l;

    /* inside an expression: all 64 bits of mantissa */
    show("expr", (big + one) - big);
    show("fexpr", (fbig + fone) - fbig);
    show("third", one / third);
    /* an assignment rounds, and so does what the assignment is worth */
    d = big + one;
    show("assign", d - big);
    f = fbig + fone;
    show("fassign", f - fbig);
    show("assigned", (d = big + one) - big);
    show("fassigned", (f = fbig + fone) - fbig);
    l = big + one;
    show("lassign", l - big);
    d = big; d += one;
    show("compound", d - big);
    f = fbig; f++;
    show("finc", f - fbig);
    {
        double init = big + one;
        float finit = fbig + fone;

        show("init", init - big);
        show("finit", finit - fbig);
    }
    /* a cast rounds to its type */
    show("cast", (double)(big + one) - big);
    show("fcast", (float)(fbig + fone) - fbig);
    show("cast-wider", (double)(fbig + fone) - fbig);
    show("lcast", (long double)(big + one) - big);
    show("cast-third", (double)(one / third) - one / third);
    /* an argument and a result */
    show("arg", idd(big + one) - big);
    show("farg", idf(fbig + fone) - fbig);
    show("result", sum(big, one) - big);
    show("fresult", fsum(fbig, fone) - fbig);
    show("lresult", lsum(big, one) - big);
    show("chain", chain(big, one) - big);
    /* an operand kept across a call keeps its 80 bits */
    show("kept", (big + one) + zero() - big);
    show("kept-right", zero() + ((big + one) - big));
    show("kept-twice", ((big + one) + zero()) * (one + zero()) - big);
    show("kept-div", (one / third) * third - one + zero());
    show("kept-compare", (double)((big + one) + zero() > big));
    /* more operands than the x87 has registers: nothing is lost on the way */
    show("deep", (big + one) + (c1 * (c2 + (c1 * (c2 + (c1 * (c2 + (c1 * (c2 + (c1 * (c2 + c1 * c2)))))))))) - big);
    show("deeper", (one / third) + (c1 + (c2 + (c1 + (c2 + (c1 + (c2 + (c1 + (c2 + (c1 + (c2 + (c1 + (c2 + one / third)))))))))))));
    show("deep-call", (big + one) + (c1 * (c2 + (c1 * (c2 + (c1 * (c2 + (c1 * (c2 + (c1 * (c2 + c1 * zero())))))))))) - big);
    /* constants have the 80 bits too, and what is folded is what would be worked out */
    show("const", tiny * 3 - 0.3);
    show("const-d", tiny - 0.1);
    show("const-f", 0.1f - 0.1);
    show("fold", 1.0 / 3 - one / third);
    show("fold-cast", (double)(1.0 / 3) - (double)(one / third));
    show("fold-f", (float)0.1 - (float)tiny);
    show("static", sd - (double)(one / third));
    show("static2", sd2 - (double)(tiny * 3));
    show("static3", sd3 - 1e16);
    show("static-f", sf - (float)tiny);
    show("static-f2", sf2 - 16777216.0f);
    show("static-l", sl - one / third);
    show("static-l2", sl2 - tiny);
    f = 0.1f;
    printf("%d %d %d %d %d\n", f == 0.1f, f == (float)0.1f, tiny == 0.1, tiny == (double)0.1, (float)tiny == 0.1f);
    printf("%d %d %d %d\n", big + one > big, (double)(big + one) > big, fbig + fone == fbig, (float)(fbig + fone) == fbig);
    /* from integers: every bit until something rounds */
    show("ll", (ll + 0.0) - big);
    d = ll;
    show("ll-assign", d - big);
    show("ll-cast", (double)ll - big);
    show("ll-arg", idd(ll) - big);
    show("i", (i + 0.0f) - fbig);
    f = i;
    show("i-assign", f - fbig);
    show("i-cast", (float)i - fbig);
    show("ull", (double)18446744073709551615ULL - 18446744073709551615ULL);
    /* through ?: and the comma nothing rounds */
    show("cond", (one ? big + one : big) - big);
    show("comma", (zero(), big + one) - big);
    printf("%.17g %.17g %.9g\n", big + one, (big + one) + zero(), fbig + fone);
    printf("%d %d\n", (int)((big + one) - big), (int)(long long)(one / third * 1e19) % 1000);
    return 0;
}
