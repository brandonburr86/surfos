/*
SurfOS C toolchain: cc1's code generator
----------------------
File: gen.c     Date: 11/22/26
----------------------
A function's tree into i486 and x87 instructions, in the plainest shape that is right; only what
the brief's "The assembly both sides agree on" lists is written.

Where values are:
    an integer of up to 32 bits, a pointer      %eax, extended to 32 bits as its type says
    a 64-bit integer                            %edx:%eax
    a floating value                            %st(0), in the x87's extended precision
    a structure or union                        its address in %eax

A binary operation works out its left operand, pushes it, works out the right one and pops; a
constant on the right is used in place. %ecx and %edx are scratch; %ebx is never used; %esi and
%edi are saved around the one use they have (rep movs, rep stos). Every local and temporary
object has a place in the frame, given when the function was read, so the frame's size is known
before the first instruction. c->depth counts what expressions have pushed below the frame: a
call needs %esp 16-aligned, and pads by it.

The calling convention is GCC's for i386: arguments pushed right to left and removed by the
caller, a structure's result written through a hidden first argument that the callee removes
(ret $4), results in %eax, %edx:%eax or %st(0), 64-bit division by __divdi3 and its three kin.

Floating comparisons go through fucompp, fnstsw %ax and sahf, after which the unsigned
conditions read the result and the parity flag says "unordered". Subtraction and division are
written with %st as the destination (fsub %st(1),%st and then fstp %st(1)), which keeps clear of
the operand forms where AT&T syntax and Intel's manual name the reversed instruction differently.
*/

#include "cc1.h"

enum { C_VOID, C_I32, C_I64, C_FP, C_AGG };

/* An operand that needs no code to find: label+disp, .LCn+disp, or disp(reg). */
struct ea {
    const char *label;
    int lab;
    int disp;
    const char *reg;
};

static void gen_expr(struct cc *c, struct node *n);
static void gen_addr(struct cc *c, struct node *n);
static void gen_discard(struct cc *c, struct node *n);
static void gen_branch(struct cc *c, struct node *n, int label, int sense);
static void gen_stmt(struct cc *c, struct stmt *s);
static void object_init(struct cc *c, struct sym *s, struct init *init);

static int cls(struct type *t) {
    if(t->kind == TY_VOID) return C_VOID;
    if(c1_is_fp(t)) return C_FP;
    if(c1_is_64(t)) return C_I64;
    if(c1_is_agg(t) || t->kind == TY_ARRAY || t->kind == TY_FUNC) return C_AGG;
    return C_I32;
}

/* --- writing ------------------------------------------------------------------------------ */

static void o(struct cc *c, const char *fmt, ...) TC_PRINTF(2, 3);

/* one instruction: a tab, the text, a newline */
static void o(struct cc *c, const char *fmt, ...) {
    va_list ap;

    tc_buf_putc(c->out, '\t');
    va_start(ap, fmt);
    tc_buf_vprintf(c->out, fmt, ap);
    va_end(ap);
    tc_buf_putc(c->out, '\n');
}

int c1_new_label(struct cc *c) {
    return c->next_label++;
}

static void label(struct cc *c, int n) {
    tc_buf_printf(c->out, ".L%d:\n", n);
}

static void put_ea(struct cc *c, const struct ea *a, int extra) {
    int disp = a->disp + extra;

    if(a->reg) {
        if(disp) tc_buf_printf(c->out, "%d(%s)", disp, a->reg);
        else tc_buf_printf(c->out, "(%s)", a->reg);
        return;
    }
    if(a->label) tc_buf_puts(c->out, a->label);
    else tc_buf_printf(c->out, ".LC%d", a->lab);
    if(disp > 0) tc_buf_printf(c->out, "+%d", disp);
    else if(disp < 0) tc_buf_printf(c->out, "%d", disp);
}

/* An instruction with one such operand: "before" up to it, "after" behind it. */
static void oe(struct cc *c, const char *before, const struct ea *a, int extra, const char *after) {
    tc_buf_putc(c->out, '\t');
    tc_buf_puts(c->out, before);
    put_ea(c, a, extra);
    tc_buf_puts(c->out, after);
    tc_buf_putc(c->out, '\n');
}

static int imm32(i64 v) {
    u64 u = (u64)v & 0xffffffffu;

    return u & 0x80000000u ? (int)((i64)u - ((i64)1 << 32)) : (int)u;
}

static void push_eax(struct cc *c) {
    o(c, "pushl\t%%eax");
    c->depth += 4;
}

static void push_edx_eax(struct cc *c) {
    o(c, "pushl\t%%edx");
    o(c, "pushl\t%%eax");
    c->depth += 8;
}

/* --- constants in read-only data ---------------------------------------------------------- */

static void ro_long(struct cc *c, unsigned v) {
    tc_buf_printf(&c->ro, "\t.long\t%u\n", v & 0xffffffffu);
}

static int fp_same(const struct fpv *a, const struct fpv *b) {
    return a->kind == b->kind && a->neg == b->neg && (a->kind != FP_NUM || (a->exp == b->exp && a->man == b->man));
}

/* 1 when v is a value the floating type t holds exactly */
static int fp_fits(const struct fpv *v, struct type *t) {
    struct fpv r;

    c1_fp_round(&r, v, c1_prec(t));
    return fp_same(&r, v);
}

/* A constant's value is in the x87's precision whatever its type: it is written in the smallest of the three
   formats that holds it exactly, and *as is that format's type, to load it by. */
static int fp_const(struct cc *c, const struct fpv *v, struct type **as) {
    struct type *t = c->basic[fp_fits(v, c->basic[TY_FLOAT]) ? TY_FLOAT : fp_fits(v, c->basic[TY_DOUBLE]) ? TY_DOUBLE : TY_LDOUBLE];
    int lab = c1_new_label(c);
    struct fpv machine;
    unsigned se;
    u64 bits;

    if(v->kind == FP_NAN) {                     /* here it is the NaN the x87 would have made: see set_nan() in fp.c */
        machine = *v;
        machine.neg = machine.exp;
        v = &machine;
    }
    *as = t;
    tc_buf_printf(&c->ro, "\t.section\t.rodata\n\t.balign\t4\n.LC%d:\n", lab);
    if(t->kind == TY_FLOAT) ro_long(c, c1_fp_float_bits(v));
    else if(t->kind == TY_DOUBLE) {
        bits = c1_fp_double_bits(v);
        ro_long(c, (unsigned)(bits & 0xffffffffu));
        ro_long(c, (unsigned)(bits >> 32));
    }
    else {
        c1_fp_ldouble_bits(v, &bits, &se);
        ro_long(c, (unsigned)(bits & 0xffffffffu));
        ro_long(c, (unsigned)(bits >> 32));
        ro_long(c, se);
    }
    return lab;
}

/* a float with these bits, written once a file: 2^63, 2^64 and infinity for the conversions and tests */
static int float_bits_label(struct cc *c, int *slot, unsigned bits) {
    if(!*slot) {
        *slot = c1_new_label(c);
        tc_buf_printf(&c->ro, "\t.section\t.rodata\n\t.balign\t4\n.LC%d:\n", *slot);
        ro_long(c, bits);
    }
    return *slot;
}

int c1_string_label(struct cc *c, struct strlit *s) {
    if(!s->lab) {
        s->lab = c1_new_label(c);
        tc_buf_printf(&c->ro, "\t.section\t.rodata\n.LC%d:\n", s->lab);
        c1_emit_string(&c->ro, s->p, s->len);
    }
    return s->lab;
}

/* --- loads and stores --------------------------------------------------------------------- */

/* 1 and *a when n is an object whose place needs no code: a variable, or a member of one. */
static int direct_ea(struct cc *c, struct node *n, struct ea *a) {
    int extra = 0;

    for(;; n = n->a) {
        if(n->op == N_MEMBER) {
            extra += (int)n->i;
            continue;
        }
        if(n->op == N_VAR) {
            a->label = n->sym->label;
            a->lab = 0;
            a->disp = (n->sym->label ? 0 : n->sym->offset) + extra;
            a->reg = n->sym->label ? NULL : "%ebp";
            return 1;
        }
        if(n->op == N_STR) {
            a->label = NULL;
            a->lab = c1_string_label(c, n->s);
            a->disp = extra;
            a->reg = NULL;
            return 1;
        }
        return 0;
    }
}

static void reg_ea(struct ea *a, const char *reg) {
    a->label = NULL;
    a->lab = 0;
    a->disp = 0;
    a->reg = reg;
}

static void load(struct cc *c, struct type *t, const struct ea *a) {
    switch(t->kind) {
    case TY_BOOL: case TY_UCHAR: oe(c, "movzbl\t", a, 0, ",%eax"); break;
    case TY_CHAR: case TY_SCHAR: oe(c, "movsbl\t", a, 0, ",%eax"); break;
    case TY_SHORT: oe(c, "movswl\t", a, 0, ",%eax"); break;
    case TY_USHORT: oe(c, "movzwl\t", a, 0, ",%eax"); break;
    case TY_LLONG: case TY_ULLONG:
        oe(c, "movl\t", a, 4, ",%edx");         /* the high half first: a may be (%eax) */
        oe(c, "movl\t", a, 0, ",%eax");
        break;
    case TY_FLOAT: oe(c, "flds\t", a, 0, ""); break;
    case TY_DOUBLE: oe(c, "fldl\t", a, 0, ""); break;
    case TY_LDOUBLE: oe(c, "fldt\t", a, 0, ""); break;
    default: oe(c, "movl\t", a, 0, ",%eax"); break;
    }
}

/* The value where its class has it, into a: a floating one is popped. a must not use %eax or %edx. */
static void store(struct cc *c, struct type *t, const struct ea *a) {
    switch(t->kind) {
    case TY_BOOL: case TY_UCHAR: case TY_CHAR: case TY_SCHAR: oe(c, "movb\t%al,", a, 0, ""); break;
    case TY_SHORT: case TY_USHORT: oe(c, "movw\t%ax,", a, 0, ""); break;
    case TY_LLONG: case TY_ULLONG:
        oe(c, "movl\t%eax,", a, 0, "");
        oe(c, "movl\t%edx,", a, 4, "");
        break;
    case TY_FLOAT: oe(c, "fstps\t", a, 0, ""); break;
    case TY_DOUBLE: oe(c, "fstpl\t", a, 0, ""); break;
    case TY_LDOUBLE: oe(c, "fstpt\t", a, 0, ""); break;
    default: oe(c, "movl\t%eax,", a, 0, ""); break;
    }
}

static unsigned field_mask(struct member *m) {
    return m->bits >= 32 ? 0xffffffffu : (1u << m->bits) - 1;
}

/* the bits of a field that start at bit shift of %eax, extended as the field's declared type says */
static void extract_bits(struct cc *c, struct member *m, int shift) {
    if(!c1_is_unsigned(m->ty)) {
        if(32 - shift - m->bits) o(c, "shll\t$%d,%%eax", 32 - shift - m->bits);
        if(32 - m->bits) o(c, "sarl\t$%d,%%eax", 32 - m->bits);
    }
    else {
        if(shift) o(c, "shrl\t$%d,%%eax", shift);
        if(m->bits < 32) o(c, "andl\t$%d,%%eax", imm32(field_mask(m)));
    }
}

/* A bit-field is read through its unit: 1, 2 or 4 bytes, or, only in a packed structure, the 3 or 5 that a
   field can span there. Those are read in two parts, the upper one first since a may be (%eax). */
static void load_field(struct cc *c, struct member *m, const struct ea *a) {
    if(m->unit == 3) {
        oe(c, "movzbl\t", a, 2, ",%edx");
        oe(c, "movzwl\t", a, 0, ",%eax");
        o(c, "shll\t$16,%%edx");
        o(c, "orl\t%%edx,%%eax");
    }
    else if(m->unit == 5) {
        oe(c, "movzbl\t", a, 4, ",%edx");
        oe(c, "movl\t", a, 0, ",%eax");
        o(c, "shrdl\t$%d,%%edx,%%eax", m->shift);
        extract_bits(c, m, 0);
        return;
    }
    else oe(c, m->unit == 1 ? "movzbl\t" : m->unit == 2 ? "movzwl\t" : "movl\t", a, 0, ",%eax");
    extract_bits(c, m, m->shift);
}

/* "op $imm,a": an instruction on memory with a constant */
static void oi(struct cc *c, const char *op, int imm, const struct ea *a, int extra) {
    tc_buf_printf(c->out, "\t%s\t$%d,", op, imm);
    put_ea(c, a, extra);
    tc_buf_putc(c->out, '\n');
}

/* %eax into the bit-field; afterwards %eax is the field's new value. a must not use %eax or %edx. */
static void store_field(struct cc *c, struct member *m, const struct ea *a) {
    unsigned mask = field_mask(m);
    u64 placed = (u64)mask << m->shift;         /* the field's bits within its unit */

    if(m->bits < 32) o(c, "andl\t$%d,%%eax", imm32(mask));
    if(m->unit == 3 || m->unit == 5) {
        /* a packed field's three or five bytes: in place, the low two or four bytes and then the one above */
        o(c, "movl\t%%eax,%%edx");
        if(m->shift) o(c, "shll\t$%d,%%edx", m->shift);
        if(m->unit == 3) {
            oi(c, "andw", (int)(~placed & 0xffff), a, 0);
            oe(c, "orw\t%dx,", a, 0, "");
            o(c, "shrl\t$16,%%edx");
        }
        else {
            oi(c, "andl", imm32((i64)~placed), a, 0);
            oe(c, "orl\t%edx,", a, 0, "");
            o(c, "movl\t%%eax,%%edx");
            o(c, "shrl\t$%d,%%edx", 32 - m->shift);     /* five bytes: the field does not start on one */
        }
        oi(c, "andb", (int)(~(placed >> (m->unit == 3 ? 16 : 32)) & 0xff), a, m->unit - 1);
        oe(c, "orb\t%dl,", a, m->unit - 1, "");
        extract_bits(c, m, 0);
        return;
    }
    if(m->shift) o(c, "shll\t$%d,%%eax", m->shift);
    oe(c, m->unit == 1 ? "movzbl\t" : m->unit == 2 ? "movzwl\t" : "movl\t", a, 0, ",%edx");
    o(c, "andl\t$%d,%%edx", imm32((i64)~placed));
    o(c, "orl\t%%eax,%%edx");
    oe(c, m->unit == 1 ? "movb\t%dl," : m->unit == 2 ? "movw\t%dx," : "movl\t%edx,", a, 0, "");
    extract_bits(c, m, m->shift);
}

static struct member *field_of(struct node *n) {
    return n->op == N_MEMBER && n->m->bits >= 0 ? n->m : NULL;
}

/* size bytes from (%eax) to (%ecx); the destination's address is in %eax afterwards */
static void copy(struct cc *c, int size) {
    struct ea src, dst;
    int k = 0;

    if(size <= 16) {
        reg_ea(&src, "%eax");
        reg_ea(&dst, "%ecx");
        for(; size - k >= 4; k += 4) {
            oe(c, "movl\t", &src, k, ",%edx");
            oe(c, "movl\t%edx,", &dst, k, "");
        }
        if(size - k >= 2) {
            oe(c, "movw\t", &src, k, ",%dx");
            oe(c, "movw\t%dx,", &dst, k, "");
            k += 2;
        }
        if(size - k) {
            oe(c, "movb\t", &src, k, ",%dl");
            oe(c, "movb\t%dl,", &dst, k, "");
        }
        o(c, "movl\t%%ecx,%%eax");
        return;
    }
    o(c, "pushl\t%%esi");
    o(c, "pushl\t%%edi");
    o(c, "movl\t%%eax,%%esi");
    o(c, "movl\t%%ecx,%%edi");
    o(c, "movl\t$%d,%%ecx", size / 4);
    o(c, "rep movsl");
    if(size % 4) {
        o(c, "movl\t$%d,%%ecx", size % 4);
        o(c, "rep movsb");
    }
    o(c, "leal\t%d(%%edi),%%eax", -size);
    o(c, "popl\t%%edi");
    o(c, "popl\t%%esi");
}

/* size bytes of 0 at a, which is in the frame */
static void zero_fill(struct cc *c, const struct ea *a, int size) {
    int k = 0;

    if(size <= 16) {
        for(; size - k >= 4; k += 4) oe(c, "movl\t$0,", a, k, "");
        if(size - k >= 2) {
            oe(c, "movw\t$0,", a, k, "");
            k += 2;
        }
        if(size - k) oe(c, "movb\t$0,", a, k, "");
        return;
    }
    o(c, "pushl\t%%edi");
    oe(c, "leal\t", a, 0, ",%edi");
    o(c, "xorl\t%%eax,%%eax");
    o(c, "movl\t$%d,%%ecx", size / 4);
    o(c, "rep stosl");
    if(size % 4) {
        o(c, "movl\t$%d,%%ecx", size % 4);
        o(c, "rep stosb");
    }
    o(c, "popl\t%%edi");
}

/* --- conversions -------------------------------------------------------------------------- */

/* %st(0) to an integer, truncated: the control word is set to chop for the one instruction. */
static void fp_to_int(struct cc *c, int is64) {
    o(c, "subl\t$12,%%esp");
    o(c, "fnstcw\t(%%esp)");
    o(c, "movzwl\t(%%esp),%%eax");
    o(c, "orl\t$3072,%%eax");
    o(c, "movw\t%%ax,2(%%esp)");
    o(c, "fldcw\t2(%%esp)");
    o(c, is64 ? "fistpll\t4(%%esp)" : "fistpl\t4(%%esp)");
    o(c, "fldcw\t(%%esp)");
    o(c, "movl\t4(%%esp),%%eax");
    if(is64) o(c, "movl\t8(%%esp),%%edx");
    o(c, "addl\t$12,%%esp");
}

/* %st(0) through memory, which rounds it to t's precision */
static void fp_round(struct cc *c, struct type *t) {
    if(t->kind == TY_LDOUBLE) return;
    o(c, "subl\t$8,%%esp");
    o(c, t->kind == TY_FLOAT ? "fstps\t(%%esp)" : "fstpl\t(%%esp)");
    o(c, t->kind == TY_FLOAT ? "flds\t(%%esp)" : "fldl\t(%%esp)");
    o(c, "addl\t$8,%%esp");
}

/* the flags after a comparison of %st(0) with 0: "not equal or unordered" is what C calls true */
static void fp_test_zero(struct cc *c) {
    o(c, "fldz");
    o(c, "fucompp");
    o(c, "fnstsw\t%%ax");
    o(c, "sahf");
}

static void narrow(struct cc *c, struct type *from, struct type *to) {
    int fs = c1_size(from), ts = c1_size(to);

    /* nothing to do when %eax, extended as from says, already reads right as to */
    if(ts >= 4 || (fs == ts && c1_is_unsigned(from) == c1_is_unsigned(to))) return;
    if(fs < ts && (c1_is_unsigned(from) || !c1_is_unsigned(to))) return;
    switch(to->kind) {
    case TY_CHAR: case TY_SCHAR: o(c, "movsbl\t%%al,%%eax"); break;
    case TY_UCHAR: o(c, "movzbl\t%%al,%%eax"); break;
    case TY_SHORT: o(c, "movswl\t%%ax,%%eax"); break;
    case TY_USHORT: o(c, "movzwl\t%%ax,%%eax"); break;
    default: break;
    }
}

/* The value of type from, where its class has it, becomes one of type to. */
static void cast_code(struct cc *c, struct type *from, struct type *to) {
    int fc = cls(from), tc = cls(to), l1, l2;
    struct ea a;

    if(tc == C_VOID) {
        if(fc == C_FP) o(c, "fstp\t%%st(0)");
        return;
    }
    if(tc == C_AGG || fc == C_AGG || fc == C_VOID) return;
    if(to->kind == TY_BOOL) {
        if(from->kind == TY_BOOL) return;
        if(fc == C_FP) {
            fp_test_zero(c);
            o(c, "setne\t%%al");
            o(c, "setp\t%%cl");
            o(c, "orb\t%%cl,%%al");
        }
        else {
            if(fc == C_I64) o(c, "orl\t%%edx,%%eax");
            else o(c, "testl\t%%eax,%%eax");
            o(c, "setne\t%%al");
        }
        o(c, "movzbl\t%%al,%%eax");
        return;
    }
    if(tc == C_I32) {
        if(fc == C_FP) {
            /* an unsigned 32-bit value may not fit a signed one: through 64 bits, as GCC does */
            fp_to_int(c, c1_size(to) == 4 && c1_is_unsigned(to));
            narrow(c, c->basic[TY_INT], to);
        }
        else narrow(c, fc == C_I64 ? c->basic[TY_INT] : from, to);
        return;
    }
    if(tc == C_I64) {
        /* a pointer widens as a signed number does: GCC's choice, and its objects are what this is linked with */
        if(fc == C_I32) o(c, c1_is_unsigned(from) && from->kind != TY_PTR ? "xorl\t%%edx,%%edx" : "cltd");
        else if(fc == C_FP) {
            if(to->kind == TY_LLONG) fp_to_int(c, 1);
            else {
                /* at 2^63 and above: take 2^63 off, convert, and put the top bit back */
                a.label = NULL;
                a.reg = NULL;
                a.disp = 0;
                a.lab = float_bits_label(c, &c->lab_2p63, 0x5f000000u);
                l1 = c1_new_label(c);
                l2 = c1_new_label(c);
                oe(c, "flds\t", &a, 0, "");
                o(c, "fucomp\t%%st(1)");
                o(c, "fnstsw\t%%ax");
                o(c, "sahf");
                o(c, "ja\t.L%d", l1);
                oe(c, "fsubs\t", &a, 0, "");
                fp_to_int(c, 1);
                o(c, "addl\t$-2147483648,%%edx");
                o(c, "jmp\t.L%d", l2);
                label(c, l1);
                fp_to_int(c, 1);
                label(c, l2);
            }
        }
        return;
    }
    /* to a floating type */
    if(fc == C_I32) {
        if(c1_is_unsigned(from)) {
            o(c, "pushl\t$0");
            o(c, "pushl\t%%eax");
            o(c, "fildll\t(%%esp)");
            o(c, "addl\t$8,%%esp");
        }
        else {
            o(c, "pushl\t%%eax");
            o(c, "fildl\t(%%esp)");
            o(c, "addl\t$4,%%esp");
        }
    }
    else if(fc == C_I64) {
        o(c, "pushl\t%%edx");
        o(c, "pushl\t%%eax");
        o(c, "fildll\t(%%esp)");
        o(c, "addl\t$8,%%esp");
        if(from->kind == TY_ULLONG) {
            /* fild read it as signed: a set top bit made it 2^64 too small */
            a.label = NULL;
            a.reg = NULL;
            a.disp = 0;
            a.lab = float_bits_label(c, &c->lab_2p64, 0x5f800000u);
            l1 = c1_new_label(c);
            o(c, "testl\t%%edx,%%edx");
            o(c, "jns\t.L%d", l1);
            oe(c, "fadds\t", &a, 0, "");
            label(c, l1);
        }
    }
    else {
        if(c1_prec(to) < c1_prec(from)) fp_round(c, to);
        return;
    }
    /* From an integer the value is its type's at once, asked for or not (as GCC has it): fild read every bit,
       so a type with fewer than the integer has is rounded to. */
    if(c1_size(from) * 8 > c1_prec(to)) fp_round(c, to);
}

/* 1 when n's value is known to have no more precision than the floating type t holds, so that rounding it to
   t would change nothing. A floating value is worked out in the x87's 80 bits whatever its type (C99's
   FLT_EVAL_METHOD 2); what comes out of an object, a call, an assignment or a written cast has its type's. */
static int is_rounded(struct node *n, struct type *t) {
    int p = c1_prec(t);

    for(;;) {
        switch(n->op) {
        case N_FCON:
            return fp_fits(n->f, t);
        case N_VAR: case N_DEREF: case N_MEMBER: case N_COMPOUND: case N_ASSIGN: case N_ASSIGNOP: case N_POSTINC:
        case N_CALL:
            return c1_prec(n->ty) <= p;
        case N_CAST:
            if(!c1_is_fp(n->a->ty))             /* from an integer: rounded to its type, or exact in the integer's bits */
                return c1_prec(n->ty) <= p || c1_size(n->a->ty) * 8 <= p;
            if(n->explicit_cast || c1_prec(n->ty) < c1_prec(n->a->ty)) return c1_prec(n->ty) <= p;
            n = n->a;                           /* widened without being asked: as precise as it was */
            break;
        case N_COMMA:
            n = n->b;
            break;
        case N_COND:
            if(!is_rounded(n->a, t)) return 0;  /* as deep as the tree is high */
            n = n->b;
            break;
        default:
            return 0;
        }
    }
}

/* --- operations --------------------------------------------------------------------------- */

static const char *setcc(int op, int uns) {
    switch(op) {
    case N_EQ: return "e";
    case N_NE: return "ne";
    case N_LT: return uns ? "b" : "l";
    case N_LE: return uns ? "be" : "le";
    case N_GT: return uns ? "a" : "g";
    default: return uns ? "ae" : "ge";
    }
}

static int negate(int op) {
    switch(op) {
    case N_EQ: return N_NE;
    case N_NE: return N_EQ;
    case N_LT: return N_GE;
    case N_LE: return N_GT;
    case N_GT: return N_LE;
    default: return N_LT;
    }
}

static const char *i32_name(int op) {
    switch(op) {
    case N_ADD: return "addl";
    case N_SUB: return "subl";
    case N_MUL: return "imull";
    case N_AND: return "andl";
    case N_OR: return "orl";
    default: return "xorl";
    }
}

/* The left operand in %eax, the right in %ecx: the result in %eax. t is the operation's type. */
static void i32_tail(struct cc *c, int op, struct type *t) {
    int uns = c1_is_unsigned(t);

    switch(op) {
    case N_DIV: case N_MOD:
        if(uns) {
            o(c, "xorl\t%%edx,%%edx");
            o(c, "divl\t%%ecx");
        }
        else {
            o(c, "cltd");
            o(c, "idivl\t%%ecx");
        }
        if(op == N_MOD) o(c, "movl\t%%edx,%%eax");
        break;
    case N_SHL: o(c, "shll\t%%cl,%%eax"); break;
    case N_SHR: o(c, uns ? "shrl\t%%cl,%%eax" : "sarl\t%%cl,%%eax"); break;
    default: o(c, "%s\t%%ecx,%%eax", i32_name(op)); break;
    }
}

/* The same with a constant on the right. */
static void i32_imm(struct cc *c, int op, struct type *t, i64 v) {
    switch(op) {
    case N_DIV: case N_MOD:
        o(c, "movl\t$%d,%%ecx", imm32(v));
        i32_tail(c, op, t);
        break;
    case N_SHL: o(c, "shll\t$%d,%%eax", (int)(v & 31)); break;
    case N_SHR: o(c, c1_is_unsigned(t) ? "shrl\t$%d,%%eax" : "sarl\t$%d,%%eax", (int)(v & 31)); break;
    case N_MUL: o(c, "imull\t$%d,%%eax,%%eax", imm32(v)); break;
    default: o(c, "%s\t$%d,%%eax", i32_name(op), imm32(v)); break;
    }
}

/* The left operand's two words on the stack, the right in %edx:%eax (a shift's count in %eax): the result in
   %edx:%eax and the stack as it was before the left operand. */
static void i64_tail(struct cc *c, int op, struct type *t) {
    int uns = c1_is_unsigned(t), l, mis, pad;

    switch(op) {
    case N_ADD:
        o(c, "addl\t(%%esp),%%eax");
        o(c, "adcl\t4(%%esp),%%edx");
        o(c, "addl\t$8,%%esp");
        break;
    case N_SUB:
        o(c, "subl\t%%eax,(%%esp)");
        o(c, "sbbl\t%%edx,4(%%esp)");
        o(c, "popl\t%%eax");
        o(c, "popl\t%%edx");
        break;
    case N_AND: case N_OR: case N_XOR:
        o(c, "%s\t(%%esp),%%eax", i32_name(op));
        o(c, "%s\t4(%%esp),%%edx", i32_name(op));
        o(c, "addl\t$8,%%esp");
        break;
    case N_MUL:
        /* low * low in full, and the two cross products into the high word */
        o(c, "movl\t%%edx,%%ecx");
        o(c, "imull\t(%%esp),%%ecx");
        o(c, "movl\t4(%%esp),%%edx");
        o(c, "imull\t%%eax,%%edx");
        o(c, "addl\t%%edx,%%ecx");
        o(c, "mull\t(%%esp)");
        o(c, "addl\t%%ecx,%%edx");
        o(c, "addl\t$8,%%esp");
        break;
    case N_SHL: case N_SHR:
        l = c1_new_label(c);
        o(c, "movl\t%%eax,%%ecx");
        o(c, "popl\t%%eax");
        o(c, "popl\t%%edx");
        if(op == N_SHL) {
            o(c, "shldl\t%%cl,%%eax,%%edx");
            o(c, "shll\t%%cl,%%eax");
            o(c, "testb\t$32,%%cl");
            o(c, "je\t.L%d", l);
            o(c, "movl\t%%eax,%%edx");
            o(c, "xorl\t%%eax,%%eax");
        }
        else {
            o(c, "shrdl\t%%cl,%%edx,%%eax");
            o(c, uns ? "shrl\t%%cl,%%edx" : "sarl\t%%cl,%%edx");
            o(c, "testb\t$32,%%cl");
            o(c, "je\t.L%d", l);
            o(c, "movl\t%%edx,%%eax");
            o(c, uns ? "xorl\t%%edx,%%edx" : "sarl\t$31,%%edx");
        }
        label(c, l);
        break;
    case N_DIV: case N_MOD:
        /* the run-time library's function takes (left, right): swap them, push the left one below */
        o(c, "movl\t%%eax,%%ecx");
        o(c, "movl\t(%%esp),%%eax");
        o(c, "movl\t%%ecx,(%%esp)");
        o(c, "movl\t%%edx,%%ecx");
        o(c, "movl\t4(%%esp),%%edx");
        o(c, "movl\t%%ecx,4(%%esp)");
        o(c, "pushl\t%%edx");
        o(c, "pushl\t%%eax");
        mis = (c->depth + 8) % 16;
        pad = 0;
        if(mis) {
            /* not 16-aligned for the call: the four words again, below a gap */
            pad = 16 - mis;
            o(c, "subl\t$%d,%%esp", pad);
            o(c, "pushl\t%d(%%esp)", 12 + pad);
            o(c, "pushl\t%d(%%esp)", 12 + pad);
            o(c, "pushl\t%d(%%esp)", 12 + pad);
            o(c, "pushl\t%d(%%esp)", 12 + pad);
            pad += 16;
        }
        o(c, "call\t%s", op == N_DIV ? (uns ? "__udivdi3" : "__divdi3") : (uns ? "__umoddi3" : "__moddi3"));
        o(c, "addl\t$%d,%%esp", 16 + pad);
        break;
    default:
        /* a comparison: 0 or 1 in %eax */
        if(op == N_EQ || op == N_NE) {
            o(c, "xorl\t(%%esp),%%eax");
            o(c, "xorl\t4(%%esp),%%edx");
            o(c, "orl\t%%edx,%%eax");
            o(c, "set%s\t%%al", op == N_EQ ? "e" : "ne");
        }
        else if(op == N_LT || op == N_GE) {
            o(c, "movl\t(%%esp),%%ecx");
            o(c, "subl\t%%eax,%%ecx");
            o(c, "movl\t4(%%esp),%%ecx");
            o(c, "sbbl\t%%edx,%%ecx");
            o(c, "set%s\t%%al", op == N_LT ? (uns ? "b" : "l") : (uns ? "ae" : "ge"));
        }
        else {
            o(c, "subl\t(%%esp),%%eax");
            o(c, "sbbl\t4(%%esp),%%edx");
            o(c, "set%s\t%%al", op == N_GT ? (uns ? "b" : "l") : (uns ? "ae" : "ge"));
        }
        o(c, "movzbl\t%%al,%%eax");
        o(c, "addl\t$8,%%esp");
        break;
    }
    c->depth -= 8;
}

/* Both operands on the x87's stack; left_top says the left one is %st(0), else the right one is. */
static void fp_tail(struct cc *c, int op, int left_top) {
    switch(op) {
    case N_ADD: o(c, "faddp\t%%st,%%st(1)"); break;
    case N_MUL: o(c, "fmulp\t%%st,%%st(1)"); break;
    case N_SUB:
        o(c, left_top ? "fsub\t%%st(1),%%st" : "fsubr\t%%st(1),%%st");
        o(c, "fstp\t%%st(1)");
        break;
    default:
        o(c, left_top ? "fdiv\t%%st(1),%%st" : "fdivr\t%%st(1),%%st");
        o(c, "fstp\t%%st(1)");
        break;
    }
}

/* A floating comparison's flags: afterwards "above" means the comparison holds for < <= > >=, and for == and
   != ZF says equal, with PF set when either was not a number. Both operands are popped. */
static void fp_compare(struct cc *c, int op, int left_top) {
    /* fucompp compares %st(0) with %st(1): for < and <= the right operand must be on top */
    if((op == N_LT || op == N_LE) ? left_top : (op == N_GT || op == N_GE) ? !left_top : 0) o(c, "fxch\t%%st(1)");
    o(c, "fucompp");
    o(c, "fnstsw\t%%ax");
    o(c, "sahf");
}

/* The two operands of a floating operation onto the x87's stack; returns whether the left one is on top. */
static int fp_operands(struct cc *c, struct node *a, struct node *b) {
    gen_expr(c, a);
    if(b->fpneed < 8) {
        gen_expr(c, b);
        return 0;
    }
    /* the right one needs every register (a call): the left one waits in memory */
    o(c, "subl\t$12,%%esp");
    o(c, "fstpt\t(%%esp)");
    c->depth += 12;
    gen_expr(c, b);
    o(c, "fldt\t(%%esp)");
    o(c, "addl\t$12,%%esp");
    c->depth -= 12;
    return 1;
}

/* 1 and *a when n is a 32-bit object that a plain movl reads: a variable or a member of one. */
static int plain_object(struct cc *c, struct node *n, struct ea *a) {
    if((n->op != N_VAR && n->op != N_MEMBER) || field_of(n) || cls(n->ty) != C_I32 || c1_size(n->ty) != 4) return 0;
    return direct_ea(c, n, a);
}

/* The left operand is in %eax: the right one into %ecx, by the shortest way. */
static void right_into_ecx(struct cc *c, struct node *b) {
    struct ea a;

    if(plain_object(c, b, &a)) {
        oe(c, "movl\t", &a, 0, ",%ecx");
        return;
    }
    push_eax(c);
    gen_expr(c, b);
    o(c, "movl\t%%eax,%%ecx");
    o(c, "popl\t%%eax");
    c->depth -= 4;
}

static void gen_binary(struct cc *c, struct node *n) {
    struct type *t = n->a->ty;                  /* the operands' type: a comparison's result is int */
    int k = cls(t), left_top;

    if(k == C_FP) {
        left_top = fp_operands(c, n->a, n->b);
        if(n->op < N_EQ) {
            fp_tail(c, n->op, left_top);
            return;
        }
        fp_compare(c, n->op, left_top);
        if(n->op == N_EQ) {
            o(c, "sete\t%%al");
            o(c, "setnp\t%%cl");
            o(c, "andb\t%%cl,%%al");
        }
        else if(n->op == N_NE) {
            o(c, "setne\t%%al");
            o(c, "setp\t%%cl");
            o(c, "orb\t%%cl,%%al");
        }
        else o(c, (n->op == N_LT || n->op == N_GT) ? "seta\t%%al" : "setae\t%%al");
        o(c, "movzbl\t%%al,%%eax");
        return;
    }
    if(k == C_I64) {
        gen_expr(c, n->a);
        push_edx_eax(c);
        gen_expr(c, n->b);
        i64_tail(c, n->op, t);
        return;
    }
    gen_expr(c, n->a);
    if(n->b->op == N_ICON) {
        if(n->op >= N_EQ) {
            o(c, "cmpl\t$%d,%%eax", imm32(n->b->i));
            o(c, "set%s\t%%al", setcc(n->op, c1_is_unsigned(t)));
            o(c, "movzbl\t%%al,%%eax");
        }
        else i32_imm(c, n->op, t, n->b->i);
        return;
    }
    right_into_ecx(c, n->b);
    if(n->op >= N_EQ) {
        o(c, "cmpl\t%%ecx,%%eax");
        o(c, "set%s\t%%al", setcc(n->op, c1_is_unsigned(t)));
        o(c, "movzbl\t%%al,%%eax");
    }
    else i32_tail(c, n->op, t);
}

/* --- assignments -------------------------------------------------------------------------- */

/* Where n's address is, with as little code as it takes: in *a at once, or worked out and pushed
   (returns 0: the caller pops it into %ecx when the value is ready). */
static int lvalue_ea(struct cc *c, struct node *n, struct ea *a) {
    if(direct_ea(c, n, a)) return 1;
    gen_addr(c, n);
    push_eax(c);
    return 0;
}

static void pop_ecx(struct cc *c, struct ea *a) {
    o(c, "popl\t%%ecx");
    c->depth -= 4;
    reg_ea(a, "%ecx");
}

static void gen_assign(struct cc *c, struct node *n, int want) {
    struct type *t = n->ty;
    struct member *bf = field_of(n->a);
    struct ea a;
    int direct;

    if(cls(t) == C_AGG) {
        if(direct_ea(c, n->a, &a)) {
            gen_expr(c, n->b);
            if(a.reg) oe(c, "leal\t", &a, 0, ",%ecx");
            else oe(c, "movl\t$", &a, 0, ",%ecx");
        }
        else {
            gen_addr(c, n->a);
            push_eax(c);
            gen_expr(c, n->b);
            o(c, "popl\t%%ecx");
            c->depth -= 4;
        }
        copy(c, c1_size(t));
        return;
    }
    direct = lvalue_ea(c, n->a, &a);
    gen_expr(c, n->b);
    if(!direct) pop_ecx(c, &a);
    if(bf) store_field(c, bf, &a);
    else {
        store(c, t, &a);
        if(want && cls(t) == C_FP) load(c, t, &a);     /* the value an assignment has is what was stored */
    }
}

static void gen_assignop(struct cc *c, struct node *n, int want) {
    struct type *t = n->ty, *ot = n->ty2;
    struct member *bf = field_of(n->a);
    struct ea a, at;
    int direct = direct_ea(c, n->a, &a), k = cls(ot);

    if(!direct) {
        gen_addr(c, n->a);
        push_eax(c);
        reg_ea(&at, "%eax");
    }
    else at = a;
    if(bf) load_field(c, bf, &at);
    else load(c, t, &at);
    cast_code(c, t, ot);
    if(k == C_FP) {
        o(c, "subl\t$12,%%esp");
        o(c, "fstpt\t(%%esp)");
        c->depth += 12;
        gen_expr(c, n->b);
        o(c, "fldt\t(%%esp)");
        o(c, "addl\t$12,%%esp");
        c->depth -= 12;
        fp_tail(c, n->sub, 1);
    }
    else if(k == C_I64) {
        push_edx_eax(c);
        gen_expr(c, n->b);
        i64_tail(c, n->sub, ot);
    }
    else if(n->b->op == N_ICON) i32_imm(c, n->sub, ot, n->b->i);
    else {
        right_into_ecx(c, n->b);
        i32_tail(c, n->sub, ot);
    }
    cast_code(c, ot, t);
    if(!direct) pop_ecx(c, &a);
    if(bf) store_field(c, bf, &a);
    else {
        store(c, t, &a);
        if(want && cls(t) == C_FP) load(c, t, &a);
    }
}

/* x++ and x--: the old value is the result. */
static void gen_postinc(struct cc *c, struct node *n, int want) {
    struct type *t = n->ty;
    struct member *bf = field_of(n->a);
    struct ea a;
    int add = n->sub == N_ADD;

    if(!direct_ea(c, n->a, &a)) {
        gen_addr(c, n->a);
        o(c, "movl\t%%eax,%%ecx");
        reg_ea(&a, "%ecx");
    }
    if(bf) load_field(c, bf, &a);
    else load(c, t, &a);
    switch(cls(t)) {
    case C_FP:
        if(want) o(c, "fld\t%%st(0)");
        o(c, "fld1");
        if(!add) o(c, "fchs");
        o(c, "faddp\t%%st,%%st(1)");
        store(c, t, &a);
        break;
    case C_I64:
        if(want) {
            o(c, "pushl\t%%edx");
            o(c, "pushl\t%%eax");
        }
        o(c, add ? "addl\t$1,%%eax" : "subl\t$1,%%eax");
        o(c, add ? "adcl\t$0,%%edx" : "sbbl\t$0,%%edx");
        store(c, t, &a);
        if(want) {
            o(c, "popl\t%%eax");
            o(c, "popl\t%%edx");
        }
        break;
    default:
        if(want) o(c, "pushl\t%%eax");
        o(c, add ? "addl\t$%d,%%eax" : "subl\t$%d,%%eax", (int)n->i);
        if(t->kind == TY_BOOL) cast_code(c, c->basic[TY_INT], t);
        if(bf) store_field(c, bf, &a);
        else store(c, t, &a);
        if(want) o(c, "popl\t%%eax");
        break;
    }
}

/* --- calls -------------------------------------------------------------------------------- */

static int arg_size(struct type *t) {
    return (c1_size(t) + 3) & ~3;
}

static void gen_call(struct cc *c, struct node *n) {
    struct node *a;
    struct ea ea;
    int total = 0, pad, sret = cls(n->ty) == C_AGG, size;

    for(a = n->b; a; a = a->next) total += arg_size(a->ty);
    if(sret) total += 4;
    pad = (16 - (c->depth + total) % 16) % 16;
    if(pad) o(c, "subl\t$%d,%%esp", pad);
    c->depth += pad;
    for(a = n->b; a; a = a->next) {             /* the list is in the order they are pushed: the last first */
        size = arg_size(a->ty);
        if(a->op == N_ICON && cls(a->ty) == C_I32) {
            o(c, "pushl\t$%d", imm32(a->i));
            c->depth += size;
            continue;
        }
        if(plain_object(c, a, &ea)) {
            oe(c, "pushl\t", &ea, 0, "");
            c->depth += size;
            continue;
        }
        gen_expr(c, a);
        switch(cls(a->ty)) {
        case C_I32: o(c, "pushl\t%%eax"); break;
        case C_I64:
            o(c, "pushl\t%%edx");
            o(c, "pushl\t%%eax");
            break;
        case C_FP:
            o(c, "subl\t$%d,%%esp", size);
            o(c, a->ty->kind == TY_FLOAT ? "fstps\t(%%esp)" : a->ty->kind == TY_DOUBLE ? "fstpl\t(%%esp)" : "fstpt\t(%%esp)");
            break;
        default:
            if(size) {
                o(c, "subl\t$%d,%%esp", size);
                o(c, "movl\t%%esp,%%ecx");
                copy(c, c1_size(a->ty));
            }
            break;
        }
        c->depth += size;
    }
    if(sret) {
        o(c, "leal\t%d(%%ebp),%%eax", (int)n->i);
        push_eax(c);
    }
    if(n->a->op == N_VAR && n->a->sym->kind == SK_FUNC) o(c, "call\t%s", n->a->sym->label);
    else {
        gen_expr(c, n->a);
        o(c, "call\t*%%eax");
    }
    if(total + pad - (sret ? 4 : 0)) o(c, "addl\t$%d,%%esp", total + pad - (sret ? 4 : 0));   /* the callee took the result's address off */
    c->depth -= total + pad;
    if(sret) o(c, "leal\t%d(%%ebp),%%eax", (int)n->i);
    /* a result narrower than int is only as wide as its type: GCC's functions leave the rest of %eax as it fell */
    switch(n->ty->kind) {
    case TY_CHAR: case TY_SCHAR: o(c, "movsbl\t%%al,%%eax"); break;
    case TY_BOOL: case TY_UCHAR: o(c, "movzbl\t%%al,%%eax"); break;
    case TY_SHORT: o(c, "movswl\t%%ax,%%eax"); break;
    case TY_USHORT: o(c, "movzwl\t%%ax,%%eax"); break;
    default: break;
    }
}

/* --- expressions -------------------------------------------------------------------------- */

static void gen_addr(struct cc *c, struct node *n) {
    struct ea a;

    if(c->stop) return;
    if(direct_ea(c, n, &a)) {
        if(a.reg) oe(c, "leal\t", &a, 0, ",%eax");
        else oe(c, "movl\t$", &a, 0, ",%eax");
        return;
    }
    switch(n->op) {
    case N_DEREF:
        gen_expr(c, n->a);
        break;
    case N_MEMBER:
        gen_addr(c, n->a);
        if(n->i) o(c, "addl\t$%d,%%eax", (int)n->i);
        break;
    case N_COMPOUND:
        object_init(c, n->sym, n->init);
        o(c, "leal\t%d(%%ebp),%%eax", n->sym->offset);
        break;
    default:
        gen_expr(c, n);                         /* a structure that is a value: its address is what there is */
        break;
    }
}

static void gen_value_of_branch(struct cc *c, struct node *n) {
    int ltrue = c1_new_label(c), lend = c1_new_label(c);

    gen_branch(c, n, ltrue, 1);
    o(c, "movl\t$0,%%eax");
    o(c, "jmp\t.L%d", lend);
    label(c, ltrue);
    o(c, "movl\t$1,%%eax");
    label(c, lend);
}

static void gen_expr(struct cc *c, struct node *n) {
    struct member *bf;
    struct type *t;
    struct ea a;
    int l1, l2, k;

    if(c->stop) return;
    switch(n->op) {
    case N_ICON:
        o(c, "movl\t$%d,%%eax", imm32(n->i));
        if(cls(n->ty) == C_I64) o(c, "movl\t$%d,%%edx", imm32((i64)((u64)n->i >> 32)));
        break;
    case N_FCON:
        if(n->f->kind == FP_ZERO && !n->f->neg) o(c, "fldz");
        else if(n->f->kind == FP_NUM && !n->f->neg && n->f->exp == 0 && n->f->man == ((u64)1 << 63)) o(c, "fld1");
        else {
            a.label = NULL;
            a.reg = NULL;
            a.disp = 0;
            a.lab = fp_const(c, n->f, &t);
            load(c, t, &a);
        }
        break;
    case N_VAR: case N_DEREF: case N_MEMBER: case N_COMPOUND: case N_STR:
        k = cls(n->ty);
        if(k == C_AGG) {
            gen_addr(c, n);
            break;
        }
        bf = field_of(n);
        if(!direct_ea(c, n, &a)) {
            gen_addr(c, n);
            reg_ea(&a, "%eax");
        }
        if(bf) load_field(c, bf, &a);
        else load(c, n->ty, &a);
        break;
    case N_ADDR:
        gen_addr(c, n->a);
        break;
    case N_CAST:
        if(n->ty->kind == TY_VOID) gen_discard(c, n->a);
        else {
            gen_expr(c, n->a);
            cast_code(c, n->a->ty, n->ty);
            /* a cast that was written rounds to its type; cast_code() has done it where the type narrows */
            if(n->explicit_cast && c1_is_fp(n->ty) && c1_is_fp(n->a->ty) && c1_prec(n->ty) >= c1_prec(n->a->ty)
               && !is_rounded(n->a, n->ty))
                fp_round(c, n->ty);
        }
        break;
    case N_NEG:
        gen_expr(c, n->a);
        k = cls(n->ty);
        if(k == C_FP) o(c, "fchs");
        else if(k == C_I64) {
            o(c, "negl\t%%eax");
            o(c, "adcl\t$0,%%edx");
            o(c, "negl\t%%edx");
        }
        else o(c, "negl\t%%eax");
        break;
    case N_COM:
        gen_expr(c, n->a);
        o(c, "notl\t%%eax");
        if(cls(n->ty) == C_I64) o(c, "notl\t%%edx");
        break;
    case N_LNOT:
        if(cls(n->a->ty) == C_I32) {
            gen_expr(c, n->a);
            o(c, "testl\t%%eax,%%eax");
            o(c, "sete\t%%al");
            o(c, "movzbl\t%%al,%%eax");
        }
        else gen_value_of_branch(c, n);
        break;
    case N_LAND: case N_LOR:
        gen_value_of_branch(c, n);
        break;
    case N_ADD: case N_SUB: case N_MUL: case N_DIV: case N_MOD: case N_AND: case N_OR: case N_XOR: case N_SHL:
    case N_SHR: case N_EQ: case N_NE: case N_LT: case N_LE: case N_GT: case N_GE:
        if((n->op == N_SHL || n->op == N_SHR) && cls(n->ty) == C_I64) {
            gen_expr(c, n->a);
            push_edx_eax(c);
            gen_expr(c, n->b);
            i64_tail(c, n->op, n->ty);
        }
        else gen_binary(c, n);
        break;
    case N_ASSIGN:
        gen_assign(c, n, 1);
        break;
    case N_ASSIGNOP:
        gen_assignop(c, n, 1);
        break;
    case N_POSTINC:
        gen_postinc(c, n, 1);
        break;
    case N_COMMA:
        gen_discard(c, n->a);
        gen_expr(c, n->b);
        break;
    case N_COND:
        l1 = c1_new_label(c);
        l2 = c1_new_label(c);
        gen_branch(c, n->c, l1, 0);
        if(n->ty->kind == TY_VOID) gen_discard(c, n->a);
        else gen_expr(c, n->a);
        o(c, "jmp\t.L%d", l2);
        label(c, l1);
        if(n->ty->kind == TY_VOID) gen_discard(c, n->b);
        else gen_expr(c, n->b);
        label(c, l2);
        break;
    case N_CALL:
        gen_call(c, n);
        break;
    case N_VASTART:
        if(direct_ea(c, n->a, &a)) {
            o(c, "leal\t%d(%%ebp),%%eax", c->va_offset);
            oe(c, "movl\t%eax,", &a, 0, "");
        }
        else {
            gen_addr(c, n->a);
            o(c, "movl\t%%eax,%%ecx");
            o(c, "leal\t%d(%%ebp),%%eax", c->va_offset);
            o(c, "movl\t%%eax,(%%ecx)");
        }
        break;
    case N_FPCLASS:
        gen_expr(c, n->a);
        if(n->sub == FPC_ISNAN) {
            o(c, "fucomp\t%%st(0)");            /* only what is not a number differs from itself */
            o(c, "fnstsw\t%%ax");
            o(c, "sahf");
            o(c, "setp\t%%al");
        }
        else {
            a.label = NULL;
            a.reg = NULL;
            a.disp = 0;
            a.lab = float_bits_label(c, &c->lab_inf, 0x7f800000u);
            o(c, "fabs");
            oe(c, "flds\t", &a, 0, "");
            o(c, "fucompp");
            o(c, "fnstsw\t%%ax");
            o(c, "sahf");
            if(n->sub == FPC_ISINF) {
                o(c, "sete\t%%al");
                o(c, "setnp\t%%cl");
                o(c, "andb\t%%cl,%%al");
            }
            else o(c, "seta\t%%al");            /* infinity above it: finite */
        }
        o(c, "movzbl\t%%al,%%eax");
        break;
    default:
        break;
    }
}

/* n for what it does, not for its value. */
static void gen_discard(struct cc *c, struct node *n) {
    if(c->stop) return;
    switch(n->op) {
    case N_CAST:
        if(n->ty->kind == TY_VOID) {
            gen_discard(c, n->a);
            return;
        }
        break;
    case N_ASSIGN:
        gen_assign(c, n, 0);
        return;
    case N_ASSIGNOP:
        gen_assignop(c, n, 0);
        return;
    case N_POSTINC:
        gen_postinc(c, n, 0);                   /* nobody wants the old value */
        return;
    case N_COMMA:
        gen_discard(c, n->a);
        gen_discard(c, n->b);
        return;
    case N_ICON: case N_FCON: case N_STR:
        return;
    case N_VAR:
        if(!(n->ty->qual & Q_VOLATILE)) return;
        break;                                  /* reading it is what the statement is for */
    default:
        break;
    }
    gen_expr(c, n);
    if(cls(n->ty) == C_FP) o(c, "fstp\t%%st(0)");
}

/* Jumps to .L<label> when n's truth is sense, and falls through otherwise. */
static void gen_branch(struct cc *c, struct node *n, int lab, int sense) {
    struct type *t;
    int skip, op, k;

    if(c->stop) return;
    switch(n->op) {
    case N_ICON:
        if((n->i != 0) == sense) o(c, "jmp\t.L%d", lab);
        return;
    case N_LNOT:
        gen_branch(c, n->a, lab, !sense);
        return;
    case N_LAND: case N_LOR:
        if((n->op == N_LAND) == sense) {
            /* both must agree for the jump: the first alone can only rule it out */
            skip = c1_new_label(c);
            gen_branch(c, n->a, skip, !sense);
            gen_branch(c, n->b, lab, sense);
            label(c, skip);
        }
        else {
            gen_branch(c, n->a, lab, sense);
            gen_branch(c, n->b, lab, sense);
        }
        return;
    case N_EQ: case N_NE: case N_LT: case N_LE: case N_GT: case N_GE:
        t = n->a->ty;
        k = cls(t);
        if(k == C_I32) {
            gen_expr(c, n->a);
            if(n->b->op == N_ICON) o(c, "cmpl\t$%d,%%eax", imm32(n->b->i));
            else {
                right_into_ecx(c, n->b);
                o(c, "cmpl\t%%ecx,%%eax");
            }
            o(c, "j%s\t.L%d", setcc(sense ? n->op : negate(n->op), c1_is_unsigned(t)), lab);
            return;
        }
        if(k == C_FP) {
            fp_compare(c, n->op, fp_operands(c, n->a, n->b));
            op = n->op;
            if(op == N_EQ || op == N_NE) {
                if((op == N_EQ) == sense) {
                    /* equal, and both numbers */
                    skip = c1_new_label(c);
                    o(c, "jp\t.L%d", skip);
                    o(c, "je\t.L%d", lab);
                    label(c, skip);
                }
                else {
                    o(c, "jp\t.L%d", lab);
                    o(c, "jne\t.L%d", lab);
                }
            }
            else if(op == N_LT || op == N_GT) o(c, sense ? "ja\t.L%d" : "jbe\t.L%d", lab);
            else o(c, sense ? "jae\t.L%d" : "jb\t.L%d", lab);
            return;
        }
        break;
    default:
        break;
    }
    gen_expr(c, n);
    k = cls(n->ty);
    if(k == C_FP) {
        fp_test_zero(c);
        if(sense) {
            o(c, "jp\t.L%d", lab);
            o(c, "jne\t.L%d", lab);
        }
        else {
            skip = c1_new_label(c);
            o(c, "jp\t.L%d", skip);
            o(c, "je\t.L%d", lab);
            label(c, skip);
        }
        return;
    }
    if(k == C_I64) o(c, "orl\t%%edx,%%eax");
    else o(c, "testl\t%%eax,%%eax");
    o(c, sense ? "jne\t.L%d" : "je\t.L%d", lab);
}

/* --- statements --------------------------------------------------------------------------- */

static void init_piece(struct cc *c, struct sym *s, struct init *i) {
    struct ea a;
    int size;

    a.label = NULL;
    a.lab = 0;
    a.reg = "%ebp";
    a.disp = s->offset + i->off;
    if(!i->e) {                                 /* a later initialiser takes this subobject over: zeroes first */
        if(c1_size(i->ty) > 0) zero_fill(c, &a, c1_size(i->ty));
        return;
    }
    if(i->e->op == N_STR && i->ty->kind == TY_ARRAY) {
        size = c1_size(i->ty);
        if(i->e->s->len < size) size = i->e->s->len;
        if(!size) return;
        o(c, "movl\t$.LC%d,%%eax", c1_string_label(c, i->e->s));
        oe(c, "leal\t", &a, 0, ",%ecx");
        copy(c, size);
        return;
    }
    gen_expr(c, i->e);
    if(cls(i->ty) == C_AGG) {
        oe(c, "leal\t", &a, 0, ",%ecx");
        copy(c, c1_size(i->ty));
    }
    else if(i->bf) store_field(c, i->bf, &a);
    else store(c, i->ty, &a);
}

/* An object in the frame gets its initialiser: zeroes first unless one piece is the whole of it. */
static void object_init(struct cc *c, struct sym *s, struct init *init) {
    struct ea a;
    int size = c1_size(s->ty), whole;

    whole = init && !init->next && init->e && !init->off && !init->bf && c1_size(init->ty) == size
            && !(init->e->op == N_STR && init->e->s->len < size);
    if(!whole && size > 0) {
        a.label = NULL;
        a.lab = 0;
        a.reg = "%ebp";
        a.disp = s->offset;
        zero_fill(c, &a, size);
    }
    for(; init; init = init->next) init_piece(c, s, init);
}

static void gen_switch(struct cc *c, struct stmt *s) {
    struct swcase *k;
    int brk = c1_new_label(c), outer = c->brk_label, dflt = s->has_default ? s->lab : brk, n = s->ncases, lab, skip;
    i64 min = 0, max = 0, v;

    gen_expr(c, s->e);
    if(n) {
        min = s->cases->val;
        for(k = s->cases; k->next; k = k->next) continue;
        max = k->val;
    }
    if(cls(s->e->ty) == C_I64) {
        for(k = s->cases; k; k = k->next) {
            skip = c1_new_label(c);
            o(c, "cmpl\t$%d,%%eax", imm32(k->val));
            o(c, "jne\t.L%d", skip);
            o(c, "cmpl\t$%d,%%edx", imm32((i64)((u64)k->val >> 32)));
            o(c, "je\t.L%d", k->lab);
            label(c, skip);
        }
    }
    else if(n >= 5 && max - min < (i64)3 * n) {
        /* dense: a table of the labels, the default's in its holes */
        lab = c1_new_label(c);
        if(min) o(c, "subl\t$%d,%%eax", imm32(min));
        o(c, "cmpl\t$%d,%%eax", imm32(max - min));
        o(c, "ja\t.L%d", dflt);
        o(c, "jmp\t*.LC%d(,%%eax,4)", lab);
        tc_buf_printf(&c->ro, "\t.section\t.rodata\n\t.balign\t4\n.LC%d:\n", lab);
        for(k = s->cases, v = min; k; k = k->next, v++) {
            for(; v < k->val; v++) tc_buf_printf(&c->ro, "\t.long\t.L%d\n", dflt);
            tc_buf_printf(&c->ro, "\t.long\t.L%d\n", k->lab);
        }
    }
    else {
        for(k = s->cases; k; k = k->next) {
            o(c, "cmpl\t$%d,%%eax", imm32(k->val));
            o(c, "je\t.L%d", k->lab);
        }
    }
    o(c, "jmp\t.L%d", dflt);
    c->brk_label = brk;
    gen_stmt(c, s->body);
    c->brk_label = outer;
    label(c, brk);
}

static void gen_return(struct cc *c, struct stmt *s) {
    struct type *ret = c->fn->ty->base;

    if(s->e) {
        if(ret->kind == TY_VOID) gen_discard(c, s->e);
        else {
            gen_expr(c, s->e);
            if(cls(ret) == C_FP && !is_rounded(s->e, ret)) fp_round(c, ret);     /* a result has its type's precision */
            if(cls(ret) == C_AGG) {
                o(c, "movl\t8(%%ebp),%%ecx");   /* where the caller wants the result */
                copy(c, c1_size(ret));
            }
        }
    }
    if(s != c->last_stmt) o(c, "jmp\t.L%d", c->ret_label);       /* the function's last statement is already there */
}

static void gen_stmt(struct cc *c, struct stmt *s) {
    struct stmt *p;
    int top, cont, brk, lend, lelse, outer_brk, outer_cont;

    if(c->stop || !s) return;
    switch(s->kind) {
    case S_EXPR:
        gen_discard(c, s->e);
        break;
    case S_BLOCK:
        for(p = s->body; p; p = p->next) gen_stmt(c, p);
        break;
    case S_IF:
        lend = c1_new_label(c);
        for(p = s; p && p->kind == S_IF; p = p->els) {
            lelse = c1_new_label(c);
            gen_branch(c, p->e, lelse, 0);
            gen_stmt(c, p->body);
            if(p->els) o(c, "jmp\t.L%d", lend);
            label(c, lelse);
        }
        if(p) gen_stmt(c, p);
        label(c, lend);
        break;
    case S_WHILE: case S_DO: case S_FOR:
        top = c1_new_label(c);
        cont = c1_new_label(c);
        brk = c1_new_label(c);
        outer_brk = c->brk_label;
        outer_cont = c->cont_label;
        c->brk_label = brk;
        c->cont_label = cont;
        if(s->kind == S_FOR)
            for(p = s->first; p; p = p->next) gen_stmt(c, p);
        label(c, top);
        if(s->kind != S_DO && s->e) gen_branch(c, s->e, brk, 0);
        gen_stmt(c, s->body);
        label(c, cont);
        if(s->kind == S_DO) gen_branch(c, s->e, top, 1);
        else {
            if(s->e2) gen_discard(c, s->e2);
            o(c, "jmp\t.L%d", top);
        }
        label(c, brk);
        c->brk_label = outer_brk;
        c->cont_label = outer_cont;
        break;
    case S_SWITCH:
        gen_switch(c, s);
        break;
    case S_CASE: case S_DEFAULT:
        label(c, s->lab);
        break;
    case S_BREAK:
        o(c, "jmp\t.L%d", c->brk_label);
        break;
    case S_CONTINUE:
        o(c, "jmp\t.L%d", c->cont_label);
        break;
    case S_GOTO:
        o(c, "jmp\t.L%d", s->label->lab);
        break;
    case S_LABEL:
        label(c, s->label->lab);
        break;
    case S_RETURN:
        gen_return(c, s);
        break;
    case S_INIT:
        object_init(c, s->sym, s->init);
        break;
    default:
        break;
    }
}

void c1_gen_function(struct cc *c, struct sym *fn, struct stmt *body) {
    struct type *ft = fn->ty;
    int frame = ((c->frame_max + 15) & ~15) + 8, i, off, end = c1_new_label(c);
    /* %esp is 8 past a multiple of 16 once %ebp is saved: this many more make it one again */

    tc_buf_puts(c->out, "\t.text\n");
    if(fn->linkage == LINK_EXTERNAL && !fn->inline_only) tc_buf_printf(c->out, "\t.globl\t%s\n", fn->label);
    else if(fn->linkage == LINK_EXTERNAL) fn->local_def = 1;    /* inline and not extern: this file's own copy */
    tc_buf_printf(c->out, "\t.type\t%s,@function\n%s:\n", fn->label, fn->label);
    o(c, "pushl\t%%ebp");
    o(c, "movl\t%%esp,%%ebp");
    o(c, "subl\t$%d,%%esp", frame);
    off = c1_is_agg(ft->base) ? 12 : 8;
    for(i = 0; i < ft->nparams; i++) {
        struct type *pt = ft->params[i].ty;
        int size = c1_size(pt);

        if(ft->oldstyle && pt->kind == TY_FLOAT) {
            /* an old-style definition's float came as a double: make it the float the body reads */
            o(c, "fldl\t%d(%%ebp)", off);
            o(c, "fstps\t%d(%%ebp)", off);
            size = 8;
        }
        off += (size + 3) & ~3;
    }
    c->depth = 0;
    c->ret_label = c1_new_label(c);
    c->brk_label = c->cont_label = 0;
    c->last_stmt = NULL;
    if(body && body->kind == S_BLOCK)
        for(c->last_stmt = body->body; c->last_stmt && c->last_stmt->next; c->last_stmt = c->last_stmt->next) continue;
    gen_stmt(c, body);
    if(fn->id->len == 4 && !memcmp(fn->id->name, "main", 4) && !(c->last_stmt && c->last_stmt->kind == S_RETURN))
        o(c, "movl\t$0,%%eax");                 /* main's end returns 0 */
    label(c, c->ret_label);
    if(c1_is_agg(ft->base)) o(c, "movl\t8(%%ebp),%%eax");
    o(c, "leave");
    o(c, c1_is_agg(ft->base) ? "ret\t$4" : "ret");
    tc_buf_printf(c->out, ".L%d:\n\t.size\t%s,.L%d-%s\n", end, fn->label, end, fn->label);
    if(c->ro.len && !c->ro.failed) {
        tc_buf_put(c->out, c->ro.p, c->ro.len);
        c->ro.len = 0;
    }
}
