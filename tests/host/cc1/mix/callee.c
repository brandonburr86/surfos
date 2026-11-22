/* cc1's mixing test: the functions (see mix.h) */
#include "mix.h"

int shared_int = 1234;
const char *shared_names[3] = { "ab", "cde", "f" };
struct bits shared_bits = { 5, -20, 4000, -100, 'e', 9 };
double shared_double = 2.5;
int common_int;
char shared_text[] = "shared text";

signed char f_schar(signed char a, signed char b) { return a + b; }
unsigned char f_uchar(unsigned char a, unsigned char b) { return a + b; }
char f_char(char a, char b) { return a - b; }
short f_short(short a, short b) { return a * b; }
unsigned short f_ushort(unsigned short a, unsigned short b) { return a - b; }
int f_int(int a, int b) { return a / b + a % b; }
unsigned f_uint(unsigned a, unsigned b) { return a / b + a % b; }
long f_long(long a, long b) { return a - b; }
unsigned long f_ulong(unsigned long a, unsigned long b) { return a >> b; }
long long f_llong(long long a, long long b) { return a * b + a / b; }
unsigned long long f_ullong(unsigned long long a, unsigned long long b) { return a / b + a % b; }
_Bool f_bool(_Bool a, _Bool b) { return a ^ b; }
void *f_ptr(char *p, int n) { return p + n; }
float f_float(float a, float b) { return a * b + 0.5f; }
double f_double(double a, double b) { return a / b - 1; }
long double f_ldouble(long double a, long double b) { return a * b - a; }

double f_mixed(char a, long long b, float c, short d, double e, long double f, int g, unsigned char h, long long i, float j) {
    return a + b * 2 + c * 3 + d * 4 + e * 5 + f * 6 + g * 7 + h * 8 + i * 9 + j * 10;
}

long long f_many(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k, int l, int m) {
    return a + 2LL * b + 3LL * c + 4LL * d + 5LL * e + 6LL * f + 7LL * g + 8LL * h + 9LL * i + 10LL * j + 11LL * k + 12LL * l + 13LL * m;
}

struct s1 f_s1(struct s1 a) { a.c++; return a; }
struct s2 f_s2(struct s2 a) { struct s2 r; r.a = a.b; r.b = a.a; return r; }
struct s3 f_s3(struct s3 a) { a.c[1] = a.c[0] + a.c[2]; return a; }
struct s4 f_s4(struct s4 a) { a.i = -a.i; return a; }
struct s8 f_s8(struct s8 a, struct s8 b) { struct s8 r; r.a = a.a + b.a; r.b = a.b * b.b; return r; }
struct sd f_sd(struct sd a) { a.d *= 2; return a; }
struct sf f_sf(struct sf a) { a.f += 1; return a; }
struct s12 f_s12(struct s12 a, int k) { a.a += k; a.d /= k; return a; }
struct sll f_sll(struct sll a) { a.ll = a.ll * a.c; return a; }
struct sld f_sld(struct sld a) { a.ld = a.ld / a.s + a.c; return a; }

struct big f_big(struct big a, int k) {
    int i;

    for(i = 0; i < 25; i++) a.v[i] += k;
    a.d += k;
    a.name[0] = 'B';
    return a;
}

struct big f_big2(int k, struct big a, double d, struct big b) {
    int i;

    for(i = 0; i < 25; i++) a.v[i] = a.v[i] * k + b.v[24 - i];
    a.d = d + b.d;
    return a;
}

union un f_un(union un a) { a.c[8] = 'z'; a.i++; return a; }
struct nest f_nest(struct nest a) { a.a.c++; a.b.b = a.b.a; a.c.d = -a.c.d; a.d = a.e.c[2]; return a; }
struct bits f_bits(struct bits a) { a.a++; a.b = -a.b; a.c += 1000; a.d *= 2; a.e++; a.f ^= 15; return a; }
struct bits2 f_bits2(struct bits2 a) { a.b = -a.b; a.c = a.c * 3; a.d++; a.e = ~a.e; a.f++; return a; }
int f_bits_ptr(struct bits *a, struct bits2 *b) { a->c = b->c; b->b = a->b; return a->a + a->d + b->d + b->f; }

double f_va(const char *kinds, ...) {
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
        case 's': r += strlen(va_arg(ap, char *)); break;
        case '8': { struct s8 s = va_arg(ap, struct s8); r += s.a - s.b; break; }
        case '1': { struct s1 s = va_arg(ap, struct s1); r += s.c; break; }
        case 'B': { struct big s = va_arg(ap, struct big); r += s.v[24] + s.d; break; }
        case 'D': { struct sld s = va_arg(ap, struct sld); r += s.ld + s.s; break; }
        }
    }
    va_end(ap);
    return r;
}

struct s8 f_va_struct(int n, ...) {
    va_list ap;
    struct s8 r = { 0, 0 }, s;

    va_start(ap, n);
    while(n--) {
        s = va_arg(ap, struct s8);
        r.a += s.a;
        r.b += s.b;
    }
    va_end(ap);
    return r;
}

#define OFF(t, m) ((int)__builtin_offsetof(t, m))
void f_layout(int *out) {
    int n = 0;

    out[n++] = sizeof(struct s1); out[n++] = sizeof(struct s2); out[n++] = sizeof(struct s3);
    out[n++] = sizeof(struct s12); out[n++] = OFF(struct s12, d);
    out[n++] = sizeof(struct sll); out[n++] = OFF(struct sll, ll);
    out[n++] = sizeof(struct sld); out[n++] = OFF(struct sld, ld); out[n++] = OFF(struct sld, s);
    out[n++] = sizeof(struct big); out[n++] = OFF(struct big, d); out[n++] = OFF(struct big, name);
    out[n++] = sizeof(struct bits); out[n++] = OFF(struct bits, e);
    out[n++] = sizeof(struct bits2); out[n++] = OFF(struct bits2, e);
    out[n++] = sizeof(union un);
    out[n++] = sizeof(struct nest); out[n++] = OFF(struct nest, c); out[n++] = OFF(struct nest, e);
    out[n++] = sizeof(long double); out[n++] = sizeof(long long); out[n++] = sizeof(va_list);
    out[n] = -1;
}

int f_callback(cb_t cb, int n) {
    struct s8 s = { n, n * 2 };
    int r = cb(n, s, n * 0.5) + the_callback(1, s, 2.0);

    return r + cb(-n, s, 1.25);
}

/* uses what registers it can, so that a caller who counted on any of them finds out */
int f_keeps(int a) {
    int i, r = 0;
    char buf[64];

    memset(buf, a, sizeof(buf));
    for(i = 0; i < 64; i++) r += buf[i] * (i % 7);
    return r;
}
