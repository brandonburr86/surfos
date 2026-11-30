/* kept expectation: integer arithmetic, each size and sign */
int add(int a, int b) { return a + b; }
unsigned udiv(unsigned a, unsigned b) { return a / b + a % b; }
int sdiv(int a, int b) { return a / b - a % b; }
int shifts(int a, unsigned b, int n) { return (a << n) + (a >> n) + (int)(b >> n) + (a << 3) + (int)(b >> 5); }
int bits(int a, int b) { return (a & b) | (a ^ b) | ~a | -b; }
int compare(int a, int b, unsigned c, unsigned d) { return (a < b) + (a >= b) + (c < d) + (c >= d) + (a == b) + (c != d); }
char narrow(int a) { return (char)a; }
unsigned short widen(signed char a) { return a; }
int small(char c, unsigned char u, short s, unsigned short w) { return c + u + s + w; }
int constant(int a) { return a * 8 + 100 / 7 - (3 << 4) + a % 16; }
void compound(int *p, char *q, short *r) { *p += 3; *p <<= 2; *q -= 1; *r *= *q; (*p)++; --*q; }
int logic(int a, int b) { return (a && b) + (a || b) + !a; }
int choose(int a, int b) { return a > b ? a : b; }
int pointer(int *p, int n) { return p[n] + *(p + 1) + (int)(&p[n] - p); }
int mixed(long l, unsigned u) { return (l < u) + (int)(l / u) + (int)(l >> u); }
int reads(void) { volatile int v = 1; v; return v; }
long long widened(char *p, unsigned u) { return (long long)p + u; }
