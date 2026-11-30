/* blockfn: a function declared again inside a block, the third review's first item.

   "double k();" in a block, with a prototype of k in sight (at file scope, or in an enclosing block, before
   k's definition or after it), declares k with the composite of the two types (C99 6.2.7p4): the prototype
   goes on converting the arguments. Each call below passes an int where a double or a long long is wanted. */
int printf(const char *fmt, ...);
double k(double x) { return x * 2; }
long long h(long long v) { return v + 1; }
double late(double);
long long late2(long long);
static double st(double x) { return x + 0.5; }
int first(void) {
    double k(); long long h();
    printf("%g %lld\n", k(1), h(2));
    return 0;
}
int second(void) {
    double late(); long long late2(); double st();
    printf("%g %lld %g\n", late(1), late2(2), st(4));
    return 0;
}
double nested(void) { double k2(double); { double k2(); { double k2(); return k2(1); } } }
double k2(double x) { return x * 2; }
double shadow(void) { double k(); { int z = 1; { double k(); return k(z); } } }
double twice(void) { double k(double); double k(); double k(); return k(3); }
double other_order(void) { double k3(); { double k3(double); return k3(4); } }
double k3(double x) { return x / 2; }
double ptrs(void) { double (*p)(double) = k; { double k(); p = k; } return p(5); }
double late(double x) { return x * 3; }
long long late2(long long v) { return v + (1LL << 34); }
int main(void) {
    first(); second();
    printf("%g %g %g %g %g\n", nested(), shadow(), twice(), other_order(), ptrs());
    return 0;
}
