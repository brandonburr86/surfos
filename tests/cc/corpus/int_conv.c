/* int_conv: the integer types and what turns one into another: sizes, char's sign, sign and zero
   extension, truncation, the promotions an expression makes, _Bool, enums, pointers as numbers. */
#include <stdio.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

enum small { A, B, C };
enum wide { NEG = -5, BIG = 0x7FFFFFFF };

static signed char sc_of(int v) { return (signed char)v; }
static unsigned char uc_of(int v) { return (unsigned char)v; }
static short ss_of(int v) { return (short)v; }
static unsigned short us_of(int v) { return (unsigned short)v; }
static _Bool bool_of(int v) { return v; }

int main(void) {
    char c;
    signed char sc;
    unsigned char uc, ua, ub;
    short s;
    unsigned short us;
    int i;
    unsigned u;
    long l;
    unsigned long ul;
    long long ll;
    unsigned long long ull;
    _Bool flag;
    static const int v[] = { 0, 1, 127, 128, 255, 256, 32767, 32768, 65535, 65536, -1, -128, -129, -32768, -32769, 0x12345678 };
    int k;

    printf("sizes: %d %d %d %d %d %d %d %d\n", (int)sizeof(char), (int)sizeof(short), (int)sizeof(int), (int)sizeof(long),
           (int)sizeof(long long), (int)sizeof(void *), (int)sizeof(_Bool), (int)sizeof(enum small));
    printf("sizes: %d %d %d %d %d\n", (int)sizeof(size_t), (int)sizeof(ptrdiff_t), (int)sizeof(intptr_t), (int)sizeof('a'),
           (int)sizeof(enum wide));
    printf("limits: %d %d %d %d %d %d %u\n", CHAR_MIN, CHAR_MAX, SCHAR_MIN, UCHAR_MAX, SHRT_MIN, SHRT_MAX, USHRT_MAX);
    printf("limits: %ld %ld %lu %lld %lld %llu\n", LONG_MIN, LONG_MAX, ULONG_MAX, LLONG_MIN, LLONG_MAX, ULLONG_MAX);

    /* char is signed here */
    c = (char)0x80;
    printf("char: %d %d %d\n", c, c < 0, (char)-1 < 0);
    c = 'A';
    printf("char: %d %c %d %d\n", c, c + 1, '\n', '\0');

    /* into the small types and out again */
    for(k = 0; k < (int)(sizeof(v) / sizeof(v[0])); k++) {
        sc = sc_of(v[k]);
        uc = uc_of(v[k]);
        s = ss_of(v[k]);
        us = us_of(v[k]);
        flag = bool_of(v[k]);
        printf("%11d: %4d %3d %6d %5d %d\n", v[k], sc, uc, s, us, flag);
    }

    /* the promotions: small types are worked on as int */
    ua = 200;
    ub = 100;
    uc = ua + ub;
    printf("promotion: %d %d %d %d\n", ua + ub, uc, (unsigned char)(ua + ub) == 44, ua * ub);
    sc = 127;
    sc = sc + 1;
    printf("promotion: %d\n", sc);
    us = 65535;
    printf("promotion: %d %d %u\n", us + 1, (unsigned short)(us + 1), (unsigned)us * us);
    uc = 0;
    uc--;
    us = 0;
    us--;
    printf("wrap: %d %d\n", uc, us);
    s = -1;
    us = (unsigned short)s;
    u = (unsigned)s;
    printf("sign: %d %u %u %u\n", s, us, u, (unsigned)(unsigned short)s);
    uc = ~0;
    printf("not: %d %d %d\n", ~uc, (unsigned char)~uc, ~(unsigned char)0x0F);
    uc = 0x80;
    printf("shift: %d %d %d\n", uc << 1, (unsigned char)(uc << 1), uc >> 7);
    sc = -128;
    printf("shift: %d %d\n", sc >> 1, sc >> 7);

    /* between int, long and long long */
    i = -2;
    u = (unsigned)i;
    l = i;
    ul = (unsigned long)i;
    ll = i;
    ull = (unsigned long long)i;
    printf("widen: %u %ld %lu %lld %llu\n", u, l, ul, ll, ull);
    u = 0xFFFFFFFEu;
    ll = u;
    ull = u;
    printf("widen: %lld %llu %lld\n", ll, ull, (long long)(int)u);
    ll = 0x123456789ABCDEF0ll;
    printf("narrow: %x %x %x %x\n", (unsigned)(int)ll, (unsigned)(unsigned short)ll, (unsigned)(unsigned char)ll, (unsigned)(ll >> 32));
    ull = 0x8000000000000000ull;
    printf("narrow: %d %d %d\n", (int)ull, (int)(ull >> 32), (int)(ull >> 63));

    /* the usual arithmetic conversions */
    i = -1;
    u = 1;
    ll = -1;
    printf("usual: %d %d %d %d\n", i < u, ll < u, (long long)i < (long long)u, i < (long long)u);
    printf("usual: %llu %lld\n", u + ull, i + ll);
    printf("usual: %d %d\n", (int)sizeof(i + ll), (int)sizeof(c + c));

    /* _Bool is 0 or 1 */
    flag = 256;
    printf("bool: %d", flag);
    flag = 0.5;
    printf(" %d", flag);
    flag = (_Bool)&i;
    printf(" %d", flag);
    flag = -1;
    flag++;
    printf(" %d %d\n", flag, !flag);

    /* enums are ints */
    printf("enum: %d %d %d %d %d\n", A, C, NEG, BIG, B + C * 2);

    /* a pointer as a number and back */
    {
        int object = 77, *p = &object;
        uintptr_t n = (uintptr_t)p;
        int *q = (int *)n;
        printf("pointer: %d %d %d\n", *q, q == p, (int)((char *)(p + 1) - (char *)p));
    }
    return 0;
}
