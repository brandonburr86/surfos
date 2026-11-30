/*
SurfOS C toolchain: cc1's types
----------------------
File: type.c    Date: 11/22/26
----------------------
Sizes, alignment and the layout of structures are GCC's for i386 (the System V ABI), because
objects of both compilers are linked together: int, long and pointers are 4 bytes; long long and
double are 8 bytes and aligned to 4; long double is the x87's 10 bytes in 12; char is signed; an
enum without a negative value is unsigned int.

Bit-fields are laid out as the ABI says: from the lowest bit up, never across a boundary of the
declared type's alignment unless the type is as large as what is left, a named one giving the
structure its type's alignment, a width of 0 moving to the next boundary. One is read and written
through the unit of its declared type that holds it. In a packed structure a bit-field starts at the
very next bit, as GCC packs it (a width of 0 still moves to its type's boundary), and is reached
through the one to five bytes that hold it.

A type is never changed once made, but for the size of a struct, union or enum, which lives in
its tag and arrives when the definition does. A size is worked out when asked for.
*/

#include "cc1.h"

static struct type *new_type(struct cc *c, int kind) {
    struct type *t = c1_alloc(c, sizeof(*t));

    t->kind = kind;
    t->len = -1;
    return t;
}

void c1_types_init(struct cc *c) {
    int k;

    for(k = TY_VOID; k <= TY_LDOUBLE; k++) c->basic[k] = new_type(c, k);
    c->ty_charptr = c1_ptr(c, c->basic[TY_CHAR]);
    c->ty_voidptr = c1_ptr(c, c->basic[TY_VOID]);
}

struct type *c1_ptr(struct cc *c, struct type *base) {
    struct type *t = new_type(c, TY_PTR);

    t->base = base;
    t->depth = base->depth + 1;
    return t;
}

struct type *c1_array(struct cc *c, struct type *base, int len) {
    struct type *t = new_type(c, TY_ARRAY);

    t->base = base;
    t->len = len;
    t->depth = base->depth + 1;
    return t;
}

struct type *c1_func(struct cc *c, struct type *ret) {
    struct type *t = new_type(c, TY_FUNC);

    t->base = ret;
    t->depth = ret->depth + 1;
    return t;
}

/* A qualifier on an array is its elements'. */
struct type *c1_qual(struct cc *c, struct type *t, int qual) {
    struct type *q;

    if(!qual) return t;
    if(t->kind == TY_ARRAY) {
        struct type *base = c1_qual(c, t->base, qual);

        return base == t->base ? t : c1_array(c, base, t->len);
    }
    if((t->qual | qual) == t->qual) return t;
    q = new_type(c, t->kind);
    *q = *t;
    q->qual |= qual;
    return q;
}

struct type *c1_unqual(struct cc *c, struct type *t) {
    struct type *q;

    if(!t->qual) return t;
    if(t->kind <= TY_LDOUBLE && !t->align) return c->basic[t->kind];
    q = new_type(c, t->kind);
    *q = *t;
    q->qual = 0;
    return q;
}

/* A typedef with __attribute__((aligned(n))) names the same type with another alignment: where an object of it
   goes, and what it does to a structure it is a member of. Its size stays. */
struct type *c1_aligned(struct cc *c, struct type *t, int align) {
    struct type *q = new_type(c, t->kind);

    *q = *t;
    q->align = align;
    return q;
}

/* How many types c1_size(), c1_align() and the compatibility check have looked at: for the tests, which hold
   the work on a deeply derived type to a bound (as tc_alloc_live is there for them in tcbuf.c). */
long c1_steps;

int c1_size(struct type *t) {
    c1_steps++;
    switch(t->kind) {
    case TY_BOOL: case TY_CHAR: case TY_SCHAR: case TY_UCHAR: return 1;
    case TY_SHORT: case TY_USHORT: return 2;
    case TY_INT: case TY_UINT: case TY_LONG: case TY_ULONG: case TY_FLOAT: case TY_PTR: return 4;
    case TY_ENUM: return t->tag->complete ? 4 : -1;
    case TY_LLONG: case TY_ULLONG: case TY_DOUBLE: return 8;
    case TY_LDOUBLE: return 12;
    case TY_ARRAY: {
        /* an array of arrays is as deep as its declarator, which the parser bounds */
        int n = c1_size(t->base);
        i64 total = (i64)t->len * n;

        if(t->len < 0 || n < 0) return -1;
        return total > MAX_OBJECT ? MAX_OBJECT : (int)total;   /* the declaration was refused; no size overflows */
    }
    case TY_STRUCT: case TY_UNION: return t->tag->complete ? t->tag->size : -1;
    default: return -1;
    }
}

int c1_align(struct type *t) {
    c1_steps++;
    if(t->align) return t->align;
    switch(t->kind) {
    case TY_BOOL: case TY_CHAR: case TY_SCHAR: case TY_UCHAR: return 1;
    case TY_SHORT: case TY_USHORT: return 2;
    case TY_ARRAY: return c1_align(t->base);
    case TY_STRUCT: case TY_UNION: return t->tag->complete ? t->tag->align : 1;
    default: return 4;
    }
}

int c1_is_int(struct type *t) {
    return (t->kind >= TY_BOOL && t->kind <= TY_ULLONG) || t->kind == TY_ENUM;
}

int c1_is_fp(struct type *t) {
    return t->kind >= TY_FLOAT && t->kind <= TY_LDOUBLE;
}

int c1_is_arith(struct type *t) {
    return c1_is_int(t) || c1_is_fp(t);
}

int c1_is_scalar(struct type *t) {
    return c1_is_arith(t) || t->kind == TY_PTR;
}

int c1_is_agg(struct type *t) {
    return t->kind == TY_STRUCT || t->kind == TY_UNION;
}

int c1_is_unsigned(struct type *t) {
    switch(t->kind) {
    case TY_BOOL: case TY_UCHAR: case TY_USHORT: case TY_UINT: case TY_ULONG: case TY_ULLONG: case TY_PTR: return 1;
    case TY_ENUM: return t->tag->is_unsigned;
    default: return 0;
    }
}

int c1_is_64(struct type *t) {
    return t->kind == TY_LLONG || t->kind == TY_ULLONG;
}

int c1_is_complete(struct type *t) {
    return c1_size(t) >= 0;
}

int c1_prec(struct type *t) {
    return t->kind == TY_FLOAT ? PREC_FLOAT : t->kind == TY_DOUBLE ? PREC_DOUBLE : PREC_LDOUBLE;
}

/* the integer type an enum is laid out as, for compatibility */
static int enum_kind(struct type *t) {
    return t->tag->is_unsigned ? TY_UINT : TY_INT;
}

static int compat(struct type *a, struct type *b, int quals, int depth);

/* A prototype's parameter p against the parameter o of an old-style definition, which arrives as the default
   promotions leave it: p must be compatible with what they make of o (C99 6.7.5.3p15). */
static int promoted_compat(struct type *p, struct type *o, int depth) {
    int k = o ? o->kind : TY_INT;

    if(k == TY_FLOAT) return p->kind == TY_DOUBLE;
    if(k >= TY_BOOL && k <= TY_USHORT)
        return p->kind == TY_INT || (p->kind == TY_ENUM && p->tag->complete && enum_kind(p) == TY_INT);
    return o ? compat(p, o, 0, depth + 1) : p->kind == TY_INT;
}

int c1_promoted_compat(struct type *p, struct type *o) {
    return promoted_compat(p, o, 0);
}

static int compat(struct type *a, struct type *b, int quals, int depth) {
    int i;

    c1_steps++;
    if(a == b) return 1;
    if(quals && a->qual != b->qual) return 0;
    if(depth > MAX_NEST) return 1;              /* deeper than any declarator the parser reads */
    if(a->kind != b->kind) {
        if(a->kind == TY_ENUM && a->tag->complete) return b->kind == enum_kind(a);
        if(b->kind == TY_ENUM && b->tag->complete) return a->kind == enum_kind(b);
        return 0;
    }
    switch(a->kind) {
    case TY_PTR:
        return compat(a->base, b->base, 1, depth + 1);
    case TY_ARRAY:
        if(a->len >= 0 && b->len >= 0 && a->len != b->len) return 0;
        return compat(a->base, b->base, 1, depth + 1);
    case TY_FUNC:
        if(!compat(a->base, b->base, 0, depth + 1)) return 0;
        if(a->oldstyle || b->oldstyle) {
            struct type *proto = a->oldstyle ? b : a, *old = a->oldstyle ? a : b;

            if(proto->oldstyle) return 1;       /* two lists without types: nothing to hold either to */
            if(old->nparams) {
                /* an old-style definition's list against a prototype: as many, and each as the promotions make it */
                if(proto->variadic || proto->nparams != old->nparams) return 0;
                for(i = 0; i < old->nparams; i++)
                    if(!promoted_compat(proto->params[i].ty, old->params[i].ty, depth)) return 0;
                return 1;
            }
            /* f() against a prototype: every argument arrives promoted, so each parameter must be a type the
               default promotions leave alone, and there can be no "..." (C99 6.7.5.3p15) */
            if(proto->variadic) return 0;
            for(i = 0; i < proto->nparams; i++) {
                int k = proto->params[i].ty->kind;

                if(k == TY_FLOAT || (k >= TY_BOOL && k <= TY_USHORT)) return 0;
            }
            return 1;
        }
        if(a->nparams != b->nparams || a->variadic != b->variadic) return 0;
        for(i = 0; i < a->nparams; i++)
            if(!compat(a->params[i].ty, b->params[i].ty, 0, depth + 1)) return 0;
        return 1;
    case TY_STRUCT: case TY_UNION: case TY_ENUM:
        return a->tag == b->tag;
    default:
        return 1;
    }
}

int c1_compat(struct type *a, struct type *b) {
    return compat(a, b, 0, 0);
}

/* What two declarations of one thing say together: the array's length, the function's parameters. */
struct type *c1_composite(struct cc *c, struct type *a, struct type *b) {
    (void)c;
    if(a->kind == TY_ARRAY && b->kind == TY_ARRAY) return a->len >= 0 ? a : b;
    if(a->kind == TY_FUNC && b->kind == TY_FUNC) return a->oldstyle ? b : a;
    return a;
}

static int rank(struct type *t) {
    switch(t->kind) {
    case TY_BOOL: return 1;
    case TY_CHAR: case TY_SCHAR: case TY_UCHAR: return 2;
    case TY_SHORT: case TY_USHORT: return 3;
    case TY_LONG: case TY_ULONG: return 5;
    case TY_LLONG: case TY_ULLONG: return 6;
    default: return 4;
    }
}

struct type *c1_promote(struct cc *c, struct type *t) {
    if(!c1_is_int(t)) return c1_unqual(c, t);
    if(t->kind == TY_ENUM) return c->basic[enum_kind(t)];
    if(rank(t) < 4) return c->basic[TY_INT];    /* int holds every value of the smaller types */
    return c->basic[t->kind];
}

struct type *c1_usual(struct cc *c, struct type *a, struct type *b) {
    struct type *s;
    int ra, rb, ua, ub;

    if(a->kind == TY_LDOUBLE || b->kind == TY_LDOUBLE) return c->basic[TY_LDOUBLE];
    if(a->kind == TY_DOUBLE || b->kind == TY_DOUBLE) return c->basic[TY_DOUBLE];
    if(a->kind == TY_FLOAT || b->kind == TY_FLOAT) return c->basic[TY_FLOAT];
    a = c1_promote(c, a);
    b = c1_promote(c, b);
    if(a->kind == b->kind) return a;
    ra = rank(a); rb = rank(b);
    ua = c1_is_unsigned(a); ub = c1_is_unsigned(b);
    if(ua == ub) return ra >= rb ? a : b;
    if(ua && ra >= rb) return a;
    if(ub && rb >= ra) return b;
    /* The signed one has the higher rank. It is the type if it holds every value of the other, as long long holds
       an unsigned int's; long is no wider than unsigned int, so there it is the signed one's unsigned twin. */
    s = ua ? b : a;
    if(c1_size(s) > c1_size(ua ? a : b)) return s;
    return c->basic[s->kind == TY_LONG ? TY_ULONG : s->kind == TY_LLONG ? TY_ULLONG : TY_UINT];
}

/* The member id of a struct or union, also through its anonymous members; *off is where it is. */
struct member *c1_member(struct cc *c, struct type *t, struct ident *id, int *off) {
    struct member *m, *in;
    int sub;

    if(!c1_is_agg(t) || !t->tag->complete) return NULL;
    for(m = t->tag->members; m; m = m->next) {
        if(m->id == id) {
            *off = m->offset;
            return m;
        }
        if(!m->id && m->bits < 0 && c1_is_agg(m->ty)) {         /* as deep as the definition was nested */
            in = c1_member(c, m->ty, id, &sub);
            if(in) {
                *off = m->offset + sub;
                return in;
            }
        }
    }
    return NULL;
}

static i64 round_up(i64 v, i64 to) {
    return (v + to - 1) / to * to;
}

/* Gives every member its place and the tag its size. The members have their types and widths. */
void c1_layout(struct cc *c, struct tag *tag, int packed, int aligned) {
    struct member *m;
    i64 bitpos = 0, size = 0, end;
    int align = 1, is_union = tag->kind == TY_UNION;

    for(m = tag->members; m; m = m->next) {
        /* packed, on the structure or on this member, takes a member's alignment down to 1; aligned(n) on the
           member then raises it to n, and never lowers it: GCC's meaning of the two */
        int tight = packed || m->packed;
        int msize = c1_size(m->ty), malign = tight ? 1 : c1_align(m->ty);

        if(m->align > malign) malign = m->align;
        if(is_union) bitpos = 0;
        if(m->bits >= 0) {
            i64 unit_bits = (i64)msize * 8, align_bits = (i64)malign * 8;

            if(m->bits == 0) {
                /* to its type's next boundary, packed or not; at the end that is where the structure ends */
                bitpos = round_up(bitpos, (i64)c1_align(m->ty) * 8);
                if(bitpos / 8 > size) size = bitpos / 8;
                continue;
            }
            if(!tight) {
                if(bitpos % align_bits + m->bits > unit_bits) bitpos = round_up(bitpos, align_bits);
                m->unit = msize;
                m->offset = (int)(bitpos / align_bits * malign);
                m->shift = (int)(bitpos % align_bits);
            }
            else {
                /* packed: at the very next bit, whatever its type; its unit is chosen below, when the size is known */
                m->unit = 0;
                m->offset = (int)(bitpos / 8);
                m->shift = (int)(bitpos % 8);
            }
            if(m->id && malign > align) align = malign;
            bitpos += m->bits;
            end = (bitpos + 7) / 8;
        }
        else {
            i64 pos = is_union ? 0 : round_up((bitpos + 7) / 8, malign);

            if(msize < 0) msize = 0;            /* a flexible array member: the parser let only that through */
            m->offset = (int)pos;
            end = pos + msize;
            bitpos = end * 8;
            if(malign > align) align = malign;
        }
        if(end > size) size = end;
        if(size > MAX_OBJECT) {
            c1_error(c, "a structure too large");
            size = 0;
            bitpos = 0;
        }
    }
    if(aligned > align) align = aligned;
    size = round_up(size, align);
    if(size > MAX_OBJECT) {
        c1_error(c, "a structure too large");
        size = align;
    }
    /* A packed bit-field is read and written through the bytes that hold it: up to five, for 32 bits that do not
       start on a byte. (Through four where three would do, the fourth could lie outside the structure.) */
    for(m = tag->members; m; m = m->next)
        if(m->bits > 0 && !m->unit) m->unit = (m->shift + m->bits + 7) / 8;
    tag->size = (int)size;
    tag->align = align;
    tag->complete = 1;
}

static void put(char *buf, size_t n, const char *s) {
    size_t len = strlen(buf), add = strlen(s);

    if(len + add + 1 > n) add = n - len - 1;
    memcpy(buf + len, s, add);
    buf[len + add] = 0;
}

/* A type for a message: enough to tell two apart, not a declaration. */
const char *c1_type_name(struct type *t, char *buf, size_t n) {
    static const char *const names[] = {
        "void", "_Bool", "char", "signed char", "unsigned char", "short", "unsigned short", "int", "unsigned int",
        "long", "unsigned long", "long long", "unsigned long long", "float", "double", "long double"
    };
    int stars = 0, depth = 0;

    buf[0] = 0;
    while((t->kind == TY_PTR || t->kind == TY_ARRAY) && depth++ < 16) {
        stars++;
        t = t->base;
    }
    if(t->qual & Q_CONST) put(buf, n, "const ");
    if(t->kind <= TY_LDOUBLE) put(buf, n, names[t->kind]);
    else if(t->kind == TY_FUNC) put(buf, n, "function");
    else {
        put(buf, n, t->kind == TY_STRUCT ? "struct " : t->kind == TY_UNION ? "union " : "enum ");
        put(buf, n, t->tag && t->tag->id ? t->tag->id->name : "(unnamed)");
    }
    if(stars) put(buf, n, " ");
    while(stars-- > 0) put(buf, n, "*");
    return buf;
}
