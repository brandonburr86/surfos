/* cc1 oracle: 64-bit integers */
int printf(const char *fmt, ...);

typedef long long ll;
typedef unsigned long long ull;

static ll gll = -1234567890123456789LL;
static ull gull = 0xfedcba9876543210ULL;

static ll idl(ll x) { return x; }
static ull idu(ull x) { return x; }
static int idi(int x) { return x; }
static ll three(ll a, int b, ll c) { return a * b - c; }

static ull fact(int n) { return n < 2 ? 1 : n * fact(n - 1); }

static ull mulmod(ull a, ull b, ull m) {
    ull r = 0;

    for(a %= m; b; b >>= 1) {
        if(b & 1) r = (r + a) % m;
        a = (a << 1) % m;
    }
    return r;
}

int main(void) {
    ll a = 0x123456789LL, b = -0x1000000001LL, c;
    ull x = 0xffffffff00000001ULL, y = 0x100000000ULL, z;
    int i, sh[] = { 0, 1, 4, 31, 32, 33, 47, 63 };
    unsigned u = 4000000000u;
    short s = -2;
    char ch = -3;

    printf("%lld %lld %lld\n", a + b, a - b, a * b);
    printf("%lld %lld %lld %lld\n", a / 1000, a % 1000, b / 7, b % 7);
    printf("%lld %lld %lld %lld\n", a / b, a % b, b / a, b % a);
    printf("%llu %llu %llu %llu\n", x + y, x - y, x * 3, x / y);
    printf("%llu %llu %llu\n", x % y, x / 10, x % 10);
    printf("%llx %llx %llx %llx\n", a & b, a | b, a ^ b, ~a);
    printf("%lld %lld %lld\n", -a, -b, -idl(0));
    printf("%d %d %d %d %d %d\n", a < b, a <= b, a > b, a >= b, a == b, a != b);
    printf("%d %d %d %d\n", x < y, x > y, (ll)x < (ll)y, idu(1) < idu(0x100000000ULL));
    printf("%d %d %d %d\n", idl(-1) < idl(0), idu(-1) < idu(0), idl(0x100000000LL) == idl(0), idl(5) >= idl(5));
    printf("%d %d %d\n", idl(0x100000001LL) > idl(0x100000000LL), idl(-0x100000001LL) < idl(-0x100000000LL), idu(1) <= idu(1));
    for(i = 0; i < 8; i++)
        printf("%llx %llx %llx|", idu(0x8000000000000001ULL) >> sh[i], idl(-0x7fffffffffffffffLL) >> sh[i], idu(0x123456789ULL) << sh[i]);
    printf("\n%llx %llx %llx\n", idu(1) << 63, idl(-1) >> 63, idu(0xf0f0f0f0f0f0f0f0ULL) >> 36);
    /* conversions */
    c = idi(-5);             printf("%lld\n", c);
    c = u;                   printf("%lld\n", c);
    c = s;                   printf("%lld\n", c);
    c = ch;                  printf("%lld\n", c);
    z = idi(-5);             printf("%llu\n", z);
    z = (unsigned char)ch;   printf("%llu\n", z);
    i = (int)idl(0x1ffffffffLL); printf("%d\n", i);
    u = (unsigned)idl(-2);   printf("%u\n", u);
    s = (short)idl(0x12345678abcdLL); printf("%d\n", s);
    ch = (char)idl(0x1ff);   printf("%d\n", ch);
    printf("%d %d\n", (int)(_Bool)idl(0x100000000LL), !idl(0x100000000LL));
    /* mixed with int */
    printf("%lld %lld %lld\n", a + 1, 1 - a, a * idi(-2));
    printf("%lld %llu\n", idi(-1) * idl(3), idu(3) * (unsigned)idi(-1));
    printf("%lld %lld\n", three(a, 3, b), three(-1, -1, -1));
    /* compound assignment, increments */
    c = 10; c += a; c -= 3; c *= 2; c /= 3; c %= 1000000; c <<= 20; c >>= 3; c |= 5; c &= ~4; c ^= 0xff00000000LL;
    printf("%lld\n", c);
    c = 0xffffffffLL; c++; printf("%llx ", c); c--; c--; printf("%llx ", c); printf("%llx ", c++); printf("%llx\n", ++c);
    z = 0; z--; printf("%llu\n", z);
    i = 3; i += idl(0x100000004LL); printf("%d\n", i);
    c = 1; c <<= 40; c += idi(7); printf("%lld\n", c);
    /* constants */
    printf("%lld %llu %lld\n", 9223372036854775807LL, 18446744073709551615ULL, -9223372036854775807LL - 1);
    printf("%lld %lld\n", 4294967296, 2147483648);
    printf("%d %d %d\n", (int)sizeof(a), (int)sizeof(1LL), (int)sizeof(a + 1));
    printf("%lld %llu\n", gll, gull);
    printf("%llu %llu\n", fact(20), mulmod(0x123456789abcdefULL, 0xfedcba987654321ULL, 1000000007ULL));
    /* 64-bit values through pointers and arrays */
    {
        ll arr[3] = { 1, -1, 0x7fffffffffffffffLL }, *p = arr;
        struct { char c; ll v; } st = { 1, -2 };

        p[1] += p[2];
        *p <<= 33;
        printf("%lld %lld %lld %d\n", arr[0], arr[1], st.v, (int)sizeof(st));
        printf("%lld\n", arr[2] / arr[0]);
        printf("%lld %lld\n", (i = 2, arr[i]), arr[idi(1)] % 1000);
    }
    /* in conditions */
    c = 0x100000000LL;
    printf("%d %d %d %d\n", c ? 1 : 0, c && 1, c || 0, (c >> 32) == 1);
    for(c = 0x1ffffffffLL, i = 0; c; c >>= 4) i++;
    printf("%d\n", i);
    return 0;
}
