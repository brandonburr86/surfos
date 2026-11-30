/* What the second review's fixes look like in the assembly. */

/* M1: an integer against a floating value that carries more than its type's precision goes into the x87's 80
   bits as it is; against an object it is rounded to the object's type first (stored and loaded again) */
int cmp_sum(float x, int i) { return x + 1.0f == i; }
int cmp_object(float x, int i) { return x == i; }
int cmp_constant(int i) { return i < 16777217.0f; }
int cmp_ull(double x, unsigned long long u) { return x * 2 < u; }
int cmp_cast(double x, long long q) { return (double)(x * 2) < q; }
int cmp_chosen(float x, int i) { return (1 ? x : x + 1.0f) == i; }

/* M2: after a prototype an old-style definition's float arrives as a float, and every call passes one;
   without a prototype it arrives as a double and is made a float where the function begins */
double proto_first(int, float, int);
double call_before(void) { return proto_first(1, 0.25f, 100); }
double proto_first(a, b, c) int a; float b; int c; { return a + b + c; }
double no_proto(a, b) int a; float b; { return a + b; }
double call_after(void) { return proto_first(1, 0.25f, 100) + no_proto(1, 0.25f); }
double promoted(double, int);
double promoted(x, c) float x; char c; { return x + c; }
float then_proto(x) float x; { return x; }
float then_proto(double);
float call_then(void) { return then_proto(0.5f); }

/* N1: 0.0 / 0.0 where the machine would work it out is the machine's NaN, a negative one; in static storage
   it is the one GCC's own arithmetic makes */
double nan_here(void) { return 0.0 / 0.0; }
double nan_static = 0.0 / 0.0, nan_minus = 0.0 / -0.0;

/* S1, S2 */
int ((doubled)) = 5;
char ((*(pointer_in)))[7];
struct own { char c; int * __attribute__((aligned(8))) p; } own = { 1, 0 };
