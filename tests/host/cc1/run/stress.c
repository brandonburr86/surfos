/* cc1 oracle: the corners: side effects inside operands, copies of every size, calls at every stack depth,
   folding against the same arithmetic at run time, addresses in static data */
int printf(const char *fmt, ...);
void *memset(void *p, int c, unsigned n);
void *memcpy(void *d, const void *s, unsigned n);

static int calls;
static int next(void) { return ++calls; }
static int arr[16];
static int *slot(int i) { calls += 100; return &arr[i]; }
static long long big(long long x) { calls += 1000; return x; }
static double dbl(double x) { calls += 10000; return x; }

struct s17 { char c[17]; };
struct s18 { char c[18]; };
struct s19 { char c[19]; };
struct s23 { char c[23]; };
struct s100 { char c[100]; };
struct s1001 { char c[1001]; };
struct fns { int (*f)(void); int *(*g)(int); int n; };
struct pt { int x, y; };

static unsigned sum(const char *p, unsigned n) { unsigned s = 0; while(n--) s = s * 31 + (unsigned char)*p++; return s; }

#define COPY(n) do { struct s##n a, b, c; int k; for(k = 0; k < n; k++) a.c[k] = (char)(k * 7 + n); memset(&b, 0x55, sizeof(b)); \
        b = a; c = b; printf("%u ", sum(c.c, n)); c = pass##n(c); printf("%u ", sum(c.c, n)); } while(0)
static struct s17 pass17(struct s17 v) { v.c[16]++; return v; }
static struct s18 pass18(struct s18 v) { v.c[17]++; return v; }
static struct s19 pass19(struct s19 v) { v.c[18]++; return v; }
static struct s23 pass23(struct s23 v) { v.c[22]++; return v; }
static struct s100 pass100(struct s100 v) { v.c[99]++; return v; }
static struct s1001 pass1001(struct s1001 v) { v.c[1000]++; return v; }

static int ack(int m, int n) { return m == 0 ? n + 1 : n == 0 ? ack(m - 1, 1) : ack(m - 1, ack(m, n - 1)); }
static int odd(int n);
static int even(int n) { return n == 0 ? 1 : odd(n - 1); }
static int odd(int n) { return n == 0 ? 0 : even(n - 1); }

static int seven(void) { return 7; }
static int v5(int a, int b, int c, int d, int e) { return a + b * 2 + c * 3 + d * 4 + e * 5; }
static double mixd(int a, double b, long long c, float d) { return a + b + c + d; }
static long long mixl(long long a, int b, long long c) { return a * b + c; }

static int sw(int n) {
    switch(n) {
    case -3: return 1;
    case -2: return 2;
    default: return 0;
    case -1: return 3;
    case 0: return 4;
    case 2: return 5;
    case 3: return 6;
    }
}
static int swu(unsigned n) {
    switch(n) {
    case 0xfffffffeu: return 1;
    case 0xffffffffu: return 2;
    case 0x80000000u: return 3;
    case 0: return 4;
    }
    return 0;
}
static int swc(char c) {
    switch(c) {
    case -1: return 1;
    case 'a': return 2;
    case 127: return 3;
    case -128: return 4;
    }
    return 0;
}

/* addresses in static data */
static int table[8] = { 10, 11, 12, 13, 14, 15, 16, 17 };
static char str[] = "0123456789";
static struct pt pts[3] = { { 1, 2 }, { 3, 4 }, { 5, 6 } };
static int *p_mid = &table[4], *p_back = &table[4] - 1, *p_end = table + 8, *p_neg = (int *)((char *)&table[2] - 4);
static char *c_mid = &str[3], *c_lit = "literal" + 3, *c_none = 0;
static int *p_y = &pts[1].y, *p_x2 = &(pts + 2)->x;
static struct { char c; int *p; char d; char *s; short t; void *last; } packed_ptrs = { 1, &table[1], 2, str + 9, 3, &packed_ptrs };
static struct fns fn_table[] = { { next, slot, 1 }, { 0, 0, 2 }, { seven, slot, 3 } };
static int (*fn_list[])(void) = { next, seven, 0, next };
static const char *const names[] = { "zero", "one", str, 0, "four" };
static unsigned long addr_as_int = (unsigned long)&table[3], addr_plus = (unsigned long)table + 12;
static char escapes[] = "\0\1\2\7\10\11\12\13\14\15\33\37 !\"#\\\177\200\201\376\377";

/* folding against the run time */
enum {
    F1 = -7 / 2, F2 = -7 % 2, F3 = 7 >> 1, F4 = -7 >> 1, F5 = 1 << 30, F6 = (int)0x80000000u >> 31, F7 = (unsigned char)-1,
    F8 = (signed char)200, F9 = (short)0x18000, F10 = 3 > 2 ? 10 : 20, F11 = !5 + !0, F12 = ~0u > 0, F13 = -1 < 0u,
    F14 = (char)0x180 + 1, F15 = 0x7fffffff + 0, F16 = sizeof(long long) * 3, F17 = (int)3.99, F18 = (int)-3.99, F19 = (int)(0.1 + 0.2 < 0.3),
    F20 = 10 / 3 * 3 + 10 % 3, F21 = (5 & 3) | (5 ^ 3), F22 = 1 && 0 || 1, F23 = (unsigned)-1 / 2 == 0x7fffffff
};
static long long LF[] = { -7LL / 2, -7LL % 2, 1LL << 40, -1LL >> 1, 0x8000000000000000ULL >> 63, (long long)1e18, (long long)-1.5,
                          0xffffffffLL * 0xffffffffLL, 5000000000LL / 3, -5000000000LL % 7, (unsigned long long)-1 / 3 };
static double DF[] = { 1.0 / 3, 2.0 * 0.1, 1e308 * 10, -1.0 / 3 + 1, (double)(1LL << 53) + 1, 0.1f, (float)0.1, 1.0f / 3, 7 / 2, 7 / 2.0, (double)-0.0 };

int main(void) {
    volatile int m7 = -7, two = 2, one = 1, thirty = 30, i7 = 7, i0 = 0;
    volatile long long l7 = -7, l1 = 1, lbig = 5000000000LL;
    volatile double d1 = 1.0, d3 = 3.0, d01 = 0.1, d02 = 0.2;
    volatile unsigned u1 = 1;
    int i, j, x, *p, *q, a[8];
    long long ll;
    double d;
    struct pt pa[4], *pp;
    struct fns f = { next, slot, 5 }, *fp = &f;
    char buf[12];

    /* side effects inside operands, each once */
    for(i = 0; i < 16; i++) arr[i] = i;
    calls = 0;
    arr[next()] += i7 * 10;                     printf("%d %d %d\n", arr[1], arr[2], calls);
    *slot(3) *= 2;                              printf("%d %d\n", arr[3], calls);
    *slot(4) <<= two;                           printf("%d %d\n", arr[4], calls);
    (*slot(5))++;                               printf("%d %d\n", arr[5], calls);
    x = (*slot(6))--;                           printf("%d %d %d\n", x, arr[6], calls);
    ll = big(3) * next() + big(4);              printf("%lld %d\n", ll, calls);
    d = dbl(1.5) * next() + dbl(2.5) / big(2);  printf("%g %d\n", d, calls);
    arr[7] = arr[8] = arr[9] = next();          printf("%d %d %d\n", arr[7], arr[8], arr[9]);
    p = arr; q = arr + 10;
    *p++ = *q++;                                printf("%d %d %d\n", arr[0], (int)(p - arr), (int)(q - arr));
    *++p += q[-1];                              printf("%d %d %d\n", arr[2], (int)(p - arr), (int)(q - arr));
    i = 3;
    a[i++] = i7;                                printf("%d %d\n", a[3], i);
    a[i] = 1; a[i] <<= i;                       printf("%d\n", a[4]);
    for(i = 0; i < 4; i++) { pa[i].x = i; pa[i].y = -i; }
    pp = pa; i = 1;
    pp[i++].x += 10; (pp + i)->y -= 5; (*(pp + 3)).x *= 3;
    printf("%d %d %d %d\n", pa[1].x, pa[2].y, pa[3].x, i);
    printf("%d %d %d\n", f.f() > 0, *fp->g(3), (*fp->f)() - f.f());
    printf("%d %d %d %d\n", fn_table[2].f(), *fn_table[0].g(5), fn_list[1](), fn_table[1].f == 0);

    /* copies of every size */
    COPY(17); COPY(18); COPY(19); COPY(23); COPY(100); COPY(1001);
    printf("\n");

    /* calls with something already on the stack */
    printf("%d\n", 1 + v5(2, 3 + seven(), 4 * v5(1, 2, 3, 4, 5), seven() - v5(seven(), 1, 1, 1, 1), 6));
    printf("%lld\n", 1 + big(2) * (3 + mixl(4, seven(), big(5)) + (long long)mixd(1, 2.5, big(3), 1.5f)));
    printf("%g\n", 0.5 + dbl(2) * (dbl(3) + mixd(seven(), dbl(1.25), big(2) + 1, 0.5f) * (1 + v5(1, 1, 1, 1, seven()))));
    printf("%d %d %d\n", ack(2, 3), even(10), odd(7));
    for(i = -4; i < 5; i++) printf("%d", sw(i));
    printf(" %d%d%d%d%d", swu(0xfffffffeu), swu(0xffffffffu), swu(0x80000000u), swu(0), swu(5));
    printf(" %d%d%d%d%d\n", swc(-1), swc('a'), swc(127), swc(-128), swc(0));

    /* addresses in static data */
    printf("%d %d %d %d\n", *p_mid, *p_back, (int)(p_end - table), *p_neg);
    printf("%c %s %d %d %d\n", *c_mid, c_lit, c_none == 0, *p_y, *p_x2);
    printf("%d %d %d %c %d %d %d\n", packed_ptrs.c, *packed_ptrs.p, packed_ptrs.d, *packed_ptrs.s, packed_ptrs.t,
           packed_ptrs.last == &packed_ptrs, (int)sizeof(packed_ptrs));
    printf("%d %d %d %d\n", fn_table[0].n, fn_table[1].n, fn_table[2].n, fn_list[2] == 0);
    printf("%s %s %s %d %s\n", names[0], names[1], names[2], names[3] == 0, names[4]);
    printf("%d %d\n", *(int *)addr_as_int, *(int *)addr_plus);
    for(i = 0; i < (int)sizeof(escapes); i++) printf("%02x", (unsigned char)escapes[i]);
    printf(" %d\n", (int)sizeof(escapes));

    /* folded at compile time, and the same worked out when the program runs */
    printf("%d %d %d %d %d %d %d %d %d %d %d %d %d\n", F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12, F13);
    printf("%d %d %d %d %d %d %d %d %d %d\n", F14, F15, F16, F17, F18, F19, F20, F21, F22, F23);
    printf("%d %d %d %d %d %d %d %d\n", m7 / two, m7 % two, i7 >> one, m7 >> one, one << thirty, (int)(u1 << 31) >> 31,
           (unsigned char)-one, (signed char)(i7 + 193));
    for(i = 0; i < (int)(sizeof(LF) / sizeof(LF[0])); i++) printf("%lld ", LF[i]);
    printf("\n%lld %lld %lld %lld %llu %lld %lld\n", l7 / two, l7 % two, l1 << 40, -l1 >> 1, ((unsigned long long)l1 << 63) >> 63,
           lbig / 3, -lbig % 7);
    for(i = 0; i < (int)(sizeof(DF) / sizeof(DF[0])); i++) printf("%.17g ", DF[i]);
    d = d1 / d3;
    printf("\n%.17g ", d);
    d = d01 + d02;
    printf("%.17g %d\n", d, d == 0.1 + 0.2);
    /* an array as large as a frame usefully gets */
    {
        char large[70000];
        int big_local[5000];

        for(i = 0; i < 70000; i++) large[i] = (char)(i * 3);
        for(j = 0; j < 5000; j++) big_local[j] = j ^ 0x5a;
        memcpy(buf, large + 69990, 10);
        printf("%u %d %d\n", sum(large, 70000), big_local[4999], buf[9]);
    }
    return i0;
}
