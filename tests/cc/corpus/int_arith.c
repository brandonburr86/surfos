/* int_arith: int and unsigned arithmetic at the edges: wrapping, the signs of / and %, shifts,
   comparisons of signed with unsigned, the bit operators. The values come from tables, so the
   work is done when the program runs. */
#include <stdio.h>
#include <limits.h>

static const int si[] = { 0, 1, -1, 2, -2, 7, -7, 100, -100, 32767, -32768, 65536, INT_MAX, INT_MIN, INT_MAX - 1, INT_MIN + 1 };
static const unsigned ui[] = { 0u, 1u, 2u, 7u, 255u, 256u, 65535u, 65536u, 0x7FFFFFFFu, 0x80000000u, 0x80000001u, 0xFFFFFFFEu, 0xFFFFFFFFu };

#define NS ((int)(sizeof(si) / sizeof(si[0])))
#define NU ((int)(sizeof(ui) / sizeof(ui[0])))

static unsigned mix(unsigned sum, unsigned v) {
    return (sum << 5 | sum >> 27) ^ v;
}

static int sdiv(int a, int b) { return a / b; }
static int smod(int a, int b) { return a % b; }

int main(void) {
    unsigned sum = 0, a, b;
    int i, j, x, y;

    /* unsigned arithmetic wraps */
    for(i = 0; i < NU; i++)
        for(j = 0; j < NU; j++) {
            a = ui[i];
            b = ui[j];
            sum = mix(sum, a + b);
            sum = mix(sum, a - b);
            sum = mix(sum, a * b);
            if(b) sum = mix(mix(sum, a / b), a % b);
            sum = mix(sum, a & b);
            sum = mix(sum, a | b);
            sum = mix(sum, a ^ b);
            sum = mix(sum, ~a);
            sum = mix(sum, (unsigned)((a < b) + 2 * (a <= b) + 4 * (a == b) + 8 * (a != b) + 16 * (a > b) + 32 * (a >= b)));
            sum = mix(sum, a << (b & 31));
            sum = mix(sum, a >> (b & 31));
        }
    printf("unsigned: %08x\n", sum);

    /* signed division rounds toward zero; the remainder has the dividend's sign */
    sum = 0;
    for(i = 0; i < NS; i++)
        for(j = 0; j < NS; j++) {
            x = si[i];
            y = si[j];
            if(y == 0 || (x == INT_MIN && y == -1)) continue;
            sum = mix(mix(sum, (unsigned)sdiv(x, y)), (unsigned)smod(x, y));
            if(sdiv(x, y) * y + smod(x, y) != x) printf("%d / %d does not multiply back\n", x, y);
            sum = mix(sum, (unsigned)((x < y) + 2 * (x <= y) + 4 * (x == y) + 8 * (x != y) + 16 * (x > y) + 32 * (x >= y)));
        }
    printf("signed: %08x\n", sum);
    printf("%d %d %d %d\n", sdiv(7, 2), sdiv(-7, 2), sdiv(7, -2), sdiv(-7, -2));
    printf("%d %d %d %d\n", smod(7, 2), smod(-7, 2), smod(7, -2), smod(-7, -2));
    printf("%d %d\n", sdiv(INT_MIN, 2), smod(INT_MIN, 10));

    /* a signed number's right shift keeps its sign; an unsigned one's brings in zeros */
    for(i = 0; i < 32; i += 5) {
        x = INT_MIN + 12345;
        a = 0x80003039u;
        printf("%2d: %11d %10u %08x %08x\n", i, x >> i, a >> i, (unsigned)x << i, 1u << i);
    }
    x = -1;
    printf("%d %d %u\n", x >> 31, x >> 1, (unsigned)x >> 31);

    /* signed against unsigned: the signed one is converted */
    x = -1;
    a = 1;
    printf("%d %d %d %d\n", x < (int)a, (unsigned)x < a, x < 0, a - 2 > 0);
    printf("%u %u\n", a - 2, (unsigned)x / 2);
    printf("%d %d\n", INT_MAX, INT_MIN);
    printf("%u %d\n", (unsigned)INT_MAX + 1, (int)((unsigned)INT_MAX + 1u));
    printf("%u\n", UINT_MAX);

    /* the unary operators, and what ! and the comparisons are worth */
    for(i = 0; i < 5; i++) {
        x = si[i];
        printf("%d: %d %d %d %d %d\n", x, -x, +x, ~x, !x, !!x);
    }
    /* multiplication: the low 32 bits */
    x = 46341;
    a = 65537u;
    printf("%u %u %d\n", (unsigned)x * (unsigned)x, a * a, x * 46340);
    return 0;
}
