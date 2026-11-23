/* calls: arguments and results of every kind, many at once and mixed, so that each lands where the
   System V ABI for the i386 puts it: on the stack from right to left, each in whole words, a long
   long and a double in two, a structure copied in; results in %eax, %edx:%eax, the x87 or the
   caller's own room. libsurf, which GCC compiled, is called the same way, and calls back. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

struct small { char a; short b; };
struct eight { int a, b; };
struct odd { char c[5]; };
struct large { long long ll; double d; char text[20]; int tail; };

static char ret_char(int v) { return (char)v; }
static signed char ret_schar(int v) { return (signed char)v; }
static unsigned char ret_uchar(int v) { return (unsigned char)v; }
static short ret_short(int v) { return (short)v; }
static unsigned short ret_ushort(int v) { return (unsigned short)v; }
static _Bool ret_bool(int v) { return v; }
static long long ret_ll(int hi, unsigned lo) { return (long long)hi * 4294967296ll + lo; }
static unsigned long long ret_ull(void) { return 0xFEDCBA9876543210ull; }
static float ret_float(int v) { return v / 4.0f; }
static double ret_double(int v) { return v / 8.0; }
static long double ret_ldouble(int v) { return v / 16.0L; }
static void *ret_ptr(void *p, int off) { return (char *)p + off; }
static struct small ret_small(int v) { struct small s; s.a = (char)v; s.b = (short)(v * 300); return s; }
static struct eight ret_eight(int v) { struct eight e; e.a = v; e.b = -v; return e; }
static struct odd ret_odd(const char *t) { struct odd o; memcpy(o.c, t, 5); return o; }
static struct large ret_large(int v) {
    struct large l;
    l.ll = (long long)v << 40;
    l.d = v + 0.5;
    strcpy(l.text, "a large result");
    l.tail = -v;
    return l;
}

/* each argument is told apart by a weight of its own */
static double mixed(char c, short s, int i, long long ll, float f, double d, unsigned char uc, long double ld, const char *text,
                    struct small sm, struct large lg, int last) {
    return c + s * 2.0 + i * 3.0 + (double)ll * 4.0 + f * 5.0 + d * 6.0 + uc * 7.0 + (double)ld * 8.0 + strlen(text) * 9.0 +
           sm.a * 10.0 + sm.b * 11.0 + (double)lg.ll * 12.0 + lg.d * 13.0 + lg.tail * 14.0 + last * 15.0;
}

static long long many_ints(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k, int l) {
    return a + 2ll * b + 3ll * c + 4ll * d + 5ll * e + 6ll * f + 7ll * g + 8ll * h + 9ll * i + 10ll * j + 11ll * k + 12ll * l;
}

static long long wide_between(char a, long long b, char c, long long d, char e) {
    return a + b * 10 + c * 100 + d * 1000 + e * 10000;
}

static double reals_between(int a, double b, int c, float d, long long e, double f) {
    return a + b * 2 + c * 4 + d * 8 + (double)e * 16 + f * 32;
}

/* a narrow argument arrives as its own type, whatever was in the rest of the word */
static int narrow(signed char a, unsigned char b, short c, unsigned short d) {
    return (a == -1) + (b == 255) * 2 + (c == -1) * 4 + (d == 65535) * 8;
}

static int depth(int n, long long carry, double weight) {
    char frame[40];
    memset(frame, n, sizeof(frame));
    if(n == 0) return (int)carry + (int)weight + frame[39];
    return depth(n - 1, carry + n, weight + 0.5) + frame[0] - n;
}

static int by_text(const void *a, const void *b) { return strcmp(a, b); }

int main(void) {
    struct small sm;
    struct eight e;
    struct odd o;
    struct large lg;
    char words[4][8] = { "delta", "alpha", "charlie", "bravo" };
    char out[40];
    int i, x = 0x7FFFFFFF;
    int *ip;

    printf("%d %d %d %d %d %d\n", ret_char(0x141), ret_schar(0x180), ret_uchar(0x1FF), ret_short(0x18000), ret_ushort(0x1FFFF),
           ret_bool(0x100));
    printf("%lld %llx %g %g %Lg\n", ret_ll(-2, 5), ret_ull(), (double)ret_float(3), ret_double(-5), ret_ldouble(8));
    ip = ret_ptr(&x, 0);
    printf("%d %d\n", *ip == x, (int)((char *)ret_ptr(words, 9) - (char *)words));
    sm = ret_small(7);
    e = ret_eight(-9);
    o = ret_odd("abcdefg");
    lg = ret_large(3);
    printf("%d %d | %d %d | %.5s | %lld %g %s %d\n", sm.a, sm.b, e.a, e.b, o.c, lg.ll, lg.d, lg.text, lg.tail);
    printf("%d %d %g\n", ret_eight(4).b, ret_large(2).tail, ret_large(6).d);

    printf("%.1f\n", mixed('A', -2, 3, 1ll << 33, 0.5f, -1.5, 200, 2.5L, "nine", sm, lg, -7));
    printf("%.1f\n", mixed(ret_char(-1), ret_short(-1), i = 2, ret_ll(0, 9), ret_float(2), ret_double(4), ret_uchar(1),
                           ret_ldouble(16), "", ret_small(1), ret_large(0), 1));
    printf("%lld\n", many_ints(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12));
    printf("%lld\n", wide_between(1, 20000000000ll, 3, -40000000000ll, 5));
    printf("%.2f\n", reals_between(1, 0.25, 2, 0.125f, 1ll << 40, -0.5));
    printf("%d %d\n", narrow((signed char)0xFFFFFF, (unsigned char)0x1FF, (short)0x2FFFF, (unsigned short)0x3FFFF),
           narrow(-1, 255, -1, 65535));
    printf("%d\n", depth(200, 1000, 0.25));

    /* libsurf's functions with this compiler's arguments, and its qsort() calling back */
    qsort(words, 4, sizeof(words[0]), by_text);
    printf("%s %s %s %s\n", words[0], words[1], words[2], words[3]);
    snprintf(out, sizeof(out), "%c%d%s%lld%.1f%u", 'x', -5, "mid", 1ll << 35, 2.5, 4000000000u);
    printf("%s %d %ld\n", out, abs(-17), labs(-100000l));
    printf("%d %d %d\n", (int)strlen(out), memcmp(out, "x-5", 3), atoi(out + 1));
    return 0;
}
