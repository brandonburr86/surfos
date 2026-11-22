/* variadic: functions with a variable number of arguments, written here and called here: ints,
   the promotions (a char and a short arrive as int, a float as double), 64-bit numbers, pointers,
   structures by value, a list handed on and copied. */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

struct pt { int x, y; };
struct wide { char tag; double d; long long ll; };

static int sum_ints(int count, ...) {
    va_list ap;
    int sum = 0;

    va_start(ap, count);
    while(count-- > 0) sum += va_arg(ap, int);
    va_end(ap);
    return sum;
}

/* a format of its own: i int, l long long, d double, s string, c char, p struct pt, w struct wide, u unsigned */
static void show(const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    for(; *fmt; fmt++) {
        switch(*fmt) {
        case 'i': printf("[%d]", va_arg(ap, int)); break;
        case 'u': printf("[%u]", va_arg(ap, unsigned)); break;
        case 'l': printf("[%lld]", va_arg(ap, long long)); break;
        case 'd': printf("[%g]", va_arg(ap, double)); break;
        case 's': printf("[%s]", va_arg(ap, char *)); break;
        case 'c': printf("[%c]", va_arg(ap, int)); break;
        case 'p': { struct pt p = va_arg(ap, struct pt); printf("[%d,%d]", p.x, p.y); break; }
        case 'w': { struct wide w = va_arg(ap, struct wide); printf("[%c %g %lld]", w.tag, w.d, w.ll); break; }
        default: printf("?");
        }
    }
    va_end(ap);
    printf("\n");
}

static int vformat(char *out, size_t size, const char *fmt, va_list ap) {
    return vsnprintf(out, size, fmt, ap);
}

static int format(char *out, size_t size, const char *fmt, ...) {
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vformat(out, size, fmt, ap);
    va_end(ap);
    return n;
}

/* the list read twice: once to count, once to add */
static long long twice(int first, ...) {
    va_list ap, again;
    long long total = first;
    int n = 0, v;

    va_start(ap, first);
    va_copy(again, ap);
    while(va_arg(ap, int) != 0) n++;
    va_end(ap);
    while((v = va_arg(again, int)) != 0) total += (long long)v * n;
    va_end(again);
    return total;
}

static double mean(const char *label, int count, ...) {
    va_list ap;
    double sum = 0.0;
    int i;

    va_start(ap, count);
    for(i = 0; i < count; i++) sum = sum + va_arg(ap, double);
    va_end(ap);
    printf("%s of %d: ", label, count);
    return count ? sum / count : 0.0;
}

/* the fixed arguments are not ints: the list starts after a double and a structure */
static int after_wide(double first, struct pt p, ...) {
    va_list ap;
    int a, b;

    va_start(ap, p);
    a = va_arg(ap, int);
    b = va_arg(ap, int);
    va_end(ap);
    return (int)first + p.x + p.y + a * b;
}

int main(void) {
    char buf[64];
    char c = 'q';
    short s = -3;
    float f = 2.5f;
    unsigned char uc = 250;
    struct pt p = { 3, 4 };
    struct wide w = { 'W', 0.125, -5000000000ll };
    int n;

    printf("%d %d %d\n", sum_ints(0), sum_ints(1, 5), sum_ints(10, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10));
    show("iii", 1, -2, 2147483647);
    show("cisd", c, s, "text", f);
    show("lil", 1ll << 40, 7, -(1ll << 40));
    show("dld", 1.5, 123456789012ll, -0.25);
    show("pip", p, 99, p);
    show("wiw", w, -1, w);
    show("uuc", uc, 4000000000u, 'z');
    show("s", (char *)0 == 0 ? "null is 0" : "?");
    n = format(buf, sizeof(buf), "%d-%s-%c-%5.2f", 42, "mid", '!', 3.14159);
    printf("%s (%d)\n", buf, n);
    n = format(buf, 8, "%s", "longer than the buffer");
    printf("%s (%d)\n", buf, n);
    printf("%lld\n", twice(1000, 1, 2, 3, 4, 0));
    printf("%g\n", mean("mean", 4, 1.0, 2.0, 3.0, 6.0));
    printf("%g\n", mean("mean", 3, f, (double)s, 0.5f));
    printf("%d\n", after_wide(10.9, p, 6, 7));
    return 0;
}
