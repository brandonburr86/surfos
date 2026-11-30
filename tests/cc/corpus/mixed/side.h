/* side.h: one side of the mixing test: its functions (MINE) and its test of the other side's (OTHER). main.c and
   other.gcc.c each include it once, with the two names swapped, so the two compilers are given the same work. */

#include <stdio.h>
#include <string.h>
#include "kinds.h"

/**** results of every kind ****/

char MINE(ret_char)(int v) { return (char)v; }
signed char MINE(ret_schar)(int v) { return (signed char)v; }
unsigned char MINE(ret_uchar)(int v) { return (unsigned char)v; }
short MINE(ret_short)(int v) { return (short)v; }
unsigned short MINE(ret_ushort)(int v) { return (unsigned short)v; }
int MINE(ret_int)(int v) { return v * 3; }
unsigned MINE(ret_unsigned)(int v) { return (unsigned)v * 3u; }
long MINE(ret_long)(int v) { return v * 30000l; }
_Bool MINE(ret_bool)(int v) { return v; }
long long MINE(ret_llong)(int v) { return (long long)v * 4294967297ll; }
unsigned long long MINE(ret_ullong)(int v) { return 0xF000000000000000ull + (unsigned)v; }
float MINE(ret_float)(int v) { return v / 4.0f; }
double MINE(ret_double)(int v) { return v / 8.0; }
long double MINE(ret_ldouble)(int v) { return v / 16.0L; }
const char *MINE(ret_pointer)(int v) { static const char text[] = "0123456789"; return text + v; }

struct s1 MINE(ret_s1)(int v) { struct s1 s; s.c = (char)v; return s; }
struct s2 MINE(ret_s2)(int v) { struct s2 s; s.a = (char)v; s.b = (char)(v + 1); return s; }
struct s3 MINE(ret_s3)(int v) { struct s3 s; s.a = (char)v; s.b = (char)(v + 1); s.c = (char)(v + 2); return s; }
struct s4 MINE(ret_s4)(int v) { struct s4 s; s.i = v * 1000; return s; }
struct s5 MINE(ret_s5)(int v) { struct s5 s; int i; for(i = 0; i < 5; i++) s.c[i] = (char)(v + i); return s; }
struct s8 MINE(ret_s8)(int v) { struct s8 s; s.a = v; s.b = -v; return s; }
struct sf MINE(ret_sf)(int v) { struct sf s; s.f = v / 2.0f; return s; }
struct sd MINE(ret_sd)(int v) { struct sd s; s.d = v / 4.0; return s; }
struct sld MINE(ret_sld)(int v) { struct sld s; s.ld = v / 8.0L; return s; }
struct sll MINE(ret_sll)(int v) { struct sll s; s.ll = (long long)v * 10000000000ll; return s; }

struct mix MINE(ret_mix)(int v) {
    struct mix m;
    m.c = (char)v;
    m.d = v + 0.5;
    m.s = (short)(v * 100);
    m.ll = (long long)v * 1099511627776ll;
    m.f = v * 0.25f;
    return m;
}

struct large MINE(ret_large)(int v) {
    struct large l;
    int i;
    l.head = v;
    for(i = 0; i < 59; i++) l.text[i] = (char)('a' + (v + i) % 26);
    l.text[59] = 0;
    l.mid = v * 1.5;
    l.tail = (long long)v * 1000000007ll;
    return l;
}

struct bits MINE(ret_bits)(int v) {
    struct bits b;
    b.a = (unsigned)v & 7;
    b.b = v % 16 - 8;
    b.c = (unsigned)(v * 37) & 0xFFF;
    b.d = (unsigned)v & 1;
    b.e = -(v * 5);
    return b;
}

struct bits_wide MINE(ret_bits_wide)(int v) {
    struct bits_wide w;
    w.tag = (char)('A' + v);
    w.x = (unsigned)v * 1000u;
    w.y = 0xFFFFFu - (unsigned)v;
    w.z = -(v % 8);
    return w;
}

/**** arguments of every kind ****/

long long MINE(take_ints)(char a, signed char b, unsigned char c, short d, unsigned short e, int f, unsigned g, long h, _Bool i) {
    return a + 2ll * b + 3ll * c + 4ll * d + 5ll * e + 6ll * f + 7ll * g + 8ll * h + 9ll * i;
}

double MINE(take_wide)(char a, long long b, short c, unsigned long long d, char e, double f, char g, long double h, float i) {
    double r = a;                               /* every term is exact, and so is the sum: no argument hides behind another */
    r = r + (double)(b >> 20) * 2 + (double)(b & 0xFFFFF) * 0.5;
    r = r + c * 3;
    r = r + (double)(d >> 44) * 4 + (double)(d & 0xFFFFF) * 0.25;
    r = r + e * 5;
    r = r + f * 6;
    r = r + g * 7;
    r = r + (double)h * 8;
    r = r + i * 9;
    return r;
}

double MINE(take_structs)(struct s1 a, int b, struct s3 c, struct s5 d, double e, struct mix f, struct large g, struct sld h, int last) {
    double r = a.c + b * 2;
    r = r + c.a * 3 + c.b * 4 + c.c * 5;
    r = r + d.c[0] * 6 + d.c[4] * 7;
    r = r + e * 8;
    r = r + f.c * 9 + f.d * 10 + f.s * 11 + (double)f.ll * 12 + f.f * 13;
    r = r + g.head * 14 + g.text[0] * 15 + g.text[58] * 16 + g.mid * 17 + (double)g.tail * 18;
    r = r + (double)h.ld * 19 + last * 20;
    return r;
}

int MINE(take_bits)(struct bits a, int between, struct bits_wide b) {
    return (int)a.a + 2 * a.b + 3 * (int)a.c + 4 * (int)a.d + 5 * a.e + 6 * between + 7 * b.tag + 8 * (int)b.x + 9 * (int)b.y + 10 * b.z;
}

struct bits MINE(change_bits)(struct bits b) {
    b.a ^= 5;
    b.b = -b.b;
    b.c += 1;
    b.d = !b.d;
    b.e -= 100;
    return b;
}

struct large MINE(change_large)(struct large l, int add) {
    l.head += add;
    l.text[0] = 'Z';
    l.mid *= 2;
    l.tail -= add;
    return l;
}

int MINE(take_pointers)(int *out, const struct mix *m, char **words, void *nothing) {
    *out = m->s + (int)strlen(words[1]);
    return (nothing == 0) + words[0][0];
}

/**** variable arguments ****/

int MINE(sum_list)(int count, ...) {
    va_list ap;
    int sum = 0;
    va_start(ap, count);
    while(count-- > 0) sum += va_arg(ap, int);
    va_end(ap);
    return sum;
}

/* i int, u unsigned, l long long, d double, L long double, p a string (its first character), s a struct s8, m a struct mix */
double MINE(weigh_va)(const char *kinds, va_list ap) {
    double sum = 0;
    int place = 1;
    for(; *kinds; kinds++, place++) {
        double v = 0;
        switch(*kinds) {
        case 'i': v = va_arg(ap, int); break;
        case 'u': v = va_arg(ap, unsigned); break;
        case 'l': v = (double)va_arg(ap, long long); break;
        case 'd': v = va_arg(ap, double); break;
        case 'L': v = (double)va_arg(ap, long double); break;
        case 'p': v = va_arg(ap, char *)[0]; break;
        case 's': { struct s8 s = va_arg(ap, struct s8); v = s.a * 2 + s.b; break; }
        case 'm': { struct mix m = va_arg(ap, struct mix); v = m.c + m.d + m.s + m.f; break; }
        }
        sum = sum + v * place;
    }
    return sum;
}

/* the list is read by the other side: a va_list crosses too */
double MINE(weigh_list)(const char *kinds, ...) {
    va_list ap;
    double r;
    va_start(ap, kinds);
    r = OTHER(weigh_va)(kinds, ap);
    va_end(ap);
    return r;
}

/**** pointers to functions ****/

static int MINE(cb_add)(int a, double b) { return a + (int)b; }
static int MINE(cb_mul)(int a, double b) { return (int)(a * b); }

int MINE(call_back)(callback f, int a, double b) { return f(a + 1, b * 2) + 1; }
callback MINE(give_callback)(int which) { return which ? MINE(cb_mul) : MINE(cb_add); }
struct large MINE(through)(maker f, int v) { struct large l = f(v + 1); l.head++; return l; }

/**** this side calls the other's ****/

void CHECK_NAME(void) {
    struct s1 a1 = OTHER(ret_s1)(65);
    struct s2 a2 = OTHER(ret_s2)(66);
    struct s3 a3 = OTHER(ret_s3)(67);
    struct s4 a4 = OTHER(ret_s4)(-4);
    struct s5 a5 = OTHER(ret_s5)(70);
    struct s8 a8 = OTHER(ret_s8)(8);
    struct sf af = OTHER(ret_sf)(3);
    struct sd ad = OTHER(ret_sd)(-3);
    struct sld ald = OTHER(ret_sld)(5);
    struct sll all = OTHER(ret_sll)(-7);
    struct mix m = OTHER(ret_mix)(6);
    struct large l = OTHER(ret_large)(3);
    struct bits b = OTHER(ret_bits)(77);
    struct bits_wide w = OTHER(ret_bits_wide)(5);
    char *words[] = { "first", "second" };
    int out = 0, got;

    printf(WHO ", integers: %d %d %d %d %d %d %u %ld %d\n", OTHER(ret_char)(0x141), OTHER(ret_schar)(0x180), OTHER(ret_uchar)(0x1FF),
           OTHER(ret_short)(0x18000), OTHER(ret_ushort)(0x1FFFF), OTHER(ret_int)(-7), OTHER(ret_unsigned)(-7), OTHER(ret_long)(-70000),
           OTHER(ret_bool)(0x100));
    printf(WHO ", wide: %lld %llx %g %g %Lg %s\n", OTHER(ret_llong)(-3), OTHER(ret_ullong)(9), (double)OTHER(ret_float)(3),
           OTHER(ret_double)(-5), OTHER(ret_ldouble)(8), OTHER(ret_pointer)(4));
    /* a result used where it comes back, without a variable */
    printf(WHO ", at once: %g %g %lld %d\n", OTHER(ret_double)(3) + OTHER(ret_float)(2), (double)(OTHER(ret_ldouble)(4) * 2),
           OTHER(ret_llong)(1) - OTHER(ret_llong)(2), OTHER(ret_char)(-1) < 0);
    printf(WHO ", small structures: %c | %c%c | %c%c%c | %d | %c%c | %d %d | %g | %g | %Lg | %lld\n", a1.c, a2.a, a2.b, a3.a, a3.b, a3.c,
           a4.i, a5.c[0], a5.c[4], a8.a, a8.b, (double)af.f, ad.d, ald.ld, all.ll);
    printf(WHO ", mix: %d %g %d %lld %g\n", m.c, m.d, m.s, m.ll, (double)m.f);
    printf(WHO ", large: %d %.12s %g %lld %d\n", l.head, l.text, l.mid, l.tail, (int)strlen(l.text));
    printf(WHO ", a member of a result: %lld %g %c\n", OTHER(ret_large)(9).tail, OTHER(ret_mix)(2).d, OTHER(ret_s5)(80).c[3]);
    printf(WHO ", bit-fields: %d %d %d %d %d | %c %d %d %d\n", (int)b.a, b.b, (int)b.c, (int)b.d, b.e, w.tag, (int)w.x, (int)w.y, w.z);

    printf(WHO ", integer arguments: %lld %lld\n", OTHER(take_ints)('A', -2, 250, -300, 60000, -70000, 4000000000u, -2000000000l, 1),
           OTHER(take_ints)(MINE(ret_char)(-1), MINE(ret_schar)(-128), MINE(ret_uchar)(255), MINE(ret_short)(-32768),
                            MINE(ret_ushort)(65535), 0x7FFFFFFF, 0xFFFFFFFFu, 0x7FFFFFFFl, 5));
    printf(WHO ", wide arguments: %.2f\n", OTHER(take_wide)('a', 1099511627783ll, -3, 0x8000000000012345ull, 'e', 0.25, 'g', 2.5L, 0.5f));
    printf(WHO ", structure arguments: %.2f\n",
           OTHER(take_structs)(MINE(ret_s1)(1), 2, MINE(ret_s3)(3), MINE(ret_s5)(5), 0.5, MINE(ret_mix)(7), MINE(ret_large)(8), MINE(ret_sld)(9), 10));
    printf(WHO ", bit-field arguments: %d\n", OTHER(take_bits)(MINE(ret_bits)(50), -6, MINE(ret_bits_wide)(3)));
    b = OTHER(change_bits)(MINE(ret_bits)(77));
    printf(WHO ", bit-fields there and back: %d %d %d %d %d\n", (int)b.a, b.b, (int)b.c, (int)b.d, b.e);
    l = OTHER(change_large)(MINE(ret_large)(5), 10);
    printf(WHO ", a large one there and back: %d %.6s %g %lld\n", l.head, l.text, l.mid, l.tail);
    got = OTHER(take_pointers)(&out, &m, words, 0);
    printf(WHO ", pointers: %d %d\n", got, out);

    printf(WHO ", a list: %d %d %d\n", OTHER(sum_list)(0), OTHER(sum_list)(1, -5), OTHER(sum_list)(8, 1, 2, 3, 4, 5, 6, 7, 8));
    printf(WHO ", a list of every kind: %.3f\n",
           OTHER(weigh_list)("iuldLpsmi", -7, 4000000000u, 1099511627776ll, 0.5, 2.25L, "xyz", MINE(ret_s8)(3), MINE(ret_mix)(2), 9));
    printf(WHO ", a list read on the other side: %.3f\n",
           MINE(weigh_list)("dLlis", 1.25, 8.5L, -1099511627776ll, 6, MINE(ret_s8)(-4)));
    printf(WHO ", the promotions in a list: %.3f\n", OTHER(weigh_list)("iiidd", (char)-3, (short)-300, (unsigned char)200, 1.5f, 0.25f));

    printf(WHO ", functions: %d %d %d %d\n", OTHER(call_back)(MINE(give_callback)(0), 5, 1.5), OTHER(call_back)(OTHER(give_callback)(1), 5, 1.5),
           OTHER(give_callback)(1)(3, 2.5), OTHER(give_callback)(0) == OTHER(give_callback)(0));
    l = OTHER(through)(MINE(ret_large), 4);
    printf(WHO ", a function that returns a structure, called there: %d %lld\n", l.head, l.tail);
}
