/* std_headers: float.h, stdbool.h, iso646.h, limits.h, stdint.h and stddef.h, whose contents are the
   compiler's business as much as the library's: the values must be the machine's, and the names must be
   macros that work where the standard says they do (in #if, as case labels, as array sizes). */
#include <stdio.h>
#include <float.h>
#include <stdbool.h>
#include <iso646.h>
#include <limits.h>
#include <stdint.h>
#include <stddef.h>

#if INT_MAX != 2147483647 || UINT_MAX != 4294967295u || LONG_MAX != 2147483647L || CHAR_BIT != 8
#error limits.h in an #if
#endif
#if INT64_MAX != 9223372036854775807 || UINT32_MAX != 4294967295u || INT8_MIN != -128
#error stdint.h in an #if
#endif
#if FLT_RADIX != 2 || DBL_MANT_DIG != 53 || LDBL_MANT_DIG != 64 || FLT_EVAL_METHOD != 2
#error float.h in an #if
#endif
#if !true || false || !__bool_true_false_are_defined
#error stdbool.h in an #if
#endif

struct flags { bool on : 1; bool off : 1; };
struct after { char first; int32_t second; };
static char sized[DBL_DIG + true];

static unsigned long long bits(double d) {
    union { double d; unsigned long long u; } v;
    v.d = d;
    return v.u;
}

int main(void) {
    bool b = 5, c = 0.0, d = (bool)0.5;
    struct flags f = { true, false };
    volatile double one = 1.0, eps = DBL_EPSILON, max = DBL_MAX, min = DBL_MIN;
    volatile float fone = 1.0f, feps = FLT_EPSILON, fmax = FLT_MAX;
    volatile long double lone = 1.0L, leps = LDBL_EPSILON;
    double t;
    float ft;
    long double lt;
    int x = 6;

    printf("bool: %d %d %d %d %d %d %d\n", b, c, d, (int)sizeof(bool), f.on, f.off, true + true);
    switch(b) {
    case true: printf("bool: a case label\n"); break;
    case false: printf("bool: the wrong label\n"); break;
    }
    printf("words: %d %d %d %d %d %d\n", x > 5 and x < 7, x < 5 or x > 5, not x, x bitand 3, x bitor 9, x xor 5);
    x and_eq 3;
    printf("words: %d", x);
    x or_eq 8;
    x xor_eq 1;
    printf(" %d %d %d\n", x, compl x, x not_eq 11);

    printf("float.h: %d %d %d %d %d %d\n", FLT_RADIX, FLT_ROUNDS, (int)FLT_EVAL_METHOD, DECIMAL_DIG, (int)sizeof(sized), FLT_DIG);
    printf("float.h: %d %d %d %d %d %d\n", FLT_MANT_DIG, DBL_MANT_DIG, LDBL_MANT_DIG, DBL_DIG, LDBL_DIG, DBL_MAX_10_EXP);
    printf("float.h: %d %d %d %d %d %d\n", FLT_MIN_EXP, FLT_MAX_EXP, DBL_MIN_EXP, DBL_MAX_EXP, LDBL_MIN_EXP, LDBL_MAX_EXP);
    printf("float.h: %d %d %d %d\n", FLT_MIN_10_EXP, FLT_MAX_10_EXP, LDBL_MIN_10_EXP, LDBL_MAX_10_EXP);
    printf("double: %016llx %016llx %016llx\n", bits(DBL_MAX), bits(DBL_MIN), bits(DBL_EPSILON));
    printf("float: %016llx %016llx %016llx\n", bits(FLT_MAX), bits(FLT_MIN), bits(FLT_EPSILON));
    /* epsilon is the step after 1, the largest number has nothing above it but infinity; each sum is rounded to
       its type by the assignment before it is compared */
    t = one + eps;
    printf("epsilon: %d", t > one);
    t = one + eps / 2;
    printf(" %d", t == one);
    ft = fone + feps;
    printf(" %d", ft > fone);
    ft = fone + feps / 2;
    printf(" %d", ft == fone);
    lt = lone + leps;
    printf(" %d", lt > lone);
    lt = lone + leps / 2;
    printf(" %d\n", lt == lone);
    t = max * 2;
    ft = fmax * 2;
    printf("largest: %d %d %d %d\n", t > max, ft > fmax, LDBL_MAX > max, min / 4 > 0);

    /* long double's own: the numbers themselves, written so that nothing is rounded on the way */
    printf("long double: %d %d %d %d\n", LDBL_MAX == 0xf.fffffffffffffffp16380L, LDBL_MIN == 0x1p-16382L, LDBL_EPSILON == 0x1p-63L,
           LDBL_MAX > 0x1.fffffffffffffp1023);

    printf("limits.h: %d %d %d %d %d %u %ld %lu\n", CHAR_BIT, SCHAR_MIN, UCHAR_MAX, SHRT_MIN, INT_MIN, UINT_MAX, LONG_MIN, ULONG_MAX);
    printf("limits.h: %lld %lld %llu\n", LLONG_MIN, LLONG_MAX, ULLONG_MAX);
    printf("stdint.h: %d %d %d %d %d %d\n", (int)sizeof(int8_t), (int)sizeof(int16_t), (int)sizeof(int32_t), (int)sizeof(int64_t),
           (int)sizeof(intptr_t), (int)sizeof(uintmax_t));
    printf("stdint.h: %d %d %d %lld %llu\n", INT8_MIN, INT16_MAX, INT32_MIN, (long long)INT64_MIN, (unsigned long long)UINT64_MAX);
    printf("stddef.h: %d %d %d %d\n", (int)sizeof(size_t), (int)sizeof(ptrdiff_t), NULL == 0, (int)offsetof(struct after, second));
    return 0;
}
