/* cc1's mixing test: the calls (see mix.h) */
#include "mix.h"

int common_int;

int the_callback(int a, struct s8 b, double c) { return a * 100 + b.a * 10 + b.b + (int)(c * 4); }

static void show_big(const char *what, struct big b) {
    int i, s = 0;

    for(i = 0; i < 25; i++) s += b.v[i] * (i + 1);
    printf("%s: %d %g %s\n", what, s, b.d, b.name);
}

int main(void) {
    struct s1 s1 = { 'a' };
    struct s2 s2 = { 1, 2 };
    struct s3 s3 = { { 1, 2, 3 } };
    struct s4 s4 = { 44 };
    struct s8 s8a = { 1, 2 }, s8b = { 30, 40 }, s8r;
    struct sd sd = { 1.25 };
    struct sf sf = { 2.5f };
    struct s12 s12 = { 12, 24.0 };
    struct sll sll = { 3, 0x123456789LL };
    struct sld sld = { 2, 10.5L, 4 };
    struct big big, big2;
    union un un;
    struct nest nest = { { 'n' }, { 5, 6 }, { 7.5 }, 'd', { { 'x', 'y', 'z' } } };
    struct bits bits = { 1, -2, 3, -4, 'e', 5 };
    struct bits2 bits2 = { 'a', -7, 100000, 2, 0x1122334455667788LL, 1 };
    int layout[32], mine[32], i, n = 0, same = 1;
    char text[] = "pointer";
    int keep1 = 11, keep2 = 22, keep3 = 33;

    printf("%d %d %d %d\n", f_schar(100, 100), f_schar(-100, -100), f_uchar(200, 100), f_char(-100, 100));
    printf("%d %d %d\n", f_short(300, 300), f_ushort(1, 2), f_short(-200, 100));
    printf("%d %u %ld %lu\n", f_int(-17, 5), f_uint(4000000000u, 7), f_long(-2000000000, 2000000000), f_ulong(0x80000000ul, 31));
    printf("%lld %llu\n", f_llong(-123456789012LL, 1000), f_ullong(0xffffffffffffffffULL, 10));
    printf("%d %d %s\n", f_bool(1, 0), f_bool(1, 1), (char *)f_ptr(text, 3));
    printf("%.9g %.17g %.20Lg\n", f_float(1.5f, 2.25f), f_double(1.0, 3.0), f_ldouble(1.0L / 3, 3.0L));
    printf("%.17g\n", f_mixed(-1, 0x100000002LL, 1.5f, -3, 2.25, 4.125L, 5, 250, -7, 0.5f));
    printf("%lld\n", f_many(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 2000000000));

    printf("%c %d %d %d\n", f_s1(s1).c, f_s2(s2).a, f_s2(s2).b, f_s3(s3).c[1]);
    s8r = f_s8(s8a, s8b);
    printf("%d %d %d %g %g\n", f_s4(s4).i, s8r.a, s8r.b, f_sd(sd).d, f_sf(sf).f);
    s12 = f_s12(s12, 3);
    sll = f_sll(sll);
    sld = f_sld(sld);
    printf("%d %g %lld %.20Lg %d\n", s12.a, s12.d, sll.ll, sld.ld, sld.s);
    for(i = 0; i < 25; i++) big.v[i] = i * i;
    big.d = 0.5;
    memset(big.name, 0, sizeof(big.name));
    big.name[0] = 'b'; big.name[1] = 'g';
    big2 = f_big(big, 7);
    show_big("big", big);
    show_big("big2", big2);
    show_big("big3", f_big2(3, big, 1.5, big2));
    show_big("big4", f_big(f_big(big, 1), 1));
    memset(&un, 0, sizeof(un));
    un.i = 41;
    un = f_un(un);
    printf("%d %c\n", un.i, un.c[8]);
    nest = f_nest(nest);
    printf("%c %d %g %c\n", nest.a.c, nest.b.b, nest.c.d, nest.d);
    bits = f_bits(bits);
    printf("%d %d %d %d %c %d\n", bits.a, bits.b, bits.c, bits.d, bits.e, bits.f);
    bits2 = f_bits2(bits2);
    printf("%c %d %d %d %llx %d\n", bits2.a, bits2.b, bits2.c, bits2.d, bits2.e, bits2.f);
    printf("%d %d %d\n", f_bits_ptr(&bits, &bits2), bits.c, bits2.b);

    printf("%g\n", f_va("idlLs", -5, 1.5, 0x200000000LL, 2.25L, "four"));
    printf("%g\n", f_va("81BDi", s8b, s1, big, sld, 9));
    printf("%g\n", f_va("uuddl", 4000000000u, 1u, 0.25, -0.5, -1LL));
    s8r = f_va_struct(3, s8a, s8b, s8r);
    printf("%d %d\n", s8r.a, s8r.b);

    f_layout(layout);
#define OFF(t, m) ((int)__builtin_offsetof(t, m))
    mine[n++] = sizeof(struct s1); mine[n++] = sizeof(struct s2); mine[n++] = sizeof(struct s3);
    mine[n++] = sizeof(struct s12); mine[n++] = OFF(struct s12, d);
    mine[n++] = sizeof(struct sll); mine[n++] = OFF(struct sll, ll);
    mine[n++] = sizeof(struct sld); mine[n++] = OFF(struct sld, ld); mine[n++] = OFF(struct sld, s);
    mine[n++] = sizeof(struct big); mine[n++] = OFF(struct big, d); mine[n++] = OFF(struct big, name);
    mine[n++] = sizeof(struct bits); mine[n++] = OFF(struct bits, e);
    mine[n++] = sizeof(struct bits2); mine[n++] = OFF(struct bits2, e);
    mine[n++] = sizeof(union un);
    mine[n++] = sizeof(struct nest); mine[n++] = OFF(struct nest, c); mine[n++] = OFF(struct nest, e);
    mine[n++] = sizeof(long double); mine[n++] = sizeof(long long); mine[n++] = sizeof(va_list);
    for(i = 0; i < n; i++) {
        printf("%d ", layout[i]);
        if(layout[i] != mine[i]) same = 0;
    }
    printf("%s\n", same && layout[n] == -1 ? "same layout" : "LAYOUT DIFFERS");

    printf("%d\n", f_callback(the_callback, 3));
    keep1 += f_keeps(3);
    printf("%d %d %d\n", keep1, keep2, keep3);
    common_int += shared_int;
    printf("%d %s %s %s %g %s\n", common_int, shared_names[0], shared_names[1], shared_names[2], shared_double, shared_text);
    printf("%d %d %d %d %c %d\n", shared_bits.a, shared_bits.b, shared_bits.c, shared_bits.d, shared_bits.e, shared_bits.f);
    return 0;
}
