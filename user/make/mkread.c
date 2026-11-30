/*
SurfOS make: reading a makefile
----------------------
File: mkread.c  Date: 11/22/26
----------------------
A makefile is read a line at a time and each line is acted on at once, as POSIX and GNU's manual
describe:

  - A line that starts with a tab after a rule is one of the rule's commands. It is kept as it
    is (a \ at its end takes the next line too, the \ and the line end staying in it) and
    expanded only when it runs.
  - Any other line: a \ at the end joins the next line on with one space; a # that no \ stands
    before starts a comment. Then, in this order: a conditional (ifeq ifneq ifdef ifndef else
    endif), a directive (define ... endef, include, -include, sinclude, export, unexport,
    override, undefine), a macro (NAME = := ::= ?= += != value), or a rule.
  - A rule: targets : prerequisites [| order-only ones] [; command]. A % in the first target
    makes it a pattern rule; "targets : pattern : prerequisites" is a static pattern rule; names
    with * ? [ become the files that match. The targets that begin with a dot and mean something
    (.PHONY .SUFFIXES .DEFAULT .SILENT .IGNORE .DELETE_ON_ERROR .PRECIOUS .SECONDARY
    .INTERMEDIATE; .NOTPARALLEL .POSIX taken and without effect here, where make runs one
    command at a time) are acted on.

What this make does not do is said with the line and stops the reading, never passed over: rules
with ::, a macro for one target (target: NAME = value), several pattern targets in one rule, vpath,
.ONESHELL, .SECONDEXPANSION, override define. A makefile is not remade and read again.

Reading stops at the first mistake: what follows one is too often only its echo.
*/

#include <errno.h>
#include <string.h>
#include "mk.h"

struct cond {
    unsigned char active;       /* the lines here are read (and every conditional around is active) */
    unsigned char taken;        /* a branch of this conditional was true already */
    unsigned char else_seen;
};

struct reader {
    struct mk *m;
    const char *name;           /* the file, for the recipes' messages */
    const char *p, *end;
    int line;                   /* lines taken so far */
    const char *line_start;     /* the last line, where rule() and logical() count from */
    struct tc_buf whole;        /* the last line as it was before its comment went */
    size_t semi_out, semi_in;   /* its first ; outside brackets: where in the line, and where in whole */
    int has_semi;
    int in_rule;                /* a line with a tab belongs to the rule above */
    struct tc_buf targets;      /* that rule's targets: struct target */
    char *ptarget;              /* or its pattern, waiting to see whether a recipe comes */
    struct mk_pdep *pdeps;
    int pending;
    int is_default;             /* .DEFAULT: its recipe is the one for targets without rules */
    struct mk_cmd *cmd;         /* the recipe being read, once it has a line */
    struct cond cond[MK_COND_DEPTH];
    int ncond;
};

struct target {
    struct mk_file *f;
    struct mk_dep *before;      /* the last prerequisite earlier rules gave it, or NULL */
};

static int skipping(const struct reader *r) {
    return r->ncond && !r->cond[r->ncond - 1].active;
}

/* --- lines -------------------------------------------------------------------------------- */

static int phys(struct reader *r, const char **s, size_t *n) {
    const char *nl;

    if(r->p >= r->end) return 0;
    nl = memchr(r->p, '\n', (size_t)(r->end - r->p));
    *s = r->p;
    *n = nl ? (size_t)(nl - r->p) : (size_t)(r->end - r->p);
    r->p = nl ? nl + 1 : r->end;
    r->line++;
    if(*n && (*s)[*n - 1] == '\r') (*n)--;      /* a file written on Windows */
    return 1;
}

/* does the line end in a \ that no \ before it makes a plain one? */
static int continues(const char *s, size_t n) {
    size_t k = 0;

    while(k < n && s[n - 1 - k] == '\\') k++;
    return (int)(k & 1);
}

static int too_long(struct reader *r, struct tc_buf *line) {
    if(line->failed) { mk_nomem(r->m); return 1; }
    if(line->len <= MK_TEXT_MAX) return 0;
    mk_error(r->m, "a line is longer than %lu bytes", (unsigned long)MK_TEXT_MAX);
    return 1;
}

/* A line that is no command, its continuation lines joined on, without its comment. A # with
   an odd number of \ before it is a plain #; the \ before a # are halved either way, as in
   GNU's. A rule's command after ; is the shell's text, where a # is no comment of make's: the
   line is kept whole too, with the place of its first ; (rule() takes the command from there). */
static int logical(struct reader *r, struct tc_buf *line) {
    const char *s;
    size_t n, i, o = 0, k;
    int more, cont = 0, depth = 0;

    line->len = 0;
    r->m->line = r->line + 1;
    while(phys(r, &s, &n)) {
        if(cont) while(n && mk_blank((unsigned char)*s)) { s++; n--; }
        more = continues(s, n);
        if(more) {
            n--;
            while(n && mk_blank((unsigned char)s[n - 1])) n--;
        }
        tc_buf_put(line, s, n);
        if(!more) break;
        tc_buf_putc(line, ' ');
        cont = 1;
        if(line->len > MK_TEXT_MAX) break;
    }
    if(tc_buf_terminate(line)) mk_nomem(r->m);
    if(too_long(r, line)) return -1;
    r->whole.len = 0;
    r->has_semi = 0;
    if(tc_buf_put(&r->whole, line->p, line->len + 1)) {
        mk_nomem(r->m);
        return -1;
    }
    for(i = 0; i < line->len; i++) {
        char c = line->p[i];

        if(c == '#') {
            k = 0;
            while(k < o && line->p[o - 1 - k] == '\\') k++;
            o -= (k + 1) / 2;                   /* \\# is a \ and a comment, \# a #, \\\# a \ and a # */
            if(!(k & 1)) break;                 /* a comment: the rest is not read */
        } else if(c == '$' && (line->p[i + 1] == '(' || line->p[i + 1] == '{')) depth++;
        else if((c == ')' || c == '}') && depth) depth--;
        else if(c == ';' && !depth && !r->has_semi) {
            r->has_semi = 1;
            r->semi_out = o;
            r->semi_in = i;
        }
        line->p[o++] = c;
    }
    line->len = o;
    line->p[o] = 0;
    return 0;
}

/* s begins with the word and a blank or its end: what follows the word, or NULL */
static const char *keyword(const char *s, const char *word) {
    size_t n = strlen(word);

    if(strncmp(s, word, n) || (s[n] && !mk_blank((unsigned char)s[n]))) return NULL;
    s += n;
    while(mk_blank((unsigned char)*s)) s++;
    return s;
}

/* --- recipes ------------------------------------------------------------------------------ */

/* The recipe gets its first line: now it is the recipe of the rule's targets. The prerequisites
   this rule named go before those of earlier rules for the same target, as in GNU's: $< is the
   first prerequisite of the rule that has the recipe. */
static int open_recipe(struct reader *r, int line) {
    struct mk *m = r->m;
    struct target t;
    struct mk_file *f;
    struct mk_dep *mine;
    size_t i, n = r->targets.len / sizeof(t);

    r->cmd = mk_alloc(m, sizeof(*r->cmd));
    if(!r->cmd) return -1;
    r->cmd->file = r->name;
    r->cmd->line = line;
    r->cmd->builtin = (unsigned char)m->builtin;
    if(r->is_default) m->default_cmd = r->cmd;
    for(i = 0; i < n; i++) {
        memcpy(&t, r->targets.p + i * sizeof(t), sizeof(t));
        f = t.f;
        if(f->cmd && !f->cmd->builtin && !m->builtin) {
            mk_warn(m, "a second recipe for %s takes the place of the one at %s:%d", f->name, f->cmd->file, f->cmd->line);
        }
        f->cmd = r->cmd;
        if(t.before && t.before->next) {
            mine = t.before->next;
            t.before->next = NULL;
            f->deps_tail->next = f->deps;
            f->deps = mine;
            f->deps_tail = t.before;
        }
    }
    return 0;
}

static int add_recipe(struct reader *r, const char *text, size_t n, int line) {
    struct mk_line *l;

    if(!r->cmd && open_recipe(r, line)) return -1;
    while(n && mk_blank((unsigned char)*text)) { text++; n--; }
    if(!n) return 0;                            /* an empty command: the recipe is there, and does nothing */
    l = mk_alloc(r->m, sizeof(*l));
    if(l) l->text = mk_strn(r->m, text, n);
    if(!l || !l->text) return -1;
    l->line = line;
    if(r->cmd->last) r->cmd->last->next = l;
    else r->cmd->first = l;
    r->cmd->last = l;
    return 0;
}

static void recipe_line(struct reader *r, struct tc_buf *line) {
    const char *s;
    size_t n;
    int start = r->line + 1;

    line->len = 0;
    r->m->line = start;
    while(phys(r, &s, &n)) {
        if(n && *s == '\t') { s++; n--; }
        tc_buf_put(line, s, n);
        if(!continues(s, n) || line->len > MK_TEXT_MAX) break;
        tc_buf_putc(line, '\n');
    }
    if(too_long(r, line) || skipping(r)) return;
    add_recipe(r, line->p ? line->p : "", line->len, start);
}

/* The rule is over: a pattern rule is entered now, when it is known whether it has a recipe. */
static void close_rule(struct reader *r) {
    if(r->pending && !r->m->stop) mk_prule_add(r->m, r->ptarget, strlen(r->ptarget), r->pdeps, r->cmd);
    r->pending = 0;
    r->in_rule = 0;
    r->is_default = 0;
    r->cmd = NULL;
    r->targets.len = 0;
}

/* --- macros ------------------------------------------------------------------------------- */

/* s is NAME op VALUE: the operator's letter (= : + ? !) with where the name ends and the value
   begins, or 0 when a : comes first (a rule) or there is no operator. */
static int find_assign(const char *s, const char *end, const char **name_end, const char **value) {
    const char *p, *e;

    for(p = s; p < end; p++) {
        if(*p == '$' && p + 1 < end && (p[1] == '(' || p[1] == '{')) {
            e = mk_ref_end(p + 1, end);
            if(e) p = e;
            continue;
        }
        *name_end = p;
        if(*p == '=') { *value = p + 1; return '='; }
        if(*p == ':') {
            e = p + 1;
            while(e < end && e < p + 3 && *e == ':') e++;       /* := ::= and :::= are one here */
            if(e < end && *e == '=') { *value = e + 1; return ':'; }
            return 0;
        }
        if((*p == '+' || *p == '?' || *p == '!') && p + 1 < end && p[1] == '=') { *value = p + 2; return *p; }
    }
    return 0;
}

static int assign(struct mk *m, const char *name, size_t nn, int op, const char *value, size_t vn, int origin,
                  int exported) {
    struct tc_buf nb, vb, tb;
    struct mk_macro *v;
    const char *nm;
    size_t n, i;
    int r = -1;

    tc_buf_init(&nb); tc_buf_init(&vb); tc_buf_init(&tb);
    if(mk_expand(m, name, nn, &nb)) goto done;
    nm = nb.p ? nb.p : "";
    n = mk_trim(&nm, nb.len);
    for(i = 0; i < n; i++) if(mk_space((unsigned char)nm[i])) break;
    if(!n || i < n) {
        mk_error(m, n ? "this is neither a rule nor a macro: a macro's name is one word" : "a macro with no name");
        goto done;
    }
    while(vn && mk_blank((unsigned char)*value)) { value++; vn--; }
    v = mk_macro_find(m, nm, n);
    if(v && v->origin == MK_O_UNDEFINED) v = NULL;
    if(op == '=' || ((op == '?' || op == '+') && !v)) r = mk_macro_set(m, nm, n, value, vn, origin, 1);
    else if(op == '?') r = 1;
    else if(op == ':') {
        if(mk_expand(m, value, vn, &vb)) goto done;
        r = mk_macro_set(m, nm, n, vb.p ? vb.p : "", vb.len, origin, 0);
    } else if(op == '!') {
        if(mk_expand(m, value, vn, &tb) || mk_shell(m, tb.p ? tb.p : "", tb.len, &vb)) goto done;
        r = mk_macro_set(m, nm, n, vb.p ? vb.p : "", vb.len, origin, 0);
    } else if(v->origin > origin) r = 1;        /* += to what the command line set: left alone */
    else {
        tc_buf_puts(&vb, v->value);
        if(vb.len) tc_buf_putc(&vb, ' ');
        if(v->recursive) tc_buf_put(&vb, value, vn);
        else if(mk_expand(m, value, vn, &vb)) goto done;
        if(vb.failed) { mk_nomem(m); goto done; }
        r = mk_macro_set(m, nm, n, vb.p ? vb.p : "", vb.len, origin, v->recursive);
    }
    if(r >= 0 && exported) {
        v = mk_macro_find(m, nm, n);
        if(v) v->exported = 1;
        m->env_stale = 1;
    }
    r = r < 0 ? -1 : 0;
done:
    tc_buf_free(&nb); tc_buf_free(&vb); tc_buf_free(&tb);
    return r;
}

/* The words of s, a name with * ? [ in it replaced by the files that match (itself when none
   does), each followed by a 0. */
static int names(struct mk *m, const char *s, const char *end, struct tc_buf *out) {
    struct mk_str w;
    int count;

    while(mk_word(&s, end, &w)) {
        count = 0;
        if(mk_has_glob(w.p, w.n) && mk_glob(m, w.p, w.n, out, &count)) return -1;
        if(!count && (tc_buf_put(out, w.p, w.n) || tc_buf_putc(out, 0))) { mk_nomem(m); return -1; }
    }
    return 0;
}

/* --- conditionals ------------------------------------------------------------------------- */

/* ifeq (a,b), ifeq "a" "b", ifeq 'a' 'b': are the two, expanded, the same? */
static int cond_eq(struct mk *m, const char *s) {
    const char *a, *b, *e, *end = s + strlen(s);
    size_t an, bn;
    struct tc_buf x, y;
    int r = -1;

    while(end > s && mk_blank((unsigned char)end[-1])) end--;
    if(*s == '(' && end > s + 1 && end[-1] == ')') {
        a = s + 1;
        e = mk_find_outside(a, end - 1, ',');
        if(!e) goto bad;
        an = (size_t)(e - a);                   /* as GNU's: the blanks after a and before b do not count, */
        while(an && mk_blank((unsigned char)a[an - 1])) an--;   /* those before a and after b do */
        b = e + 1;
        while(b < end - 1 && mk_blank((unsigned char)*b)) b++;
        bn = (size_t)(end - 1 - b);
    } else if(*s == '"' || *s == '\'') {
        a = s + 1;
        e = memchr(a, *s, (size_t)(end - a));
        if(!e) goto bad;
        an = (size_t)(e - a);
        b = e + 1;
        while(b < end && mk_blank((unsigned char)*b)) b++;
        if(b >= end || (*b != '"' && *b != '\'') || end[-1] != *b || end - 1 == b) goto bad;
        b++;
        bn = (size_t)(end - 1 - b);
    } else goto bad;
    tc_buf_init(&x); tc_buf_init(&y);
    if(!mk_expand(m, a, an, &x) && !mk_expand(m, b, bn, &y)) r = x.len == y.len && (!x.len || !memcmp(x.p, y.p, x.len));
    tc_buf_free(&x); tc_buf_free(&y);
    return r;
bad:
    mk_error(m, "ifeq and ifneq take (a,b), \"a\" \"b\" or 'a' 'b'");
    return -1;
}

static int cond_def(struct mk *m, const char *s) {
    struct mk_macro *v;
    struct tc_buf b;
    const char *nm;
    size_t n;
    int r = -1;

    tc_buf_init(&b);
    if(!mk_expand(m, s, strlen(s), &b)) {
        nm = b.p ? b.p : "";
        n = mk_trim(&nm, b.len);
        v = mk_macro_find(m, nm, n);
        r = v && v->origin != MK_O_UNDEFINED && v->value[0];
    }
    tc_buf_free(&b);
    return r;
}

/* which of ifeq ifneq ifdef ifndef the line begins with (1 to 4) and its rest, or 0 */
static int if_word(const char *s, const char **rest) {
    static const char *const word[] = { "ifeq", "ifneq", "ifdef", "ifndef" };
    int i;

    for(i = 0; i < 4; i++) if((*rest = keyword(s, word[i])) != NULL) return i + 1;
    return 0;
}

static int if_value(struct mk *m, int which, const char *rest) {
    int v = which <= 2 ? cond_eq(m, rest) : cond_def(m, rest);

    if(v < 0) return -1;
    return (which == 2 || which == 4) ? !v : v;
}

/* 1 when the line was a conditional's (and is done with), 0 when not */
static int conditional(struct reader *r, const char *s) {
    struct mk *m = r->m;
    struct cond *c;
    const char *rest, *more;
    int which = if_word(s, &rest), parent, v;

    if(which) {
        if(r->ncond == MK_COND_DEPTH) {
            mk_error(m, "conditionals are more than %d deep", MK_COND_DEPTH);
            return 1;
        }
        parent = !skipping(r);
        v = parent ? if_value(m, which, rest) : 0;
        c = &r->cond[r->ncond++];
        c->active = (unsigned char)(parent && v > 0);
        c->taken = (unsigned char)(!parent || v != 0);
        c->else_seen = 0;
        return 1;
    }
    if((rest = keyword(s, "else")) != NULL) {
        if(!r->ncond || r->cond[r->ncond - 1].else_seen) {
            mk_error(m, r->ncond ? "a second else for one conditional" : "an else with no conditional before it");
            return 1;
        }
        c = &r->cond[r->ncond - 1];
        parent = r->ncond == 1 || r->cond[r->ncond - 2].active;
        which = if_word(rest, &more);
        if(which) {                             /* else ifeq ...: the same conditional goes on */
            v = (parent && !c->taken) ? if_value(m, which, more) : 0;
            c->active = (unsigned char)(parent && !c->taken && v > 0);
            if(v) c->taken = 1;
        } else {
            if(*rest) mk_warn(m, "what follows else is not read");
            c->active = (unsigned char)(parent && !c->taken);
            c->taken = 1;
            c->else_seen = 1;
        }
        return 1;
    }
    if(keyword(s, "endif")) {
        if(!r->ncond) mk_error(m, "an endif with no conditional before it");
        else r->ncond--;
        return 1;
    }
    return 0;
}

/* --- directives --------------------------------------------------------------------------- */

/* define NAME [op] ... endef: the lines between are the value, comments and all; only a \ at a
   line's end joins the next line on, as everywhere. */
static void define(struct reader *r, const char *rest, int origin) {
    struct mk *m = r->m;
    const char *s, *t, *name_end = rest + strlen(rest), *value;
    struct tc_buf body;
    size_t n, i;
    int depth = 1, op, line = m->line, done = 0, cont = 0, more, first = 1;

    op = find_assign(rest, name_end, &name_end, &value);
    if(!op) {
        op = '=';
        name_end = rest + strlen(rest);
    }
    tc_buf_init(&body);
    while(!done && phys(r, &s, &n)) {
        t = s;
        i = n;
        while(i && mk_blank((unsigned char)*t)) { t++; i--; }
        if(cont) {
            s = t;
            n = i;
        } else if(i >= 6 && !memcmp(t, "define", 6) && (i == 6 || mk_blank((unsigned char)t[6]))) depth++;
        else if(i >= 5 && !memcmp(t, "endef", 5) && (i == 5 || mk_blank((unsigned char)t[5]) || t[5] == '#') && !--depth) done = 1;
        if(done) break;
        if(!first && !cont) tc_buf_putc(&body, '\n');      /* between lines; an empty first line is a line too */
        first = 0;
        more = continues(s, n);
        if(more) {
            n--;
            while(n && mk_blank((unsigned char)s[n - 1])) n--;
        }
        tc_buf_put(&body, s, n);
        if(more) tc_buf_putc(&body, ' ');
        cont = more;
        if(body.len > MK_TEXT_MAX) break;
    }
    m->line = line;
    if(!done && !too_long(r, &body)) mk_error(m, "a define with no endef");
    else if(done && !too_long(r, &body) && !skipping(r))
        assign(m, rest, (size_t)(name_end - rest), op, body.p ? body.p : "", body.len, origin, 0);
    tc_buf_free(&body);
}

static void include(struct reader *r, const char *rest, int optional) {
    struct mk *m = r->m;
    struct tc_buf b, list;
    const char *s, *end;

    tc_buf_init(&b); tc_buf_init(&list);
    if(!mk_expand(m, rest, strlen(rest), &b) && b.len && !names(m, b.p, b.p + b.len, &list)) {
        s = list.p;
        end = s ? s + list.len : s;
        for(; s < end && !m->stop; s += strlen(s) + 1) mk_read(m, s, optional);
    }
    tc_buf_free(&b); tc_buf_free(&list);
}

/* export and unexport with names: the macros are marked, whether they are set yet or not */
static void mark_exported(struct mk *m, const char *rest, int on) {
    struct mk_macro *v;
    struct mk_str w;
    struct tc_buf b;
    const char *s, *end;

    tc_buf_init(&b);
    if(!mk_expand(m, rest, strlen(rest), &b)) {
        s = b.p;
        end = s ? s + b.len : s;
        while(s && mk_word(&s, end, &w)) {
            v = mk_macro_find(m, w.p, w.n);
            if(!v) {
                if(mk_macro_set(m, w.p, w.n, "", 0, MK_O_UNDEFINED, 0) < 0) break;
                v = mk_macro_find(m, w.p, w.n);
            }
            v->exported = (unsigned char)on;
            m->env_stale = 1;
        }
    }
    tc_buf_free(&b);
}

static int assignment(struct reader *r, const char *s, int origin, int exported) {
    const char *end = s + strlen(s), *name_end, *value;
    int op = find_assign(s, end, &name_end, &value);

    if(!op) return 0;
    /* VPATH is a macro like any other here, and the build would end with "No rule" and no word of why */
    if(!strncmp(s, "VPATH", 5) && s + 5 + strspn(s + 5, " \t") == name_end)
        mk_warn(r->m, "VPATH is not supported: files are looked for where they are named");
    assign(r->m, s, (size_t)(name_end - s), op, value, (size_t)(end - value), origin, exported);
    return 1;
}

/* 1 when the line was a directive */
static int directive(struct reader *r, const char *s) {
    struct mk *m = r->m;
    const char *rest, *end = s + strlen(s), *ne, *v;
    int origin = m->builtin ? MK_O_DEFAULT : MK_O_FILE;
    struct tc_buf b;

    /* a macro may have a directive's name: "include = x" is a macro */
    rest = strpbrk(s, " \t");
    if(rest && find_assign(rest, end, &ne, &v) && ne == rest + strspn(rest, " \t")) return 0;
    if((rest = keyword(s, "define")) != NULL) define(r, rest, origin);
    else if(keyword(s, "endef")) mk_error(m, "an endef with no define before it");
    else if((rest = keyword(s, "include")) != NULL) include(r, rest, 0);
    else if((rest = keyword(s, "-include")) != NULL || (rest = keyword(s, "sinclude")) != NULL) include(r, rest, 1);
    else if((rest = keyword(s, "override")) != NULL) {
        if(keyword(rest, "define")) mk_error(m, "override define is not in SurfOS's make");
        else if(!assignment(r, rest, MK_O_OVERRIDE, 0)) mk_error(m, "override wants a macro: NAME = value");
    } else if((rest = keyword(s, "export")) != NULL) {
        if(!*rest) m->export_all = m->env_stale = 1;
        else if(!assignment(r, rest, origin, 1)) mark_exported(m, rest, 1);
    } else if((rest = keyword(s, "unexport")) != NULL) {
        if(!*rest) m->export_all = 0;
        else mark_exported(m, rest, 0);
    } else if((rest = keyword(s, "undefine")) != NULL) {
        tc_buf_init(&b);
        if(!mk_expand(m, rest, strlen(rest), &b) && b.p) {
            size_t n;

            v = b.p;
            n = mk_trim(&v, b.len);             /* first: it moves v, which the call below takes too */
            mk_macro_undefine(m, v, n);
        }
        tc_buf_free(&b);
    } else if(keyword(s, "vpath")) mk_error(m, "vpath is not in SurfOS's make");
    else return 0;
    return 1;
}

/* --- rules -------------------------------------------------------------------------------- */

/* A target that begins with a dot and means something: 1 when t is one, and it is acted on. */
static int special(struct reader *r, const char *t, const struct tc_buf *deps) {
    static const char *const quiet[] = { ".NOTPARALLEL", ".POSIX", ".LOW_RESOLUTION_TIME", NULL };
    static const char *const absent[] = { ".ONESHELL", ".SECONDEXPANSION", NULL };
    struct mk *m = r->m;
    const char *s = deps->p, *end = s ? s + deps->len : s;
    struct mk_file *f;
    int i, phony = !strcmp(t, ".PHONY"), silent = !strcmp(t, ".SILENT"), ignore = !strcmp(t, ".IGNORE");
    int precious = !strcmp(t, ".PRECIOUS"), waits = !strcmp(t, ".SECONDARY") || !strcmp(t, ".INTERMEDIATE");

    if(t[0] != '.') return 0;
    for(i = 0; quiet[i]; i++) if(!strcmp(t, quiet[i])) return 1;
    for(i = 0; absent[i]; i++) {
        if(strcmp(t, absent[i])) continue;
        mk_error(m, "%s is not in SurfOS's make", t);
        return 1;
    }
    if(!strcmp(t, ".DEFAULT")) r->is_default = 1;
    else if(!strcmp(t, ".DELETE_ON_ERROR")) m->delete_on_error = 1;
    else if(!strcmp(t, ".EXPORT_ALL_VARIABLES")) m->export_all = 1;
    else if(!strcmp(t, ".SUFFIXES")) {
        if(s == end) m->suffixes.len = m->own_suffixes.len = 0;         /* with no names: none are left */
        for(; s < end; s += strlen(s) + 1) {
            /* what a makefile names is kept apart too: -r, which may come as late as the last makefile's
               MAKEFLAGS, leaves these and takes the built-in ones away (mk_rules_finish()) */
            if(!m->builtin && tc_buf_put(&m->own_suffixes, s, strlen(s) + 1)) { mk_nomem(m); break; }
            if(mk_known_suffix(m, s, strlen(s))) continue;
            if(tc_buf_put(&m->suffixes, s, strlen(s) + 1)) { mk_nomem(m); break; }
        }
    } else if(phony || silent || ignore || precious || waits) {
        if(s == end && silent) m->all_silent = 1;
        if(s == end && ignore) m->all_ignore = 1;
        if(s == end && waits && t[1] == 'S') m->all_secondary = 1;      /* .SECONDARY alone: every target (mkbuild.c) */
        for(; s < end; s += strlen(s) + 1) {
            /* .PRECIOUS, as GNU's has it: the targets it names are never deleted, and a pattern there (%.o) is
               for every target made by an implicit rule with that target pattern (mk_implicit() marks them).
               With no names it says nothing (unlike .SILENT and .IGNORE). */
            if(precious && strchr(s, '%')) {
                const char *pat = s;

                while(pat[0] == '.' && pat[1] == '/') pat += 2;         /* "./%.o" is "%.o", as for any name */
                if(tc_buf_put(&m->precious, pat, strlen(pat) + 1)) { mk_nomem(m); break; }
                continue;
            }
            f = mk_file_get(m, s, strlen(s), 1);
            if(!f) break;
            f->mentioned = 1;                   /* a makefile names it: it ought to exist, for the rule search (GNU's too) */
            if(precious) f->precious = 1;
            if(waits) f->chain = 1;             /* missing, it is made only when something needs it (mkbuild.c) */
            if(phony) f->phony = f->is_target = 1;      /* a target that needs no rule */
            if(silent) f->silent = 1;
            if(ignore) f->ignore = 1;
        }
    } else return 0;
    return 1;
}

/* after a rule's colon: NAME = value, a macro for that target alone, which this make has not */
static int target_macro(const char *s, const char *end) {
    const char *eq = memchr(s, '=', (size_t)(end - s)), *p;
    size_t n;

    if(!eq) return 0;
    if(eq > s && strchr(":+?!", eq[-1])) eq--;
    while(eq > s && eq[-1] == ':') eq--;
    p = s;
    n = mk_trim(&p, (size_t)(eq - s));
    if(!n) return 0;
    while(n && !mk_space((unsigned char)*p)) { p++; n--; }
    return !n;
}

/* the names in list as f's prerequisites, a static pattern rule's % replaced by the stem */
static int add_deps(struct mk *m, struct mk_file *f, const struct tc_buf *list, const struct mk_str *stem, int order_only) {
    const char *s = list->p, *end = s ? s + list->len : s;
    struct mk_file *g;
    struct tc_buf b;

    tc_buf_init(&b);
    for(; s < end; s += strlen(s) + 1) {
        b.len = 0;
        if(stem) mk_pat_put(&b, s, strlen(s), stem->p, stem->n);
        else tc_buf_puts(&b, s);
        if(b.failed) { mk_nomem(m); break; }
        g = mk_file_get(m, b.p ? b.p : "", b.len, 1);
        if(!g || mk_file_dep(m, f, g, order_only)) break;
        g->mentioned = 1;
    }
    tc_buf_free(&b);
    return s < end ? -1 : 0;
}

static struct mk_pdep *pattern_deps(struct mk *m, const struct tc_buf *list, int order_only, struct mk_pdep *before) {
    const char *s = list->p, *end = s ? s + list->len : s;
    struct mk_pdep *first = before, *last = before, *d;

    while(last && last->next) last = last->next;
    for(; s < end; s += strlen(s) + 1) {
        d = mk_alloc(m, sizeof(*d));
        if(d) d->name = mk_strn(m, s, strlen(s));
        if(!d || !d->name) return first;
        d->order_only = (unsigned char)order_only;
        if(last) last->next = d;
        else first = d;
        last = d;
    }
    return first;
}

static void rule(struct reader *r, const char *s) {
    struct mk *m = r->m;
    const char *end = s + strlen(s), *semi, *hp, *hend, *colon, *colon2, *rest, *bar, *t, *tend;
    struct tc_buf h, tn, dn, on;
    struct mk_str tpat, stem;
    struct mk_file *f;
    struct target tg;
    size_t hn;
    int is_static = 0, patterns, plain;

    tc_buf_init(&h); tc_buf_init(&tn); tc_buf_init(&dn); tc_buf_init(&on);
    tpat.p = NULL;
    tpat.n = 0;
    semi = mk_find_outside(s, end, ';');
    if(mk_expand(m, s, (size_t)((semi ? semi : end) - s), &h)) goto done;
    hp = h.p ? h.p : "";
    hn = mk_trim(&hp, h.len);
    hend = hp + hn;
    if(!hn) {
        if(semi) mk_error(m, "a command with no rule before it");
        goto done;
    }
    colon = memchr(hp, ':', hn);
    if(!colon) {
        mk_error(m, "this is neither a rule nor a macro (a rule's command starts with a tab)");
        goto done;
    }
    if(colon + 1 < hend && colon[1] == ':') {
        mk_error(m, "rules with :: are not in SurfOS's make");
        goto done;
    }
    if(colon > hp && colon[-1] == '&') {        /* "a b &: c", GNU make 4.3's grouped targets: no target called & */
        mk_error(m, "rules with &: are not in SurfOS's make");
        goto done;
    }
    rest = colon + 1;
    colon2 = memchr(rest, ':', (size_t)(hend - rest));
    if(colon2) {
        tpat.p = rest;
        tpat.n = mk_trim(&tpat.p, (size_t)(colon2 - rest));
        rest = colon2 + 1;
        is_static = 1;
        if(!tpat.n || !memchr(tpat.p, '%', tpat.n) || memchr(tpat.p, ' ', tpat.n) || memchr(tpat.p, '\t', tpat.n)) {
            mk_error(m, "between a rule's two colons goes one pattern with a %%");
            goto done;
        }
    } else if(target_macro(rest, hend)) {
        mk_error(m, "a macro for one target (target: NAME = value) is not in SurfOS's make");
        goto done;
    }
    bar = memchr(rest, '|', (size_t)(hend - rest));
    if(names(m, hp, colon, &tn) || names(m, rest, bar ? bar : hend, &dn) || (bar && names(m, bar + 1, hend, &on))) goto done;
    if(!tn.len) {
        mk_error(m, "a rule with no target");
        goto done;
    }
    t = tn.p;
    tend = t + tn.len;
    for(patterns = plain = 0; !is_static && t < tend; t += strlen(t) + 1) {
        if(strchr(t, '%')) patterns++;
        else plain++;
    }
    if(patterns && plain) {
        mk_error(m, "a rule's targets are patterns (with a %%) or plain names, not both");
        goto done;
    }
    t = tn.p;
    if(patterns) {
        if(patterns > 1) {
            mk_error(m, "several pattern targets in one rule are not in SurfOS's make");
            goto done;
        }
        r->ptarget = mk_strn(m, t, strlen(t));
        r->pdeps = pattern_deps(m, &on, 1, pattern_deps(m, &dn, 0, NULL));
        if(!r->ptarget || m->nomem) goto done;
        r->pending = 1;
    } else {
        for(; t < tend && !m->stop; t += strlen(t) + 1) {
            if(special(r, t, &dn)) continue;
            f = mk_file_get(m, t, strlen(t), 1);
            if(!f) goto done;
            f->is_target = f->mentioned = 1;
            if(!m->goal && !m->builtin && (t[0] != '.' || strchr(t, '/'))) m->goal = f;
            if(is_static) {
                if(!mk_pat_match(tpat.p, tpat.n, f->name, strlen(f->name), &stem) || !stem.n) {
                    mk_error(m, "the target %s does not match the pattern %.*s", f->name, (int)tpat.n, tpat.p);
                    goto done;
                }
                f->stem = mk_strn(m, stem.p, stem.n);
                if(!f->stem) goto done;
            }
            tg.f = f;
            tg.before = f->deps_tail;
            if(add_deps(m, f, &dn, is_static ? &stem : NULL, 0) || add_deps(m, f, &on, is_static ? &stem : NULL, 1)) goto done;
            if(tc_buf_put(&r->targets, &tg, sizeof(tg))) { mk_nomem(m); goto done; }
        }
    }
    r->in_rule = 1;
    if(semi && !m->stop) {
        if(r->has_semi && (size_t)(semi - r->line_start) == r->semi_out) {
            t = r->whole.p + r->semi_in + 1;    /* as it was written: a # in it is the shell's */
            add_recipe(r, t, strlen(t), m->line);
        } else add_recipe(r, semi + 1, (size_t)(end - semi - 1), m->line);
    }
done:
    tc_buf_free(&h); tc_buf_free(&tn); tc_buf_free(&dn); tc_buf_free(&on);
}

/* --- a makefile --------------------------------------------------------------------------- */

int mk_read_text(struct mk *m, const char *name, const char *text, size_t len) {
    struct reader *r;
    struct tc_buf line;
    const char *file = m->file, *s;
    int at = m->line;

    if(m->stop) return 2;
    r = tc_malloc(sizeof(*r));                  /* not on the stack: an include reads from inside this */
    if(!r) { mk_nomem(m); return 2; }
    memset(r, 0, sizeof(*r));
    tc_buf_init(&r->targets);
    tc_buf_init(&r->whole);
    tc_buf_init(&line);
    r->m = m;
    r->name = mk_strn(m, name, strlen(name));
    r->p = text;
    r->end = text + len;
    m->file = r->name;
    m->line = 0;
    while(r->name && r->p < r->end && !m->stop) {
        if(*r->p == '\t' && r->in_rule) {
            recipe_line(r, &line);
            continue;
        }
        if(logical(r, &line)) break;
        r->line_start = line.p;
        s = line.p;
        while(mk_blank((unsigned char)*s)) s++;
        if(!*s || conditional(r, s)) continue;
        if(skipping(r)) {
            if((s = keyword(s, "define")) != NULL) define(r, s, MK_O_FILE);
            continue;
        }
        close_rule(r);
        if(directive(r, s) || assignment(r, s, m->builtin ? MK_O_DEFAULT : MK_O_FILE, 0)) continue;
        rule(r, s);
    }
    close_rule(r);
    if(!m->stop && r->ncond) {
        m->line = r->line;
        mk_error(m, "a conditional with no endif");
    }
    tc_buf_free(&r->targets);
    tc_buf_free(&r->whole);
    tc_buf_free(&line);
    tc_free(r);
    m->file = file;
    m->line = at;
    return m->stop ? 2 : 0;
}

int mk_read(struct mk *m, const char *path, int optional) {
    struct mk_macro *v;
    struct tc_buf b, list;
    int r, err;

    if(m->stop) return 2;
    if(m->include_depth >= MK_INCLUDE_DEPTH) {
        mk_error(m, "makefiles include makefiles more than %d deep", MK_INCLUDE_DEPTH);
        return 2;
    }
    tc_buf_init(&b);
    err = m->host->load(m->host->ctx, path, &b);
    if(!err && b.failed) err = -ENOMEM;
    if(!err && b.len > MK_FILE_MAX) err = -EFBIG;
    if(!err && b.len && memchr(b.p, 0, b.len)) err = -EINVAL;
    if(err) {
        tc_buf_free(&b);
        /* -include passes over a file that is not there (a name too long to be one's is not there either), and
           nothing else: one that is there and cannot be read, or is no makefile, was meant to be read */
        if(optional && (err == -ENOENT || err == -ENOTDIR || err == -ENAMETOOLONG)) return 0;
        if(err == -ENOMEM) mk_nomem(m);
        else if(m->file) mk_error(m, "%s: %s", path, err == -EINVAL ? "a makefile is text, and this has a 0 byte" : strerror(-err));
        else mk_error(m, "*** %s: %s.  Stop.", path, err == -EINVAL ? "a makefile is text, and this has a 0 byte" : strerror(-err));
        return 2;
    }
    /* MAKEFILE_LIST: the makefiles read so far */
    tc_buf_init(&list);
    v = mk_macro_find(m, "MAKEFILE_LIST", 13);
    if(v) tc_buf_puts(&list, v->value);
    tc_buf_putc(&list, ' ');
    tc_buf_puts(&list, path);
    if(list.failed) mk_nomem(m);
    else mk_macro_set(m, "MAKEFILE_LIST", 13, list.p, list.len, MK_O_FILE, 0);
    tc_buf_free(&list);
    m->include_depth++;
    r = mk_read_text(m, path, b.p ? b.p : "", b.len);
    m->include_depth--;
    tc_buf_free(&b);
    return r;
}
