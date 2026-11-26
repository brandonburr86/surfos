/* cc1 oracle: what the first review found, each as it was reported (r1 ... r9 of its reproductions) and a
   little wider: long against unsigned int, arrays whose size the initialiser gives, packed bit-fields, a later
   initialiser taking a subobject over, a bit-field's value in arithmetic, pointers widened, addresses in
   constant expressions, (VOID), a volatile read for its own sake */
int printf(const char *fmt, ...);

struct P { int x, y; };
struct In { int b, d; };
struct S4 { struct In in; int tail; };
union U { int a; char b; };
struct B { unsigned c : 17; int s : 5; unsigned w : 32; };
struct K5 { char a : 5; char b : 5; char c : 5; int t; } __attribute__((packed));
struct K30 { char a : 3; int b : 30; int t; } __attribute__((packed));
struct K20 { int a : 20; } __attribute__((packed));
struct KM { char c; int a : 20; short s : 11; unsigned u : 32; char e : 1; } __attribute__((packed));
typedef void VOID;

static int m[][2] = { 1, 2, 3, 4 };
static struct P ps[] = { { 1, 2 }, 3, 4, 5, 6 };
static struct P pd[] = { [2].x = 1 };
static struct P pe[] = { [1] = { 1, 2 }, [3].y = 5 };
static char cs[][4] = { [1][0] = 'a' };
static int md[][2] = { { 1, 2 }, 3, 4, 5, 6 };
static int me[][3] = { 1, 2, 3, 4, [3][1] = 7, 8, 9 };
static struct S4 s4 = { .in.b = 5, .in = { .d = 6 }, 7 };
static struct S4 s4b = { .in = { 1, 2 }, .in.d = 9 };
static struct S4 s4c[2] = { [1] = { { 1, 2 }, 3 }, [1].in = { 4 }, [0].tail = 8, [0] = { .tail = 9 } };
static union U u1 = { .a = 0x11223344, .b = 5 };
static struct { union U u; struct P p; } su = { .u.b = 1, .p = { 2, 3 }, .u.a = 0x01020304, .p.y = 4 };
static char text[2][6] = { "abcde", [0] = "x", [1][2] = 'q' };
static struct K5 k5 = { 0, -1, 0, 0 };
static struct K30 k30 = { 0, -1, 0 };
static struct K20 k20 = { -2 };
static struct KM km = { 'c', -77777, -1000, 0xdeadbeefu, -1 };

static int a4[4], x;
static int dist = &a4[3] - &a4[1];
static int notnull = &x != 0, isnull = &x == 0, both = &a4[1] == &a4[1], lnot = !&x;
static int pick = &x ? 11 : 22, and = &x && &a4, or = 0 || &x;
static long long wide = (long long)(char *)0x80000000u;
static unsigned long long uwide = (unsigned long long)(int *)0xfffffff0u;

static int novoid(VOID) { return 7; }
static int guard(void) { int g = 7; int n[][2] = { 1, 2, 3, 4, 5, 6, 7, 8 }; return g + (int)sizeof n + n[3][1]; }
static void dump(const void *p, unsigned n) { const unsigned char *b = p; unsigned i; for(i = 0; i < n; i++) printf("%02x", b[i]); printf(" "); }

int main(void) {
    long l = -1;
    unsigned u = 2;
    unsigned long ul = 5;
    long long ll = -1;
    struct B s = { 5, -3, 7 };
    volatile int v = 3;
    char *p = (char *)0x80000000u;
    int i;

    /* long is no wider than unsigned int: the two meet in unsigned long */
    printf("%d %ld %d\n", l < u, l / u, l < sizeof(int));
    printf("%lu %lu %d %d\n", l % u, l >> u, (l ? l : u) > 0, (int)sizeof(l + u));
    l += u; printf("%ld ", l); l = -8; l /= u; printf("%ld ", l); l = -8; l >>= u; printf("%ld\n", l);
    printf("%d %d %d %d\n", ll < u, ll < ul, -1 < u, -1L < 1UL);
    /* the size an initialiser gives, however its elements are written */
    printf("%d %d %d %d %d %d %d\n", (int)sizeof m, (int)sizeof ps, (int)sizeof pd, (int)sizeof pe, (int)sizeof cs, (int)sizeof md, (int)sizeof me);
    printf("%d %d %d %d %d %d %d %d\n", m[1][1], ps[2].y, pd[2].x, pe[3].y, cs[1][0], md[2][1], me[3][2], me[4][0]);
    printf("%d\n", guard());
    {
        int am[][2] = { 1, 2, 3, 4, 5 };
        struct P ap[] = { [1].y = v, 6, 7 };

        printf("%d %d %d %d %d\n", (int)sizeof am, am[2][0], am[2][1], (int)sizeof ap, ap[2].x + ap[2].y + ap[1].y);
    }
    /* a later initialiser takes over */
    printf("%d %d %d | %d %d | %d %d %d %d %d %d\n", s4.in.b, s4.in.d, s4.tail, s4b.in.b, s4b.in.d, s4c[0].in.b, s4c[0].in.d, s4c[0].tail,
           s4c[1].in.b, s4c[1].in.d, s4c[1].tail);
    printf("%x %x %d %d %s %s\n", u1.a, su.u.a, su.p.x, su.p.y, text[0], text[1]);
    {
        struct S4 as = { .in.b = 5, .in = { .d = v }, 7 };
        union U au = { .a = 0x11223344, .b = 5 };
        struct S4 ac[2] = { [1] = { { v, 2 }, 3 }, [1].in = { 4 }, [0].tail = 8, [0] = { .tail = v } };

        printf("%d %d %d %x %d %d %d %d %d %d\n", as.in.b, as.in.d, as.tail, au.a, ac[0].in.b, ac[0].tail, ac[1].in.b, ac[1].in.d,
               ac[1].tail, ac[0].in.d);
    }
    /* packed bit-fields where GCC puts them */
    printf("%d %d %d %d ", (int)sizeof k5, (int)sizeof k30, (int)sizeof k20, (int)sizeof km);
    dump(&k5, sizeof k5); dump(&k30, sizeof k30); dump(&k20, sizeof k20); dump(&km, sizeof km);
    printf("\n%d %d %d %d %d %d %u %d\n", k5.b, k30.b, k20.a, km.c, km.a, km.s, km.u, km.e);
    {
        struct K30 a30 = { 3, 0x1fffffff, 9 };
        struct K20 a20 = { 0 };
        struct KM am = km;

        a30.b -= 1; a30.a++; a20.a = -300000; a20.a++; am.u++; am.a *= 2; am.s--; am.e = 0;
        printf("%d %d %d %d %u %d %d %d ", a30.a, a30.b, a30.t, a20.a, am.u, am.a, am.s, am.e);
        dump(&am, sizeof am);                   /* copied from a static object: its padding bits are zeroes */
        printf("\n");
    }
    /* what yields a bit-field's value is as wide as the field */
    printf("%d ", (s.c++) - 10 < 0); printf("%d ", (s.c = 3) - 10 < 0); printf("%d ", (0, s.c) - 10 < 0); printf("%d ", (s.c += 1) - 10 < 0);
    printf("%d ", (--s.c) - 10 < 0); printf("%d ", (s.w = 3) - 10 < 0); printf("%d ", (s.w++) - 10 < 0); printf("%d\n", (s.s = 1) - 10 < 0);
    /* a pointer widens as a signed number */
    printf("%llx %llx %llx %llx %d\n", (unsigned long long)p, (long long)p, wide, uwide, (long long)p < 0);
    /* addresses in constant expressions */
    printf("%d %d %d %d %d %d %d %d\n", dist, notnull, isnull, both, lnot, pick, and, or);
    printf("%d\n", novoid());
    /* read for the reading's sake */
    v;
    for(i = 0; i < 2; i++) v;
    printf("%d\n", v);
    return 0;
}
