/* cc1 oracle: pointers, arrays, strings, function pointers */
int printf(const char *fmt, ...);
unsigned strlen(const char *s);
int strcmp(const char *a, const char *b);
void *memset(void *p, int c, unsigned n);

static int add(int a, int b) { return a + b; }
static int sub(int a, int b) { return a - b; }
static int mul(int a, int b) { return a * b; }
static int (*ops[])(int, int) = { add, sub, mul };
static int apply(int (*f)(int, int), int a, int b) { return f(a, b); }
static int (*pick(int n))(int, int) { return ops[n]; }

static int grid[3][4] = { { 1, 2, 3, 4 }, { 5, 6, 7, 8 }, { 9, 10, 11, 12 } };
static const char *words[] = { "alpha", "beta", "gamma", 0 };
static char text[] = "hello, world";

static int sum(const int *p, int n) {
    int s = 0;

    while(n--) s += *p++;
    return s;
}

static void swap(int *a, int *b) { int t = *a; *a = *b; *b = t; }

static unsigned my_strlen(const char *s) {
    const char *p = s;

    while(*p) p++;
    return p - s;
}

static void reverse(char *s) {
    char *e = s + my_strlen(s) - 1, t;

    for(; s < e; s++, e--) { t = *s; *s = *e; *e = t; }
}

static int row_sum(int (*row)[4]) { return (*row)[0] + (*row)[1] + (*row)[2] + (*row)[3]; }

int main(void) {
    int a[10], i, *p, *q, **pp, x = 3, y = 4;
    char buf[32], *s;
    short sh[5] = { 10, 20, 30, 40, 50 }, *sp = sh + 4;
    long long lls[3] = { 1, 2, 3 }, *lp = lls;
    double ds[4] = { 0.5, 1.5, 2.5, 3.5 }, *dp = &ds[1];
    void *v;
    int (*fp)(int, int) = sub;

    for(i = 0; i < 10; i++) a[i] = i * i;
    p = a; q = &a[9];
    printf("%d %d %d %d\n", *p, *q, (int)(q - p), sum(a, 10));
    printf("%d %d %d %d\n", p[3], *(p + 4), 5[a], *(q - 2));
    p += 2; q -= 3;
    printf("%d %d %d %d %d\n", *p, *q, p < q, p == &a[2], q != a + 6);
    printf("%d ", *p++); printf("%d ", *++p); printf("%d\n", (int)(p - a));
    printf("%d ", *q--); printf("%d ", *--q); printf("%d\n", (int)(q - a));
    printf("%d %d %d\n", *sp, *(sp - 2), (int)(sp - sh));
    ++lp; printf("%d %d %d\n", (int)*lp, (int)lp[1], (int)(lp - lls));
    printf("%g %g %d\n", *dp, dp[2] - dp[-1], (int)(&ds[3] - dp));
    swap(&x, &y);
    pp = &p; **pp = 99; (*pp)++; **pp = 98;
    printf("%d %d %d %d\n", x, y, a[4], a[5]);
    /* two dimensions */
    printf("%d %d %d %d\n", grid[1][2], *(*(grid + 2) + 3), (int)sizeof(grid), (int)sizeof(grid[0]));
    printf("%d %d\n", row_sum(grid + 1), row_sum(&grid[2]));
    printf("%d\n", (int)(&grid[2][1] - &grid[0][0]));
    /* strings */
    printf("%s %u %u %d\n", text, my_strlen(text), (unsigned)sizeof(text), text[4]);
    reverse(text);
    printf("%s\n", text);
    for(i = 0; words[i]; i++) printf("%s:%u ", words[i], (unsigned)strlen(words[i]));
    printf("\n%c %c %d\n", "abc"[1], *("xyz" + 2), (int)sizeof("four"));
    s = buf;
    memset(buf, 0, sizeof(buf));
    for(i = 0; i < 26; i++) *s++ = 'a' + i;
    printf("%s %d\n", buf, strcmp(buf, "abc") > 0);
    printf("%d %d\n", "same" == "same" || 1, *"" == 0);
    /* void pointers and casts */
    v = a;
    printf("%d %d\n", ((int *)v)[3], *(char *)v);
    printf("%d\n", *(unsigned char *)((char *)a + 3 * sizeof(int)));
    i = 0x12345678;
    printf("%x %x\n", *(unsigned char *)&i, *((unsigned char *)&i + 3));
    printf("%d %d\n", (int)((char *)&a[3] - (char *)a), (int)(long)(void *)0);
    /* function pointers */
    printf("%d %d %d\n", ops[0](7, 3), (*ops[1])(7, 3), (**ops[2])(7, 3));
    printf("%d %d %d\n", apply(add, 1, 2), apply(&mul, 3, 4), pick(1)(10, 4));
    printf("%d ", fp(9, 1)); printf("%d ", (fp = mul, fp(9, 2))); printf("%d\n", fp == mul);
    printf("%d\n", (i > 0 ? add : sub)(5, 5));
    /* pointer comparisons, null */
    p = 0;
    printf("%d %d %d %d\n", p == 0, !p, p ? 1 : 2, &a[1] > &a[0]);
    return 0;
}
