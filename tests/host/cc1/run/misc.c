/* cc1 oracle: the rest of the language */
int printf(const char *fmt, ...);
int puts(const char *s);
unsigned strlen(const char *s);

typedef int word;
typedef word row[4];
typedef struct item item;
struct item { word w; item *next; };
typedef int (*binop)(int, int);
enum { ZERO, ONE, TWO, TEN = 10, ELEVEN, NEG = -5, AFTER };
enum big { TOP = 0x80000000u, MID = 5 };
enum sign { MINUS = -1, PLUS = 1 };

static int counter(void) { static int n; return ++n; }
static int outer = 1;
static const int limit = 3;
extern int later;
int later = 77;
int tentative;
int tentative;
static int fwd(int);
static int fwd(int x) { return x + 1; }

/* an old-style definition */
static int old(a, b, f)
int a;
char b;
float f;
{
    return a + b + (int)(f * 2);
}

static int unspecified();
static int unspecified(int a, int b) { return a * b; }

static inline int twice(int x) { return 2 * x; }
inline int also_extern(int x) { return x + 200; }
extern int also_extern(int x);                          /* inline, and with this an external definition too */
static void none(void) { return; }
static const char *me(void) { return __func__; }
static _Bool truth(int x) { return x; }
static int shadow(int outer) { { int outer = 5; outer++; } return outer; }
static int many(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j) { return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h + 9 * i + 10 * j; }
static char second(const char s[]) { return s[1]; }
static int first(int a[3]) { return (int)sizeof(a) + a[0]; }
static int call(binop f) { return f(6, 7); }
static int times(int a, int b) { return a * b; }

static unsigned long hash(const char *s) {
    unsigned long h = 5381;

    while(*s) h = h * 33 ^ (unsigned char)*s++;
    return h;
}

int main(void) {
    row r = { 1, 2, 3, 4 };
    item a = { 1, 0 }, b = { 2, &a };
    int i, n = 0;
    char buf[sizeof(row) * 2 + 1];
    const char *s = "con" "cat" "enated";
    volatile int v = 3;
    register int reg = 4;
    unsigned char bytes[] = "\x41\102\n\t\\\"\'\0tail";

    counter(); counter(); printf("%d\n", counter());
    printf("%d %d %d %d %d %d %d\n", ZERO, TWO, TEN, ELEVEN, NEG, AFTER, (int)sizeof(enum big));
    printf("%d %d %d %d\n", TOP > 0, MID - 6 < 0, (enum sign)MINUS < 0, (enum big)MID - 6 > 0);
    printf("%d %d %d %d\n", outer, limit, later, tentative);
    printf("%d %d %d %d\n", fwd(1), old(1, 2, 1.5), unspecified(6, 7), twice(21));
    printf("%d\n", also_extern(1));
    none();
    printf("%s %d %d %d\n", me(), truth(256), truth(0), shadow(9));
    printf("%d %c %d %d\n", many(1, 2, 3, 4, 5, 6, 7, 8, 9, 10), second("xyz"), first(r), call(times));
    printf("%d %d %d %d\n", (int)sizeof(r), (int)sizeof(buf), (int)sizeof(item), (int)sizeof(bytes));
    printf("%d %d %d %d\n", (int)sizeof(char), (int)sizeof(short), (int)sizeof(long), (int)sizeof(void *));
    printf("%d %d %d %d\n", (int)sizeof(float), (int)sizeof(double), (int)sizeof(long double), (int)sizeof(long long));
    printf("%d %d %d\n", (int)sizeof r / (int)sizeof r[0], (int)sizeof(int[3][5]), (int)sizeof(struct { char c; long double d; }));
    printf("%s %u %lu\n", s, strlen(s), hash(s));
    printf("%d %d %d %d %d %d %d %d\n", bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], bytes[6], bytes[7]);
    printf("%d %d %d\n", b.next->w, v + reg, (i = 3, i * 2));
    /* scopes */
    {
        int i = 10;
        { int i = 20; n += i; }
        n += i;
        for(int i = 0; i < 3; i++) n += i;
        for(int i = 100, j = 2; j; j--) n += i;
    }
    printf("%d\n", n);
    /* a declaration after a statement, a struct of the block's own */
    n = 1;
    struct local { int a, b; } loc = { n, n + 1 };
    enum { INNER = 40 };
    typedef unsigned char byte;
    byte by = 300;
    printf("%d %d %d %d\n", loc.a, loc.b, INNER, by);
    /* casts and conditionals of mixed types */
    printf("%d %u %d\n", -1 > 0u, 1 ? -1 : 0u, (char)-1 < (unsigned char)1);
    printf("%g %g\n", 1 ? 1 : 2.5, 0 ? 1 : 2.5f);
    printf("%d %d\n", (int)sizeof(1 ? (char)1 : (short)2), (int)sizeof(1 ? 1 : 2LL));
    printf("%s %s\n", 1 ? "yes" : (char *)0, 0 ? (void *)0 : "no");
    /* character constants and escapes */
    printf("%d %d %d %d %d %d\n", 'a', '\0', '\\', '\'', '\x7f', '\a');
    puts("tab\there \"quoted\" back\\slash");
    /* the comma, sizeof without evaluation */
    i = 1;
    n = (i++, i++, i);
    printf("%d %d %d\n", n, (int)sizeof(i++), i);
    return 0;
}
