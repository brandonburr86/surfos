/*
SurfOS C toolchain: the preprocessor's macros
----------------------
File: macro.c   Date: 11/22/26
----------------------
#define and #undef, and the replacement of a macro's name by its list (C99 6.10.3).

Replacement is Dave Prosser's algorithm. Every token carries a hide set, the macros it came out
of. A name in its own hide set is never replaced; a replacement's tokens get the hide set of the
name they replace, with the macro added, and for a macro with arguments only what the name and
the closing parenthesis share. That is the standard's rule that a macro is not replaced inside
its own replacement, and it gives the standard's own examples (6.10.3.5) token for token.

The tokens of a replacement go back in front of the text and are scanned again, which is a loop.
Only an argument's own replacement, done before the argument is put in, is a call inside a call,
so a macro call inside an argument inside an argument is what CPP_NEST_MAX bounds.
*/

#include <string.h>
#include "cpp.h"

static int going(const struct cpp *c) {
    return !c->nomem && !c->stop;
}

/* --- #define and #undef ------------------------------------------------------------------- */

void cpp_macro_free(struct macro *m) {
    if(!m) return;
    tc_free(m->params);
    tc_free(m->body);
    tc_free(m->text);
    tc_free(m);
}

/* y stops being a macro. A replacement that is under way may still be reading the old list (a
   directive between a macro's arguments), so it is freed when the arena is. */
static void retire(struct cpp *c, struct sym *y) {
    struct macro *m = y->macro;

    if(!m) return;
    y->macro = NULL;
    m->dead_next = c->dead;
    c->dead = m;
}

/* The same macro: the same parameters and the same tokens, with white space in the same places. */
static int same_macro(const struct macro *a, const struct macro *b) {
    int i;

    if(a->funlike != b->funlike || a->variadic != b->variadic || a->nparams != b->nparams || a->nbody != b->nbody)
        return 0;
    for(i = 0; i < a->nparams; i++)
        if(a->params[i] != b->params[i]) return 0;
    for(i = 0; i < a->nbody; i++) {
        const struct mtok *x = &a->body[i], *y = &b->body[i];

        if(x->kind != y->kind || x->op != y->op || x->param != y->param || x->space != y->space || x->n != y->n ||
           memcmp(x->s, y->s, x->n)) return 0;
    }
    return 1;
}

static int is_hash(const struct tok *t) {
    return cpp_is(t, P_HASH) || cpp_is(t, P_HASH2);
}

static int is_hashhash(const struct tok *t) {
    return cpp_is(t, P_HASHHASH) || cpp_is(t, P_HASHHASH2);
}

/* Which parameter t names: from 0, the variable ones last; -1 for none. */
static int param_of(const struct tok *t, int nparams, int variadic) {
    if(!t || t->kind != T_IDENT) return -1;
    if(t->sym->special == S_VA_ARGS) return variadic ? nparams : -1;
    return t->sym->pidx - 1;
}

/* A name the preprocessor answers for itself is redefined or undefined: allowed, and said. */
static void unspecial(struct cpp *c, struct sym *y, int line, const char *what) {
    if(y->special == S_FILE || y->special == S_LINE || y->special == S_DATE || y->special == S_TIME) {
        cpp_say(c, TC_WARNING, line, "%s \"%s\"", what, y->name);
        y->special = S_NONE;
    }
}

/* The line after #define, as tokens. */
void cpp_define(struct cpp *c, struct tok *t, int line) {
    struct tok *first, *u, *params = NULL;
    struct macro *m = NULL, *old;
    struct sym *name;
    struct mtok *b;
    size_t text = 0, at = 0;
    int nparams = 0, variadic = 0, funlike = 0, nbody = 0, i, idx;

    if(!t || t->kind != T_IDENT) {
        if(t) cpp_say(c, TC_ERROR, line, "a macro's name must be an identifier, not \"%.40s\"", t->s);
        else cpp_say(c, TC_ERROR, line, "#define needs a name after it");
        return;
    }
    name = t->sym;
    if(name->special == S_DEFINED || name->special == S_VA_ARGS || name->special == S_HAS_INCLUDE) {
        cpp_say(c, TC_ERROR, line, "\"%s\" cannot be a macro's name", name->name);
        return;
    }
    t = t->next;

    if(cpp_is(t, P_LPAREN) && !t->space) {              /* name( with nothing between: parameters */
        funlike = 1;
        params = t = t->next;
        if(cpp_is(t, P_RPAREN)) t = t->next;
        else for(;;) {
            if(cpp_is(t, P_ELLIPSIS)) {
                variadic = 1;
                t = t->next;
                if(!cpp_is(t, P_RPAREN)) {
                    cpp_say(c, TC_ERROR, line, "\"...\" must be the last parameter of a macro");
                    goto done;
                }
                t = t->next;
                break;
            }
            if(!t || t->kind != T_IDENT || t->sym->special == S_VA_ARGS) {
                if(t) cpp_say(c, TC_ERROR, line, "\"%.40s\" cannot be a macro's parameter", t->s);
                else cpp_say(c, TC_ERROR, line, "a macro's parameters need a ) after them");
                goto done;
            }
            if(t->sym->pidx) {
                cpp_say(c, TC_ERROR, line, "a macro's parameter \"%s\" twice", t->sym->name);
                goto done;
            }
            t->sym->pidx = ++nparams;
            t = t->next;
            if(cpp_is(t, P_RPAREN)) {
                t = t->next;
                break;
            }
            if(!cpp_is(t, P_COMMA)) {
                cpp_say(c, TC_ERROR, line, "a macro's parameters need a , between them and a ) after them");
                goto done;
            }
            t = t->next;
        }
    } else if(t && !t->space) cpp_say(c, TC_WARNING, line, "white space is missing after the macro's name");

    first = t;
    for(u = first; u; u = u->next) {
        nbody++;
        if(u->kind != T_IDENT && u->kind != T_PUNCT) text += u->n + 1;
    }
    m = tc_malloc(sizeof(*m));
    if(m) {
        memset(m, 0, sizeof(*m));
        if(nparams) m->params = tc_malloc((size_t)nparams * sizeof(*m->params));
        if(nbody) m->body = tc_malloc((size_t)nbody * sizeof(*m->body));
        if(text) m->text = tc_malloc(text);
    }
    if(!m || (nparams && !m->params) || (nbody && !m->body) || (text && !m->text)) {
        c->nomem = 1;
        goto fail;
    }
    for(u = params, i = 0; i < nparams; u = u->next->next) m->params[i++] = u->sym;

    for(i = 0, t = first; t; t = t->next, i++) {
        b = &m->body[i];
        memset(b, 0, sizeof(*b));
        b->param = -1;
        b->op = M_TEXT;
        b->space = (unsigned char)(i > 0 && t->space);
        if(funlike && is_hash(t)) {                     /* # and the parameter after it are one thing */
            idx = param_of(t->next, nparams, variadic);
            if(idx < 0) {
                cpp_say(c, TC_ERROR, line, "# is not followed by a parameter of the macro");
                goto fail;
            }
            b->op = M_STRINGIFY;
            b->param = idx;
            b->kind = T_STRING;
            b->s = "";
            t = t->next;
            continue;
        }
        if(is_hashhash(t)) {
            if(i == 0 || !t->next) {
                cpp_say(c, TC_ERROR, line, "## cannot be at either end of a macro's replacement");
                goto fail;
            }
            b->op = M_PASTE;
        } else if(t->kind == T_IDENT) {
            if(t->sym->special == S_VA_ARGS && !variadic) {
                cpp_say(c, TC_ERROR, line, "__VA_ARGS__ is only for a macro whose parameters end in \"...\"");
                goto fail;
            }
            b->param = param_of(t, nparams, variadic);
        }
        b->kind = t->kind;
        b->punct = t->punct;
        b->sym = t->sym;
        b->n = t->n;
        if(t->kind == T_IDENT || t->kind == T_PUNCT) b->s = t->s;
        else {
            memcpy(m->text + at, t->s, t->n);
            m->text[at + t->n] = 0;
            b->s = m->text + at;
            at += t->n + 1;
        }
    }
    m->nbody = i;
    m->nparams = nparams;
    m->funlike = (unsigned char)funlike;
    m->variadic = (unsigned char)variadic;
    m->file = c->src ? c->src->name : NULL;
    m->line = line;

    unspecial(c, name, line, "redefining");
    old = name->macro;
    if(old && same_macro(old, m)) goto fail;            /* said again as it was: nothing changes */
    if(old) {
        cpp_say(c, TC_WARNING, line, "\"%s\" redefined", name->name);
        if(going(c)) cpp_say_at(c, TC_NOTE, old->file, old->line, "\"%s\" was defined here", name->name);
        retire(c, name);
    }
    name->macro = m;
    m = NULL;
fail:
    cpp_macro_free(m);
done:
    for(u = params, i = 0; i < nparams && u; u = u->next)
        if(u->kind == T_IDENT && u->sym->pidx) {
            u->sym->pidx = 0;
            i++;
        }
}

/* The line after #undef. */
void cpp_undef(struct cpp *c, struct tok *t, int line) {
    if(!t || t->kind != T_IDENT) {
        if(t) cpp_say(c, TC_ERROR, line, "a macro's name must be an identifier, not \"%.40s\"", t->s);
        else cpp_say(c, TC_ERROR, line, "#undef needs a name after it");
        return;
    }
    if(t->sym->special == S_DEFINED || t->sym->special == S_VA_ARGS || t->sym->special == S_HAS_INCLUDE) {
        cpp_say(c, TC_ERROR, line, "\"%s\" cannot be a macro's name", t->sym->name);
        return;
    }
    if(t->next) cpp_say(c, TC_WARNING, line, "extra tokens at end of #undef directive");
    unspecial(c, t->sym, line, "undefining");
    retire(c, t->sym);
}

/* --- hide sets ---------------------------------------------------------------------------- */

static int hs_has(const struct hs *h, const struct sym *y) {
    for(; h; h = h->next)
        if(h->sym == y) return 1;
    return 0;
}

/* h with y: NULL is the empty set, and also what a failed allocation gives, which ends the run anyway. */
static struct hs *hs_add(struct cpp *c, struct hs *h, struct sym *y) {
    struct hs *n;

    if(hs_has(h, y)) return h;
    if(cpp_spend(c, 1)) return NULL;
    n = cpp_alloc(c, sizeof(*n));
    if(!n) return NULL;
    n->sym = y;
    n->next = h;
    return n;
}

static struct hs *hs_union(struct cpp *c, struct hs *a, struct hs *b) {
    struct hs *p;

    if(!a || a == b) return b;
    for(p = b; p; p = p->next) a = hs_add(c, a, p->sym);
    return a;
}

static struct hs *hs_intersect(struct cpp *c, struct hs *a, struct hs *b) {
    struct hs *p, *r = NULL;

    if(a == b) return a;
    for(p = a; p; p = p->next)
        if(hs_has(b, p->sym)) r = hs_add(c, r, p->sym);
    return r;
}

/* --- a replacement's pieces --------------------------------------------------------------- */

static struct tok *copy_list(struct cpp *c, const struct tok *list) {
    struct tok *head = NULL, **tail = &head, *t;

    for(; list; list = list->next) {
        t = cpp_tok_copy(c, list);
        if(!t) return NULL;
        *tail = t;
        tail = &t->next;
    }
    return head;
}

/* # arg: the argument's spelling as a string literal, a space where it had white space, and a \ before
   every " and \ of a string or character in it (6.10.3.2). An argument that ends in a \ of its own would
   make a literal that never closes and swallows what follows it: that \ is dropped, and said. */
static struct tok *stringify(struct cpp *c, const struct tok *arg, const struct tok *name) {
    struct tc_buf *b = &c->scratch;
    const struct tok *t;
    size_t i;

    b->len = 0;
    tc_buf_putc(b, '"');
    for(t = arg; t; t = t->next) {
        if(t != arg && t->space) tc_buf_putc(b, ' ');
        if(t->kind == T_STRING || t->kind == T_CHAR) {
            for(i = 0; i < t->n; i++) {
                if(t->s[i] == '"' || t->s[i] == '\\') tc_buf_putc(b, '\\');
                tc_buf_putc(b, t->s[i]);
            }
        } else tc_buf_put(b, t->s, t->n);
    }
    if(!b->failed) {
        for(i = b->len; i > 1 && b->p[i - 1] == '\\'; i--) { }
        if((b->len - i) % 2) {
            b->len--;
            cpp_say_at(c, TC_WARNING, name->file, name->line, "# makes a string that ends in \\: the \\ is dropped");
        }
    }
    tc_buf_putc(b, '"');
    if(b->failed) {
        tc_buf_free(b);
        c->nomem = 1;
        return NULL;
    }
    return cpp_tok_text(c, T_STRING, b->p, b->len);
}

/* a ## b: a becomes the one token both spellings make together. 0 when they make none or several: that
   is said, and both stay as they were. */
static int paste(struct cpp *c, struct tok *a, const struct tok *b, const struct tok *name) {
    struct lexer lx;
    struct raw r;
    char *text;
    size_t n = a->n + b->n;

    if(b->kind == T_PLACEMARKER) return 1;
    if(a->kind == T_PLACEMARKER) {
        a->kind = b->kind;
        a->punct = b->punct;
        a->s = b->s;
        a->n = b->n;
        a->sym = b->sym;
        a->hs = b->hs;
        return 1;
    }
    if(cpp_spend(c, n / 32)) return 1;
    text = cpp_alloc(c, n + 2);
    if(!text) return 1;
    memcpy(text, a->s, a->n);
    memcpy(text + a->n, b->s, b->n);
    text[n] = '\n';
    text[n + 1] = 0;
    cpp_lex_init(&lx, text, n + 1, NULL, 0);
    cpp_lex(c, &lx, &r, LEX_NOQUOTE | LEX_NOCOMMENT);
    if(r.s != text || r.n != n || r.kind == T_NL || r.kind == T_EOF || r.kind == T_OTHER) {
        cpp_say_at(c, TC_ERROR, name->file, name->line, "## of \"%.40s\" and \"%.40s\" does not make one token", a->s, b->s);
        return 0;
    }
    text[n] = 0;
    a->kind = (unsigned char)r.kind;
    a->punct = (unsigned char)r.punct;
    a->s = text;
    a->n = n;
    a->sym = NULL;
    if(r.kind == T_IDENT) {
        a->sym = cpp_intern(c, text, n);
        if(a->sym) a->s = a->sym->name;
    } else if(r.kind == T_PUNCT) a->s = cpp_punct[r.punct];
    a->hs = hs_intersect(c, a->hs, b->hs);
    return 1;
}

struct call {
    const struct tok *name;
    struct tok **args;                  /* each argument as it was written; NULL: empty */
    struct tok **expanded;              /* and with its macros replaced, once it was asked for */
    unsigned char *done;
};

/* What the token b of the list stands for in this call, as a fresh list. as_written: it stands beside
   ##, where an argument goes in as it is, and an empty one as a placemarker; otherwise an argument
   comes with its own macros replaced, and may be nothing (NULL, which is also what failing gives). */
static struct tok *piece(struct cpp *c, const struct call *k, const struct mtok *b, int as_written) {
    struct tok *t;
    int i = b->param;

    if(b->op == M_STRINGIFY) t = stringify(c, k->args[i], k->name);
    else if(i >= 0 && as_written) {
        if(k->args[i]) t = copy_list(c, k->args[i]);
        else {
            t = cpp_tok_new(c);
            if(t) t->kind = T_PLACEMARKER;
        }
    } else if(i >= 0) {
        if(!k->done[i]) {
            k->expanded[i] = cpp_expand_list(c, copy_list(c, k->args[i]));
            k->done[i] = 1;
        }
        t = copy_list(c, k->expanded[i]);
    } else {
        t = cpp_tok_new(c);
        if(t) {
            t->kind = b->kind;
            t->punct = b->punct;
            t->sym = b->sym;
            t->s = b->s;
            t->n = b->n;
        }
    }
    if(t) t->space = b->space;
    return t;
}

/* The replacement of the macro named by name, called with args (NULL without parentheses), every token
   of it hidden from hs. */
static struct tok *substitute(struct cpp *c, struct macro *m, const struct tok *name, struct tok **args, struct hs *hs) {
    struct tok *head = NULL, *tail = NULL, *t, **link;
    struct hs *from = NULL, *to = NULL;
    struct call k;
    int i, n = m->nparams + m->variadic, have = 0;

    k.name = name;
    k.args = args;
    k.expanded = NULL;
    k.done = NULL;
    if(n) {
        k.expanded = cpp_alloc(c, (size_t)n * sizeof(*k.expanded));
        k.done = cpp_alloc(c, (size_t)n);
        if(!k.expanded || !k.done) return NULL;
        memset(k.done, 0, (size_t)n);
    }
    for(i = 0; i < m->nbody; i++) {
        const struct mtok *b = &m->body[i];

        if(b->op == M_PASTE && tail) {
            t = piece(c, &k, &m->body[++i], 1);
            if(!t) return NULL;
            if(paste(c, tail, t, name)) t = t->next;
        } else t = piece(c, &k, b, i + 1 < m->nbody && m->body[i + 1].op == M_PASTE);
        if(!going(c)) return NULL;
        if(!t) continue;
        if(tail) tail->next = t;
        else head = t;
        for(tail = t; tail->next; tail = tail->next) { }
    }

    for(link = &head; (t = *link) != NULL; ) {
        if(t->kind == T_PLACEMARKER) {
            *link = t->next;
            continue;
        }
        if(!have || t->hs != from) {                    /* neighbours mostly share a set: work it out once */
            from = t->hs;
            to = hs_union(c, from, hs);
            have = 1;
        }
        t->hs = to;
        t->file = name->file;                           /* the whole replacement stands where the name stood */
        t->line = name->line;
        t->bol = 0;
        t->indent = 0;
        link = &t->next;
    }
    if(head) {
        head->space = name->space;
        head->bol = name->bol;
        head->indent = name->indent;
    }
    return going(c) ? head : NULL;
}

/* __FILE__, __LINE__, __DATE__ and __TIME__: t becomes what the name stands for where t is. */
static struct tok *builtin(struct cpp *c, struct tok *t) {
    struct tc_buf *b = &c->scratch;
    const char *s;
    struct tok *n;
    int kind = T_STRING;

    b->len = 0;
    if(t->sym->special == S_LINE) {
        tc_buf_printf(b, "%d", t->line);
        kind = T_NUMBER;
    } else {
        if(t->sym->special == S_FILE) s = t->file ? t->file->name : "";
        else if(t->sym->special == S_DATE) s = c->o->date ? c->o->date : "??? ?? ????";
        else s = c->o->time ? c->o->time : "??:??:??";
        tc_buf_putc(b, '"');
        for(; *s; s++) {
            if(*s == '"' || *s == '\\') tc_buf_putc(b, '\\');
            tc_buf_putc(b, *s);
        }
        tc_buf_putc(b, '"');
    }
    if(b->failed) {
        tc_buf_free(b);
        c->nomem = 1;
        return NULL;
    }
    n = cpp_tok_text(c, kind, b->p, b->len);
    if(!n) return NULL;
    n->space = t->space;
    n->bol = t->bol;
    n->indent = t->indent;
    n->file = t->file;
    n->line = t->line;
    n->hs = t->hs;
    return n;
}

/* --- replacement -------------------------------------------------------------------------- */

static struct tok *next_of(struct cpp *c, struct stream *st, int how) {
    struct tok *t = st->head;

    if(t) {
        st->head = t->next;
        t->next = NULL;
        return t;
    }
    return st->file ? cpp_read_token(c, how) : NULL;
}

/* The arguments of a call of m, whose ( was just read: *args gets one list for each parameter, and one
   more for the variable ones. Returns the closing ), or NULL when the call cannot be made (said). */
static struct tok *arguments(struct cpp *c, struct stream *st, struct macro *m, const struct tok *name,
                             struct tok ***args) {
    struct tok **list, ***tail, *t;
    int total = m->nparams + m->variadic, cap = total ? total : 1, n = 0, depth = 0, i, ok;

    list = cpp_alloc(c, (size_t)cap * sizeof(*list));
    tail = cpp_alloc(c, (size_t)cap * sizeof(*tail));
    if(!list || !tail) return NULL;
    for(i = 0; i < cap; i++) {
        list[i] = NULL;
        tail[i] = &list[i];
    }
    for(;;) {
        t = next_of(c, st, READ_ARGS);
        if(!t) {
            if(going(c))
                cpp_say_at(c, TC_ERROR, name->file, name->line, "the arguments of macro \"%s\" have no closing )", name->s);
            return NULL;
        }
        if(cpp_is(t, P_LPAREN)) depth++;
        else if(cpp_is(t, P_RPAREN)) {
            if(depth == 0) break;
            depth--;
        } else if(cpp_is(t, P_COMMA) && depth == 0 && !(m->variadic && n == m->nparams)) {
            n++;
            continue;
        }
        if(n < cap) {
            *tail[n] = t;
            tail[n] = &t->next;
        }
    }
    n++;                                                /* arguments written; f() wrote one, an empty one */
    if(total == 0) ok = n == 1 && !list[0];
    else if(m->variadic) ok = n >= m->nparams;
    else ok = n == m->nparams;
    if(!ok) {
        cpp_say_at(c, TC_ERROR, name->file, name->line, "macro \"%s\" takes %s%d argument%s, not %d", name->s,
                   m->variadic ? "at least " : "", m->nparams, m->nparams == 1 ? "" : "s", n);
        return NULL;
    }
    *args = list;
    return t;
}

/* The next token of st with the macros in front of it replaced, or NULL at the end. */
struct tok *cpp_expand_next(struct cpp *c, struct stream *st) {
    struct tok *t, *p, *r, **args, *last;
    struct macro *m;
    struct sym *y;
    struct hs *hs;
    int space = 0;                                      /* a macro that came to nothing had white space before it */

    for(;;) {
        if(!going(c)) return NULL;
        if(st->file && !st->head && !c->hold) cpp_reset(c);     /* nothing of the last line is in flight */
        t = next_of(c, st, READ_ON);
        if(!t) return NULL;
        if(space) t->space = 1;
        if(t->kind != T_IDENT) return t;
        y = t->sym;
        if(y->special >= S_FILE && y->special <= S_TIME) return builtin(c, t);
        m = y->macro;
        if(!m || hs_has(t->hs, y)) return t;
        args = NULL;
        hs = t->hs;
        if(m->funlike) {
            p = next_of(c, st, READ_PAREN);
            if(!cpp_is(p, P_LPAREN)) {                  /* the name alone is not a call */
                if(p) {
                    p->next = st->head;
                    st->head = p;
                }
                return going(c) ? t : NULL;
            }
            p = arguments(c, st, m, t, &args);
            if(!p) continue;                            /* said; the call is dropped */
            hs = hs_intersect(c, hs, p->hs);
        }
        r = substitute(c, m, t, args, hs_add(c, hs, y));
        if(!r) {
            space = t->space;
            continue;
        }
        for(last = r; last->next; last = last->next) { }
        last->next = st->head;
        st->head = r;
    }
}

/* list with every macro in it replaced: an argument's replacement, an #if's line. */
struct tok *cpp_expand_list(struct cpp *c, struct tok *list) {
    struct tok *head = NULL, **tail = &head, *t;
    struct stream st;

    if(!list) return NULL;
    if(c->nest >= CPP_NEST_MAX) {
        if(going(c)) cpp_say(c, TC_ERROR, c->src ? c->src->lx.line : 0,
                             "macro calls nested too deeply in arguments (%d at most)", CPP_NEST_MAX);
        c->stop = 1;
        return NULL;
    }
    st.head = list;
    st.file = 0;
    c->nest++;
    while((t = cpp_expand_next(c, &st)) != NULL) {
        *tail = t;
        tail = &t->next;
    }
    c->nest--;
    return going(c) ? head : NULL;
}
