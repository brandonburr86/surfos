/*
SurfOS make: targets, pattern rules, suffix rules and the search for an implicit rule
----------------------
File: mkrule.c  Date: 11/22/26
----------------------
A struct mk_file is a name the makefiles or a search came upon: a target, a prerequisite, or a
file a pattern rule would need. "./x" and "x" are one name.

Pattern rules are kept in the order the makefiles give them. The old suffix rules (".c.o:", ".c:")
are ordinary targets until the last makefile is read; mk_rules_finish() then turns each whose
suffixes are in .SUFFIXES into the pattern rule it means ("%.o: %.c", "%: %.c"), after the pattern
rules proper, so an empty ".SUFFIXES:" switches the built-in rules off as it does in other makes.

mk_implicit() is GNU's search for an implicit rule: the algorithm of its manual ("Implicit Rule
Search Algorithm"), written from that description, and two things GNU make does that the manual
does not say, taken from what GNU make 3.81 and 4.3 do with makefiles made to show them. The
comment at search() says it in full.

What it does not do: delete the files in the middle of a chain afterwards. Nothing make did not
itself write is ever removed.
*/

#include <string.h>
#include "mk.h"

/* Four times the buckets when there are four files to a bucket: a rule search makes a name for
   every prerequisite it tries, tens of thousands in a big build. When the memory is refused
   the table stays as it is, which is slower and nothing else. */
static void grow(struct mk *m) {
    size_t n = m->file_buckets * 4, h;
    struct mk_file **t, *f;

    if(n > (size_t)-1 / sizeof(*t) / 4 || (t = tc_malloc(n * sizeof(*t))) == NULL) return;
    memset(t, 0, n * sizeof(*t));
    for(f = m->file_first; f; f = f->next) {
        h = (size_t)(mk_hash_whole(f->name, strlen(f->name)) % n);
        f->hnext = t[h];
        t[h] = f;
    }
    if(m->files != m->files_first) tc_free(m->files);
    m->files = t;
    m->file_buckets = n;
}

struct mk_file *mk_file_get(struct mk *m, const char *name, size_t n, int create) {
    struct mk_file *f;
    unsigned h;

    while(n > 2 && name[0] == '.' && name[1] == '/') {
        name += 2;
        n -= 2;
        while(n > 1 && name[0] == '/') { name++; n--; }
    }
    if(!n || n > MK_NAME_MAX) {
        if(create && !m->stop) mk_error(m, n ? "a name is longer than %d bytes" : "an empty name", MK_NAME_MAX);
        return NULL;
    }
    h = (unsigned)(mk_hash_whole(name, n) % m->file_buckets);
    for(f = m->files[h]; f; f = f->hnext) if(strlen(f->name) == n && !memcmp(f->name, name, n)) return f;
    if(!create) return NULL;
    f = mk_alloc(m, sizeof(*f));
    if(f) f->name = mk_strn(m, name, n);
    if(!f || !f->name) return NULL;
    f->hnext = m->files[h];
    m->files[h] = f;
    if(m->file_last) m->file_last->next = f;
    else m->file_first = f;
    m->file_last = f;
    if(++m->file_count > 4 * m->file_buckets) grow(m);
    return f;
}

int mk_file_dep(struct mk *m, struct mk_file *f, struct mk_file *dep, int order_only) {
    struct mk_dep *d = mk_alloc(m, sizeof(*d));

    if(!d) return -1;
    d->file = dep;
    d->order_only = (unsigned char)order_only;
    if(f->deps_tail) f->deps_tail->next = d;
    else f->deps = d;
    f->deps_tail = d;
    return 0;
}

int mk_exists(struct mk *m, struct mk_file *f) {
    unsigned long t = 0;

    if(!f->stat_done) {
        f->exists = (unsigned char)(m->host->mtime(m->host->ctx, f->name, &t) > 0);
        f->mtime = t;
        f->stat_done = 1;
    }
    return f->exists;
}

void mk_restat(struct mk_file *f) {
    f->stat_done = 0;
    f->spelled = 0;
}

/* --- pattern rules ------------------------------------------------------------------------ */

/* the same names in the same order: whether one stands after a | does not make two rules of them (GNU make 4.3's) */
static int same_deps(const struct mk_pdep *a, const struct mk_pdep *b) {
    for(; a && b; a = a->next, b = b->next) if(strcmp(a->name, b->name)) return 0;
    return !a && !b;
}

/* A pattern rule of the makefiles' with the target and prerequisites of an earlier one takes
   its place, and its place in the order is that of the new one, the last so far, as in GNU's.
   One with no recipe makes nothing: it only takes the earlier one away (and a built-in rule,
   whose suffix rule comes to this list after the makefiles, mk_rules_finish(), and finds its
   place taken). suffix: the rule is a suffix rule's, ".c.o:" as "%.o: %.c". Such a rule never
   takes a pattern rule's place, in GNU make or here: it comes after the pattern rules, where an
   identical one with a recipe is always found first, so it is left out then. */
static int prule_add(struct mk *m, const char *target, size_t tn, struct mk_pdep *deps, struct mk_cmd *cmd, int suffix) {
    struct mk_prule *r, *before = NULL;

    for(r = m->prules; r; before = r, r = r->next) {
        if(strlen(r->target) != tn || memcmp(r->target, target, tn) || !same_deps(r->deps, deps)) continue;
        if(suffix) {
            if(r->cmd || (cmd && cmd->builtin)) return 0;
            break;                              /* taken away as a pattern rule, said again as a suffix rule: a rule of its own */
        }
        r->cmd = cmd;
        if(cmd) r->deps = deps;
        if(!cmd || !r->next) return 0;
        if(before) before->next = r->next;      /* out of its place, and on at the end */
        else m->prules = r->next;
        r->next = NULL;
        m->prules_tail->next = r;
        m->prules_tail = r;
        return 0;
    }
    r = mk_alloc(m, sizeof(*r));          /* with no recipe too: it stands in the way of a built-in rule */
    if(r) r->target = mk_strn(m, target, tn);
    if(!r || !r->target) return -1;
    r->deps = deps;
    r->cmd = cmd;
    r->any = tn == 1 && target[0] == '%';
    if(m->prules_tail) m->prules_tail->next = r;
    else m->prules = r;
    m->prules_tail = r;
    return 0;
}

int mk_prule_add(struct mk *m, const char *target, size_t tn, struct mk_pdep *deps, struct mk_cmd *cmd) {
    return prule_add(m, target, tn, deps, cmd, 0);
}

/* ".c.o" as "%.o: %.c", ".c" as "%: %.c" */
static int suffix_rule(struct mk *m, struct mk_file *f, const char *from, size_t fn, const char *to, size_t tn) {
    struct mk_pdep *d = mk_alloc(m, sizeof(*d));
    struct tc_buf b;
    int r;

    tc_buf_init(&b);
    tc_buf_putc(&b, '%');
    tc_buf_put(&b, from, fn);
    if(d && !b.failed) d->name = mk_strn(m, b.p, b.len);
    b.len = 0;
    tc_buf_putc(&b, '%');
    tc_buf_put(&b, to, tn);
    if(!d || !d->name || b.failed) {
        tc_buf_free(&b);
        mk_nomem(m);
        return -1;
    }
    r = prule_add(m, b.p, b.len, d, f->cmd, 1);
    tc_buf_free(&b);
    f->suffix_rule = 1;
    return r;
}

static int index_rules(struct mk *m);

int mk_rules_finish(struct mk *m) {
    struct mk_file *f;
    const char *p, *end;
    size_t n, k;

    if(m->rules_done) return 0;
    m->rules_done = 1;
    if(m->o.no_builtin) {                       /* -r: only the suffixes the makefiles named, wherever the -r came from */
        m->suffixes.len = 0;
        if(m->own_suffixes.len && tc_buf_put(&m->suffixes, m->own_suffixes.p, m->own_suffixes.len)) {
            mk_nomem(m);
            return -1;
        }
    }
    for(f = m->file_first; f; f = f->next) {
        if(!f->is_target || !f->cmd || f->deps || f->name[0] != '.' || strchr(f->name, '/')) continue;
        if(m->o.no_builtin && f->cmd->builtin) continue;       /* -r, also when a makefile put it into MAKEFLAGS */
        n = strlen(f->name);
        p = m->suffixes.p;
        end = p ? p + m->suffixes.len : p;
        for(; p < end; p += k + 1) {            /* two suffixes: the first one's rule to the second */
            k = strlen(p);
            if(k < n && !memcmp(f->name, p, k) && mk_known_suffix(m, f->name + k, n - k)) {
                if(suffix_rule(m, f, p, k, f->name + k, n - k)) return -1;
                break;
            }
        }
        if(!f->suffix_rule && mk_known_suffix(m, f->name, n) && suffix_rule(m, f, f->name, n, "", 0)) return -1;
    }
    return index_rules(m);
}

/* --- the rules by their targets ----------------------------------------------------------- */

/* After the last makefile: each rule gets its place in the order and goes into a list by what
   its target ends in, so that the rules that could make a name are found from the name, not by
   going through every rule. "%.o" is in the bucket of ".o"; a target with a prefix before its %,
   a / in it, or % alone is one of the others, which are few. */
static int index_rules(struct mk *m) {
    struct mk_prule *r, **tails, *others_tail = NULL;
    unsigned long seq = 0;
    const char *pc;
    unsigned h;

    m->by_post = mk_alloc(m, MK_HASH * sizeof(*m->by_post));
    if(!m->by_post) return -1;
    tails = tc_malloc(MK_HASH * sizeof(*tails));
    if(!tails) { mk_nomem(m); return -1; }
    memset(tails, 0, MK_HASH * sizeof(*tails));
    for(r = m->prules; r; r = r->next) {
        r->seq = seq++;
        pc = strchr(r->target, '%');
        r->post = pc + 1;
        r->post_len = strlen(pc + 1);
        r->chain = NULL;
        if(pc == r->target && r->post_len && !strchr(r->target, '/')) {
            h = mk_hash(r->post, r->post_len);
            if(tails[h]) tails[h]->chain = r;
            else m->by_post[h] = r;
            tails[h] = r;
        } else {
            if(others_tail) others_tail->chain = r;
            else m->others = r;
            others_tail = r;
        }
    }
    tc_free(tails);
    return 0;
}

/* --- the search --------------------------------------------------------------------------- */

/* The search for an implicit rule: what GNU make does, which is the algorithm of its manual
   ("Implicit Rule Search Algorithm") and two things the manual does not say. Each was measured
   on GNU make 3.81 and 4.3, which agree (tests/host/make/search-*.mkt, ought-to-exist*.mkt,
   and tests/test_make.py's generated makefiles, rule for rule).

   For a name: the pattern rules that have a recipe and whose target matches it (candidates()),
   the one whose % matches least first, and of equals the one that comes first in the makefiles.
   What % matches counts with the name's folder when the rule's target has no slash ("%.o" for
   lib/bar.o: lib/bar), so that "lib/%.o" comes before it: GNU make 4.3's count, and its manual's.
   A rule whose target is % alone is among them only for a target that is searched for itself,
   and then only when the name has no known suffix and no other pattern matches it.

   First the first of them all of whose prerequisites are there: the file exists, or was made
   in this run (under -n: would have been), or "ought to exist". The manual says that of a
   name a makefile mentions as a target or a prerequisite; GNU make takes every name it has
   entered so far, which is also each goal of the command line and each prerequisite of an
   implicit rule it has found (mk_file.mentioned). Only when there is none, the first of them
   each of whose missing prerequisites can be made by an implicit rule in its turn, found by
   this same search one level down, where the rule being tried is in use and may not be used
   again: no rule twice in one chain, which is also all that ends the recursion.

   The two things. They make the outcome depend on what was searched for before, also on the
   order of the goals, and the second can say "No rule" where the manual's algorithm finds one;
   SurfOS's make does as GNU make does, since a makefile's author has only ever seen that.

   1. A search that finds a rule keeps it, whatever becomes of the search above it. When a
      missing prerequisite g is found a rule, each prerequisite of that rule that was itself
      found one becomes a name that ought to exist, with its rule, at once: before the rule
      that needs g has been tried to its end. If that rule then fails on another prerequisite,
      g is forgotten, and what was found below g stays. A rule taken for a name later replaces
      one that was left for it (a rule whose prerequisite is its own target does that).
   2. A name whose search as a missing prerequisite fails cannot be made, for the rest of the
      run (mk_file.impossible): it is never searched for again, although it failed with some
      rules in use that are free another time, and although files may appear meanwhile.

   Two nets, neither ever a decision: m->search_max steps for one target (MK_SEARCH_MAX) and
   MK_CHAIN_NET levels (search() is recursive, and a program's stack is 4 MB). Reaching either
   ends the build with the target's name and status 2. */

struct cand {
    struct mk_prule *r;
    size_t dir;                 /* the length of the folder part that goes before the stem */
    struct mk_str stem;
};

struct found {                  /* a missing prerequisite and the rule found for it, until the rule that needs it is taken */
    struct mk_file *file;
    struct cand how;
};

static int tick(struct mk *m) {
    m->search_total++;
    if(++m->search_steps <= m->search_max) return 0;
    m->search_over = 1;
    return -1;
}

/* Is the name there, as far as a rule that needs it goes? */
static int there(struct mk *m, struct mk_file *g) {
    return g->mentioned || g->is_target || g->newest || (!g->phony && mk_exists(m, g));
}

/* On a file system that folds case a file answers to its name in any case, and "x.s" finds x.S,
   which is another rule's source. So a rule's source is taken as its folder spells it: 1 when
   the folder has g's name letter for letter (or cannot be asked); 2 and *as when it has the
   name in another case but ending exactly in the rule's suffix (X.s for x.s): the rule's source
   is that spelling; 0 when the ending is another case's (x.S for x.s): not this rule's file. */
static int spelling(struct mk *m, struct mk_file *g, const char *post, size_t pn, struct mk_file **as) {
    const char *name = g->name, *p, *end;
    size_t n = strlen(name), dir = mk_dir_len(name, n), bn = n - dir, i;
    struct tc_buf names, b;
    int r = 1;

    if(g->spelled) return 1;
    tc_buf_init(&names);
    tc_buf_init(&b);
    if(dir) tc_buf_put(&b, name, dir);
    else tc_buf_puts(&b, ".");
    if(tc_buf_terminate(&b) || m->host->list(m->host->ctx, b.p, &names) < 0 || names.failed) {
        if(b.failed || names.failed) { mk_nomem(m); r = -1; }
        goto done;
    }
    p = names.p;
    end = p ? p + names.len : p;
    for(; p < end; p += strlen(p) + 1) {
        if(strlen(p) != bn) continue;
        for(i = 0; i < bn; i++) {
            int x = (unsigned char)p[i], y = (unsigned char)name[dir + i];

            if(x >= 'A' && x <= 'Z') x += 'a' - 'A';
            if(y >= 'A' && y <= 'Z') y += 'a' - 'A';
            if(x != y) break;
        }
        if(i < bn) continue;
        if(!memcmp(p, name + dir, bn)) { r = 1; break; }       /* letter for letter: nothing else counts */
        r = pn <= bn && !memcmp(p + bn - pn, post, pn) ? 2 : 0;
        if(r == 2) {
            b.len = 0;
            tc_buf_put(&b, name, dir);
            tc_buf_put(&b, p, bn);
            if(b.failed) { mk_nomem(m); r = -1; }
            else if((*as = mk_file_get(m, b.p, b.len, 1)) == NULL) r = -1;
        }
    }
    if(r == 1) g->spelled = 1;
done:
    tc_buf_free(&names);
    tc_buf_free(&b);
    return r;
}

/* The file a rule's prerequisite stands for, for the target name: the folder goes back on
   where the stem goes in. 1 and the file; 0 when the rule cannot be for this name (the
   prerequisite's name would be longer than a name may be, or its file is another case's:
   spelling()); -1 for no memory. */
static int rule_dep(struct mk *m, const struct mk_pdep *d, const char *name, const struct cand *c, struct mk_file **out) {
    const char *pc = strchr(d->name, '%');
    struct mk_file *g = NULL, *as = NULL;
    struct tc_buf b;
    int r = 1;

    tc_buf_init(&b);
    if(pc) tc_buf_put(&b, name, c->dir);
    mk_pat_put(&b, d->name, strlen(d->name), c->stem.p, c->stem.n);
    if(b.failed) { mk_nomem(m); r = -1; }
    else if(!b.len || b.len > MK_NAME_MAX) r = 0;
    else if((g = mk_file_get(m, b.p, b.len, 1)) == NULL) r = -1;
    tc_buf_free(&b);
    if(r == 1 && pc && m->host->folds_case && !g->phony && mk_exists(m, g)) {
        r = spelling(m, g, pc + 1, strlen(pc + 1), &as);
        if(r == 2) {
            g = as;
            r = 1;
        }
    }
    *out = g;
    return r;
}

/* how rule r matches the name of f: 1 and the stem, or 0 */
static int matches(struct mk_prule *r, struct mk_file *f, struct cand *c) {
    size_t n = strlen(f->name);

    c->r = r;
    c->dir = strchr(r->target, '/') ? 0 : mk_dir_len(f->name, n);
    return mk_pat_match(r->target, strlen(r->target), f->name + c->dir, n - c->dir, &c->stem) && c->stem.n;
}

/* The rules that could make f, in the order they are to be tried: struct cand after struct
   cand in out. top: f is searched for itself, not as some rule's prerequisite. 0, or -1. */
static int candidates(struct mk *m, struct mk_file *f, int top, struct tc_buf *out) {
    const char *name = f->name, *base;
    size_t n = strlen(name), dir = mk_dir_len(name, n), len = n - dir, i, k, count;
    struct mk_prule *r;
    struct cand c, *v, t;
    int typed = !top || mk_ends_with_suffix(m, name, n) != 0;

    base = name + dir;
    for(i = 1; i < len; i++) {                  /* the name's endings, the longest first: the shortest stem first */
        if(tick(m)) return -1;
        for(r = m->by_post[mk_hash(base + i, len - i)]; r; r = r->chain) {
            if(r->post_len != len - i || memcmp(r->post, base + i, len - i) || !r->cmd) continue;
            typed = 1;                          /* (a rule without a recipe is none: it hides no rule for any name) */
            c.r = r;
            c.dir = dir;
            c.stem.p = base;
            c.stem.n = i;
            tc_buf_put(out, &c, sizeof(c));
        }
    }
    for(r = m->others; r; r = r->chain) {
        if(tick(m)) return -1;
        if(r->any || !r->cmd || !matches(r, f, &c)) continue;
        typed = 1;
        tc_buf_put(out, &c, sizeof(c));
    }
    for(r = typed ? NULL : m->others; r; r = r->chain)
        if(r->any && r->cmd && matches(r, f, &c)) tc_buf_put(out, &c, sizeof(c));
    if(out->failed) { mk_nomem(m); return -1; }
    v = (struct cand *)out->p;
    count = out->len / sizeof(*v);
    for(i = 1; i < count; i++) {                /* by the stem's length (above), then by the makefiles' order: nearly so already */
        t = v[i];
        for(k = i; k > 0 && (v[k - 1].stem.n + v[k - 1].dir > t.stem.n + t.dir ||
                             (v[k - 1].stem.n + v[k - 1].dir == t.stem.n + t.dir && v[k - 1].r->seq > t.r->seq)); k--)
            v[k] = v[k - 1];
        v[k] = t;
    }
    return 0;
}

static int apply(struct mk *m, struct mk_file *f, const struct cand *c);

/* The rule for f (the comment above): 1 and the rule in *how, 0 when no rule applies, -1 for
   trouble (no memory, or one of the two nets: m->search_over, m->search_deep). When it finds one,
   the prerequisites that were found rules on the way have theirs; f's own is the caller's to give. */
static int search(struct mk *m, struct mk_file *f, int depth, struct cand *how) {
    struct tc_buf cb, fb;
    struct found one, *v;
    struct mk_pdep *d;
    struct mk_file *g;
    struct mk_prule *r;
    struct cand *c;
    size_t nc, i, k;
    int pass, ok, s;

    if(depth > MK_CHAIN_NET) {
        m->search_deep = 1;
        return -1;
    }
    tc_buf_init(&cb);
    tc_buf_init(&fb);
    if(candidates(m, f, !depth, &cb)) goto fail;
    c = (struct cand *)cb.p;
    nc = cb.len / sizeof(*c);
    for(pass = 0; pass < 2; pass++) {
        for(i = 0; i < nc; i++) {
            if(tick(m)) goto fail;
            r = c[i].r;
            if(r->in_use) continue;             /* no rule twice in one chain */
            fb.len = 0;
            ok = 1;
            for(d = r->deps; d && ok > 0; d = d->next) {
                s = rule_dep(m, d, f->name, &c[i], &g);
                if(s < 0) ok = -1;
                else if(!s) ok = 0;
                else if(there(m, g)) continue;
                else if(!pass || g->impossible) ok = 0;         /* the first time round only what is there counts */
                else {
                    r->in_use = 1;
                    ok = search(m, g, depth + 1, &one.how);
                    r->in_use = 0;
                    if(!ok) g->impossible = 1;  /* for good (2) */
                    else if(ok > 0) {
                        one.file = g;
                        tc_buf_put(&fb, &one, sizeof(one));
                    }
                }
            }
            if(ok < 0) goto fail;
            if(!ok) continue;                   /* what was found for the prerequisites before the one that failed is dropped (1) */
            if(fb.failed) { mk_nomem(m); goto fail; }
            v = (struct found *)fb.p;
            for(k = 0; k < fb.len / sizeof(*v); k++) {          /* the rule applies: what it needs is in force from here on (1) */
                g = v[k].file;
                if(g->cmd) g->deps = g->deps_tail = NULL;       /* a rule left for the name before: this one replaces it */
                if(apply(m, g, &v[k].how)) goto fail;
                g->mentioned = 1;
                g->searched = 1;
                g->chain = 1;
            }
            *how = c[i];
            tc_buf_free(&cb);
            tc_buf_free(&fb);
            return 1;
        }
    }
    tc_buf_free(&cb);
    tc_buf_free(&fb);
    return 0;
fail:
    tc_buf_free(&cb);
    tc_buf_free(&fb);
    return -1;
}

/* f gets the rule: its prerequisites (before the ones f has, so that $< is the rule's first),
   its recipe, and the stem for $*. */
static int apply(struct mk *m, struct mk_file *f, const struct cand *c) {
    struct mk_dep *old = f->deps, *tail = f->deps_tail;
    const char *p, *end, *t = c->r->target;
    struct mk_pdep *d;
    struct mk_file *g;
    struct tc_buf b;

    f->deps = f->deps_tail = NULL;
    for(d = c->r->deps; d; d = d->next) {
        if(rule_dep(m, d, f->name, c, &g) <= 0 || mk_file_dep(m, f, g, d->order_only)) return -1;
        g->mentioned = 1;                       /* a prerequisite of a rule in force, like one a makefile names */
    }
    if(old) {
        if(f->deps_tail) f->deps_tail->next = old;
        else f->deps = old;
        f->deps_tail = tail;
    }
    tc_buf_init(&b);
    tc_buf_put(&b, f->name, c->dir);
    tc_buf_put(&b, c->stem.p, c->stem.n);
    if(b.failed) {
        tc_buf_free(&b);
        mk_nomem(m);
        return -1;
    }
    f->stem = mk_strn(m, b.p, b.len);
    tc_buf_free(&b);
    if(!f->stem) return -1;
    f->cmd = c->r->cmd;
    /* .PRECIOUS: %.o keeps every target made by a rule whose target pattern is %.o, as GNU's does ("./%.o" is "%.o") */
    while(t[0] == '.' && t[1] == '/') t += 2;
    p = m->precious.p;
    end = p ? p + m->precious.len : p;
    for(; p < end; p += strlen(p) + 1) if(!strcmp(p, t)) f->precious = 1;
    return 0;
}

/* f has no recipe of its own: the implicit rule for it, if there is one, gives it its
   prerequisites and its recipe. 1, 0 when there is none, -1 when the build must end: no memory,
   or one of the search's nets, which is said with the target's name and is never "no rule". */
int mk_implicit(struct mk *m, struct mk_file *f) {
    struct cand how;
    int r;

    if(f->searched) return f->cmd != NULL;
    f->searched = 1;
    m->search_steps = 0;
    m->search_over = m->search_deep = 0;
    r = search(m, f, 0, &how);
    if(m->search_over || m->search_deep) {
        if(m->search_over)
            tc_say(m->diag, TC_ERROR, NULL, 0, "*** the search for a rule that makes '%s' took more than %ld steps.  Stop.",
                   f->name, m->search_max);
        else tc_say(m->diag, TC_ERROR, NULL, 0, "*** the rules that could make '%s' follow one another more than %d deep.  Stop.",
                    f->name, MK_CHAIN_NET);
        m->stop = 1;
        r = -1;
    }
    if(r > 0 && apply(m, f, &how)) r = -1;
    return r;
}
