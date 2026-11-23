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

mk_implicit() is GNU's search as its manual gives it ("Implicit Rule Search Algorithm"), written
from that description:

  - the rules whose target matches the name (its folder set aside unless the pattern has a /);
  - a rule whose target is % alone is not tried for a name with a known suffix or one that some
    other pattern matches: nothing looks for x.c.o;
  - first a rule all of whose prerequisites are there or are named in a makefile, then one whose
    missing prerequisites another implicit rule can make: never one whose target is % alone
    (GNU's makes no file in the middle of a chain with one), no rule twice in a chain,
    MK_CHAIN_DEPTH rules at most;
  - among those that apply, the one whose % matched least, and of equals the first.

Whether a name can be made is worked out once in a run and kept (search()). The two limits,
MK_SEARCH_MAX rules looked at for one target and MK_CHAIN_DEPTH, end the build with the target's
name when they decide anything: a search given up must never pass for "there is no rule".

What it does not do: delete the files in the middle of a chain afterwards. Nothing make did not
itself write is ever removed.
*/

#include <string.h>
#include "mk.h"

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
    h = mk_hash(name, n);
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
}

/* --- pattern rules ------------------------------------------------------------------------ */

static int same_deps(const struct mk_pdep *a, const struct mk_pdep *b) {
    for(; a && b; a = a->next, b = b->next)
        if(strcmp(a->name, b->name) || a->order_only != b->order_only) return 0;
    return !a && !b;
}

/* A rule with the target and prerequisites of an earlier one takes its place. One with no recipe
   makes nothing: it is how a makefile takes a built-in rule away, whose suffix rule comes to
   this list only after the makefiles (mk_rules_finish()) and finds its place taken. */
int mk_prule_add(struct mk *m, const char *target, size_t tn, struct mk_pdep *deps, struct mk_cmd *cmd) {
    struct mk_prule *r;

    for(r = m->prules; r; r = r->next) {
        if(strlen(r->target) == tn && !memcmp(r->target, target, tn) && same_deps(r->deps, deps)) {
            if(!cmd || !cmd->builtin) r->cmd = cmd;     /* a built-in rule never takes a makefile's place */
            return 0;
        }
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
    r = mk_prule_add(m, b.p, b.len, d, f->cmd);
    tc_buf_free(&b);
    f->suffix_rule = 1;
    return r;
}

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
    return 0;
}

/* --- the search --------------------------------------------------------------------------- */

struct found {
    struct mk_prule *rule;
    struct mk_str stem;
    size_t dir;                 /* the length of the folder part that goes before the stem */
};

/* The name a rule's prerequisite stands for: the folder goes back on where the stem goes in.
   NULL with *fits 0 when the name would be longer than a name may be: the rule then does not
   apply (a long target must not end the build because some rule would add a suffix to it);
   NULL with *fits 1 for no memory. */
static struct mk_file *dep_file(struct mk *m, const struct mk_pdep *d, const char *name, const struct found *fo, int *fits) {
    struct mk_file *g = NULL;
    struct tc_buf b;

    *fits = 1;
    tc_buf_init(&b);
    if(strchr(d->name, '%')) tc_buf_put(&b, name, fo->dir);
    mk_pat_put(&b, d->name, strlen(d->name), fo->stem.p, fo->stem.n);
    if(b.failed) mk_nomem(m);
    else if(!b.len || b.len > MK_NAME_MAX) *fits = 0;
    else g = mk_file_get(m, b.p, b.len, 1);
    tc_buf_free(&b);
    return g;
}

/* Can f be made by an implicit rule, and by which? 1 and the rule, 0 when none applies, -1 for
   trouble (no memory, or the search passed MK_SEARCH_MAX: m->search_over).

   depth 0 is the search for a target; deeper ones ask whether a rule's missing prerequisite
   could be made in its turn. There a rule whose target is % alone is never tried (GNU's does
   not make a file in the middle of a chain with one), any rule that applies will do, and the
   answer is kept in the file (can), so that each name is worked out once in a run and the work
   is names times rules, not rules to the power of the chain's length. An answer "no" is kept
   only when nothing cut the search short on the way (*cut): a rule that was in use further up,
   a name being worked out further up, or the chain's limit; such a "no" could be a "yes" from
   somewhere else. */
static int search(struct mk *m, struct mk_file *f, int depth, struct found *out, int *cut) {
    const char *name = f->name;
    size_t n = strlen(name), dir = mk_dir_len(name, n);
    struct mk_prule *r;
    struct mk_pdep *d;
    struct mk_file *g;
    struct found fo, best, sub;
    struct mk_str stem;
    int typed = 1, pass, ok, slash, got, fits, below;

    if(!depth) {
        typed = mk_ends_with_suffix(m, name, n) != 0;
        for(r = m->prules; r && !typed; r = r->next) {
            if(r->any) continue;
            slash = strchr(r->target, '/') != NULL;
            typed = slash ? mk_pat_match(r->target, strlen(r->target), name, n, &stem)
                          : mk_pat_match(r->target, strlen(r->target), name + dir, n - dir, &stem);
            if(typed && !stem.n) typed = 0;
        }
    }
    best.rule = NULL;
    best.stem.n = 0;
    for(pass = 0; pass < 2 && !best.rule; pass++) {
        for(r = m->prules; r && !(best.rule && depth); r = r->next) {
            m->search_total++;
            if(++m->search_steps > MK_SEARCH_MAX) {            /* every rule looked at counts */
                m->search_over = 1;
                return -1;
            }
            if(!r->cmd || (r->any && typed)) continue;
            slash = strchr(r->target, '/') != NULL;
            fo.rule = r;
            fo.dir = slash ? 0 : dir;
            if(!mk_pat_match(r->target, strlen(r->target), name + fo.dir, n - fo.dir, &fo.stem) || !fo.stem.n) continue;
            if(r->in_use) {                     /* no rule twice in one chain */
                *cut = 1;
                continue;
            }
            if(best.rule && fo.stem.n >= best.stem.n) continue;
            ok = 1;
            for(d = r->deps; d && ok; d = d->next) {
                g = dep_file(m, d, name, &fo, &fits);
                if(!g && fits) return -1;
                if(!g || g == f) { ok = 0; break; }
                if(g->mentioned || g->is_target || (!g->phony && mk_exists(m, g))) continue;
                if(!pass || g->can == MK_CANNOT) { ok = 0; break; }     /* the first time round only what is there counts */
                if(g->can == MK_CAN) continue;
                if(g->looking || depth + 1 >= MK_CHAIN_DEPTH) {
                    if(!g->looking) m->chain_cut = 1;
                    *cut = 1;
                    ok = 0;
                    break;
                }
                r->in_use = g->looking = 1;
                below = 0;
                got = search(m, g, depth + 1, &sub, &below);
                r->in_use = g->looking = 0;
                if(got < 0) return -1;
                if(got) g->can = MK_CAN;
                else if(!below) g->can = MK_CANNOT;
                else *cut = 1;
                if(!got) ok = 0;
            }
            if(ok) best = fo;
        }
    }
    if(!best.rule) return 0;
    *out = best;
    return 1;
}

/* f has no recipe of its own: the implicit rule for it, if there is one, gives it its
   prerequisites (before the ones f has, so that $< is the rule's first) and its recipe.
   A search that had to be given up is a mistake that ends the build, never "no rule": the
   target would be left as it is and the build would look done. */
int mk_implicit(struct mk *m, struct mk_file *f) {
    struct mk_dep *old, *tail;
    struct mk_pdep *d;
    struct mk_file *g;
    struct found fo;
    struct tc_buf b;
    const char *p, *end;
    int r, fits, cut = 0;

    if(f->searched) return f->cmd != NULL;
    f->searched = 1;
    m->search_steps = 0;
    m->search_over = m->chain_cut = 0;
    f->looking = 1;
    r = search(m, f, 0, &fo, &cut);
    f->looking = 0;
    if(m->search_over) {
        tc_say(m->diag, TC_ERROR, NULL, 0, "*** the search for a rule that makes '%s' took more than %ld steps.  Stop.", f->name,
               MK_SEARCH_MAX);
        m->stop = 1;
        return -1;
    }
    if(!r && m->chain_cut) {
        tc_say(m->diag, TC_ERROR, NULL, 0, "*** a rule for '%s' may need more than %d implicit rules one after another.  Stop.",
               f->name, MK_CHAIN_DEPTH);
        m->stop = 1;
        return -1;
    }
    if(r <= 0) return r;
    old = f->deps;
    tail = f->deps_tail;
    f->deps = f->deps_tail = NULL;
    for(d = fo.rule->deps; d; d = d->next) {
        g = dep_file(m, d, f->name, &fo, &fits);
        if(!g || mk_file_dep(m, f, g, d->order_only)) return -1;
    }
    if(old) {
        if(f->deps_tail) f->deps_tail->next = old;
        else f->deps = old;
        f->deps_tail = tail;
    }
    tc_buf_init(&b);
    tc_buf_put(&b, f->name, fo.dir);
    tc_buf_put(&b, fo.stem.p, fo.stem.n);
    if(b.failed) {
        tc_buf_free(&b);
        mk_nomem(m);
        return -1;
    }
    f->stem = mk_strn(m, b.p, b.len);
    tc_buf_free(&b);
    if(!f->stem) return -1;
    f->cmd = fo.rule->cmd;
    /* .PRECIOUS: %.o keeps every target made by a rule whose target pattern is %.o, as GNU's does */
    p = m->precious.p;
    end = p ? p + m->precious.len : p;
    for(; p < end; p += strlen(p) + 1) if(!strcmp(p, fo.rule->target)) f->precious = 1;
    return 1;
}
