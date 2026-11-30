/*
SurfOS C toolchain: cc1's floating constants
----------------------
File: fp.c      Date: 11/22/26
----------------------
The compiler never uses the host's floating point: a Mac's long double is not the x87's, and the
same source must write the same bytes everywhere. A value is a sign, an exponent and 64 bits of
mantissa, which holds a float, a double and the x87's extended format alike; every operation
works out its exact result in 128 bits, with whatever fell off below kept as the lowest bit, and
rounds once (to nearest, ties to even) to the precision of the type it is for.

A decimal constant is read exactly: its digits as one big integer, times or divided by a power
of ten, the division carried on for 128 bits. Past 1100 digits the rest only say whether the
value is above what was read, which is right for every float and double and for any long double
that a person writes.
*/

#include "cc1.h"

struct w128 {
    u64 hi, lo;
};

/* w >> n, with the bits shifted out kept as the lowest bit */
static void shr_jam(struct w128 *w, int n) {
    u64 lost;

    if(n <= 0) return;
    if(n >= 128) {
        lost = w->hi | w->lo;
        w->hi = 0;
        w->lo = lost ? 1 : 0;
        return;
    }
    lost = 0;
    if(n >= 64) {
        lost = w->lo;
        w->lo = w->hi;
        w->hi = 0;
        n -= 64;
    }
    if(n) {
        lost |= w->lo & (((u64)1 << n) - 1);
        w->lo = (w->lo >> n) | (w->hi << (64 - n));
        w->hi >>= n;
    }
    if(lost) w->lo |= 1;
}

static void limits(int prec, int *emin, int *emax) {
    if(prec == PREC_FLOAT) { *emin = -126; *emax = 127; }
    else if(prec == PREC_DOUBLE) { *emin = -1022; *emax = 1023; }
    else { *emin = -16382; *emax = 16383; }
}

static void set_zero(struct fpv *r, int neg) {
    r->kind = FP_ZERO;
    r->neg = neg;
    r->exp = 0;
    r->man = 0;
}

static void set_inf(struct fpv *r, int neg) {
    r->kind = FP_INF;
    r->neg = neg;
    r->exp = 0;
    r->man = 0;
}

/* The NaN an operation without a result makes. It has two signs, because GCC has two: where GCC works the
   operation out itself, for an object of static storage, the sign is neg (the two operands' signs together
   for 0/0, inf/inf and 0*inf, none for inf - inf); where the x87 does it when the program runs, the NaN is the
   machine's default one, which is negative: exp says that (1: negative). cc1 folds in both places, so a NaN
   constant carries both, and c1_gen's constants use the second. */
static void set_nan(struct fpv *r, int neg) {
    r->kind = FP_NAN;
    r->neg = neg;
    r->exp = 1;
    r->man = 0;
}

/* An operand that is a NaN is the result, signs and all. */
static int nan_operand(struct fpv *r, const struct fpv *a, const struct fpv *b) {
    if(a->kind == FP_NAN) *r = *a;
    else if(b->kind == FP_NAN) *r = *b;
    else return 0;
    return 1;
}

/* hi:lo * 2^(exp - 127), rounded once to prec bits and to the format's range */
static void pack(struct fpv *r, int neg, int exp, u64 hi, u64 lo, int prec) {
    int emin, emax, keep, drop, odd, half;
    u64 rest, low;

    if(!(hi | lo)) { set_zero(r, neg); return; }
    if(!hi) { hi = lo; lo = 0; exp -= 64; }
    while(!(hi >> 63)) {
        hi = (hi << 1) | (lo >> 63);
        lo <<= 1;
        exp--;
    }
    limits(prec, &emin, &emax);
    keep = prec;
    if(exp < emin) keep = prec - (emin - exp);          /* a subnormal has fewer bits */
    if(keep < 0) { set_zero(r, neg); return; }
    if(keep == 0) {                                     /* between nothing and the smallest: which is nearer */
        if(hi == ((u64)1 << 63) && !lo) { set_zero(r, neg); return; }   /* a tie goes to the even one, 0 */
        r->kind = FP_NUM;
        r->neg = neg;
        r->exp = exp + 1;
        r->man = (u64)1 << 63;
        return;
    }
    if(keep == 64) {
        half = (int)(lo >> 63);
        rest = lo << 1;
        odd = (int)(hi & 1);
        if(half && (rest || odd)) {
            hi++;
            if(!hi) { hi = (u64)1 << 63; exp++; }
        }
    }
    else {
        drop = 64 - keep;
        low = hi & (((u64)1 << drop) - 1);
        half = (int)((low >> (drop - 1)) & 1);
        rest = (low & (((u64)1 << (drop - 1)) - 1)) | lo;
        hi -= low;
        odd = (int)((hi >> drop) & 1);
        if(half && (rest || odd)) {
            hi += (u64)1 << drop;
            if(!hi) { hi = (u64)1 << 63; exp++; }
        }
    }
    if(exp > emax) { set_inf(r, neg); return; }
    r->kind = FP_NUM;
    r->neg = neg;
    r->exp = exp;
    r->man = hi;
}

void c1_fp_round(struct fpv *r, const struct fpv *a, int prec) {
    if(a->kind != FP_NUM) { *r = *a; return; }
    pack(r, a->neg, a->exp + 64, 0, a->man, prec);      /* man as the low word: bit 63 of it weighs 2^exp */
}

static void add_mag(struct fpv *r, const struct fpv *a, const struct fpv *b, int sub, int prec) {
    struct w128 x, y;
    const struct fpv *t;
    int neg = a->neg, exp;

    /* the larger magnitude first */
    if(a->exp < b->exp || (a->exp == b->exp && a->man < b->man)) {
        t = a; a = b; b = t;
        if(sub) neg = !neg;
    }
    /* a's mantissa two bits below the top, so that a carry fits and a borrow leaves guard bits */
    x.hi = a->man >> 2; x.lo = a->man << 62;
    y.hi = b->man >> 2; y.lo = b->man << 62;
    shr_jam(&y, a->exp - b->exp);
    exp = a->exp + 2;
    if(sub) {
        u64 lo = x.lo - y.lo;
        x.hi = x.hi - y.hi - (x.lo < y.lo ? 1 : 0);
        x.lo = lo;
        if(!(x.hi | x.lo)) { set_zero(r, 0); return; }  /* x - x is +0 when rounding to nearest */
    }
    else {
        u64 lo = x.lo + y.lo;
        x.hi = x.hi + y.hi + (lo < x.lo ? 1 : 0);
        x.lo = lo;
    }
    pack(r, neg, exp, x.hi, x.lo, prec);
}

static void add_signed(struct fpv *r, const struct fpv *a, const struct fpv *b, int bneg, int prec) {
    if(nan_operand(r, a, b)) return;
    if(a->kind == FP_INF) {
        if(b->kind == FP_INF && a->neg != bneg) set_nan(r, 0);
        else set_inf(r, a->neg);
        return;
    }
    if(b->kind == FP_INF) { set_inf(r, bneg); return; }
    if(b->kind == FP_ZERO) {
        if(a->kind == FP_ZERO) set_zero(r, a->neg && bneg);
        else c1_fp_round(r, a, prec);
        return;
    }
    if(a->kind == FP_ZERO) {
        struct fpv t = *b;

        t.neg = bneg;
        c1_fp_round(r, &t, prec);
        return;
    }
    add_mag(r, a, b, a->neg != bneg, prec);
}

void c1_fp_add(struct fpv *r, const struct fpv *a, const struct fpv *b, int prec) {
    add_signed(r, a, b, b->neg, prec);
}

void c1_fp_sub(struct fpv *r, const struct fpv *a, const struct fpv *b, int prec) {
    add_signed(r, a, b, !b->neg, prec);
}

void c1_fp_mul(struct fpv *r, const struct fpv *a, const struct fpv *b, int prec) {
    int neg = a->neg != b->neg;
    u64 al, ah, bl, bh, ll, lh, hl, hh, mid, hi, lo;

    if(nan_operand(r, a, b)) return;
    if(a->kind == FP_INF || b->kind == FP_INF) {
        if(a->kind == FP_ZERO || b->kind == FP_ZERO) set_nan(r, neg);
        else set_inf(r, neg);
        return;
    }
    if(a->kind == FP_ZERO || b->kind == FP_ZERO) { set_zero(r, neg); return; }
    al = a->man & 0xffffffffu; ah = a->man >> 32;
    bl = b->man & 0xffffffffu; bh = b->man >> 32;
    ll = al * bl; lh = al * bh; hl = ah * bl; hh = ah * bh;
    mid = (ll >> 32) + (lh & 0xffffffffu) + (hl & 0xffffffffu);
    lo = (ll & 0xffffffffu) | (mid << 32);
    hi = hh + (lh >> 32) + (hl >> 32) + (mid >> 32);
    pack(r, neg, a->exp + b->exp + 1, hi, lo, prec);    /* 2^63 * 2^63 is bit 126: one below the top */
}

void c1_fp_div(struct fpv *r, const struct fpv *a, const struct fpv *b, int prec) {
    int neg = a->neg != b->neg, i, carry, bit;
    u64 rem, hi, lo;

    if(nan_operand(r, a, b)) return;
    if(a->kind == FP_INF) {
        if(b->kind == FP_INF) set_nan(r, neg);
        else set_inf(r, neg);
        return;
    }
    if(b->kind == FP_INF) { set_zero(r, neg); return; }
    if(b->kind == FP_ZERO) {
        if(a->kind == FP_ZERO) set_nan(r, neg);
        else set_inf(r, neg);
        return;
    }
    if(a->kind == FP_ZERO) { set_zero(r, neg); return; }
    /* one bit at a time: the first weighs 2^(a->exp - b->exp); 127 of them, then what is left over */
    rem = a->man;
    hi = lo = 0;
    for(i = 0; i < 127; i++) {
        if(i) {
            carry = (int)(rem >> 63);
            rem <<= 1;
        }
        else carry = 0;
        bit = carry || rem >= b->man;
        if(bit) rem -= b->man;
        hi = (hi << 1) | (lo >> 63);
        lo = (lo << 1) | (u64)bit;
    }
    hi = (hi << 1) | (lo >> 63);
    lo = (lo << 1) | (rem ? 1 : 0);
    pack(r, neg, a->exp - b->exp, hi, lo, prec);
}

int c1_fp_cmp(const struct fpv *a, const struct fpv *b) {
    int r;

    if(a->kind == FP_NAN || b->kind == FP_NAN) return 2;
    if(a->kind == FP_ZERO && b->kind == FP_ZERO) return 0;
    if(a->kind == FP_ZERO) return b->neg ? 1 : -1;
    if(b->kind == FP_ZERO) return a->neg ? -1 : 1;
    if(a->neg != b->neg) return a->neg ? -1 : 1;
    if(a->kind == FP_INF) r = b->kind == FP_INF ? 0 : 1;
    else if(b->kind == FP_INF) r = -1;
    else if(a->exp != b->exp) r = a->exp < b->exp ? -1 : 1;
    else r = a->man < b->man ? -1 : a->man > b->man ? 1 : 0;
    return a->neg ? -r : r;
}

void c1_fp_from_int(struct fpv *r, i64 v, int is_unsigned, int prec) {
    u64 m = (u64)v;
    int neg = 0;

    if(!is_unsigned && v < 0) {
        neg = 1;
        m = (u64)0 - m;
    }
    pack(r, neg, 127, 0, m, prec);              /* bit 0 of the low word weighs 1 */
}

i64 c1_fp_to_int(const struct fpv *a, int is_unsigned) {
    u64 m;

    if(a->kind == FP_ZERO) return 0;
    if(a->kind != FP_NUM || a->exp > 63 || (a->exp == 63 && !is_unsigned && !(a->neg && a->man == ((u64)1 << 63))))
        return (i64)((u64)1 << 63);             /* what fistp stores when it does not fit */
    if(a->exp < 0) return 0;
    m = a->man >> (63 - a->exp);
    if(a->neg) m = (u64)0 - m;
    return (i64)m;
}

unsigned c1_fp_float_bits(const struct fpv *a) {
    unsigned sign = a->neg ? 0x80000000u : 0;

    if(a->kind == FP_ZERO) return sign;
    if(a->kind == FP_INF) return sign | 0x7f800000u;
    if(a->kind == FP_NAN) return sign | 0x7fc00000u;
    if(a->exp < -126) {
        int sh = 40 + (-126 - a->exp);

        return sign | (sh > 63 ? 0 : (unsigned)(a->man >> sh));
    }
    return sign | ((unsigned)(a->exp + 127) << 23) | ((unsigned)(a->man >> 40) & 0x7fffffu);
}

u64 c1_fp_double_bits(const struct fpv *a) {
    u64 sign = a->neg ? (u64)1 << 63 : 0;

    if(a->kind == FP_ZERO) return sign;
    if(a->kind == FP_INF) return sign | ((u64)0x7ff << 52);
    if(a->kind == FP_NAN) return sign | ((u64)0xfff << 51);
    if(a->exp < -1022) {
        int sh = 11 + (-1022 - a->exp);

        return sign | (sh > 63 ? 0 : a->man >> sh);
    }
    return sign | ((u64)(a->exp + 1023) << 52) | ((a->man >> 11) & (((u64)1 << 52) - 1));
}

void c1_fp_ldouble_bits(const struct fpv *a, u64 *man, unsigned *se) {
    unsigned sign = a->neg ? 0x8000u : 0;

    if(a->kind == FP_ZERO) { *man = 0; *se = sign; }
    else if(a->kind == FP_INF) { *man = (u64)1 << 63; *se = sign | 0x7fff; }
    else if(a->kind == FP_NAN) { *man = (u64)3 << 62; *se = sign | 0x7fff; }
    else if(a->exp < -16382) {
        int sh = -16382 - a->exp;

        *man = sh > 63 ? 0 : a->man >> sh;
        *se = sign;
    }
    else { *man = a->man; *se = sign | (unsigned)(a->exp + 16383); }
}

/* --- a decimal constant, exactly ---------------------------------------------------------- */

#define BIG_N 800               /* 25600 bits: 10^6100 and a bit to spare */
#define DIGITS_MAX 1100

struct big {
    int n;                      /* limbs in use; the top one is not 0 */
    unsigned d[BIG_N];          /* 32 bits each, the lowest first */
};

/* b = b * m + add; -1 when it no longer fits */
static int big_muladd(struct big *b, unsigned m, unsigned add) {
    u64 carry = add;
    int i;

    for(i = 0; i < b->n; i++) {
        carry += (u64)b->d[i] * m;
        b->d[i] = (unsigned)(carry & 0xffffffffu);
        carry >>= 32;
    }
    if(carry) {
        if(b->n >= BIG_N) return -1;
        b->d[b->n++] = (unsigned)carry;
    }
    return 0;
}

static int big_bits(const struct big *b) {
    unsigned top;
    int n;

    if(!b->n) return 0;
    top = b->d[b->n - 1];
    for(n = 0; top; n++) top >>= 1;
    return (b->n - 1) * 32 + n;
}

static int big_bit(const struct big *b, int k) {
    if(k < 0 || k / 32 >= b->n) return 0;
    return (int)((b->d[k / 32] >> (k % 32)) & 1);
}

static int big_shl(struct big *b, int n) {
    int limbs = n / 32, bits = n % 32, i;

    if(!b->n || n <= 0) return 0;
    if(b->n + limbs + 1 > BIG_N) return -1;
    if(bits) {
        unsigned carry = 0;

        for(i = 0; i < b->n; i++) {
            unsigned v = b->d[i];

            b->d[i] = ((v << bits) | carry) & 0xffffffffu;
            carry = (v & 0xffffffffu) >> (32 - bits);
        }
        if(carry) b->d[b->n++] = carry;
    }
    if(limbs) {
        for(i = b->n - 1; i >= 0; i--) b->d[i + limbs] = b->d[i];
        for(i = 0; i < limbs; i++) b->d[i] = 0;
        b->n += limbs;
    }
    return 0;
}

static int big_ge(const struct big *a, const struct big *b) {
    int i;

    if(a->n != b->n) return a->n > b->n;
    for(i = a->n - 1; i >= 0; i--)
        if(a->d[i] != b->d[i]) return a->d[i] > b->d[i];
    return 1;
}

/* a -= b, for a >= b */
static void big_sub(struct big *a, const struct big *b) {
    unsigned borrow = 0;
    int i;

    for(i = 0; i < a->n; i++) {
        u64 x = a->d[i], y = (i < b->n ? (u64)b->d[i] : 0) + borrow;

        if(x >= y) { a->d[i] = (unsigned)(x - y); borrow = 0; }
        else { a->d[i] = (unsigned)((x + ((u64)1 << 32) - y) & 0xffffffffu); borrow = 1; }
    }
    while(a->n && !a->d[a->n - 1]) a->n--;
}

static int big_pow10(struct big *b, int k) {
    b->n = 1;
    b->d[0] = 1;
    for(; k >= 9; k -= 9)
        if(big_muladd(b, 1000000000u, 0)) return -1;
    for(; k > 0; k--)
        if(big_muladd(b, 10, 0)) return -1;
    return 0;
}

static int hexval(int ch) {
    if(ch >= '0' && ch <= '9') return ch - '0';
    if(ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    if(ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    return -1;
}

/* an exponent's digits, held to what any format can tell apart */
static int read_exp(const char *s, int len, int *i, int *e) {
    int neg = 0, v = 0, any = 0;

    if(*i < len && (s[*i] == '+' || s[*i] == '-')) neg = s[(*i)++] == '-';
    for(; *i < len && s[*i] >= '0' && s[*i] <= '9'; (*i)++) {
        if(v < 100000) v = v * 10 + (s[*i] - '0');
        any = 1;
    }
    *e = neg ? -v : v;
    return any ? 0 : -1;
}

static int parse_hex(const char *s, int len, int prec, struct fpv *r) {
    struct w128 w;
    int i = 2, seen_point = 0, any = 0, exp = 0, e2 = 0, sticky = 0;

    w.hi = w.lo = 0;
    for(; i < len; i++) {
        int v;

        if(s[i] == '.' && !seen_point) { seen_point = 1; continue; }
        v = hexval((unsigned char)s[i]);
        if(v < 0) break;
        any = 1;
        if(w.hi >> 60) {                        /* full: the digit only says there is more */
            if(v) sticky = 1;
            if(!seen_point) exp += 4;
        }
        else {
            w.hi = (w.hi << 4) | (w.lo >> 60);
            w.lo = (w.lo << 4) | (u64)v;
            if(seen_point) exp -= 4;
        }
    }
    if(!any || i >= len || (s[i] != 'p' && s[i] != 'P')) return -1;
    i++;
    if(read_exp(s, len, &i, &e2) || i != len) return -1;
    if(sticky) w.lo |= 1;
    pack(r, 0, exp + e2 + 127, w.hi, w.lo, prec);
    return 0;
}

int c1_fp_parse(const char *s, int len, int prec, struct fpv *r) {
    struct big num, den;
    struct w128 w;
    int i = 0, seen_point = 0, any = 0, ndig = 0, exp10 = 0, more = 0, e = 0, bits, t, k;

    if(len > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) return parse_hex(s, len, prec, r);
    num.n = 0;
    for(; i < len; i++) {
        int v;

        if(s[i] == '.' && !seen_point) { seen_point = 1; continue; }
        if(s[i] < '0' || s[i] > '9') break;
        any = 1;
        v = s[i] - '0';
        if(ndig >= DIGITS_MAX) {
            if(v) more = 1;
            if(!seen_point) exp10++;
        }
        else {
            if(ndig || v) {
                big_muladd(&num, 10, (unsigned)v);      /* 1100 digits fit */
                ndig++;
            }
            if(seen_point) exp10--;
        }
    }
    if(!any) return -1;
    if(i < len && (s[i] == 'e' || s[i] == 'E')) {
        i++;
        if(read_exp(s, len, &i, &e)) return -1;
    }
    if(i != len) return -1;
    if(!num.n) { set_zero(r, 0); return 0; }
    exp10 += e;
    if(ndig + exp10 > 4950) { set_inf(r, 0); return 0; }        /* past every format's largest */
    if(ndig + exp10 < -4970) { set_zero(r, 0); return 0; }      /* and below half the smallest */
    if(exp10 >= 0) {
        for(k = exp10; k >= 9; k -= 9) big_muladd(&num, 1000000000u, 0);
        for(; k > 0; k--) big_muladd(&num, 10, 0);
        bits = big_bits(&num);
        w.hi = w.lo = 0;
        for(k = 0; k < 128; k++) {
            w.hi = (w.hi << 1) | (w.lo >> 63);
            w.lo = (w.lo << 1) | (u64)big_bit(&num, bits - 1 - k);
        }
        for(k = 0; k < bits - 128; k++)
            if(big_bit(&num, k)) { more = 1; break; }
        if(more) w.lo |= 1;
        pack(r, 0, bits - 1, w.hi, w.lo, prec);
        return 0;
    }
    if(big_pow10(&den, -exp10)) { set_zero(r, 0); return 0; }
    /* line the two up, then 128 bits of quotient: the first weighs 2^t */
    t = big_bits(&num) - big_bits(&den);
    if(t > 0) big_shl(&den, t);
    else big_shl(&num, -t);
    w.hi = w.lo = 0;
    for(k = 0; k < 128; k++) {
        int bit = big_ge(&num, &den);

        if(bit) big_sub(&num, &den);
        w.hi = (w.hi << 1) | (w.lo >> 63);
        w.lo = (w.lo << 1) | (u64)bit;
        big_shl(&num, 1);
    }
    if(num.n || more) w.lo |= 1;
    pack(r, 0, t, w.hi, w.lo, prec);
    return 0;
}
