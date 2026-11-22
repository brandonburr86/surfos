/* cc1 oracle: bit-fields, laid out as GCC lays them */
int printf(const char *fmt, ...);
void *memset(void *p, int c, unsigned n);
int memcmp(const void *a, const void *b, unsigned n);

struct a { unsigned x : 3, y : 5, z : 8; };
struct b { int s : 4; unsigned u : 4; int t : 24; };
struct c { char c; int i : 4; char d; };
struct d { unsigned a : 20; unsigned b : 20; };
struct e { short s : 3; int i : 30; char ch : 2; };
struct f { char a : 4; char b : 6; short c : 10; int d : 1; };
struct g { unsigned a : 1; unsigned : 0; unsigned b : 1; };
struct h { unsigned a : 3; unsigned : 5; unsigned b : 3; char c; };
struct i { unsigned char a : 1, b : 7; unsigned short c : 9; _Bool f : 1; };
struct j { int a : 32; unsigned b : 32; int c : 1; };
struct k { char c; unsigned a : 12; short s; unsigned b : 9; };
enum color { RED, GREEN, BLUE };
struct l { enum color col : 2; unsigned n : 30; };
union m { unsigned all; struct { unsigned lo : 8, mid : 16, hi : 8; } p; };
struct n { long a : 5; unsigned long b : 27; unsigned short c : 16; unsigned char d : 8; };

static struct a ga = { 5, 17, 200 };
static struct b gb = { -3, 12, -100000 };
static struct k gk = { 'k', 0xabc, -2, 0x155 };

static void dump(const char *name, const void *p, unsigned n) {
    const unsigned char *b = p;
    unsigned i;

    printf("%s:%u:", name, n);
    for(i = 0; i < n; i++) printf("%02x", b[i]);
    printf("\n");
}

#define SHOW(type, ...) do { struct type v; memset(&v, 0, sizeof(v)); __VA_ARGS__; dump(#type, &v, sizeof(v)); } while(0)

int main(void) {
    struct a a;
    struct b b;
    struct j j;
    union m m;
    struct l l;
    int i;

    SHOW(a, v.x = 7; v.z = 0x81);
    SHOW(b, v.s = -1; v.t = 1);
    SHOW(c, v.c = 1; v.i = -1; v.d = 2);
    SHOW(d, v.a = 0xfffff; v.b = 0x80001);
    SHOW(e, v.s = -1; v.i = 1; v.ch = 1);
    SHOW(f, v.a = 1; v.b = 1; v.c = 1; v.d = -1);
    SHOW(g, v.a = 1; v.b = 1);
    SHOW(h, v.a = 7; v.b = 7; v.c = 0x55);
    SHOW(i, v.a = 1; v.b = 1; v.c = 0x101; v.f = 1);
    SHOW(j, v.a = -2; v.b = 3; v.c = -1);
    SHOW(k, v.c = 1; v.a = 0xfff; v.s = -1; v.b = 0x1ff);
    SHOW(l, v.col = BLUE; v.n = 1);
    SHOW(n, v.a = -1; v.b = 1; v.c = 0xffff; v.d = 0x81);
    dump("ga", &ga, sizeof(ga));
    dump("gb", &gb, sizeof(gb));
    dump("gk", &gk, sizeof(gk));

    printf("%d %d %d %d %d %d\n", ga.x, ga.y, ga.z, gb.s, gb.u, gb.t);
    a = ga;
    a.x = 9;                    /* only three bits of it */
    a.y += 20;
    a.z++;
    printf("%d %d %d\n", a.x, a.y, a.z);
    b.s = 7; b.u = 15; b.t = 0x7fffff;
    b.s++; b.u++; b.t++;
    printf("%d %d %d\n", b.s, b.u, b.t);
    b.s = -8; b.s--; b.u = 0; b.u--;
    printf("%d %d\n", b.s, b.u);
    i = (b.s = 100);            /* an assignment's value is the field's */
    printf("%d %d ", i, b.s); printf("%d\n", (b.u = 0x123));
    printf("%d ", a.x++); printf("%d ", a.x); printf("%d ", ++a.x); printf("%d\n", a.x--);
    b.t = -5; b.t *= 3; b.t >>= 1; b.t |= 1;
    b.u = 3; b.u <<= 3; b.u ^= 0xf;
    printf("%d %d\n", b.t, b.u);
    /* a bit-field narrower than int is an int in arithmetic */
    a.x = 1;
    printf("%d %d %d\n", a.x - 2 < 0, -a.x, (int)sizeof(a.x + 0));
    j.a = -1; j.b = 1; j.c = 1;
    printf("%d %d %d %d\n", j.a, j.b - 2 > 0, j.c, j.a < j.b);
    m.all = 0x11223344;
    m.p.mid = 0xbeef;
    printf("%x %x %x %x\n", m.all, m.p.lo, m.p.mid, m.p.hi);
    l.col = GREEN; l.n = 0x3fffffff;
    printf("%d %d %d\n", l.col == GREEN, l.col, l.n == 0x3fffffff);
    {
        struct i s = { 1, 100, 300, 1 }, *p = &s;
        struct a arr[2] = { { 1, 2, 3 }, { 4, 5, 6 } };

        p->b -= 60; p->c *= 2; p->f = 0; p->f = 7;
        printf("%d %d %d %d\n", p->a, p->b, p->c, p->f);
        printf("%d %d %d\n", arr[1].y, (arr + 1)->z, arr[0].x + arr[1].x);
        i = 1;
        arr[i].z = arr[i - 1].z + 250;
        printf("%d\n", arr[1].z);
    }
    return 0;
}
