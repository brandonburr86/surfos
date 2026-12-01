/*
SurfOS C toolchain: cc1's declarations
----------------------
File: decl.c    Date: 11/22/26
----------------------
Declaration specifiers, declarators, struct, union and enum definitions, initialisers, and the
external declarations of a file: objects, which go to data.c, and function definitions, whose
bodies stmt.c reads and gen.c writes.

A declarator in parentheses, as in int (*f)(void), is read before what follows the parentheses is
known: it is built around an empty type that is filled in afterwards. Nothing looks into a type
before its declarator is complete; what a whole type may not be is checked then (check_type()).

An initialiser becomes a list of pieces, each an expression for one scalar (or one string, or one
whole structure) at an offset into the object. The reading follows C99 6.7.8: a stack of the
aggregates being filled says what the next expression without braces is for, and a designator
moves it. data.c writes the list as bytes for an object with static storage; gen.c stores each
piece for one in the frame.
*/

#include "cc1.h"

struct declspec {
    struct type *ty;
    int sc;                     /* 0, or K_TYPEDEF K_EXTERN K_STATIC K_AUTO K_REGISTER */
    int is_inline;
    int packed, aligned;        /* from __attribute__ */
};

static struct type *declarator(struct cc *c, struct type *base, struct ident **name, struct declspec *ds);
static struct type *named_declarator(struct cc *c, struct type *base, struct ident **name, struct declspec *ds);
static void declspecs_or_int(struct cc *c, struct declspec *ds);
static struct type *check_type(struct cc *c, struct type *t);

/* --- attributes --------------------------------------------------------------------------- */

static int attr_is(struct ident *id, const char *name) {
    const char *s = id->name;
    int len = id->len, n = (int)strlen(name);

    if(len > 4 && s[0] == '_' && s[1] == '_' && s[len - 1] == '_' && s[len - 2] == '_') {
        s += 2;
        len -= 4;
    }
    return len == n && !memcmp(s, name, (size_t)n);
}

/* __attribute__((...)), as often as it is repeated. packed and aligned are obeyed; the three that say
   nothing about the code's meaning are accepted; any other is an error. */
static void attributes(struct cc *c, struct declspec *ds) {
    while(c->tok.kind == K_ATTRIBUTE) {
        c1_next(c);
        c1_expect(c, '(');
        c1_expect(c, '(');
        while(c->tok.kind != ')' && c->tok.kind != T_EOF) {
            struct ident *id = c->tok.id;
            int depth = 0;
            i64 v = 16;

            if(!id) {
                c1_error(c, "an attribute's name is needed");
                break;
            }
            c1_next(c);
            if(attr_is(id, "packed")) {
                if(c->tok.kind == '(' && c1_peek(c)->kind != ')') c1_error(c, "the attribute 'packed' takes no argument");
                ds->packed = 1;
            }
            else if(attr_is(id, "aligned")) {
                if(c1_accept(c, '(')) {
                    c1_const_int(c, &v);
                    c1_expect(c, ')');
                }
                if(v < 1 || v > 4096 || (v & (v - 1))) c1_error(c, "an alignment must be a power of two up to 4096");
                else if(v > ds->aligned) ds->aligned = (int)v;
            }
            else if(!attr_is(id, "noreturn") && !attr_is(id, "format") && !attr_is(id, "unused"))
                c1_error(c, "the attribute '%s' is not supported", id->name);
            if(c->tok.kind == '(') {            /* arguments nobody reads: format's */
                do {
                    if(c->tok.kind == '(') depth++;
                    else if(c->tok.kind == ')') depth--;
                    c1_next(c);
                } while(depth > 0 && c->tok.kind != T_EOF);
            }
            if(!c1_accept(c, ',')) break;
        }
        c1_expect(c, ')');
        c1_expect(c, ')');
    }
}

/* packed and aligned are obeyed on a struct or union's definition and, aligned, on an object. Written anywhere
   else they would change a layout that this compiler then gets wrong: refused. */
static void no_layout(struct cc *c, struct declspec *ds, const char *where) {
    if(ds->packed) c1_error(c, "the attribute 'packed' is not supported on %s", where);
    if(ds->aligned) c1_error(c, "the attribute 'aligned' is not supported on %s", where);
    ds->packed = ds->aligned = 0;
}

/* Arguments are on the stack at multiples of 4, and where GCC puts one whose type is aligned more strictly is
   not in the ABI's text: such a parameter is refused rather than guessed. */
static void over_aligned(struct cc *c, struct type *ty, const char *what) {
    if(ty->kind != TY_ARRAY && ty->kind != TY_FUNC && ty->kind != TY_VOID && c1_align(ty) > 4)
        c1_error(c, "%s of a type aligned more strictly than 4 bytes is not supported", what);
}

/* typedef T U __attribute__((aligned(n))): U is T with the alignment n, as GCC has it. Where GCC would lower
   an alignment by it, or the type has no objects, it is refused. */
static struct type *aligned_type(struct cc *c, struct type *t, int n) {
    if(t->kind == TY_FUNC || t->kind == TY_VOID || c1_size(t) < 0) {
        c1_error(c, "the attribute 'aligned' is not supported on a typedef of a type that has no objects yet");
        return t;
    }
    if(n < c1_align(t)) {
        c1_error(c, "a typedef that lowers a type's alignment (to %d from %d) is not supported", n, c1_align(t));
        return t;
    }
    return n == c1_align(t) ? t : c1_aligned(c, t, n);
}

/* --- struct, union, enum ------------------------------------------------------------------ */

static struct tag *new_tag(struct cc *c, struct ident *id, int kind) {
    struct tag *t = c1_alloc(c, sizeof(*t));

    t->id = id;
    t->kind = kind;
    t->level = c->level;
    t->line = c->tok.line;
    t->ty = c1_alloc(c, sizeof(*t->ty));
    t->ty->kind = kind;
    t->ty->len = -1;
    t->ty->tag = t;
    if(id) {
        t->outer = id->tag;
        id->tag = t;
        t->scope_next = c->scopes[c->level].tags;
        c->scopes[c->level].tags = t;
    }
    return t;
}

static const char *kind_name(int kind) {
    return kind == TY_STRUCT ? "struct" : kind == TY_UNION ? "union" : "enum";
}

/* The tag a specifier names: the one being defined here, or one already known, or a new incomplete one. */
static struct tag *find_tag(struct cc *c, struct ident *id, int kind, int defining) {
    struct tag *t = id ? id->tag : NULL;

    if(defining || c->tok.kind == ';') {        /* "struct s;" alone also means this scope's */
        if(t && t->level != c->level) t = NULL;
    }
    if(t && t->kind != kind) {
        c1_error(c, "'%s' was declared as a %s", id->name, kind_name(t->kind));
        t = NULL;
        id = NULL;
    }
    if(t && defining && (t->complete || t->defining)) {
        c1_error(c, "'%s %s' is defined twice", kind_name(kind), id->name);
        t = NULL;
        id = NULL;
    }
    return t ? t : new_tag(c, id, kind);
}

static void struct_members(struct cc *c, struct tag *tag) {
    struct member **tail = &tag->members, *m;
    struct declspec ds;
    int serial = ++c->struct_serial, flexible = 0;

    while(c->tok.kind != '}' && c->tok.kind != T_EOF) {
        const char *before = c->p;

        if(c->tok.kind == K_STATIC_ASSERT) {
            c1_error(c, "_Static_assert inside a structure is not supported");
            c->stop = 1;
            break;
        }
        declspecs_or_int(c, &ds);
        if(ds.sc) c1_error(c, "a member has no storage class");
        if(c->tok.kind == ';') {                /* no declarator: an anonymous struct or union, or nothing */
            if(c1_is_agg(ds.ty) && !ds.ty->tag->id) {
                m = c1_alloc(c, sizeof(*m));
                m->ty = ds.ty;
                m->bits = -1;
                *tail = m;
                tail = &m->next;
            }
            else c1_error(c, "a member declaration that declares nothing");
        }
        else for(;;) {
            struct ident *name = NULL;
            struct type *ty = ds.ty;
            struct declspec ma;
            i64 width = -1;

            ma.packed = ma.aligned = 0;
            if(c->tok.kind != ':') ty = check_type(c, named_declarator(c, ds.ty, &name, &ma));
            if(c1_accept(c, ':')) {
                if(!c1_const_int(c, &width)) width = 1;
                if(!c1_is_int(ty) || c1_is_64(ty)) {
                    c1_error(c, c1_is_64(ty) ? "a bit-field of a 64-bit type is not supported"
                                             : "a bit-field must have an integer type");
                    ty = c->basic[TY_INT];
                }
                if(width < 0 || width > c1_size(ty) * 8 || (ty->kind == TY_BOOL && width > 1)) {
                    c1_error(c, "a bit-field wider than its type");
                    width = 1;
                }
                if(width == 0 && name) {
                    c1_error(c, "a bit-field of width 0 must have no name");
                    width = 1;
                }
                if(ty->align) {
                    /* GCC lays such a field out by rules of its own, which nothing here follows: refused */
                    c1_error(c, "a bit-field of a type with the attribute 'aligned' is not supported");
                    ty = c->basic[TY_INT];
                }
            }
            else if(!name) c1_error(c, "a member needs a name");
            attributes(c, &ma);
            if(flexible) c1_error(c, "a member after an array of unknown size");
            if(ty->kind == TY_FUNC) {
                c1_error(c, "a member cannot be a function");
                ty = c->basic[TY_INT];
            }
            else if(width < 0 && c1_size(ty) < 0) {
                if(ty->kind == TY_ARRAY && c1_size(ty->base) >= 0 && tag->kind == TY_STRUCT) flexible = 1;
                else {
                    c1_error(c, "a member of an incomplete type");
                    ty = c->basic[TY_INT];
                }
            }
            if(name) {
                if(name->mark == serial) c1_error(c, "the member '%s' is declared twice", name->name);
                name->mark = serial;
            }
            if(name || width >= 0) {
                m = c1_alloc(c, sizeof(*m));
                m->id = name;
                m->ty = ty;
                m->bits = (int)width;
                *tail = m;
                tail = &m->next;
                /* packed and aligned on one member, before its type or after its name: for the layout to obey */
                m->packed = ds.packed || ma.packed;
                m->align = ds.aligned > ma.aligned ? ds.aligned : ma.aligned;
                if(m->align && width >= 0) {
                    c1_error(c, "the attribute 'aligned' is not supported on a bit-field");
                    m->align = 0;
                }
            }
            if(!c1_accept(c, ',')) break;
        }
        c1_expect(c, ';');
        if(c->p == before && !c->has_ahead) c1_next(c);         /* an error that consumed nothing */
    }
}

static struct type *struct_spec(struct cc *c, int kind) {
    struct ident *id = NULL;
    struct declspec at;
    struct tag *tag;

    at.packed = at.aligned = 0;
    c1_next(c);
    attributes(c, &at);
    if(c->tok.kind == T_IDENT) {
        id = c->tok.id;
        c1_next(c);
    }
    if(c->tok.kind != '{') {
        if(!id) {
            c1_error(c, "a %s needs a name or a definition", kind_name(kind));
            return c->basic[TY_INT];
        }
        return find_tag(c, id, kind, 0)->ty;
    }
    tag = find_tag(c, id, kind, 1);
    c1_next(c);
    if(!c1_deeper(c)) return tag->ty;
    tag->defining = 1;
    struct_members(c, tag);
    c->nest--;
    c1_expect(c, '}');
    attributes(c, &at);
    tag->defining = 0;
    if(!tag->members) c1_error(c, "a %s with no members", kind_name(kind));
    c1_layout(c, tag, at.packed, at.aligned);
    return tag->ty;
}

static struct type *enum_spec(struct cc *c) {
    struct ident *id = NULL;
    struct declspec at;
    struct tag *tag;
    struct sym *s;
    i64 next = 0, v;
    int negative = 0;

    at.packed = at.aligned = 0;
    c1_next(c);
    attributes(c, &at);
    if(c->tok.kind == T_IDENT) {
        id = c->tok.id;
        c1_next(c);
    }
    if(c->tok.kind != '{') {
        no_layout(c, &at, "an enum");
        if(!id) {
            c1_error(c, "an enum needs a name or a definition");
            return c->basic[TY_INT];
        }
        return find_tag(c, id, TY_ENUM, 0)->ty;
    }
    tag = find_tag(c, id, TY_ENUM, 1);
    c1_next(c);
    while(c->tok.kind != '}' && c->tok.kind != T_EOF) {
        struct ident *name = c->tok.id;

        if(c->tok.kind != T_IDENT) {
            c1_error(c, "an enumerator's name is needed");
            break;
        }
        c1_next(c);
        v = next;
        if(c1_accept(c, '=')) c1_const_int(c, &v);
        if(v < -((i64)1 << 31) || v > 0x7fffffff) {
            /* C99 6.7.2.2: an int. GCC widens the enum instead, to a type this compiler has no enum of */
            c1_error(c, "the value of the enumerator '%s' does not fit an int", name->name);
            v = 0;
        }
        if(v < 0) negative = 1;
        if(name->sym && name->sym->level == c->level) c1_error(c, "'%s' is declared twice", name->name);
        s = c1_declare(c, name, SK_ENUM, c->basic[TY_INT]);
        s->val = v;
        next = v + 1;
        if(!c1_accept(c, ',')) break;
    }
    c1_expect(c, '}');
    attributes(c, &at);
    no_layout(c, &at, "an enum");               /* a packed enum is a char or a short to GCC */
    tag->is_unsigned = !negative;
    tag->size = tag->align = 4;
    tag->complete = 1;
    return tag->ty;
}

/* --- specifiers --------------------------------------------------------------------------- */

static int is_typedef_name(struct tok *t) {
    return t->kind == T_IDENT && t->id->sym && t->id->sym->kind == SK_TYPEDEF;
}

int c1_starts_type(struct cc *c, struct tok *t) {
    (void)c;
    switch(t->kind) {
    case K_VOID: case K_CHAR: case K_SHORT: case K_INT: case K_LONG: case K_FLOAT: case K_DOUBLE: case K_SIGNED:
    case K_UNSIGNED: case K_BOOL: case K_COMPLEX: case K_STRUCT: case K_UNION: case K_ENUM: case K_CONST:
    case K_VOLATILE: case K_RESTRICT: case K_TYPEDEF: case K_EXTERN: case K_STATIC: case K_AUTO: case K_REGISTER:
    case K_INLINE: case K_VA_LIST: case K_ATTRIBUTE:
        return 1;
    default:
        return is_typedef_name(t);
    }
}

/* Reads declaration specifiers; 0 when there were none at all. */
static int declspecs(struct cc *c, struct declspec *ds) {
    int n_void = 0, n_char = 0, n_short = 0, n_int = 0, n_long = 0, n_float = 0, n_double = 0, n_signed = 0,
        n_unsigned = 0, n_bool = 0, quals = 0, any = 0, words = 0, bad = 0, kind;
    struct type *ty = NULL;

    ds->ty = NULL;
    ds->sc = ds->is_inline = ds->packed = ds->aligned = 0;
    for(;;) {
        switch(c->tok.kind) {
        case K_TYPEDEF: case K_EXTERN: case K_STATIC: case K_AUTO: case K_REGISTER:
            if(ds->sc) c1_error(c, "more than one storage class");
            ds->sc = c->tok.kind;
            break;
        case K_INLINE: ds->is_inline = 1; break;
        case K_CONST: quals |= Q_CONST; break;
        case K_VOLATILE: quals |= Q_VOLATILE; break;
        case K_RESTRICT: quals |= Q_RESTRICT; break;
        case K_VOID: n_void++; words++; break;
        case K_CHAR: n_char++; words++; break;
        case K_SHORT: n_short++; words++; break;
        case K_INT: n_int++; words++; break;
        case K_LONG: n_long++; words++; break;
        case K_FLOAT: n_float++; words++; break;
        case K_DOUBLE: n_double++; words++; break;
        case K_SIGNED: n_signed++; words++; break;
        case K_UNSIGNED: n_unsigned++; words++; break;
        case K_BOOL: n_bool++; words++; break;
        case K_COMPLEX:
            c1_error(c, "_Complex is not supported");
            break;
        case K_VA_LIST:
            if(ty || words) bad = 1;
            ty = c->ty_charptr;
            break;
        case K_STRUCT: case K_UNION:
            if(ty || words) bad = 1;
            ty = struct_spec(c, c->tok.kind == K_STRUCT ? TY_STRUCT : TY_UNION);
            any = 1;
            continue;
        case K_ENUM:
            if(ty || words) bad = 1;
            ty = enum_spec(c);
            any = 1;
            continue;
        case K_ATTRIBUTE:
            attributes(c, ds);
            any = 1;
            continue;
        case T_IDENT:
            if(ty || words || !is_typedef_name(&c->tok)) goto done;
            ty = c->tok.id->sym->ty;
            break;
        default:
            goto done;
        }
        any = 1;
        c1_next(c);
    }
done:
    if(!any) return 0;
    if(ty) {
        if(words) bad = 1;
    }
    else if(!words) ty = NULL;                  /* only a storage class or a qualifier: the caller decides */
    else {
        if(n_void > 1 || n_char > 1 || n_short > 1 || n_int > 1 || n_long > 2 || n_float > 1 || n_double > 1
           || n_signed > 1 || n_unsigned > 1 || n_bool > 1 || (n_signed && n_unsigned)) bad = 1;
        if(n_void) { kind = TY_VOID; if(words != 1) bad = 1; }
        else if(n_bool) { kind = TY_BOOL; if(words != 1) bad = 1; }
        else if(n_float) { kind = TY_FLOAT; if(words != 1) bad = 1; }
        else if(n_double) {
            kind = n_long ? TY_LDOUBLE : TY_DOUBLE;
            if(words != 1 + n_long || n_long > 1) bad = 1;
        }
        else if(n_char) {
            kind = n_signed ? TY_SCHAR : n_unsigned ? TY_UCHAR : TY_CHAR;
            if(n_short || n_int || n_long) bad = 1;
        }
        else if(n_short) {
            kind = n_unsigned ? TY_USHORT : TY_SHORT;
            if(n_long) bad = 1;
        }
        else if(n_long == 2) kind = n_unsigned ? TY_ULLONG : TY_LLONG;
        else if(n_long == 1) kind = n_unsigned ? TY_ULONG : TY_LONG;
        else kind = n_unsigned ? TY_UINT : TY_INT;
        ty = c->basic[kind];
    }
    if(bad) {
        c1_error(c, "these type words do not make a type together");
        if(!ty) ty = c->basic[TY_INT];
    }
    ds->ty = ty ? c1_qual(c, ty, quals) : NULL;
    if(!ty && quals) {
        c1_warn(c, "no type given: taken as int");
        ds->ty = c1_qual(c, c->basic[TY_INT], quals);
    }
    return 1;
}

/* For a member, a parameter, a type name: there must be a type. */
static void declspecs_or_int(struct cc *c, struct declspec *ds) {
    if(!declspecs(c, ds) || !ds->ty) {
        if(!ds->ty) {
            if(c->tok.kind == T_IDENT) c1_error(c, "'%s' is not a type", c->tok.id->name);
            else c1_error(c, "a type is needed here");
        }
        ds->ty = c->basic[TY_INT];
    }
}

/* --- declarators -------------------------------------------------------------------------- */

static struct type *params(struct cc *c, struct type *ret) {
    struct param tmp[MAX_PARAMS];
    struct type *ft = c1_func(c, ret);
    struct declspec ds;
    int n = 0, i, depth = ret->depth;

    if(c->tok.kind == ')') ft->oldstyle = 1;
    else if(c->tok.kind == K_VOID && c1_peek(c)->kind == ')') c1_next(c);
    else if(c->tok.kind == T_IDENT && !is_typedef_name(&c->tok)) {
        /* the old style: names here, their types before the body */
        ft->oldstyle = 1;
        for(;;) {
            if(c->tok.kind != T_IDENT) {
                c1_error(c, "a parameter's name is needed");
                break;
            }
            if(n < MAX_PARAMS) {
                tmp[n].id = c->tok.id;
                tmp[n].ty = NULL;
                n++;
            }
            else c1_error(c, "more than %d parameters", MAX_PARAMS);
            c1_next(c);
            if(!c1_accept(c, ',')) break;
        }
    }
    else {
        c1_scope_enter(c);                      /* a tag first named among the parameters ends with them */
        for(;;) {
            struct ident *name = NULL;
            struct type *ty;

            if(c1_accept(c, T_ELLIPSIS)) {
                if(!n) c1_error(c, "'...' needs a named parameter before it");
                ft->variadic = 1;
                break;
            }
            declspecs_or_int(c, &ds);
            if(ds.sc && ds.sc != K_REGISTER) c1_error(c, "a parameter has no storage class but register");
            ty = check_type(c, declarator(c, ds.ty, &name, &ds));
            no_layout(c, &ds, "a parameter");
            if(ty->kind == TY_VOID && !ty->qual && !name && !n && c->tok.kind == ')') {         /* (void), by a typedef's name */
                if(ds.sc) c1_error(c, "'void' alone in a parameter list takes no storage class");
                break;
            }
            over_aligned(c, ty, "a parameter");
            if(ty->kind == TY_ARRAY) ty = c1_ptr(c, ty->base);
            else if(ty->kind == TY_FUNC) ty = c1_ptr(c, ty);
            else if(ty->kind == TY_VOID) {
                c1_error(c, "a parameter of type void");
                ty = c->basic[TY_INT];
            }
            if(n < MAX_PARAMS) {
                tmp[n].id = name;
                tmp[n].ty = ty;
                n++;
            }
            else c1_error(c, "more than %d parameters", MAX_PARAMS);
            if(!c1_accept(c, ',')) break;
        }
        c1_scope_leave(c);
    }
    c1_expect(c, ')');
    if(n) {
        ft->params = c1_alloc(c, (size_t)n * sizeof(struct param));
        memcpy(ft->params, tmp, (size_t)n * sizeof(struct param));
        ft->nparams = n;
        for(i = 0; i < n; i++)
            if(tmp[i].ty && tmp[i].ty->depth > depth) depth = tmp[i].ty->depth;
    }
    ft->depth = depth + 1;
    return ft;
}

/* What follows a declarator's name: [n] and (parameters), the first of them outermost. */
static struct type *suffixes(struct cc *c, struct type *base) {
    struct type *t;
    i64 n = -1;

    if(c->tok.kind == '[') {
        c1_next(c);
        while(c->tok.kind == K_STATIC || c->tok.kind == K_CONST || c->tok.kind == K_VOLATILE || c->tok.kind == K_RESTRICT)
            c1_next(c);                         /* of a parameter, which becomes a pointer anyway */
        if(c->tok.kind == '*' && c1_peek(c)->kind == ']') {
            c1_error(c, "variable length arrays are not supported");
            c1_next(c);
        }
        else if(c->tok.kind != ']') {
            if(!c1_const_int_or(c, &n, "an array's size must be a constant: variable length arrays are not supported")) n = 1;
            if(n < 0 || n > MAX_OBJECT) {
                c1_error(c, n < 0 ? "an array of negative size" : "an array too large");
                n = 1;
            }
        }
        c1_expect(c, ']');
    }
    else if(c->tok.kind == '(') {
        c1_next(c);
        if(!c1_deeper(c)) return base;
        t = params(c, c->basic[TY_INT]);        /* its result comes from what follows */
        t->base = suffixes(c, base);
        if(t->base->depth >= t->depth) t->depth = t->base->depth + 1;
        c->nest--;
        return t;
    }
    else return base;
    if(!c1_deeper(c)) return base;
    t = suffixes(c, base);
    c->nest--;
    return c1_array(c, t, (int)n);
}

#define D_INNER 1               /* inside a declarator's parentheses */
#define D_NAMED 2               /* of a declaration that must name what it declares: not a parameter's, not a type name's */

/* A declarator around base; how: the two above.

   A declarator in parentheses is read before the type it is derived from is known: (*p)[3] is a pointer to
   what the [3] after it says. So it is read around a hole, a type that says nothing yet, and when what follows
   the parentheses has been read the hole is filled with it, by value, so that everything built on the hole is
   built on the type. When nothing at all follows, and the parentheses are themselves directly inside another
   pair, as in ((x)), the hole waits for the very type the outer pair's hole waits for: it is then chained to
   that one (through base, which a hole does not use) and filled when it is. */
static struct type *declarator_in(struct cc *c, struct type *base, struct ident **name, struct declspec *ds, int how) {
    struct type *t, *hole, *outer, *p, *next;
    struct tok *ahead;
    int quals, n, star_align;

    attributes(c, ds);
    while(c->tok.kind == '*') {
        c1_next(c);
        quals = star_align = 0;
        for(;;) {
            if(c->tok.kind == K_CONST) quals |= Q_CONST;
            else if(c->tok.kind == K_VOLATILE) quals |= Q_VOLATILE;
            else if(c->tok.kind == K_RESTRICT) quals |= Q_RESTRICT;
            else if(c->tok.kind == K_ATTRIBUTE) {
                /* Among a pointer's qualifiers: packed is nobody's (GCC ignores it there), and aligned makes that
                   pointer type one with the alignment, as a typedef with the attribute would: a member of it
                   moves, unless it is packed, and an array of it is refused. Lowering it is not followed. */
                struct declspec pa;

                pa.packed = pa.aligned = 0;
                attributes(c, &pa);
                if(pa.packed) c1_warn(c, "the attribute 'packed' on a pointer is ignored");
                if(pa.aligned && pa.aligned < 4)
                    c1_error(c, "the attribute 'aligned' on a pointer with less than a pointer's own 4 is not supported");
                else if(pa.aligned > star_align) star_align = pa.aligned;
                continue;
            }
            else break;
            c1_next(c);
        }
        base = c1_qual(c, c1_ptr(c, base), quals);
        if(star_align > 4) base = c1_aligned(c, base, star_align);
    }
    if(c->tok.kind == '(') {
        ahead = c1_peek(c);
        /* "(T" with T a typedef's name begins a parameter list where a declarator may go without a name (C99
           6.7.5.3p11: in a parameter declaration the typedef name wins); where a name must come, it is that
           name, declared anew: "int (T);" in a block declares an int called T */
        if(ahead->kind != ')' && (!c1_starts_type(c, ahead) || ((how & D_NAMED) && ahead->kind == T_IDENT))) {
            c1_next(c);
            if(!c1_deeper(c)) return base;
            hole = c1_alloc(c, sizeof(*hole));
            hole->kind = TY_INT;
            hole->len = -1;
            hole->hole = 1;
            t = declarator_in(c, hole, name, ds, how | D_INNER);
            c->nest--;
            c1_expect(c, ')');
            outer = suffixes(c, base);
            if(!(how & D_INNER)) attributes(c, ds);
            /* how many types were built around the hole, or around one that is chained to it */
            for(n = 0, p = t; p && !p->hole && n <= 2 * MAX_NEST; p = p->base) n++;
            if(!p || !p->hole) t->depth = MAX_NEST + 1;         /* more than any type may have: refused where it is checked */
            if(outer->hole) {
                for(p = hole; p->base; p = p->base) continue;   /* this hole and those chained to it join the outer one's */
                p->base = outer->base;
                outer->base = hole;
                return t;
            }
            for(p = hole; p; p = next) {
                next = p->base;
                *p = *outer;
            }
            if(n == 0) return outer;            /* nothing was built: the type itself, not the hole's copy of it */
            /* what was built around the hole reckoned its depth from nothing: now it is known */
            if(t->depth <= MAX_NEST)
                for(p = t; n > 0; p = p->base, n--)
                    if(p->depth < outer->depth + n) p->depth = outer->depth + n;
            return t;
        }
    }
    if(c->tok.kind == T_IDENT) {
        *name = c->tok.id;
        c1_next(c);
    }
    t = suffixes(c, base);
    if(!(how & D_INNER)) attributes(c, ds);
    return t;
}

/* where the declarator may have no name: a parameter's, a type name's */
static struct type *declarator(struct cc *c, struct type *base, struct ident **name, struct declspec *ds) {
    return declarator_in(c, base, name, ds, 0);
}

/* where it must have one: an object's, a function's, a typedef's, a member's */
static struct type *named_declarator(struct cc *c, struct type *base, struct ident **name, struct declspec *ds) {
    return declarator_in(c, base, name, ds, D_NAMED);
}

/* What no type may be, looked for once the whole of it is known. Returns int when it was refused. The chain of
   derivations is walked once, from the innermost outwards with the size carried along, so that the work is in
   proportion to the type's depth, which is itself held to MAX_NEST here. */
static struct type *check_type(struct cc *c, struct type *t) {
    struct type *chain[MAX_NEST + 1], *p;
    const char *bad = NULL;
    i64 size;
    int n = 0, below, align;

    if(t->depth > MAX_NEST) bad = "a type too complicated";
    for(p = t; !bad && (p->kind == TY_ARRAY || p->kind == TY_FUNC || p->kind == TY_PTR); p = p->base) {
        if(n > MAX_NEST) bad = "a type too complicated";
        else chain[n++] = p;
    }
    if(!bad) {
        size = c1_size(p);                      /* no derived type: found at once */
        align = c1_align(p);
        below = p->kind;
        while(n-- > 0 && !bad) {
            p = chain[n];
            if(p->kind == TY_PTR) size = align = 4;
            else if(p->kind == TY_FUNC) {
                if(below == TY_FUNC || below == TY_ARRAY) bad = "a function cannot return a function or an array";
                size = -1;
            }
            else {
                if(below == TY_FUNC) bad = "an array of functions";
                else if(size < 0) bad = "an array of elements whose size is not known";
                else if(p->len > 0 && p->len * size > MAX_OBJECT) bad = "an array too large";
                else if(size > 0 && align > size) bad = "an array of elements aligned more strictly than their size";
                size = p->len < 0 ? -1 : p->len * size;
            }
            if(p->align) align = p->align;
            below = p->kind;
        }
    }
    if(!bad) return t;
    c1_error(c, "%s", bad);
    return c->basic[TY_INT];
}

struct type *c1_type_name_parse(struct cc *c) {
    struct declspec ds;
    struct ident *name = NULL;
    struct type *t;

    declspecs_or_int(c, &ds);
    if(ds.sc) c1_error(c, "a storage class in a type name");
    t = declarator(c, ds.ty, &name, &ds);
    if(name) c1_error(c, "a name ('%s') in a type name", name->name);
    no_layout(c, &ds, "a type name");
    return check_type(c, t);
}

/* --- the frame ---------------------------------------------------------------------------- */

/* Room for an object below %ebp; its offset. %ebp is 8 past a multiple of 16 when the caller kept the ABI. */
int c1_frame_alloc(struct cc *c, int size, int align) {
    i64 f = (i64)c->frame + (size > 0 ? size : 1);

    if(align < 4) align = 4;
    if(align > 16) {
        c1_error(c, "an alignment above 16 for an object in a function is not supported");
        align = 16;
    }
    f = (f + 3) / 4 * 4;
    while((f - 8) % align) f += 4;
    if(f > MAX_OBJECT / 2) {
        c1_error(c, "the function's objects are too large together");
        return -c->frame;
    }
    c->frame = (int)f;
    if(c->frame > c->frame_max) c->frame_max = c->frame;
    return -c->frame;
}

static char *label_name(struct cc *c, const char *prefix, int n) {
    char digits[16];
    size_t plen = strlen(prefix);
    int k = 0;
    char *s;

    do {
        digits[k++] = (char)('0' + n % 10);
        n /= 10;
    } while(n);
    s = c1_alloc(c, plen + (size_t)k + 1);
    memcpy(s, prefix, plen);
    while(k) s[plen++] = digits[--k];
    return s;
}

/* An object without a name, for a compound literal: in the frame, or static at file scope. */
struct sym *c1_anon_object(struct cc *c, struct type *ty) {
    struct sym *s = c->fn ? c1_talloc(c, sizeof(*s)) : c1_alloc(c, sizeof(*s));

    s->kind = SK_VAR;
    s->ty = ty;
    s->level = (unsigned char)c->level;
    s->line = c->tok.line;
    if(c->fn) s->offset = c1_frame_alloc(c, c1_size(ty), c1_align(ty));
    else {
        s->label = label_name(c, ".LC", c1_new_label(c));
        s->linkage = LINK_INTERNAL;
        s->defined = DEF_YES;
    }
    return s;
}

/* --- initialisers ------------------------------------------------------------------------- */

#define INIT_DEPTH 48

struct cursor {
    struct type *ty;            /* the aggregate or array being filled */
    int off;                    /* where it starts in the object */
    int idx;                    /* an array's next element */
    struct member *m;           /* a struct's or union's next member; NULL when done */
};

/* Which member a union was given: one given after another replaces it. */
struct given {
    struct given *next;
    int off;
    struct tag *tag;
    struct member *m;
};

struct ilist {
    struct init *first, **tail;
    i64 high;                   /* no piece so far reaches this offset or beyond */
    struct given **unions;      /* one record a union met so far, in chains by its offset */
    unsigned nunions, slots;    /* slots: the chains, a power of two; 0 before the first record */
    int shift;                  /* 32 less the bits of slots */
};

static void add_piece(struct cc *c, struct ilist *out, int off, struct type *ty, struct member *bf, struct node *e) {
    struct init *i = c1_talloc(c, sizeof(*i));
    i64 end = (i64)off + (bf ? bf->unit : c1_size(ty) > 0 ? c1_size(ty) : 0);

    i->off = off;
    i->ty = ty;
    i->bf = bf;
    i->e = e;
    *out->tail = i;
    out->tail = &i->next;
    if(e && end > out->high) out->high = end;
}

static void add_init(struct cc *c, struct ilist *out, int off, struct type *ty, struct member *bf, struct node *e) {
    if(e->op != N_ERR) add_piece(c, out, off, ty, bf, e);
}

/* An initialiser for the whole of a subobject replaces whatever was said of its parts before (C99 6.7.8p19):
   when anything written so far may lie in it, a piece without an expression first makes it all zeroes again.
   Initialisers come in the order of the object almost always, and then there is nothing to replace. */
static void replaces(struct cc *c, struct ilist *out, int off, struct type *ty) {
    if(off < out->high) add_piece(c, out, off, ty, NULL, NULL);
}

static int is_char_array(struct type *t) {
    return t->kind == TY_ARRAY && (t->base->kind == TY_CHAR || t->base->kind == TY_SCHAR || t->base->kind == TY_UCHAR);
}

static struct member *skip_unnamed(struct member *m) {
    while(m && !m->id && m->bits >= 0) m = m->next;     /* unnamed bit-fields are padding */
    return m;
}

static void cursor_set(struct cursor *cu, struct type *ty, int off) {
    cu->ty = ty;
    cu->off = off;
    cu->idx = 0;
    cu->m = c1_is_agg(ty) && ty->tag->complete ? skip_unnamed(ty->tag->members) : NULL;
}

/* grows: the array of unknown size that the initialiser itself gives its length. */
static int cursor_done(struct cursor *cu, int grows) {
    if(cu->ty->kind == TY_ARRAY) return cu->ty->len >= 0 ? cu->idx >= cu->ty->len : !grows;
    return !cu->m;
}

static void cursor_advance(struct cursor *cu) {
    if(cu->ty->kind == TY_ARRAY) cu->idx++;
    else if(cu->ty->kind == TY_UNION) cu->m = NULL;     /* one member is the whole union */
    else if(cu->m) cu->m = skip_unnamed(cu->m->next);
}

/* the element the cursor is at */
static void cursor_elem(struct cursor *cu, struct type **ty, int *off, struct member **bf) {
    *bf = NULL;
    if(cu->ty->kind == TY_ARRAY) {
        i64 at = (i64)cu->off + (i64)cu->idx * c1_size(cu->ty->base);

        *ty = cu->ty->base;
        *off = at > MAX_OBJECT ? MAX_OBJECT : (int)at;         /* the array is refused when its size is known */
    }
    else {
        *ty = cu->m->ty;
        *off = cu->off + cu->m->offset;
        if(cu->m->bits >= 0) *bf = cu->m;
    }
}

/* A member of the union the cursor is in is about to be given. If another member of that union was given
   before, it goes: the union is zeroes again first. */
static unsigned union_slot(const struct ilist *out, int off) {
    return ((unsigned)off * 2654435761u) >> out->shift;        /* the product's top bits: offsets come in steps */
}

/* Room for one more record: the chains are doubled when there is a record a chain, so that finding a union's
   record does not grow with their number (an initialiser may name tens of thousands). 0 when memory ran out. */
static int union_room(struct cc *c, struct ilist *out) {
    struct given **table, *g, *next;
    unsigned slots = out->slots ? out->slots * 2 : 16, i, at;

    if(out->nunions < out->slots) return 1;
    table = c1_big(c, slots * sizeof(*table));
    if(!table) return out->slots != 0;
    for(i = 0; i < out->slots; i++) {
        for(g = out->unions[i]; g; g = next) {
            next = g->next;
            at = ((unsigned)g->off * 2654435761u) >> (out->shift - 1);
            g->next = table[at];
            table[at] = g;
        }
    }
    out->shift = out->slots ? out->shift - 1 : 28;
    out->unions = table;
    out->slots = slots;
    return 1;
}

static void union_member(struct cc *c, struct ilist *out, struct cursor *cu) {
    struct given *g = NULL;
    unsigned at;

    if(cu->ty->kind != TY_UNION || !cu->m) return;
    if(out->slots) {
        for(g = out->unions[union_slot(out, cu->off)]; g; g = g->next) {
            c1_steps++;
            if(g->off == cu->off && g->tag == cu->ty->tag) break;
        }
    }
    if(g && g->m == cu->m) return;              /* more of the same member */
    if(cu->off < out->high) add_piece(c, out, cu->off, cu->ty, NULL, NULL);
    if(g) {
        g->m = cu->m;
        return;
    }
    if(!union_room(c, out)) return;
    g = c1_talloc(c, sizeof(*g));
    g->off = cu->off;
    g->tag = cu->ty->tag;
    g->m = cu->m;
    at = union_slot(out, cu->off);
    g->next = out->unions[at];
    out->unions[at] = g;
    out->nunions++;
}

static void string_init(struct cc *c, struct ilist *out, struct type **ty, int off, struct node *e) {
    struct type *t = *ty;

    if(t->len < 0) *ty = t = c1_array(c, t->base, e->s->len);
    else if(e->s->len - 1 > t->len) c1_error(c, "a string longer than the array it initialises");
    if(e->s->len < t->len) replaces(c, out, off, t);    /* what the string does not reach is zeroes */
    add_init(c, out, off, t, NULL, e);
}

/* To the closing brace of the list being read, counting the braces between; the brace is left. */
static void skip_list(struct cc *c) {
    int depth = 0;

    for(; c->tok.kind != T_EOF; c1_next(c)) {
        if(c->tok.kind == '{') depth++;
        else if(c->tok.kind == '}' && depth-- == 0) break;
    }
}

static int is_flexible(struct type *t) {
    return t->kind == TY_ARRAY && t->len < 0;
}

static void init_list(struct cc *c, struct type *ty, int off, struct ilist *out, int *count);

/* An initialiser in braces for one element: a list for an aggregate, one expression for a scalar. */
static void braced_elem(struct cc *c, struct type *ty, int off, struct member *bf, struct ilist *out) {
    struct node *e;

    c1_next(c);
    if(!c1_deeper(c)) return;
    if(is_flexible(ty)) {
        /* GCC lets a static object grow by it; nothing here does, and in a function nothing can */
        c1_error(c, "an initialiser for a flexible array member is not supported");
        skip_list(c);
    }
    else if(c1_is_agg(ty) || ty->kind == TY_ARRAY) {
        replaces(c, out, off, ty);
        init_list(c, ty, off, out, NULL);
    }
    else if(c->tok.kind == '}') c1_error(c, "an empty initialiser for a scalar");
    else {
        if(c->tok.kind == '{') {
            c1_error(c, "too many braces around a scalar's initialiser");
            c->stop = 1;
        }
        e = c1_assign_expr(c);
        add_init(c, out, off, ty, bf, c1_convert_assign(c, c1_unqual(c, ty), e, "initialisation"));
        c1_accept(c, ',');
    }
    c->nest--;
    c1_expect(c, '}');
}

/* The list inside braces for the aggregate or array ty; the closing brace is left. *count, for an array of
   unknown size, gets its number of elements: one more than the highest index anything in the list reached,
   whether it was written in braces of its own, without them, or through a designator. */
static void init_list(struct cc *c, struct type *ty, int off, struct ilist *out, int *count) {
    struct cursor st[INIT_DEPTH];
    struct type *ety;
    struct member *bf, *m;
    struct node *e;
    int sp = 0, eoff, max = 0, sub, first = 0, grows = count && ty->kind == TY_ARRAY && ty->len < 0, limit = 0, i;
    i64 v;

    cursor_set(&st[0], ty, off);
    if(grows) {
        sub = c1_size(ty->base);
        limit = MAX_OBJECT / (sub > 0 ? sub : 1);       /* the elements an object can have */
    }
    while(c->tok.kind != '}' && c->tok.kind != T_EOF) {
        if(c->tok.kind == '[' || c->tok.kind == '.') {
            sp = 0;
            for(;;) {
                if(c->tok.kind == '[') {
                    c1_next(c);
                    if(!c1_const_int(c, &v)) v = 0;
                    c1_expect(c, ']');
                    if(st[sp].ty->kind != TY_ARRAY) {
                        c1_error(c, "an index for something that is not an array");
                        goto skip;
                    }
                    if(is_flexible(st[sp].ty) && !(sp == 0 && grows)) {
                        c1_error(c, "an initialiser for a flexible array member is not supported");
                        goto skip;
                    }
                    if(v < 0 || v >= (st[sp].ty->len >= 0 ? st[sp].ty->len : limit)) {
                        c1_error(c, "an index outside the array");
                        goto skip;
                    }
                    st[sp].idx = (int)v;
                }
                else {
                    c1_next(c);
                    if(c->tok.kind != T_IDENT || !c1_is_agg(st[sp].ty)) {
                        c1_error(c, "a member's name for something that is not a structure or union");
                        goto skip;
                    }
                    /* the member itself, or the anonymous member that holds it, and so on inwards */
                    for(;;) {
                        for(m = st[sp].ty->tag->members; m; m = m->next) {
                            if(m->id == c->tok.id) break;
                            if(!m->id && m->bits < 0 && c1_is_agg(m->ty) && c1_member(c, m->ty, c->tok.id, &sub)) break;
                        }
                        if(!m) {
                            c1_error(c, "there is no member '%s' to initialise", c->tok.id->name);
                            goto skip;
                        }
                        st[sp].m = m;
                        if(m->id || sp + 1 >= INIT_DEPTH) break;
                        cursor_set(&st[sp + 1], m->ty, st[sp].off + m->offset);
                        sp++;
                    }
                    c1_next(c);
                }
                if(c->tok.kind != '[' && c->tok.kind != '.') break;
                cursor_elem(&st[sp], &ety, &eoff, &bf);
                if(sp + 1 >= INIT_DEPTH || bf || !(c1_is_agg(ety) || ety->kind == TY_ARRAY)) {
                    c1_error(c, "a designator that goes into something with no parts");
                    goto skip;
                }
                cursor_set(&st[sp + 1], ety, eoff);
                sp++;
            }
            c1_expect(c, '=');
            for(i = 0; i <= sp; i++) union_member(c, out, &st[i]);
        }
        else {
            while(cursor_done(&st[sp], sp == 0 && grows)) {
                if(!sp) {
                    c1_error(c, "more initialisers than the object has parts");
                    goto skip;
                }
                sp--;
                cursor_advance(&st[sp]);
            }
            if(sp == 0 && grows && st[0].idx >= limit) {
                c1_error(c, "an array too large");
                goto skip;
            }
            union_member(c, out, &st[sp]);
        }
        if(cursor_done(&st[sp], sp == 0 && grows)) {
            c1_error(c, "more initialisers than the object has parts");
            goto skip;
        }
        cursor_elem(&st[sp], &ety, &eoff, &bf);
        if(c->tok.kind == '{') braced_elem(c, ety, eoff, bf, out);
        else {
            e = c1_assign_expr(c);
            if(e->op == N_STR && is_char_array(ty) && !first && (c->tok.kind == '}' || c->tok.kind == ',')) {
                struct type *t = ty;            /* char s[] = { "abc" }: the string is the whole array's */

                string_init(c, out, &t, off, e);
                if(count) *count = t->len;
                c1_accept(c, ',');
                return;
            }
            for(;;) {
                if(is_char_array(ety) && e->op == N_STR) {
                    if(ety->len < 0) c1_error(c, "an initialiser for a flexible array member is not supported");
                    else string_init(c, out, &ety, eoff, e);
                    break;
                }
                if(e->op == N_ERR) break;
                if(c1_is_agg(ety) && c1_is_agg(e->ty) && e->ty->tag == ety->tag) {
                    add_init(c, out, eoff, ety, NULL, e);
                    break;
                }
                if(!c1_is_agg(ety) && ety->kind != TY_ARRAY) {
                    add_init(c, out, eoff, ety, bf, c1_convert_assign(c, c1_unqual(c, ety), e, "initialisation"));
                    break;
                }
                /* no braces: the expression is for the first part of this aggregate */
                if(is_flexible(ety)) {
                    c1_error(c, "an initialiser for a flexible array member is not supported");
                    break;
                }
                if(sp + 1 >= INIT_DEPTH) {
                    c1_error(c, "an initialiser nested too deeply");
                    break;
                }
                cursor_set(&st[sp + 1], ety, eoff);
                sp++;
                if(cursor_done(&st[sp], 0)) {
                    c1_error(c, "an initialiser for something with no parts");
                    break;
                }
                union_member(c, out, &st[sp]);
                cursor_elem(&st[sp], &ety, &eoff, &bf);
            }
        }
        /* st[0] is still at the element of the outermost array that all of this was in */
        if(grows && st[0].idx >= max) max = st[0].idx + 1;
        first = 1;
        cursor_advance(&st[sp]);
        if(!c1_accept(c, ',')) break;
    }
    if(count) *count = max;
    return;
skip:
    skip_list(c);
    if(count) *count = max;
}

/* An initialiser for an object of type *ty, which it completes when that is an array of unknown size. */
struct init *c1_initializer(struct cc *c, struct type **ty) {
    struct ilist out;
    struct type *t = *ty;
    struct node *e;
    int count = 0;

    out.first = NULL;
    out.tail = &out.first;
    out.high = 0;
    out.unions = NULL;
    out.nunions = out.slots = 0;
    out.shift = 0;
    if(c->tok.kind == '{') {
        if(c1_is_agg(t) || t->kind == TY_ARRAY) {
            c1_next(c);
            if(c1_deeper(c)) {
                init_list(c, t, 0, &out, &count);
                c->nest--;
            }
            c1_expect(c, '}');
            if(t->kind == TY_ARRAY && t->len < 0) {
                if((i64)count * c1_size(t->base) > MAX_OBJECT) {
                    c1_error(c, "an array too large");
                    count = 1;
                }
                *ty = c1_array(c, t->base, count);
            }
        }
        else braced_elem(c, t, 0, NULL, &out);
        return out.first;
    }
    e = c1_assign_expr(c);
    if(is_char_array(t) && e->op == N_STR) string_init(c, &out, ty, 0, e);
    else if(t->kind == TY_ARRAY) c1_error(c, "an array is initialised by a list in braces");
    else if(c1_is_agg(t)) {
        e = c1_rvalue(c, e);
        if(e->op != N_ERR && !(c1_is_agg(e->ty) && e->ty->tag == t->tag)) c1_error(c, "a structure is initialised by a list in braces or by another of its type");
        else add_init(c, &out, 0, t, NULL, e);
    }
    else add_init(c, &out, 0, t, NULL, c1_convert_assign(c, c1_unqual(c, t), e, "initialisation"));
    return out.first;
}

/* --- declarations ------------------------------------------------------------------------- */

static struct sym *same_scope(struct cc *c, struct ident *id) {
    return id->sym && id->sym->level == c->level ? id->sym : NULL;
}

static void add_global(struct cc *c, struct sym *s) {
    if(c->globals_tail) c->globals_tail->global_next = s;
    else c->globals = s;
    c->globals_tail = s;
}

/* Two declarations of one function or object go together when their types are compatible and, for an object,
   qualified alike (C99 6.7p4, 6.7.3p9). */
static int same_entity(int kind, struct type *a, struct type *b) {
    return c1_compat(a, b) && (kind != SK_VAR || a->qual == b->qual);
}

/* A function or an extern object declared inside a function is the file's, which may not be in sight there
   and may not have been declared at all yet. What the block said of it is kept by its name when the block
   ends, and every later declaration of that name with linkage, in a block or outside, is held to it. */
static void block_extern(struct cc *c, struct ident *name, int kind, struct type *ty) {
    struct sym *h = name->hidden;

    if(h) {
        if(h->kind != kind || !same_entity(kind, h->ty, ty))
            c1_error(c, "'%s' is declared again with another type (first on line %d)", name->name, h->line);
        else h->ty = c1_composite(c, ty, h->ty);        /* what all of them have said together */
        return;
    }
    h = c1_alloc(c, sizeof(*h));
    h->id = name;
    h->kind = (unsigned char)kind;
    h->ty = ty;
    h->line = c->tok.line;
    name->hidden = h;
}

/* The first declaration of a name at file scope, against what a block said of it before: 0 and said when they
   do not go together. */
static int fits_block_extern(struct cc *c, struct declspec *ds, struct ident *name, int kind, struct type *ty) {
    struct sym *h = name->hidden;

    if(!h) return 1;
    if(h->kind != kind || !same_entity(kind, h->ty, ty)) {
        c1_error(c, "'%s' is declared again as something else (first on line %d)", name->name, h->line);
        return 0;
    }
    if(ds->sc == K_STATIC) c1_error(c, "'%s' is static here and was not on line %d", name->name, h->line);
    return 1;
}

/* s was just declared inside a function and has linkage: a function, or an object declared extern.

   When the declaration of its name that is in sight has linkage too, in an enclosing block or at file scope,
   s declares that same thing again: the two must go together, and s has their composite type (C99 6.2.7p4: a
   prototype in sight goes on governing the calls after "double k();", an array's size stays known after
   "extern int a[];") and the same linkage (6.2.2p4). When nothing is in sight, or something without linkage
   (a local object of the name, say), s is external; a declaration of the file's that is hidden that way must
   still go with it, and an object that is static there cannot be extern here (a function may: GCC takes it).
   What earlier blocks said of a name the file has not declared is in block_extern()'s keeping. */
static void block_linkage(struct cc *c, struct sym *s) {
    struct sym *prior = s->outer, *file;
    int kind = s->kind;

    s->outside = 1;
    s->linkage = LINK_EXTERNAL;
    for(file = prior; file && file->level; file = file->outer) continue;
    if(file && file->kind != SK_FUNC && file->kind != SK_VAR) file = NULL;      /* a typedef, an enumerator: no linkage */
    if(prior && (prior->level ? prior->outside : prior == file)) {
        s->linkage = prior->linkage;
        if(prior->kind != kind || !same_entity(kind, prior->ty, s->ty)) {
            c1_error(c, "'%s' is declared again with another type (first on line %d)", s->id->name, prior->line);
            return;
        }
        s->ty = c1_composite(c, s->ty, prior->ty);
    }
    else if(file) {
        if(file->kind != kind || !same_entity(kind, file->ty, s->ty))
            c1_error(c, "'%s' is declared again with another type (first on line %d)", s->id->name, file->line);
        else if(kind == SK_VAR && file->linkage == LINK_INTERNAL)
            c1_error(c, "'%s' is extern here, where the file's is hidden, and static on line %d", s->id->name, file->line);
        else s->linkage = file->linkage;
    }
    if(!file) block_extern(c, s->id, kind, s->ty);
}

/* A function declared (not defined) or about to be defined: the symbol all its declarations share. */
static struct sym *declare_function(struct cc *c, struct declspec *ds, struct ident *name, struct type *ty) {
    struct sym *prev = same_scope(c, name), *s;
    int inline_only = ds->is_inline && ds->sc != K_EXTERN;

    if(ds->sc == K_TYPEDEF || ds->sc == K_AUTO || ds->sc == K_REGISTER) c1_error(c, "a function cannot have that storage class");
    if(c->level && ds->sc == K_STATIC) c1_error(c, "a function declared inside a function cannot be static");
    if(prev) {
        /* an old-style definition with no parameters, then a prototype: it must have none either */
        int none = prev->kind == SK_FUNC && prev->defined == DEF_YES && prev->ty->oldstyle && !prev->ty->nparams
                   && !ty->oldstyle && (ty->nparams || ty->variadic);

        if(prev->kind != SK_FUNC || none || !c1_compat(prev->ty, ty)) {
            c1_error(c, "'%s' is declared again as something else (first on line %d)", name->name, prev->line);
            return prev->kind == SK_FUNC ? prev : NULL;
        }
        if(ds->sc == K_STATIC && prev->linkage == LINK_EXTERNAL)
            c1_error(c, "'%s' is static here and was not on line %d", name->name, prev->line);
        /* the one that says more; an old-style definition's list is not given up for an empty one */
        if(!ty->oldstyle || (prev->ty->oldstyle && prev->defined != DEF_YES)) prev->ty = ty;
        if(prev->inline_only && !inline_only) {
            prev->inline_only = 0;
            if(prev->local_def) tc_buf_printf(c->out, "\t.globl\t%s\n", prev->label);   /* it is external after all */
        }
        return prev;
    }
    if(!c->level && !fits_block_extern(c, ds, name, SK_FUNC, ty)) return NULL;
    s = c1_declare(c, name, SK_FUNC, ty);
    s->label = name->name;
    s->linkage = ds->sc == K_STATIC ? LINK_INTERNAL : LINK_EXTERNAL;
    s->inline_only = (unsigned char)inline_only;
    if(c->level) block_linkage(c, s);
    return s;
}

/* An object at file scope. */
static void declare_global(struct cc *c, struct declspec *ds, struct ident *name, struct type *ty) {
    struct sym *prev = same_scope(c, name), *s;
    struct init *init = NULL;
    int has_init = c->tok.kind == '=';

    if(ds->sc == K_AUTO || ds->sc == K_REGISTER) c1_error(c, "an object outside any function cannot be auto or register");
    if(prev) {
        if(prev->kind != SK_VAR || !same_entity(SK_VAR, prev->ty, ty)) {
            c1_error(c, "'%s' is declared again as something else (first on line %d)", name->name, prev->line);
            prev = NULL;
        }
        else if(ds->sc == K_STATIC && prev->linkage == LINK_EXTERNAL)
            c1_error(c, "'%s' is static here and was not on line %d", name->name, prev->line);
        else if(!ds->sc && prev->linkage == LINK_INTERNAL)
            c1_error(c, "'%s' is not static here and was on line %d", name->name, prev->line);
    }
    if(prev) {
        s = prev;
        s->ty = c1_composite(c, ty, prev->ty);
        ty = s->ty;
    }
    else {
        fits_block_extern(c, ds, name, SK_VAR, ty);
        s = c1_declare(c, name, SK_VAR, ty);
        s->label = name->name;
        s->linkage = ds->sc == K_STATIC ? LINK_INTERNAL : LINK_EXTERNAL;
        add_global(c, s);
    }
    if(ds->aligned > s->align) s->align = ds->aligned;
    if(has_init) {
        c1_next(c);
        if(ds->sc == K_EXTERN) c1_warn(c, "'%s' is declared extern and initialised", name->name);
        if(s->defined == DEF_YES) c1_error(c, "'%s' is defined twice (first on line %d)", name->name, s->line);
        init = c1_initializer(c, &ty);
        s->ty = ty;
        if(c1_size(ty) < 0) {
            c1_error(c, "'%s' has a type whose size is not known", name->name);
            return;
        }
        s->defined = DEF_YES;
        c1_emit_object(c, s, init);
    }
    else if(ds->sc != K_EXTERN && s->defined == DEF_NO) s->defined = DEF_TENTATIVE;
}

static struct stmt *declare_local(struct cc *c, struct declspec *ds, struct ident *name, struct type *ty) {
    struct sym *s;
    struct init *init;
    struct stmt *st = NULL;
    int has_init = c->tok.kind == '=';

    s = same_scope(c, name);
    /* only what has no linkage is declared once a block (C99 6.7p3): "extern int x;" may come again */
    if(s && !(ds->sc == K_EXTERN && s->kind == SK_VAR && s->outside))
        c1_error(c, "'%s' is declared twice in this block", name->name);
    if(ds->sc == K_EXTERN) {
        if(has_init) c1_error(c, "'%s' is declared extern inside a function and initialised", name->name);
        s = c1_declare(c, name, SK_VAR, ty);
        s->label = name->name;
        block_linkage(c, s);
        return NULL;
    }
    s = c1_declare(c, name, SK_VAR, ty);
    if(ds->aligned) s->align = ds->aligned;
    if(ds->sc == K_STATIC) {
        char prefix[MAX_IDENT + 2];

        memcpy(prefix, name->name, (size_t)name->len);
        prefix[name->len] = '.';
        prefix[name->len + 1] = 0;
        s->label = label_name(c, prefix, ++c->static_count);
        s->linkage = LINK_INTERNAL;
        if(has_init) {
            c1_next(c);
            init = c1_initializer(c, &ty);
            s->ty = ty;
        }
        else init = NULL;
        if(c1_size(ty) < 0) {
            c1_error(c, "'%s' has a type whose size is not known", name->name);
            return NULL;
        }
        s->defined = DEF_YES;
        if(has_init) c1_emit_object(c, s, init);
        else c1_emit_tentative(c, s);
        return NULL;
    }
    if(has_init) {
        c1_next(c);
        init = c1_initializer(c, &ty);
        s->ty = ty;
        st = c1_stmt_new(c, S_INIT);
        st->sym = s;
        st->init = init;
    }
    if(c1_size(ty) < 0) {
        c1_error(c, "'%s' has a type whose size is not known", name->name);
        s->ty = c->basic[TY_INT];
    }
    s->offset = c1_frame_alloc(c, c1_size(s->ty), s->align > c1_align(s->ty) ? s->align : c1_align(s->ty));
    return st;
}

static void declare_typedef(struct cc *c, struct ident *name, struct type *ty) {
    struct sym *prev = same_scope(c, name);

    if(prev) {
        if(prev->kind != SK_TYPEDEF || !c1_compat(prev->ty, ty) || prev->ty->qual != ty->qual)
            c1_error(c, "'%s' is declared again as something else (first on line %d)", name->name, prev->line);
        return;
    }
    c1_declare(c, name, SK_TYPEDEF, ty);
}

static void static_assertion(struct cc *c) {
    i64 v;
    int ok;

    c1_next(c);
    c1_expect(c, '(');
    ok = c1_const_int(c, &v);
    if(c1_accept(c, ',')) {
        if(c->tok.kind != T_STR) c1_error(c, "_Static_assert's message must be a string");
        while(c->tok.kind == T_STR) c1_next(c);
    }
    if(ok && !v) c1_error(c, "a static assertion failed");
    c1_expect(c, ')');
    c1_expect(c, ';');
}

/* To the end of a declaration that made no sense: its ; or the } of its body. */
static void skip_declaration(struct cc *c) {
    int depth = 0;

    for(; c->tok.kind != T_EOF; c1_next(c)) {
        if(c->tok.kind == '{') depth++;
        else if(c->tok.kind == '}') {
            if(--depth <= 0) {
                c1_next(c);
                return;
            }
        }
        else if(c->tok.kind == ';' && depth <= 0) {
            c1_next(c);
            return;
        }
    }
}

static void function_definition(struct cc *c, struct declspec *ds, struct ident *name, struct type *ty);

/* One declaration, at file scope or in a block. In a block it returns the statements that initialise its
   objects; *list_tail-style chaining is the caller's. */
static struct stmt *declaration(struct cc *c) {
    struct declspec ds;
    struct stmt *first = NULL, **tail = &first, *st;
    int n = 0;

    if(c->tok.kind == K_STATIC_ASSERT) {
        static_assertion(c);
        return NULL;
    }
    if(!declspecs(c, &ds)) {
        if(c->tok.kind == T_IDENT) c1_error(c, "'%s' is not a type: a declaration is needed here", c->tok.id->name);
        else c1_error(c, "a declaration is needed here");
        skip_declaration(c);
        return NULL;
    }
    if(!ds.ty) {
        c1_warn(c, "no type given: taken as int");
        ds.ty = c->basic[TY_INT];
    }
    if(c->tok.kind == ';') {
        if(!(c1_is_agg(ds.ty) || ds.ty->kind == TY_ENUM)) c1_warn(c, "a declaration that declares nothing");
        c1_next(c);
        return NULL;
    }
    for(;;) {
        struct ident *name = NULL;
        struct declspec da = ds;
        struct type *ty = named_declarator(c, ds.ty, &name, &da);

        if(!name) {
            c1_error(c, "a name is needed in this declaration");
            skip_declaration(c);
            return first;
        }
        ty = check_type(c, ty);
        if(!n && ty->kind == TY_FUNC && ds.sc != K_TYPEDEF
           && (c->tok.kind == '{' || (ty->oldstyle && ty->nparams && c->tok.kind != ';' && c->tok.kind != ','))) {
            if(c->level) {
                c1_error(c, "a function defined inside a function is not supported");
                c->stop = 1;
                return first;
            }
            no_layout(c, &da, "a function");
            function_definition(c, &ds, name, ty);
            return NULL;
        }
        n++;
        if(ds.sc == K_TYPEDEF) {
            if(c->tok.kind == '=') c1_error(c, "a typedef is initialised");
            if(da.packed) c1_error(c, "the attribute 'packed' is not supported on a typedef: it belongs on the struct's definition");
            if(da.aligned) ty = aligned_type(c, ty, da.aligned);
            declare_typedef(c, name, ty);
        }
        else if(ty->kind == TY_FUNC) {
            if(ty->oldstyle && ty->nparams) c1_error(c, "parameter names without types in a declaration that is no definition");
            if(c->tok.kind == '=') c1_error(c, "a function is initialised like an object");
            no_layout(c, &da, "a function");
            declare_function(c, &ds, name, ty);
        }
        else if(ty->kind == TY_VOID) c1_error(c, "'%s' is declared void", name->name);
        else if(da.packed) c1_error(c, "the attribute 'packed' is not supported on an object: it belongs on the struct's definition");
        else if(!c->level) declare_global(c, &da, name, ty);
        else {
            st = declare_local(c, &da, name, ty);
            if(st) {
                *tail = st;
                tail = &st->next;
            }
        }
        if(!c1_accept(c, ',')) break;
    }
    if(c->tok.kind != ';') {
        c1_expect(c, ';');
        skip_declaration(c);
    }
    else c1_next(c);
    return first;
}

struct stmt *c1_local_declaration(struct cc *c) {
    return declaration(c);
}

/* --- function definitions ----------------------------------------------------------------- */

/* The declarations between an old-style definition's parameter names and its body. */
static void old_style_types(struct cc *c, struct type *ft) {
    struct declspec ds;
    int i;

    while(c->tok.kind != '{' && c->tok.kind != T_EOF) {
        const char *before = c->p;

        declspecs_or_int(c, &ds);
        for(;;) {
            struct ident *name = NULL;
            struct type *ty = check_type(c, named_declarator(c, ds.ty, &name, &ds));

            no_layout(c, &ds, "a parameter");
            over_aligned(c, ty, "a parameter");
            if(ty->kind == TY_ARRAY) ty = c1_ptr(c, ty->base);
            else if(ty->kind == TY_FUNC) ty = c1_ptr(c, ty);
            for(i = 0; i < ft->nparams; i++)
                if(ft->params[i].id == name) break;
            if(!name || i == ft->nparams) c1_error(c, "a declaration for something that is no parameter");
            else if(ft->params[i].ty) c1_error(c, "the parameter '%s' is declared twice", name->name);
            else ft->params[i].ty = ty;
            if(!c1_accept(c, ',')) break;
        }
        c1_expect(c, ';');
        if(c->p == before && !c->has_ahead) c1_next(c);
    }
    for(i = 0; i < ft->nparams; i++)
        if(!ft->params[i].ty) ft->params[i].ty = c->basic[TY_INT];
}

/* An old-style definition after a prototype of its function. GCC takes it, and has the parameters arrive as
   the prototype says, when there are as many and each has the prototype's type or the type the default
   promotions make of its own (the second is all the standard allows: C99 6.7.5.3p15). Says what does not fit. */
static void fits_prototype(struct cc *c, struct ident *name, struct sym *prev, struct type *def) {
    struct type *proto = prev->ty;
    int i;

    if(proto->nparams != def->nparams) {
        c1_error(c, "the definition of '%s' has %d parameters and its prototype on line %d has %d", name->name,
                 def->nparams, prev->line, proto->nparams);
        return;
    }
    for(i = 0; i < def->nparams; i++)
        if(!c1_compat(proto->params[i].ty, def->params[i].ty) && !c1_promoted_compat(proto->params[i].ty, def->params[i].ty))
            c1_error(c, "the parameter '%s' does not match the prototype of '%s' on line %d", def->params[i].id->name,
                     name->name, prev->line);
}

static void function_definition(struct cc *c, struct declspec *ds, struct ident *name, struct type *ty) {
    struct sym *fn, *s, *prev, *psyms[MAX_PARAMS];
    struct type *proto = NULL;
    struct stmt *body;
    struct label *l;
    int i, np = 0, errors = c->diag->errors;
    i64 off;

    if(ty->oldstyle && ty->nparams) old_style_types(c, ty);
    prev = same_scope(c, name);
    if(ty->oldstyle && prev && prev->kind == SK_FUNC && !prev->ty->oldstyle && c1_compat(prev->ty->base, ty->base)) {
        fits_prototype(c, name, prev, ty);
        proto = prev->ty;                       /* which stays the function's type: calls go by it */
    }
    fn = declare_function(c, ds, name, proto ? proto : ty);
    if(c->tok.kind != '{') {
        c1_expect(c, '{');
        skip_declaration(c);
        return;
    }
    if(!fn) {
        skip_declaration(c);
        return;
    }
    if(fn->defined == DEF_YES) c1_error(c, "the function '%s' is defined twice (first on line %d)", name->name, fn->line);
    fn->defined = DEF_YES;
    if(!proto) fn->ty = ty;                     /* the definition's own */
    fn->line = c->tok.line;
    if(ty->base->kind != TY_VOID && c1_size(ty->base) < 0) c1_error(c, "'%s' returns a type whose size is not known", name->name);

    c->fn = fn;
    c->labels = NULL;
    c->frame = c->frame_max = 0;
    c->func_name = NULL;
    c->returns_value = 0;
    c->loop_depth = c->switch_depth = 0;
    c->cur_switch = NULL;
    c1_scope_enter(c);
    off = c1_is_agg(ty->base) ? 12 : 8;         /* past the saved %ebp, the return address, and the result's address */
    for(i = 0; i < ty->nparams; i++) {
        struct type *pt = ty->params[i].ty;
        int size = c1_size(pt);
        /* an old-style definition's float arrives as a double, unless a prototype in sight says float */
        int widened = ty->oldstyle && pt->kind == TY_FLOAT
                      && !(proto && i < proto->nparams && proto->params[i].ty->kind == TY_FLOAT);

        if(size < 0) {
            c1_error(c, "a parameter of a type whose size is not known");
            size = 4;
        }
        if(!ty->params[i].id) c1_error(c, "a parameter of '%s' has no name", name->name);
        else {
            if(same_scope(c, ty->params[i].id)) c1_error(c, "two parameters are called '%s'", ty->params[i].id->name);
            s = c1_declare(c, ty->params[i].id, SK_VAR, pt);
            s->offset = (int)off;
            s->is_param = 1;
            s->kr_float = (unsigned char)widened;
            psyms[np++] = s;
        }
        if(widened) size = 8;
        off += ((i64)size + 3) / 4 * 4;
        if(off > MAX_OBJECT / 2) {
            c1_error(c, "the parameters of '%s' are too large together", name->name);
            off = 8;
        }
    }
    c->va_offset = (int)off;
    body = c1_block(c);
    for(l = c->labels; l; l = l->next) {
        if(!l->defined) c1_error_at(c, l->line, "the label '%s' is used and never defined", l->id->name);
        l->id->label = NULL;
    }
    c1_scope_leave(c);
    if(c->opts && c->opts->warn_all && !c->returns_value && ty->base->kind != TY_VOID
       && !(name->len == 4 && !memcmp(name->name, "main", 4)))
        c1_warn_at(c, fn->line, "'%s' returns a value and has no return that gives one", name->name);
    c->params = psyms;
    c->nparams = np;
    if(c->diag->errors == errors && !c->stop) c1_gen_function(c, fn, body);
    c->params = NULL;
    c->nparams = 0;
    c->fn = NULL;
    c->labels = NULL;
}

/* --- the file ----------------------------------------------------------------------------- */

void c1_translation_unit(struct cc *c) {
    struct sym *s;

    while(c->tok.kind != T_EOF) {
        const char *before = c->p;
        int ahead = c->has_ahead;

        if(c->tok.kind == ';') c1_next(c);      /* a stray one after a function's body is common */
        else if(c->tok.kind == K_ASM) {
            c1_error(c, "inline assembly is not supported");
            c->stop = 1;
        }
        else declaration(c);
        if(c->p == before && c->has_ahead == ahead && c->tok.kind != T_EOF) c1_next(c);
        c->nest = 0;
        c1_tree_reset(c);
    }
    for(s = c->globals; s; s = s->global_next) {
        if(s->defined != DEF_TENTATIVE) continue;
        if(c1_size(s->ty) < 0) {
            if(!c->stop) c1_error_at(c, s->line, "'%s' has a type whose size is not known", s->id->name);
            continue;
        }
        c1_emit_tentative(c, s);
    }
    if(c->ro.len && !c->ro.failed) tc_buf_put(c->out, c->ro.p, c->ro.len);
    /* the mark GCC ends every file with: this object's code needs no executable stack (GNU ld warns of an object
       without it; the toolchain's own ld leaves the section out of a program) */
    tc_buf_puts(c->out, "\t.section\t.note.GNU-stack,\"\",@progbits\n");
}
