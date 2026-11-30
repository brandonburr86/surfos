/*
SurfOS C toolchain: cc1's expressions
----------------------
File: expr.c    Date: 11/22/26
----------------------
Reads an expression into a typed tree. Every conversion the language makes without being asked
is a node of the tree (N_CAST), so the generator never decides a type: an operation's operands
arrive in the operation's own type. Pointer arithmetic is scaled here; a[i] is *(a + i); p->m
is (*p).m; ++x is x += 1; va_arg is a dereference of the list moved on.

Constants are folded as the tree is built, in the target's arithmetic (integers wrap to their
type; floating values through fp.c), which is all that a constant expression needs: an array's
size, a case, an enumerator, a static initialiser.

fpneed says how many x87 registers a node's evaluation can have in use. A floating operation
keeps its left operand in a register while the right one is worked out, unless that would need
more than the eight there are (a call counts as all eight): then the generator parks the left
operand on the stack.
*/

#include "cc1.h"

static struct node *cast_expr(struct cc *c);
static struct node *cond_expr(struct cc *c);
static struct node *unary(struct cc *c);
static struct node *binop(struct cc *c, int op, struct node *l, struct node *r);

struct node *c1_node(struct cc *c, int op, struct type *ty, struct node *a, struct node *b) {
    struct node *n;
    int h = 0, need = 0;

    if((a && a->op == N_ERR) || (b && b->op == N_ERR)) return c->err;
    if(a) {
        h = a->height;
        need = a->fpneed;
    }
    if(b) {
        if(b->height > h) h = b->height;
        if(b->fpneed > need) need = b->fpneed;
    }
    if(h >= MAX_HEIGHT) {
        c1_error(c, "an expression too complicated: break it up");
        return c->err;
    }
    n = c1_talloc(c, sizeof(*n));
    n->op = (unsigned char)op;
    n->ty = ty;
    n->a = a;
    n->b = b;
    n->line = c->tok.line;
    n->height = (unsigned short)(h + 1);
    if(c1_is_fp(ty) && need < 1) need = 1;
    if(((a && c1_is_fp(a->ty)) || (b && c1_is_fp(b->ty))) && need < 2) need = 2;
    n->fpneed = (unsigned char)need;
    return n;
}

i64 c1_wrap(struct type *t, i64 v) {
    u64 u = (u64)v;

    switch(t->kind) {
    case TY_BOOL: return v != 0;
    case TY_CHAR: case TY_SCHAR: u &= 0xff; return (u & 0x80) ? (i64)u - 256 : (i64)u;
    case TY_UCHAR: return (i64)(u & 0xff);
    case TY_SHORT: u &= 0xffff; return (u & 0x8000) ? (i64)u - 65536 : (i64)u;
    case TY_USHORT: return (i64)(u & 0xffff);
    case TY_ENUM:
        if(t->tag->is_unsigned) return (i64)(u & 0xffffffffu);
        /* fall through */
    case TY_INT: case TY_LONG: u &= 0xffffffffu; return (u & 0x80000000u) ? (i64)u - ((i64)1 << 32) : (i64)u;
    case TY_UINT: case TY_ULONG: case TY_PTR: return (i64)(u & 0xffffffffu);
    default: return v;
    }
}

struct node *c1_icon(struct cc *c, struct type *ty, i64 v) {
    struct node *n = c1_node(c, N_ICON, ty, NULL, NULL);

    n->i = c1_wrap(ty, v);
    return n;
}

static struct node *fcon(struct cc *c, struct type *ty, const struct fpv *v) {
    struct node *n = c1_node(c, N_FCON, ty, NULL, NULL);

    n->f = c1_talloc(c, sizeof(*n->f));
    *n->f = *v;                                 /* in the x87's 64 bits of mantissa, whatever ty is: see c1_cast() */
    return n;
}

int c1_is_lvalue(struct node *n) {
    for(;;) {
        switch(n->op) {
        case N_VAR: return n->sym->kind == SK_VAR;
        case N_DEREF: return n->ty->kind != TY_FUNC;
        case N_STR: case N_COMPOUND: return 1;
        case N_MEMBER: n = n->a; break;         /* a member of what a function returned is no lvalue */
        default: return 0;
        }
    }
}

int c1_is_null(struct node *n) {
    return n->op == N_ICON && n->i == 0
        && (c1_is_int(n->ty) || (n->ty->kind == TY_PTR && n->ty->base->kind == TY_VOID));
}

static int is_bitfield(struct node *n) {
    return n->op == N_MEMBER && n->m->bits >= 0;
}

/* The bit-field whose value n is, if it is one's: the member itself, and (as GCC has it, where the standard
   does not say) what an assignment to it, its ++ or --, or a comma ending in any of these yields. */
static struct member *field_value(struct node *n) {
    for(;;) {
        if(n->op == N_MEMBER) return n->m->bits >= 0 ? n->m : NULL;
        if(n->op == N_ASSIGN || n->op == N_ASSIGNOP || n->op == N_POSTINC) n = n->a;
        else if(n->op == N_COMMA) n = n->b;
        else return NULL;
    }
}

/* The address of n as a node of type ty. The address of a member of what a constant points to is a constant:
   &((struct s *)0)->m, the offsetof of old sources, in an array's size or a case. */
static struct node *address_of(struct cc *c, struct node *n, struct type *ty) {
    struct node *b = n;
    i64 off = 0;

    while(b->op == N_MEMBER && b->m->bits < 0) {
        off += b->i;
        b = b->a;
    }
    if(b->op == N_DEREF && b->a->op == N_ICON) return c1_icon(c, ty, b->a->i + off);
    return c1_node(c, N_ADDR, ty, n, NULL);
}

/* An array as a pointer to its first element, a function as a pointer to itself. */
struct node *c1_rvalue(struct cc *c, struct node *n) {
    if(n->ty->kind == TY_ARRAY) return address_of(c, n, c1_ptr(c, n->ty->base));
    if(n->ty->kind == TY_FUNC) return c1_node(c, N_ADDR, c1_ptr(c, n->ty), n, NULL);
    return n;
}

static int same_type(struct type *a, struct type *b) {
    if(a->kind != b->kind) return 0;
    if(a->kind <= TY_LDOUBLE) return 1;
    if(a->kind == TY_PTR) return a->base == b->base || (a->base->qual == b->base->qual && c1_compat(a->base, b->base));
    return c1_compat(a, b);
}

/* The integer v of type from as one of type to, before to's own wrapping: a pointer widens as a signed
   number does, which is what GCC documents for it. */
i64 c1_int_to_int(struct type *from, struct type *to, i64 v) {
    if(from->kind == TY_PTR && c1_is_64(to) && (v & 0x80000000u)) return v | ~(i64)0xffffffffu;
    return v;
}

struct node *c1_cast(struct cc *c, struct type *ty, struct node *n, int explicit_cast) {
    struct type *from = n->ty;
    struct node *r;
    struct fpv v;

    if(n->op == N_ERR) return n;
    if(ty->kind == TY_VOID) {
        r = c1_node(c, N_CAST, ty, n, NULL);
        r->explicit_cast = 1;
        return r;
    }
    if(!explicit_cast && same_type(ty, from)) return n;
    /* A floating value is worked out in the x87's 80 bits whatever its type (C99's FLT_EVAL_METHOD 2), constants
       too, and is rounded to its type by a cast, an assignment, an argument and a return. So only a cast that
       was written rounds a floating constant here; c1_convert_assign() does it for the other three. An integer
       made floating is rounded to its type always: that is GCC's reading, and GCC is the reference. */
    if(n->op == N_ICON) {
        if(c1_is_int(ty) || ty->kind == TY_PTR) return c1_icon(c, ty, c1_int_to_int(from, ty, n->i));
        if(c1_is_fp(ty)) {
            c1_fp_from_int(&v, n->i, c1_is_unsigned(from), c1_prec(ty));        /* an integer becomes its new type exactly */
            r = fcon(c, ty, &v);
            r->explicit_cast = 1;               /* and has that type's precision: see has_excess() */
            return r;
        }
    }
    if(n->op == N_FCON) {
        if(ty->kind == TY_BOOL) return c1_icon(c, ty, n->f->kind != FP_ZERO);
        if(c1_is_int(ty)) return c1_icon(c, ty, c1_fp_to_int(n->f, ty->kind == TY_ULLONG));
        if(c1_is_fp(ty)) {
            if(explicit_cast) c1_fp_round(&v, n->f, c1_prec(ty));
            else v = *n->f;
            r = fcon(c, ty, &v);
            r->explicit_cast = (unsigned char)(explicit_cast || n->explicit_cast);
            return r;
        }
    }
    r = c1_node(c, N_CAST, ty, n, NULL);
    if(r->op != N_ERR) r->explicit_cast = (unsigned char)explicit_cast;
    return r;
}

/* The integer promotions; a bit-field narrower than int is an int whatever it was declared as. */
static struct node *int_promote(struct cc *c, struct node *n) {
    struct member *m;

    if(!c1_is_int(n->ty)) return n;
    m = field_value(n);
    if(m && (m->bits < 32 || !c1_is_unsigned(n->ty))) return c1_cast(c, c->basic[TY_INT], n, 0);
    return c1_cast(c, c1_promote(c, n->ty), n, 0);
}

struct node *c1_cond_value(struct cc *c, struct node *n) {
    n = c1_rvalue(c, n);
    if(n->op != N_ERR && !c1_is_scalar(n->ty)) {
        c1_error(c, "a number or a pointer is needed here");
        return c->err;
    }
    return n;
}

struct node *c1_convert_assign(struct cc *c, struct type *ty, struct node *n, const char *what) {
    struct type *from;
    char a[80], b[80];

    n = c1_rvalue(c, n);
    if(n->op == N_ERR) return n;
    from = n->ty;
    if(c1_is_arith(ty) && c1_is_arith(from)) {
        n = c1_cast(c, ty, n, 0);
        if(n->op == N_FCON && c1_is_fp(ty)) {   /* as if by assignment: to the type's own precision */
            struct fpv v;

            c1_fp_round(&v, n->f, c1_prec(ty));
            if(v.kind != n->f->kind || v.exp != n->f->exp || v.man != n->f->man) n = fcon(c, ty, &v);
        }
        return n;
    }
    if(ty->kind == TY_BOOL && from->kind == TY_PTR) return c1_cast(c, ty, n, 0);
    if(ty->kind == TY_PTR) {
        if(c1_is_null(n)) return c1_cast(c, ty, n, 0);
        if(from->kind == TY_PTR) {
            struct type *tb = ty->base, *fb = from->base;

            if(tb->kind != TY_VOID && fb->kind != TY_VOID && !c1_compat(tb, fb))
                c1_warn(c, "%s from an incompatible pointer type ('%s' from '%s')", what,
                        c1_type_name(ty, a, sizeof(a)), c1_type_name(from, b, sizeof(b)));
            else if(fb->qual & ~tb->qual & (Q_CONST | Q_VOLATILE))
                c1_warn(c, "%s discards a qualifier from the pointer's target", what);
            return c1_cast(c, ty, n, 0);
        }
        if(c1_is_int(from)) {
            c1_warn(c, "%s makes a pointer from an integer without a cast", what);
            return c1_cast(c, ty, n, 0);
        }
    }
    if(c1_is_int(ty) && from->kind == TY_PTR) {
        c1_warn(c, "%s makes an integer from a pointer without a cast", what);
        return c1_cast(c, ty, n, 0);
    }
    if(c1_is_agg(ty) && c1_is_agg(from) && ty->tag == from->tag) return n;
    c1_error(c, "incompatible types in %s ('%s' from '%s')", what, c1_type_name(ty, a, sizeof(a)),
             c1_type_name(from, b, sizeof(b)));
    return c->err;
}

/* --- folding ------------------------------------------------------------------------------ */

int c1_fold_int(struct type *t, int op, i64 x, i64 y, i64 *r) {
    int uns = c1_is_unsigned(t), sh = (int)(y & (c1_is_64(t) ? 63 : 31));
    u64 ux = (u64)x, uy = (u64)y, ur;

    switch(op) {
    case N_ADD: ur = ux + uy; break;
    case N_SUB: ur = ux - uy; break;
    case N_MUL: ur = ux * uy; break;
    case N_DIV: case N_MOD:
        if(!y) return 0;
        if(uns) ur = op == N_DIV ? ux / uy : ux % uy;
        else if(y == -1) ur = op == N_DIV ? (u64)0 - ux : 0;    /* the one quotient that does not fit */
        else ur = (u64)(op == N_DIV ? x / y : x % y);
        break;
    case N_AND: ur = ux & uy; break;
    case N_OR: ur = ux | uy; break;
    case N_XOR: ur = ux ^ uy; break;
    case N_SHL: ur = ux << sh; break;
    case N_SHR:
        if(uns || x >= 0) ur = ux >> sh;
        else ur = ~(~ux >> sh);
        break;
    case N_EQ: ur = x == y; break;
    case N_NE: ur = x != y; break;
    case N_LT: ur = uns ? ux < uy : x < y; break;
    case N_LE: ur = uns ? ux <= uy : x <= y; break;
    case N_GT: ur = uns ? ux > uy : x > y; break;
    case N_GE: ur = uns ? ux >= uy : x >= y; break;
    default: return 0;
    }
    *r = (i64)ur;
    return 1;
}

static int is_compare(int op) {
    return op >= N_EQ && op <= N_GE;
}

static struct node *fold_fp(struct cc *c, struct type *t, int op, struct node *l, struct node *r) {
    struct fpv v;
    int cmp, prec = PREC_LDOUBLE;               /* as the x87 will work it out, whatever t is */

    switch(op) {
    case N_ADD: c1_fp_add(&v, l->f, r->f, prec); break;
    case N_SUB: c1_fp_sub(&v, l->f, r->f, prec); break;
    case N_MUL: c1_fp_mul(&v, l->f, r->f, prec); break;
    case N_DIV: c1_fp_div(&v, l->f, r->f, prec); break;
    default:
        cmp = c1_fp_cmp(l->f, r->f);
        switch(op) {
        case N_EQ: cmp = cmp == 0; break;
        case N_NE: cmp = cmp != 0; break;
        case N_LT: cmp = cmp == -1; break;
        case N_LE: cmp = cmp == -1 || cmp == 0; break;
        case N_GT: cmp = cmp == 1; break;
        default: cmp = cmp == 1 || cmp == 0; break;
        }
        return c1_icon(c, c->basic[TY_INT], cmp);
    }
    return fcon(c, t, &v);
}

/* A floating operation or comparison: the left operand waits in a register unless the right needs them all. */
static void fp_pair_need(struct node *n) {
    int la, rb, need;

    if(n->op == N_ERR || !c1_is_fp(n->a->ty)) return;
    la = n->a->fpneed;
    rb = n->b->fpneed;
    need = rb >= 8 ? (la > rb ? la : rb) : (la > rb + 1 ? la : rb + 1);
    n->fpneed = (unsigned char)(need > 8 ? 8 : need);
}

static const char *op_name(int op) {
    static const char *const names[] = {
        "+", "-", "*", "/", "%", "&", "|", "^", "<<", ">>", "==", "!=", "<", "<=", ">", ">=", "&&", "||"
    };

    return op >= N_ADD && op <= N_LOR ? names[op - N_ADD] : "?";
}

/* --- building ----------------------------------------------------------------------------- */

/* 1 when the floating value n carries more precision than its type holds, in the sense that decides how an
   integer is compared with it. This is GCC's rule as measured (tests/host/cc1/run/fpcmp.c is the table): the
   result of arithmetic does, and a floating constant, and a sign, a ?: or a comma over one of those, a ?: when
   either of its results does, whichever is chosen; an object, a call, an assignment and a written cast do
   not, nor does an integer that was converted. */
static int has_excess(struct node *n) {
    for(;;) {
        if(!c1_is_fp(n->ty) || n->ty->kind == TY_LDOUBLE) return 0;
        switch(n->op) {
        case N_FCON:
            return !n->explicit_cast;
        case N_ADD: case N_SUB: case N_MUL: case N_DIV:
            return 1;
        case N_CAST:
            if(n->explicit_cast) return 0;
            if(n->excess) return 1;
            n = n->a;                           /* widened without being asked, or under a unary + */
            break;
        case N_NEG:
            n = n->a;
            break;
        case N_COMMA:
            n = n->b;
            break;
        case N_COND:
            if(has_excess(n->a)) return 1;      /* as deep as the tree is high */
            n = n->b;
            break;
        default:
            return 0;
        }
    }
}

static struct node *arith_op(struct cc *c, int op, struct node *l, struct node *r) {
    struct type *t;
    struct node *n;
    i64 v;

    l = int_promote(c, l);
    r = int_promote(c, r);
    if(l->op == N_ERR || r->op == N_ERR) return c->err;
    if(is_compare(op)) {
        /* An integer compared with a floating value that carries more than its type's precision is compared
           exactly, in the x87's 80 bits (which hold every 64-bit integer); with any other floating value it is
           rounded to that value's type first, as the usual conversions below do it. Arithmetic always rounds. */
        if(c1_is_int(l->ty) && has_excess(r)) l = c1_cast(c, c->basic[TY_LDOUBLE], l, 0);
        else if(c1_is_int(r->ty) && has_excess(l)) r = c1_cast(c, c->basic[TY_LDOUBLE], r, 0);
    }
    t = c1_usual(c, l->ty, r->ty);
    l = c1_cast(c, t, l, 0);
    r = c1_cast(c, t, r, 0);
    if((op == N_DIV || op == N_MOD) && r->op == N_ICON && !r->i) c1_warn(c, "division by zero");
    else if(l->op == N_ICON && r->op == N_ICON && c1_fold_int(t, op, l->i, r->i, &v))
        return c1_icon(c, is_compare(op) ? c->basic[TY_INT] : t, v);
    if(l->op == N_FCON && r->op == N_FCON) return fold_fp(c, t, op, l, r);
    n = c1_node(c, op, is_compare(op) ? c->basic[TY_INT] : t, l, r);
    fp_pair_need(n);
    if(n->op != N_ERR && (op == N_DIV || op == N_MOD) && c1_is_64(t)) n->fpneed = 8;   /* a call to the run-time library */
    return n;
}

/* What a pointer to t moves by: sizeof(void) is 1 here, as it is for GCC. */
static int step_of(struct cc *c, struct type *t) {
    int size;

    if(t->base->kind == TY_VOID) return 1;
    size = c1_size(t->base);
    if(t->base->kind == TY_FUNC || size < 0) {
        c1_error(c, "arithmetic on a pointer to %s", t->base->kind == TY_FUNC ? "a function" : "an incomplete type");
        return 1;
    }
    return size;
}

static struct node *scale(struct cc *c, struct node *i, int size) {
    i = c1_cast(c, c->basic[TY_INT], int_promote(c, i), 0);
    if(size == 1) return i;
    return arith_op(c, N_MUL, i, c1_icon(c, c->basic[TY_INT], size));
}

static struct node *ptr_add(struct cc *c, int op, struct node *p, struct node *i) {
    struct type *t = c1_unqual(c, p->ty);
    i64 v;

    i = scale(c, i, step_of(c, p->ty));
    if(p->op == N_ICON && i->op == N_ICON && c1_fold_int(c->basic[TY_UINT], op, p->i, i->i, &v)) return c1_icon(c, t, v);
    return c1_node(c, op, t, p, i);
}

static struct node *ptr_diff(struct cc *c, struct node *l, struct node *r) {
    struct type *it = c->basic[TY_INT];
    struct node *n;
    int size;

    if(!c1_compat(l->ty->base, r->ty->base)) {
        c1_error(c, "subtraction of pointers to different types");
        return c->err;
    }
    size = step_of(c, l->ty);
    n = arith_op(c, N_SUB, c1_cast(c, it, l, 0), c1_cast(c, it, r, 0));
    if(size > 1) n = arith_op(c, N_DIV, n, c1_icon(c, it, size));
    return n;
}

static struct node *shift(struct cc *c, int op, struct node *l, struct node *r) {
    i64 v;

    l = int_promote(c, l);
    r = c1_cast(c, c->basic[TY_INT], int_promote(c, r), 0);     /* only the count's low bits ever matter */
    if(l->op == N_ICON && r->op == N_ICON && c1_fold_int(l->ty, op, l->i, r->i, &v)) return c1_icon(c, l->ty, v);
    return c1_node(c, op, l->ty, l, r);
}

static struct node *compare(struct cc *c, int op, struct node *l, struct node *r) {
    struct type *lt = l->ty, *rt = r->ty;
    struct node *n;
    i64 v;

    if(c1_is_arith(lt) && c1_is_arith(rt)) return arith_op(c, op, l, r);
    if(lt->kind == TY_PTR && rt->kind == TY_PTR) {
        if(lt->base->kind != TY_VOID && rt->base->kind != TY_VOID && !c1_compat(lt->base, rt->base))
            c1_warn(c, "comparison of pointers to different types");
    }
    else if(lt->kind == TY_PTR && c1_is_int(rt)) {
        if(!c1_is_null(r)) c1_warn(c, "comparison between a pointer and an integer");
        r = c1_cast(c, lt, int_promote(c, r), 0);
    }
    else if(rt->kind == TY_PTR && c1_is_int(lt)) {
        if(!c1_is_null(l)) c1_warn(c, "comparison between a pointer and an integer");
        l = c1_cast(c, rt, int_promote(c, l), 0);
    }
    else {
        c1_error(c, "these operands cannot be compared with '%s'", op_name(op));
        return c->err;
    }
    if(l->op == N_ICON && r->op == N_ICON && c1_fold_int(c->basic[TY_UINT], op, l->i, r->i, &v))
        return c1_icon(c, c->basic[TY_INT], v);
    n = c1_node(c, op, c->basic[TY_INT], l, r);
    return n;
}

static int const_truth(struct node *n, int *truth) {
    if(n->op == N_ICON) { *truth = n->i != 0; return 1; }
    if(n->op == N_FCON) { *truth = n->f->kind != FP_ZERO; return 1; }
    return 0;
}

static struct node *lnot(struct cc *c, struct node *n) {
    int truth;

    n = c1_cond_value(c, n);
    if(const_truth(n, &truth)) return c1_icon(c, c->basic[TY_INT], !truth);
    return c1_node(c, N_LNOT, c->basic[TY_INT], n, NULL);
}

static struct node *logical(struct cc *c, int op, struct node *l, struct node *r) {
    int truth;

    l = c1_cond_value(c, l);
    r = c1_cond_value(c, r);
    if(l->op == N_ERR || r->op == N_ERR) return c->err;
    if(const_truth(l, &truth)) {
        if(truth == (op == N_LOR)) return c1_icon(c, c->basic[TY_INT], truth);   /* the right side is never run */
        return lnot(c, lnot(c, r));
    }
    return c1_node(c, op, c->basic[TY_INT], l, r);
}

static struct node *binop(struct cc *c, int op, struct node *l, struct node *r) {
    struct type *lt, *rt;
    int ints_only = op == N_MOD || op == N_AND || op == N_OR || op == N_XOR || op == N_SHL || op == N_SHR;

    l = c1_rvalue(c, l);
    r = c1_rvalue(c, r);
    if(l->op == N_ERR || r->op == N_ERR) return c->err;
    lt = l->ty;
    rt = r->ty;
    if(op == N_LAND || op == N_LOR) return logical(c, op, l, r);
    if(is_compare(op)) return compare(c, op, l, r);
    if(op == N_ADD && lt->kind == TY_PTR && c1_is_int(rt)) return ptr_add(c, op, l, r);
    if(op == N_ADD && rt->kind == TY_PTR && c1_is_int(lt)) return ptr_add(c, op, r, l);
    if(op == N_SUB && lt->kind == TY_PTR && c1_is_int(rt)) return ptr_add(c, op, l, r);
    if(op == N_SUB && lt->kind == TY_PTR && rt->kind == TY_PTR) return ptr_diff(c, l, r);
    if(!c1_is_arith(lt) || !c1_is_arith(rt) || (ints_only && (!c1_is_int(lt) || !c1_is_int(rt)))) {
        char a[80], b[80];

        c1_error(c, "'%s' cannot take these operands ('%s' and '%s')", op_name(op), c1_type_name(lt, a, sizeof(a)),
                 c1_type_name(rt, b, sizeof(b)));
        return c->err;
    }
    if(op == N_SHL || op == N_SHR) return shift(c, op, l, r);
    return arith_op(c, op, l, r);
}

static struct node *conditional(struct cc *c, struct node *cond, struct node *a, struct node *b) {
    struct type *at, *bt, *t;
    struct node *n;
    int truth;

    cond = c1_cond_value(c, cond);
    a = c1_rvalue(c, a);
    b = c1_rvalue(c, b);
    if(cond->op == N_ERR || a->op == N_ERR || b->op == N_ERR) return c->err;
    at = a->ty;
    bt = b->ty;
    if(c1_is_arith(at) && c1_is_arith(bt)) {
        a = int_promote(c, a);
        b = int_promote(c, b);
        t = c1_usual(c, a->ty, b->ty);
    }
    else if(c1_is_agg(at) && c1_is_agg(bt) && at->tag == bt->tag) t = c1_unqual(c, at);
    else if(at->kind == TY_VOID && bt->kind == TY_VOID) t = at;
    else if(at->kind == TY_PTR && c1_is_null(b)) t = at;
    else if(bt->kind == TY_PTR && c1_is_null(a)) t = bt;
    else if(at->kind == TY_PTR && bt->kind == TY_PTR) {
        int quals = at->base->qual | bt->base->qual;

        if(at->base->kind == TY_VOID || bt->base->kind == TY_VOID) t = c1_ptr(c, c1_qual(c, c->basic[TY_VOID], quals));
        else if(c1_compat(at->base, bt->base)) t = c1_ptr(c, c1_qual(c, c1_composite(c, at->base, bt->base), quals));
        else {
            c1_warn(c, "the two results of '?:' are pointers to different types");
            t = c->ty_voidptr;
        }
    }
    else if((at->kind == TY_PTR && c1_is_int(bt)) || (bt->kind == TY_PTR && c1_is_int(at))) {
        c1_warn(c, "the two results of '?:' are a pointer and an integer");
        t = at->kind == TY_PTR ? at : bt;
    }
    else {
        c1_error(c, "the two results of '?:' have types that do not go together");
        return c->err;
    }
    if(t->kind != TY_VOID && !c1_is_agg(t)) {
        a = c1_cast(c, t, a, 0);
        b = c1_cast(c, t, b, 0);
    }
    if(const_truth(cond, &truth)) {
        n = truth ? a : b;
        if(c1_is_fp(t) && !has_excess(n) && has_excess(truth ? b : a)) {
            /* the side not chosen carried more than its type's precision: the whole still counts as doing so
               when an integer is compared with it (has_excess() says whose rule that is) */
            if(n->op == N_FCON) n = fcon(c, n->ty, n->f);
            else {
                n = c1_node(c, N_CAST, n->ty, n, NULL);
                if(n->op != N_ERR) n->excess = 1;
            }
        }
        else if(c1_is_lvalue(n)) n = c1_cast(c, t, n, 1);       /* a chosen side is still no lvalue */
        return n;
    }
    n = c1_node(c, N_COND, t, a, b);
    if(n->op == N_ERR) return n;
    n->c = cond;
    if(cond->height >= n->height) n->height = (unsigned short)(cond->height + 1);
    if(cond->fpneed > n->fpneed) n->fpneed = cond->fpneed;
    if(c1_is_fp(cond->ty) && n->fpneed < 2) n->fpneed = 2;
    if(n->height > MAX_HEIGHT) {
        c1_error(c, "an expression too complicated: break it up");
        return c->err;
    }
    return n;
}

static int assignable(struct cc *c, struct node *l) {
    if(l->op == N_ERR) return 0;
    if(!c1_is_lvalue(l) || l->ty->kind == TY_ARRAY) {
        c1_error(c, "this cannot be assigned to: it is not an object that can be changed");
        return 0;
    }
    if(l->ty->qual & Q_CONST) c1_error(c, "an assignment to something const");
    else if(!c1_is_complete(l->ty)) {
        c1_error(c, "an assignment to something of an incomplete type");
        return 0;
    }
    return 1;
}

/* op is 0 for =, or the operation of a compound assignment. */
static struct node *assign(struct cc *c, int op, struct node *l, struct node *r) {
    struct type *lt, *opty;
    struct node *n;

    if(!assignable(c, l) || r->op == N_ERR) return c->err;
    lt = c1_unqual(c, l->ty);
    if(!op) return c1_node(c, N_ASSIGN, lt, l, c1_convert_assign(c, lt, r, "assignment"));
    r = c1_rvalue(c, r);
    if(r->op == N_ERR) return r;
    if(lt->kind == TY_PTR && (op == N_ADD || op == N_SUB) && c1_is_int(r->ty)) {
        r = scale(c, r, step_of(c, lt));
        opty = lt;
    }
    else {
        int ints_only = op == N_MOD || op == N_AND || op == N_OR || op == N_XOR || op == N_SHL || op == N_SHR;

        if(!c1_is_arith(lt) || !c1_is_arith(r->ty) || (ints_only && (!c1_is_int(lt) || !c1_is_int(r->ty)))) {
            c1_error(c, "'%s=' cannot take these operands", op_name(op));
            return c->err;
        }
        if(is_bitfield(l) && (l->m->bits < 32 || !c1_is_unsigned(lt))) opty = c->basic[TY_INT];
        else opty = c1_promote(c, lt);
        if(op == N_SHL || op == N_SHR) r = c1_cast(c, c->basic[TY_INT], int_promote(c, r), 0);
        else {
            r = int_promote(c, r);
            opty = c1_usual(c, opty, r->ty);
            r = c1_cast(c, opty, r, 0);
        }
    }
    n = c1_node(c, N_ASSIGNOP, lt, l, r);
    if(n->op == N_ERR) return n;
    n->sub = (unsigned char)op;
    n->ty2 = opty;
    if((c1_is_fp(opty) || c1_is_fp(lt)) && n->fpneed < 2) n->fpneed = 2;
    if((op == N_DIV || op == N_MOD) && c1_is_64(opty)) n->fpneed = 8;
    return n;
}

static struct node *incdec(struct cc *c, struct node *l, int op, int post) {
    struct type *lt;
    struct node *n;

    if(!assignable(c, l)) return c->err;
    lt = c1_unqual(c, l->ty);
    if(!c1_is_scalar(lt)) {
        c1_error(c, "'%s' needs a number or a pointer", op == N_ADD ? "++" : "--");
        return c->err;
    }
    if(!post) return assign(c, op, l, c1_icon(c, c->basic[TY_INT], 1));
    n = c1_node(c, N_POSTINC, lt, l, NULL);
    if(n->op == N_ERR) return n;
    n->sub = (unsigned char)op;
    n->i = lt->kind == TY_PTR ? step_of(c, lt) : 1;
    if(c1_is_fp(lt) && n->fpneed < 3) n->fpneed = 3;
    return n;
}

static struct node *member(struct cc *c, struct node *n, struct ident *id) {
    struct member *m;
    struct node *r;
    int off = 0;

    if(n->op == N_ERR) return n;
    if(!c1_is_agg(n->ty)) {
        c1_error(c, "'%s' is asked of something that is not a structure or union", id->name);
        return c->err;
    }
    if(!n->ty->tag->complete) {
        c1_error(c, "'%s' is asked of a structure that is only declared, not defined", id->name);
        return c->err;
    }
    m = c1_member(c, n->ty, id, &off);
    if(!m) {
        c1_error(c, "there is no member '%s' in that structure", id->name);
        return c->err;
    }
    r = c1_node(c, N_MEMBER, c1_qual(c, m->ty, n->ty->qual & (Q_CONST | Q_VOLATILE)), n, NULL);
    if(r->op == N_ERR) return r;
    r->m = m;
    r->i = off;
    return r;
}

static struct node *deref(struct cc *c, struct node *n) {
    n = c1_rvalue(c, n);
    if(n->op == N_ERR) return n;
    if(n->ty->kind != TY_PTR) {
        c1_error(c, "'*' needs a pointer");
        return c->err;
    }
    if(n->ty->base->kind == TY_VOID) c1_error(c, "a pointer to void cannot be followed");
    return c1_node(c, N_DEREF, n->ty->base, n, NULL);
}

static struct node *address(struct cc *c, struct node *n) {
    if(n->op == N_ERR) return n;
    if(n->op == N_DEREF) return c1_cast(c, c1_ptr(c, n->ty), n->a, 1);        /* &*p is p, and no lvalue */
    if(n->ty->kind != TY_FUNC && !c1_is_lvalue(n)) {
        c1_error(c, "'&' needs an object or a function");
        return c->err;
    }
    if(is_bitfield(n)) {
        c1_error(c, "a bit-field has no address");
        return c->err;
    }
    return address_of(c, n, c1_ptr(c, n->ty));
}

static struct node *call(struct cc *c, struct node *fn) {
    struct type *ft, *ret;
    struct node *n, *args = NULL, *a;
    int count = 0, bad = 0, height = 0, nparams;
    i64 bytes = 0;

    if(fn->ty->kind == TY_FUNC) ft = fn->ty;
    else {
        fn = c1_rvalue(c, fn);
        ft = fn->ty->kind == TY_PTR ? fn->ty->base : fn->ty;
    }
    if(fn->op != N_ERR && ft->kind != TY_FUNC) {
        c1_error(c, "what is called here is not a function");
        fn = c->err;
    }
    if(!(fn->op == N_VAR && fn->sym->kind == SK_FUNC)) fn = c1_rvalue(c, fn);
    nparams = ft->kind == TY_FUNC && !ft->oldstyle ? ft->nparams : 0;   /* an old-style definition's are not a prototype */
    while(c->tok.kind != ')' && c->tok.kind != T_EOF) {
        a = c1_rvalue(c, c1_assign_expr(c));
        if(fn->op != N_ERR && a->op != N_ERR) {
            if(count < nparams) a = c1_convert_assign(c, c1_unqual(c, ft->params[count].ty), a, "an argument");
            else if(c1_is_int(a->ty)) a = int_promote(c, a);
            else if(a->ty->kind == TY_FLOAT) a = c1_cast(c, c->basic[TY_DOUBLE], a, 0);
            else if(a->ty->kind == TY_VOID || !c1_is_complete(a->ty)) {
                c1_error(c, "an argument with no value");
                a = c->err;
            }
        }
        if(a->op == N_ERR) bad = 1;
        else {
            a->next = args;                     /* the last one first: the order they are pushed in */
            args = a;
            if(a->height > height) height = a->height;
            if(c1_is_agg(a->ty) && c1_align(a->ty) > 4) {
                c1_error(c, "an argument of a type aligned more strictly than 4 bytes is not supported");
                bad = 1;
            }
            bytes += ((i64)c1_size(a->ty) + 3) / 4 * 4;
            if(bytes > MAX_OBJECT / 2) {
                c1_error(c, "the arguments of the call are too large together");
                bytes = 0;
                bad = 1;
            }
        }
        count++;
        if(!c1_accept(c, ',')) break;
    }
    c1_expect(c, ')');
    if(fn->op == N_ERR || bad) return c->err;
    if(count < nparams) c1_error(c, "too few arguments in the call (%d for %d)", count, nparams);
    else if(count > nparams && !ft->variadic && !ft->oldstyle)
        c1_error(c, "too many arguments in the call (%d for %d)", count, nparams);
    ret = c1_unqual(c, ft->base);
    n = c1_node(c, N_CALL, ret, fn, NULL);
    if(n->op == N_ERR) return n;
    n->b = args;
    n->fpneed = 8;
    if(height >= n->height) n->height = (unsigned short)(height + 1);
    if(n->height > MAX_HEIGHT) {
        c1_error(c, "an expression too complicated: break it up");
        return c->err;
    }
    if(c1_is_agg(ret)) {
        if(!c1_is_complete(ret)) {
            c1_error(c, "a call of a function that returns an incomplete structure");
            return c->err;
        }
        if(!c->fn) {
            c1_error(c, "a call outside any function");
            return c->err;
        }
        n->i = c1_frame_alloc(c, c1_size(ret), c1_align(ret));
    }
    else if(ret->kind != TY_VOID && !c1_is_complete(ret)) {
        c1_error(c, "a call of a function that returns an incomplete type");
        return c->err;
    }
    return n;
}

/* --- reading ------------------------------------------------------------------------------ */

static struct node *string_literal(struct cc *c) {
    struct tc_buf b;
    struct strlit *s = c1_talloc(c, sizeof(*s));
    struct node *n;

    s->p = c->tok.str;
    s->len = c->tok.len + 1;
    c1_next(c);
    if(c->tok.kind == T_STR) {                  /* adjacent strings are one */
        tc_buf_init(&b);
        tc_buf_put(&b, s->p, (size_t)s->len - 1);
        while(c->tok.kind == T_STR) {
            tc_buf_put(&b, c->tok.str, (size_t)c->tok.len);
            c1_next(c);
        }
        if(b.failed) c1_out_of_memory(c);
        else if(b.len > MAX_OBJECT - 1) c1_error(c, "a string too long");
        else {
            char *p = c1_big(c, b.len + 1);

            if(p) {
                if(b.len) memcpy(p, b.p, b.len);
                s->p = p;
                s->len = (int)b.len + 1;
            }
        }
        tc_buf_free(&b);
    }
    n = c1_node(c, N_STR, c1_array(c, c->basic[TY_CHAR], s->len), NULL, NULL);
    n->s = s;
    return n;
}

static struct node *func_name(struct cc *c) {
    struct node *n;

    if(!c->fn) {
        c1_error(c, "__func__ outside any function");
        return c->err;
    }
    if(!c->func_name) {
        c->func_name = c1_talloc(c, sizeof(*c->func_name));
        c->func_name->len = c->fn->id->len + 1;
        c->func_name->p = c1_talloc(c, (size_t)c->func_name->len);
        memcpy(c->func_name->p, c->fn->id->name, (size_t)c->fn->id->len);
    }
    n = c1_node(c, N_STR, c1_array(c, c1_qual(c, c->basic[TY_CHAR], Q_CONST), c->func_name->len), NULL, NULL);
    n->s = c->func_name;
    return n;
}

static struct node *va_arg_expr(struct cc *c) {
    struct node *ap, *n;
    struct type *ty;
    int size;

    c1_expect(c, '(');
    ap = c1_assign_expr(c);
    c1_expect(c, ',');
    ty = c1_type_name_parse(c);
    c1_expect(c, ')');
    size = c1_size(ty);
    if(ap->op == N_ERR) return ap;
    if(size < 0 || ty->kind == TY_ARRAY || ty->kind == TY_FUNC || c1_align(ty) > 4) {
        c1_error(c, "va_arg of a type that is never passed");
        return c->err;
    }
    if(!c1_is_lvalue(ap) || ap->ty->kind != TY_PTR) {
        c1_error(c, "va_arg needs a va_list");
        return c->err;
    }
    size = (size + 3) & ~3;
    /* *(type *)((ap += size) - size): the list is moved once, however ap is spelt */
    n = assign(c, N_ADD, ap, c1_icon(c, c->basic[TY_INT], size));
    if(n->op == N_ERR) return n;
    n->ty2 = c->ty_charptr;                     /* whatever it points to, it steps in bytes */
    n->b = c1_icon(c, c->basic[TY_INT], size);
    n = c1_node(c, N_SUB, c->ty_charptr, n, c1_icon(c, c->basic[TY_INT], size));
    n = c1_cast(c, c1_ptr(c, ty), n, 1);
    return c1_node(c, N_DEREF, ty, n, NULL);
}

static struct node *fp_class(struct cc *c, int which) {
    struct node *a, *n;

    c1_expect(c, '(');
    a = c1_rvalue(c, c1_assign_expr(c));
    c1_expect(c, ')');
    if(a->op == N_ERR) return a;
    if(!c1_is_arith(a->ty)) {
        c1_error(c, "a number is needed here");
        return c->err;
    }
    if(!c1_is_fp(a->ty)) a = c1_cast(c, c->basic[TY_DOUBLE], a, 0);
    if(a->op == N_FCON) {
        int k = a->f->kind;

        return c1_icon(c, c->basic[TY_INT], which == FPC_ISNAN ? k == FP_NAN : which == FPC_ISINF ? k == FP_INF
                                                                             : k == FP_ZERO || k == FP_NUM);
    }
    n = c1_node(c, N_FPCLASS, c->basic[TY_INT], a, NULL);
    if(n->op != N_ERR) n->sub = (unsigned char)which;
    return n;
}

static struct node *offset_of(struct cc *c) {
    struct type *ty;
    struct member *m;
    i64 total = 0, v;
    int off;

    c1_expect(c, '(');
    ty = c1_type_name_parse(c);
    c1_expect(c, ',');
    for(;;) {
        if(c->tok.kind != T_IDENT) {
            c1_error(c, "offsetof needs a member's name");
            break;
        }
        m = c1_member(c, ty, c->tok.id, &off);
        if(!m) {
            c1_error(c, "offsetof: there is no member '%s' in that type", c->tok.id->name);
            c1_next(c);
            break;
        }
        if(m->bits >= 0) c1_error(c, "offsetof of a bit-field");
        c1_next(c);
        total += off;
        ty = m->ty;
        while(c->tok.kind == '[') {
            c1_next(c);
            if(ty->kind != TY_ARRAY) {
                c1_error(c, "offsetof: an index into something that is not an array");
                break;
            }
            if(c1_const_int(c, &v)) {
                if(v < 0 || v > MAX_OBJECT) {
                    c1_error(c, "offsetof: an index no object has");
                    v = 0;
                }
                total += v * c1_size(ty->base);
                if(total > MAX_OBJECT) {
                    c1_error(c, "offsetof: an offset no object has");
                    total = 0;
                }
            }
            c1_expect(c, ']');
            ty = ty->base;
        }
        if(!c1_accept(c, '.')) break;
    }
    c1_expect(c, ')');
    return c1_icon(c, c->basic[TY_UINT], total);
}

static struct node *compound_literal(struct cc *c, struct type *ty) {
    struct init *init, *i;
    struct sym *s;
    struct node *n;
    int need = 0, height = 0;

    if(ty->kind == TY_FUNC || ty->kind == TY_VOID || (c1_size(ty) < 0 && ty->kind != TY_ARRAY)) {
        c1_error(c, "a compound literal of a type that has no objects");
        ty = c->basic[TY_INT];
    }
    init = c1_initializer(c, &ty);
    s = c1_anon_object(c, ty);
    if(!c->fn) {                                /* at file scope it is an object like any other */
        c1_emit_object(c, s, init);
        n = c1_node(c, N_VAR, ty, NULL, NULL);
        n->sym = s;
        return n;
    }
    n = c1_node(c, N_COMPOUND, ty, NULL, NULL);
    n->sym = s;
    n->init = init;
    for(i = init; i; i = i->next) {
        if(!i->e) continue;                     /* "zeroes again": nothing to work out */
        if(i->e->fpneed > need) need = i->e->fpneed;
        if(i->e->height > height) height = i->e->height;
    }
    if(need > n->fpneed) n->fpneed = (unsigned char)need;
    n->height = (unsigned short)(height + 1);
    return n;
}

static struct node *primary(struct cc *c) {
    struct node *n;
    struct sym *s;
    struct fpv v;

    switch(c->tok.kind) {
    case T_IDENT:
        s = c->tok.id->sym;
        if(!s) {
            struct ident *id = c->tok.id;

            c1_next(c);
            if(c->tok.kind == '(') {
                struct type *ft = c1_func(c, c->basic[TY_INT]);
                int level = c->level;

                ft->oldstyle = 1;
                /* a block that has ended declared it otherwise: the file's function cannot be both */
                if(id->hidden && (id->hidden->kind != SK_FUNC || !c1_compat(id->hidden->ty, ft)))
                    c1_error(c, "'%s' is called without being declared here, and was declared with another type on line %d",
                             id->name, id->hidden->line);
                c1_warn(c, "'%s' is called without being declared: taken as a function that returns int", id->name);
                /* declared for the rest of the file, as int f(): a definition that comes later and does not go with
                   that (a float or a char parameter, which these calls pass promoted) is then refused */
                c->level = 0;
                s = c1_declare(c, id, SK_FUNC, ft);
                c->level = level;
                s->label = id->name;
                s->linkage = LINK_EXTERNAL;
                s->implicit = 1;
            }
            else {
                c1_error(c, "'%s' is not declared", id->name);
                s = c1_declare(c, id, SK_VAR, c->basic[TY_INT]);        /* said once, then it is an int */
                s->label = id->name;
            }
            n = c1_node(c, N_VAR, s->ty, NULL, NULL);
            n->sym = s;
            return n;
        }
        if(s->kind == SK_TYPEDEF) {
            c1_error(c, "'%s' is a type, where an expression is needed", c->tok.id->name);
            c1_next(c);
            return c->err;
        }
        c1_next(c);
        if(s->kind == SK_ENUM) return c1_icon(c, s->ty, s->val);
        n = c1_node(c, N_VAR, s->ty, NULL, NULL);
        n->sym = s;
        return n;
    case T_INT:
        n = c1_icon(c, c->tok.ty, c->tok.ival);
        c1_next(c);
        return n;
    case T_FLOAT:
        n = fcon(c, c->tok.ty, &c->tok.fval);
        c1_next(c);
        return n;
    case T_STR:
        return string_literal(c);
    case '(':
        c1_next(c);
        n = c1_expr(c);
        c1_expect(c, ')');
        return n;
    case K_FUNC:
        c1_next(c);
        return func_name(c);
    case K_VA_START:
        c1_next(c);
        c1_expect(c, '(');
        n = c1_assign_expr(c);
        c1_expect(c, ',');
        c1_assign_expr(c);                      /* the last named parameter: where the rest start is known anyway */
        c1_expect(c, ')');
        if(n->op == N_ERR) return n;
        if(!c->fn || !c->fn->ty->variadic) {
            c1_error(c, "va_start in a function that takes no variable arguments");
            return c->err;
        }
        if(!c1_is_lvalue(n) || n->ty->kind != TY_PTR) {
            c1_error(c, "va_start needs a va_list");
            return c->err;
        }
        return c1_node(c, N_VASTART, c->basic[TY_VOID], n, NULL);
    case K_VA_ARG:
        c1_next(c);
        return va_arg_expr(c);
    case K_VA_END:
        c1_next(c);
        c1_expect(c, '(');
        n = c1_assign_expr(c);
        c1_expect(c, ')');
        return n->op == N_ERR ? n : c1_cast(c, c->basic[TY_VOID], c1_icon(c, c->basic[TY_INT], 0), 1);
    case K_VA_COPY: {
        struct node *d, *src;

        c1_next(c);
        c1_expect(c, '(');
        d = c1_assign_expr(c);
        c1_expect(c, ',');
        src = c1_assign_expr(c);
        c1_expect(c, ')');
        return c1_cast(c, c->basic[TY_VOID], assign(c, 0, d, src), 1);
    }
    case K_OFFSETOF:
        c1_next(c);
        return offset_of(c);
    case K_HUGE_VAL: case K_INFF: case K_NANF:
        v.kind = c->tok.kind == K_NANF ? FP_NAN : FP_INF;
        v.neg = v.exp = 0;
        v.man = 0;
        n = fcon(c, c->basic[c->tok.kind == K_HUGE_VAL ? TY_DOUBLE : TY_FLOAT], &v);
        c1_next(c);
        c1_expect(c, '(');
        if(c->tok.kind == T_STR) c1_next(c);
        c1_expect(c, ')');
        return n;
    case K_ISNAN: c1_next(c); return fp_class(c, FPC_ISNAN);
    case K_ISINF: c1_next(c); return fp_class(c, FPC_ISINF);
    case K_ISFINITE: c1_next(c); return fp_class(c, FPC_ISFINITE);
    case K_ASM:
        c1_error(c, "inline assembly is not supported");
        c->stop = 1;                            /* its operands are no C: nothing after it would parse */
        return c->err;
    default: {
        char buf[8];

        if(c->tok.kind == T_IDENT || c->tok.kind >= K_AUTO)
            c1_error(c, "an expression is needed before '%s'", c->tok.id ? c->tok.id->name : "?");
        else c1_error(c, "an expression is needed before %s", c1_tok_name(c, c->tok.kind, buf));
        if(c->tok.kind != ';' && c->tok.kind != ')' && c->tok.kind != '}' && c->tok.kind != ']' && c->tok.kind != ','
           && c->tok.kind != ':')
            c1_next(c);
        return c->err;
    }
    }
}

static struct node *postfix_tail(struct cc *c, struct node *n) {
    for(;;) {
        switch(c->tok.kind) {
        case '[': {
            struct node *i;

            c1_next(c);
            i = c1_expr(c);
            c1_expect(c, ']');
            n = deref(c, binop(c, N_ADD, n, i));
            break;
        }
        case '(':
            c1_next(c);
            n = call(c, n);
            break;
        case '.': case T_ARROW: {
            int arrow = c->tok.kind == T_ARROW;

            c1_next(c);
            if(c->tok.kind != T_IDENT) {
                c1_error(c, "a member's name is needed after '%s'", arrow ? "->" : ".");
                return c->err;
            }
            if(arrow) n = deref(c, n);
            n = member(c, n, c->tok.id);
            c1_next(c);
            break;
        }
        case T_INC: case T_DEC:
            n = incdec(c, n, c->tok.kind == T_INC ? N_ADD : N_SUB, 1);
            c1_next(c);
            break;
        default:
            return n;
        }
    }
}

static struct node *size_of(struct cc *c) {
    struct type *ty;
    struct node *n;
    int size;

    if(c->tok.kind == '(' && c1_starts_type(c, c1_peek(c))) {
        c1_next(c);
        ty = c1_type_name_parse(c);
        c1_expect(c, ')');
        if(c->tok.kind == '{') ty = postfix_tail(c, compound_literal(c, ty))->ty;
    }
    else {
        n = cast_expr(c);                       /* no cast can start here: this only counts the depth */
        if(n->op == N_ERR) return n;
        if(is_bitfield(n)) c1_error(c, "sizeof a bit-field");
        ty = n->ty;
    }
    size = c1_size(ty);
    if(size < 0) {
        c1_error(c, "sizeof a type whose size is not known");
        size = 1;
    }
    return c1_icon(c, c->basic[TY_UINT], size);
}

static struct node *unary(struct cc *c) {
    struct node *n;
    int kind = c->tok.kind;

    switch(kind) {
    case T_INC: case T_DEC:
        c1_next(c);
        return incdec(c, cast_expr(c), kind == T_INC ? N_ADD : N_SUB, 0);      /* through cast_expr for its depth count */
    case '&':
        c1_next(c);
        return address(c, cast_expr(c));
    case '*':
        c1_next(c);
        return deref(c, cast_expr(c));
    case '+': case '-': case '~': case '!':
        c1_next(c);
        n = c1_rvalue(c, cast_expr(c));
        if(n->op == N_ERR) return n;
        if(kind == '!') return lnot(c, n);
        if(kind == '~' ? !c1_is_int(n->ty) : !c1_is_arith(n->ty)) {
            c1_error(c, "'%c' needs %s", kind, kind == '~' ? "an integer" : "a number");
            return c->err;
        }
        n = int_promote(c, n);
        if(kind == '+') {                                       /* the same value, and no lvalue */
            if(n->op == N_ICON || n->op == N_FCON) return n;
            return c1_node(c, N_CAST, n->ty, n, NULL);          /* not a written cast: it rounds nothing */
        }
        if(n->op == N_ICON) return c1_icon(c, n->ty, kind == '-' ? (i64)((u64)0 - (u64)n->i) : ~n->i);
        if(n->op == N_FCON) {
            struct fpv v = *n->f;
            int rounded = n->explicit_cast;

            v.neg = !v.neg;
            if(v.kind == FP_NAN) v.exp = !v.exp;        /* its sign at run time: see set_nan() in fp.c */
            n = fcon(c, n->ty, &v);
            n->explicit_cast = (unsigned char)rounded;  /* a sign changes nothing about its precision */
            return n;
        }
        return c1_node(c, kind == '-' ? N_NEG : N_COM, n->ty, n, NULL);
    case K_SIZEOF:
        c1_next(c);
        return size_of(c);
    default:
        return postfix_tail(c, primary(c));
    }
}

static struct node *cast_expr(struct cc *c) {
    struct type *ty;
    struct node *n;

    if(!c1_deeper(c)) return c->err;
    if(c->tok.kind == '(' && c1_starts_type(c, c1_peek(c))) {
        c1_next(c);
        ty = c1_type_name_parse(c);
        c1_expect(c, ')');
        if(c->tok.kind == '{') n = postfix_tail(c, compound_literal(c, ty));
        else {
            n = c1_rvalue(c, cast_expr(c));
            if(n->op != N_ERR) {
                char a[80], b[80];

                ty = c1_unqual(c, ty);
                if(ty->kind != TY_VOID && (!c1_is_scalar(ty) || !c1_is_scalar(n->ty)
                                           || (ty->kind == TY_PTR && c1_is_fp(n->ty))
                                           || (c1_is_fp(ty) && n->ty->kind == TY_PTR))) {
                    c1_error(c, "a cast that cannot be made ('%s' from '%s')", c1_type_name(ty, a, sizeof(a)),
                             c1_type_name(n->ty, b, sizeof(b)));
                    n = c->err;
                }
                else n = c1_cast(c, ty, n, 1);
            }
        }
    }
    else n = unary(c);
    c->nest--;
    return n;
}

static int binary_op(int kind, int *prec) {
    switch(kind) {
    case T_LOR: *prec = 1; return N_LOR;
    case T_LAND: *prec = 2; return N_LAND;
    case '|': *prec = 3; return N_OR;
    case '^': *prec = 4; return N_XOR;
    case '&': *prec = 5; return N_AND;
    case T_EQ: *prec = 6; return N_EQ;
    case T_NE: *prec = 6; return N_NE;
    case '<': *prec = 7; return N_LT;
    case '>': *prec = 7; return N_GT;
    case T_LE: *prec = 7; return N_LE;
    case T_GE: *prec = 7; return N_GE;
    case T_SHL: *prec = 8; return N_SHL;
    case T_SHR: *prec = 8; return N_SHR;
    case '+': *prec = 9; return N_ADD;
    case '-': *prec = 9; return N_SUB;
    case '*': *prec = 10; return N_MUL;
    case '/': *prec = 10; return N_DIV;
    case '%': *prec = 10; return N_MOD;
    default: return 0;
    }
}

/* Operators of at least min's precedence; a + b + c is a loop, so only precedence nests. */
static struct node *binary(struct cc *c, int min) {
    struct node *l = cast_expr(c), *r;
    int op, prec;

    for(;;) {
        op = binary_op(c->tok.kind, &prec);
        if(!op || prec < min) return l;
        c1_next(c);
        r = binary(c, prec + 1);
        l = binop(c, op, l, r);
    }
}

static struct node *cond_expr(struct cc *c) {
    struct node *cond = binary(c, 1), *a, *b;

    if(c->tok.kind != '?') return cond;
    c1_next(c);
    if(!c1_deeper(c)) return c->err;
    a = c1_expr(c);
    c1_expect(c, ':');
    b = cond_expr(c);
    c->nest--;
    return conditional(c, cond, a, b);
}

struct node *c1_assign_expr(struct cc *c) {
    struct node *l = cond_expr(c), *r;
    int op;

    switch(c->tok.kind) {
    case '=': op = 0; break;
    case T_ADDEQ: op = N_ADD; break;
    case T_SUBEQ: op = N_SUB; break;
    case T_MULEQ: op = N_MUL; break;
    case T_DIVEQ: op = N_DIV; break;
    case T_MODEQ: op = N_MOD; break;
    case T_ANDEQ: op = N_AND; break;
    case T_OREQ: op = N_OR; break;
    case T_XOREQ: op = N_XOR; break;
    case T_SHLEQ: op = N_SHL; break;
    case T_SHREQ: op = N_SHR; break;
    default: return l;
    }
    c1_next(c);
    if(!c1_deeper(c)) return c->err;
    r = c1_assign_expr(c);
    c->nest--;
    return assign(c, op, l, r);
}

struct node *c1_expr(struct cc *c) {
    struct node *n = c1_assign_expr(c), *r;

    while(c->tok.kind == ',') {
        c1_next(c);
        r = c1_rvalue(c, c1_assign_expr(c));
        n = c1_node(c, N_COMMA, r->ty, c1_rvalue(c, n), r);
    }
    return n;
}

int c1_const_int(struct cc *c, i64 *v) {
    return c1_const_int_or(c, v, "a constant integer expression is needed here");
}

/* The same, with the message for an expression that is no constant. */
int c1_const_int_or(struct cc *c, i64 *v, const char *otherwise) {
    struct node *n = cond_expr(c);
    struct sval sv;

    *v = 0;
    if(n->op == N_ERR) return 0;
    if(n->op == N_ICON && c1_is_int(n->ty)) {
        *v = n->i;
        return 1;
    }
    if(c1_is_int(n->ty) && c1_static_value(c, n, &sv) && !sv.label && !sv.lab && !sv.is_fp) {
        *v = c1_wrap(n->ty, sv.i);              /* an offsetof written out by hand */
        return 1;
    }
    c1_error(c, "%s", otherwise);
    return 0;
}
