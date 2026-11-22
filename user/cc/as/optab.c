/*
SurfOS C toolchain: the assembler
----------------------
File: optab.c   Date: 11/22/26
----------------------
The table of instructions: each form once. A row is a name, what its operands must be (in
AT&T's order, the source first), the sizes it takes, its opcode bytes, and what ModRM's reg
field holds. insn.c tries a name's rows from the top and takes the first that the operands fit,
so where an instruction has several encodings the shortest stands first: the sign-extended byte
before the full immediate, the accumulator's own opcode before the general one, as GNU as picks
them. All rows of one name stand together (as.c finds a name's first row).

The opcodes are Intel's, from the instruction set reference of the 80486 and the opcode map of
the later manuals, for the i486 and its x87: no cmov, no fucomi. Two things here are AT&T's and
not Intel's:

  - Suffixes. b w l size an integer operation. On an x87 memory operand s l t are a float, a
    double and a long double, and for the integer forms (fild, fist, fiadd...) s l ll are 16, 32
    and 64 bits; q is taken for ll, as GCC writes it.
  - fsub, fsubr, fdiv and fdivr with %st(i) as the destination. AT&T's assemblers have always
    given "fsub %st, %st(i)" the opcode Intel's manual calls fsubr (DC E0+i), and so on for the
    other three and the popping forms. Compilers and disassemblers count on it; this table
    follows, with one digit for both directions.

The few SSE rows at the end are for user/bin/fputest.c, whose inline assembly checks that the
kernel keeps a program's SSE registers. The toolchain's own compiler never writes them.
*/

#include "as.h"

#define N   K_NONE
#define BWL (S_B | S_W | S_L)
#define WL  (S_W | S_L)

/* add or adc sbb and sub xor cmp: digit n, opcodes 8n to 8n+5 */
#define ALU(nm, n) \
    { nm, { K_IS8, K_RM, N }, WL, 1, { 0x83, 0, 0 }, n, 0 }, \
    { nm, { K_I, K_ACC, N }, BWL, 1, { 0x04 + 8 * (n), 0, 0 }, D_NONE, F_WBIT }, \
    { nm, { K_I, K_RM, N }, BWL, 1, { 0x80, 0, 0 }, n, F_WBIT }, \
    { nm, { K_R, K_RM, N }, BWL, 1, { 0x00 + 8 * (n), 0, 0 }, D_R, F_WBIT }, \
    { nm, { K_M, K_R, N }, BWL, 1, { 0x02 + 8 * (n), 0, 0 }, D_R, F_WBIT }

/* rol ror rcl rcr shl shr sar: by $1, by $n, by %cl, and with no count at all (by 1) */
#define SHIFT(nm, n) \
    { nm, { K_ONE, K_RM, N }, BWL, 1, { 0xD0, 0, 0 }, n, F_WBIT }, \
    { nm, { K_I8, K_RM, N }, BWL, 1, { 0xC0, 0, 0 }, n, F_WBIT }, \
    { nm, { K_CL, K_RM, N }, BWL, 1, { 0xD2, 0, 0 }, n, F_WBIT }, \
    { nm, { K_RM, N, N }, BWL, 1, { 0xD0, 0, 0 }, n, F_WBIT }

/* not neg mul div idiv: F6/F7 with digit n */
#define UNARY(nm, n) { nm, { K_RM, N, N }, BWL, 1, { 0xF6, 0, 0 }, n, F_WBIT }

/* a condition: its jump and its set */
#define CC(nm, n) \
    { "j" nm, { K_REL, N, N }, 0, 1, { 0x70 + (n), 0, 0 }, D_NONE, F_JCC }, \
    { "set" nm, { K_RM8, N, N }, 0, 2, { 0x0F, 0x90 + (n), 0 }, 0, 0 }

/* an instruction that is its opcode alone */
#define ONE(nm, b)       { nm, { N, N, N }, 0, 1, { b, 0, 0 }, D_NONE, 0 }
#define TWO(nm, b, c)    { nm, { N, N, N }, 0, 2, { b, c, 0 }, D_NONE, 0 }
#define THREE(nm, b, c, d) { nm, { N, N, N }, 0, 3, { b, c, d }, D_NONE, 0 }

/* movs cmps stos lods scas, sized by their suffix */
#define STRING(nm, b)    { nm, { N, N, N }, BWL, 1, { b, 0, 0 }, D_NONE, F_WBIT }

#define PREFIX(nm, b)    { nm, { N, N, N }, 0, 1, { b, 0, 0 }, D_NONE, F_PREFIX }

/* fadd fmul fsub fsubr fdiv fdivr with digit d, and their popping forms: see the note above */
#define FARITH(nm, d) \
    { nm, { K_STI, K_ST0, N }, 0, 2, { 0xD8, 0xC0 + 8 * (d), 0 }, D_NONE, F_PLUSR }, \
    { nm, { K_ST0, K_STI, N }, 0, 2, { 0xDC, 0xC0 + 8 * (d), 0 }, D_NONE, F_PLUSR }, \
    { nm, { K_STI, N, N }, 0, 2, { 0xD8, 0xC0 + 8 * (d), 0 }, D_NONE, F_PLUSR }, \
    { nm, { N, N, N }, 0, 2, { 0xDE, 0xC1 + 8 * (d), 0 }, D_NONE, 0 }, \
    { nm, { K_M, N, N }, X_S, 1, { 0xD8, 0, 0 }, d, 0 }, \
    { nm, { K_M, N, N }, X_L, 1, { 0xDC, 0, 0 }, d, 0 }, \
    { nm "p", { K_ST0, K_STI, N }, 0, 2, { 0xDE, 0xC0 + 8 * (d), 0 }, D_NONE, F_PLUSR }, \
    { nm "p", { K_STI, N, N }, 0, 2, { 0xDE, 0xC0 + 8 * (d), 0 }, D_NONE, F_PLUSR }, \
    { nm "p", { N, N, N }, 0, 2, { 0xDE, 0xC1 + 8 * (d), 0 }, D_NONE, 0 }

/* fiadd and its like: a 16-bit or a 32-bit integer in memory, digit d */
#define FINT(nm, d) \
    { nm, { K_M, N, N }, X_S, 1, { 0xDE, 0, 0 }, d, 0 }, \
    { nm, { K_M, N, N }, X_L, 1, { 0xDA, 0, 0 }, d, 0 }

/* an x87 instruction on memory with no suffix: the control word, the environment */
#define FMEM(nm, b, d)      { nm, { K_M, N, N }, 0, 1, { b, 0, 0 }, d, 0 }
#define FWMEM(nm, b, d)     { nm, { K_M, N, N }, 0, 2, { 0x9B, b, 0 }, d, 0 }

/* an SSE instruction: register or memory into a register */
#define SSE2(nm, p, b)      { nm, { K_XM, K_XMM, N }, 0, 3, { p, 0x0F, b }, D_R, 0 }

const struct as_op as_optab[] = {
    /* --- moves ---------------------------------------------------------------------------- */
    { "mov", { K_MOFFS, K_ACC, N }, BWL, 1, { 0xA0, 0, 0 }, D_NONE, F_WBIT },
    { "mov", { K_ACC, K_MOFFS, N }, BWL, 1, { 0xA2, 0, 0 }, D_NONE, F_WBIT },
    { "mov", { K_R, K_RM, N }, BWL, 1, { 0x88, 0, 0 }, D_R, F_WBIT },
    { "mov", { K_M, K_R, N }, BWL, 1, { 0x8A, 0, 0 }, D_R, F_WBIT },
    { "mov", { K_I, K_R, N }, S_B, 1, { 0xB0, 0, 0 }, D_NONE, F_PLUSR },
    { "mov", { K_I, K_R, N }, WL, 1, { 0xB8, 0, 0 }, D_NONE, F_PLUSR },
    { "mov", { K_I, K_M, N }, BWL, 1, { 0xC6, 0, 0 }, 0, F_WBIT },
    { "movzb", { K_RM8, K_R, N }, WL, 2, { 0x0F, 0xB6, 0 }, D_R, 0 },
    { "movzw", { K_RM16, K_R, N }, S_L, 2, { 0x0F, 0xB7, 0 }, D_R, 0 },
    { "movsb", { K_RM8, K_R, N }, WL, 2, { 0x0F, 0xBE, 0 }, D_R, 0 },
    { "movsw", { K_RM16, K_R, N }, S_L, 2, { 0x0F, 0xBF, 0 }, D_R, 0 },
    { "lea", { K_M, K_R, N }, WL, 1, { 0x8D, 0, 0 }, D_R, 0 },
    { "push", { K_R, N, N }, WL, 1, { 0x50, 0, 0 }, D_NONE, F_PLUSR | F_DEF32 },
    { "push", { K_IS8, N, N }, WL, 1, { 0x6A, 0, 0 }, D_NONE, F_DEF32 },
    { "push", { K_I, N, N }, WL, 1, { 0x68, 0, 0 }, D_NONE, F_DEF32 },
    { "push", { K_M, N, N }, WL, 1, { 0xFF, 0, 0 }, 6, F_DEF32 },
    { "pop", { K_R, N, N }, WL, 1, { 0x58, 0, 0 }, D_NONE, F_PLUSR | F_DEF32 },
    { "pop", { K_M, N, N }, WL, 1, { 0x8F, 0, 0 }, 0, F_DEF32 },
    { "pusha", { N, N, N }, WL, 1, { 0x60, 0, 0 }, D_NONE, F_DEF32 },
    { "popa", { N, N, N }, WL, 1, { 0x61, 0, 0 }, D_NONE, F_DEF32 },
    { "pushf", { N, N, N }, WL, 1, { 0x9C, 0, 0 }, D_NONE, F_DEF32 },
    { "popf", { N, N, N }, WL, 1, { 0x9D, 0, 0 }, D_NONE, F_DEF32 },
    { "xchg", { K_ACC, K_R, N }, WL, 1, { 0x90, 0, 0 }, D_NONE, F_PLUSR },
    { "xchg", { K_R, K_ACC, N }, WL, 1, { 0x90, 0, 0 }, D_NONE, F_PLUSR },
    { "xchg", { K_R, K_RM, N }, BWL, 1, { 0x86, 0, 0 }, D_R, F_WBIT },
    { "xchg", { K_M, K_R, N }, BWL, 1, { 0x86, 0, 0 }, D_R, F_WBIT },
    { "bswap", { K_R, N, N }, S_L, 2, { 0x0F, 0xC8, 0 }, D_NONE, F_PLUSR },
    { "xadd", { K_R, K_RM, N }, BWL, 2, { 0x0F, 0xC0, 0 }, D_R, F_WBIT },
    { "cmpxchg", { K_R, K_RM, N }, BWL, 2, { 0x0F, 0xB0, 0 }, D_R, F_WBIT },

    /* --- arithmetic and logic ------------------------------------------------------------- */
    ALU("add", 0), ALU("or", 1), ALU("adc", 2), ALU("sbb", 3), ALU("and", 4), ALU("sub", 5), ALU("xor", 6),
    ALU("cmp", 7),
    { "test", { K_I, K_ACC, N }, BWL, 1, { 0xA8, 0, 0 }, D_NONE, F_WBIT },
    { "test", { K_I, K_RM, N }, BWL, 1, { 0xF6, 0, 0 }, 0, F_WBIT },
    { "test", { K_R, K_RM, N }, BWL, 1, { 0x84, 0, 0 }, D_R, F_WBIT },
    { "test", { K_M, K_R, N }, BWL, 1, { 0x84, 0, 0 }, D_R, F_WBIT },
    { "inc", { K_R, N, N }, WL, 1, { 0x40, 0, 0 }, D_NONE, F_PLUSR },
    { "inc", { K_RM, N, N }, BWL, 1, { 0xFE, 0, 0 }, 0, F_WBIT },
    { "dec", { K_R, N, N }, WL, 1, { 0x48, 0, 0 }, D_NONE, F_PLUSR },
    { "dec", { K_RM, N, N }, BWL, 1, { 0xFE, 0, 0 }, 1, F_WBIT },
    UNARY("not", 2), UNARY("neg", 3), UNARY("mul", 4), UNARY("div", 6),
    { "div", { K_RM, K_ACC, N }, BWL, 1, { 0xF6, 0, 0 }, 6, F_WBIT },        /* the accumulator written out */
    UNARY("idiv", 7),
    { "idiv", { K_RM, K_ACC, N }, BWL, 1, { 0xF6, 0, 0 }, 7, F_WBIT },
    { "imul", { K_RM, N, N }, BWL, 1, { 0xF6, 0, 0 }, 5, F_WBIT },
    { "imul", { K_RM, K_R, N }, WL, 2, { 0x0F, 0xAF, 0 }, D_R, 0 },
    { "imul", { K_IS8, K_RM, K_R }, WL, 1, { 0x6B, 0, 0 }, D_R, 0 },
    { "imul", { K_I, K_RM, K_R }, WL, 1, { 0x69, 0, 0 }, D_R, 0 },
    { "imul", { K_IS8, K_R, N }, WL, 1, { 0x6B, 0, 0 }, D_R, F_REGRM },
    { "imul", { K_I, K_R, N }, WL, 1, { 0x69, 0, 0 }, D_R, F_REGRM },
    SHIFT("rol", 0), SHIFT("ror", 1), SHIFT("rcl", 2), SHIFT("rcr", 3), SHIFT("shl", 4), SHIFT("sal", 4),
    SHIFT("shr", 5), SHIFT("sar", 7),
    { "shld", { K_I8, K_R, K_RM }, WL, 2, { 0x0F, 0xA4, 0 }, D_R, 0 },
    { "shld", { K_CL, K_R, K_RM }, WL, 2, { 0x0F, 0xA5, 0 }, D_R, 0 },
    { "shld", { K_R, K_RM, N }, WL, 2, { 0x0F, 0xA5, 0 }, D_R, 0 },
    { "shrd", { K_I8, K_R, K_RM }, WL, 2, { 0x0F, 0xAC, 0 }, D_R, 0 },
    { "shrd", { K_CL, K_R, K_RM }, WL, 2, { 0x0F, 0xAD, 0 }, D_R, 0 },
    { "shrd", { K_R, K_RM, N }, WL, 2, { 0x0F, 0xAD, 0 }, D_R, 0 },
    { "bt", { K_R, K_RM, N }, WL, 2, { 0x0F, 0xA3, 0 }, D_R, 0 },
    { "bt", { K_I8, K_RM, N }, WL, 2, { 0x0F, 0xBA, 0 }, 4, 0 },
    { "bts", { K_R, K_RM, N }, WL, 2, { 0x0F, 0xAB, 0 }, D_R, 0 },
    { "bts", { K_I8, K_RM, N }, WL, 2, { 0x0F, 0xBA, 0 }, 5, 0 },
    { "btr", { K_R, K_RM, N }, WL, 2, { 0x0F, 0xB3, 0 }, D_R, 0 },
    { "btr", { K_I8, K_RM, N }, WL, 2, { 0x0F, 0xBA, 0 }, 6, 0 },
    { "btc", { K_R, K_RM, N }, WL, 2, { 0x0F, 0xBB, 0 }, D_R, 0 },
    { "btc", { K_I8, K_RM, N }, WL, 2, { 0x0F, 0xBA, 0 }, 7, 0 },
    { "bsf", { K_RM, K_R, N }, WL, 2, { 0x0F, 0xBC, 0 }, D_R, 0 },
    { "bsr", { K_RM, K_R, N }, WL, 2, { 0x0F, 0xBD, 0 }, D_R, 0 },
    ONE("cltd", 0x99), ONE("cdq", 0x99), ONE("cwtl", 0x98), ONE("cwde", 0x98),
    TWO("cbtw", 0x66, 0x98), TWO("cbw", 0x66, 0x98), TWO("cwtd", 0x66, 0x99), TWO("cwd", 0x66, 0x99),

    /* --- jumps, calls, conditions --------------------------------------------------------- */
    { "jmp", { K_REL, N, N }, 0, 1, { 0xEB, 0, 0 }, D_NONE, F_JMP },
    { "jmp", { K_IND, N, N }, S_L, 1, { 0xFF, 0, 0 }, 4, F_DEF32 },
    { "call", { K_REL, N, N }, 0, 1, { 0xE8, 0, 0 }, D_NONE, F_CALL },
    { "call", { K_IND, N, N }, S_L, 1, { 0xFF, 0, 0 }, 2, F_DEF32 },
    { "ret", { N, N, N }, 0, 1, { 0xC3, 0, 0 }, D_NONE, 0 },
    { "ret", { K_I16, N, N }, 0, 1, { 0xC2, 0, 0 }, D_NONE, 0 },
    CC("o", 0), CC("no", 1), CC("b", 2), CC("c", 2), CC("nae", 2), CC("nb", 3), CC("nc", 3), CC("ae", 3),
    CC("e", 4), CC("z", 4), CC("ne", 5), CC("nz", 5), CC("be", 6), CC("na", 6), CC("nbe", 7), CC("a", 7),
    CC("s", 8), CC("ns", 9), CC("p", 10), CC("pe", 10), CC("np", 11), CC("po", 11), CC("l", 12), CC("nge", 12),
    CC("nl", 13), CC("ge", 13), CC("le", 14), CC("ng", 14), CC("nle", 15), CC("g", 15),
    { "jecxz", { K_REL, N, N }, 0, 1, { 0xE3, 0, 0 }, D_NONE, F_SHORT },
    { "loop", { K_REL, N, N }, 0, 1, { 0xE2, 0, 0 }, D_NONE, F_SHORT },
    { "loope", { K_REL, N, N }, 0, 1, { 0xE1, 0, 0 }, D_NONE, F_SHORT },
    { "loopz", { K_REL, N, N }, 0, 1, { 0xE1, 0, 0 }, D_NONE, F_SHORT },
    { "loopne", { K_REL, N, N }, 0, 1, { 0xE0, 0, 0 }, D_NONE, F_SHORT },
    { "loopnz", { K_REL, N, N }, 0, 1, { 0xE0, 0, 0 }, D_NONE, F_SHORT },
    { "int", { K_THREE, N, N }, 0, 1, { 0xCC, 0, 0 }, D_NONE, 0 },
    { "int", { K_I8, N, N }, 0, 1, { 0xCD, 0, 0 }, D_NONE, 0 },
    { "enter", { K_I16, K_I8, N }, 0, 1, { 0xC8, 0, 0 }, D_NONE, 0 },

    /* --- the rest of the integer set ------------------------------------------------------ */
    ONE("leave", 0xC9), ONE("nop", 0x90), ONE("hlt", 0xF4), ONE("cld", 0xFC), ONE("std", 0xFD), ONE("clc", 0xF8),
    ONE("stc", 0xF9), ONE("cmc", 0xF5), ONE("cli", 0xFA), ONE("sti", 0xFB), ONE("sahf", 0x9E), ONE("lahf", 0x9F),
    ONE("int3", 0xCC), ONE("into", 0xCE), ONE("iret", 0xCF), TWO("ud2", 0x0F, 0x0B), TWO("cpuid", 0x0F, 0xA2),
    TWO("rdtsc", 0x0F, 0x31),
    STRING("movs", 0xA4), STRING("cmps", 0xA6), STRING("stos", 0xAA), STRING("lods", 0xAC), STRING("scas", 0xAE),
    PREFIX("rep", 0xF3), PREFIX("repe", 0xF3), PREFIX("repz", 0xF3), PREFIX("repne", 0xF2), PREFIX("repnz", 0xF2),
    PREFIX("lock", 0xF0),
    { "in", { K_I8, K_ACC, N }, BWL, 1, { 0xE4, 0, 0 }, D_NONE, F_WBIT },
    { "in", { K_DX, K_ACC, N }, BWL, 1, { 0xEC, 0, 0 }, D_NONE, F_WBIT },
    { "in", { K_I8, N, N }, BWL, 1, { 0xE4, 0, 0 }, D_NONE, F_WBIT },         /* inb $port: the suffix names %al */
    { "in", { K_DX, N, N }, BWL, 1, { 0xEC, 0, 0 }, D_NONE, F_WBIT },
    { "out", { K_ACC, K_I8, N }, BWL, 1, { 0xE6, 0, 0 }, D_NONE, F_WBIT },
    { "out", { K_ACC, K_DX, N }, BWL, 1, { 0xEE, 0, 0 }, D_NONE, F_WBIT },
    { "out", { K_I8, N, N }, BWL, 1, { 0xE6, 0, 0 }, D_NONE, F_WBIT },
    { "out", { K_DX, N, N }, BWL, 1, { 0xEE, 0, 0 }, D_NONE, F_WBIT },

    /* --- the x87 -------------------------------------------------------------------------- */
    { "fld", { K_STI, N, N }, 0, 2, { 0xD9, 0xC0, 0 }, D_NONE, F_PLUSR },
    { "fld", { K_M, N, N }, X_S, 1, { 0xD9, 0, 0 }, 0, 0 },
    { "fld", { K_M, N, N }, X_L, 1, { 0xDD, 0, 0 }, 0, 0 },
    { "fld", { K_M, N, N }, X_T, 1, { 0xDB, 0, 0 }, 5, 0 },
    { "fst", { K_STI, N, N }, 0, 2, { 0xDD, 0xD0, 0 }, D_NONE, F_PLUSR },
    { "fst", { K_M, N, N }, X_S, 1, { 0xD9, 0, 0 }, 2, 0 },
    { "fst", { K_M, N, N }, X_L, 1, { 0xDD, 0, 0 }, 2, 0 },
    { "fstp", { K_STI, N, N }, 0, 2, { 0xDD, 0xD8, 0 }, D_NONE, F_PLUSR },
    { "fstp", { K_M, N, N }, X_S, 1, { 0xD9, 0, 0 }, 3, 0 },
    { "fstp", { K_M, N, N }, X_L, 1, { 0xDD, 0, 0 }, 3, 0 },
    { "fstp", { K_M, N, N }, X_T, 1, { 0xDB, 0, 0 }, 7, 0 },
    { "fild", { K_M, N, N }, X_S, 1, { 0xDF, 0, 0 }, 0, 0 },
    { "fild", { K_M, N, N }, X_L, 1, { 0xDB, 0, 0 }, 0, 0 },
    { "fild", { K_M, N, N }, X_Q, 1, { 0xDF, 0, 0 }, 5, 0 },
    { "fist", { K_M, N, N }, X_S, 1, { 0xDF, 0, 0 }, 2, 0 },
    { "fist", { K_M, N, N }, X_L, 1, { 0xDB, 0, 0 }, 2, 0 },
    { "fistp", { K_M, N, N }, X_S, 1, { 0xDF, 0, 0 }, 3, 0 },
    { "fistp", { K_M, N, N }, X_L, 1, { 0xDB, 0, 0 }, 3, 0 },
    { "fistp", { K_M, N, N }, X_Q, 1, { 0xDF, 0, 0 }, 7, 0 },
    FARITH("fadd", 0), FARITH("fmul", 1), FARITH("fsub", 4), FARITH("fsubr", 5), FARITH("fdiv", 6),
    FARITH("fdivr", 7),
    FINT("fiadd", 0), FINT("fimul", 1), FINT("ficom", 2), FINT("ficomp", 3), FINT("fisub", 4), FINT("fisubr", 5),
    FINT("fidiv", 6), FINT("fidivr", 7),
    { "fcom", { K_STI, N, N }, 0, 2, { 0xD8, 0xD0, 0 }, D_NONE, F_PLUSR },
    TWO("fcom", 0xD8, 0xD1),
    { "fcom", { K_M, N, N }, X_S, 1, { 0xD8, 0, 0 }, 2, 0 },
    { "fcom", { K_M, N, N }, X_L, 1, { 0xDC, 0, 0 }, 2, 0 },
    { "fcomp", { K_STI, N, N }, 0, 2, { 0xD8, 0xD8, 0 }, D_NONE, F_PLUSR },
    TWO("fcomp", 0xD8, 0xD9),
    { "fcomp", { K_M, N, N }, X_S, 1, { 0xD8, 0, 0 }, 3, 0 },
    { "fcomp", { K_M, N, N }, X_L, 1, { 0xDC, 0, 0 }, 3, 0 },
    TWO("fcompp", 0xDE, 0xD9),
    { "fucom", { K_STI, N, N }, 0, 2, { 0xDD, 0xE0, 0 }, D_NONE, F_PLUSR },
    TWO("fucom", 0xDD, 0xE1),
    { "fucomp", { K_STI, N, N }, 0, 2, { 0xDD, 0xE8, 0 }, D_NONE, F_PLUSR },
    TWO("fucomp", 0xDD, 0xE9),
    TWO("fucompp", 0xDA, 0xE9),
    { "fxch", { K_STI, N, N }, 0, 2, { 0xD9, 0xC8, 0 }, D_NONE, F_PLUSR },
    TWO("fxch", 0xD9, 0xC9),
    { "ffree", { K_STI, N, N }, 0, 2, { 0xDD, 0xC0, 0 }, D_NONE, F_PLUSR },
    TWO("ftst", 0xD9, 0xE4), TWO("fxam", 0xD9, 0xE5), TWO("fchs", 0xD9, 0xE0), TWO("fabs", 0xD9, 0xE1),
    TWO("fld1", 0xD9, 0xE8), TWO("fldl2t", 0xD9, 0xE9), TWO("fldl2e", 0xD9, 0xEA), TWO("fldpi", 0xD9, 0xEB),
    TWO("fldlg2", 0xD9, 0xEC), TWO("fldln2", 0xD9, 0xED), TWO("fldz", 0xD9, 0xEE),
    TWO("f2xm1", 0xD9, 0xF0), TWO("fyl2x", 0xD9, 0xF1), TWO("fptan", 0xD9, 0xF2), TWO("fpatan", 0xD9, 0xF3),
    TWO("fxtract", 0xD9, 0xF4), TWO("fprem1", 0xD9, 0xF5), TWO("fdecstp", 0xD9, 0xF6), TWO("fincstp", 0xD9, 0xF7),
    TWO("fprem", 0xD9, 0xF8), TWO("fyl2xp1", 0xD9, 0xF9), TWO("fsqrt", 0xD9, 0xFA), TWO("fsincos", 0xD9, 0xFB),
    TWO("frndint", 0xD9, 0xFC), TWO("fscale", 0xD9, 0xFD), TWO("fsin", 0xD9, 0xFE), TWO("fcos", 0xD9, 0xFF),
    TWO("fnop", 0xD9, 0xD0),
    { "fnstsw", { K_AX, N, N }, 0, 2, { 0xDF, 0xE0, 0 }, D_NONE, 0 },
    TWO("fnstsw", 0xDF, 0xE0),
    FMEM("fnstsw", 0xDD, 7),
    { "fstsw", { K_AX, N, N }, 0, 3, { 0x9B, 0xDF, 0xE0 }, D_NONE, 0 },
    THREE("fstsw", 0x9B, 0xDF, 0xE0),
    FWMEM("fstsw", 0xDD, 7),
    FMEM("fnstcw", 0xD9, 7), FWMEM("fstcw", 0xD9, 7), FMEM("fldcw", 0xD9, 5),
    FMEM("fnstenv", 0xD9, 6), FWMEM("fstenv", 0xD9, 6), FMEM("fldenv", 0xD9, 4),
    FMEM("fnsave", 0xDD, 6), FWMEM("fsave", 0xDD, 6), FMEM("frstor", 0xDD, 4),
    FMEM("fbld", 0xDF, 4), FMEM("fbstp", 0xDF, 6),
    TWO("fninit", 0xDB, 0xE3), THREE("finit", 0x9B, 0xDB, 0xE3), TWO("fnclex", 0xDB, 0xE2),
    THREE("fclex", 0x9B, 0xDB, 0xE2), ONE("fwait", 0x9B), ONE("wait", 0x9B),

    /* --- SSE, as far as user/bin/fputest.c goes -------------------------------------------- */
    { "movups", { K_XM, K_XMM, N }, 0, 2, { 0x0F, 0x10, 0 }, D_R, 0 },
    { "movups", { K_XMM, K_M, N }, 0, 2, { 0x0F, 0x11, 0 }, D_R, 0 },
    SSE2("movsd", 0xF2, 0x10),
    { "movsd", { K_XMM, K_M, N }, 0, 3, { 0xF2, 0x0F, 0x11 }, D_R, 0 },
    SSE2("addsd", 0xF2, 0x58), SSE2("mulsd", 0xF2, 0x59), SSE2("subsd", 0xF2, 0x5C), SSE2("divsd", 0xF2, 0x5E),
    SSE2("sqrtsd", 0xF2, 0x51),
    { "cvttsd2si", { K_XM, K_R32, N }, 0, 3, { 0xF2, 0x0F, 0x2C }, D_R, 0 },
    { "cvtsi2sd", { K_RM32, K_XMM, N }, 0, 3, { 0xF2, 0x0F, 0x2A }, D_R, 0 },
    { "stmxcsr", { K_M, N, N }, 0, 2, { 0x0F, 0xAE, 0 }, 3, 0 },
    { "ldmxcsr", { K_M, N, N }, 0, 2, { 0x0F, 0xAE, 0 }, 2, 0 }
};

const long as_noptab = (long)(sizeof(as_optab) / sizeof(as_optab[0]));
