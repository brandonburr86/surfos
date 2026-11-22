/*
SurfOS C toolchain: the assembler
----------------------
File: insn.c    Date: 11/22/26
----------------------
An instruction: its operands, the row of the table they fit (optab.c), its bytes.

A mnemonic is tried as it stands, then without a last letter that may be a suffix (b w l, and
the x87's s t q), then without "ll": movsbl is movsb sized l, fildll is fild sized ll, while
bts and fabs are found whole and never cut. The operation's size is the suffix, or what the
registers among the operands say; with neither, an instruction whose row asks for a size is
refused rather than guessed (push, pop, call and jmp are 32 bits, as there is nothing else they
would be).

Memory is 32-bit addressing only: disp(base,index,scale). The displacement takes no byte when it
is the number 0 (but %ebp as a base needs one), one byte when it is a number that fits, four
otherwise: a symbol's address is not known until the linker, so it always gets four.

A jump or call to a label does not get its bytes here. jmp and the conditional jumps become an
insertion that the layout sizes (out.c); call gets four bytes and a fixup.
*/

#include <string.h>
#include "as.h"

/* --- registers ---------------------------------------------------------------------------- */

static const struct {
    const char *name;
    unsigned char kind, size, num;
} regs[] = {
    { "eax", O_REG, 4, 0 }, { "ecx", O_REG, 4, 1 }, { "edx", O_REG, 4, 2 }, { "ebx", O_REG, 4, 3 },
    { "esp", O_REG, 4, 4 }, { "ebp", O_REG, 4, 5 }, { "esi", O_REG, 4, 6 }, { "edi", O_REG, 4, 7 },
    { "ax", O_REG, 2, 0 }, { "cx", O_REG, 2, 1 }, { "dx", O_REG, 2, 2 }, { "bx", O_REG, 2, 3 },
    { "sp", O_REG, 2, 4 }, { "bp", O_REG, 2, 5 }, { "si", O_REG, 2, 6 }, { "di", O_REG, 2, 7 },
    { "al", O_REG, 1, 0 }, { "cl", O_REG, 1, 1 }, { "dl", O_REG, 1, 2 }, { "bl", O_REG, 1, 3 },
    { "ah", O_REG, 1, 4 }, { "ch", O_REG, 1, 5 }, { "dh", O_REG, 1, 6 }, { "bh", O_REG, 1, 7 },
    { "st", O_ST, 0, 0 },
    { "xmm0", O_XMM, 0, 0 }, { "xmm1", O_XMM, 0, 1 }, { "xmm2", O_XMM, 0, 2 }, { "xmm3", O_XMM, 0, 3 },
    { "xmm4", O_XMM, 0, 4 }, { "xmm5", O_XMM, 0, 5 }, { "xmm6", O_XMM, 0, 6 }, { "xmm7", O_XMM, 0, 7 }
};

static int lower(int c) {
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

/* The register after the '%' at *pp: its number in regs, or -1 said. */
static int reg(struct as *a, const char **pp) {
    const char *p = *pp + 1;
    char name[8];
    size_t n = 0, i;

    while((lower((unsigned char)*p) >= 'a' && lower((unsigned char)*p) <= 'z') || (*p >= '0' && *p <= '9')) {
        if(n < sizeof(name) - 1) name[n] = (char)lower((unsigned char)*p);
        n++;
        p++;
    }
    if(n && n < sizeof(name)) {
        name[n] = 0;
        for(i = 0; i < sizeof(regs) / sizeof(regs[0]); i++)
            if(!strcmp(regs[i].name, name)) { *pp = p; return (int)i; }
    }
    as_err(a, "`%%%.*s' is not a register this assembler has", (int)(n > 20 ? 20 : n), *pp + 1);
    return -1;
}

/* --- operands ----------------------------------------------------------------------------- */

/* a general 32-bit register in a memory operand */
static int addr_reg(struct as *a, const char **pp, int *num) {
    int r = reg(a, pp);

    if(r < 0) return -1;
    if(regs[r].kind != O_REG || regs[r].size != 4) {
        as_err(a, "an address is made of 32-bit registers, not `%%%s'", regs[r].name);
        return -1;
    }
    *num = regs[r].num;
    return 0;
}

static int operand(struct as *a, const char **pp, struct as_opnd *o) {
    const char *p = as_skip(*pp), *q;
    as_val scale;
    int r;

    memset(o, 0, sizeof(*o));
    o->base = o->index = -1;
    o->scale = 1;
    if(*p == '*') {
        o->star = 1;
        p = as_skip(p + 1);
    }
    if(*p == '$') {
        p++;
        if(as_expr(a, &p, &o->e)) return -1;
        o->kind = O_IMM;
        *pp = p;
        return 0;
    }
    if(*p == '%') {
        r = reg(a, &p);
        if(r < 0) return -1;
        o->kind = regs[r].kind;
        o->reg = regs[r].num;
        o->rsize = regs[r].size;
        if(o->kind == O_ST) {                           /* %st or %st(i) */
            o->bare_st = 1;
            q = as_skip(p);
            if(*q == '(') {
                q = as_skip(q + 1);
                if(*q < '0' || *q > '7' || *as_skip(q + 1) != ')') {
                    as_err(a, "the x87's registers are %%st(0) to %%st(7)");
                    return -1;
                }
                o->reg = *q - '0';
                o->bare_st = 0;
                p = as_skip(q + 1) + 1;
            }
        }
        *pp = p;
        return 0;
    }
    o->kind = O_MEM;
    q = *p == '(' ? as_skip(p + 1) : p;
    if(*p != '(' || (*q != '%' && *q != ',')) {         /* a displacement: (4+4)(%eax) has one, (%eax) none */
        if(as_expr(a, &p, &o->e)) return -1;
        o->has_disp = 1;
        p = as_skip(p);
    }
    if(*p == '(') {
        p = as_skip(p + 1);
        if(*p == '%') {
            q = p;
            r = reg(a, &q);
            if(r < 0) return -1;
            if(regs[r].kind == O_REG && regs[r].size == 2 && regs[r].num == 2 && !o->has_disp &&
               *as_skip(q) == ')') {                    /* (%dx): a port, for in and out */
                o->kind = O_REG;
                o->reg = 2;
                o->rsize = 2;
                *pp = as_skip(q) + 1;
                return 0;
            }
            if(addr_reg(a, &p, &o->base)) return -1;
            p = as_skip(p);
        }
        if(*p == ',') {
            p = as_skip(p + 1);
            if(*p == '%') {
                if(addr_reg(a, &p, &o->index)) return -1;
                if(o->index == 4) { as_err(a, "%%esp cannot be an index"); return -1; }
                p = as_skip(p);
            }
            if(*p == ',') {
                p = as_skip(p + 1);
                if(*p != ')') {
                    if(as_expr_abs(a, &p, &scale)) return -1;
                    if(scale != 1 && scale != 2 && scale != 4 && scale != 8) {
                        as_err(a, "a scale is 1, 2, 4 or 8");
                        return -1;
                    }
                    o->scale = (int)scale;
                    p = as_skip(p);
                }
            }
            if(o->index < 0 && o->scale != 1) { as_err(a, "a scale with no index register"); return -1; }
        }
        if(*p != ')') { as_err(a, "a `)' is missing in a memory operand"); return -1; }
        p++;
        if(o->base < 0 && o->index < 0 && !o->has_disp) { as_err(a, "an empty memory operand"); return -1; }
    }
    *pp = p;
    return 0;
}

/* --- an operand against a row's kind ------------------------------------------------------ */

static int is_num(const struct as_opnd *o) {
    return o->kind == O_IMM && !o->e.add && !o->e.sub;
}

/* a number that a byte, sign-extended to size bytes, holds */
static int fits_s8(as_val v, int size) {
    if(v >= -128 && v <= 127) return 1;
    if(size == 2) return v >= 0xff80 && v <= 0xffff;
    return v >= 0xffffff80ll && v <= 0xffffffffll;
}

static int fits(int k, const struct as_opnd *o, int size) {
    int isreg = o->kind == O_REG, ismem = o->kind == O_MEM;

    if(k == K_IND) return o->star && ((isreg && o->rsize == 4) || ismem);
    if(o->star) return 0;
    switch(k) {
    case K_R: return isreg && o->rsize == size;
    case K_RM: return (isreg && o->rsize == size) || ismem;
    case K_ACC: return isreg && o->rsize == size && o->reg == 0;
    case K_M: return ismem;
    case K_MOFFS: case K_REL: return ismem && o->base < 0 && o->index < 0;
    case K_I: case K_I8: case K_I16: return o->kind == O_IMM;
    case K_IS8: return is_num(o) && fits_s8(o->e.val, size);
    case K_ONE: return is_num(o) && o->e.val == 1;
    case K_THREE: return is_num(o) && o->e.val == 3;
    case K_CL: return isreg && o->rsize == 1 && o->reg == 1;
    case K_DX: return isreg && o->rsize == 2 && o->reg == 2;
    case K_AX: return isreg && o->rsize == 2 && o->reg == 0;
    case K_R8: return isreg && o->rsize == 1;
    case K_RM8: return (isreg && o->rsize == 1) || ismem;
    case K_R16: return isreg && o->rsize == 2;
    case K_RM16: return (isreg && o->rsize == 2) || ismem;
    case K_R32: return isreg && o->rsize == 4;
    case K_RM32: return (isreg && o->rsize == 4) || ismem;
    case K_ST0: return o->kind == O_ST && o->reg == 0;
    case K_STI: return o->kind == O_ST;
    case K_XMM: return o->kind == O_XMM;
    case K_XM: return o->kind == O_XMM || ismem;
    default: return 0;
    }
}

static int row_operands(const struct as_op *r) {
    return r->k[0] == K_NONE ? 0 : r->k[1] == K_NONE ? 1 : r->k[2] == K_NONE ? 2 : 3;
}

enum { W_NONE, W_NOSIZE, W_SIZES };     /* why no row fitted, when there is more to say than the forms */

/* The size row r would work at with these operands and this suffix: 1, 2, 4, or 0 when it has none; -1 when the
   row does not take them. */
static int row_size(const struct as_op *r, int suf, const struct as_opnd *o, int n, int *why) {
    int ints = r->sizes & (S_B | S_W | S_L), xs = r->sizes & (X_S | X_L | X_T | X_Q);
    int size = 0, rs = 0, i;

    if(!r->sizes) return suf ? -1 : 0;
    if(xs) {
        if(suf & xs) return 0;
        if(!suf) *why = W_NOSIZE;
        return -1;
    }
    for(i = 0; i < n; i++)
        if((r->k[i] == K_R || r->k[i] == K_RM || r->k[i] == K_ACC) && o[i].kind == O_REG && !o[i].star) {
            if(rs && rs != o[i].rsize) { *why = W_SIZES; return -1; }
            rs = o[i].rsize;
        }
    if(suf) {
        size = suf & S_B ? 1 : suf & S_W ? 2 : suf & S_L ? 4 : 0;
        if(!size) return -1;
        if(rs && rs != size) { *why = W_SIZES; return -1; }
    }
    else if(rs) size = rs;
    else if(r->flags & F_DEF32) size = 4;
    else if(ints == S_B) size = 1;
    else if(ints == S_W) size = 2;
    else if(ints == S_L) size = 4;
    else { *why = W_NOSIZE; return -1; }
    if(!(ints & (size == 1 ? S_B : size == 2 ? S_W : S_L))) return -1;
    return size;
}

/* --- the bytes ---------------------------------------------------------------------------- */

struct enc {
    unsigned char b[28];
    int len;
    struct {
        int at, size, pcrel;
        struct as_expr e;
    } fx[4];
    int nfx;
};

static void field(struct enc *x, const struct as_expr *e, int size, int pcrel) {
    x->fx[x->nfx].at = x->len;
    x->fx[x->nfx].size = size;
    x->fx[x->nfx].pcrel = pcrel;
    x->fx[x->nfx].e = *e;
    x->nfx++;
    memset(x->b + x->len, 0, (size_t)size);
    x->len += size;
}

/* A number of size bytes, or a field for the layout when it is no number yet. what names it in a message. */
static int value(struct as *a, struct enc *x, const struct as_expr *e, int size, const char *what) {
    char num[24];

    if(e->add || e->sub) {
        field(x, e, size, 0);
        return 0;
    }
    if(!as_fits(e->val, size)) {
        as_fmt(num, e->val);
        as_err(a, "the %s %s does not fit %d byte%s", what, num, size, size == 1 ? "" : "s");
        return -1;
    }
    as_le(x->b + x->len, e->val, size);
    x->len += size;
    return 0;
}

/* ModRM with regf in its reg field and m as its r/m: a register, or memory with its SIB and displacement */
static int modrm(struct as *a, struct enc *x, int regf, const struct as_opnd *m) {
    int num = !m->e.add && !m->e.sub, base = m->base, index = m->index, mod, ss;
    as_val d = m->e.val;

    if(m->kind != O_MEM) {
        x->b[x->len++] = (unsigned char)(0xC0 | (regf << 3) | m->reg);
        return 0;
    }
    if(num && !as_fits(d, 4)) {
        char buf[24];

        as_fmt(buf, d);
        as_err(a, "the displacement %s does not fit 32 bits", buf);
        return -1;
    }
    if(num && d > 2147483647) d -= 4294967296ll;        /* 0xfffffff0(%eax) is -16(%eax) */
    if(base < 0 && index < 0) {
        x->b[x->len++] = (unsigned char)((regf << 3) | 5);
        return value(a, x, &m->e, 4, "address");
    }
    if(num && d == 0 && base != 5 && base >= 0) mod = 0;
    else if(num && d >= -128 && d <= 127) mod = 1;
    else mod = 2;
    if(index < 0 && base != 4) x->b[x->len++] = (unsigned char)((mod << 6) | (regf << 3) | base);
    else {
        ss = m->scale == 8 ? 3 : m->scale == 4 ? 2 : m->scale == 2 ? 1 : 0;
        if(index < 0) index = 4;                        /* none */
        if(base < 0) {                                  /* no base: mod 0 with base 5, and four bytes */
            x->b[x->len++] = (unsigned char)((regf << 3) | 4);
            x->b[x->len++] = (unsigned char)((ss << 6) | (index << 3) | 5);
            return value(a, x, &m->e, 4, "displacement");
        }
        x->b[x->len++] = (unsigned char)((mod << 6) | (regf << 3) | 4);
        x->b[x->len++] = (unsigned char)((ss << 6) | (index << 3) | base);
    }
    if(mod == 1) x->b[x->len++] = (unsigned char)(d & 0xff);
    else if(mod == 2) return value(a, x, &m->e, 4, "displacement");
    return 0;
}

static int is_rm(int k) {
    return k == K_RM || k == K_M || k == K_RM8 || k == K_RM16 || k == K_RM32 || k == K_IND || k == K_XM;
}

static int is_reg(int k) {
    return k == K_R || k == K_R8 || k == K_R16 || k == K_R32 || k == K_XMM;
}

/* pre: the prefixes written before the mnemonic (rep, lock). The operand-size prefix goes before them, where
   GNU as puts it. */
static void encode(struct as *a, const struct as_op *r, int size, const struct as_opnd *o, int n,
                   const unsigned char *pre, int npre) {
    struct as_sec *s = a->sec[a->cur];
    struct enc x;
    struct as_ins *ins;
    unsigned long start;
    int rm = -1, rg = -1, plus = -1, i, last;

    if(s->type == SHT_NOBITS) {
        as_err(a, "section `%s' has no contents in the object: an instruction cannot go there", s->name);
        return;
    }
    if(r->flags & (F_JMP | F_JCC | F_CALL | F_SHORT)) {
        if(o[0].e.sub) { as_err(a, "a jump goes to a label or to a number, not to a difference"); return; }
        if(r->flags & (F_JMP | F_JCC)) {
            if(npre && as_put(a, pre, (unsigned long)npre)) return;
            ins = as_add_ins(a, s, INS_JMP);
            if(!ins) return;
            ins->cc = (signed char)((r->flags & F_JCC) ? (r->opc[0] & 15) : -1);
            ins->to = o[0].e;
            ins->size = 2;
            return;
        }
    }
    for(i = 0; i < n; i++) {
        if(rm < 0 && is_rm(r->k[i])) rm = i;
        else if(rg < 0 && is_reg(r->k[i])) rg = i;
        if(plus < 0 && (is_reg(r->k[i]) || r->k[i] == K_STI)) plus = i;
    }
    x.len = x.nfx = 0;
    if(size == 2) x.b[x.len++] = 0x66;
    for(i = 0; i < npre; i++) x.b[x.len++] = pre[i];
    for(i = 0; i < r->nopc; i++) x.b[x.len++] = r->opc[i];
    last = x.len - 1;
    if((r->flags & F_WBIT) && size != 1) x.b[last] |= 1;
    if(r->flags & F_PLUSR) x.b[last] = (unsigned char)(x.b[last] + o[plus].reg);
    if(r->digit != D_NONE) {
        if(r->flags & F_REGRM) rm = rg;
        if(modrm(a, &x, r->digit == D_R ? o[rg].reg : r->digit, &o[rm])) return;
    }
    for(i = 0; i < n; i++) {
        switch(r->k[i]) {
        case K_MOFFS:
            if(value(a, &x, &o[i].e, 4, "address")) return;
            break;
        case K_I:
            if(value(a, &x, &o[i].e, size, "immediate")) return;
            break;
        case K_I8:
            if(value(a, &x, &o[i].e, 1, "immediate")) return;
            break;
        case K_IS8:
            x.b[x.len++] = (unsigned char)(o[i].e.val & 0xff);
            break;
        case K_I16:
            if(value(a, &x, &o[i].e, 2, "immediate")) return;
            break;
        case K_REL:
            field(&x, &o[i].e, (r->flags & F_CALL) ? 4 : 1, 1);
            break;
        default:
            break;
        }
    }
    start = s->len;
    if(as_put(a, x.b, (unsigned long)x.len)) return;
    for(i = 0; i < x.nfx; i++)
        if(as_add_fix(a, start + (unsigned long)x.fx[i].at, x.fx[i].size, x.fx[i].pcrel,
                      x.fx[i].pcrel ? x.len - x.fx[i].at : 0, 0, &x.fx[i].e)) return;
}

/* --- finding the row ---------------------------------------------------------------------- */

static const char *kind_name(int k) {
    switch(k) {
    case K_R: return "reg";
    case K_RM: return "reg/mem";
    case K_ACC: return "%eax";
    case K_M: return "mem";
    case K_MOFFS: return "address";
    case K_I: return "$n";
    case K_I8: return "$byte";
    case K_IS8: return "$byte";
    case K_I16: return "$word";
    case K_ONE: return "$1";
    case K_THREE: return "$3";
    case K_CL: return "%cl";
    case K_DX: return "%dx";
    case K_AX: return "%ax";
    case K_R8: return "reg8";
    case K_RM8: return "reg8/mem";
    case K_R16: return "reg16";
    case K_RM16: return "reg16/mem";
    case K_R32: return "reg32";
    case K_RM32: return "reg32/mem";
    case K_ST0: return "%st";
    case K_STI: return "%st(i)";
    case K_REL: return "label";
    case K_IND: return "*reg/mem";
    case K_XMM: return "xmm";
    case K_XM: return "xmm/mem";
    default: return "";
    }
}

/* What the instruction whose rows start at first takes, for a message: "reg, reg/mem; $n, reg; ..." */
static void forms(char *buf, size_t cap, long first) {
    const struct as_op *r = &as_optab[first];
    char one[64], prev[64];
    size_t len = 0, n;
    long i;
    int k;

    buf[0] = prev[0] = 0;
    for(i = first; i < as_noptab && !strcmp(as_optab[i].name, r->name); i++) {
        one[0] = 0;
        for(k = 0; k < 3 && as_optab[i].k[k] != K_NONE; k++) {
            if(k) strcat(one, ", ");
            strcat(one, kind_name(as_optab[i].k[k]));
        }
        if(!k) strcpy(one, "nothing");
        if(as_optab[i].sizes & (X_S | X_L | X_T | X_Q)) {
            strcat(one, " (");
            if(as_optab[i].sizes & X_S) strcat(one, "s");
            if(as_optab[i].sizes & X_L) strcat(one, "l");
            if(as_optab[i].sizes & X_T) strcat(one, "t");
            if(as_optab[i].sizes & X_Q) strcat(one, "ll");
            strcat(one, ")");
        }
        if(!strcmp(one, prev)) continue;
        strcpy(prev, one);
        n = strlen(one);
        if(len + n + 8 > cap) { strcpy(buf + len, "; ..."); return; }
        if(len) { strcpy(buf + len, "; "); len += 2; }
        strcpy(buf + len, one);
        len += n;
    }
}

static int suffix_bits(int c) {
    switch(c) {
    case 'b': return S_B;
    case 'w': return S_W;
    case 'l': return S_L | X_L;
    case 's': return X_S;
    case 't': return X_T;
    case 'q': return X_Q;
    default: return 0;
    }
}

void as_insn(struct as *a, const char *name, size_t len, const char *rest) {
    struct as_opnd o[3];
    char m[16], list[280];
    unsigned char pre[4];
    int npre = 0;
    const struct as_op *r;
    size_t i, mlen;
    long first, shown;
    int n, c, suf, size, why;

    for(;;) {                                           /* a prefix, then what it is a prefix of */
        if(len >= sizeof(m)) {
            as_err(a, "`%.20s...' is not an instruction this assembler has", name);
            return;
        }
        for(i = 0; i < len; i++) m[i] = (char)lower((unsigned char)name[i]);
        m[len] = 0;
        first = as_hash_find(a, &a->hop, H_OP, m, len);
        if(first < 0 || !(as_optab[first].flags & F_PREFIX)) break;
        if(npre == (int)sizeof(pre)) { as_err(a, "more than %d prefixes", (int)sizeof(pre)); return; }
        pre[npre++] = as_optab[first].opc[0];
        rest = as_skip(rest);
        if(!*rest) {                                    /* a prefix alone: the instruction is on the next line */
            as_put(a, pre, (unsigned long)npre);
            return;
        }
        if(!as_isname0((unsigned char)*rest)) { as_err(a, "an instruction should follow `%s'", m); return; }
        name = rest;
        while(as_isname((unsigned char)*rest)) rest++;
        len = (size_t)(rest - name);
    }
    n = 0;
    if(!as_at_end(rest)) {
        for(;;) {
            if(n == 3) { as_err(a, "more than three operands"); return; }
            if(operand(a, &rest, &o[n])) return;
            n++;
            rest = as_skip(rest);
            if(!*rest) break;
            if(*rest != ',') {
                as_err(a, "this does not belong after an operand: `%.30s'", rest);
                return;
            }
            rest++;
        }
    }
    shown = -1;
    why = W_NONE;
    for(c = 0; c < 3; c++) {                            /* whole; less one letter; less "ll" */
        mlen = len;
        suf = 0;
        if(c == 1) {
            if(len < 2 || !(suf = suffix_bits(m[len - 1]))) continue;
            mlen = len - 1;
        }
        if(c == 2) {
            if(len < 3 || m[len - 1] != 'l' || m[len - 2] != 'l') continue;
            mlen = len - 2;
            suf = X_Q;
        }
        first = as_hash_find(a, &a->hop, H_OP, m, mlen);
        if(first < 0) continue;
        if(shown < 0) shown = first;
        for(r = &as_optab[first]; r < as_optab + as_noptab && !strcmp(r->name, as_optab[first].name); r++) {
            if(row_operands(r) != n) continue;
            size = row_size(r, suf, o, n, &why);
            if(size < 0) continue;
            for(i = 0; i < (size_t)n; i++)
                if(!fits(r->k[i], &o[i], size)) break;
            if(i < (size_t)n) continue;
            encode(a, r, size, o, n, pre, npre);
            return;
        }
    }
    if(shown < 0) { as_err(a, "`%s' is not an instruction this assembler has", m); return; }
    forms(list, sizeof(list), shown);
    if(why == W_NOSIZE)
        as_err(a, "`%s' needs a size suffix: no register among its operands says the size", m);
    else if(why == W_SIZES)
        as_err(a, "`%s': the registers' sizes do not agree with each other or with the suffix", m);
    else as_err(a, "`%s' does not take these operands; `%s' takes: %s", m, as_optab[shown].name, list);
}
