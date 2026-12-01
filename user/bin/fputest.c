/*
SurfOS Floating Point Test
--------------------
File: fputest.c Date: 10/25/26 (robustness, track B: L10-L13)
--------------------
fputest: a program's floating point. It reads the control words a program starts with (x87
0x037F, MXCSR 0x1F80), checks the 16-byte stack alignment at main that SSE code relies on, computes results
that are exact in binary with the x87 (this program is built for the i486, as every program is)
and, when the CPU has SSE2, with SSE2 instructions, and compares them with what they must be:
FPUTEST PASS.

fputest race: its registers are its own across a switch. It loads 8 x87 registers with values of
its pid, the x87 control word with rounding toward zero, and with SSE the 8 XMM registers and
MXCSR, sleeps 300 ms in the same stretch of assembly (int 0x80), reads them all back and compares them bit
for bit: FPUTEST race PASS. Two at once (the self test's test_fpu) make the kernel save one's
registers and load the other's in turn.

fputest printf: libsurf's %f, %e and %g (10/25/26, L14) in a program, against what they must
print (tests/host/test_libc.c compares them with the host's printf): FPUTEST printf PASS.

The SSE code is in assembly (fputestasm.S since 11/30/26; inline before), chosen with CPUID: the
program itself stays i486 code (-mno-sse), so it runs on a CPU without SSE (QEMU's -cpu pentium:
fnsave instead of fxsave). It prints its numbers with a decimal of its own: it tests the FPU, not
printf.
*/

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define SYS_SLEEP 15            /* the kernel's SYS_sleep (include/surfos/syscall.h, which programs never see) */

/* what the race holds in the registers, and reads back: the offsets are fputestasm.S's */
struct regs {
    unsigned char xmm[8][16];   /* 0 */
    double x87[8];              /* 128 */
    unsigned int mxcsr;         /* 192 */
    unsigned short fcw;         /* 196 */
} __attribute__((aligned(16)));

/* 11/30/26 (the C toolchain): every instruction this program chooses for itself is fputestasm.S's, where they were
   blocks of GCC's inline assembly here, so that SurfOS's own compiler builds this file; that file says each one */
int fpu_has_cpuid(void);
void fpu_cpuid(unsigned leaf, unsigned r[4]);
double fpu_sqrt(double x);
void fpu_sse2_math(const double in[5], double out[4], int *trunc);
unsigned fpu_fcw(void);
unsigned fpu_mxcsr(void);
int fpu_race(const struct regs *in, struct regs *out, int sse, int number, int ms);

/* CPUID leaf 1's EDX: bit 25 SSE, 26 SSE2 (the kernel turns SSE on for programs when the CPU has it) */
static unsigned cpu_features(void) {
    unsigned r[4];
    if(!fpu_has_cpuid()) return 0;
    fpu_cpuid(0, r);
    if(r[0] < 1) return 0;
    fpu_cpuid(1, r);
    return r[3];
}

/* v as the decimal it is: this program prints only values with a few places that fit an int */
static const char *dec(double v, char *buf) {
    char *p = buf;
    int whole, n = 0;
    double frac;
    if(v < 0) {
        *p++ = '-';
        v = -v;
    }
    whole = (int)v;
    frac = v - whole;
    p += sprintf(p, "%d", whole);
    if(frac != 0) *p++ = '.';
    while(frac != 0 && n++ < 9) {
        frac *= 10;
        *p++ = (char)('0' + (int)frac);
        frac -= (int)frac;
    }
    *p = 0;
    return buf;
}

static double x87_sqrt(double x) { return fpu_sqrt(x); }

/* the same five results with SSE2: a + b, then * c, then / d, sqrt(b), and (int)e truncated (cvttsd2si) */
static void sse2_math(const double in[5], double out[4], int *trunc) { fpu_sse2_math(in, out, trunc); }

static int check(const char *what, const double got[4], int trunc) {
    char b[5][24];
    int ok = got[0] == 3.75 && got[1] == 15 && got[2] == 1.875 && got[3] == 1.5 && trunc == -2;
    printf("fputest: %s: 1.5 + 2.25 = %s, * 4 = %s, / 8 = %s, sqrt(2.25) = %s, (int)-2.5 = %d%s\n", what,
           dec(got[0], b[0]), dec(got[1], b[1]), dec(got[2], b[2]), dec(got[3], b[3]), trunc, ok ? "" : "   WRONG");
    return ok;
}

/* aligned: main's first argument is 16-aligned (crt0's call: main) */
static int results(int aligned) {
    static const double in[5] = { 1.5, 2.25, 4, 8, -2.5 };
    volatile double a = in[0], b = in[1], c = in[2], d = in[3], e = in[4];     /* computed here, never folded */
    unsigned feat = cpu_features();
    unsigned short fcw = 0;
    unsigned int mxcsr = 0;
    double got[4];
    int ok = 1, trunc;

    fcw = (unsigned short)fpu_fcw();            /* first: what this program got, before any of its own */
    if(feat & (1u << 25)) mxcsr = fpu_mxcsr();
    if(feat & (1u << 25)) printf("fputest: control words at the start: x87 0x%04x, MXCSR 0x%04x\n", fcw, mxcsr);
    else printf("fputest: control words at the start: x87 0x%04x (no SSE)\n", fcw);
    ok = fcw == 0x037f && (!(feat & (1u << 25)) || mxcsr == 0x1f80);
    if(aligned) printf("fputest: the stack is 16-aligned at main\n");
    else {
        printf("fputest: the stack is not 16-aligned at main   WRONG\n");
        ok = 0;
    }
    got[0] = a + b;
    got[1] = got[0] * c;
    got[2] = got[1] / d;
    got[3] = x87_sqrt(b);
    trunc = (int)e;
    ok = check("x87", got, trunc) && ok;
    if(feat & (1u << 26)) {
        memset(got, 0, sizeof(got));
        sse2_math(in, got, &trunc);
        ok = check("SSE2", got, trunc) && ok;
    } else {
        printf("fputest: SSE2: not on this CPU\n");
    }
    printf("FPUTEST %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}

static int race(void) {
    static struct regs in, out;
    unsigned feat = cpu_features();
    int sse = (feat & (1u << 25)) != 0, pid = getpid(), i, r, ok;

    for(i = 0; i < 8; i++) in.x87[i] = pid * 1000.0 + i + 0.25;                /* exact, and this race's own */
    for(i = 0; i < 128; i++) in.xmm[i / 16][i % 16] = (unsigned char)(pid * 31 + i * 7);
    in.fcw = 0x0f7f;                            /* every exception masked, 64-bit precision, rounding toward zero */
    in.mxcsr = 0x7f80;                          /* every exception masked, rounding toward zero */
    memset(&out, 0, sizeof(out));
    r = fpu_race(&in, &out, sse, SYS_SLEEP, 300);       /* loads, sleeps, stores, and this program's own rounding again */
    ok = r == 0 && !memcmp(in.x87, out.x87, sizeof(in.x87)) && out.fcw == in.fcw &&
         (!sse || (!memcmp(in.xmm, out.xmm, sizeof(in.xmm)) && out.mxcsr == in.mxcsr));
    printf("fputest race: pid %d held 8 x87 registers%s across 300 ms of sleep: %s\n", pid,
           sse ? " and 8 XMM registers" : " (no SSE)", ok ? "the same bits" : "CHANGED");
    if(!ok) printf("fputest race: sleep %d, x87 control word 0x%04x (0x%04x), MXCSR 0x%04x (0x%04x)\n", r, out.fcw,
                   in.fcw, out.mxcsr, in.mxcsr);
    printf("FPUTEST race %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}

/* GCC realigns main's own frame (andl $-16), but argc stays where crt0 put it: the i386 ABI's 16-byte alignment at a
   call puts the first argument on a 16-byte boundary, which SSE code in a program built for it relies on (L12) */
/* 10/25/26 (L14): libsurf's floating-point conversions, here where they run (the x87 in ring 3) */
static int formats(void) {
    static const struct { const char *fmt; double v; const char *want; } cases[] = {
        { "%f", 1.5, "1.500000" },              { "%.2f", 3.14159, "3.14" },          { "%.0f", 2.5, "2" },
        { "%.0f", 3.5, "4" },                   { "%8.3f|", -2.5, "  -2.500|" },      { "%-8.1f|", 0.25, "0.2     |" },
        { "%+.1f", 9.96, "+10.0" },             { "%010.3f", -2.5, "-00002.500" },    { "%f", -0.0, "-0.000000" },
        { "%.3f", 0.0006, "0.001" },            { "%f", 1e20, "100000000000000000000.000000" },
        { "%e", 12345.678, "1.234568e+04" },    { "%.3E", 9.9996, "1.000E+01" },      { "%e", 0.0, "0.000000e+00" },
        { "%g", 0.0001234, "0.0001234" },       { "%g", 1e6, "1e+06" },               { "%g", 100000.0, "100000" },
        { "%g", 1e-5, "1e-05" },                { "%#g", 1.0, "1.00000" },            { "%.17g", 0.1, "0.10000000000000001" },
        { "%G", 1.5e-10, "1.5E-10" },           { "%g", 0.0, "0" },
    };
    char got[64];
    int i, bad = 0;
    for(i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++) {
        snprintf(got, sizeof(got), cases[i].fmt, cases[i].v);
        if(strcmp(got, cases[i].want)) {
            printf("fputest printf: \"%s\" gave [%s], not [%s]\n", cases[i].fmt, got, cases[i].want);
            bad++;
        }
    }
    printf("fputest printf: %d formats, %d wrong; 1/3 as %%.6f is %.6f, as %%g %g, as %%e %e\n", i, bad, 1.0 / 3,
           1.0 / 3, 1.0 / 3);
    printf("FPUTEST printf %s\n", bad ? "FAIL" : "PASS");
    return bad ? 1 : 0;
}

int main(int argc, char **argv) {
    if(argc == 1) return results(((unsigned long)&argc & 15) == 0);
    if(argc == 2 && !strcmp(argv[1], "race")) return race();
    if(argc == 2 && !strcmp(argv[1], "printf")) return formats();
    fprintf(stderr, "usage: fputest [race|printf]\n");
    return 2;
}
