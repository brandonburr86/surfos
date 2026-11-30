/* fpcmp: an integer compared with a floating value, the second review's M1.

   Under FLT_EVAL_METHOD 2 a comparison is made in 80 bits, and GCC (-std=c99 -fexcess-precision=standard, the
   reference) converts the integer to those 80 bits exactly when the floating operand carries more precision
   than its type: when it is the result of arithmetic, or a floating constant, or a ?: or a comma that ends in
   one of those. When the floating operand has its type's precision (an object, a call, a written cast, an
   assignment) the integer is rounded to that type first, as the usual arithmetic conversions say. Arithmetic
   itself always rounds the integer. The numbers are chosen so that the two readings differ: 2^24 + 1 is no
   float and 2^53 + 1 no double.

   Each row is one form of the floating operand against one integer: the six comparisons with the floating
   operand on the left, then the six with it on the right. */
int printf(const char *fmt, ...);

static float idf(float x) { return x; }
static double idd(double x) { return x; }
static long double idl(long double x) { return x; }
struct sf { float fm; double dm; long double lm; };
static volatile int yes = 1;

#define SIX(a, b) (a) == (b), (a) != (b), (a) < (b), (a) <= (b), (a) > (b), (a) >= (b)
/* one comparison a statement: some forms assign, and two of those may not share a full expression */
#define ROW(name, F, I) do { \
    int r[12]; \
    r[0] = (F) == (I); r[1] = (F) != (I); r[2] = (F) < (I); r[3] = (F) <= (I); r[4] = (F) > (I); r[5] = (F) >= (I); \
    r[6] = (I) == (F); r[7] = (I) != (F); r[8] = (I) < (F); r[9] = (I) <= (F); r[10] = (I) > (F); r[11] = (I) >= (F); \
    printf("%-40s %d%d%d%d%d%d %d%d%d%d%d%d\n", name, r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11]); \
} while(0)

/* every form of a floating operand of type T and value K; nf holds -K */
#define FORMS(tag, T, K, CALL, M, I) do { \
    volatile T f = K, nf = -K, zero = 0, one = 1; \
    T g = K, plain = K, af[2] = { K, K }, *pf = &plain; \
    struct sf s; \
    s.M = K; \
    ROW(tag " object", f, I); \
    ROW(tag " plain object", plain, I); \
    ROW(tag " (object)", (f), I); \
    ROW(tag " +object", +f, I); \
    ROW(tag " -object", -nf, I); \
    ROW(tag " member", s.M, I); \
    ROW(tag " *pointer", *pf, I); \
    ROW(tag " element", af[1], I); \
    ROW(tag " compound literal", (T){ K }, I); \
    ROW(tag " call", CALL(f), I); \
    ROW(tag " cast", (T)f, I); \
    ROW(tag " cast of a sum", (T)(f + zero), I); \
    ROW(tag " cast of a constant", (T)K, I); \
    ROW(tag " -cast", -(T)nf, I); \
    ROW(tag " assignment", (g = f), I); \
    ROW(tag " compound assignment", (g += zero), I); \
    ROW(tag " sum", f + zero, I); \
    ROW(tag " difference", f - zero, I); \
    ROW(tag " product", f * one, I); \
    ROW(tag " quotient", f / one, I); \
    ROW(tag " sum with an integer", f + 0, I); \
    ROW(tag " -(sum)", -(nf + zero), I); \
    ROW(tag " +(sum)", +(f + zero), I); \
    ROW(tag " constant", K, I); \
    ROW(tag " (constant)", (K), I); \
    ROW(tag " -constant", -(-K), I); \
    ROW(tag " +constant", +K, I); \
    ROW(tag " constant sum", K + 0, I); \
    ROW(tag " ?: objects", (yes ? f : nf), I); \
    ROW(tag " ?: sum, object", (yes ? f + zero : nf), I); \
    ROW(tag " ?: object, sum", (yes ? f : nf + zero), I); \
    ROW(tag " ?: constant, object", (yes ? K : nf), I); \
    ROW(tag " ?: object, constant", (yes ? f : K), I); \
    ROW(tag " ?: object, integer", (yes ? f : 0), I); \
    ROW(tag " ?: cast, cast", (yes ? (T)f : (T)nf), I); \
    ROW(tag " ?: known, objects", (1 ? f : nf), I); \
    ROW(tag " ?: known, sum", (1 ? f + zero : nf), I); \
    ROW(tag " ?: known, other sum", (1 ? f : nf + zero), I); \
    ROW(tag " ?: known, constant", (1 ? K : nf), I); \
    ROW(tag " ?: known, other constant", (1 ? f : K), I); \
    ROW(tag " comma, object", (0, f), I); \
    ROW(tag " comma, sum", (0, f + zero), I); \
    ROW(tag " comma, constant", (0, K), I); \
    ROW(tag " comma, cast", (0, (T)f), I); \
    ROW(tag " cast of ?:", (T)(yes ? f + zero : nf), I); \
    ROW(tag " call of a sum", CALL(f + zero), I); \
} while(0)

/* the forms a translator folds, as initialisers of static storage */
#define FOLDED(T, K, I) \
    SIX(K, I), SIX(I, K), SIX((K), I), SIX(-(-K), I), SIX(+K, I), SIX(K + 0, I), SIX(K * 1, I), SIX((T)K, I), \
    SIX(I, (T)K), SIX((T)(K + 0), I), SIX(-(T)(-K), I), SIX((1 ? K : -K), I), SIX((0 ? -K : (T)K), I), SIX((T)I, I), \
    SIX((T)I + 0, I)

static int folded_f[] = { FOLDED(float, 16777216.0f, 16777217), FOLDED(float, 16777220.0f, 16777219),
                          FOLDED(float, 4294967296.0f, 4294967295u), FOLDED(float, 16777216.0f, 16777217LL),
                          FOLDED(float, 9007199254740992.0f, 9007199254740993ULL) };
static int folded_d[] = { FOLDED(double, 9007199254740992.0, 9007199254740993LL),
                          FOLDED(double, 9007199254740996.0, 9007199254740995ULL),
                          FOLDED(double, 16777216.0, 16777217) };
static int folded_l[] = { FOLDED(long double, 9223372036854775808.0L, 9223372036854775809ULL),
                          FOLDED(long double, 16777216.0L, 16777217) };

static void show(const char *name, const int *p, int n) {
    int i;

    printf("%s", name);
    for(i = 0; i < n; i++) printf("%s%d", i % 6 ? "" : " ", p[i]);
    printf("\n");
}

int main(void) {
    volatile int i24 = 16777217, i24b = 16777219;
    volatile unsigned u24 = 16777217u, u32 = 4294967295u;
    volatile long long q24 = 16777217LL, q53 = 9007199254740993LL, q53b = 9007199254740995LL;
    volatile unsigned long long uq24 = 16777217ULL, uq53 = 9007199254740993ULL, uq63 = 9223372036854775809ULL;
    volatile float f = 16777216.0f, one = 1.0f;
    volatile double d = 9007199254740992.0;

    /* the review's own lines */
    printf("review: %d %d %d %d %d\n", f + one == i24, i24 < 16777217.0f, u32 == 4294967296.0f, d + 1.0 == q53, f * one < i24);

    FORMS("float, int:", float, 16777216.0f, idf, fm, i24);
    FORMS("float, int above:", float, 16777220.0f, idf, fm, i24b);
    FORMS("float, int constant:", float, 16777216.0f, idf, fm, 16777217);
    FORMS("float, unsigned:", float, 16777216.0f, idf, fm, u24);
    FORMS("float, 2^32 - 1:", float, 4294967296.0f, idf, fm, u32);
    FORMS("float, long long:", float, 16777216.0f, idf, fm, q24);
    FORMS("float, unsigned long long:", float, 16777216.0f, idf, fm, uq24);
    FORMS("float, 2^53 + 1:", float, 9007199254740992.0f, idf, fm, q53);
    FORMS("double, long long:", double, 9007199254740992.0, idd, dm, q53);
    FORMS("double, long long above:", double, 9007199254740996.0, idd, dm, q53b);
    FORMS("double, long long constant:", double, 9007199254740992.0, idd, dm, 9007199254740993LL);
    FORMS("double, unsigned long long:", double, 9007199254740992.0, idd, dm, uq53);
    FORMS("double, int:", double, 16777216.0, idd, dm, i24);
    FORMS("long double, unsigned long long:", long double, 9223372036854775808.0L, idl, lm, uq63);
    FORMS("long double, int:", long double, 16777216.0L, idl, lm, i24);

    show("folded float:", folded_f, (int)(sizeof(folded_f) / sizeof(folded_f[0])));
    show("folded double:", folded_d, (int)(sizeof(folded_d) / sizeof(folded_d[0])));
    show("folded long double:", folded_l, (int)(sizeof(folded_l) / sizeof(folded_l[0])));

    /* arithmetic always rounds the integer to the other operand's type, whatever that operand is */
    printf("arithmetic: %.1f %.1f %.1f %.1f %.1f\n", (double)(f + i24), (double)(f * one + i24), (double)(16777216.0f + i24),
           (double)((yes ? f + one : f) + i24), (double)(i24 - f * one));
    /* and ?: with an integer on one side and a floating value on the other */
    printf("chosen: %d %d %d %d\n", (yes ? i24 : f) == 16777217.0, (yes ? i24 : f + one) == 16777217.0,
           (yes ? i24 : 1.0f) == 16777217.0, (yes ? q53 : d + 1.0) == 9007199254740993.0L);
    return 0;
}
