/* struct_value: structures and unions as values: assigned, passed, returned (in the hidden place the
   caller gives), inside one another, in arrays, of every size from one byte to hundreds. */
#include <stdio.h>
#include <string.h>

struct one { char c; };
struct pair { int a, b; };
struct mixed { char c; short s; int i; long long ll; double d; };
struct big { int n; char text[100]; double d[10]; };
struct nest { struct pair p; struct one o; struct pair q[2]; };
union either { int i; double d; char bytes[12]; };
struct three { char a, b, c; };
struct fl { float x, y; };

static struct one make_one(int c) { struct one o; o.c = (char)c; return o; }
static struct pair make_pair(int a, int b) { struct pair p; p.a = a; p.b = b; return p; }
static struct pair swap(struct pair p) { int t = p.a; p.a = p.b; p.b = t; return p; }
static struct three make_three(int n) { struct three t; t.a = (char)n; t.b = (char)(n + 1); t.c = (char)(n + 2); return t; }
static struct fl make_fl(float x) { struct fl f; f.x = x; f.y = x * 2; return f; }

static struct mixed make_mixed(int n) {
    struct mixed m;
    m.c = (char)n;
    m.s = (short)(n * 100);
    m.i = n * 100000;
    m.ll = (long long)n * 10000000000ll;
    m.d = n * 0.5;
    return m;
}

static struct big make_big(int n) {
    struct big b;
    int i;
    b.n = n;
    for(i = 0; i < 100; i++) b.text[i] = (char)('a' + (i + n) % 26);
    for(i = 0; i < 10; i++) b.d[i] = n + i * 0.25;
    return b;
}

/* a structure is a copy: changing the argument changes nothing outside */
static int sum_big(struct big b) {
    int i, sum = b.n;
    for(i = 0; i < 100; i++) sum += b.text[i];
    for(i = 0; i < 10; i++) sum += (int)(b.d[i] * 4);
    b.n = -1;
    b.text[0] = 0;
    return sum;
}

static double use_mixed(int before, struct mixed m, int after) {
    return before + m.c + m.s + m.i + (double)m.ll + m.d + after;
}

static struct nest make_nest(int n) {
    struct nest x;
    x.p = make_pair(n, n + 1);
    x.o = make_one('A' + n);
    x.q[0] = swap(x.p);
    x.q[1] = make_pair(n * 10, n * 20);
    return x;
}

static union either as_int(int i) { union either e; memset(&e, 0, sizeof(e)); e.i = i; return e; }

static void show_pair(const char *what, struct pair p) { printf("%s: %d %d\n", what, p.a, p.b); }

int main(void) {
    struct pair p, q, r, arr[3];
    struct mixed m;
    struct big b, b2;
    struct nest n;
    struct three t;
    union either e;
    int i;

    p = make_pair(1, 2);
    q = p;
    q.a = 10;
    r = swap(q);
    show_pair("p", p);
    show_pair("q", q);
    show_pair("r", r);
    show_pair("swap(swap)", swap(swap(make_pair(7, 8))));
    printf("field of a result: %d %d\n", make_pair(5, 6).b, swap(p).a);
    p = q = r;
    show_pair("chain", p);

    printf("one: %c %d\n", make_one('x').c, (int)sizeof(struct one));
    t = make_three(65);
    printf("three: %c%c%c %d\n", t.a, t.b, t.c, (int)sizeof(t));
    printf("floats: %g %g\n", (double)make_fl(1.5f).x, (double)make_fl(1.5f).y);

    m = make_mixed(3);
    printf("mixed: %d %d %d %lld %g\n", m.c, m.s, m.i, m.ll, m.d);
    printf("mixed as an argument: %.1f\n", use_mixed(1000, m, 2000));
    printf("mixed made in place: %.1f\n", use_mixed(1, make_mixed(-2), 2));

    b = make_big(4);
    b2 = b;
    b2.text[99] = 0;
    printf("big: %d %.10s %g %d %d\n", b.n, b.text, b.d[9], sum_big(b), sum_big(make_big(5)));
    printf("big after the call: %d %c %d\n", b.n, b.text[0], (int)strlen(b2.text));
    printf("big copies: %d %d\n", memcmp(&b, &b2, sizeof(b)) != 0, b.text[99] != b2.text[99]);

    n = make_nest(2);
    printf("nest: %d %d %c %d %d %d %d\n", n.p.a, n.p.b, n.o.c, n.q[0].a, n.q[0].b, n.q[1].a, n.q[1].b);
    n.q[1] = n.q[0] = n.p;
    printf("nest: %d %d\n", n.q[1].a, n.q[1].b);

    for(i = 0; i < 3; i++) arr[i] = make_pair(i, i * i);
    arr[0] = arr[2];
    printf("array: %d %d %d %d\n", arr[0].a, arr[0].b, arr[1].b, arr[2].b);
    {
        struct pair *pp = &arr[1];
        *pp = swap(*pp);
        pp[1] = *pp;
        printf("pointer: %d %d %d %d\n", arr[1].a, arr[1].b, arr[2].a, arr[2].b);
    }
    e = as_int(0x41424344);
    printf("union: %x %c %d\n", (unsigned)e.i, e.bytes[0], (int)sizeof(e));
    e.d = 1.0;
    printf("union: %d\n", e.bytes[7]);
    /* a conditional and a comma give structures too */
    r = i > 0 ? make_pair(100, 200) : make_pair(300, 400);
    q = (i++, r);
    show_pair("conditional", q);
    return 0;
}
