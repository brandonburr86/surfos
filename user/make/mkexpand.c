/*
SurfOS make: $(...) and the functions
----------------------
File: mkexpand.c        Date: 11/22/26
----------------------
mk_expand() copies text with its references replaced: $$ is a $, $(NAME) and ${NAME} a macro's
value (a one-letter name needs no brackets), $(NAME:a=b) its words with the ending a changed to
b (or, with a % in a, as patsubst does it), and $(function arguments) one of the functions below.
A recursive macro's value is expanded in turn; a simple one's is copied.

The functions are GNU's, as its manual describes them: subst patsubst strip findstring filter
filter-out sort word wordlist words firstword lastword dir notdir suffix basename addsuffix
addprefix join wildcard foreach if or and call origin flavor value shell error warning info.
The ones GNU has and this make has not (eval, file, realpath, abspath, let, intcmp, guile) are
refused by name: a makefile that needs one must not seem to work.

Limits: references inside references MK_EXPAND_DEPTH deep, what one line comes to MK_TEXT_MAX,
and the work for one line MK_STEPS_MAX steps, so that neither $(X) defined as $(X)$(X) nor a
foreach inside a foreach can hold the machine. While a macro's value is being read nothing frees
it: foreach and call put their names' old values aside and bring them back (bind(), unbind()).
*/

#include <string.h>
#include "mk.h"

int mk_put(struct mk *m, struct tc_buf *out, const char *s, size_t n) {
    if(n > MK_TEXT_MAX || out->len > MK_TEXT_MAX - n) {
        if(!m->stop) mk_error(m, "the text grows past %lu bytes", (unsigned long)MK_TEXT_MAX);
        return -1;
    }
    if(tc_buf_put(out, s, n)) { mk_nomem(m); return -1; }
    return 0;
}

static int put_word(struct mk *m, struct tc_buf *out, int *any, const char *s, size_t n) {
    if(*any && mk_put(m, out, " ", 1)) return -1;
    *any = 1;
    return mk_put(m, out, s, n);
}

/* Work that the size of the text does not bound is counted here. */
static int step(struct mk *m, long n) {
    m->steps += n;
    if(m->steps <= MK_STEPS_MAX) return 0;
    if(!m->stop) mk_error(m, "this line takes more than %ld steps to expand", MK_STEPS_MAX);
    return -1;
}

/* s[0] is ( or {: where its partner is, or NULL. Only brackets of its own kind count, as in GNU's. */
const char *mk_ref_end(const char *s, const char *end) {
    char open = *s, shut = open == '(' ? ')' : '}';
    int depth = 0;

    for(s++; s < end; s++) {
        if(*s == open) depth++;
        else if(*s == shut && depth-- == 0) return s;
    }
    return NULL;
}

/* The first c in s that is in no $(...) or ${...}, or NULL. */
const char *mk_find_outside(const char *s, const char *end, int c) {
    const char *e;

    for(; s < end; s++) {
        if(*s == '$' && s + 1 < end && (s[1] == '(' || s[1] == '{')) {
            e = mk_ref_end(s + 1, end);
            if(!e) return NULL;
            s = e;
        } else if(*s == c) return s;
    }
    return NULL;
}

/* --- a name given another value for a while ----------------------------------------------- */

struct binding {
    struct mk_macro *v;
    char *value;
    unsigned char origin, recursive, busy;
};

static int bind(struct mk *m, struct binding *b, const char *name, size_t n, const char *value, size_t vn) {
    struct mk_macro *v = mk_macro_find(m, name, n);
    char *copy;

    b->v = NULL;
    if(!v) {
        int stale = m->env_stale;               /* a name for a moment is nothing the commands should see */

        if(mk_macro_set(m, name, n, "", 0, MK_O_UNDEFINED, 0) < 0) return -1;
        m->env_stale = stale;
        v = mk_macro_find(m, name, n);
    }
    copy = tc_strndup(value, vn);
    if(!copy) { mk_nomem(m); return -1; }
    b->v = v;
    b->value = v->value;
    b->origin = v->origin;
    b->recursive = v->recursive;
    b->busy = v->busy;
    v->value = copy;
    v->origin = MK_O_AUTOMATIC;
    v->recursive = 0;
    v->busy = 0;
    return 0;
}

static void unbind(struct binding *b) {
    if(!b->v) return;
    tc_free(b->v->value);
    b->v->value = b->value;
    b->v->origin = b->origin;
    b->v->recursive = b->recursive;
    b->v->busy = b->busy;
}

/* --- macros ------------------------------------------------------------------------------- */

static int variable(struct mk *m, const char *name, size_t n, struct tc_buf *out) {
    struct mk_macro *v;
    int r;

    if(m->cur) {
        r = mk_auto(m, name, n, out);
        if(r) return r < 0 ? -1 : 0;
    }
    v = mk_macro_find(m, name, n);
    if(!v || v->origin == MK_O_UNDEFINED) return 0;
    if(!v->recursive) return mk_put(m, out, v->value, strlen(v->value));
    if(v->busy) {
        mk_error(m, "the macro %s refers to itself", v->name);
        return -1;
    }
    v->busy = 1;
    r = mk_expand(m, v->value, strlen(v->value), out);
    v->busy = 0;
    return r;
}

/* word with the ending a changed to b, or by the pattern a (with a %) to b */
static int subst_word(struct mk *m, struct tc_buf *out, int *any, const struct mk_str *w, const struct mk_str *a,
                      const struct mk_str *b) {
    struct mk_str stem;
    struct tc_buf t;
    int r;

    if(memchr(a->p, '%', a->n)) {
        if(!mk_pat_match(a->p, a->n, w->p, w->n, &stem)) return put_word(m, out, any, w->p, w->n);
        tc_buf_init(&t);
        if(mk_pat_put(&t, b->p, b->n, stem.p, stem.n)) { tc_buf_free(&t); mk_nomem(m); return -1; }
        r = put_word(m, out, any, t.p ? t.p : "", t.len);
        tc_buf_free(&t);
        return r;
    }
    if(w->n >= a->n && !memcmp(w->p + w->n - a->n, a->p, a->n)) {
        if(put_word(m, out, any, w->p, w->n - a->n)) return -1;
        return mk_put(m, out, b->p, b->n);
    }
    return put_word(m, out, any, w->p, w->n);
}

/* $(NAME:a=b): body is NAME, rest is a=b */
static int subst_ref(struct mk *m, const char *body, size_t n, const char *rest, const char *eq, const char *end,
                     struct tc_buf *out) {
    struct tc_buf name, a, b, val;
    struct mk_str w, sa, sb;
    const char *p, *pe;
    int r = -1, any = 0;

    tc_buf_init(&name); tc_buf_init(&a); tc_buf_init(&b); tc_buf_init(&val);
    if(mk_expand(m, body, n, &name) || mk_expand(m, rest, (size_t)(eq - rest), &a) ||
       mk_expand(m, eq + 1, (size_t)(end - eq - 1), &b)) goto done;
    if(variable(m, name.p ? name.p : "", name.len, &val)) goto done;
    sa.p = a.p ? a.p : ""; sa.n = a.len;
    sb.p = b.p ? b.p : ""; sb.n = b.len;
    p = val.p;
    pe = p ? p + val.len : p;
    r = 0;
    while(p && !r && mk_word(&p, pe, &w)) r = subst_word(m, out, &any, &w, &sa, &sb);
done:
    tc_buf_free(&name); tc_buf_free(&a); tc_buf_free(&b); tc_buf_free(&val);
    return r;
}

/* --- the functions ------------------------------------------------------------------------ */

struct call {
    struct mk_str a[MK_CALL_ARGS + 1];
    int n;
    const char *name;
};

/* Where the text find (not empty) first is in hay, or NULL; *over is set when the search took
   the line past its steps. The plain search is slow only when long beginnings of find keep
   matching (a megabyte of a's looked through for a's and a b), so the bytes compared are what is
   counted, 64 to a step: no line can make more than MK_STEPS_MAX * 64 of them. */
static const char *find_text(struct mk *m, const char *hay, size_t hn, const char *find, size_t fn, int *over) {
    const char *q;
    size_t i = 0, k, work = 0;

    while(fn <= hn && i <= hn - fn) {
        q = memchr(hay + i, find[0], hn - fn - i + 1);
        if(!q) return NULL;
        i = (size_t)(q - hay);
        for(k = 1; k < fn && hay[i + k] == find[k]; k++);
        if(k == fn) return q;
        work += k;
        if(work >= 64) {
            if(step(m, (long)(work / 64))) { *over = 1; return NULL; }
            work %= 64;
        }
        i++;
    }
    return NULL;
}

static int fn_subst(struct mk *m, struct call *c, struct tc_buf *out) {
    const char *s = c->a[2].p, *end = s + c->a[2].n, *hit;
    size_t fn = c->a[0].n;
    int over = 0;

    if(!fn) {                                   /* nothing to look for: the text, and "to" after it */
        if(mk_put(m, out, s, c->a[2].n)) return -1;
        return mk_put(m, out, c->a[1].p, c->a[1].n);
    }
    while(s < end) {
        hit = find_text(m, s, (size_t)(end - s), c->a[0].p, fn, &over);
        if(over) return -1;
        if(!hit) return mk_put(m, out, s, (size_t)(end - s));
        if(mk_put(m, out, s, (size_t)(hit - s)) || mk_put(m, out, c->a[1].p, c->a[1].n)) return -1;
        s = hit + fn;
    }
    return 0;
}

static int fn_patsubst(struct mk *m, struct call *c, struct tc_buf *out) {
    const char *p = c->a[2].p, *end = p + c->a[2].n;
    struct mk_str w, stem;
    struct tc_buf t;
    int any = 0, r = 0;

    tc_buf_init(&t);
    while(!r && mk_word(&p, end, &w)) {
        if(!mk_pat_match(c->a[0].p, c->a[0].n, w.p, w.n, &stem)) r = put_word(m, out, &any, w.p, w.n);
        else {
            t.len = 0;
            if(memchr(c->a[0].p, '%', c->a[0].n)) mk_pat_put(&t, c->a[1].p, c->a[1].n, stem.p, stem.n);
            else tc_buf_put(&t, c->a[1].p, c->a[1].n);
            if(t.failed) { mk_nomem(m); r = -1; }
            else r = put_word(m, out, &any, t.p ? t.p : "", t.len);
        }
    }
    tc_buf_free(&t);
    return r;
}

static int fn_strip(struct mk *m, struct call *c, struct tc_buf *out) {
    const char *p = c->a[0].p, *end = p + c->a[0].n;
    struct mk_str w;
    int any = 0;

    while(mk_word(&p, end, &w)) if(put_word(m, out, &any, w.p, w.n)) return -1;
    return 0;
}

static int fn_findstring(struct mk *m, struct call *c, struct tc_buf *out) {
    int over = 0;

    if(!c->a[0].n || !find_text(m, c->a[1].p, c->a[1].n, c->a[0].p, c->a[0].n, &over)) return over ? -1 : 0;
    return mk_put(m, out, c->a[0].p, c->a[0].n);
}

/* filter and filter-out: the words of the text that match one of the patterns, or none of them */
static int fn_filter(struct mk *m, struct call *c, struct tc_buf *out) {
    const char *p = c->a[1].p, *end = p + c->a[1].n, *q, *qe = c->a[0].p + c->a[0].n;
    int keep = c->name[6] != '-', any = 0, hit;
    struct mk_str w, pat, stem;

    while(mk_word(&p, end, &w)) {
        hit = 0;
        q = c->a[0].p;
        while(!hit && mk_word(&q, qe, &pat)) {
            if(step(m, 1)) return -1;
            hit = mk_pat_match(pat.p, pat.n, w.p, w.n, &stem);
        }
        if(hit == keep && put_word(m, out, &any, w.p, w.n)) return -1;
    }
    return 0;
}

static int fn_sort(struct mk *m, struct call *c, struct tc_buf *out) {
    const char *p = c->a[0].p, *end = p + c->a[0].n;
    struct mk_str w, *v;
    size_t n = 0, i;
    int any = 0, r = 0;

    while(mk_word(&p, end, &w)) n++;
    if(!n) return 0;
    if(step(m, (long)n)) return -1;
    v = tc_malloc(n * sizeof(*v));
    if(!v) { mk_nomem(m); return -1; }
    p = c->a[0].p;
    for(i = 0; i < n; i++) mk_word(&p, end, &v[i]);
    mk_sort(v, n);
    for(i = 0; i < n && !r; i++)
        if(!i || v[i].n != v[i - 1].n || memcmp(v[i].p, v[i - 1].p, v[i].n)) r = put_word(m, out, &any, v[i].p, v[i].n);
    tc_free(v);
    return r;
}

/* a count from 0 to a million, or -1: more words than that no line can have */
static long number(struct mk *m, const struct mk_str *a, const char *fn) {
    const char *s = a->p;
    size_t n = mk_trim(&s, a->n), i;
    long v = 0;

    for(i = 0; i < n; i++) {
        if(s[i] < '0' || s[i] > '9') { n = 0; break; }
        if(v < 100000000L) v = v * 10 + (s[i] - '0');
    }
    if(!n) {
        mk_error(m, "the function %s wants a number, not '%.*s'", fn, (int)(a->n > 40 ? 40 : a->n), a->p);
        return -1;
    }
    return v;
}

static int fn_word(struct mk *m, struct call *c, struct tc_buf *out) {
    const char *p = c->a[1].p, *end = p + c->a[1].n;
    long want = number(m, &c->a[0], "word"), i = 0;
    struct mk_str w;

    if(want < 0) return -1;
    if(!want) { mk_error(m, "the function word counts from 1"); return -1; }
    while(mk_word(&p, end, &w)) if(++i == want) return mk_put(m, out, w.p, w.n);
    return 0;
}

static int fn_wordlist(struct mk *m, struct call *c, struct tc_buf *out) {
    const char *p = c->a[2].p, *end = p + c->a[2].n;
    long from = number(m, &c->a[0], "wordlist"), to, i = 0;
    struct mk_str w;
    int any = 0;

    if(from < 0 || (to = number(m, &c->a[1], "wordlist")) < 0) return -1;
    if(!from) { mk_error(m, "the function wordlist counts from 1"); return -1; }
    while(mk_word(&p, end, &w)) {
        i++;
        if(i >= from && i <= to && put_word(m, out, &any, w.p, w.n)) return -1;
    }
    return 0;
}

static int fn_words(struct mk *m, struct call *c, struct tc_buf *out) {
    const char *p = c->a[0].p, *end = p + c->a[0].n;
    struct mk_str w;
    char text[16];
    long n = 0;
    int i = 16;

    while(mk_word(&p, end, &w)) n++;
    do text[--i] = (char)('0' + n % 10); while((n /= 10) > 0);
    return mk_put(m, out, text + i, (size_t)(16 - i));
}

static int fn_firstword(struct mk *m, struct call *c, struct tc_buf *out) {
    const char *p = c->a[0].p, *end = p + c->a[0].n;
    struct mk_str w, last;
    int first = c->name[0] == 'f';

    last.p = NULL;
    last.n = 0;
    while(mk_word(&p, end, &w)) {
        last = w;
        if(first) break;
    }
    return last.p ? mk_put(m, out, last.p, last.n) : 0;
}

/* dir, notdir, suffix and basename: each word's part */
static int fn_part(struct mk *m, struct call *c, struct tc_buf *out) {
    const char *p = c->a[0].p, *end = p + c->a[0].n;
    struct mk_str w;
    int any = 0, r = 0, dot;
    size_t d;
    char which = c->name[0];

    while(!r && mk_word(&p, end, &w)) {
        d = mk_dir_len(w.p, w.n);
        dot = mk_suffix_at(w.p, w.n);
        if(which == 'd') r = d ? put_word(m, out, &any, w.p, d) : put_word(m, out, &any, "./", 2);
        else if(which == 'n') r = put_word(m, out, &any, w.p + d, w.n - d);
        else if(which == 's') { if(dot >= 0) r = put_word(m, out, &any, w.p + dot, w.n - (size_t)dot); }
        else r = put_word(m, out, &any, w.p, dot >= 0 ? (size_t)dot : w.n);
    }
    return r;
}

/* addsuffix and addprefix */
static int fn_add(struct mk *m, struct call *c, struct tc_buf *out) {
    const char *p = c->a[1].p, *end = p + c->a[1].n;
    int any = 0, suffix = c->name[3] == 's';
    struct mk_str w;

    while(mk_word(&p, end, &w)) {
        if(suffix) {
            if(put_word(m, out, &any, w.p, w.n) || mk_put(m, out, c->a[0].p, c->a[0].n)) return -1;
        } else if(put_word(m, out, &any, c->a[0].p, c->a[0].n) || mk_put(m, out, w.p, w.n)) return -1;
    }
    return 0;
}

static int fn_join(struct mk *m, struct call *c, struct tc_buf *out) {
    const char *p = c->a[0].p, *pe = p + c->a[0].n, *q = c->a[1].p, *qe = q + c->a[1].n;
    struct mk_str a, b;
    int any = 0, ha, hb;

    for(;;) {
        ha = mk_word(&p, pe, &a);
        hb = mk_word(&q, qe, &b);
        if(!ha && !hb) return 0;
        if(put_word(m, out, &any, "", 0)) return -1;
        if(ha && mk_put(m, out, a.p, a.n)) return -1;
        if(hb && mk_put(m, out, b.p, b.n)) return -1;
    }
}

static int fn_wildcard(struct mk *m, struct call *c, struct tc_buf *out) {
    const char *p = c->a[0].p, *end = p + c->a[0].n, *s, *se;
    struct mk_str w;
    struct tc_buf names;
    int any = 0, count, r = 0;

    tc_buf_init(&names);
    while(!r && mk_word(&p, end, &w)) {
        names.len = 0;
        count = 0;
        r = mk_glob(m, w.p, w.n, &names, &count);
        s = names.p;
        se = s ? s + names.len : s;
        for(; !r && s < se; s += strlen(s) + 1) r = put_word(m, out, &any, s, strlen(s));
    }
    tc_buf_free(&names);
    return r;
}

static int fn_foreach(struct mk *m, struct call *c, struct tc_buf *out) {
    struct tc_buf name, list;
    struct binding b;
    struct mk_str w;
    const char *p, *end, *nm;
    size_t nn;
    int r = -1, any = 0;

    tc_buf_init(&name); tc_buf_init(&list);
    if(mk_expand(m, c->a[0].p, c->a[0].n, &name) || mk_expand(m, c->a[1].p, c->a[1].n, &list)) goto done;
    nm = name.p ? name.p : "";
    nn = mk_trim(&nm, name.len);
    p = list.p;
    end = p ? p + list.len : p;
    r = 0;
    while(p && !r && mk_word(&p, end, &w)) {
        if(step(m, 1) || bind(m, &b, nm, nn, w.p, w.n)) { r = -1; break; }
        if(any) r = mk_put(m, out, " ", 1);
        any = 1;
        if(!r) r = mk_expand(m, c->a[2].p, c->a[2].n, out);
        unbind(&b);
    }
done:
    tc_buf_free(&name); tc_buf_free(&list);
    return r;
}

/* Is the argument, expanded, anything at all? 1, 0, or -1. For if, its blanks do not count. */
static int truth(struct mk *m, const struct mk_str *a, struct tc_buf *keep) {
    const char *s = a->p;
    size_t n = mk_trim(&s, a->n);

    keep->len = 0;
    if(mk_expand(m, s, n, keep)) return -1;
    return keep->len != 0;
}

static int fn_if(struct mk *m, struct call *c, struct tc_buf *out) {
    struct tc_buf t;
    int yes;

    tc_buf_init(&t);
    yes = truth(m, &c->a[0], &t);
    tc_buf_free(&t);
    if(yes < 0) return -1;
    if(yes) return mk_expand(m, c->a[1].p, c->a[1].n, out);
    return c->n > 2 ? mk_expand(m, c->a[2].p, c->a[2].n, out) : 0;
}

/* or: the first argument that is not empty. and: the last one, when none is empty. */
static int fn_or(struct mk *m, struct call *c, struct tc_buf *out) {
    struct tc_buf t;
    int i, yes = 0, is_or = c->name[0] == 'o', r = 0;

    tc_buf_init(&t);
    for(i = 0; i < c->n; i++) {
        yes = truth(m, &c->a[i], &t);
        if(yes < 0) { r = -1; break; }
        if(is_or ? yes : !yes) break;
    }
    if(!r && yes > 0 && (is_or || i == c->n)) r = mk_put(m, out, t.p, t.len);
    tc_buf_free(&t);
    return r;
}

struct function;
static const struct function *function_named(const char *s, size_t n);
static int function_max(const struct function *f);
static int function_call(struct mk *m, const struct function *f, struct call *c, struct tc_buf *out);

static int fn_call(struct mk *m, struct call *c, struct tc_buf *out) {
    struct binding b[MK_CALL_ARGS + 1];
    const struct function *f;
    struct mk_macro *v;
    struct call inner;
    const char *nm = c->a[0].p;
    size_t nn = mk_trim(&nm, c->a[0].n);
    char num[4];
    int i, k, r = 0, bound = 0;

    f = function_named(nm, nn);
    if(f) {                                     /* $(call subst,a,b,text) is $(subst a,b,text) */
        inner = *c;
        for(i = 0; i < MK_CALL_ARGS; i++) inner.a[i] = c->a[i + 1];
        inner.n = c->n - 1;
        /* with no argument at all, a function of one argument gives nothing, as in GNU's (its minimum there is
           none); any other with too few is the mistake it is when written out */
        if(!inner.n && function_max(f) == 1) return 0;
        return function_call(m, f, &inner, out);
    }
    /* every number a call could have set is set, so that $(3) inside is never an outer call's */
    for(i = 0; i <= MK_CALL_ARGS && !r; i++) {
        k = 0;
        if(i >= 10) num[k++] = (char)('0' + i / 10);
        num[k++] = (char)('0' + i % 10);
        if(!i) r = bind(m, &b[i], num, (size_t)k, nm, nn);
        else if(i < c->n) r = bind(m, &b[i], num, (size_t)k, c->a[i].p, c->a[i].n);
        else r = bind(m, &b[i], num, (size_t)k, "", 0);
        if(!r) bound = i + 1;
    }
    v = r ? NULL : mk_macro_find(m, nm, nn);
    if(v && v->origin != MK_O_UNDEFINED) {
        if(v->recursive) r = mk_expand(m, v->value, strlen(v->value), out);
        else r = mk_put(m, out, v->value, strlen(v->value));
    }
    for(i = bound; i-- > 0; ) unbind(&b[i]);
    return r;
}

static struct mk_macro *named(struct mk *m, const struct mk_str *a) {
    const char *s = a->p;
    size_t n = mk_trim(&s, a->n);
    struct mk_macro *v = mk_macro_find(m, s, n);

    return v && v->origin != MK_O_UNDEFINED ? v : NULL;
}

static int fn_origin(struct mk *m, struct call *c, struct tc_buf *out) {
    struct mk_macro *v = named(m, &c->a[0]);
    const char *s = mk_origin_name(v ? v->origin : MK_O_UNDEFINED), *nm = c->a[0].p;
    size_t n = mk_trim(&nm, c->a[0].n);

    /* as GNU's says it: -e's macro is "environment" until the makefile tries to set it */
    if(v && v->origin == MK_O_ENV_OVERRIDE && !v->contested) s = mk_origin_name(MK_O_ENV);
    /* $@ and the rest, as GNU's says them: automatic inside a recipe, whatever a makefile set under the name (the
       recipe's own is what a reference gives); outside one only the D and F forms are, and only while nothing set them */
    if(n >= 1 && n <= 2 && strchr("@%<?^+|*", nm[0]) && (n == 1 || nm[1] == 'D' || nm[1] == 'F') && (m->cur || (n == 2 && !v)))
        s = mk_origin_name(MK_O_AUTOMATIC);
    return mk_put(m, out, s, strlen(s));
}

static int fn_flavor(struct mk *m, struct call *c, struct tc_buf *out) {
    struct mk_macro *v = named(m, &c->a[0]);
    const char *s = !v ? "undefined" : v->recursive ? "recursive" : "simple";

    return mk_put(m, out, s, strlen(s));
}

static int fn_value(struct mk *m, struct call *c, struct tc_buf *out) {
    struct mk_macro *v = named(m, &c->a[0]);

    return v ? mk_put(m, out, v->value, strlen(v->value)) : 0;
}

/* What the command wrote, its line ends made spaces and the last ones dropped. */
int mk_shell(struct mk *m, const char *text, size_t len, struct tc_buf *out) {
    struct tc_buf cmd, got;
    size_t i, n;
    int r = -1, status;

    tc_buf_init(&cmd); tc_buf_init(&got);
    if(mk_export_all(m)) goto done;
    if(tc_buf_put(&cmd, text, len) || tc_buf_terminate(&cmd)) { mk_nomem(m); goto done; }
    status = m->host->shell(m->host->ctx, cmd.p, &got);
    if(got.failed) { mk_nomem(m); goto done; }
    if(status < 0) mk_warn(m, "the command of $(shell) or != could not be started: %s", strerror(-status));
    /* a 0 byte is dropped, before anything else looks: a makefile's text has none, and a name with one in it
       would end there for everything that takes names as C strings */
    for(i = n = 0; i < got.len; i++) if(got.p[i]) got.p[n++] = got.p[i];
    while(n && (got.p[n - 1] == '\n' || got.p[n - 1] == '\r')) n--;
    for(i = 0; i < n; i++) {
        if(got.p[i] == '\r' && i + 1 < n && got.p[i + 1] == '\n') continue;
        if(mk_put(m, out, got.p[i] == '\n' ? " " : got.p + i, 1)) goto done;
    }
    r = 0;
done:
    tc_buf_free(&cmd); tc_buf_free(&got);
    return r;
}

static int fn_shell(struct mk *m, struct call *c, struct tc_buf *out) {
    return mk_shell(m, c->a[0].p, c->a[0].n, out);
}

static int fn_say(struct mk *m, struct call *c, struct tc_buf *out) {
    int n = c->a[0].n > 400 ? 400 : (int)c->a[0].n;

    (void)out;
    if(c->name[0] == 'e') {
        mk_error(m, "%.*s", n, c->a[0].p);
        return -1;
    }
    if(c->name[0] == 'w') mk_warn(m, "%.*s", n, c->a[0].p);
    else {
        m->host->print(m->host->ctx, c->a[0].p, c->a[0].n);
        m->host->print(m->host->ctx, "\n", 1);
    }
    return 0;
}

static int fn_absent(struct mk *m, struct call *c, struct tc_buf *out) {
    (void)out;
    mk_error(m, "the function %s is not in SurfOS's make", c->name);
    return -1;
}

static const struct function {
    const char *name;
    int min, max;               /* arguments; commas past max belong to the last one */
    int lazy;                   /* the function expands its arguments itself */
    int (*fn)(struct mk *m, struct call *c, struct tc_buf *out);
} functions[] = {
    { "subst", 3, 3, 0, fn_subst },             { "patsubst", 3, 3, 0, fn_patsubst },
    { "strip", 1, 1, 0, fn_strip },             { "findstring", 2, 2, 0, fn_findstring },
    { "filter", 2, 2, 0, fn_filter },           { "filter-out", 2, 2, 0, fn_filter },
    { "sort", 1, 1, 0, fn_sort },               { "word", 2, 2, 0, fn_word },
    { "wordlist", 3, 3, 0, fn_wordlist },       { "words", 1, 1, 0, fn_words },
    { "firstword", 1, 1, 0, fn_firstword },     { "lastword", 1, 1, 0, fn_firstword },
    { "dir", 1, 1, 0, fn_part },                { "notdir", 1, 1, 0, fn_part },
    { "suffix", 1, 1, 0, fn_part },             { "basename", 1, 1, 0, fn_part },
    { "addsuffix", 2, 2, 0, fn_add },           { "addprefix", 2, 2, 0, fn_add },
    { "join", 2, 2, 0, fn_join },               { "wildcard", 1, 1, 0, fn_wildcard },
    { "foreach", 3, 3, 1, fn_foreach },         { "if", 2, 3, 1, fn_if },
    { "or", 1, MK_CALL_ARGS, 1, fn_or },        { "and", 1, MK_CALL_ARGS, 1, fn_or },
    { "call", 1, MK_CALL_ARGS, 0, fn_call },    { "origin", 1, 1, 0, fn_origin },
    { "flavor", 1, 1, 0, fn_flavor },           { "value", 1, 1, 0, fn_value },
    { "shell", 1, 1, 0, fn_shell },             { "error", 1, 1, 0, fn_say },
    { "warning", 1, 1, 0, fn_say },             { "info", 1, 1, 0, fn_say },
    { "eval", 1, 1, 1, fn_absent },             { "file", 1, 1, 1, fn_absent },
    { "realpath", 1, 1, 1, fn_absent },         { "abspath", 1, 1, 1, fn_absent },
    { "let", 1, 1, 1, fn_absent },              { "intcmp", 1, 1, 1, fn_absent },
    { "guile", 1, 1, 1, fn_absent },
};

static const struct function *function_named(const char *s, size_t n) {
    size_t i;

    for(i = 0; i < sizeof(functions) / sizeof(functions[0]); i++)
        if(strlen(functions[i].name) == n && !memcmp(functions[i].name, s, n)) return &functions[i];
    return NULL;
}

/* body begins with a function's name and a blank: which one, and where its arguments begin */
static const struct function *function_of(const char *body, size_t n, size_t *args) {
    const struct function *f;
    size_t k = 0;

    while(k < n && ((body[k] >= 'a' && body[k] <= 'z') || body[k] == '-')) k++;
    if(!k || k == n || !mk_space((unsigned char)body[k])) return NULL;
    f = function_named(body, k);
    if(!f) return NULL;
    while(k < n && mk_space((unsigned char)body[k])) k++;
    *args = k;
    return f;
}

static int function_max(const struct function *f) {
    return f->max;
}

/* the function on arguments that are expanded already (or its own to expand) */
static int function_call(struct mk *m, const struct function *f, struct call *c, struct tc_buf *out) {
    int i;

    if(c->n < f->min) {
        mk_error(m, "the function %s takes %d argument%s, and has %d", f->name, f->min, f->min == 1 ? "" : "s", c->n);
        return -1;
    }
    for(i = c->n; i <= MK_CALL_ARGS; i++) { c->a[i].p = ""; c->a[i].n = 0; }
    c->name = f->name;
    return f->fn(m, c, out);
}

/* The arguments, cut at the commas that are in no brackets of the call's own kind, expanded
   unless the function does that itself, and the function. */
static int function(struct mk *m, const struct function *f, const char *s, size_t n, char open, struct tc_buf *out) {
    char shut = open == '(' ? ')' : '}';
    const char *end = s + n, *p = s, *start = s;
    struct call c;
    struct tc_buf args;
    size_t off[MK_CALL_ARGS + 2];
    int depth = 0, i, r = -1;

    c.n = 0;
    c.name = f->name;
    for(;; p++) {
        if(p < end && *p == open) depth++;
        else if(p < end && *p == shut) depth--;
        if(p < end && *p == ',' && !depth && c.n + 1 == f->max && f->max == MK_CALL_ARGS) {
            /* call, or and and take any number: past the limit the rest must not quietly join the last one */
            mk_error(m, "the function %s has more than %d arguments", f->name, MK_CALL_ARGS - (f->fn == fn_call));
            return -1;
        }
        if(p == end || (*p == ',' && !depth && c.n + 1 < f->max)) {
            c.a[c.n].p = start;
            c.a[c.n].n = (size_t)(p - start);
            c.n++;
            start = p + 1;
            if(p == end) break;
        }
    }
    if(step(m, 1)) return -1;
    if(f->lazy) return function_call(m, f, &c, out);
    tc_buf_init(&args);
    for(i = 0; i < c.n; i++) {
        off[i] = args.len;
        if(mk_expand(m, c.a[i].p, c.a[i].n, &args)) goto done;
        if(tc_buf_putc(&args, 0)) { mk_nomem(m); goto done; }
    }
    off[c.n] = args.len;
    for(i = 0; i < c.n; i++) {
        c.a[i].p = args.p + off[i];
        c.a[i].n = off[i + 1] - off[i] - 1;
    }
    r = function_call(m, f, &c, out);
done:
    tc_buf_free(&args);
    return r;
}

/* What stands between $( and ): a function, NAME:a=b, or a name (which may hold references). */
static int reference(struct mk *m, const char *body, size_t n, char open, struct tc_buf *out) {
    const char *end = body + n, *colon, *eq;
    const struct function *f;
    struct tc_buf name;
    size_t args = 0;
    int r;

    if(step(m, 1)) return -1;
    f = function_of(body, n, &args);
    if(f) return function(m, f, body + args, n - args, open, out);
    colon = mk_find_outside(body, end, ':');
    eq = colon ? mk_find_outside(colon + 1, end, '=') : NULL;
    if(eq) return subst_ref(m, body, (size_t)(colon - body), colon + 1, eq, end, out);
    if(!memchr(body, '$', n)) return variable(m, body, n, out);
    tc_buf_init(&name);
    r = mk_expand(m, body, n, &name);
    if(!r) r = variable(m, name.p ? name.p : "", name.len, out);
    tc_buf_free(&name);
    return r;
}

int mk_expand(struct mk *m, const char *s, size_t n, struct tc_buf *out) {
    const char *end = s + n, *p, *shut;
    int r = 0;

    if(m->stop) return -1;
    if(!m->depth) m->steps = 0;
    if(m->depth >= MK_EXPAND_DEPTH) {
        mk_error(m, "references are more than %d deep", MK_EXPAND_DEPTH);
        return -1;
    }
    m->depth++;
    while(s < end && !r) {
        p = memchr(s, '$', (size_t)(end - s));
        if(!p) { r = mk_put(m, out, s, (size_t)(end - s)); break; }
        if(mk_put(m, out, s, (size_t)(p - s))) { r = -1; break; }
        s = p + 1;
        if(s == end) { r = mk_put(m, out, "$", 1); break; }
        if(*s == '$') { r = mk_put(m, out, "$", 1); s++; }
        else if(*s == '(' || *s == '{') {
            shut = mk_ref_end(s, end);
            if(!shut) {
                mk_error(m, "a $%c is not closed", *s);
                r = -1;
            } else {
                r = reference(m, s + 1, (size_t)(shut - s - 1), *s, out);
                s = shut + 1;
            }
        } else {
            r = step(m, 1) ? -1 : variable(m, s, 1, out);
            s++;
        }
    }
    m->depth--;
    return r;
}

/* --- wildcards ---------------------------------------------------------------------------- */

/* The names that match pat, sorted, each followed by a 0, appended to out. The pattern is taken
   a part at a time: a part without * ? [ is only joined on, one with them is matched against the
   folder's names (a name that begins with a dot only by a part that does). What is left must be
   there. */
int mk_glob(struct mk *m, const char *pat, size_t n, struct tc_buf *out, int *count) {
    struct tc_buf cur, next, names, t;
    const char *p = pat, *end = pat + n, *slash, *s, *se, *q, *qe;
    struct mk_str *v = NULL;
    size_t part, k = 0, i;
    unsigned long when;
    int last, r = -1;

    tc_buf_init(&cur); tc_buf_init(&next); tc_buf_init(&names); tc_buf_init(&t);
    if(tc_buf_putc(&cur, 0)) goto nomem;                        /* one beginning: nothing */
    while(p < end) {
        slash = memchr(p, '/', (size_t)(end - p));
        part = slash ? (size_t)(slash - p) : (size_t)(end - p);
        last = !slash;
        next.len = 0;
        k = 0;
        s = cur.p;
        se = s ? s + cur.len : s;
        for(; s < se; s += strlen(s) + 1) {
            if(!mk_has_glob(p, part)) {
                tc_buf_puts(&next, s);
                tc_buf_put(&next, p, part);
                if(!last) tc_buf_putc(&next, '/');
                tc_buf_putc(&next, 0);
                k++;
                continue;
            }
            names.len = 0;
            if(m->host->list(m->host->ctx, *s ? s : ".", &names) < 0) continue;
            if(names.failed) goto nomem;
            q = names.p;
            qe = q ? q + names.len : q;
            for(; q < qe; q += strlen(q) + 1) {
                if(step(m, 1)) goto done;
                if((*q == '.' && *p != '.') || !mk_glob_match(p, part, q, strlen(q))) continue;
                if(++k > MK_GLOB_MAX) {
                    mk_error(m, "more than %d names match %.*s", MK_GLOB_MAX, (int)(n > 60 ? 60 : n), pat);
                    goto done;
                }
                tc_buf_puts(&next, s);
                tc_buf_puts(&next, q);
                if(!last) tc_buf_putc(&next, '/');
                tc_buf_putc(&next, 0);
            }
        }
        if(next.failed) goto nomem;
        t = cur; cur = next; next = t;
        p = slash ? slash + 1 : end;
    }
    /* what is there, in order */
    if(k) {
        v = tc_malloc(k * sizeof(*v));
        if(!v) goto nomem;
    }
    i = 0;
    s = cur.p;
    se = s ? s + cur.len : s;
    for(; s < se && i < k; s += strlen(s) + 1) {
        if(!*s || !m->host->mtime(m->host->ctx, s, &when)) continue;
        v[i].p = s;
        v[i].n = strlen(s);
        i++;
    }
    mk_sort(v, i);
    for(k = 0; k < i; k++) {
        if(tc_buf_put(out, v[k].p, v[k].n) || tc_buf_putc(out, 0)) goto nomem;
        (*count)++;
    }
    r = 0;
    goto done;
nomem:
    mk_nomem(m);
done:
    tc_free(v);
    tc_buf_free(&cur); tc_buf_free(&next); tc_buf_free(&names);
    return r;
}
