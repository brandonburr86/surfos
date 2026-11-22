/* kept expectation: 64-bit integers */
long long arith(long long a, long long b) { return a + b - a * b; }
long long divide(long long a, long long b) { return a / b + a % b; }
unsigned long long udivide(unsigned long long a, unsigned long long b) { return a / b + a % b; }
long long shifts(long long a, unsigned long long b, int n) { return (a << n) + (a >> n) + (long long)(b >> n); }
long long bits(long long a, long long b) { return (a & b) | (a ^ b) | ~a | -b; }
int compare(long long a, long long b, unsigned long long c, unsigned long long d) {
    return (a < b) + (a <= b) + (a > b) + (a >= b) + (a == b) + (a != b) + (c < d) + (c >= d);
}
long long widen(int a, unsigned b, char c) { return (long long)a + b + c; }
int narrow(long long a) { return (int)a + (short)a + !a; }
void compound(long long *p, int n) { *p += n; *p <<= 3; *p /= 3; (*p)++; --*p; }
long long constant(void) { return 0x123456789abcdefLL; }
int truth(long long a, long long b) { if(a && b) return 1; return a ? 2 : 3; }
