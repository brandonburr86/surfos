/* kept expectation: strings, initialisers in the frame, compound literals */
struct pt { int x, y; };
int printf(const char *fmt, ...);
unsigned len(const char *s) { unsigned n = 0; while(s[n]) n++; return n; }
const char *pick(int n) { return n ? "one\n" : "zero\t\"quoted\"\\"; }
int locals(int n) {
    char a[] = "abc", b[8] = "de", c[2] = { 'x' };
    int v[5] = { 1, n, [4] = 9 };
    struct pt p = { n, n + 1 }, *q = &(struct pt){ 7, 8 };
    int *w = (int[]){ 1, 2, 3 };

    return a[1] + b[7] + c[1] + v[3] + p.y + q->x + w[2] + len(a) + (int)sizeof("sized");
}
const char *name(void) { return __func__; }
void hello(void) { printf("%s %d %c\n", "hello", 42, 'x'); printf("\377\001 high and low\n"); }
char escapes[] = "\a\b\f\n\r\t\v\\\'\"\?\0end";
