/* int64_arith: long long and unsigned long long without division: carries, borrows, the product,
   shifts by every count, comparisons across the 32-bit boundary, the bit operators, as arguments
   and results. */
#include <stdio.h>

static const unsigned long long e[] = {
    0ull, 1ull, 2ull, 0x7FFFFFFFull, 0x80000000ull, 0xFFFFFFFFull, 0x100000000ull, 0x100000001ull,
    0x1FFFFFFFFull, 0x7FFFFFFFFFFFFFFFull, 0x8000000000000000ull, 0x8000000000000001ull,
    0xFFFFFFFF00000000ull, 0xFFFFFFFFFFFFFFFFull, 0x123456789ABCDEF0ull, 0xFEDCBA9876543210ull
};

#define N ((int)(sizeof(e) / sizeof(e[0])))

static unsigned long long mix(unsigned long long sum, unsigned long long v) {
    return (sum << 9 | sum >> 55) ^ v;
}

static long long add3(long long a, int b, long long c) { return a + b + c; }
static unsigned long long shl(unsigned long long v, int n) { return v << n; }
static unsigned long long shr(unsigned long long v, int n) { return v >> n; }
static long long sar(long long v, int n) { return v >> n; }
static int cmp_s(long long a, long long b) { return (a < b) + 2 * (a <= b) + 4 * (a == b) + 8 * (a > b) + 16 * (a >= b) + 32 * (a != b); }
static int cmp_u(unsigned long long a, unsigned long long b) { return (a < b) + 2 * (a <= b) + 4 * (a == b) + 8 * (a > b) + 16 * (a >= b) + 32 * (a != b); }

int main(void) {
    unsigned long long sum = 0, a, b;
    long long x, y;
    int i, j, n;

    for(i = 0; i < N; i++)
        for(j = 0; j < N; j++) {
            a = e[i];
            b = e[j];
            sum = mix(sum, a + b);
            sum = mix(sum, a - b);
            sum = mix(sum, a * b);
            sum = mix(sum, a & b);
            sum = mix(sum, a | b);
            sum = mix(sum, a ^ b);
            sum = mix(sum, ~a);
            sum = mix(sum, 0 - a);
            sum = mix(sum, (unsigned long long)(cmp_u(a, b) * 64 + cmp_s((long long)a, (long long)b)));
        }
    printf("pairs: %016llx\n", sum);

    sum = 0;
    for(i = 0; i < N; i++)
        for(n = 0; n < 64; n++) {
            sum = mix(sum, shl(e[i], n));
            sum = mix(sum, shr(e[i], n));
            sum = mix(sum, (unsigned long long)sar((long long)e[i], n));
        }
    printf("shifts: %016llx\n", sum);
    for(n = 0; n < 64; n += 9)
        printf("%2d: %016llx %016llx %016llx\n", n, shl(0x8000000180000001ull, n), shr(0x8000000180000001ull, n),
               (unsigned long long)sar((long long)0x8000000180000001ull, n));

    /* carries and borrows across the halves */
    a = 0xFFFFFFFFull;
    a++;
    b = 0x100000000ull;
    b--;
    printf("%llx %llx\n", a, b);
    x = -1;
    x++;
    y = 0;
    y--;
    printf("%lld %lld %llx\n", x, y, (unsigned long long)y);
    x = 0x7FFFFFFF;
    x += 1;
    y = -0x7FFFFFFF - 1;
    y -= 1;
    printf("%lld %lld\n", x, y);
    printf("%lld\n", add3(0x7FFFFFFFFFll, -1, 2));

    /* the product: all of the low 64 bits */
    a = 0xFFFFFFFFull;
    b = a * a;
    printf("%llu %llx\n", b, 0x123456789ull * 0x987654321ull);
    x = -3;
    y = 5000000000ll;
    printf("%lld %lld\n", x * y, x * x * y);
    i = 100000;
    printf("%lld %u\n", (long long)i * i, (unsigned)i * (unsigned)i);

    /* constants and how they print */
    printf("%lld %lld %llu\n", 9223372036854775807ll, -9223372036854775807ll - 1, 18446744073709551615ull);
    printf("%llx %llX %llo\n", 0xDEADBEEFCAFEull, 0xDEADBEEFCAFEull, 0777777777777ull);
    printf("%20lld|%-20lld|%020lld\n", -123456789012ll, 123456789012ll, 123456789012ll);

    /* a truth value from 64 bits: every bit counts */
    a = 0x100000000ull;
    printf("%d %d %d %d\n", a ? 1 : 0, !a, a && 1, (int)a ? 1 : 0);
    x = -1;
    printf("%d %d\n", x < 0, x < 0x100000000ll);
    /* mixed with 32 bits */
    i = -1;
    x = i;
    a = (unsigned)i;
    printf("%lld %llu %lld\n", x, a, x + (unsigned)i);
    x = 1;
    x <<= 40;
    x |= 5;
    x ^= 1;
    x >>= 2;
    printf("%lld\n", x);
    return 0;
}
