/* kept expectation: calls, arguments of every class, the stack kept 16-aligned */
struct pair { int a, b; };
struct wide { double d; char c[20]; };
int f0(void);
int f1(int a);
int f5(int a, int b, int c, int d, int e);
double fd(double a, float b, long double c);
long long fl(long long a, char b);
struct pair fp(struct pair p, int n);
struct wide fw(struct wide w);
void fv(const char *fmt, ...);
int (*pick(int n))(int);

int direct(int a) { return f0() + f1(a) + f5(a, 2, 3, 4, 5); }
int nested(int a) { return f1(f1(a) + f5(f0(), a, f1(2), 3, f0())); }
double floats(double a, float b) { return fd(a, b, a * b) + fd(1, 2, 3); }
long long longs(long long a) { return fl(a, 'x') + fl(1, 2); }
int structs(struct pair p, struct wide *w) { *w = fw(*w); return fp(p, 3).a + fp(fp(p, 1), 2).b; }
void variadic(char c, short s, float f, long long l) { fv("x", c, s, f, l, "str", 1.5, (struct pair){ 1, 2 }); }
int indirect(int (*f)(int), int n) { return f(n) + (*f)(n) + pick(n)(n); }
struct pair result(int a) { struct pair p; p.a = a; p.b = -a; return p; }
static int local(int a) { return a + 1; }
int uses(int a) { return local(a) + local(local(a)); }
inline int only_here(int a) { return a + 1; }           /* an inline definition is this file's own: no .globl */
inline int external(int a) { return a + 2; }
extern int external(int a);                             /* with this it is an external definition after all */
int inlines(int a) { return only_here(a) + external(a); }
