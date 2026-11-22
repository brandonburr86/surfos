/*
SurfOS C toolchain: the value of an #if
----------------------
File: expr.c    Date: 11/22/26
----------------------
The line of an #if or #elif, after defined was answered and the macros replaced, is an integer
constant expression in the widest integer type (C99 6.10.1): 64 bits here, on every host, signed
unless an operand is unsigned. A name that is left is 0. Operands that are not evaluated (the
right side of 0 && x, the branch of ?: not taken) are still read, but may divide by zero.

All the arithmetic is done on unsigned 64-bit values and the sign looked at where it matters, so
nothing here overflows in C's sense or depends on the host's rules for negative numbers. Division
is done a bit at a time: a program of SurfOS links no library that divides 64 bits by 64.
*/

#include <string.h>
#include "cpp.h"

#define SIGN    ((unsigned long long)1 << 63)
#define ALL     (~(unsigned long long)0)

struct val {
    unsigned long long v;
    int uns;
};

struct ex {
    struct cpp *c;
    struct tok *t;                      /* the next token */
    int line;
    int depth;
    int bad;                            /* said what is wrong: the value is nothing */
};

static void ex_comma(struct ex *e, struct val *r, int live);

static void ex_fail(struct ex *e, const char *what, const char *arg) {
    if(!e->bad && !e->c->nomem && !e->c->stop)
        cpp_say(e->c, TC_ERROR, e->line, "#if: %s%s%.40s%s", what, arg ? " \"" : "", arg ? arg : "", arg ? "\"" : "");
    e->bad = 1;
}

/* n / d, and n % d in *rem. d is not 0. */
static unsigned long long divide(unsigned long long n, unsigned long long d, unsigned long long *rem) {
    unsigned long long q = 0, r = 0, carry;
    int i;

    for(i = 63; i >= 0; i--) {
        carry = r >> 63;
        r = (r << 1) | ((n >> i) & 1);
        if(carry || r >= d) {
            r -= d;
            q |= (unsigned long long)1 << i;
        }
    }
    *rem = r;
    return q;
}

static int digit_of(int ch) {
    if(ch >= '0' && ch <= '9') return ch - '0';
    if(ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    if(ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    return 99;
}

/* An integer constant: decimal, octal or hexadecimal, with u, l and ll. */
static void number(struct ex *e, const struct tok *t, struct val *r) {
    const char *s = t->s;
    size_t n = t->n, i = 0;
    unsigned long long v = 0, top, rem;
    int base = 10, d, u = 0;

    if(n > 1 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        base = 16;
        i = 2;
    } else if(s[0] == '0') base = 8;
    for(; i < n; i++) {
        d = digit_of((unsigned char)s[i]);
        if(d >= base) break;
        top = divide(ALL - (unsigned)d, (unsigned)base, &rem);
        if(v > top) {
            ex_fail(e, "this number is too large:", s);
            return;
        }
        v = v * (unsigned)base + (unsigned)d;
    }
    if(base == 16 && i == 2) i = n + 1;                 /* 0x and no digit */
    if(i < n && (s[i] == 'u' || s[i] == 'U')) {
        u = 1;
        i++;
    }
    if(i < n && (s[i] == 'l' || s[i] == 'L')) {
        i++;
        if(i < n && s[i] == s[i - 1]) i++;
    }
    if(i < n && !u && (s[i] == 'u' || s[i] == 'U')) {
        u = 1;
        i++;
    }
    if(i != n) {
        if(memchr(s, '.', n) || (base != 16 && (memchr(s, 'e', n) || memchr(s, 'E', n))) ||
           (base == 16 && (memchr(s, 'p', n) || memchr(s, 'P', n))))
            ex_fail(e, "a floating constant cannot be used:", s);
        else ex_fail(e, "this is not an integer constant:", s);
        return;
    }
    if(!u && (v & SIGN)) {                              /* it fits no signed type */
        if(base == 10 && !e->c->nomem && !e->c->stop)
            cpp_say(e->c, TC_WARNING, e->line, "#if: %.40s is so large that it is unsigned", s);
        u = 1;
    }
    r->v = v;
    r->uns = u;
}

/* A character constant: an int, as the compiler has it (char is signed; 'ab' is 'a' * 256 + 'b'). */
static void character(struct ex *e, const struct tok *t, struct val *r) {
    const char *p = t->s, *end = t->s + t->n - 1;
    unsigned long long v = 0, ch;
    int wide = 0, count = 0, i, d;

    if(*p == 'L') {
        wide = 1;
        p++;
    }
    for(p++; p < end; count++) {
        ch = (unsigned char)*p++;
        if(ch == '\\' && p < end) {
            ch = (unsigned char)*p++;
            switch((int)ch) {
            case 'a': ch = 7; break;
            case 'b': ch = 8; break;
            case 'f': ch = 12; break;
            case 'n': ch = 10; break;
            case 'r': ch = 13; break;
            case 't': ch = 9; break;
            case 'v': ch = 11; break;
            case '\\': case '\'': case '"': case '?': break;
            case 'x':
                if(p >= end || digit_of((unsigned char)*p) > 15) {
                    ex_fail(e, "\\x needs hexadecimal digits after it:", t->s);
                    return;
                }
                for(ch = 0; p < end && (d = digit_of((unsigned char)*p)) < 16; p++) ch = (ch << 4) | (unsigned)d;
                break;
            default:
                if(ch < '0' || ch > '7') {
                    ex_fail(e, "unknown escape in", t->s);
                    return;
                }
                ch -= '0';
                for(i = 0; i < 2 && p < end && *p >= '0' && *p <= '7'; i++, p++) ch = (ch << 3) | (unsigned)(*p - '0');
                break;
            }
        }
        v = wide ? ch : (v << 8) | (ch & 0xff);
    }
    if(count == 0) {
        ex_fail(e, "an empty character constant", NULL);
        return;
    }
    if(count == 1 && !wide) {
        if(v & 0x80) v |= ALL << 8;
    } else {
        v &= 0xfffffffful;
        if(v & 0x80000000ul) v |= ALL << 32;
    }
    r->v = v;
    r->uns = 0;
}

static int less(const struct val *a, const struct val *b, int uns) {
    int na = !uns && (a->v & SIGN) != 0, nb = !uns && (b->v & SIGN) != 0;

    if(na != nb) return na;
    return a->v < b->v;
}

/* a op b into a. live: the value will be used, so a division by zero is the user's mistake. */
static void apply(struct ex *e, int op, struct val *a, const struct val *b, int live) {
    int uns = a->uns || b->uns, na, nb, left;
    unsigned long long x = a->v, y = b->v, q, rem;

    switch(op) {
    case P_STAR: x *= y; break;
    case P_PLUS: x += y; break;
    case P_MINUS: x -= y; break;
    case P_AND: x &= y; break;
    case P_XOR: x ^= y; break;
    case P_OR: x |= y; break;
    case P_SLASH:
    case P_PERCENT:
        if(y == 0) {
            if(live) ex_fail(e, "division by zero", NULL);
            x = 0;
            break;
        }
        na = !uns && (x & SIGN) != 0;
        nb = !uns && (y & SIGN) != 0;
        if(na) x = 0 - x;
        if(nb) y = 0 - y;
        q = divide(x, y, &rem);
        if(op == P_SLASH) x = na != nb ? 0 - q : q;
        else x = na ? 0 - rem : rem;
        break;
    case P_SHL:
    case P_SHR:
        uns = a->uns;                                   /* a shift has the type of what is shifted */
        left = op == P_SHL;
        if(!b->uns && (y & SIGN)) {                     /* by a negative count: the other way */
            y = 0 - y;
            left = !left;
        }
        if(left) x = y >= 64 ? 0 : x << (int)y;
        else if(!uns && (x & SIGN)) x = y >= 64 ? ALL : y == 0 ? x : (x >> (int)y) | (ALL << (64 - (int)y));
        else x = y >= 64 ? 0 : x >> (int)y;
        break;
    case P_LT: x = (unsigned)less(a, b, uns); uns = 0; break;
    case P_GT: x = (unsigned)less(b, a, uns); uns = 0; break;
    case P_LE: x = (unsigned)!less(b, a, uns); uns = 0; break;
    case P_GE: x = (unsigned)!less(a, b, uns); uns = 0; break;
    case P_EQ: x = x == y; uns = 0; break;
    case P_NE: x = x != y; uns = 0; break;
    default: break;
    }
    a->v = x;
    a->uns = uns;
}

/* How tightly a binary operator binds; 0: not one. */
static int binds(const struct tok *t) {
    if(!t || t->kind != T_PUNCT) return 0;
    switch(t->punct) {
    case P_STAR: case P_SLASH: case P_PERCENT: return 10;
    case P_PLUS: case P_MINUS: return 9;
    case P_SHL: case P_SHR: return 8;
    case P_LT: case P_GT: case P_LE: case P_GE: return 7;
    case P_EQ: case P_NE: return 6;
    case P_AND: return 5;
    case P_XOR: return 4;
    case P_OR: return 3;
    case P_ANDAND: return 2;
    case P_OROR: return 1;
    default: return 0;
    }
}

static void ex_unary(struct ex *e, struct val *r, int live) {
    struct tok *t = e->t;

    r->v = 0;
    r->uns = 0;
    if(e->bad) return;
    if(++e->depth > CPP_NEST_MAX) ex_fail(e, "the expression is nested too deeply", NULL);
    else if(!t) ex_fail(e, "the expression ends early", NULL);
    else if(t->kind == T_PUNCT) {
        e->t = t->next;
        switch(t->punct) {
        case P_LPAREN:
            ex_comma(e, r, live);
            if(e->bad) break;
            if(cpp_is(e->t, P_RPAREN)) e->t = e->t->next;
            else ex_fail(e, "a ) is missing", NULL);
            break;
        case P_PLUS:
            ex_unary(e, r, live);
            break;
        case P_MINUS:
            ex_unary(e, r, live);
            r->v = 0 - r->v;
            break;
        case P_TILDE:
            ex_unary(e, r, live);
            r->v = ~r->v;
            break;
        case P_NOT:
            ex_unary(e, r, live);
            r->v = !r->v;
            r->uns = 0;
            break;
        default:
            ex_fail(e, "unexpected", t->s);
            break;
        }
    } else if(t->kind == T_NUMBER) {
        number(e, t, r);
        e->t = t->next;
    } else if(t->kind == T_CHAR) {
        character(e, t, r);
        e->t = t->next;
    } else if(t->kind == T_IDENT) e->t = t->next;        /* a name that is left is 0 */
    else ex_fail(e, "this cannot be used:", t->s);
    e->depth--;
}

/* The operators that bind at least as tightly as min, left to right. */
static void ex_binary(struct ex *e, struct val *r, int min, int live) {
    struct val b;
    int p, op;

    ex_unary(e, r, live);
    while(!e->bad && (p = binds(e->t)) >= min) {
        op = e->t->punct;
        e->t = e->t->next;
        if(op == P_ANDAND) {
            ex_binary(e, &b, p + 1, live && r->v != 0);
            r->v = r->v && b.v;
            r->uns = 0;
        } else if(op == P_OROR) {
            ex_binary(e, &b, p + 1, live && r->v == 0);
            r->v = r->v || b.v;
            r->uns = 0;
        } else {
            ex_binary(e, &b, p + 1, live);
            apply(e, op, r, &b, live);
        }
    }
}

static void ex_cond(struct ex *e, struct val *r, int live) {
    struct val a, b;

    ex_binary(e, r, 1, live);
    if(e->bad || !cpp_is(e->t, P_QUESTION)) return;
    e->t = e->t->next;
    if(++e->depth > CPP_NEST_MAX) {
        ex_fail(e, "the expression is nested too deeply", NULL);
        return;
    }
    ex_comma(e, &a, live && r->v != 0);
    if(!e->bad && !cpp_is(e->t, P_COLON)) ex_fail(e, "a : is missing after ?", NULL);
    if(e->bad) return;
    e->t = e->t->next;
    ex_cond(e, &b, live && r->v == 0);
    e->depth--;
    r->v = r->v ? a.v : b.v;
    r->uns = a.uns || b.uns;
}

static void ex_comma(struct ex *e, struct val *r, int live) {
    ex_cond(e, r, live);
    while(!e->bad && cpp_is(e->t, P_COMMA)) {
        e->t = e->t->next;
        ex_cond(e, r, live);
    }
}

/* 1 when the tokens of list, an #if's line with its macros replaced, are a true expression. */
int cpp_eval(struct cpp *c, struct tok *list, int line) {
    struct val v;
    struct ex e;

    e.c = c;
    e.t = list;
    e.line = line;
    e.depth = 0;
    e.bad = 0;
    ex_comma(&e, &v, 1);
    if(!e.bad && e.t) ex_fail(&e, "unexpected", e.t->s);
    return !e.bad && v.v != 0;
}
