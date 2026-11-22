/* cc1 oracle: integers of every size and sign, their conversions and operators */
int printf(const char *fmt, ...);

static signed char sc = -5;
static unsigned char uc = 250;
static short ss = -30000;
static unsigned short us = 60000;
static int si = -2000000000;
static unsigned int ui = 4000000000u;
static long sl = -7;
static unsigned long ul = 0xfffffff0ul;
static char pc = (char)200;             /* char is signed */

static int id(int x) { return x; }
static unsigned uid(unsigned x) { return x; }

int main(void) {
    int a = 17, b = -5, i;
    unsigned x = 17, y = 5;
    char c;
    short s;
    unsigned char u8;
    unsigned short u16;
    _Bool t;

    printf("%d %d %d %d %d\n", a + b, a - b, a * b, a / b, a % b);
    printf("%d %d\n", -17 / 5, -17 % 5);
    printf("%u %u %u %u %u\n", x + y, x - y, x * y, x / y, x % y);
    printf("%u %u\n", y - x, (y - x) / 3);
    printf("%d %d %d %d\n", a & b, a | b, a ^ b, ~a);
    printf("%d %d %d %u\n", a << 3, b >> 1, b << 2, (unsigned)b >> 28);
    printf("%d %d %d %d %d %d\n", a < b, a <= b, a > b, a >= b, a == b, a != b);
    printf("%d %d %d %d\n", x < y, (unsigned)b > x, b < (int)x, -1 < 1u);
    printf("%d %d %d %d %d %d %d %d %d\n", sc, uc, ss, us, si, sl, pc, sc + uc, ss * 2);
    printf("%u %lu %u\n", ui, ul, ui + ul);
    printf("%d %d %d\n", sc < uc, pc < 0, (unsigned char)pc);
    /* narrowing and widening */
    c = (char)id(0x1234ff);     printf("%d\n", c);
    s = (short)id(0x12348001);  printf("%d\n", s);
    u8 = (unsigned char)id(-1); printf("%d\n", u8);
    u16 = (unsigned short)id(-2); printf("%d\n", u16);
    c = (char)uid(128);         printf("%d %d\n", c, (unsigned short)c);
    s = sc;                     printf("%d %u\n", s, (unsigned)s);
    u16 = sc;                   printf("%d\n", u16);
    u8 = ss;                    printf("%d\n", u8);
    t = id(256);                printf("%d\n", t);
    t = id(0);                  printf("%d %d\n", t, !t);
    t = (_Bool)0.5;             printf("%d\n", t);
    /* assignments that keep their converted value */
    i = (c = (char)id(300));    printf("%d %d\n", c, i);
    i = (u8 = id(-3)) + 1;      printf("%d\n", i);
    /* compound assignments on small types */
    c = 100; c += 100;          printf("%d\n", c);
    u8 = 3; u8 -= 5;            printf("%d\n", u8);
    s = 1000; s *= 100;         printf("%d\n", s);
    u16 = 7; u16 <<= 14;        printf("%d\n", u16);
    c = -128; c >>= 2;          printf("%d\n", c);
    u8 = 200; u8 /= 7; u8 %= 5; printf("%d\n", u8);
    i = 10; i -= 3; i *= i; i /= 2; i %= 7; i <<= 4; i |= 3; i &= ~1; i ^= 0xff;
    printf("%d\n", i);
    /* increments */
    c = 127; c++;               printf("%d\n", c);
    u8 = 0; u8--;               printf("%d\n", u8);
    i = 5; a = i++; a += ++i;   printf("%d %d\n", i, a);
    i = 5; a = i--; a -= --i;   printf("%d %d\n", i, a);
    /* wrap around */
    i = 2147483647; x = (unsigned)i + 1; printf("%u %d\n", x, (int)x);
    x = 0; x--;                 printf("%u\n", x);
    printf("%d %d\n", id(1) << 31 >> 31, (int)(uid(1) << 31 >> 31));
    printf("%u\n", 0xffffffffu / 3 * 3 + 0xffffffffu % 3);
    printf("%d\n", (-2147483647 - 1) / 2);
    printf("%d %d %d\n", 7 / id(-2), 7 % id(-2), -7 % id(2));
    /* division and shifts by variables */
    for(i = 1; i < 40; i += 13) printf("%d %d %u %d ", 100000 / i, 100000 % i, 0x80000000u >> (i & 31), -100000 >> (i & 31));
    printf("\n");
    /* constant expressions */
    {
        enum { A = 3, B = A * 4 + (1 << 3), C = B > 10 ? 100 : 200, D = sizeof(int) * 2, E = -1, F = (char)300 };
        static int arr[B - 15];
        printf("%d %d %d %d %d %d %d\n", A, B, C, D, E, F, (int)(sizeof(arr) / sizeof(arr[0])));
        printf("%d %d %d\n", 'a', '\n', '\377');
        printf("%u %d %d\n", 0x7fffffff + 1u, 010, 0x10);
        printf("%d %d\n", (int)sizeof(2147483647), (int)sizeof(2147483648));
        printf("%d %d %d\n", (int)sizeof('a'), (int)sizeof(4000000000u), (int)sizeof(0xffffffff));
    }
    return a == 2 ? 0 : 3;
}
