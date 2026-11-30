/* cc1 oracle: floating point on the x87 */
int printf(const char *fmt, ...);
double sqrt(double x);
double floor(double x);

static float gf = 1.5f;
static double gd = -2.25, gzero;
static long double gl = 3.0L;

static double idd(double x) { return x; }
static float idf(float x) { return x; }
static long double idl(long double x) { return x; }
static int idi(int x) { return x; }
static double hyp(double a, double b) { return sqrt(a * a + b * b); }
static float favg(float a, float b) { return (a + b) / 2; }
static long double lmul(long double a, long double b) { return a * b; }
static double mixed(int a, double b, float c, long long d, long double e) { return a + b + c + d + e; }
static int cmp(double a, double b) { return (a < b) | (a <= b) << 1 | (a > b) << 2 | (a >= b) << 3 | (a == b) << 4 | (a != b) << 5; }

static double poly(double x) {
    /* deep on the right: more operands than the x87 has registers */
    return 1 + x * (2 + x * (3 + x * (4 + x * (5 + x * (6 + x * (7 + x * (8 + x * (9 + x * (10 + x * 11)))))))));
}

static double with_calls(double x) { return x + idd(x * 2) * (idd(3) - x / idd(4)); }

int main(void) {
    double a = 1.5, b = -0.25, c, nan, inf;
    float f = 0.1f, g = 3.0f;
    long double l = 1.0L / 3.0L;
    int i;
    unsigned u;
    long long ll;
    unsigned long long ull;

    printf("%g %g %g %g\n", a + b, a - b, a * b, a / b);
    printf("%g %g %g %g %g\n", -a, +b, a * a - b * b, (a + b) * (a - b), a / 3);
    printf("%.9g %.9g %.9g\n", f + g, f * g, g / f);
    printf("%.17g %.17g\n", 0.1 + 0.2, 1.0 / 3.0);
    printf("%.20Lg %.20Lg\n", l, l * 3);
    printf("%g %g %g\n", gf + gd, gd * gl, (double)(gl / gf));
    printf("%d %d %d %d %d %d\n", a < b, a <= b, a > b, a >= b, a == b, a != b);
    printf("%d %d %d %d\n", cmp(1, 2), cmp(2, 1), cmp(3, 3), cmp(-0.0, 0.0));
    nan = gzero / gzero;
    inf = 1 / gzero;
    printf("%d %d %d %d\n", cmp(nan, 1), cmp(1, nan), cmp(nan, nan), cmp(inf, -inf));
    printf("%d %d %d %d %d\n", nan == nan, nan != nan, !nan, nan ? 1 : 0, inf > 1e308);
    printf("%d %d %d\n", __builtin_isnan(nan), __builtin_isnan(a), __builtin_isnan(inf));
    printf("%d %d %d\n", __builtin_isinf(inf) != 0, __builtin_isinf(-inf) != 0, __builtin_isinf(nan));
    printf("%d %d %d %d\n", __builtin_isfinite(a), __builtin_isfinite(inf), __builtin_isfinite(nan), __builtin_isfinite(f));
    printf("%g %g %g\n", __builtin_huge_val(), -__builtin_inff(), (double)__builtin_nanf("") == 0);
    if(a) printf("a "); if(!gzero) printf("zero "); if(a && b) printf("both "); if(gzero || b) printf("either\n");
    /* to and from integers */
    i = (int)idd(3.99);  printf("%d ", i);
    i = (int)idd(-3.99); printf("%d ", i);
    i = idd(2147483647.0); printf("%d ", i);
    u = (unsigned)idd(4000000000.0); printf("%u ", u);
    u = (unsigned)idd(0.999); printf("%u\n", u);
    ll = (long long)idd(-1e18); printf("%lld ", ll);
    ll = (long long)idd(4611686018427387904.0); printf("%lld ", ll);
    ull = (unsigned long long)idd(1.8e19); printf("%llu ", ull);
    ull = (unsigned long long)idd(9223372036854775808.0); printf("%llu ", ull);
    ull = (unsigned long long)idd(9223372036854775807.0); printf("%llu ", ull);
    ull = (unsigned long long)idd(123.9); printf("%llu\n", ull);
    printf("%d %d %d %d\n", (char)idd(-100.5), (unsigned char)idd(200.7), (short)idd(-30000.9), (unsigned short)idd(60000.2));
    c = idi(-7); printf("%g ", c);
    c = (unsigned)idi(-7); printf("%g ", c);
    c = (long long)-9007199254740993LL; printf("%.17g ", c);
    c = 18446744073709551615ULL; printf("%.17g ", c);
    c = (unsigned long long)idi(-1) >> 1; printf("%.17g ", c);
    c = 9223372036854775808ULL; printf("%.17g\n", c);
    f = idi(16777217); printf("%.9g ", f);
    f = 4000000000u; printf("%.9g ", f);
    f = (float)idd(0.1); printf("%.9g %d ", f, f == 0.1);
    f = 1e39; printf("%g ", f);
    c = (float)1.1; printf("%.17g\n", c);
    l = idi(3); l /= 7; printf("%.20Lg ", l);
    c = l; printf("%.17g ", c);
    f = l; printf("%.9g\n", f);
    printf("%d %d\n", (int)(_Bool)idd(0.25), (int)(_Bool)idd(0));
    /* functions */
    printf("%g %.9g %.20Lg\n", hyp(3, 4), favg(1.1f, 2.3f), lmul(1.5L, 2.5L));
    printf("%g %g\n", mixed(1, 2.5, 3.5f, 4, 5.25L), mixed(-1, -2, -3, -4, -5));
    printf("%.17g %.17g %.17g\n", poly(0.5), poly(-1.25), with_calls(1.75));
    printf("%g %g %g\n", idf(2.5f) * idf(4), idd(idf(0.5f)), (double)idl(idf(1.25f)));
    /* compound assignment, increments, mixed types */
    c = 10; c += 2.5; c -= 1; c *= 3; c /= 4; printf("%g ", c);
    f = 1; f += 0.1; f *= idi(3); printf("%.9g ", f);
    i = 10; i *= 1.5; printf("%d ", i);
    i = 7; i /= 0.5; i -= 0.75; printf("%d ", i);
    ll = 1; ll += 2.5; printf("%lld ", ll);
    c = 1.5; printf("%g ", c++); printf("%g ", c); printf("%g ", ++c); printf("%g ", c--); printf("%g ", --c);
    f = 0.5f; f++; --f; f--; printf("%g\n", f);
    {
        float fa[3] = { 1, 2, 3 }, *fp = fa;
        double da[2] = { 0.5, 0.25 };
        struct { char c; double d; float f; long double l; } st = { 1, 2.5, 3.5f, 4.5L };

        *fp++ += da[1]; *fp *= st.d;
        st.l -= st.f; st.d = st.l * fa[0];
        printf("%g %g %g %g %g\n", fa[0], fa[1], st.d, (double)st.l, da[idi(1)] + fa[idi(2)]);
    }
    /* constants as GCC rounds them */
    printf("%.17g %.17g %.17g %.17g\n", 1e22, 1e23, 4.9e-324, 1.7976931348623157e308);
    printf("%.17g %.17g %.17g\n", 0x1.8p1, 0x.1p-3, 123456789012345678901234567890.0);
    printf("%.9g %.9g %.9g\n", 1.17549435e-38f, 3.40282347e38f, 16777217.0f);
    printf("%.17g %.17g\n", 2.2250738585072014e-308, 0.1e-320);
    printf("%.21Lg %.21Lg\n", 3.141592653589793238462643383279L, 1.18973149535723176502e4932L);
    printf("%g %g %g %g\n", 1.0 * 3 / 4, 7 / 2 * 1.5, (double)(7 / 2), 1e2 - 1e-2);
    printf("%g %d\n", floor(-2.5), sqrt(2.0) * sqrt(2.0) - 2 < 1e-15);
    return 0;
}
