/* bitfields: laid out as GCC lays them out for the i386 (from the low bit up, a field that does
   not fit the unit of its type starts the next one), their values, signs and wrapping, and what
   an expression makes of them. The bytes are shown, since another compiler's object must find
   each field in the same place. */
#include <stdio.h>
#include <string.h>

struct small { unsigned a : 1, b : 2, c : 3, d : 4; };
struct cross { unsigned a : 20, b : 20, c : 10; };
struct signs { int s : 4; unsigned u : 4; signed char sc : 3; int wide : 17; };
struct filled { int s : 4; unsigned u : 4; signed char sc : 3; int wide : 17; unsigned rest : 4; };    /* no bit left over */
struct chars { unsigned char a : 3, b : 5, c : 7; };
struct shorts { unsigned short a : 9, b : 9; char c; };
struct mixed { char c; int f : 5; short s; unsigned g : 9; };
struct zero { unsigned a : 3; unsigned : 0; unsigned b : 3; };
struct unnamed { unsigned a : 3; unsigned : 5; unsigned b : 8; };
struct full { unsigned a : 32; int b : 32; unsigned c : 1; };
struct with_bool { _Bool flag : 1; unsigned rest : 7; };
struct after { unsigned a : 3; char c; unsigned b : 3; };

static void bytes(const char *what, const void *p, int n) {
    const unsigned char *b = p;
    int i;
    printf("%-12s size %2d:", what, n);
    for(i = 0; i < n; i++) printf(" %02x", b[i]);
    printf("\n");
}

#define FRESH(v) memset(&(v), 0, sizeof(v))

int main(void) {
    struct small sm;
    struct cross cr;
    struct signs sg;
    struct chars ch;
    struct shorts sh;
    struct mixed mx;
    struct zero z;
    struct unnamed un;
    struct full fu;
    struct with_bool wb;
    struct after af;
    static struct small init = { 1, 2, 5, 9 };
    struct filled auto_init = { -3, 12, -1, -65000, 9 };
    int i;

    FRESH(sm); sm.a = 1; sm.b = 3; sm.c = 5; sm.d = 10;
    bytes("small", &sm, (int)sizeof(sm));
    FRESH(cr); cr.a = 0xABCDE; cr.b = 0x12345; cr.c = 0x3FF;
    bytes("cross", &cr, (int)sizeof(cr));
    FRESH(sg); sg.s = -3; sg.u = 13; sg.sc = -2; sg.wide = -40000;
    bytes("signs", &sg, (int)sizeof(sg));
    FRESH(ch); ch.a = 5; ch.b = 21; ch.c = 100;
    bytes("chars", &ch, (int)sizeof(ch));
    FRESH(sh); sh.a = 0x155; sh.b = 0x0AA; sh.c = 0x7F;
    bytes("shorts", &sh, (int)sizeof(sh));
    FRESH(mx); mx.c = 0x11; mx.f = -1; mx.s = 0x2222; mx.g = 0x133;
    bytes("mixed", &mx, (int)sizeof(mx));
    FRESH(z); z.a = 7; z.b = 5;
    bytes("zero", &z, (int)sizeof(z));
    FRESH(un); un.a = 7; un.b = 0xA5;
    bytes("unnamed", &un, (int)sizeof(un));
    FRESH(fu); fu.a = 0xDEADBEEFu; fu.b = -2; fu.c = 1;
    bytes("full", &fu, (int)sizeof(fu));
    FRESH(wb); wb.flag = 1; wb.rest = 0x55;
    bytes("with_bool", &wb, (int)sizeof(wb));
    FRESH(af); af.a = 5; af.c = 0x33; af.b = 6;
    bytes("after", &af, (int)sizeof(af));
    bytes("init", &init, (int)sizeof(init));
    bytes("auto_init", &auto_init, (int)sizeof(auto_init));

    /* values: a signed field has a sign, an unsigned one wraps */
    printf("signs: %d %d %d %d\n", sg.s, sg.u, sg.sc, sg.wide);
    sg.s = 7;
    sg.s++;
    sg.u = 15;
    sg.u++;
    sg.sc = 3;
    sg.sc += 2;
    printf("wrap: %d %d %d\n", sg.s, sg.u, sg.sc);
    sg.u = 0;
    sg.u--;
    sm.a = 2;
    sm.b = 7;
    printf("wrap: %d %d %d\n", sg.u, sm.a, sm.b);
    for(i = 0; i < 20; i++) sm.c++;
    printf("counted: %d\n", sm.c);

    /* in an expression a field is an int when an int holds it */
    sg.u = 15;
    cr.a = 0xFFFFF;
    printf("promoted: %d %d %d %d\n", sg.u - 16 < 0, cr.a - 0x100000 < 0, ~sg.u < 0, (int)sizeof(sg.u + 0));
    fu.a = 1;
    printf("promoted: %d\n", fu.a - 2 < 0);

    /* the value of an assignment is the field's, and the neighbours are left alone */
    FRESH(sm);
    i = (sm.b = 6);
    printf("assigned: %d %d %d %d\n", i, sm.a, sm.b, sm.c);
    sm.a = sm.b = sm.c = 1;
    sm.d = 15;
    sm.c ^= 7;
    sm.d &= 6;
    sm.b |= 2;
    printf("in place: %d %d %d %d\n", sm.a, sm.b, sm.c, sm.d);
    wb.flag = 2;
    printf("bool: %d\n", wb.flag);
    {
        struct small *p = &sm;
        p->d = 3;
        p->d <<= 2;
        printf("pointer: %d %d\n", p->d, p->d > 11 ? p->a : p->b);
    }
    return 0;
}
