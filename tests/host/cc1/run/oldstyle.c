/* oldstyle: a prototype and an old-style definition of one function, the second review's M2.

   A prototype in sight before the definition: the definition's parameters arrive as the prototype says (a
   float as a float), when each has the prototype's type or the type the default promotions make of its own;
   every call, before the definition, after it and through a pointer, goes by the prototype. The definition
   first: a prototype after it must name the promoted types, and calls after it convert to those. GCC takes
   all of these so, and is the reference. (Not here: a static function declared and defined this way, which
   GCC 12 itself compiles with a caller and a callee that disagree.) */
int printf(const char *fmt, ...);
double g(int, float, int);
double before(void) { return g(1, 0.25f, 100); }
double g(a, b, c) int a; float b; int c; { return a + b + c; }
double (*gp)(int, float, int) = g;

int h1(int); int h1(c) char c; { return c; }
int h2(char); int h2(c) char c; { return c; }
double h3(double); double h3(x) float x; { return x; }
double h4(float); double h4(x) float x; { return x; }
int h5(short, unsigned char, float, char); int h5(s, u, x, c) short s; unsigned char u; float x; char c; { return s + u + (int)(x * 4) + c; }
float k1(x) float x; { return x * 2; }
float k1(double);
int k2(c, s) char c; short s; { return c + s; }
int k2(int, int);
struct pt { int x, y; };
int h6(struct pt, float, long long); int h6(p, x, q) struct pt p; float x; long long q; { return p.x + p.y + (int)x + (int)q; }
int h7(const int, int *const); int h7(a, p) int a; int *p; { return a + *p; }
long double h8(float, long double, float); long double h8(a, b, c) float a; long double b; float c; { return a + b + c; }
int h9(short); int h9(s) short s; { return s; }
int h10(unsigned short, signed char); int h10(u, c) unsigned short u; signed char c; { return u + c; }
float nodecl(x, y) float x; int y; { return x + y; }
int order(float, char, double, short); int order(d, c, b, a) short a; double b; char c; float d; { return (int)(d * 2) + c + (int)b + a; }

int main(void) {
    struct pt p = { 3, 4 }; int one = 1;
    double (*g2)(int, float, int) = g;
    printf("%g %g %g %g\n", before(), g(1, 0.25f, 100), gp(2, 0.5f, 200), g2(3, 0.75f, 300));
    printf("%d %d %.9g %.9g %d\n", h1(300), h2(300), h3(0.1), h4(0.1), h5(-3, 250, 1.75f, -5));
    printf("%g %d %d %d %Lg\n", (double)k1(1.5f), k2(65, -7), h6(p, 2.5f, (1LL << 40) | 9), h7(5, &one), h8(0.5f, 1.25L, 2.0f));
    printf("%d %d %g %d\n", h9(70000), h10(70000, 300), (double)nodecl(1.5f, 2), order(1.5f, 'a', 7.9, -2));
    return 0;
}
