/*
SurfOS host test: cc1, the C toolchain's compiler proper (user/cc/cc1/)
----------------------
File: test_cc1.c        Date: 11/22/26
----------------------
The compiler as a library, driven from memory. What runs everywhere (the Mac too):

  - fp.c's arithmetic against the host's where the host's is exact, and its reading of decimal
    constants against the host's strtod();
  - the parser and the type checker: sources that must be refused, each with the line and the
    words of its message, and sources that must be taken without a word;
  - what is written: only the instructions and directives the brief lists for cc1 and as to agree on;
  - kept expectations: the assembly written for the sources in tests/host/cc1/expect is the text kept beside
    each, and the assembly for the oracle's programs has the digest kept in digests.txt, so a
    64-bit Mac and a 32-bit Linux host are seen to write the same bytes
    (test_cc1 DIR --update writes them anew: read the difference before committing it);
  - memory: every allocation of a run refused in turn, nothing left allocated after any run, and how far
    into its reserve a run goes after memory has run out;
  - limits: nesting, expression height, error counts, each ending with a message; the work on a deeply
    derived type, counted in steps and held to its depth;
  - damaged input: sources cut and changed at random (seeded), which must end, not crash.

The programs are run, against GCC's, by tests/host/cc1/oracle.sh, where the host runs i386 code.

    cc -std=c99 -Wall -Wextra -g -fsanitize=address,undefined -Iuser/cc tests/host/test_cc1.c \
        user/cc/cc1/[!m]*.c user/cc/tcbuf.c user/cc/tcfile.c -o test_cc1 && ./test_cc1 tests/host/cc1
    ./test_cc1 tests/host/cc1 fuzz 20000        a longer run of damaged input
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include "../../user/cc/cc1/cc1.h"

static int checks, failures;

#define CHECK(x) do { checks++; if(!(x)) { failures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); } } while(0)

/* --- running the compiler ----------------------------------------------------------------- */

struct said {
    int n, errors, warnings, first_line, first_kind;
    char first[300], all[4000];
};

static void keep(void *ctx, int kind, const char *file, int line, const char *text) {
    struct said *s = ctx;
    size_t used = strlen(s->all);

    if(kind == TC_NOTE) return;
    if(!s->n) {
        s->first_line = line;
        s->first_kind = kind;
        snprintf(s->first, sizeof(s->first), "%s", text);
    }
    s->n++;
    if(kind == TC_WARNING) s->warnings++;
    else s->errors++;
    snprintf(s->all + used, sizeof(s->all) - used, "%s:%d: %s\n", file ? file : "", line, text);
}

static int compile_n(const char *src, size_t len, struct tc_buf *out, struct said *said) {
    struct cc1_opts opts;
    struct tc_diag diag;

    memset(&opts, 0, sizeof(opts));
    memset(&diag, 0, sizeof(diag));
    memset(said, 0, sizeof(*said));
    opts.name = "t.c";
    diag.say = keep;
    diag.ctx = said;
    tc_buf_init(out);
    return cc1_run(&opts, src, len, out, &diag);
}

static int compile(const char *src, struct tc_buf *out, struct said *said) {
    return compile_n(src, strlen(src), out, said);
}

/* --- floating constants ------------------------------------------------------------------- */

static unsigned long long rnd_state = 88172645463325252ULL;

static unsigned long long rnd(void) {
    rnd_state ^= rnd_state << 13;
    rnd_state ^= rnd_state >> 7;
    rnd_state ^= rnd_state << 17;
    return rnd_state;
}

static u64 bits_of(double d) {
    u64 u;

    memcpy(&u, &d, 8);
    return u;
}

static unsigned fbits_of(float f) {
    unsigned u;

    memcpy(&u, &f, 4);
    return u;
}

static void from_double(struct fpv *v, double d) {
    char buf[64];

    snprintf(buf, sizeof(buf), "%a", d < 0 ? -d : d);
    if(d != d) { v->kind = FP_NAN; v->neg = 0; v->exp = 0; v->man = 0; return; }
    if(d - d != 0) { v->kind = FP_INF; v->neg = d < 0; v->exp = 0; v->man = 0; return; }
    CHECK(c1_fp_parse(buf, (int)strlen(buf), PREC_DOUBLE, v) == 0);
    v->neg = bits_of(d) >> 63 ? 1 : 0;
}

static void test_fp(void) {
    static const char *const consts[] = {
        "0", "1", "0.1", "0.5", "1e22", "1e23", "3.14159265358979323846", "4.9e-324", "2.4e-324", "2.5e-324",
        "1.7976931348623157e308", "1.7976931348623159e308", "1e309", "2.2250738585072014e-308", "2.2250738585072011e-308",
        "9007199254740993", "9007199254740992.5", "9007199254740993.0000000000000001", "123456789012345678901234567890",
        "0.000001", "1e-400", "5e-324", "0x1p0", "0x1.8p1", "0x.1p-3", "0x1.fffffffffffffp1023", "0x1.00000000000008p0",
        "0x1.000000000000081p0", "0x1p-1074", "0x1p-1075", "0x1.8p-1075", "6.0221409e+23", "1.0000000000000002",
        "1.00000000000000011102230246251565404236316680908203125", "1.00000000000000011102230246251565404236316680908203126",
        "0.1e1", "100e-2", ".5", "5.", "1e0", "8.98846567431158e307", "17976931348623157e292",
        "0.30000000000000004", "1e-5", "299792458", "6.62607015e-34", "4294967295", "4294967296", "18446744073709551615",
        "18446744073709551616", "0.9999999999999999", "0.99999999999999994", "0.99999999999999995"
    };
    struct fpv v, a, b, r;
    unsigned i;
    char buf[400];
    volatile float fa, fb, fr;
    volatile double da, db, dr;

    for(i = 0; i < sizeof(consts) / sizeof(consts[0]); i++) {
        checks++;
        if(c1_fp_parse(consts[i], (int)strlen(consts[i]), PREC_DOUBLE, &v) || c1_fp_double_bits(&v) != bits_of(strtod(consts[i], NULL))) {
            failures++;
            printf("FAIL fp: %s is read as %016llx, the host's strtod says %016llx\n", consts[i],
                   (unsigned long long)c1_fp_double_bits(&v), (unsigned long long)bits_of(strtod(consts[i], NULL)));
        }
        checks++;
        if(c1_fp_parse(consts[i], (int)strlen(consts[i]), PREC_FLOAT, &v) || c1_fp_float_bits(&v) != fbits_of(strtof(consts[i], NULL))) {
            failures++;
            printf("FAIL fp: %s as a float is read as %08x, the host's strtof says %08x\n", consts[i], c1_fp_float_bits(&v),
                   fbits_of(strtof(consts[i], NULL)));
        }
    }
    /* random doubles, printed with 17 digits and read back, and with more digits than matter */
    for(i = 0; i < 20000; i++) {
        u64 bits = rnd();
        double d;
        int bad;

        if(i % 5 == 0) bits &= ~((u64)0x7ff << 52);                     /* subnormals too */
        if(((bits >> 52) & 0x7ff) == 0x7ff) continue;
        bits &= ~((u64)1 << 63);
        memcpy(&d, &bits, 8);
        snprintf(buf, sizeof(buf), i % 3 ? "%.17g" : "%.40e", d);
        bad = c1_fp_parse(buf, (int)strlen(buf), PREC_DOUBLE, &v) || c1_fp_double_bits(&v) != bits;
        checks++;
        if(bad) {
            failures++;
            printf("FAIL fp: %s is read as %016llx, not %016llx\n", buf, (unsigned long long)c1_fp_double_bits(&v), (unsigned long long)bits);
            if(failures > 20) return;
        }
        /* a float's digits read as a float agree with the host's rounding of them */
        snprintf(buf, sizeof(buf), "%.12e", d);
        c1_fp_parse(buf, (int)strlen(buf), PREC_FLOAT, &v);
        checks++;
        if(c1_fp_float_bits(&v) != fbits_of(strtof(buf, NULL))) {
            failures++;
            printf("FAIL fp: %s as a float is read as %08x, not %08x\n", buf, c1_fp_float_bits(&v), fbits_of(strtof(buf, NULL)));
        }
    }
    /* arithmetic in float precision: the host's float arithmetic rounds once, on every host */
    for(i = 0; i < 40000; i++) {
        unsigned ua = (unsigned)rnd(), ub = (unsigned)rnd();
        float x, y;
        int op = (int)(rnd() % 4), bad;

        /* exponents near each other, so that sums cancel and carry */
        ua = (ua & 0x807fffffu) | ((120 + (unsigned)(rnd() % 16)) << 23);
        ub = (ub & 0x807fffffu) | ((120 + (unsigned)(rnd() % 16)) << 23);
        memcpy(&x, &ua, 4);
        memcpy(&y, &ub, 4);
        fa = x;
        fb = y;
        from_double(&a, (double)x);
        from_double(&b, (double)y);
        switch(op) {
        case 0: fr = fa + fb; c1_fp_add(&r, &a, &b, PREC_FLOAT); break;
        case 1: fr = fa - fb; c1_fp_sub(&r, &a, &b, PREC_FLOAT); break;
        case 2: fr = fa * fb; c1_fp_mul(&r, &a, &b, PREC_FLOAT); break;
        default: fr = fa / fb; c1_fp_div(&r, &a, &b, PREC_FLOAT); break;
        }
        bad = c1_fp_float_bits(&r) != fbits_of(fr);
        checks++;
        if(bad) {
            failures++;
            printf("FAIL fp: %a %c %a is %08x, the host says %08x\n", (double)x, "+-*/"[op], (double)y, c1_fp_float_bits(&r), fbits_of(fr));
            if(failures > 20) return;
        }
        checks++;
        if(c1_fp_cmp(&a, &b) != (x < y ? -1 : x > y ? 1 : 0)) {
            failures++;
            printf("FAIL fp: %a against %a compares wrongly\n", (double)x, (double)y);
        }
    }
#if FLT_EVAL_METHOD == 0
    /* in double precision, where the host's double arithmetic rounds once (not on the x87) */
    for(i = 0; i < 40000; i++) {
        u64 ua = rnd(), ub = rnd();
        double x, y;
        int op = (int)(rnd() % 4), bad, e = (int)(rnd() % 4);

        ua = (ua & ~((u64)0x7ff << 52)) | ((u64)(e == 0 ? 1 + rnd() % 60 : e == 1 ? 2040 + rnd() % 6 : 1000 + rnd() % 60) << 52);
        ub = (ub & ~((u64)0x7ff << 52)) | ((u64)(e == 0 ? 1 + rnd() % 60 : e == 1 ? 1 + rnd() % 60 : 1000 + rnd() % 60) << 52);
        memcpy(&x, &ua, 8);
        memcpy(&y, &ub, 8);
        da = x;
        db = y;
        from_double(&a, x);
        from_double(&b, y);
        switch(op) {
        case 0: dr = da + db; c1_fp_add(&r, &a, &b, PREC_DOUBLE); break;
        case 1: dr = da - db; c1_fp_sub(&r, &a, &b, PREC_DOUBLE); break;
        case 2: dr = da * db; c1_fp_mul(&r, &a, &b, PREC_DOUBLE); break;
        default: dr = da / db; c1_fp_div(&r, &a, &b, PREC_DOUBLE); break;
        }
        bad = c1_fp_double_bits(&r) != bits_of(dr);
        checks++;
        if(bad) {
            failures++;
            printf("FAIL fp: %a %c %a is %016llx, the host says %016llx\n", x, "+-*/"[op], y,
                   (unsigned long long)c1_fp_double_bits(&r), (unsigned long long)bits_of(dr));
            if(failures > 20) return;
        }
    }
#else
    (void)da; (void)db; (void)dr;
    printf("test_cc1: double arithmetic against the host's is skipped here (the host computes in extended precision)\n");
#endif
#if LDBL_MANT_DIG == 64
    /* the x87's own format, where the host has it */
    for(i = 0; i < 40000; i++) {
        volatile long double la, lb, lr;
        unsigned char raw[16];
        u64 man;
        unsigned se;
        int op = (int)(rnd() % 4);

        la = (long double)(long long)rnd() * (1 + (long double)(rnd() % 1000) / 7);
        lb = (long double)(long long)rnd() / (1 + (long double)(rnd() % 1000) * 3);
        if(lb == 0) continue;
        memset(raw, 0, sizeof(raw)); memcpy(raw, (void *)&la, 10);
        memcpy(&a.man, raw, 8); a.exp = ((raw[9] & 0x7f) << 8 | raw[8]) - 16383; a.neg = raw[9] >> 7; a.kind = a.man ? FP_NUM : FP_ZERO;
        memset(raw, 0, sizeof(raw)); memcpy(raw, (void *)&lb, 10);
        memcpy(&b.man, raw, 8); b.exp = ((raw[9] & 0x7f) << 8 | raw[8]) - 16383; b.neg = raw[9] >> 7; b.kind = b.man ? FP_NUM : FP_ZERO;
        switch(op) {
        case 0: lr = la + lb; c1_fp_add(&r, &a, &b, PREC_LDOUBLE); break;
        case 1: lr = la - lb; c1_fp_sub(&r, &a, &b, PREC_LDOUBLE); break;
        case 2: lr = la * lb; c1_fp_mul(&r, &a, &b, PREC_LDOUBLE); break;
        default: lr = la / lb; c1_fp_div(&r, &a, &b, PREC_LDOUBLE); break;
        }
        c1_fp_ldouble_bits(&r, &man, &se);
        memset(raw, 0, sizeof(raw)); memcpy(raw, (void *)&lr, 10);
        checks++;
        if(memcmp(raw, &man, 8) || raw[8] != (se & 0xff) || raw[9] != (se >> 8)) {
            failures++;
            printf("FAIL fp: long double %La %c %La differs from the host's\n", (long double)la, "+-*/"[op], (long double)lb);
            if(failures > 20) return;
        }
    }
#else
    printf("test_cc1: long double arithmetic against the host's is skipped here (the host's is not the x87's)\n");
#endif
    /* integers in and out */
    c1_fp_from_int(&v, -5, 0, PREC_DOUBLE);
    CHECK(c1_fp_double_bits(&v) == bits_of(-5.0) && c1_fp_to_int(&v, 0) == -5);
    c1_fp_from_int(&v, (i64)0xffffffffffffffffULL, 1, PREC_DOUBLE);
    CHECK(c1_fp_double_bits(&v) == bits_of(18446744073709551616.0));
    c1_fp_from_int(&v, (i64)0xffffffffffffffffULL, 1, PREC_LDOUBLE);
    CHECK(v.man == 0xffffffffffffffffULL && v.exp == 63 && (u64)c1_fp_to_int(&v, 1) == 0xffffffffffffffffULL);
    c1_fp_from_int(&v, 16777217, 0, PREC_FLOAT);
    CHECK(c1_fp_float_bits(&v) == fbits_of(16777216.0f));
    c1_fp_parse("3.99", 4, PREC_DOUBLE, &v);
    CHECK(c1_fp_to_int(&v, 0) == 3);
    c1_fp_parse("1e30", 4, PREC_DOUBLE, &v);
    CHECK((u64)c1_fp_to_int(&v, 0) == (u64)1 << 63);            /* what the x87 stores for too large */
    CHECK(c1_fp_parse("1e", 2, PREC_DOUBLE, &v) == -1 && c1_fp_parse("0x1.8", 5, PREC_DOUBLE, &v) == -1);
    CHECK(c1_fp_parse("1.5x", 4, PREC_DOUBLE, &v) == -1 && c1_fp_parse(".", 1, PREC_DOUBLE, &v) == -1);
}

/* The bytes of the object "TYPE x = TEXT;", most significant first as hexadecimal digits: read back from the
   directives the compiler wrote for it. NULL when it did not compile quietly. */
static const char *object_bytes(const char *type, const char *text, int n) {
    static char hex[2 * 16 + 1];
    unsigned char bytes[16];
    struct tc_buf out;
    struct said said;
    char src[300];
    const char *p;
    int have = 0, i;

    snprintf(src, sizeof(src), "%s x = %s;\n", type, text);
    if(compile(src, &out, &said) != 0 || said.n || !out.p) {
        tc_buf_free(&out);
        return NULL;
    }
    tc_buf_putc(&out, 0);
    for(p = out.p; p && have < n; p = strchr(p, '\n'), p = p ? p + 1 : p) {
        unsigned long v;

        if(!strncmp(p, "\t.long\t", 7)) {
            v = strtoul(p + 7, NULL, 10);
            for(i = 0; i < 4 && have < 16; i++) bytes[have++] = (unsigned char)(v >> (8 * i));
        }
        else if(!strncmp(p, "\t.byte\t", 7)) bytes[have++] = (unsigned char)strtoul(p + 7, NULL, 10);
        else if(!strncmp(p, "\t.zero\t", 7)) for(v = strtoul(p + 7, NULL, 10); v && have < 16; v--) bytes[have++] = 0;
    }
    tc_buf_free(&out);
    if(have < n) return NULL;
    for(i = 0; i < n; i++) snprintf(hex + 2 * i, 3, "%02x", bytes[n - 1 - i]);
    return hex;
}

/* Constants as they are written in a source, suffixes and all, against bits worked out by hand (and which
   GCC writes too: tests/host/cc1/run/fpconst.c is the same list, run). A hexadecimal constant is read
   exactly, as <float.h> needs for its limits; and a constant that is an operand has the 80 bits of its text,
   whatever its suffix, until a cast, an initialiser, an argument or a return rounds it. */
static void test_written(void) {
    static const struct { const char *type, *text, *bytes; } t[] = {
        { "float", "0x1.fffffep127F", "7f7fffff" }, { "float", "0x1.fffffep+127f", "7f7fffff" },
        { "float", "0x1p-23F", "34000000" }, { "float", "0x1p-126F", "00800000" }, { "float", "0x1p-149f", "00000001" },
        { "float", "0x1p-150f", "00000000" }, { "float", "0x1.8p-150f", "00000001" }, { "float", "0x.8p1f", "3f800000" },
        { "float", "0X1P0F", "3f800000" }, { "float", "0xAp-1f", "40a00000" }, { "float", "0x1.fp1f", "40780000" },
        { "float", "0xfp0f", "41700000" }, { "float", "0x.fp-1F", "3ef00000" }, { "float", "0x1.ep+1f", "40700000" },
        { "float", "0x1.000001p0f", "3f800000" }, { "float", "0x1.000003p0f", "3f800002" },
        { "float", "0x1.0000010000000001p0f", "3f800000" },             /* 80 bits first, then the tie goes to even */
        { "double", "0x1.fffffffffffffp1023", "7fefffffffffffff" }, { "double", "0x1p-52", "3cb0000000000000" },
        { "double", "0x1p-1022", "0010000000000000" }, { "double", "0x1p-1074", "0000000000000001" },
        { "double", "0x1p-1075", "0000000000000000" }, { "double", "0x1.8p-1075", "0000000000000001" },
        { "double", "0x1.00000000000008p0", "3ff0000000000000" }, { "double", "0x1.000000000000081p0", "3ff0000000000001" },
        { "double", "0x1.00000000000018p0", "3ff0000000000002" }, { "double", "0x1.ep+1", "400e000000000000" },
        { "double", "0x1.00000000000008000001p0", "3ff0000000000000" }, /* rounded twice, as GCC does */
        { "double", "1.00000000000000011102230246251565404236316680908203126", "3ff0000000000000" },
        { "double", "0x1p-1f", "3fe0000000000000" }, { "double", "0x1p-1L", "3fe0000000000000" },
        { "double", "0.1f", "3fb999999999999a" }, { "double", "(float)0.1f", "3fb99999a0000000" },
        { "long double", "0xf.fffffffffffffffp16380L", "7ffeffffffffffffffff" },
        { "long double", "0x1.fffffffffffffffep+16383l", "7ffeffffffffffffffff" },
        { "long double", "0x1p-63L", "3fc08000000000000000" }, { "long double", "0x1p-16382L", "00018000000000000000" },
        { "long double", "0x8p-16385L", "00018000000000000000" }, { "long double", "0x1p-16445L", "00000000000000000001" },
        { "long double", "0x1p-16446L", "00000000000000000000" }, { "long double", "0x1.8p-16446L", "00000000000000000001" },
        { "long double", "0x1.0000000000000001p0L", "3fff8000000000000000" },
        { "long double", "0x1.00000000000000018p0L", "3fff8000000000000001" },
        { "long double", "0x1.0000000000000003p0L", "3fff8000000000000002" }, { "long double", "0xfp0l", "4002f000000000000000" },
        { "long double", "0.1L", "3ffbcccccccccccccccd" }, { "long double", "0.1", "3ffbcccccccccccccccd" },
        { "long double", "0.1f", "3ffbcccccccccccccccd" }, { "long double", "(double)0.1", "3ffbccccccccccccd000" },
        { "int", "sizeof(0x1p0f)", "00000004" }, { "int", "sizeof(0x1p0F)", "00000004" }, { "int", "sizeof(0x1p0)", "00000008" },
        { "int", "sizeof(0x1p0l)", "0000000c" }, { "int", "sizeof(0x1p0L)", "0000000c" },
        { "int", "0.1f == 0.1", "00000001" }, { "int", "0.1f == 0.1L", "00000001" }, { "int", "(double)0.1 == 0.1", "00000000" },
        { "int", "(float)0.1f == 0.1f", "00000000" }, { "int", "(float)0.1 == (float)0.1f", "00000001" },
        { "int", "0.5f == 0.5", "00000001" }, { "int", "-0.1f == -0.1", "00000001" }, { "int", "+0.1f == 0.1", "00000001" },
        { "int", "0.1f + 0.2f == 0.1 + 0.2", "00000001" }, { "int", "0x1.0000000000000002p0 == 1.0", "00000000" },
        { "int", "(double)0x1.0000000000000002p0 == 1.0", "00000001" }, { "int", "0x1.0000000000000002p0f == 1.0f", "00000000" },
        { "int", "0x1.fffffep127F * 2 > 0x1.fffffep127F", "00000001" }, { "int", "(int)(4.35f * 100)", "000001b3" },
        { "int", "(int)((float)4.35f * 100)", "000001b2" },
        /* the second review. N1: a NaN made in static storage has the sign GCC's own arithmetic gives it (the
           machine's, where the program makes it, is in expect/second.s). M1: an integer against a constant */
        { "double", "0.0 / 0.0", "7ff8000000000000" },
        { "double", "0.0 / -0.0", "fff8000000000000" },
        { "double", "-(0.0 / 0.0)", "fff8000000000000" },
        { "double", "-0.0 / 0.0", "fff8000000000000" },
        { "double", "0.0 / 0.0 + 1", "7ff8000000000000" },
        { "double", "1.0 - 0.0 / 0.0", "7ff8000000000000" },
        { "double", "(0.0 / -0.0) / 2.0", "fff8000000000000" },
        { "double", "(0.0 / -0.0) + (0.0 / 0.0)", "fff8000000000000" },
        { "float", "0.0f / 0.0f", "7fc00000" },
        { "float", "-(0.0f / 0.0f)", "ffc00000" },
        { "long double", "0.0L / 0.0L", "7fffc000000000000000" },
        { "long double", "(1e4932L * 10) - (1e4932L * 10)", "7fffc000000000000000" },
        { "long double", "-(1e4932L * 10) + (1e4932L * 10)", "7fffc000000000000000" },
        { "long double", "0.0L * (1e4932L * 10)", "7fffc000000000000000" },
        { "long double", "-0.0L * (1e4932L * 10)", "ffffc000000000000000" },
        { "long double", "-(1e4932L * 10) / (1e4932L * 10)", "ffffc000000000000000" },
        { "int", "16777217.0f == 16777217", "00000001" },
        { "int", "4294967295u == 4294967296.0f", "00000000" },
        { "int", "(float)16777217.0f == 16777217", "00000001" },
        { "int", "16777217 < (1 ? 16777218.0f : (float)0)", "00000001" },
        { "int", "9007199254740993ULL > 9007199254740992.0", "00000001" },
        { "int", "9007199254740993ULL > (double)9007199254740992.0", "00000000" }
    };
    unsigned i;

    for(i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
        const char *got = object_bytes(t[i].type, t[i].text, (int)strlen(t[i].bytes) / 2);

        checks++;
        if(!got || strcmp(got, t[i].bytes)) {
            failures++;
            printf("FAIL written: %s x = %s; is %s, not %s\n", t[i].type, t[i].text, got ? got : "not compiled", t[i].bytes);
        }
    }
}

/* --- sources that must be refused, and sources that must not ------------------------------ */

struct bad {
    const char *src;
    int line;                   /* of the first message */
    const char *words;          /* in it */
};

static const struct bad bad[] = {
    { "int f(void) { return x; }", 1, "'x' is not declared" },
    { "int f(void) {\n  int a;\n  a = ;\n  return a; }", 3, "an expression is needed" },
    { "int f(void) { return 1 }", 1, "expected ';'" },
    { "int f(void) { int a = 1; a(); return a; }", 1, "not a function" },
    { "int g(int); int f(void) { return g(); }", 1, "too few arguments" },
    { "int g(int); int f(void) { return g(1, 2); }", 1, "too many arguments" },
    { "int f(void) { 3 = 4; return 0; }", 1, "cannot be assigned" },
    { "int f(void) { const int c = 1; c = 2; return c; }", 1, "const" },
    { "struct s { int a; }; int f(void) { struct s v; return v.b; }", 1, "no member 'b'" },
    { "int f(void) { int a; return a.b; }", 1, "not a structure" },
    { "int f(int *p) { return p->x; }", 1, "not a structure" },
    { "struct s; int f(struct s *p) { return p->x; }", 1, "only declared" },
    { "int f(void) { int a; return *a; }", 1, "needs a pointer" },
    { "int f(void) { return &3; }", 1, "'&' needs" },
    { "struct s { int a; } v; int f(void) { return v + 1; }", 1, "cannot take these operands" },
    { "int f(double d) { return d % 2; }", 1, "cannot take these operands" },
    { "int f(int *p, double d) { return p + d; }", 1, "cannot take these operands" },
    { "int f(void) { break; return 0; }", 1, "'break' outside" },
    { "int f(void) { continue; return 0; }", 1, "'continue' outside" },
    { "int f(int a) { switch(a) { case 1: case 1: return 2; } return 0; }", 1, "occurs twice" },
    { "int f(int a) { case 1: return a; }", 1, "outside any switch" },
    { "int f(int a) { switch(a) { default: default: return 2; } return 0; }", 1, "second 'default'" },
    { "int f(int a) { goto out; return a; }", 1, "never defined" },
    { "int f(int a) { l: l: return a; }", 1, "defined twice" },
    { "int f(void) { return 1; }\nint f(void) { return 2; }", 2, "defined twice" },
    { "int a = 1;\nint a = 2;", 2, "defined twice" },
    { "int a;\ndouble a;", 2, "declared again" },
    { "int f(int);\nint f(double);", 2, "declared again" },
    { "void f(void) { int a; int a; }", 1, "declared twice" },
    { "struct s { int a; int a; };", 1, "declared twice" },
    { "struct s { int a; };\nstruct s { int b; };", 2, "defined twice" },
    { "enum e { A, A };", 1, "declared twice" },
    { "int a[-1];", 1, "negative size" },
    { "int n; int a[n];", 1, "must be a constant" },
    { "void f(int n) { int a[n]; }", 1, "variable length arrays" },
    { "struct s v;", 1, "size is not known" },
    { "int a[];", 1, "size is not known" },
    { "void v;", 1, "declared void" },
    { "int f(void) { struct s { int a; } v; struct t { int a; } w; v = w; return 0; }", 1, "incompatible types" },
    { "int *f(void) { struct s { int a; } v; return v; }", 1, "incompatible types" },
    { "int f(void) { int a[2] = { 1, 2, 3 }; return a[0]; }", 1, "more initialisers" },
    { "int f(void) { int a = { 1, 2 }; return a; }", 1, "expected '}'" },
    { "int g(void); int a = g();", 1, "not a constant" },
    { "int f(void) { static int a = f(); return a; }", 1, "not a constant" },
    { "char s[2] = \"abc\";", 1, "longer than the array" },
    { "struct s { int a; } v = { .b = 1 };", 1, "no member 'b'" },
    { "int a[2] = { [5] = 1 };", 1, "outside the array" },
    { "int f(void) { return sizeof(void); }", 1, "size is not known" },
    { "int f(void) { return (struct s { int a; })1; }", 1, "cast that cannot be made" },
    { "int f(double d) { return (int *)d != 0; }", 1, "cast that cannot be made" },
    { "void g(void); int f(void) { return g() + 1; }", 1, "cannot take these operands" },
    { "void g(void); int f(void) { int a = g(); return a; }", 1, "incompatible types" },
    { "void f(void) { return 1; }", 1, "returns void" },
    { "int f(void) { int a; a++ = 1; return a; }", 1, "cannot be assigned" },
    { "int f(void) { struct { int b : 3; } s; return *&s.b; }", 1, "no address" },
    { "struct s { int b : 40; };", 1, "wider than its type" },
    { "struct s { float b : 3; };", 1, "integer type" },
    { "struct s { long long b : 3; };", 1, "64-bit" },
    { "int f(void) { return 08; }", 1, "not octal" },
    { "int f(void) { return 1.5e; }", 1, "malformed" },
    { "int f(void) { return 'a; }", 1, "does not end" },
    { "char *f(void) { return \"abc; }", 1, "does not end" },
    { "int f(void) { return 1 @ 2; }", 1, "stray '@'" },
    { "int f(void) { /* never closed", 1, "comment that does not end" },
    { "int f(void) { return 0;", 1, "expected '}'" },
    { "int f(void) { asm(\"nop\"); return 0; }", 1, "inline assembly" },
    { "int f(void) { return ({ 1; }); }", 1, "an expression is needed" },
    { "int f(void) { int g(void) { return 1; } return g(); }", 1, "inside a function" },
    { "_Complex double z;", 1, "_Complex" },
    { "int x __attribute__((section(\"x\")));", 1, "'section' is not supported" },
    { "#pragma pack(1)\nint x;", 1, "#pragma pack" },
    { "#include <stdio.h>\nint x;", 1, "directive" },
    { "typeof(int) x;", 1, "not a type" },
    { "int f(void) { return __builtin_popcount(3); }", 1, "", },    /* a warning: called without being declared */
    { "int x = L\"wide\"[0];", 1, "wide string" },
    { "short long x;", 1, "do not make a type" },
    { "unsigned double x;", 1, "do not make a type" },
    { "int f(int a, int a) { return a; }", 1, "two parameters" },
    { "int f(int) { return 0; }", 1, "has no name" },
    { "int f(void) { int a; return a ? f : 2.5; }", 1, "do not go together" },
    { "union u { int a; } v; int f(void) { return !v; }", 1, "number or a pointer" },
    { "union u { int a; } v; int f(void) { if(v) return 1; return 0; }", 1, "number or a pointer" },
    { "int f(double d) { switch(d) { } return 0; }", 1, "needs an integer" },
    { "int a[3]; int b[3]; void f(void) { a = b; }", 1, "cannot be assigned" },
    { "int f(void);\nint f = 3;", 2, "declared again" },
    { "static int f(void);\nint g(void) { return 1; }\nextern int h;\nstatic int h;", 4, "static here" },
    { "void f(int *p, void *v) { *v = 1; }", 1, "pointer to void" },
    { "int f(char *p, int *q) { return p - q; }", 1, "different types" },
    { "struct s { int a; struct s b; };", 1, "incomplete type" },
    { "const char *f(void) { return __func__; }\nconst char *x = __func__;", 2, "outside any function" },
    { "_Static_assert(sizeof(int) == 8, \"no\");", 1, "static assertion failed" },
    { "int f(void) { int i; for(i = 0; i < 3; i++) int j = i; return 0; }", 1, "put it in braces" },
    { "void f(void) { va_start; }", 1, "'va_start' is not declared" },
    { "void f(int a) { __builtin_va_list ap; __builtin_va_start(ap, a); }", 1, "takes no variable arguments" },
    { "int a[0x7fffffff][2];", 1, "too large" },
    /* the first review's findings: what must be refused (the rest of them are in tests/host/cc1/run/review.c) */
    { "struct F { int n; int d[]; } f = { 1, { 2, 3 } };", 1, "flexible array member" },
    { "struct F { int n; int d[]; };\nvoid g(void) { struct F l = { 1, { 2, 3, 4, 5 } }; }", 2, "flexible array member" },
    { "struct F { int n; int d[]; } f = { 1, 2 };", 1, "flexible array member" },
    { "struct F { int n; int d[]; } f = { .d[1] = 2 };", 1, "flexible array member" },
    { "struct F { int n; int d[]; } f = { .d = { 2 } };", 1, "flexible array member" },
    { "struct F { int n; char s[]; } f = { 1, \"ab\" };", 1, "flexible array member" },
    { "enum E { A = 0xffffffff, B = -1 };", 1, "'A' does not fit an int" },
    { "enum E { A = 0x80000000 };", 1, "does not fit an int" },
    { "enum E { A = 0x7fffffff, B };", 1, "'B' does not fit an int" },
    { "enum P { X, Y } __attribute__((packed));", 1, "'packed' is not supported on an enum" },
    { "enum __attribute__((aligned(8))) P { X, Y };", 1, "'aligned' is not supported on an enum" },
    /* packed and aligned on a member and aligned on a typedef are obeyed; what is still refused of them */
    { "struct s { int b : 3 __attribute__((aligned(4))); };", 1, "'aligned' is not supported on a bit-field" },
    { "typedef int T1 __attribute__((aligned(1)));", 1, "lowers a type's alignment" },
    { "typedef void V __attribute__((aligned(8)));", 1, "has no objects" },
    { "typedef int T8 __attribute__((aligned(8)));\nT8 a[2];", 2, "aligned more strictly than their size" },
    { "typedef int T8 __attribute__((aligned(8)));\nvoid f(T8 x);", 2, "a parameter of a type aligned more strictly" },
    { "typedef int T8 __attribute__((aligned(8)));\nint f(x) T8 x; { return x; }", 2, "a parameter of a type aligned more strictly" },
    { "struct S { int a; } __attribute__((aligned(8))) s; void g(int, ...);\nvoid f(void) { g(1, s); }", 2, "an argument of a type aligned more strictly" },
    { "struct S { int a; } __attribute__((aligned(8)));\nint f(__builtin_va_list ap) { return __builtin_va_arg(ap, struct S).a; }", 2, "never passed" },
    { "typedef int *T8 __attribute__((packed));", 1, "'packed' is not supported on a typedef" },
    { "void f(int x __attribute__((aligned(8))));", 1, "'aligned' is not supported on a parameter" },
    { "int f(void) __attribute__((aligned(16)));", 1, "'aligned' is not supported on a function" },
    { "__attribute__((aligned(16))) int f(void) { return 0; }", 1, "'aligned' is not supported on a function" },
    { "struct s { int a; } v __attribute__((packed));", 1, "'packed' is not supported on an object" },
    { "int x = sizeof(__attribute__((aligned(8))) int);", 1, "'aligned' is not supported on a type name" },
    { "int f();\nint g(void) { return f(1.5f); }\nint f(float x) { return (int)x; }", 3, "declared again as something else" },
    { "int f();\nint f(char c);", 2, "declared again as something else" },
    { "int f(short s);\nint f();", 2, "declared again as something else" },
    { "int f();\nint f(int a, ...);", 2, "declared again as something else" },
    { "struct S { int a[4]; }; int x = __builtin_offsetof(struct S, a[0x7fffffffffffffff]);", 1, "offsetof: an index no object has" },
    { "struct S { int a[4]; }; int x = __builtin_offsetof(struct S, a[0x7fffffff]);", 1, "offsetof: an offset no object has" },
    { "char a[] = { [0x7ffffffe] = 1, 2, 3 };", 1, "an array too large" },
    { "char a[] = { [0x7ffffffe] = 1 };", 1, "'a' is too large for a program" },
    { "char a[] = { [0x1ffffffe] = 1 };", 1, "256 MB" },
    { "int a[] = { [0x7ffffffe] = 1 };", 1, "an index outside the array" },
    { "struct G { char c[0x7ffffff0]; };\nvoid f(struct G a, struct G b, struct G c) { }", 2, "too large together" },
    { "struct G { char c[0x7ffffff0]; } g;\nvoid h(struct G a, ...);\nvoid k(void) { h(g, g, g); }", 3, "too large together" },
    { "struct s { int f(void); };", 1, "cannot be a function" },
    { "struct s { void a[3]; };", 1, "size is not known" },
    { "char a[0x7fffffff]; char b[0x7fffffff]; int f(void) { char c[0x7fffffff]; return 0; }", 1, "too large" },
    /* the second review: a prototype against an old-style definition (M2), a bit-field of an aligned typedef (M3),
       attributes where GCC does not obey them (S2), what a block said of the file's names and the rest of N2,
       an integer compared with a floating constant (M1) */
    { "float f(x) float x; { return x; }\nfloat f(float);", 2, "declared again as something else" },
    { "int f(int, int); int f(a) int a; { return a; }", 1, "has 1 parameters and its prototype on line 1 has 2" },
    { "int f(a) int a; { return a; }\nint f(int, int);", 2, "declared again as something else" },
    { "int f(c) char c; { return c; }\nint f(char);", 2, "declared again as something else" },
    { "int f(p) char *p; { return 0; }\nint f(int *);", 2, "declared again as something else" },
    { "int f(a) int a; { return a; }\nint f(int a, ...);", 2, "declared again as something else" },
    { "int f(short); int f(s) int s; { return s; }", 1, "'s' does not match the prototype" },
    { "int f(unsigned char); int f(c) char c; { return c; }", 1, "'c' does not match the prototype" },
    { "int f(int *); int f(p) const int *p; { return 0; }", 1, "'p' does not match the prototype" },
    { "int f(long); int f(a) int a; { return a; }", 1, "'a' does not match the prototype" },
    { "int f(float);\nint f(x) double x; { return 0; }", 2, "'x' does not match the prototype of 'f' on line 1" },
    { "int f(int, float); int f(a, b) int a; { return a; }", 1, "'b' does not match the prototype" },
    { "enum e { A }; int f(enum e); int f(x) int x; { return 0; }", 1, "'x' does not match the prototype" },
    { "double g(int, float); double g(a, b) int a; float b; { return a + b; }\ndouble g(int, double);", 2, "declared again as something else" },
    { "int f(void); int f(a) int a; { return 0; }", 1, "has 1 parameters and its prototype on line 1 has 0" },
    { "int f(int); int f() { return 0; }", 1, "has 0 parameters and its prototype on line 1 has 1" },
    { "int f() { return 0; }\nint f(int);", 2, "declared again as something else" },
    { "void u(void) { int f(float); }\nint f(x) float x; { return 0; }", 2, "declared again as something else (first on line 1)" },
    { "typedef int T8 __attribute__((aligned(8)));\nstruct b { char c; T8 x:3; char d; };", 2, "a bit-field of a type with the attribute 'aligned'" },
    { "typedef short S4 __attribute__((aligned(4)));\nstruct b { char c; const S4 x:3, y:3; };", 2, "a bit-field of a type with the attribute 'aligned'" },
    { "struct s { int x; } __attribute__((packed(2)));", 1, "'packed' takes no argument" },
    { "struct m { char c; int (*fp __attribute__((packed)))(void); };", 1, "expected ')' before '__attribute__'" },
    { "int (x __attribute__((aligned(8))));", 1, "expected ')' before '__attribute__'" },
    { "struct x { char c; int * __attribute__((aligned(8))) a[2]; };", 1, "elements aligned more strictly than their size" },
    { "struct x { char c; int * __attribute__((aligned(2))) p; };", 1, "less than a pointer's own 4" },
    { "void g(void) { int f(); }\nint f(float x) { return 0; }", 2, "declared again as something else (first on line 1)" },
    { "void g(void) { extern int f(int); }\ndouble f(int x) { return 0; }", 2, "declared again as something else (first on line 1)" },
    { "void f(void) { extern int v; }\nfloat v;", 2, "declared again as something else (first on line 1)" },
    { "void g(void) { extern int v; }\nstatic int v;", 2, "'v' is static here and was not on line 1" },
    { "void g(void) { int f(int); }\nstatic int f(int x) { return x; }", 2, "'f' is static here and was not on line 1" },
    { "void g(void) { extern int v; }\nvoid h(void) { extern float v; }", 2, "declared again with another type (first on line 1)" },
    { "void g(void) { int f(int); }\nvoid h(void) { int f(float); }", 2, "declared again with another type (first on line 1)" },
    { "void h(void) { double g(int); }\nint main(void) { return g(1); }", 2, "was declared with another type on line 1" },
    { "typedef void VOID; int f(register VOID);", 1, "takes no storage class" },
    { "int f(register void);", 1, "takes no storage class" },
    { "_Static_assert(16777217.0f != 16777217, \"an integer against a constant is compared exactly\");", 1, "a static assertion failed" },
    { "_Static_assert((float)16777216.0f != 16777217, \"against a cast it is rounded first\");", 1, "a static assertion failed" },
    /* the third review: declarations with linkage inside blocks (what may come twice, what must agree, and with
       what), qualifiers between the declarations of one object, a typedef's name declared anew at file scope */
    { "int f(void) {\n extern int x;\n extern float x; return 0; }", 3, "'x' is declared again with another type (first on line 2)" },
    { "int f(void) { int x; extern int x; return x; }", 1, "'x' is declared twice in this block" },
    { "int f(void) { extern int x; int x; return x; }", 1, "'x' is declared twice in this block" },
    { "int f(void) { static int x; extern int x; return x; }", 1, "'x' is declared twice in this block" },
    { "int f(void) { extern int a[3]; extern int a[4]; return 0; }", 1, "'a' is declared again with another type" },
    { "int f(void) { extern int x; extern const int x; return x; }", 1, "'x' is declared again with another type" },
    { "void f(void) { extern int a[]; }\nvoid g(void) { extern int a[3]; }\nvoid h(void) { extern int a[4]; }", 3, "'a' is declared again with another type (first on line 1)" },
    { "void f(void) { int k(); }\nvoid g(void) { int k(int); }\nvoid h(void) { int k(double); }", 3, "'k' is declared again with another type (first on line 1)" },
    { "void f(void) { extern const int x; }\nint x;", 2, "'x' is declared again as something else (first on line 1)" },
    { "void f(void) { extern int x; }\nvoid g(void) { extern const int x; }", 2, "'x' is declared again with another type (first on line 1)" },
    { "int x;\nvoid f(void) { extern const int x; }", 2, "'x' is declared again with another type (first on line 1)" },
    { "void f(void) { extern int *p; }\nint *const p = 0;", 2, "'p' is declared again as something else" },
    { "extern const int x;\nint x;", 2, "'x' is declared again as something else (first on line 1)" },
    { "extern int x; volatile int x;", 1, "'x' is declared again as something else" },
    { "static int s;\nint f(void) { int s = 1; { extern int s; return s; } }", 2, "'s' is extern here, where the file's is hidden, and static on line 1" },
    { "int s;\nint f(void) { int s = 1; { extern float s; return 0; } }", 2, "'s' is declared again with another type (first on line 1)" },
    { "double k(double x) { return x; }\nint f(void) { float k(); return 0; }", 2, "'k' is declared again with another type (first on line 1)" },
    { "int f(void) {\n double k(double);\n { double k(int); return 0; } }", 3, "'k' is declared again with another type (first on line 2)" },
    { "int f(void) { double k(float); { double k(); } return 0; }", 1, "'k' is declared again with another type" },
    { "typedef int T;\nint (T);", 2, "'T' is declared again as something else (first on line 1)" },
    { "typedef int T; T (T);", 1, "'T' is declared again as something else" },
    /* the fourth round: an object of static storage, or a file's objects together, that no program has room for
       (MAX_STATIC in cc1.h): said here with the line, not left to the assembler and the linker */
    { "char a[0x7ffffff0] = { 1 };\nint main(void) { return a[0]; }", 1, "'a' is too large for a program: 2147483632 bytes, and a program's objects have 1020 MB in all" },
    { "int x;\nstatic char a[0x7ffffff0]; static char b[0x7ffffff0]; static char c2[0x7ffffff0];\nint main(void) { return a[0] + b[0] + c2[0]; }", 2, "'a' is too large for a program" },
    { "char a[0x3fc00001];", 1, "'a' is too large for a program: 1069547521 bytes" },
    { "char a[0x20000000]; char b[0x1fc00000];\nchar c;", 2, "the file's objects are too large together for a program: with 'c' they pass 1020 MB" },
    { "char a[0x20000000] = { 1 }; static const char b[0x1fc00000] = { 2 };\nint f(void) { static char c[2]; return c[0]; }", 2, "too large together for a program: with 'c'" },
    { "char a[0x3fc00000] = { 1 };\nint y = 2;", 2, "too large together for a program: with 'y'" },
    { "int main(void) {\n static char a[0x40000000];\n return a[0]; }", 2, "'a' is too large for a program" },
    { "struct g { char c[0x40000000]; };\nchar *p = ((struct g){ { 1 } }).c;", 2, "a compound literal is too large for a program" },
};

struct warned {
    const char *src;
    const char *words;
};

static const struct warned warned[] = {
    { "int f(void) { return g(1); }", "called without being declared" },
    { "int f(void) { return g(1) + g(2); }\nint h(void) { return g(3); }\nint g(int a) { return a; }", "called without being declared" },
    { "int f(int *p) { char *q = p; return *q; }", "incompatible pointer type" },
    { "int f(int a) { char *q = a; return *q; }", "pointer from an integer" },
    { "int f(char *p) { int a = p; return a; }", "integer from a pointer" },
    { "int f(const char *p) { char *q = p; return *q; }", "discards a qualifier" },
    { "int f(int a) { if(a) return; return 1; }", "'return' with no value" },
    { "int f(int *p, char *q) { return p == q; }", "pointers to different types" },
    { "int f(int *p) { return p == 3; }", "a pointer and an integer" },
    { "int f(void) { return 'ab'; }", "several characters" },
    { "int f(int a) { return a / 0; }", "division by zero" },
    { "void g(char *); void f(int *p) { g(p); }", "incompatible pointer type" },
    { "long long x = 18446744073709551615;", "so large that it is unsigned" },
    { "extern int x = 1;", "extern and initialised" },
    { "struct n2 { char c; int * __attribute__((packed)) p; }; struct n4 { char c; char * const __attribute__((packed)) a[2]; }; struct n5 { char c; int * __attribute__((packed)) * __attribute__((packed)) pp; }; _Static_assert(sizeof(struct n2) == 8 && __builtin_offsetof(struct n2, p) == 4 && sizeof(struct n4) == 12 && sizeof(struct n5) == 8, \"packed among a pointer's qualifiers packs nothing\");", "'packed' on a pointer is ignored" },
};

/* What must be taken without a word: corners of the grammar and the type rules. */
static const char *const good[] = {
    "/* the fourth round: as much static storage as a program has room for, an extern object of any size, a frame of 1 GB */ char a[0x20000000]; static char b[0x1fc00000]; extern char e[0x7ffffff0]; int f(void) { char c[0x3ffffff0]; c[0] = 1; return c[0x3fffffef] + e[0] + a[0] + b[0]; }",
    "char a[0x3fc00000] = { 1 };",
    "/* the third review: block declarations */ double k(double x) { return x * 2; } int f(void) { double k(); extern int x; extern int x; int g(void); int g(void); double h(); double h(double); { double k(); return (int)k(1) + x + g() + (int)h(1); } } int x; int a[3]; int f2(void) { extern int a[]; extern int a[3]; return (int)sizeof a; } int f3(void) { extern int b[4]; { extern int b[]; { extern int b[]; return (int)sizeof b; } } } int b[4]; _Static_assert(sizeof a == 12, \"a\");",
    "/* a block's extern against others */ void f(void) { extern int a[]; } void g(void) { extern int a[3]; } void h(void) { extern int a[3]; } void f2(void) { extern const int x; } const int x = 1; extern const char m[]; const char m[] = \"x\"; typedef const int CI; extern CI y; const int y = 2; static int s; int f3(void) { { extern int s; return s; } } int t; int f4(void) { int t = 1; { extern int t; return t; } } static int sg(void); int f5(void) { int sg = 1; { int sg(void); return sg(); } } static int sg(void) { return 1; } int f6(void) { static int u; { extern int u; return u; } } int f7(int v) { { extern int v; return v; } }",
    "/* a typedef's name declared anew */ typedef int T; typedef char U; int f(void) { int (T); T = 3; return T + 1; } int g(void) { int ((T)) = 5; return T; } int h(void) { T (T) = 6; return T; } int k(void) { char (U)[3]; int (T)(void); return (int)sizeof U; } int m(void) { int (T), (V) = 2; T = 1; return T + V; } struct s { int (T); char (U); T (V); }; int n(void) { struct s v; v.T = 4; v.U = 5; return v.T + v.U; } int w(int (T)); int w(int (*p)(T)) { return p(8); } int q(x) int (x); { return x; } _Static_assert(sizeof(int (*)(T)) == 4 && sizeof(struct s) == 12, \"sizes\");",
    "/* the second review, M1 */ _Static_assert(16777217.0f == 16777217 && (4294967295u == 4294967296.0f) == 0 && 9007199254740993LL != 9007199254740992.0, \"exactly, against a constant\"); _Static_assert((float)16777217.0f == 16777217 && -(float)(-16777216.0f) == 16777217 && (float)16777217 == 16777217 && 9007199254740993LL == (double)9007199254740992.0, \"rounded first, against a cast\"); _Static_assert(((0 ? -16777216.0f : (float)16777216.0f) == 16777217) == 0 && ((float)16777217 + 0 == 16777217) == 0 && (1 ? 16777216.0f : (float)1.0f) != 16777217, \"a ?: either of whose results is a constant, a sum\");",
    "/* M2 */ int f(int); int f(c) char c; { return c; } double g(double); double g(x) float x; { return x; } int h(char); int h(c) char c; { return c; } int k(c) char c; { return c; } int k(int); double m(x) float x; { return x; } double m(double); int v(int a, ...); int v(a) int a; { return a; } void q(const int); void q(a) int a; { } int r(int *); int r(a) int a[]; { return a[0]; } int s(void); int s() { return 0; } enum e { A }; int t(enum e); int t(x) unsigned x; { return 0; } double w(int, float); double w(a, b) int a; float b; { return a + b; } double w(int, float); double (*wp)(int, float) = w; int z() { return 0; } int z(void);",
    "/* S1 */ int ((x)); char ((c)); double ((d)) = 1.5; int ((f))(void) { return 0; } int (*((p)))(void); int g(int ((a))) { return a; } char (((c3))); double ((*dp)); char ((ca))[3]; char (((cb))[5]); char ((*(pa))[7]); short (((*(fp2))))(int); char (*((*pp))); double (((da)[2]))[3]; struct s { char ((m)); double ((n))[2]; char ((*(q))); int (((b))) : 3; }; _Static_assert(sizeof(x) == 4 && sizeof(c) == 1 && sizeof(d) == 8 && sizeof(c3) == 1 && sizeof(*dp) == 8 && sizeof(ca) == 3 && sizeof(cb) == 5 && sizeof(*pa) == 7 && sizeof(p) == 4 && sizeof(fp2(0)) == 2 && sizeof(**pp) == 1 && sizeof(da) == 48, \"each has the type after its parentheses\"); _Static_assert(sizeof(char ((*))[6]) == 4 && sizeof(double (((*)))) == 4 && sizeof(struct s) == 28, \"abstract ones and members too\"); int h(void) { char ((lc)) = 1; double (((ld))) = 2; return sizeof(lc) + sizeof(ld) + f(); }",
    "/* S2, M3 */ struct n6 { char c; int * __attribute__((aligned(8))) p; }; struct me { char c; int (* __attribute__((aligned(8))) p)(void); }; struct nb { char c; int * __attribute__((aligned(8))) ((p)); }; struct nc { char c; int * __attribute__((aligned(8))) * p; int * __attribute__((aligned(8))) (*f)(void); }; struct nd { char c; int * __attribute__((aligned(8))) p; } __attribute__((packed)); int * __attribute__((aligned(8))) fa(void); _Static_assert(sizeof(struct n6) == 16 && __builtin_offsetof(struct n6, p) == 8 && sizeof(struct me) == 16 && sizeof(struct nb) == 16 && sizeof(struct nc) == 12 && sizeof(struct nd) == 5, \"aligned among a pointer's qualifiers is that pointer type's\"); typedef int T4 __attribute__((aligned(4))); struct t1 { char c; T4 x:3; char p; }; _Static_assert(sizeof(struct t1) == 4 && __builtin_offsetof(struct t1, p) == 2, \"a typedef with the type's own alignment\"); struct pe { char c; int x; } __attribute__((packed())); _Static_assert(sizeof(struct pe) == 5, \"packed()\");",
    "/* N2 */ void g(void) { int f(); extern int v; } int f(int x) { return x; } int v = 3; void h(void) { int f(int); extern int v; } void k(void) { extern int w[]; } int w[3]; void l(void) { double u(int); } void n(void) { double u(int); }",
    "typedef int T; T f(T T) { return T; }",
    "struct s { int a; }; typedef struct s s; s v; struct s w; int f(void) { s s; s.a = 1; return s.a; }",
    "int (*f(int a))(int) { return 0; }  int (*(*g)(void))[3];  int *(*h[3])(int (*)(void), ...);",
    "void f(int a[], int b[3], int c[static 3], int d[const], int (*e)(void), int g(void)) { a = b; c = d; e = g; }",
    "int f(a, b) int a; char *b; { return a + *b; }",
    "int f(); int f(int a, char *b) { return a + *b; }  int g() { return f(1, \"x\"); }",
    "enum e { A, B = A + 5, C }; enum e x = C; int y[C];",
    "struct s { int a; struct s *next; struct t *other; }; struct t { struct s in; };",
    "struct { int a; union { int b; float c; }; struct { int d; }; } v; int f(void) { return v.a + v.b + v.d; }",
    "int f(void) { struct s { int a; } v = { 1 }; { struct s { char c; } w = { 2 }; v.a += w.c; } return v.a; }",
    "int x; int x; extern int x; int x = 3; static int y; static int y;",
    "static int f(void); int g(void) { return f(); } static int f(void) { return 1; }",
    "int f(void) { extern int g(int); extern int v; return g(v); }",
    "int f(void) { int a = 1; { int a = a; (void)a; } l: ; goto l; }",
    "const char *f(void) { static const char *const t[] = { \"a\", \"b\" }; return t[1]; }",
    "int f(void) { char a[] = \"x\" \"y\"; char b[3] = \"abc\"; char c[2][3] = { \"ab\", \"cd\" }; return sizeof(a) + b[2] + c[1][1]; }",
    "double f(void) { return 1.5f + .5 + 5. + 1e3 + 0x1p3 + 1.L + 1e-2f; }",
    "long long f(void) { return 1 + 1u + 1l + 1ul + 1lu + 1ll + 1ull + 1LLU + 0x7fffffff + 0xffffffff + 0777; }",
    "int f(void) { return sizeof(int[3]) + sizeof(struct { int a; }) + sizeof(int (*)(void)) + sizeof &f; }",
    "int f(int a) { return a ? a : -a, !a, ~a, +a, a++, a--, ++a, --a, a += 1, a <<= 2, (void)a, a; }",
    "void *f(void *p, char *q, const int *r) { p = q; q = p; p = 0; q = (void *)0; return p ? p : r ? (void *)q : 0; }",
    "int f(void) { int a[3] = { [2] = 1, [0] = 2 }; struct { int x, y; } p = { .y = 1, .x = 2 }, q[2] = { [1].x = 3 }; return a[0] + p.x + q[1].x; }",
    "int f(void) { return ((struct { int a, b; }){ 1, 2 }).b + (int[]){ 1, 2, 3 }[2] + *(char *)&(int){ 5 }; }",
    "inline int f(int a) { return a; }  extern inline int g(int a) { return a; }  static inline int h(int a) { return a; }",
    "int f(void) __attribute__((noreturn)); int g(const char *, ...) __attribute__((format(printf, 1, 2))); static int h __attribute__((unused));",
    "struct __attribute__((packed)) p { char c; int i; }; struct q { char c; int i; } __attribute__((aligned(16))); int a[sizeof(struct p) == 5 ? 1 : -1]; int b[sizeof(struct q) == 16 ? 1 : -1];",
    "typedef __builtin_va_list va; int f(int n, ...) { va a, b; int r; __builtin_va_start(a, n); __builtin_va_copy(b, a); r = __builtin_va_arg(a, int) + __builtin_va_arg(b, int); __builtin_va_end(a); __builtin_va_end(b); return r; }",
    "struct s { int a; char b; double c; }; int o[__builtin_offsetof(struct s, c) == 8 ? 1 : -1]; int p[(int)&((struct s *)0)->b == 4 ? 1 : -1];",
    "_Bool b = 1; _Static_assert(sizeof(long double) == 12, \"abi\"); _Static_assert(sizeof(long long) == 8, \"abi\");",
    "int f(void) { return __builtin_isnan(1.0) + __builtin_isinf(__builtin_huge_val()) + __builtin_isfinite(__builtin_inff()) + (__builtin_nanf(\"\") != 0); }",
    "const char *f(void) { return __func__; }",
    "int f(void) { for(int i = 0; i < 3; i++) { int i = 5; (void)i; } for(;;) break; do ; while(0); while(0) ; return 0; }",
    "int f(int x) { switch(x) { case 1: { int y = 2; return y; } case 2: case 3: default: break; } return 0; }",
    "struct s { unsigned a : 3; int : 0; int b : 5; unsigned : 2; _Bool c : 1; } v = { 1, 2, 1 };",
    "struct s { int n; char d[]; }; int f(struct s *p) { return p->d[p->n]; }",
    "int a[] = { 1, 2, 3, }; int n = sizeof a / sizeof *a; char *names[] = { \"a\", \"b\", 0 }; int *p = &a[1], *q = a + 2; long d = (long)&n;",
    "# 1 \"a.c\"\n# 1 \"a.h\" 1\nint x;\n# 2 \"a.c\" 2\n#line 9 \"b.c\"\nint y;\n#pragma once\nint z;",
    "int f(void) { return '\\n' + '\\x41' + '\\101' + '\\\\' + '\\'' + L'a' + \"\\a\\b\\f\\r\\t\\v\\e\\?\\\"\\0\"[0] + \"\\u00e9\"[0]; }",
    "/* a comment */ int x; // another\nint y<:2:> = <% 1, 2 %>;",
    "int f(void) { unsigned char c = 1; signed char d = 2; unsigned short e = 3; long double l = c; float g = d; return c + d + e + (int)l + (int)g; }",
    "typedef struct list list; struct list { list *next; }; int f(list *l) { int n = 0; for(; l; l = l->next) n++; return n; }",
    "extern int a[]; int f(void) { return a[1]; } int a[4];",
    "int f(void); int (*p)(void) = f; int (*q)(void) = &f; int f(void) { return p == q && (*p)() && (**q)() && p(); }",
    "void f(void) { ; ; { } { ; } }  ;",
    /* the first review's findings, where a constant expression can hold the fix */
    "typedef void VOID; int f(VOID) { return 0; } int g(VOID); int h(void) { return f() + g(); }",
    "int m[][2] = { 1, 2, 3, 4 }; struct P { int x, y; } ps[] = { { 1, 2 }, 3, 4, 5, 6 }, pd[] = { [2].x = 1 }; char cs[][4] = { [1][0] = 'a' }; int md[][2] = { { 1, 2 }, 3, 4, 5, 6 }; _Static_assert(sizeof m == 16 && sizeof ps == 24 && sizeof pd == 24 && sizeof cs == 8 && sizeof md == 24, \"sizes\");",
    "int f(void) { int guard = 7; int n[][2] = { 1, 2, 3, 4, 5, 6, 7, 8 }; _Static_assert(sizeof n == 32, \"n\"); return guard + n[3][1]; }",
    "_Static_assert(!(-1L < 1u) && sizeof(1L + 1u) == 4 && (-1L) / 2u == 2147483647 && (1 ? -1L : 1u) > 0 && -1LL < 1u, \"long meets unsigned int in unsigned long\");",
    "struct K { char a:5; char b:5; char c:5; int t; } __attribute__((packed)); struct L { char a:3; int b:30; int t; } __attribute__((packed)); struct M { int a:20; } __attribute__((packed)); struct N { char a:3; int :0; char b:3; } __attribute__((packed)); _Static_assert(sizeof(struct K) == 6 && sizeof(struct L) == 9 && sizeof(struct M) == 3 && sizeof(struct N) == 5, \"packed as GCC packs\");",
    "_Static_assert((long long)(char *)0x80000000u < 0 && (unsigned long long)(char *)0x80000000u == 0xffffffff80000000ULL && (long long)(char *)0x7fffffff > 0, \"a pointer widens as a signed number\");",
    "int a[4], x; int d = &a[3] - &a[1], n = &x != 0, z = &x == 0, t = &x ? 1 : 2, l = !&x, both = &x && a, same = &a[1] == a + 1; _Bool b = &x;",
    "int f(); int f(int a, double b, char *c) { return a + (int)b + *c; }",
    "int f(int a, double b); int g(void) { return f(1, 2.0); } int f(int a, double b) { return a + (int)b; }",
    "int f(a, b) char a; float b; { return a + (int)b; } int f(); int g(void) { return f(1, 2.0); }",
    "struct S { struct { int b, d; } in; int t; } s = { .in.b = 5, .in = { .d = 6 }, 7 }; union U { int a; char b; } u = { .a = 1, .b = 5 };",
    "volatile int v; int f(void) { v; return 0; }",
    /* packed and aligned on one member, aligned on a typedef: GCC's layout */
    "struct A { char c; int x __attribute__((packed)); }; struct B { char c; int y __attribute__((aligned(8))); }; struct C { char c; __attribute__((packed, aligned(2))) int z; char d; }; typedef int T8 __attribute__((aligned(8))); struct A8 { char c; T8 x; }; struct S { char a; short b; }; typedef struct S S16 __attribute__((aligned(16))); struct D { char c; S16 s; char e; }; struct E { char c; int f : 20 __attribute__((packed)); char d; }; struct F { char c; long long l __attribute__((aligned(1))); } __attribute__((packed)); struct G { char c; int i __attribute__((aligned(4))); } __attribute__((packed)); _Static_assert(sizeof(struct A) == 5 && __builtin_offsetof(struct A, x) == 1 && sizeof(struct B) == 16 && __builtin_offsetof(struct B, y) == 8, \"AB\"); _Static_assert(sizeof(struct C) == 8 && __builtin_offsetof(struct C, z) == 2 && sizeof(struct A8) == 16 && sizeof(T8) == 4, \"C8\"); _Static_assert(sizeof(struct D) == 32 && __builtin_offsetof(struct D, s) == 16 && sizeof(S16) == 4 && sizeof(struct E) == 5, \"DE\"); _Static_assert(sizeof(struct F) == 9 && sizeof(struct G) == 8 && __builtin_offsetof(struct G, i) == 4, \"FG\"); T8 g8 = 5; S16 gs = { 1, 2 }; int f(void) { T8 l = 3; S16 m = { 4, 5 }; struct E e = { 1, -3, 2 }; return l + m.b + e.f; }",
};

static void test_parser(void) {
    struct tc_buf out;
    struct said said;
    unsigned i;
    int st;

    /* every file's assembly ends with the mark that its code needs no executable stack, as GCC's does (GNU ld
       warns of an object without it): the empty file's too */
    {
        static const char note[] = "\t.section\t.note.GNU-stack,\"\",@progbits\n";
        static const char *const files[] = { "", "int x;", "int f(void) { return 1; }\nstatic const char s[] = \"x\";" };
        size_t n = sizeof(note) - 1;

        for(i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
            st = compile(files[i], &out, &said);
            CHECK(st == 0 && out.len >= n && !memcmp(out.p + out.len - n, note, n));
            tc_buf_free(&out);
        }
    }
    /* a function called without a declaration is the file's, with external linkage: it cannot be static later
       (the warning comes first, so this one is not in the table below) */
    st = compile("int main(void) { return g(1); }\nstatic int g(int c) { return c; }", &out, &said);
    CHECK(st == 1 && said.errors == 1 && strstr(said.all, "t.c:2: 'g' is static here and was not on line 1"));
    tc_buf_free(&out);

    for(i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        st = compile(bad[i].src, &out, &said);
        checks++;
        if(!bad[i].words[0]) {                  /* only a warning */
            if(st != 0 || !said.warnings) { failures++; printf("FAIL parser: bad[%u] should only be warned about: %s", i, said.all); }
        }
        else if(st != 1 || said.first_line != bad[i].line || !strstr(said.first, bad[i].words)) {
            failures++;
            printf("FAIL parser: \"%s\": status %d, wanted line %d \"%s\", got:\n%s", bad[i].src, st, bad[i].line, bad[i].words, said.all);
        }
        tc_buf_free(&out);
        CHECK(tc_alloc_live == 0);
    }
    for(i = 0; i < sizeof(warned) / sizeof(warned[0]); i++) {
        st = compile(warned[i].src, &out, &said);
        checks++;
        if(st != 0 || said.errors || !said.warnings || !strstr(said.all, warned[i].words)) {
            failures++;
            printf("FAIL parser: \"%s\": status %d, wanted the warning \"%s\", got:\n%s", warned[i].src, st, warned[i].words, said.all);
        }
        tc_buf_free(&out);
    }
    for(i = 0; i < sizeof(good) / sizeof(good[0]); i++) {
        st = compile(good[i], &out, &said);
        checks++;
        if(st != 0 || said.n) {
            failures++;
            printf("FAIL parser: \"%s\" should be taken without a word: status %d\n%s", good[i], st, said.all);
        }
        tc_buf_free(&out);
        CHECK(tc_alloc_live == 0);
    }
    /* the line and the file come from the markers */
    st = compile("# 1 \"one.c\"\nint a;\n# 40 \"two.h\" 1\nint b;\nint c = d;\n", &out, &said);
    CHECK(st == 1 && said.first_line == 41 && strstr(said.all, "two.h:41:"));
    tc_buf_free(&out);
    st = compile("int a;\n#line 100\nint b = c;\n", &out, &said);
    CHECK(st == 1 && said.first_line == 100 && strstr(said.all, "t.c:100:"));
    tc_buf_free(&out);
    /* a function called before anything declares it is int f() for the rest of the file: the definition that
       does not go with that is refused (the call passed a double where it reads a float) */
    st = compile("int g(void) { return f(1.5f); }\nint f(float x) { return (int)x; }\n", &out, &said);
    CHECK(st == 1 && said.warnings == 1 && strstr(said.all, "t.c:2: 'f' is declared again as something else"));
    tc_buf_free(&out);
    /* at most 20 errors, then it stops */
    {
        struct tc_buf src;
        int k;

        tc_buf_init(&src);
        for(k = 0; k < 200; k++) tc_buf_printf(&src, "int f%d(void) { return undeclared%d; }\n", k, k);
        st = compile_n(src.p, src.len, &out, &said);
        CHECK(st == 1 && said.errors == TC_MAX_ERRORS);
        tc_buf_free(&out);
        tc_buf_free(&src);
    }
    /* text that does not end with a 0, and no text at all */
    st = compile_n("int x = 1;XXXX", 10, &out, &said);
    CHECK(st == 0 && !said.n && strstr(out.p ? (tc_buf_terminate(&out), out.p) : "", "x:"));
    tc_buf_free(&out);
    st = compile_n("", 0, &out, &said);
    CHECK(st == 0 && !said.n && out.len == 39 && !memcmp(out.p, "\t.section\t.note.GNU-stack", 25));    /* only the mark every file ends with */
    tc_buf_free(&out);
    CHECK(tc_alloc_live == 0);
}

/* --- kept expectations -------------------------------------------------------------------- */

static const char *dir = "tests/host/cc1";
static int update;

static u64 digest(const char *p, size_t n) {
    u64 h = 14695981039346656037ULL;
    size_t i;

    for(i = 0; i < n; i++) h = (h ^ (unsigned char)p[i]) * 1099511628211ULL;
    return h;
}

static int load(const char *sub, const char *name, const char *ext, struct tc_buf *b) {
    char path[512];

    snprintf(path, sizeof(path), "%s/%s/%s%s", dir, sub, name, ext);
    tc_buf_init(b);
    return tc_load_file(path, b, 0);
}

static void save(const char *sub, const char *name, const char *ext, const char *p, size_t n) {
    char path[512];
    FILE *f;

    snprintf(path, sizeof(path), "%s/%s/%s%s", dir, sub, name, ext);
    f = fopen(path, "wb");
    if(!f || fwrite(p, 1, n, f) != n || fclose(f)) printf("test_cc1: %s cannot be written\n", path);
}

/* What the brief's "The assembly both sides agree on" lists, as cc1 spells it: nothing else may be written. */
static const char *const allowed[] = {
    ".text", ".data", ".bss", ".section", ".globl", ".local", ".comm", ".balign", ".byte", ".long", ".zero", ".ascii",
    ".type", ".size",
    "movl", "movw", "movb", "movzbl", "movzwl", "movsbl", "movswl", "leal", "pushl", "popl",
    "addl", "adcl", "subl", "sbbl", "andl", "andw", "andb", "orl", "orw", "orb", "xorl", "cmpl", "testl", "testb", "negl", "notl",
    "imull", "mull", "divl", "idivl", "cltd", "shll", "shrl", "sarl", "shldl", "shrdl", "jmp", "call", "ret", "leave",
    "je", "jne", "jl", "jle", "jg", "jge", "jb", "jbe", "ja", "jae", "jp", "jns",
    "sete", "setne", "setl", "setle", "setg", "setge", "setb", "setbe", "seta", "setae", "setp", "setnp",
    "rep movsl", "rep movsb", "rep stosl", "rep stosb", "sahf",
    "flds", "fldl", "fldt", "fld", "fstps", "fstpl", "fstpt", "fstp", "fildl", "fildll", "fistpl", "fistpll", "fldz", "fld1",
    "faddp", "fmulp", "fsub", "fsubr", "fdiv", "fdivr", "fadds", "fsubs", "fchs", "fabs", "fxch", "fucompp", "fucomp",
    "fnstsw", "fnstcw", "fldcw"
};

/* Every line of an output is a label, or starts with one of the above. */
static void check_listed(const char *name, const char *p, size_t n) {
    size_t at = 0, end, w, i;
    char word[32];

    while(at < n) {
        for(end = at; end < n && p[end] != '\n'; end++) continue;
        if(p[at] == '\t') {
            for(w = at + 1; w < end && p[w] != '\t'; w++) continue;
            if(w - at - 1 < sizeof(word)) {
                memcpy(word, p + at + 1, w - at - 1);
                word[w - at - 1] = 0;
            }
            else word[0] = 0;
            for(i = 0; i < sizeof(allowed) / sizeof(allowed[0]); i++)
                if(!strcmp(word, allowed[i])) break;
            checks++;
            if(i == sizeof(allowed) / sizeof(allowed[0])) {
                failures++;
                printf("FAIL listed: %s: cc1 wrote \"%s\", which the assembly both sides agree on does not have\n", name, word);
                return;
            }
        }
        else CHECK(end > at && p[end - 1] == ':');
        at = end + 1;
    }
}

static const char *const expect_names[] = {
    "arith", "call", "control", "data", "float", "longlong", "struct", "bitfield", "switch", "strings", "init", "packed",
    "second"
};
static const char *const digest_names[] = {
    "basic", "ints", "control", "pointers", "init", "ll", "fp", "misc", "algos", "more", "review", "fpwide", "fpconst",
    "oldstyle", "declarator", "nan", "blockfn", "blockobj", "tdname"
};

static void test_expect(void) {
    struct tc_buf src, want, out, again, digests;
    struct said said;
    unsigned i;
    int st;
    char line[128];

    for(i = 0; i < sizeof(expect_names) / sizeof(expect_names[0]); i++) {
        if(load("expect", expect_names[i], ".c", &src)) {
            failures++;
            printf("FAIL expect: %s/expect/%s.c cannot be read (run from the top of the tree, or give the folder)\n", dir, expect_names[i]);
            tc_buf_free(&src);
            continue;
        }
        st = compile_n(src.p, src.len, &out, &said);
        checks++;
        if(st != 0 || said.n) { failures++; printf("FAIL expect: %s.c: status %d\n%s", expect_names[i], st, said.all); }
        check_listed(expect_names[i], out.p, out.len);
        if(update) save("expect", expect_names[i], ".s", out.p, out.len);
        else if(load("expect", expect_names[i], ".s", &want)) { failures++; printf("FAIL expect: %s.s cannot be read\n", expect_names[i]); }
        else {
            checks++;
            if(want.len != out.len || memcmp(want.p, out.p, out.len)) {
                size_t k = 0;
                int ln = 1;

                while(k < want.len && k < out.len && want.p[k] == out.p[k]) { if(want.p[k] == '\n') ln++; k++; }
                failures++;
                printf("FAIL expect: %s.c is not compiled into the kept %s.s (they part on line %d)\n", expect_names[i], expect_names[i], ln);
            }
        }
        if(!update) tc_buf_free(&want);
        /* a second run in the same process writes the same bytes: nothing is left over from the first */
        st = compile_n(src.p, src.len, &again, &said);
        CHECK(st == 0 && again.len == out.len && !memcmp(again.p, out.p, out.len));
        tc_buf_free(&again);
        tc_buf_free(&out);
        tc_buf_free(&src);
    }
    /* the oracle's programs that need no preprocessor: only a digest of each is kept */
    tc_buf_init(&digests);
    if(!update && load(".", "digests", ".txt", &want)) { failures++; printf("FAIL expect: digests.txt cannot be read\n"); tc_buf_init(&want); }
    if(!update) tc_buf_terminate(&want);
    for(i = 0; i < sizeof(digest_names) / sizeof(digest_names[0]); i++) {
        if(load("run", digest_names[i], ".c", &src)) { failures++; printf("FAIL expect: run/%s.c cannot be read\n", digest_names[i]); tc_buf_free(&src); continue; }
        st = compile_n(src.p, src.len, &out, &said);
        checks++;
        if(st != 0 || said.errors) { failures++; printf("FAIL expect: run/%s.c: status %d\n%s", digest_names[i], st, said.all); }
        check_listed(digest_names[i], out.p, out.len);
        snprintf(line, sizeof(line), "%s %016llx\n", digest_names[i], (unsigned long long)digest(out.p, out.len));
        tc_buf_puts(&digests, line);
        checks++;
        if(!update && want.p && !strstr(want.p, line)) { failures++; printf("FAIL expect: run/%s.c is compiled into other bytes than digests.txt says: %s", digest_names[i], line); }
        tc_buf_free(&out);
        tc_buf_free(&src);
    }
    if(update) save(".", "digests", ".txt", digests.p, digests.len);
    else tc_buf_free(&want);
    tc_buf_free(&digests);
    CHECK(tc_alloc_live == 0);
}

/* --- memory ------------------------------------------------------------------------------- */

static void test_memory(void) {
    static const char *const names[] = { "struct", "float", "data" };
    struct tc_buf src, out;
    struct said said;
    unsigned i;
    long n, base;
    int st, done;

    for(i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if(load("expect", names[i], ".c", &src)) { tc_buf_free(&src); continue; }
        done = 0;
        base = tc_alloc_live;                   /* the source's own buffer */
        for(n = 1; n < 2000 && !done; n++) {
            tc_alloc_fail_at = n;
            st = compile_n(src.p, src.len, &out, &said);
            tc_alloc_fail_at = 0;
            checks++;
            if(st == 0) done = 1;               /* the run needed fewer than n allocations */
            else if(st != 2 || !strstr(said.all, "out of memory")) {
                failures++;
                printf("FAIL memory: %s.c with allocation %ld refused: status %d\n%s", names[i], n, st, said.all);
                done = 1;
            }
            tc_buf_free(&out);
            checks++;
            if(tc_alloc_live != base) { failures++; printf("FAIL memory: %ld blocks left after allocation %ld of %s.c was refused\n", tc_alloc_live - base, n, names[i]); done = 1; }
        }
        CHECK(done && n > 3);
        tc_buf_free(&src);
    }
    /* a source that takes many blocks: a long function, a big string, many declarations */
    {
        struct tc_buf big;
        int k;

        tc_buf_init(&big);
        tc_buf_puts(&big, "int printf(const char *, ...);\nstatic const char text[] = \"");
        for(k = 0; k < 20000; k++) tc_buf_puts(&big, "0123456789");
        tc_buf_puts(&big, "\";\nint f(int a) {\n");
        for(k = 0; k < 3000; k++) tc_buf_printf(&big, "  a += a * %d + (a >> %d) - text[%d];\n", k, k % 31, k);
        tc_buf_puts(&big, "  return a;\n}\n");
        for(k = 0; k < 3000; k++) tc_buf_printf(&big, "struct s%d { int a; char b[%d]; } v%d = { %d, \"x\" };\n", k, k % 50 + 2, k, k);
        base = tc_alloc_live;
        st = compile_n(big.p, big.len, &out, &said);
        CHECK(st == 0 && !said.n && out.len > 100000);
        tc_buf_free(&out);
        CHECK(tc_alloc_live == base);
        done = 0;
        for(n = 1; n < 400 && !done; n += 1 + n / 8) {
            tc_alloc_fail_at = n;
            st = compile_n(big.p, big.len, &out, &said);
            tc_alloc_fail_at = 0;
            CHECK(st == 2 || st == 0);
            if(st == 0) done = 1;
            tc_buf_free(&out);
            CHECK(tc_alloc_live == base);
        }
        tc_buf_free(&big);
    }
}

/* How far into its reserve a run goes once memory has run out. The reserve is 128 KB; past that it would be
   handed out again and two objects would share bytes. Sources nested as deep as the parser goes, with every
   allocation refused in turn: the most any run takes must stay far below it. */
static void test_reserve(void) {
    struct tc_buf src, out;
    struct said said;
    long n;
    int st, k, done, shape;

    c1_reserve_peak = 0;
    for(shape = 0; shape < 4; shape++) {
        tc_buf_init(&src);
        if(shape == 0) {
            tc_buf_puts(&src, "int f(int a) { return ");
            for(k = 0; k < 140; k++) tc_buf_puts(&src, "(a + ");
            tc_buf_puts(&src, "a");
            for(k = 0; k < 140; k++) tc_buf_puts(&src, ")");
            tc_buf_puts(&src, "; }\n");
        }
        else if(shape == 1) {
            tc_buf_puts(&src, "int f(int a) { ");
            for(k = 0; k < 140; k++) tc_buf_puts(&src, "if(a) { a++; ");
            for(k = 0; k < 140; k++) tc_buf_puts(&src, "}");
            tc_buf_puts(&src, " return a; }\n");
        }
        else if(shape == 2) {
            for(k = 0; k < 140; k++) tc_buf_printf(&src, "struct s%d { int a%d; ", k, k);
            tc_buf_puts(&src, "int z;");
            for(k = 0; k < 140; k++) tc_buf_printf(&src, " } m%d;", k);
            tc_buf_puts(&src, "\n");
        }
        else {
            tc_buf_puts(&src, "int x[2] = ");
            for(k = 0; k < 140; k++) tc_buf_puts(&src, "{");
            tc_buf_puts(&src, "1");
            for(k = 0; k < 140; k++) tc_buf_puts(&src, "}");
            tc_buf_puts(&src, "; int g(int a, ...); int h(int a) { return ");
            for(k = 0; k < 100; k++) tc_buf_puts(&src, "g(a, ");
            tc_buf_puts(&src, "a");
            for(k = 0; k < 100; k++) tc_buf_puts(&src, ")");
            tc_buf_puts(&src, "; }\n");
        }
        done = 0;
        for(n = 1; n < 400 && !done; n++) {
            tc_alloc_fail_at = n;
            st = compile_n(src.p, src.len, &out, &said);
            tc_alloc_fail_at = 0;
            checks++;
            if(st != 2) done = 1;               /* the run got through (shape 3 ends with status 1: its braces) */
            tc_buf_free(&out);
        }
        CHECK(done);
        tc_buf_free(&src);
    }
    CHECK(c1_reserve_peak > 0 && c1_reserve_peak < RESERVE / 4);
    printf("test_cc1: after memory runs out a run takes at most %ld bytes of its %d reserve\n", c1_reserve_peak, RESERVE);
    CHECK(tc_alloc_live == 0);
}

/* The work on a deeply derived type is in proportion to its depth: counted in types looked at (c1_steps), not
   in seconds. A declarator in parentheses used to hide its depth, and each size was worked out again at every
   level: 3,000 such typedefs took 70 seconds. */
static long steps_for(const char *step, int depth, int uses, int *status) {
    struct tc_buf src, out;
    struct said said;
    int k;

    tc_buf_init(&src);
    tc_buf_puts(&src, "typedef int T0;\n");
    for(k = 1; k <= depth; k++) {
        tc_buf_printf(&src, "typedef T%d ", k - 1);
        tc_buf_printf(&src, step, k);
        tc_buf_puts(&src, ";\n");
    }
    for(k = 0; k < uses; k++) tc_buf_printf(&src, "T%d v%d; int s%d = sizeof(v%d) + sizeof(T%d);\n", depth, k, k, k, depth);
    c1_steps = 0;
    *status = compile_n(src.p, src.len, &out, &said);
    tc_buf_free(&out);
    tc_buf_free(&src);
    return c1_steps;
}

/* An initialiser that gives a union's members again and again, and one with a union for every element: the
   work on each is the same however many came before (the second review's M4; a list searched for the union's
   record made it grow with their number). Counted in c1_steps, which the search adds to. */
static long union_steps(int shape, int n, int *status) {
    struct tc_buf src, out;
    struct said said;
    int k;

    tc_buf_init(&src);
    if(shape == 0) {
        tc_buf_puts(&src, "union u { int a; char c[4]; }; struct t { union u x, y; } v = { ");
        for(k = 0; k < n; k++) tc_buf_puts(&src, ".x.a = 1, .x.c[0] = 2, .y.a = 1, ");
    }
    else {
        tc_buf_printf(&src, "union u { int a; char c[4]; }; union u a[%d] = { [%d] = { 1 }, ", n, n - 1);
        for(k = 0; k < n - 1; k++) tc_buf_printf(&src, "[%d] = { .c = \"x\" }, ", k);
    }
    tc_buf_puts(&src, "};\n");
    c1_steps = 0;
    *status = compile_n(src.p, src.len, &out, &said);
    if(said.n) *status = 1;
    tc_buf_free(&out);
    tc_buf_free(&src);
    return c1_steps;
}

static void test_union_steps(void) {
    long a, b, c;
    int shape, st;

    for(shape = 0; shape < 2; shape++) {
        a = union_steps(shape, 3000, &st);
        CHECK(st == 0);
        b = union_steps(shape, 6000, &st);
        CHECK(st == 0);
        c = union_steps(shape, 12000, &st);
        CHECK(st == 0);
        checks++;
        /* twice as many, about twice the work; the list that was searched made it four times */
        if(!(b < 3 * a && c < 3 * b && c < 12000L * 100)) {
            failures++;
            printf("FAIL steps: union initialisers of shape %d with 3000, 6000, 12000 members take %ld, %ld, %ld steps\n", shape, a, b, c);
        }
    }
    CHECK(tc_alloc_live == 0);
}

static void test_steps(void) {
    static const char *const steps[] = { "(T%d[1])", "(*T%d)", "T%d[1]", "*T%d", "(*(T%d))[1]" };
    unsigned i;
    long a, b, c;
    int st;

    for(i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
        int per = i == 4 ? 2 : 1;               /* the last shape adds two levels a typedef */

        a = steps_for(steps[i], 35 / per, 200, &st);
        CHECK(st == 0);
        b = steps_for(steps[i], 70 / per, 200, &st);
        CHECK(st == 0);
        c = steps_for(steps[i], 140 / per, 200, &st);
        CHECK(st == 0);
        checks++;
        /* twice as deep, about twice the work: the square would be four times, the cube eight */
        if(!(b < 3 * a && c < 3 * b && c < 200L * 140 * 40)) {
            failures++;
            printf("FAIL steps: \"typedef T0 %s\" at depths 35, 70, 140 takes %ld, %ld, %ld steps\n", steps[i], a, b, c);
        }
        /* deeper than a type may be: refused, however it is written, and at once */
        a = steps_for(steps[i], 400, 0, &st);
        CHECK(st == 1 && a < 2000000);
        a = steps_for(steps[i], 6000, 0, &st);
        CHECK(st == 1 && a < 2000000);
    }
    CHECK(tc_alloc_live == 0);
}

/* --- limits ------------------------------------------------------------------------------- */

static void repeat(struct tc_buf *b, const char *s, int n) {
    while(n-- > 0) tc_buf_puts(b, s);
}

static void test_limits(void) {
    struct tc_buf src, out;
    struct said said;
    int st, k;

    /* each of these recurses in a parser without limits: here it ends with a message */
#define DEEP(build, words) do { \
        tc_buf_init(&src); build; st = compile_n(src.p, src.len, &out, &said); checks++; \
        if(st != 1 || !strstr(said.all, words)) { failures++; printf("FAIL limits line %d: status %d\n%.300s", __LINE__, st, said.all); } \
        tc_buf_free(&out); tc_buf_free(&src); CHECK(tc_alloc_live == 0); } while(0)
    DEEP((tc_buf_puts(&src, "int x = "), repeat(&src, "(", 100000), tc_buf_puts(&src, "1"), repeat(&src, ")", 100000), tc_buf_puts(&src, ";")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int f(int a) { return "), repeat(&src, "-", 100000), tc_buf_puts(&src, "a; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int f(int a) { return "), repeat(&src, "!", 100000), tc_buf_puts(&src, "a; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int f(int *a) { return "), repeat(&src, "*&", 100000), tc_buf_puts(&src, "*a; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int f(int a) { return "), repeat(&src, "sizeof ", 100000), tc_buf_puts(&src, "a; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int f(int a) { return "), repeat(&src, "++", 100000), tc_buf_puts(&src, "a; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int f(int a) { return "), repeat(&src, "(int)", 100000), tc_buf_puts(&src, "a; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int f(int a) { return "), repeat(&src, "a ? a : ", 100000), tc_buf_puts(&src, "a; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int f(int a) { return "), repeat(&src, "a = ", 100000), tc_buf_puts(&src, "a; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int f(int *a) { return a"), repeat(&src, "[a", 100000), repeat(&src, "]", 100000), tc_buf_puts(&src, "; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "void f(void) { "), repeat(&src, "{", 100000), repeat(&src, "}", 100000), tc_buf_puts(&src, " }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "void f(int a) { "), repeat(&src, "if(a) ", 100000), tc_buf_puts(&src, "; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "void f(int a) { "), repeat(&src, "while(a) ", 100000), tc_buf_puts(&src, "; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "void f(int a) { "), repeat(&src, "switch(a) ", 100000), tc_buf_puts(&src, "; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "void f(int a) { "), repeat(&src, "for(;;) ", 100000), tc_buf_puts(&src, "; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "void f(int a) { "), repeat(&src, "do ", 100000), tc_buf_puts(&src, "; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int "), repeat(&src, "(", 100000), tc_buf_puts(&src, "x"), repeat(&src, ")", 100000), tc_buf_puts(&src, ";")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int "), repeat(&src, "(*", 100000), tc_buf_puts(&src, "x"), repeat(&src, ")", 100000), tc_buf_puts(&src, ";")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int x"), repeat(&src, "[2]", 100000), tc_buf_puts(&src, ";")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int x"), repeat(&src, "(int", 100000), repeat(&src, ")", 100000), tc_buf_puts(&src, ";")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int x[2] = "), repeat(&src, "{", 100000), tc_buf_puts(&src, "1"), repeat(&src, "}", 100000), tc_buf_puts(&src, ";")), "");
    DEEP((repeat(&src, "struct { ", 100000), tc_buf_puts(&src, "int a;"), repeat(&src, "} x;", 100000)), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int x = sizeof("), repeat(&src, "struct { int a[sizeof(", 100000), tc_buf_puts(&src, "int"), repeat(&src, ")]; }", 100000), tc_buf_puts(&src, ");")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "int f(int a) { return a"), repeat(&src, " + a", 100000), tc_buf_puts(&src, "; }")), "too complicated");
    DEEP((tc_buf_puts(&src, "int f(int a) { return a"), repeat(&src, ", a", 100000), tc_buf_puts(&src, "; }")), "too complicated");
    DEEP((tc_buf_puts(&src, "int g(int, ...); int f(int a) { return g(a"), repeat(&src, ", g(a", 100000), repeat(&src, ")", 100001), tc_buf_puts(&src, "; }")), "nested too deeply");
    DEEP((tc_buf_puts(&src, "struct s { struct s *n; } *p; int f(void) { return p"), repeat(&src, "->n", 100000), tc_buf_puts(&src, " != 0; }")), "too complicated");
#undef DEEP
    /* a typedef a level deeper each time: sizes and checks walk the whole chain */
    tc_buf_init(&src);
    tc_buf_puts(&src, "typedef int t0;\n");
    for(k = 1; k < 5000; k++) tc_buf_printf(&src, "typedef t%d *t%d;\n", k - 1, k);
    st = compile_n(src.p, src.len, &out, &said);
    CHECK(st == 1 && strstr(said.all, "too complicated"));
    tc_buf_free(&out);
    tc_buf_free(&src);
    tc_buf_init(&src);
    tc_buf_puts(&src, "typedef int a0[1];\n");
    for(k = 1; k < 5000; k++) tc_buf_printf(&src, "typedef a%d a%d[1];\n", k - 1, k);
    tc_buf_puts(&src, "a4999 x; int n = sizeof(x);\n");
    st = compile_n(src.p, src.len, &out, &said);
    CHECK(st == 1 && strstr(said.all, "too complicated"));
    tc_buf_free(&out);
    tc_buf_free(&src);
    /* what is long without being deep is fine: an else-if chain, cases, a list, a sum within the height */
    tc_buf_init(&src);
    tc_buf_puts(&src, "int f(int a) {\n");
    for(k = 0; k < 20000; k++) tc_buf_printf(&src, "  %sif(a == %d) return %d;\n", k ? "else " : "", k, k * 3);
    tc_buf_puts(&src, "  switch(a) {\n");
    for(k = 0; k < 20000; k++) tc_buf_printf(&src, "  case %d:\n", k * 7);
    tc_buf_puts(&src, "    return 1;\n  }\n  return a");
    for(k = 0; k < 500; k++) tc_buf_puts(&src, " + a");
    tc_buf_puts(&src, ";\n}\nint t[] = {");
    for(k = 0; k < 50000; k++) tc_buf_printf(&src, "%d,", k);
    tc_buf_puts(&src, "};\n");
    st = compile_n(src.p, src.len, &out, &said);
    CHECK(st == 0 && !said.n);
    tc_buf_free(&out);
    tc_buf_free(&src);
    /* a very large function: 40,000 statements over 2,000 locals */
    tc_buf_init(&src);
    tc_buf_puts(&src, "int f(int a) {\n");
    for(k = 0; k < 2000; k++) tc_buf_printf(&src, "  int v%d = a + %d;\n", k, k);
    for(k = 0; k < 40000; k++)
        tc_buf_printf(&src, "  if(v%d > %d) v%d += v%d * %d; else v%d ^= v%d >> %d;\n", k % 2000, k, (k * 7) % 2000, (k * 13) % 2000, k % 97,
                      (k * 3) % 2000, (k * 11) % 2000, k % 31);
    tc_buf_puts(&src, "  return v0 + v1999;\n}\n");
    st = compile_n(src.p, src.len, &out, &said);
    CHECK(st == 0 && !said.n && out.len > 4000000);
    tc_buf_free(&out);
    tc_buf_free(&src);
    /* an identifier, a number and a string of any length */
    tc_buf_init(&src);
    tc_buf_puts(&src, "int ");
    repeat(&src, "x", 5000);
    tc_buf_puts(&src, ";");
    st = compile_n(src.p, src.len, &out, &said);
    CHECK(st == 1 && strstr(said.all, "identifier too long"));
    tc_buf_free(&out);
    tc_buf_free(&src);
    tc_buf_init(&src);
    tc_buf_puts(&src, "double d = 1.");
    repeat(&src, "9", 5000);
    tc_buf_puts(&src, ";");
    st = compile_n(src.p, src.len, &out, &said);
    CHECK(st == 1 && strstr(said.all, "number too long"));
    tc_buf_free(&out);
    tc_buf_free(&src);
    tc_buf_init(&src);
    tc_buf_puts(&src, "double d = 0.");
    repeat(&src, "3", 1150);
    tc_buf_puts(&src, "e+700, e = 1");
    repeat(&src, "0", 1100);
    tc_buf_puts(&src, "e-900;");
    st = compile_n(src.p, src.len, &out, &said);
    CHECK(st == 0 && !said.n);
    tc_buf_free(&out);
    tc_buf_free(&src);
    CHECK(tc_alloc_live == 0);
}

/* --- damaged input ------------------------------------------------------------------------ */

static void fuzz(long rounds) {
    static const char *const from[] = { "struct", "data", "control", "float", "call", "bitfield", "strings", "switch" };
    static const char *const bits[] = {
        "(", ")", "{", "}", "[", "]", ";", ",", "*", "&", "=", "?", ":", ".", "->", "++", "int ", "struct ", "union ", "enum ",
        "typedef ", "static ", "sizeof ", "return ", "if(", "else ", "for(", "while(", "switch(", "case ", "default:", "goto ",
        "\"", "'", "0x", "1e", "...", "long long ", "double ", "unsigned ", "void ", "char ", "const ", "__attribute__((", "#",
        "\n# 5 \"x\"\n", "/*", "//", "__builtin_va_arg(", "__builtin_offsetof(", "a", "f(", "1", "0", "-", "!", "~", "%", "<<=", "{{", "}}", ".x=", "[0]="
    };
    struct tc_buf src[8], work, out;
    struct said said;
    unsigned nsrc = 0, i;
    long r, base;
    int st;

    for(i = 0; i < sizeof(from) / sizeof(from[0]); i++) {
        /* a long run damages the oracle's larger programs too */
        if(!load(rounds > 5000 && i < 4 ? "run" : "expect", rounds > 5000 && i < 4 ? digest_names[i + 3] : from[i], ".c", &src[nsrc])
           && src[nsrc].len) nsrc++;
        else tc_buf_free(&src[nsrc]);
    }
    if(!nsrc) { failures++; printf("FAIL fuzz: no sources to damage\n"); return; }
    base = tc_alloc_live;
    for(r = 0; r < rounds; r++) {
        struct tc_buf *s = &src[rnd() % nsrc];
        int edits = 1 + (int)(rnd() % 4);
        size_t at, n;

        tc_buf_init(&work);
        tc_buf_put(&work, s->p, s->len);
        while(edits-- > 0 && work.len && !work.failed) {
            at = (size_t)(rnd() % work.len);
            switch(rnd() % 6) {
            case 0:                             /* cut the end off */
                work.len = at;
                break;
            case 1:                             /* a byte changed */
                work.p[at] = (char)rnd();
                break;
            case 2:                             /* a stretch removed */
                n = (size_t)(rnd() % 40);
                if(at + n > work.len) n = work.len - at;
                memmove(work.p + at, work.p + at + n, work.len - at - n);
                work.len -= n;
                break;
            case 3: case 4: {                   /* a piece of the language put in */
                const char *b = bits[rnd() % (sizeof(bits) / sizeof(bits[0]))];
                size_t bl = strlen(b);

                if(tc_buf_reserve(&work, bl)) break;
                memmove(work.p + at + bl, work.p + at, work.len - at);
                memcpy(work.p + at, b, bl);
                work.len += bl;
                break;
            }
            default:                            /* a stretch doubled */
                n = (size_t)(rnd() % 60);
                if(at + n > work.len) n = work.len - at;
                if(tc_buf_reserve(&work, n)) break;
                memmove(work.p + at + n, work.p + at, work.len - at);
                work.len += n;
                break;
            }
        }
        st = compile_n(work.p ? work.p : "", work.len, &out, &said);
        checks++;
        if(st < 0 || st > 1 || (st == 1) != (said.errors > 0)) {
            failures++;
            printf("FAIL fuzz: round %ld: status %d with %d errors\n", r, st, said.errors);
        }
        tc_buf_free(&out);
        tc_buf_free(&work);
        if(tc_alloc_live != base) { failures++; printf("FAIL fuzz: round %ld left %ld blocks\n", r, tc_alloc_live - base); base = tc_alloc_live; }
    }
    for(i = 0; i < nsrc; i++) tc_buf_free(&src[i]);
}

int main(int argc, char **argv) {
    long rounds = 1500;
    int n;

    if(argc > 1) dir = argv[1];
    if(argc > 2 && !strcmp(argv[2], "--update")) update = 1;
    if(argc > 3 && !strcmp(argv[2], "fuzz")) {
        rounds = atol(argv[3]);
        if(argc > 4) rnd_state = strtoull(argv[4], NULL, 0);
        fuzz(rounds);
        printf("test_cc1 fuzz: %d checks, %d failed\n", checks, failures);
        return failures != 0;
    }
    test_fp();
    test_written();
    printf("test_cc1: floating constants %d", checks);
    n = checks;
    test_parser();
    printf(", the parser and type checker %d", checks - n);
    n = checks;
    test_expect();
    printf(", kept expectations %d\n", checks - n);
    n = checks;
    test_memory();
    test_reserve();
    test_steps();
    test_union_steps();
    printf("test_cc1: floating constants, the parser, kept expectations: see above; memory and steps %d", checks - n);
    n = checks;
    test_limits();
    printf(", limits %d", checks - n);
    n = checks;
    fuzz(rounds);
    printf(", damaged input %d\n", checks - n);
    CHECK(tc_alloc_live == 0);
    printf("test_cc1: %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
