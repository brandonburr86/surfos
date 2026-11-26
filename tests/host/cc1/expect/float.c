/* kept expectation: the x87 */
double g(double);
double arith(double a, double b) { return (a + b) * (a - b) / (a * b); }
float single(float a, float b) { return a * b + 0.5f; }
long double extended(long double a) { return a * 2 - 1; }
int compare(double a, double b) { return (a < b) + (a <= b) + (a > b) + (a >= b) + (a == b) + (a != b); }
int truth(double a, float b) { if(a && !b) return 1; return a ? 2 : 3; }
double with_call(double a, double b) { return a + g(b) * a; }
int to_int(double a, float b) { return (int)a + (unsigned char)b; }
unsigned to_unsigned(double a) { return (unsigned)a; }
long long to_long(double a) { return (long long)a; }
unsigned long long to_ulong(long double a) { return (unsigned long long)a; }
double from_int(int a, unsigned b, long long c, unsigned long long d) { return a + (double)b + c + d; }
float round_to_float(double a) { return (float)a; }
void compound(double *p, float *q, int *i) { *p += 1.5; *q *= *p; *i += *q; (*p)++; --*q; }
double constants(void) { return 0.0 + 1.0 + 0.1 + 1e300 + 0x1p-3; }
int classes(double a) { return __builtin_isnan(a) + __builtin_isinf(a) + __builtin_isfinite(a); }
double negate(double a) { return -a; }
double result(double a, double b) { return a * b; }
float fresult(float a, float b) { return a + b; }
long double lresult(double a, double b) { return a * b; }
double written(double a, double b) { return (double)(a + b) - a; }
double kept(double a, double b) { return (a + b) + g(a) - a; }
double wide_const(double a) { return a * 0.1 + 0.5f; }
float rounded_int(int i, long long l) { return (float)i + l; }
