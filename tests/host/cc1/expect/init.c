/* kept expectation: initialisers whose shape decides the object: sizes they give, places they take over */
struct P { int x, y; };
struct In { int b, d; };
struct S { struct In in; int tail; };
union U { int a; char b; };
int m[][2] = { 1, 2, 3, 4 };
struct P ps[] = { { 1, 2 }, 3, 4, 5, 6 };
struct P pd[] = { [2].x = 1 };
char cs[][4] = { [1][0] = 'a' };
int me[][3] = { 1, 2, 3, 4, [3][1] = 7, 8, 9 };
struct S over = { .in.b = 5, .in = { .d = 6 }, 7 };
struct S keep = { .in = { 1, 2 }, .in.d = 9 };
union U u = { .a = 0x11223344, .b = 5 };
struct { union U u; struct P p; } su = { .u.b = 1, .p = { 2, 3 }, .u.a = 0x01020304, .p.y = 4 };
char text[2][6] = { "abcde", [0] = "x", [1][2] = 'q' };
extern int a[4], x;
int dist = &a[3] - &a[1], notnull = &x != 0, pick = &x ? 11 : 22;
_Bool flag = &x;
long long wide = (long long)(char *)0x80000000u;
int sizes(void) { return sizeof m + sizeof ps + sizeof pd + sizeof cs + sizeof me; }
int locals(int v) {
    int n[][2] = { 1, 2, 3, v, 5 };
    struct S o = { .in.b = 5, .in = { .d = v }, 7 };
    union U w = { .a = 0x11223344, .b = v };
    struct P q[] = { [1].y = v, 6, 7 };

    return n[2][0] + o.in.b + w.a + q[2].x + (int)sizeof n + (int)sizeof q;
}
