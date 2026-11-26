/*
SurfOS C toolchain: the assembler
----------------------
File: expr.c    Date: 11/22/26
----------------------
An expression comes out as add - sub + number, where add and sub are symbols or nothing: enough
for a symbol plus or minus a number and for the difference of two labels, which is all an object
file can hold. Numbers are worked out in 64 bits with GNU as's three levels, which are not C's:

    * / % << >>     bind tightest
    | & ^
    + -             loosest

so 1+2<<3 is 17. Only + and - take a symbol. A symbol that .set gave a number counts as that
number at once, so that it picks the short form of an instruction as a written number would.

Parentheses and signs nest to AS_DEPTH_MAX and no further: the text drives this recursion.
*/

#include <string.h>
#include "as.h"

struct ex {
    struct as *a;
    const char *p;
    int depth;
};

static int level(struct ex *x, struct as_expr *e, int prec);

static int digit_of(int c) {
    if(c >= '0' && c <= '9') return c - '0';
    if(c >= 'a' && c <= 'f') return c - 'a' + 10;
    if(c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 99;
}

/* n / d and what is left, by shifting and subtracting. C's own 64-bit division is a call into the compiler's
   run-time library on the i386, which a SurfOS program built by GCC does not link; the assembler does without. */
static as_uval udivmod(as_uval n, as_uval d, as_uval *rem) {
    as_uval q = 0, r = 0;
    int i;

    for(i = 63; i >= 0; i--) {
        r = (r << 1) | ((n >> i) & 1);
        if(r >= d) {
            r -= d;
            q |= (as_uval)1 << i;
        }
    }
    *rem = r;
    return q;
}

/* l / r or l % r as C has them: towards zero, the remainder with l's sign. r is not 0. */
static as_val divide(as_val l, as_val r, int want_rem) {
    as_uval n = l < 0 ? 0 - (as_uval)l : (as_uval)l, d = r < 0 ? 0 - (as_uval)r : (as_uval)r, q, rem;

    q = udivmod(n, d, &rem);
    if(want_rem) return l < 0 ? (as_val)(0 - rem) : (as_val)rem;
    return (l < 0) != (r < 0) ? (as_val)(0 - q) : (as_val)q;
}

/* A number at x->p, or a numeric label's use (1b, 1f). */
static int number(struct ex *x, struct as_expr *e) {
    const char *p = x->p, *q;
    as_uval v = 0;
    int base = 10, d, any = 0;

    for(q = p; *q >= '0' && *q <= '9'; q++) ;
    if((*q == 'b' || *q == 'f') && !as_isname((unsigned char)q[1])) {
        as_val n = 0;

        for(; p < q; p++)
            if(n < 1000000000) n = n * 10 + (*p - '0');
        e->add = as_num_ref(x->a, n, *q == 'f');
        if(!e->add) return -1;
        e->add->used = 1;
        x->p = q + 1;
        return 0;
    }
    if(p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) { base = 16; p += 2; }
    else if(p[0] == '0' && (p[1] == 'b' || p[1] == 'B')) { base = 2; p += 2; }
    else if(p[0] == '0') base = 8;
    for(;; p++) {
        d = digit_of((unsigned char)*p);
        if(d >= base) break;
        any = 1;
        if(base == 10) {
            if(v > 0x1999999999999999ull || (v == 0x1999999999999999ull && d > 5)) goto large;
            v = v * 10 + (as_uval)d;
        }
        else {
            int shift = base == 16 ? 4 : base == 8 ? 3 : 1;

            if(v >> (64 - shift)) goto large;
            v = (v << shift) | (as_uval)d;
        }
    }
    if(!any || as_isname((unsigned char)*p)) {
        as_err(x->a, "a number is not written this way: `%.20s'", x->p);
        return -1;
    }
    e->val = (as_val)v;
    x->p = p;
    return 0;
large:
    as_err(x->a, "a number over 64 bits");
    return -1;
}

/* 'c, with C's escapes; a closing quote is taken when there is one */
static int character(struct ex *x, struct as_expr *e) {
    const char *p = x->p + 1;
    int c = (unsigned char)*p;

    if(!c) { as_err(x->a, "a quote with no character after it"); return -1; }
    p++;
    if(c == '\\' && *p) {
        c = (unsigned char)*p++;
        switch(c) {
        case 'n': c = '\n'; break;
        case 't': c = '\t'; break;
        case 'r': c = '\r'; break;
        case 'b': c = '\b'; break;
        case 'f': c = '\f'; break;
        case '0': c = 0; break;
        default: break;                         /* \\ \' \" and anything else: itself */
        }
    }
    if(*p == '\'') p++;
    e->val = c;
    x->p = p;
    return 0;
}

static int primary(struct ex *x, struct as_expr *e) {
    struct as *a = x->a;
    const char *p = x->p = as_skip(x->p), *s;
    struct as_sym *sym;
    int c = (unsigned char)*p;

    e->add = e->sub = NULL;
    e->val = 0;
    if(c == '(') {
        x->p = p + 1;
        if(level(x, e, 0)) return -1;
        x->p = as_skip(x->p);
        if(*x->p != ')') { as_err(a, "a `)' is missing"); return -1; }
        x->p++;
        return 0;
    }
    if(c >= '0' && c <= '9') return number(x, e);
    if(c == '\'') return character(x, e);
    if(as_isname0(c)) {
        for(s = p; as_isname((unsigned char)*p); p++) ;
        if(*p == '@') {
            as_err(a, "`%.*s@...': position independent code is not supported", (int)(p - s > 40 ? 40 : p - s), s);
            return -1;
        }
        x->p = p;
        if(p - s == 1 && *s == '.') sym = as_sym_here(a);       /* the address of this statement */
        else sym = as_sym_get(a, s, (size_t)(p - s));
        if(!sym) return -1;
        sym->used = 1;
        if(sym->sec == SEC_ABS && !sym->equ) e->val = sym->value;
        else {
            e->add = sym;
            sym->held = 1;
        }
        return 0;
    }
    if(c > ' ' && c < 127) as_err(a, "a number or a symbol should stand where `%c' does", c);
    else if(!c) as_err(a, "a number or a symbol is missing");
    else as_err(a, "a number or a symbol should stand where the byte 0x%02x does", c);
    return -1;
}

static int numbers_only(struct ex *x, const struct as_expr *l, const struct as_expr *r, const char *op) {
    if(l->add || l->sub || (r && (r->add || r->sub))) {
        as_err(x->a, "`%s' takes numbers, not symbols", op);
        return -1;
    }
    return 0;
}

static int unary(struct ex *x, struct as_expr *e) {
    const char *p = x->p = as_skip(x->p);
    struct as_sym *t;
    int c = *p, r;

    if(c != '-' && c != '~' && c != '+') return primary(x, e);
    if(++x->depth > AS_DEPTH_MAX) { as_err(x->a, "an expression nested too deeply"); return -1; }
    x->p = p + 1;
    r = unary(x, e);
    x->depth--;
    if(r) return -1;
    if(c == '-') {
        t = e->add;
        e->add = e->sub;
        e->sub = t;
        e->val = (as_val)(0 - (as_uval)e->val);
    }
    else if(c == '~') {
        if(numbers_only(x, e, NULL, "~")) return -1;
        e->val = ~e->val;
    }
    return 0;
}

/* l + r, or l - r */
static int add(struct ex *x, struct as_expr *l, const struct as_expr *r, int minus) {
    struct as_sym *radd = minus ? r->sub : r->add, *rsub = minus ? r->add : r->sub;
    as_uval rv = minus ? 0 - (as_uval)r->val : (as_uval)r->val;

    if(radd) {
        if(l->sub == radd) l->sub = NULL;               /* a - a */
        else if(l->add) { as_err(x->a, "two symbols cannot be added"); return -1; }
        else l->add = radd;
    }
    if(rsub) {
        if(l->add == rsub) l->add = NULL;
        else if(l->sub) { as_err(x->a, "two symbols cannot be subtracted from one"); return -1; }
        else l->sub = rsub;
    }
    l->val = (as_val)((as_uval)l->val + rv);
    return 0;
}

/* The operator of level prec at p: its length and its number, or 0. */
static int oper(const char *p, int prec, int *op) {
    *op = *p;
    if(prec == 0) return *p == '+' || *p == '-';
    if(prec == 1) return *p == '|' || *p == '&' || *p == '^';
    if(*p == '*' || *p == '/' || *p == '%') return 1;
    if((*p == '<' || *p == '>') && p[1] == *p) return 2;
    return 0;
}

static int level(struct ex *x, struct as_expr *e, int prec) {
    struct as_expr r;
    as_val v;
    int op, n;

    if(prec == 3) return unary(x, e);
    if(prec == 0 && ++x->depth > AS_DEPTH_MAX) { as_err(x->a, "an expression nested too deeply"); return -1; }
    if(level(x, e, prec + 1)) return -1;
    for(;;) {
        x->p = as_skip(x->p);
        n = oper(x->p, prec, &op);
        if(!n) break;
        x->p += n;
        if(level(x, &r, prec + 1)) return -1;
        if(op == '+' || op == '-') {
            if(add(x, e, &r, op == '-')) return -1;
            continue;
        }
        if(numbers_only(x, e, &r, op == '<' ? "<<" : op == '>' ? ">>" : op == '*' ? "*" : op == '/' ? "/" :
                        op == '%' ? "%" : op == '|' ? "|" : op == '&' ? "&" : "^")) return -1;
        v = e->val;
        switch(op) {
        case '*': v = (as_val)((as_uval)v * (as_uval)r.val); break;
        case '/':
        case '%':
            if(!r.val) { as_err(x->a, "division by zero"); return -1; }
            v = divide(v, r.val, op == '%');
            break;
        case '<': v = r.val < 0 || r.val > 63 ? 0 : (as_val)((as_uval)v << (int)r.val); break;
        case '>': v = r.val < 0 || r.val > 63 ? 0 : (as_val)((as_uval)v >> (int)r.val); break;
        case '|': v |= r.val; break;
        case '&': v &= r.val; break;
        default: v ^= r.val; break;
        }
        e->val = v;
    }
    if(prec == 0) x->depth--;
    return 0;
}

int as_expr(struct as *a, const char **pp, struct as_expr *e) {
    struct ex x;

    x.a = a;
    x.p = *pp;
    x.depth = 0;
    if(level(&x, e, 0)) return -1;
    *pp = x.p;
    return 0;
}

int as_expr_abs(struct as *a, const char **pp, as_val *v) {
    struct as_expr e;

    if(as_expr(a, pp, &e)) return -1;
    if(e.add || e.sub) {
        as_err(a, "a number is needed here, not a symbol's address");
        return -1;
    }
    *v = e.val;
    return 0;
}
