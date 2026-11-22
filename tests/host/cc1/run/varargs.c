/* cc1 oracle: variable arguments */
int printf(const char *fmt, ...);
int vsnprintf(char *buf, unsigned n, const char *fmt, __builtin_va_list ap);

typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type)   __builtin_va_arg(ap, type)
#define va_end(ap)         __builtin_va_end(ap)
#define va_copy(d, s)      __builtin_va_copy(d, s)

struct pt { int x, y; };
struct big { char name[20]; double d; };

static int sum(int n, ...) {
    va_list ap;
    int s = 0;

    va_start(ap, n);
    while(n--) s += va_arg(ap, int);
    va_end(ap);
    return s;
}

static double mixed(const char *kinds, ...) {
    va_list ap;
    double r = 0;

    va_start(ap, kinds);
    for(; *kinds; kinds++) {
        switch(*kinds) {
        case 'i': r += va_arg(ap, int); break;
        case 'u': r += va_arg(ap, unsigned); break;
        case 'l': r += va_arg(ap, long long); break;
        case 'd': r += va_arg(ap, double); break;
        case 'L': r += va_arg(ap, long double); break;
        case 's': r += va_arg(ap, char *)[0]; break;
        case 'p': { struct pt p = va_arg(ap, struct pt); r += p.x * 100 + p.y; break; }
        case 'b': { struct big b = va_arg(ap, struct big); r += b.d + b.name[0]; break; }
        }
    }
    va_end(ap);
    return r;
}

static int twice(int n, ...) {
    va_list a, b;
    int s = 0, i;

    va_start(a, n);
    va_copy(b, a);
    for(i = 0; i < n; i++) s += va_arg(a, int);
    for(i = 0; i < n; i++) s += 10 * va_arg(b, int);
    va_end(a);
    va_end(b);
    return s;
}

static int vsum(int n, va_list ap) {
    int s = 0;

    while(n--) s += va_arg(ap, int);
    return s;
}

static int through(int n, ...) {
    va_list ap;
    int r;

    va_start(ap, n);
    r = vsum(n, ap);
    va_end(ap);
    return r;
}

static void say(char *buf, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, 64, fmt, ap);
    va_end(ap);
}

static struct pt pick(int which, struct pt a, ...) {
    va_list ap;
    struct pt r = a;

    va_start(ap, a);
    while(which--) r = va_arg(ap, struct pt);
    va_end(ap);
    return r;
}

int main(void) {
    struct pt p = { 3, 4 }, q = { 5, 6 };
    struct big b = { "big", 0.5 };
    char buf[64], c = 'c';
    short s = -7;
    float f = 1.5f;
    unsigned char uc = 200;

    printf("%d %d %d\n", sum(0), sum(3, 1, 2, 3), sum(6, -1, -2, -3, 100, 200, 300));
    printf("%g\n", mixed("idlLs", 1, 2.5, 30000000000LL, 4.25L, "A"));
    printf("%g\n", mixed("pibdu", p, 7, b, 0.125, 4000000000u));
    printf("%g\n", mixed("dddd", f, f * 2, (double)s, (double)uc));
    printf("%d %d\n", twice(3, 1, 2, 3), through(4, 10, 20, 30, 40));
    /* the default promotions */
    printf("%d %d %d %g %c\n", c, s, uc, f, c);
    say(buf, "%s=%d %c %g %lld", "x", 42, 'y', 0.5, 1LL << 40);
    printf("%s\n", buf);
    printf("%d %d\n", pick(0, p, q).x, pick(1, p, q).y);
    return 0;
}
