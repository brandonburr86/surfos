/* cc1 oracle: initialisers, for static and automatic objects */
int printf(const char *fmt, ...);

struct point { int x, y; };
struct line { struct point a, b; char tag[6]; };
struct mix { char c; short s; int i; long long ll; float f; double d; const char *p; int *ip; };
union u { int i; double d; char c[4]; };
struct deep { int a; struct { int b; struct { int c[2]; int d; } in; } mid; int e; };
struct bits { unsigned a : 3; int b : 5; unsigned c : 12; unsigned d : 1; };
struct an { int k; union { int i; float f; }; struct { char lo, hi; }; };

static int gi = 42, gj = -1, gz;
static int garr[] = { 1, 2, 3, 4, 5 };
static int gsparse[10] = { [2] = 20, [7] = 70, 71, [1] = 10 };
static int gpart[6] = { 1, 2 };
static char gs1[] = "abc", gs2[8] = "de", gs3[3] = "xyz", gs4[] = { 'h', 'i', 0 }, gs5[] = { "braced" };
static const char *gnames[] = { "one", "two", "three" };
static struct point gp = { 1, 2 }, gps[] = { { 3, 4 }, 5, 6, { .y = 8 } };
static struct line gl = { { 1, 2 }, { 3, 4 }, "tag" }, gl2 = { 1, 2, 3, 4, "t2" }, gl3 = { .b.y = 9, .tag = "z" };
static struct mix gm = { 'c', -2, 3, 4000000000LL, 1.5f, -2.25, "str", &gi };
static struct mix gm2 = { .d = 1e10, .ll = -1, .c = 7 };
static union u gu = { 0x41424344 }, gu2 = { .d = 1.0 }, gu3 = { .c = "ab" };
static struct deep gd = { 1, { 2, { { 3, 4 }, 5 } }, 6 }, gd2 = { 1, 2, 3, 4, 5, 6 }, gd3 = { .mid.in.c[1] = 7, 8, .e = 9 };
static int gm2d[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } }, gflat[2][3] = { 1, 2, 3, 4 }, gdes[3][2] = { [1] = { 5 }, [2][1] = 9 };
static struct bits gb = { 5, -3, 3000, 1 }, gb2 = { .c = 1 };
static struct an ga = { 1, { 2 }, { 3, 4 } }, ga2 = { .f = 1.0f, .hi = 9 };
static int *gptr = &garr[2], *gend = garr + 5;
static char *gmid = gs1 + 1;
static const char *gtail = "tail" + 2;
static int (*gf)(const char *, ...) = printf;
static struct point *gpp = &gps[1];
static int *gfield = &gl.b.x;
static long gaddr = (long)&gz;
static unsigned gsize = sizeof(garr) / sizeof(garr[0]);
static double gds[] = { 0.5, 1, -2, 1e3, 1.0 / 4, 3 * 0.25, (double)7, 1e-3 };
static float gfs[] = { 0.5f, 1, 2.5, 1.0f / 3 };
static long double gld = 1.25L;
static long long glls[] = { 1, -1, 0x123456789abcdefLL, 1LL << 40 };
static unsigned char gbytes[] = { 255, 256, -1, 'a' };
static short gshorts[3] = { 70000, -70000, 1 };
static _Bool gbools[] = { 0, 1, 5, 0.5 };
static struct { int n; const char *names[3]; struct point pts[2]; } gtable[] = {
    { 2, { "a", "b" }, { { 1, 2 }, { 3, 4 } } },
    { 1, { "c" } },
};
static struct point *gcl = &(struct point){ 11, 12 };
static int *gcla = (int[]){ 7, 8, 9 };

static int f(int x) { return x * 2; }

int main(void) {
    int i = 5, j = i + 1, arr[] = { 1, 2, 3 }, part[5] = { 1 }, sparse[6] = { [4] = f(2), [1] = j };
    char s1[] = "auto", s2[10] = "ab", s3[4] = "full";
    struct point p = { f(1), f(2) }, q = p, ps[2] = { { 1 }, { .y = 2 } };
    struct line l = { .b = { 7, 8 }, .tag = "x" };
    struct mix m = { .i = i, .p = s1 };
    union u u1 = { .c = { 1, 2 } };
    struct deep d = { 1, 2, 3, 4, 5, 6 }, d2 = { .mid = { 9 } };
    struct bits b = { 7, -1, 0xfff, 1 };
    int m2[2][2] = { { 1 }, { 3, 4 } };
    static int sl = 100, sarr[3] = { 9, 8 };
    static const char *sp = "static local";
    double dd[3] = { 1.5, i };
    struct point *cl = &(struct point){ i, j };
    int *cla = (int[4]){ 1, 2 };

    printf("%d %d %d\n", gi, gj, gz);
    for(i = 0; i < 5; i++) printf("%d ", garr[i]);
    for(i = 0; i < 10; i++) printf("%d ", gsparse[i]);
    for(i = 0; i < 6; i++) printf("%d ", gpart[i]);
    printf("\n%s %s %c%c%c %s %s %d %d %d %d %d\n", gs1, gs2, gs3[0], gs3[1], gs3[2], gs4, gs5, (int)sizeof(gs1), (int)sizeof(gs2),
           (int)sizeof(gs3), (int)sizeof(gs4), (int)sizeof(gs5));
    printf("%s %s %s %d\n", gnames[0], gnames[1], gnames[2], (int)(sizeof(gnames) / sizeof(gnames[0])));
    printf("%d %d", gp.x, gp.y);
    for(i = 0; i < 3; i++) printf(" %d,%d", gps[i].x, gps[i].y);
    printf(" %d\n", (int)sizeof(gps));
    printf("%d %d %d %d %s|%d %d %d %d %s|%d %d %d %d %s\n", gl.a.x, gl.a.y, gl.b.x, gl.b.y, gl.tag, gl2.a.x, gl2.a.y, gl2.b.x,
           gl2.b.y, gl2.tag, gl3.a.x, gl3.a.y, gl3.b.x, gl3.b.y, gl3.tag);
    printf("%c %d %d %lld %g %g %s %d\n", gm.c, gm.s, gm.i, gm.ll, gm.f, gm.d, gm.p, *gm.ip);
    printf("%d %d %d %lld %g %g %d %d\n", gm2.c, gm2.s, gm2.i, gm2.ll, gm2.f, gm2.d, gm2.p == 0, gm2.ip == 0);
    printf("%x %g %s\n", gu.i, gu2.d, gu3.c);
    printf("%d %d %d %d %d %d|", gd.a, gd.mid.b, gd.mid.in.c[0], gd.mid.in.c[1], gd.mid.in.d, gd.e);
    printf("%d %d %d %d %d %d|", gd2.a, gd2.mid.b, gd2.mid.in.c[0], gd2.mid.in.c[1], gd2.mid.in.d, gd2.e);
    printf("%d %d %d %d %d %d\n", gd3.a, gd3.mid.b, gd3.mid.in.c[0], gd3.mid.in.c[1], gd3.mid.in.d, gd3.e);
    for(i = 0; i < 2; i++) for(j = 0; j < 3; j++) printf("%d %d ", gm2d[i][j], gflat[i][j]);
    for(i = 0; i < 3; i++) for(j = 0; j < 2; j++) printf("%d ", gdes[i][j]);
    printf("\n%d %d %d %d %d %d\n", gb.a, gb.b, gb.c, gb.d, gb2.a, gb2.c);
    printf("%d %d %d %d %d %g %d\n", ga.k, ga.i, ga.lo, ga.hi, ga2.k, ga2.f, ga2.hi);
    printf("%d %d %c %s %d %d %d %d\n", *gptr, (int)(gend - garr), *gmid, gtail, gpp->x, *gfield, gaddr == (long)&gz, gsize);
    gf("%g %g %g %g %g %g %g %g\n", gds[0], gds[1], gds[2], gds[3], gds[4], gds[5], gds[6], gds[7]);
    printf("%g %g %g %g %g\n", gfs[0], gfs[1], gfs[2], gfs[3], (double)gld);
    printf("%lld %lld %llx %lld\n", glls[0], glls[1], glls[2], glls[3]);
    printf("%d %d %d %d %d %d %d\n", gbytes[0], gbytes[1], gbytes[2], gbytes[3], gshorts[0], gshorts[1], gshorts[2]);
    printf("%d %d %d %d\n", gbools[0], gbools[1], gbools[2], gbools[3]);
    printf("%d %s %s %d %d %d %d %s %d %d\n", gtable[0].n, gtable[0].names[0], gtable[0].names[1], gtable[0].names[2] == 0,
           gtable[0].pts[1].x, gtable[0].pts[1].y, gtable[1].n, gtable[1].names[0], gtable[1].pts[0].x, (int)sizeof(gtable));
    printf("%d %d %d %d %d\n", gcl->x, gcl->y, gcla[0], gcla[1], gcla[2]);

    printf("%d %d %d %d %d\n", arr[2], (int)sizeof(arr), part[0], part[1], part[4]);
    for(i = 0; i < 6; i++) printf("%d ", sparse[i]);
    printf("\n%s %s %d %c%c%c%c %d %d\n", s1, s2, s2[9], s3[0], s3[1], s3[2], s3[3], (int)sizeof(s1), (int)sizeof(s3));
    printf("%d %d %d %d %d %d %d %d\n", p.x, p.y, q.x, q.y, ps[0].x, ps[0].y, ps[1].x, ps[1].y);
    printf("%d %d %d %d %s %d\n", l.a.x, l.a.y, l.b.x, l.b.y, l.tag, l.tag[5]);
    printf("%d %d %d %lld %g %s\n", m.c, m.s, m.i, m.ll, m.d, m.p);
    printf("%d %d %d %d\n", u1.c[0], u1.c[1], u1.c[2], u1.c[3]);
    printf("%d %d %d %d %d %d|%d %d %d %d\n", d.a, d.mid.b, d.mid.in.c[0], d.mid.in.c[1], d.mid.in.d, d.e, d2.a, d2.mid.b,
           d2.mid.in.d, d2.e);
    printf("%d %d %d %d\n", b.a, b.b, b.c, b.d);
    printf("%d %d %d %d\n", m2[0][0], m2[0][1], m2[1][0], m2[1][1]);
    printf("%d %d %d %d %s\n", sl++, sarr[0], sarr[1], sarr[2], sp);
    printf("%g %g %g\n", dd[0], dd[1], dd[2]);
    printf("%d %d %d %d %d %d\n", cl->x, cl->y, cla[0], cla[1], cla[3], ((struct point){ 3, 4 }).y);
    printf("%d\n", (int)sizeof((char[]){ "sized" }));
    return 0;
}
