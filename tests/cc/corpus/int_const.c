/* int_const: the type of a constant, which C decides from its value, its base and its suffix: a decimal one
   that an int does not hold is a long long and never unsigned; a hexadecimal or octal one becomes unsigned
   before it becomes wider; the suffixes; character constants, which are ints; and sizeof's result, which is
   unsigned. A wrong type shows as a wrong size or as a comparison that goes the other way. */
#include <stdio.h>
#include <stddef.h>

#define SIZE(c) ((int)sizeof(c))
#define NEGATES(c) (-(c) < 0)                   /* 1 for a signed type, 0 for an unsigned one (never 0 itself) */

int main(void) {
    /* decimal: int, then long (the same size here), then long long: never unsigned */
    printf("decimal: %d %d %d %d %d\n", SIZE(2147483647), SIZE(2147483648), SIZE(4294967295), SIZE(4294967296),
           SIZE(9223372036854775807));
    printf("decimal: %d %d %d %d\n", NEGATES(2147483647), NEGATES(2147483648), NEGATES(4294967295), NEGATES(9223372036854775807));
    printf("decimal: %d %d %lld\n", -2147483648 < 0, SIZE(-2147483648), -2147483648 + 0);

    /* hexadecimal and octal: int, unsigned, long long, unsigned long long */
    printf("hex: %d %d %d %d %d %d\n", SIZE(0x7FFFFFFF), SIZE(0x80000000), SIZE(0xFFFFFFFF), SIZE(0x100000000),
           SIZE(0x7FFFFFFFFFFFFFFF), SIZE(0xFFFFFFFFFFFFFFFF));
    printf("hex: %d %d %d %d %d %d\n", NEGATES(0x7FFFFFFF), NEGATES(0x80000000), NEGATES(0xFFFFFFFF), NEGATES(0x100000000),
           NEGATES(0x7FFFFFFFFFFFFFFF), NEGATES(0xFFFFFFFFFFFFFFFF));
    printf("hex: %d %d %d %d\n", 0x80000000 > 0, -0x80000000 > 0, 0xFFFFFFFF + 1 == 0, 0xFFFFFFFF + 1LL == 0);
    printf("octal: %d %d %d %d %d %d\n", 0777, 010, SIZE(017777777777), SIZE(037777777777), SIZE(040000000000),
           NEGATES(037777777777));
    printf("octal: %d %d %d\n", 0 == 00, 0x10 == 020, 0100 == 64);

    /* the suffixes, in either case and either order */
    printf("suffix: %d %d %d %d %d %d %d %d\n", SIZE(1u), SIZE(1l), SIZE(1ul), SIZE(1ll), SIZE(1ull), SIZE(1LLU), SIZE(1Lu),
           SIZE(1uLL));
    printf("suffix: %d %d %d %d %d %d\n", NEGATES(1u), NEGATES(1l), NEGATES(1ul), NEGATES(1ll), NEGATES(1ull), NEGATES(1U));
    printf("suffix: %d %d %d %d\n", SIZE(4294967295u), SIZE(4294967296u), SIZE(2147483648l), NEGATES(4294967296u));
    printf("suffix: %u %lu %llu %lld\n", 4294967295u, 4294967295ul, 18446744073709551615ull, -9223372036854775807ll - 1);
    printf("suffix: %d %d\n", -1 < 0u, -1 < 0ll);

    /* floating constants: double without a suffix */
    printf("floating: %d %d %d %d %d\n", SIZE(1.0), SIZE(1.0f), SIZE(1.0L), SIZE(1e0), SIZE(.5F));
    printf("floating: %d %d %d\n", 0.1f == 0.1, 0.5f == 0.5, (double)0.1f < 0.1);

    /* character constants are ints, with the sign of a char */
    printf("character: %d %d %d %d %d %d\n", SIZE('a'), 'a', '\0', '\377', '\xff', '\x7f');
    printf("character: %d %d %d %d %d\n", '\n', '\'', '"', '\\', '\101');
    printf("character: %d %d\n", 'a' + 1 == 'b', '0' + 9 == '9');

    /* sizeof is a size_t, which is unsigned: what is taken from it wraps */
    printf("sizeof: %d %d %d %d\n", SIZE(sizeof(int)), sizeof(int) - 5 > 0, -1 < (int)sizeof(int), -1 < sizeof(int));
    printf("sizeof: %d %d\n", NEGATES(sizeof(char)), (int)(sizeof(long long) - sizeof(char)));
    /* and the difference of two pointers is signed */
    {
        int a[4];
        printf("ptrdiff: %d %d %d\n", SIZE(&a[3] - &a[0]), &a[0] - &a[3] < 0, SIZE((ptrdiff_t)0));
    }

    /* what follows from the types: the arithmetic is done in them */
    printf("arithmetic: %lld %u %lld %llu\n", 2147483648 * 2, 0x80000000 * 2, 4294967295 + 1, 0xFFFFFFFFFFFFFFFF + 2);
    printf("arithmetic: %d %d\n", 2147483647 + 0 > 0, 1000000 * 1000000LL > 0);
    return 0;
}
