/* fpconst: floating constants.

   1. Hexadecimal ones with each suffix (f F l L and none) are read exactly: <float.h> writes its limits so.
      An f after the exponent is the suffix, an f or an e before it is a digit.
   2. A constant that is an operand is the 80-bit value of its text whatever its suffix (FLT_EVAL_METHOD 2
      speaks of "operations and constants"), and is rounded to its type only where a value is: an assignment,
      an initialiser, a cast, an argument, a return. So 0.1f == 0.1, and a double that was given 0.1 is not
      equal to 0.1. A constant with more digits than 80 bits hold is rounded twice on its way to a double.

   The reference is gcc -m32 -std=c99 -fexcess-precision=standard. */
int printf(const char *fmt, ...);

static void bytes(const char *name, const void *p, int n) {
    const unsigned char *b = p;
    int i;

    printf(" %s=", name);
    for(i = n - 1; i >= 0; i--) printf("%02x", b[i]);
}

/* the limits as a <float.h> writes them, and the values around them */
static float sf[] = {
    0x1.fffffep127F, 0x1.fffffep+127f, 0x1p-23F, 0x1p-126F, 0x1p-149f, 0x1p-150f, 0x1.8p-150f, 0x.8p1f, 0X1P0F,
    0xAp-1f, 0x1.fp1f, 0xfp0f, 0x.fp-1F, 0x1.ep+1f, 0x1.000001p0f, 0x1.0000010000000001p0f, 0x1.000003p0f
};
static double sd[] = {
    0x1.fffffffffffffp1023, 0x1.fffffffffffffp+1023, 0x1p-52, 0x1p-1022, 0x1p-1074, 0x1p-1075, 0x1.8p-1075,
    0x.1p-3, 0X1.8P+1, 0x1.00000000000008p0, 0x1.000000000000081p0, 0x1.00000000000018p0, 0x1.ep+1, 0xfp0,
    0x1.00000000000008000001p0, 1.00000000000000011102230246251565404236316680908203126,
    1.00000000000000011102230246251565404236316680908203125, 0x1p-1f, 0x1p-1L
};
static long double sl[] = {
    0xf.fffffffffffffffp16380L, 0x1.fffffffffffffffep+16383l, 0x1p-63L, 0x1p-16382L, 0x8p-16385L, 0x1p-16445L,
    0x1p-16446L, 0x1.8p-16446L, 0x1.0000000000000001p0L, 0x1.00000000000000018p0L, 0x1.0000000000000003p0L,
    0x1.ep+1L, 0xfp0l, 0x.fp-1L, 0x1p0, 0x1p0f, 0.1, 0.1f, 0.1L
};

/* comparisons a translator folds: the constants keep their 80 bits, the casts round */
static int folded[] = {
    0.1f == 0.1, 0.1f == 0.1L, 0.1 == 0.1L, (double)0.1 == 0.1, (float)0.1f == 0.1f, (float)0.1 == (float)0.1f,
    (double)0.1f == (double)0.1, 0.5f == 0.5, -0.1f == -0.1, +0.1f == 0.1, (0.1f) == 0.1,
    0.1f + 0.2f == 0.1 + 0.2, 0.1f * 3 == 0.3, 0.1f * 3 == 0.3L, 1.0f / 3 == 1.0L / 3, (float)(1.0f / 3) == 1.0f / 3,
    0x1.0000000000000002p0 == 1.0, (double)0x1.0000000000000002p0 == 1.0, 0x1.0000000000000002p0f == 1.0f,
    (float)0x1.0000000000000002p0f == 1.0f, 0x1p-1F == 0.5, 0x1.fffffep127F * 2 > 0x1.fffffep127F,
    (float)(0x1.fffffep127F * 2) > 0x1.fffffep127F, 0x1.fffffep127F * 2 / 2 == 0x1.fffffep127F,
    (int)(0.1f * 10), (int)(4.35f * 100), (int)(4.35 * 100), (int)((float)4.35f * 100), (int)(0.7 + 0.1 == 0.8),
    (int)(0.7f + 0.1f == 0.8f), (int)((double)0.7 + (double)0.1 == (double)0.8)
};
static double folded_d[] = { 0.1f, 0.1f + 0.2f, (float)0.1, (float)0.1f + (float)0.2f, 1.0f / 3, 0.1f * 3 };
static float folded_f[] = { 0.1, 0.1 + 0.2, (double)0.1, 1.0 / 3, 16777217.0, 16777217.0L, 0.1L * 3 };

static double idd(double x) { return x; }
static float idf(float x) { return x; }
static long double idl(long double x) { return x; }
static double ret_d(void) { return 0.1; }
static float ret_f(void) { return 0.1f; }
static long double ret_l(void) { return 0.1; }
static long double ret_lf(void) { return 0.1f; }
static double ret_df(void) { return 0.1f; }

int main(void) {
    volatile float vf = 0.1f, f3 = 3.0f, one_f = 1.0f;
    volatile double vd = 0.1, d3 = 3.0;
    volatile long double vl = 0.1L, vl2 = 0.1, vl3 = 0.1f;
    volatile int yes = 1;
    float f;
    double d;
    long double l;
    unsigned i;

    printf("floats:");
    for(i = 0; i < sizeof(sf) / sizeof(sf[0]); i++) { bytes("", &sf[i], 4); if(i % 8 == 7) printf("\n"); }
    printf("\ndoubles:");
    for(i = 0; i < sizeof(sd) / sizeof(sd[0]); i++) { bytes("", &sd[i], 8); if(i % 5 == 4) printf("\n"); }
    printf("\nlong doubles:");
    for(i = 0; i < sizeof(sl) / sizeof(sl[0]); i++) { bytes("", &sl[i], 10); if(i % 4 == 3) printf("\n"); }
    printf("\nsizes: %d %d %d %d %d %d %d %d\n", (int)sizeof(0x1p0f), (int)sizeof(0x1p0F), (int)sizeof(0x1p0),
           (int)sizeof(0x1p0l), (int)sizeof(0x1p0L), (int)sizeof(0.1f + 0.1f), (int)sizeof(0x1p0f + 0x1p0),
           (int)sizeof(0x1p0 + 0x1p0L));

    printf("folded:");
    for(i = 0; i < sizeof(folded) / sizeof(folded[0]); i++) printf(" %d", folded[i]);
    printf("\nfolded to double:");
    for(i = 0; i < sizeof(folded_d) / sizeof(folded_d[0]); i++) printf(" %.17g", folded_d[i]);
    printf("\nfolded to float:");
    for(i = 0; i < sizeof(folded_f) / sizeof(folded_f[0]); i++) printf(" %.9g", (double)folded_f[i]);
    printf("\n");

    /* the same where it is the machine that compares */
    printf("variables: %d %d %d %d %d %d %d %d %d %d\n", vf == 0.1f, vf == (float)0.1f, vd == 0.1, vd == (double)0.1,
           vl == 0.1L, vl == 0.1, vl == 0.1f, vl2 == vl, vl3 == vl, vf == vd);
    f = 0.1f; d = 0.1; l = 0.1;
    printf("assigned: %d %d %d %d %d %d\n", f == 0.1f, d == 0.1, l == 0.1, l == 0.1f, (double)l == d, (float)l == f);
    d = 0.1f; f = 0.1; l = 0.1f;
    printf("assigned across: %.17g %.9g %d %d %d\n", d, (double)f, d == (double)0.1, f == (float)0.1f, l == 0.1L);
    printf("arguments: %d %d %d %d %d %d\n", idd(0.1) == 0.1, idf(0.1f) == 0.1f, idl(0.1) == 0.1L, idl(0.1f) == 0.1,
           idd(0.1f) == (double)0.1, idf(0.1) == (float)0.1f);
    printf("returns: %d %d %d %d %d\n", ret_d() == 0.1, ret_f() == 0.1f, ret_l() == 0.1L, ret_lf() == 0.1L,
           ret_df() == (double)0.1);
    printf("variadic: %.20g %.20g %.20Lg %.20Lg\n", 0.1, 0.1f, 0.1L, 0.1f + 0.1L);

    /* a constant beside a variable: the constant is not rounded first */
    printf("mixed: %d %d %d %d %d\n", vf * 0.1f == vf * 0.1, vd + 0.1f == vd + 0.1L, one_f * 0.1f == 0.1,
           one_f * 0.1f == vf, (float)(one_f * 0.1f) == vf);
    printf("mixed values: %.17g %.17g %.9g %d %d\n", vd * 0.1f, d3 * 0.1f, (double)(float)(f3 * 0.1), (int)(f3 * 0.1f * 10),
           (int)(one_f * 4.35f * 100));
    d = vd; d += 0.1f; f = vf; f *= 0.1;
    printf("compound: %.17g %.9g\n", d, (double)f);

    /* through a conditional, a comma, a parenthesis and a sign */
    printf("shapes: %d %d %d %d %d %d\n", (yes ? 0.1f : 0.2f) == 0.1, (yes ? 0.1f : vf) == 0.1, (yes, 0.1f) == 0.1,
           -(0.1f) == -0.1, -vf == -0.1f, (yes ? 0.1f : 0.2) == 0.1L);
    printf("truth: %d %d %d\n", !0x1p-16445L, 0x1p-150f ? 1 : 2, 0x1p-16445L > 0);
    {
        volatile double big = 1e308, up = 10.0;
        double b = 1e308, u = 10.0;

        /* a sign is no cast: what is under it is not rounded, nor is a side chosen while translating, nor
           the right of a comma; 1e308 * 10 is a number 80 bits hold and a double does not */
        printf("signs: %g %g %g %g %g %g\n", +(big * up) / up, -(big * up) / -up, (double)(big * up) / up,
               (1 ? b * u : u) / u, (0, b * u) / u, (yes ? big * up : up) / up);
    }
    return 0;
}
