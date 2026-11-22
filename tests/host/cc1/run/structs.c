/* cc1 oracle: structures and unions */
int printf(const char *fmt, ...);
void *memcpy(void *d, const void *s, unsigned n);
void *malloc(unsigned n);
void free(void *p);

struct point { int x, y; };
struct rect { struct point a, b; const char *name; };
struct small { char c; };
struct odd { char a; short b; char c; int d; char e; };
struct big { int v[40]; double d; char tail[5]; };
struct mixed { char c; double d; long long ll; long double ld; short s; };
union val { int i; float f; unsigned char b[8]; long long ll; double d; };
struct node { int v; struct node *next; };
struct flex { int n; char data[]; };
struct anon { int kind; union { int i; double d; struct { short lo, hi; }; }; int after; };
typedef struct { unsigned char r, g, b; } rgb;

static struct point origin;
static struct rect unit = { { 0, 0 }, { 1, 1 }, "unit" };

static struct point mk(int x, int y) { struct point p; p.x = x; p.y = y; return p; }
static struct point add(struct point a, struct point b) { return mk(a.x + b.x, a.y + b.y); }
static int area(struct rect r) { return (r.b.x - r.a.x) * (r.b.y - r.a.y); }
static void grow(struct rect *r, int by) { r->a.x -= by; r->a.y -= by; r->b.x += by; r->b.y += by; }
static struct small one(char c) { struct small s; s.c = c; return s; }
static rgb blend(rgb a, rgb b) { rgb r; r.r = (a.r + b.r) / 2; r.g = (a.g + b.g) / 2; r.b = (a.b + b.b) / 2; return r; }

static struct big fill(int seed) {
    struct big b;
    int i;

    for(i = 0; i < 40; i++) b.v[i] = seed + i;
    b.d = seed * 0.5;
    memcpy(b.tail, "tail", 5);
    return b;
}

static int total(struct big b) {
    int i, s = 0;

    for(i = 0; i < 40; i++) s += b.v[i];
    b.v[0] = -1;                        /* the caller's copy stays */
    return s;
}

static int length(struct node *n) { int k = 0; for(; n; n = n->next) k++; return k; }

#define offsetof(t, m) __builtin_offsetof(t, m)

int main(void) {
    struct point p = { 3, 4 }, q, *pp = &p;
    struct rect r = { { 1, 2 }, { 5, 8 }, "r" }, r2;
    struct big b, b2;
    struct odd o = { 1, 2, 3, 4, 5 };
    struct mixed m;
    union val u;
    struct node n3 = { 3, 0 }, n2 = { 2, &n3 }, n1 = { 1, &n2 };
    struct flex *f;
    struct anon an;
    struct point arr[3] = { { 1, 2 }, { 3, 4 }, { 5, 6 } };
    rgb c1 = { 10, 20, 30 }, c2 = { 30, 40, 50 }, c3;
    int i;

    q = p;
    q.x += 10;
    printf("%d %d %d %d %d %d\n", p.x, p.y, q.x, q.y, pp->x, (*pp).y);
    q = add(p, mk(100, 200));
    printf("%d %d %d\n", q.x, q.y, add(q, q).x);
    printf("%d %d\n", mk(7, 8).y, add(mk(1, 2), mk(3, 4)).x);
    printf("%d %d %d\n", origin.x, unit.b.y, area(unit));
    r2 = r;
    grow(&r2, 1);
    printf("%d %d %s %d %d\n", area(r), area(r2), r2.name, r2.a.x, r.a.x);
    printf("%c %d\n", one('z').c, (int)sizeof(struct small));
    c3 = blend(c1, c2);
    printf("%d %d %d %d\n", c3.r, c3.g, c3.b, (int)sizeof(rgb));
    b = fill(100);
    b2 = b;
    b2.v[39] = 0;
    printf("%d %d %g %s %d %d\n", total(b), total(b2), b.d, b2.tail, b.v[0], fill(5).v[39]);
    printf("%d %d %d %d %d\n", o.a, o.b, o.c, o.d, o.e);
    /* layout: GCC's for i386 */
    printf("%d %d %d %d %d %d\n", (int)sizeof(struct odd), (int)sizeof(struct big), (int)sizeof(struct mixed),
           (int)sizeof(union val), (int)sizeof(struct anon), (int)sizeof(struct flex));
    printf("%d %d %d %d %d\n", (int)offsetof(struct odd, b), (int)offsetof(struct odd, d), (int)offsetof(struct odd, e),
           (int)offsetof(struct mixed, d), (int)offsetof(struct mixed, ll));
    printf("%d %d %d %d\n", (int)offsetof(struct mixed, ld), (int)offsetof(struct mixed, s), (int)offsetof(struct big, tail),
           (int)offsetof(struct rect, b.y));
    printf("%d %d %d\n", (int)offsetof(struct anon, d), (int)offsetof(struct anon, hi), (int)offsetof(struct anon, after));
    m.c = 1; m.d = 2.5; m.ll = 3; m.ld = 4.25; m.s = 5;
    printf("%d %g %d %g %d\n", m.c, m.d, (int)m.ll, (double)m.ld, m.s);
    /* unions share their bytes */
    u.ll = 0;
    u.i = 0x41424344;
    printf("%c%c%c%c %d\n", u.b[3], u.b[2], u.b[1], u.b[0], (int)u.ll);
    u.f = 1.0f;
    printf("%x\n", u.i);
    u.d = 1.0;
    printf("%x %x\n", (unsigned)(u.ll >> 32), (unsigned)u.ll);
    an.kind = 1; an.d = 0; an.lo = 7; an.hi = 9; an.after = 11;
    printf("%x %d %d\n", an.i, an.hi, an.after);
    /* lists, arrays of structures, pointers into them */
    printf("%d %d %d\n", length(&n1), n1.next->next->v, length(0));
    pp = arr;
    printf("%d %d %d ", pp[1].x, (pp + 2)->y, (int)(&arr[2] - pp)); printf("%d\n", (++pp)->x);
    arr[0] = arr[2];
    arr[1] = *pp;
    printf("%d %d %d\n", arr[0].x, arr[1].y, (int)sizeof(arr));
    f = malloc(sizeof(*f) + 6);
    f->n = 6;
    memcpy(f->data, "flexi", 6);
    printf("%d %s\n", f->n, f->data);
    free(f);
    /* a structure in a conditional, in a comma, assigned through */
    i = 1;
    q = i ? p : mk(0, 0);
    printf("%d %d\n", q.x, (i ? p : q).y);
    printf("%d ", (q = mk(5, 6)).x); printf("%d\n", (p, q).y);
    p = q = mk(21, 22);
    printf("%d %d\n", p.x, q.y);
    return 0;
}
