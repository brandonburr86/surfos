/* cc1 oracle: more of the grammar: typedefs of functions and arrays, calls through every kind of designator,
   old-style and unprototyped functions, constants of every spelling */
int printf(const char *fmt, ...);
typedef int fn_t(int);
fn_t f1;
int f1(int x) { return x; }
typedef int arr_t[3];
arr_t g1 = { 1, 2, 3 }, g2;
_Static_assert(sizeof(arr_t) == 12, "a" "b");
struct s { int a; };
struct s mk(void) { struct s r = { 7 }; return r; }
int use(void) { return mk().a + (mk()).a; }
int (*fp)(int) = f1;
int (*fpa[2])(int) = { f1, &f1 };
int call2(void) { return (*fpa[1])(2) + fpa[0](1) + (***fp)(3) + (&f1)(4); }
static int vcalls; void v(void) { vcalls++; }
void (*vp)(void) = v;
void w(void) { vp(); (*vp)(); (void)0; (void)vp; }
enum e { A = 1, B };
enum e ge = B;
int sw(enum e x) { switch(x) { case A: return 1; case B: return 2; } return 0; }
const int ci = 3;
const char *const names[] = { "a", "b" };
int sum(const int *restrict p, int n) { int s = 0; for(int i = 0; i < n; i++) s += p[i]; return s; }
long double ld(long double x) { return x * 2.0L; }
unsigned long long big = 0xffffffffffffffffULL;
long long neg = -9223372036854775807LL - 1;
int cond(int a, int *p, char *q, void *vp2) { return (a ? p : 0) == 0 || (a ? vp2 : q) != 0 || (a ? 0 : q) != 0; }
struct list { struct list *next; int v; } nodes[3] = { { &nodes[1], 1 }, { &nodes[2], 2 }, { 0, 3 } };
union u { int i; char c[4]; } gu = { .c = { 1, 2, 3, 4 } };
char matrix[2][3] = { "ab", "cd" };
int idx(int i, int j) { return matrix[i][j] + i[matrix][j] + *(*(matrix + i) + j); }
int comma(int a) { int b = (a++, a + 1); for(a = 0, b = 1; a < 3; a++, b *= 2) ; return b; }
int shadow(int x) { { int x = 1; { int x = 2; (void)x; } (void)x; } return x; }
static int counter;
int *addr(void) { return &counter; }
int nested_ternary(int a) { return a < 0 ? -1 : a == 0 ? 0 : a < 10 ? 1 : 2; }
int bitops(unsigned a) { return (a >> 31) | ((a & 0xffu) << 8) | (~a & 1) | !!a; }
float fmix(int a, float b, double c) { return a + b * c - (float)c / a; }
int ptrcmp(char *a, char *b) { return a < b && a <= b && b > a && b >= a && a != b && !(a == b); }
void *vcast(int *p) { return (void *)(char *)(unsigned char *)p; }
int deref2(int **pp, int (*pa)[3], int *ap[3]) { return **pp + (*pa)[1] + *ap[2] + pa[1][2]; }
int sizes(void) { return sizeof(struct list) + sizeof nodes + sizeof(union u) + sizeof matrix[0] + sizeof(int (*)[3]); }
struct with_fn { int (*op)(int); struct { int (*inner)(void); } in; };
int call_members(struct with_fn *w) { return w->op(1) + (*w->op)(2) + w->in.inner() + (w->in.inner)(); }
int string_idx(int i) { return "hello"[i] + i["world"] + *("abc" + 1); }
int char_arith(char c) { return c - '0' + (c >= 'a' && c <= 'z' ? c - 'a' + 10 : 0); }
unsigned char uc_wrap(unsigned char c) { return c + 200; }
int goto_test(int n) { int s = 0; top: if(n <= 0) goto done; s += n--; goto top; done: return s; }
int do_while(int n) { do { n--; if(n == 5) continue; if(n == 2) break; } while(n > 0); return n; }
typedef struct { int x; } anon_t;
anon_t make_anon(int v) { anon_t a = { v }; return a; }
int use_anon(void) { anon_t a = make_anon(1), b; b = a; return b.x + make_anon(2).x; }
extern int ext_arr[];
int ext_use(void) { return ext_arr[2]; }
int ext_arr[5] = { 1, 2, 3 };
int after(void) { return sizeof ext_arr / sizeof ext_arr[0]; }
int k_and_r(a, b) int a, b; { return a + b; }
int unspec();
int unspec(int a, double b, char *c) { return a + (int)(b * 2) + c[0]; }
int call_unspec(void) { return unspec(1, 2.5, "x") + k_and_r(1, 2); }
double dconst[] = { 1e10, 1E-10, .5e1, 5.e-1, 0x1.0p+2, 1.0f, 1.0L };
int hexoct[] = { 0x7F, 0XaB, 017, 0, 1u, 1U, 1l, 1L, 1ul, 1UL };
char *multi = "a\tb\n" "c\\d" "\x41\x42" "\101\102";
int logical(int a, int b, int c) { return a && b || c && !a || (a || b) && (b || c); }
long long llops(long long a, int b) { a += b; a -= 1LL << 40; a *= -3; a /= b; a %= 1000; a <<= b & 7; a >>= 1; a &= ~7LL; a |= 1; a ^= b; a++; --a; return a; }

static int one(int x) { return x + 1; }
static int zero(void) { return 40; }
int main(void) {
    int a[3] = { 1, 2, 3 }, *ap[3] = { &a[0], &a[1], &a[2] }, *p = a, **pp = &p, m[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } };
    struct with_fn wf = { one, { zero } };
    unsigned i;

    printf("%d %d %d %d %d\n", f1(5), g1[2] + g2[0], use(), call2(), sw(A) + sw(B) * 10 + sw(ge) * 100);
    w();
    printf("%d %d %s %d %Lg %llu %lld\n", vcalls, ci, names[1], sum(a, 3), ld(1.25L), big, neg);
    printf("%d %d %d %d\n", cond(0, a, "q", a), nodes[0].next->next->v, gu.i, idx(1, 1));
    printf("%d %d %d %d %d\n", comma(1), shadow(9), *addr(), nested_ternary(-5) + nested_ternary(0) * 10 + nested_ternary(5) * 100 + nested_ternary(50) * 1000, bitops(0x80000101u));
    printf("%g %d %d %d\n", fmix(2, 1.5f, 2.5), ptrcmp(multi, multi + 1) | 2, vcast(a) == a, deref2(pp, m, ap));
    printf("%d %d %d %d %d\n", sizes(), call_members(&wf), string_idx(1), char_arith('7') + char_arith('c') * 100, uc_wrap(100));
    printf("%d %d %d %d %d %d\n", goto_test(10), do_while(9), use_anon(), ext_use(), after(), call_unspec());
    for(i = 0; i < sizeof(dconst) / sizeof(dconst[0]); i++) printf("%g ", dconst[i]);
    for(i = 0; i < sizeof(hexoct) / sizeof(hexoct[0]); i++) printf("%d ", hexoct[i]);
    printf("\n%s|%d %lld %lld\n", multi, logical(1, 0, 1) + logical(0, 0, 0) * 2 + logical(0, 1, 1) * 4, llops(123456789012345LL, 7), llops(-5, 3));
    return 0;
}
