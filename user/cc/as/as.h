/*
SurfOS C toolchain: the assembler
----------------------
File: as.h      Date: 11/22/26
----------------------
as_run() (tc.h) turns AT&T i386 assembly into an ELF32 relocatable object. The text is read once,
a statement at a time:

    as.c        as_run(): statements, labels, messages, memory
    expr.c      expressions: add - sub + number
    dir.c       directives
    insn.c      operands; an instruction against the table; its bytes
    optab.c     the table: each form of each instruction, once
    sym.c       symbols, sections, the names' indexes
    out.c       the layout (which jumps are short), the fields that waited for it, the object

A section is its fixed bytes, in the order they were written, and a list of insertions between
them: what the layout sizes. A jump to a label is two bytes or five (six with a condition), an
alignment is the padding its address asks for, a large fill is its count. So a place in a
section is two numbers, the offset in the fixed bytes and how many insertions come before it,
and its address is the offset plus what those insertions take: one array of running sums a
section, made again each time a jump grows. Nothing is parsed twice.

A field whose value waits for the layout (a symbol's address, a difference of labels) is a fixup:
where it is, how wide, the expression. out.c resolves each to bytes, or to a relocation.

Numbers are 64 bits, as GNU as on a 64-bit host has them, so the same text gives the same bytes;
addresses and sizes are 32 bits kept in unsigned long, and every one is bounded before it is
added to, so that nothing depends on how wide the host's long is.

Written from Intel's instruction set reference (the opcode map and each instruction's encoding
table), the ELF specification (TIS 1.2) and the System V ABI's i386 supplement (relocations).
What GNU as does where those leave a choice was found by assembling small files with it and
reading objdump and readelf, never from its source (docs/superpowers/plans/2026-11-22-c-toolchain-as.md).
*/

#ifndef _AS_H
#define _AS_H

#include <stddef.h>
#include "../tc.h"

typedef long long as_val;               /* an expression's number */
typedef unsigned long long as_uval;

/* --- limits, each with a message ---------------------------------------------------------- */

#define AS_SEC_MAX      0x3ffffffful    /* a section's bytes */
/* never less than a whole program's room: what cc1 lets through (its MAX_STATIC) the assembler takes */
typedef char as_sec_max_holds_a_program[AS_SEC_MAX >= TC_LD_TOP - TC_LD_BASE ? 1 : -1];
#define AS_SECTIONS_MAX 30000           /* two headers each at most: far below SHN_LORESERVE */
#define AS_SYMS_MAX     0xffffffl       /* a relocation has 24 bits for its symbol */
#define AS_ALIGN_MAX    0x100000ul      /* .align: 1 MB */
#define AS_DEPTH_MAX    64              /* parentheses and signs in an expression; a chain of .set */
#define AS_WORK_MAX     20000000ul      /* steps of the careful layout (out.c) before the plain one takes over */
#define AS_PASSES_MAX   100             /* passes of the plain one before every jump still short is made long */
#define AS_NUMS_MAX     1024            /* different numbers of numeric labels */
#define AS_FILL_MAX     0x1000000ul     /* .fill's bytes when its unit is wider than one */
#define AS_STACK_MAX    16              /* .pushsection */

/* --- ELF, as far as an object needs it ---------------------------------------------------- */

#define SHT_NULL     0
#define SHT_PROGBITS 1
#define SHT_SYMTAB   2
#define SHT_STRTAB   3
#define SHT_NOTE     7
#define SHT_NOBITS   8
#define SHT_REL      9

#define SHF_WRITE     0x1ul
#define SHF_ALLOC     0x2ul
#define SHF_EXECINSTR 0x4ul
#define SHF_MERGE     0x10ul
#define SHF_STRINGS   0x20ul
#define SHF_INFO_LINK 0x40ul

#define SHN_ABS    0xfff1u
#define SHN_COMMON 0xfff2u

#define STB_LOCAL  0
#define STB_GLOBAL 1
#define STB_WEAK   2

#define STT_NOTYPE  0
#define STT_OBJECT  1
#define STT_FUNC    2
#define STT_SECTION 3
#define STT_FILE    4

#define R_386_32   1
#define R_386_PC32 2

/* --- expressions and symbols -------------------------------------------------------------- */

struct as_sym;

struct as_expr {
    struct as_sym *add, *sub;           /* add - sub + val; either may be NULL */
    as_val val;
};

/* where a symbol is, besides a section's number in as->sec */
#define SEC_UNDEF  (-1)
#define SEC_ABS    (-2)                 /* a number: value */
#define SEC_COMMON (-3)                 /* .comm: value is its alignment, size.val its size */

enum { B_NONE, B_LOCAL, B_GLOBAL, B_WEAK };     /* what a directive said of a symbol's binding */

struct as_sym {
    char *name;                         /* NULL: a numeric label, or a use of "." */
    int sec;
    unsigned long off;                  /* in a section: after this many of its fixed bytes... */
    long nins;                          /* ...and this many of its insertions */
    as_val value;                       /* SEC_ABS, SEC_COMMON: above. In a section: added to the place
                                           (.set name, label+4) */
    unsigned long addr;                 /* in a section: its address there, once the layout stands */
    unsigned char bind;                 /* B_* */
    unsigned char type;                 /* STT_NOTYPE, STT_OBJECT, STT_FUNC */
    unsigned char vis;                  /* st_other: 0, or .internal 1, .hidden 2, .protected 3 */
    unsigned char temp;                 /* a .L name: not in the object's symbol table... */
    unsigned char keep;                 /* ...unless a relocation names it */
    unsigned char used;                 /* an expression names it, or .type, .size or a visibility does */
    unsigned char held;                 /* an expression holds this very symbol, not only its number */
    unsigned char equ;                  /* .set to what is no number yet: e, settled when all is read */
    unsigned char late;                 /* equ: a difference of labels, a number once the layout stands */
    unsigned char redef;                /* made by .set: another .set may give the name a new value */
    unsigned char past;                 /* a value the name had before it was set again: not in the table */
    unsigned char busy;                 /* its value is being worked out (out.c) */
    unsigned char isfile;               /* .file "name": an STT_FILE symbol, which no expression can name */
    unsigned char has_size;
    struct as_expr e;                   /* equ */
    struct as_expr size;                /* .size's expression; a common's size in val */
    int file, line;                     /* where it was first met */
    long index;                         /* in the object's symbol table */
};

/* --- sections ----------------------------------------------------------------------------- */

enum { INS_JMP, INS_ALIGN, INS_FILL };

struct as_ins {                         /* what the layout sizes */
    unsigned char kind;
    unsigned char lng;                  /* INS_JMP: the long form */
    unsigned char rel;                  /* INS_JMP: its field is left to a relocation (disp holds the bytes) */
    signed char cc;                     /* INS_JMP: the condition, 0 to 15, or -1 for jmp */
    int fill;                           /* INS_ALIGN: the byte, or -1 for no-ops in code and 0 elsewhere.
                                           INS_FILL: the byte */
    unsigned long at;                   /* it stands before this offset of the fixed bytes */
    unsigned long size;                 /* what it takes as the layout stands; INS_FILL: always */
    unsigned long align, max;           /* INS_ALIGN: to a multiple of align, unless that takes over max (0: any) */
    struct as_expr to;                  /* INS_JMP: the target */
    unsigned long disp;                 /* INS_JMP: the displacement's bytes, once known */
    int file, line;
};

struct as_fix {                         /* a field of the fixed bytes that waits for the layout */
    unsigned long at;
    long nins;                          /* insertions before it */
    unsigned char size;                 /* 1, 2, 4 or 8 bytes */
    unsigned char pcrel;                /* relative to the end of its instruction... */
    unsigned char end;                  /* ...which is this far from the field's start */
    unsigned char data;                 /* a data directive's: a number too large is cut, with a warning */
    struct as_expr e;
    int file, line;
};

struct as_rel {
    unsigned long off;
    int type;                           /* R_386_* */
    struct as_sym *sym;                 /* the symbol; or NULL and... */
    int sec;                            /* ...the section whose symbol it is; or -1: none (symbol 0) */
};

struct as_sec {
    char *name;
    unsigned long type, flags, entsize, align;
    struct tc_buf data;                 /* the fixed bytes; SHT_NOBITS has none... */
    unsigned long len;                  /* ...only their count */
    struct as_ins *ins;
    long nins, cins;
    unsigned long fills;                /* what its INS_FILL insertions take */
    struct as_fix *fix;
    long nfix, cfix;
    struct as_rel *rel;
    long nrel, crel;
    unsigned long *grow;                /* grow[i]: what insertions 0..i-1 take; nins + 1 of them */
    unsigned long total;                /* len + grow[nins] */
    int need_sym;                       /* a relocation names the section itself */
    long symidx;                        /* its STT_SECTION symbol */
    int shndx, relshndx;                /* in the object: itself, its SHT_REL; 0: not there */
    unsigned long fileoff, reloff;
    unsigned long shname, relname;      /* in .shstrtab */
};

/* --- operands and the table of instructions ----------------------------------------------- */

enum { O_REG, O_IMM, O_MEM, O_ST, O_XMM };

struct as_opnd {
    int kind;
    int star;                           /* *operand: a jump or a call through it */
    int reg, rsize;                     /* O_REG: its number and 1, 2 or 4 bytes; O_ST, O_XMM: its number */
    int bare_st;                        /* O_ST: written %st, without (i) */
    struct as_expr e;                   /* O_IMM: the value; O_MEM: the displacement */
    int has_disp;
    int base, index, scale;             /* O_MEM: registers' numbers or -1; 1, 2, 4, 8 */
};

/* What an operand must be, in a row of the table. "The size" is the operation's: the suffix, or
   what the registers say. */
enum {
    K_NONE,
    K_R, K_RM, K_ACC,           /* a register of the size; that or memory; %al %ax %eax */
    K_M,                        /* memory */
    K_MOFFS,                    /* memory that is an address alone */
    K_I,                        /* an immediate of the size */
    K_I8,                       /* an immediate in one byte */
    K_IS8,                      /* a number that a sign-extended byte holds */
    K_I16,                      /* an immediate in two bytes: ret $n */
    K_ONE, K_THREE,             /* the numbers $1 and $3 */
    K_CL, K_DX, K_AX,           /* those registers; %dx also as (%dx) */
    K_R8, K_RM8, K_R16, K_RM16, K_R32, K_RM32,
    K_ST0, K_STI,               /* %st; %st(i), and %st is %st(0) */
    K_REL,                      /* where a jump or a call goes: a label, a number */
    K_IND,                      /* *%reg or *memory */
    K_XMM, K_XM                 /* an SSE register; that or memory */
};

/* the sizes a row takes: an integer operation's b w l, or what an x87 memory operand is */
#define S_B 1
#define S_W 2
#define S_L 4
#define X_S 8                   /* s: a float, a 16-bit integer */
#define X_L 16                  /* l: a double, a 32-bit integer */
#define X_T 32                  /* t: a long double */
#define X_Q 64                  /* ll or q: a 64-bit integer */

#define D_R    8                /* digit: ModRM's reg field holds a register */
#define D_NONE 9                /* no ModRM */

#define F_WBIT   0x001          /* the last opcode byte is one more for w and l than for b */
#define F_PLUSR  0x002          /* a register's number is added to the last opcode byte */
#define F_DEF32  0x004          /* no suffix and no register: l */
#define F_REGRM  0x008          /* the register is ModRM's r/m too (imul $3, %eax) */
#define F_JMP    0x010          /* jmp to a label: short or long, as the layout finds */
#define F_JCC    0x020          /* a conditional jump likewise */
#define F_CALL   0x040          /* a four-byte displacement */
#define F_SHORT  0x080          /* a one-byte displacement and no other form (loop, jecxz) */
#define F_PREFIX 0x100          /* rep, lock: the instruction follows on the line */

struct as_op {
    const char *name;
    unsigned char k[3];         /* operands, the source first as AT&T writes them */
    unsigned char sizes;
    unsigned char nopc;
    unsigned char opc[3];
    unsigned char digit;        /* 0 to 7 for ModRM's reg field, D_R, D_NONE */
    unsigned short flags;
};

extern const struct as_op as_optab[];
extern const long as_noptab;
long as_op_find(const char *name, size_t len);           /* a mnemonic's first row, or -1 (optab.c) */

/* --- one run ------------------------------------------------------------------------------ */

struct as_node {                /* a name in an index (sym.c) */
    long idx;                   /* the number it stands for */
    long left, right;           /* nodes, counted from 1; 0: none */
    int height;
};

struct as_index {               /* names to numbers, in at most 1.45 log2(n) comparisons a lookup */
    struct as_node *node;
    long n, cap;
    long root;
    unsigned long steps;        /* comparisons made, for a test to bound */
};

enum { H_SYM, H_SEC };

struct as_num {                 /* a numeric label's number: 1: and 1b, 1f */
    as_val n;
    struct as_sym *last;        /* the latest N: for Nb */
    struct as_sym *next;        /* what Nf uses until the next N: comes */
    int file, line;             /* where next was first used */
};

struct as {
    struct tc_diag *d;
    int stop;                   /* memory ran out, or too many errors: the run ends */

    const char *p, *end;        /* the text still to read */
    struct tc_buf stmt;         /* the statement at hand, with a 0 after it */
    struct tc_buf str;          /* a string's bytes, for .ascii and its like */
    int lineno;                 /* of the text at p, as markers number it */
    int phys;                   /* and counted from the text's first line */
    int bol;                    /* p is at the start of a line */
    int line;                   /* of the statement at hand */
    int file;                   /* its file's number in files */
    char **files;               /* names for messages: the caller's, then each line marker's */
    int nfiles, cfiles;

    struct as_sec **sec;
    int nsec, csec;
    int cur, prev;              /* the section being written; .previous */
    int stack[AS_STACK_MAX], nstack;

    struct as_sym **sym;
    long nsym, csym;
    struct as_num *num;
    int nnum, cnum;

    struct as_index isym, isec;

    as_uval bytes;              /* what the sections with contents hold so far, all together */

    struct tc_buf symtab, strtab, shstr;
};

/* as.c */
void as_err(struct as *a, const char *fmt, ...) TC_PRINTF(2, 3);        /* at the statement at hand */
void as_err_at(struct as *a, int file, int line, const char *fmt, ...) TC_PRINTF(4, 5);
void as_warn(struct as *a, const char *fmt, ...) TC_PRINTF(2, 3);
void as_warn_at(struct as *a, int file, int line, const char *fmt, ...) TC_PRINTF(4, 5);
void as_nomem(struct as *a);
void *as_alloc(struct as *a, size_t n);
void *as_grow(struct as *a, void *p, long *cap, long need, size_t elem);
void as_fmt(char *buf, as_val v);       /* a number for a message: 24 bytes are enough */
int as_fits(as_val v, int size);        /* v in size bytes, signed or unsigned */
void as_le(unsigned char *b, as_val v, int size);
const char *as_skip(const char *p);     /* past spaces */
int as_at_end(const char *p);           /* nothing but spaces left */
int as_isname(int c);                   /* may be in a symbol's name */
int as_isname0(int c);                  /* may start one */

/* sym.c */
long as_index_find(struct as *a, struct as_index *x, int which, const char *name, size_t len);
int as_index_add(struct as *a, struct as_index *x, int which, long idx);
struct as_sym *as_sym_again(struct as *a, struct as_sym *old);         /* the name's next value; NULL: no memory */
struct as_sym *as_sym_get(struct as *a, const char *name, size_t len);  /* found or made; NULL: no memory */
struct as_sym *as_sym_anon(struct as *a);
struct as_sym *as_sym_file(struct as *a, const char *name, size_t len); /* .file's symbol; NULL: no memory */
struct as_sym *as_sym_here(struct as *a);                               /* an unnamed one at this place */
int as_sym_define(struct as *a, struct as_sym *s);                      /* a label here: 0, or -1 said */
int as_sec_get(struct as *a, const char *name, size_t len, int have, unsigned long flags, unsigned long type,
               unsigned long entsize);                                  /* its number, or -1 said */
int as_num_label(struct as *a, as_val n);                               /* N: */
struct as_sym *as_num_ref(struct as *a, as_val n, int forward);         /* Nb, Nf; NULL said */

/* expr.c */
int as_expr(struct as *a, const char **pp, struct as_expr *e);          /* 0, or -1 said */
int as_expr_abs(struct as *a, const char **pp, as_val *v);              /* a number now, or -1 said */

/* the section being written (sym.c) */
int as_put(struct as *a, const void *bytes, unsigned long n);           /* 0, or -1 said */
int as_put_fill(struct as *a, unsigned long n, int byte);
int as_put_expr(struct as *a, const struct as_expr *e, int size, int data);     /* a field: bytes or a fixup */
int as_add_fix(struct as *a, unsigned long at, int size, int pcrel, int end, int data, const struct as_expr *e);
struct as_ins *as_add_ins(struct as *a, struct as_sec *s, int kind);
int as_align(struct as *a, int secno, unsigned long align, int fill, unsigned long max);

/* dir.c */
void as_directive(struct as *a, const char *name, size_t len, const char *rest);
void as_assign(struct as *a, const char *name, size_t len, const char *rest);  /* name = expr, .set */

/* insn.c */
void as_insn(struct as *a, const char *name, size_t len, const char *rest);

/* out.c */
void as_finish(struct as *a, struct tc_buf *out);

#endif
