/*
SurfOS make: what is out of date, in what order, and the commands
----------------------
File: mkbuild.c Date: 11/22/26
----------------------
update() brings one target up to date: first its prerequisites, in the order the makefile names
them, then the target itself when it has to be made:

  - it is .PHONY, or its file is not there, or -B was given;
  - or a prerequisite is NOT OLDER than it. This is SurfOS's rule (mk.h): GNU's is "newer". A
    prerequisite that was made in this run and is no file afterwards (a phony one, or one whose
    recipe did not write it) counts as made this instant, as in GNU's; one whose file is there is
    taken at its file's time, so a recipe that leaves its target alone does not rebuild the rest.

Before the first command of a recipe make waits until the clock has passed the step of the newest
prerequisite (wait_for_clock()), three seconds at most, so that what it writes is newer than what
it was made from and the next make does nothing. A prerequisite whose time is ahead of the clock is
said once: the clock is the CMOS clock, and nothing sets it right.

A target with neither a rule nor a file is an error ("No rule to make target"). A circle in the
graph is said and the prerequisite that closes it dropped. Prerequisites more than MK_GRAPH_DEPTH
deep end the build, since each level is a level of this function.

A recipe's lines are expanded one at a time, just before each runs. @ keeps a command from being
shown, - lets it fail, + runs it even under -n (and so does a line that names $(MAKE)). A command
that fails ends the build, or with -k only the targets that needed it, with GNU's messages:
"make: *** [target] Error 1".

Also here: the automatic macros ($@ $< $^ $+ $? $* $| and their D and F forms), -p, and the start
and end of a struct mk with the built-in macros and rules.
*/

#include <string.h>
#include "mk.h"

/* --- the built-in macros and rules -------------------------------------------------------- */

/* The names and the commands are GNU's (as its -p prints them), so that a makefile written for
   it finds what it expects. The suffix rules make "%: %.o", "%: %.c" and "%.o: %.c" and the two
   for assembly; .SUFFIXES with no names takes them all away. One is not GNU's: a .S file goes
   through cc with CPPFLAGS and CFLAGS (SurfOS's cc preprocesses it itself and has no ASFLAGS),
   where GNU's COMPILE.S has ASFLAGS and TARGET_MACH. */
static const char builtin_macros[] =
    "CC = cc\n"
    "AS = as\n"
    "AR = ar\n"
    "ARFLAGS = rv\n"
    "LD = ld\n"
    "RM = rm -f\n"
    "OUTPUT_OPTION = -o $@\n"
    "COMPILE.c = $(CC) $(CFLAGS) $(CPPFLAGS) $(TARGET_ARCH) -c\n"
    "LINK.c = $(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) $(TARGET_ARCH)\n"
    "LINK.o = $(CC) $(LDFLAGS) $(TARGET_ARCH)\n"
    "COMPILE.s = $(AS) $(ASFLAGS) $(TARGET_MACH)\n"
    "COMPILE.S = $(CC) $(CPPFLAGS) $(CFLAGS) -c\n";

static const char builtin_rules[] =
    ".SUFFIXES: .o .c .s .S\n"
    ".o:\n\t$(LINK.o) $^ $(LOADLIBES) $(LDLIBS) -o $@\n"
    ".c:\n\t$(LINK.c) $^ $(LOADLIBES) $(LDLIBS) -o $@\n"
    ".c.o:\n\t$(COMPILE.c) $(OUTPUT_OPTION) $<\n"
    ".s.o:\n\t$(COMPILE.s) -o $@ $<\n"
    ".S.o:\n\t$(COMPILE.S) -o $@ $<\n";

struct mk *mk_new(const struct mk_host *h, struct tc_diag *d, const struct mk_opts *o) {
    struct mk *m = tc_malloc(sizeof(*m));

    if(!m) {
        tc_say(d, TC_FATAL, NULL, 0, "*** out of memory.  Stop.");
        return NULL;
    }
    memset(m, 0, sizeof(*m));
    m->host = h;
    m->diag = d;
    m->o = *o;
    m->search_max = MK_SEARCH_MAX;
    m->files = m->files_first;
    m->file_buckets = MK_HASH;
    tc_buf_init(&m->suffixes);
    tc_buf_init(&m->precious);
    tc_buf_init(&m->own_suffixes);
    m->builtin = 1;
    mk_read_text(m, "(built in)", builtin_macros, sizeof(builtin_macros) - 1);
    if(!o->no_builtin) mk_read_text(m, "(built in)", builtin_rules, sizeof(builtin_rules) - 1);
    m->builtin = 0;
    m->file = NULL;
    m->line = 0;
    if(m->stop) {
        mk_free(m);
        return NULL;
    }
    return m;
}

void mk_free(struct mk *m) {
    if(!m) return;
    mk_macros_free(m);
    mk_chunks_free(m);
    if(m->files != m->files_first) tc_free(m->files);
    tc_buf_free(&m->suffixes);
    tc_buf_free(&m->precious);
    tc_buf_free(&m->own_suffixes);
    tc_free(m);
}

/* --- standard output ---------------------------------------------------------------------- */

static void print(struct mk *m, const char *s) {
    m->host->print(m->host->ctx, s, strlen(s));
}

/* "make: " or, in a make that a make started, "make[1]: " */
static void print_name(struct mk *m) {
    struct mk_macro *v = mk_macro_find(m, "MAKELEVEL", 9);

    print(m, "make");
    if(v && v->value[0] && strcmp(v->value, "0")) {
        print(m, "[");
        print(m, v->value);
        print(m, "]");
    }
    print(m, ": ");
}

/* --- times -------------------------------------------------------------------------------- */

/* A prerequisite whose time is ahead of the clock is said, once in a run, whether or not it
   decides anything: the clock is wrong, and every build that the file is in goes wrong with
   it. m->clock is the clock as last read: it only goes on, so a time not ahead of it is not
   ahead of the clock, and the clock is read again only for one that is. */
static void ahead_of_clock(struct mk *m, struct mk_file *dep) {
    if(m->future_said || dep->phony || !mk_exists(m, dep) || dep->mtime <= m->clock + MK_STEP) return;
    m->clock = m->host->now(m->host->ctx);
    if(dep->mtime <= m->clock + MK_STEP) return;
    m->future_said = 1;
    tc_say(m->diag, TC_WARNING, NULL, 0, "the time of '%s' is ahead of the clock: is the clock right?", dep->name);
}

/* Is dep a reason to make f again? f's file is there. */
static int newer(struct mk *m, struct mk_file *f, struct mk_file *dep) {
    if(dep->newest) return 1;
    if(dep->phony || !mk_exists(m, dep)) return 0;
    return dep->mtime >= f->mtime;
}

/* Before a recipe's first command: until the clock is a whole step past the newest prerequisite,
   so that what the commands write is newer than every one of them. */
static void wait_for_clock(struct mk *m, struct mk_file *f) {
    unsigned long latest = 0, now;
    struct mk_dep *d;
    int any = 0, i;

    if(m->o.no_wait || f->phony) return;
    for(d = f->deps; d; d = d->next) {
        if(d->order_only || d->dropped || d->file->phony || !mk_exists(m, d->file)) continue;
        if(!any || d->file->mtime > latest) latest = d->file->mtime;
        any = 1;
    }
    for(i = 0; any && i <= MK_STEP; i++) {
        now = m->host->now(m->host->ctx);
        if(now >= latest + MK_STEP || latest > now + MK_STEP) return;   /* past it, or the clock is wrong */
        m->host->wait(m->host->ctx);
    }
}

/* --- $@ and the rest ---------------------------------------------------------------------- */

/* one name of an automatic macro, whole or its D or F part */
static int auto_word(struct mk *m, struct tc_buf *out, int *any, const char *s, int part) {
    size_t n = strlen(s), d = mk_dir_len(s, n);

    if(*any && mk_put(m, out, " ", 1)) return -1;
    *any = 1;
    if(!part) return mk_put(m, out, s, n);
    if(part == 'F') return mk_put(m, out, s + d, n - d);
    if(!d) return mk_put(m, out, ".", 1);
    return mk_put(m, out, s, d > 1 ? d - 1 : d);
}

int mk_auto(struct mk *m, const char *name, size_t n, struct tc_buf *out) {
    struct mk_file *f = m->cur;
    struct mk_dep *d;
    struct tc_buf stem;
    int c, part = 0, any = 0, r = 0, all;
    size_t k;

    if(!n) return 0;                            /* $(): no name at all, and nothing of name's to read */
    c = name[0];
    if(n == 2 && (name[1] == 'D' || name[1] == 'F')) part = name[1];
    else if(n != 1) return 0;
    if(!c || !strchr("@<^+?*|%", c)) return 0;
    if(c == '%') return 1;                      /* a member of an archive: this make has none */
    if(c == '@') return auto_word(m, out, &any, f->name, part) ? -1 : 1;
    if(c == '*') {
        if(f->stem) return auto_word(m, out, &any, f->stem, part) ? -1 : 1;
        k = mk_ends_with_suffix(m, f->name, strlen(f->name));
        if(!k) return 1;
        tc_buf_init(&stem);
        if(tc_buf_put(&stem, f->name, strlen(f->name) - k) || tc_buf_terminate(&stem)) { mk_nomem(m); r = -1; }
        else r = auto_word(m, out, &any, stem.p, part);
        tc_buf_free(&stem);
        return r ? -1 : 1;
    }
    all = f->phony || !mk_exists(m, f) || m->o.always;
    m->gen++;
    /* $|: a name that is a prerequisite of the other kind too is one of those, and not here (GNU make's) */
    for(d = c == '|' ? f->deps : NULL; d; d = d->next) if(!d->dropped && !d->order_only) d->file->mark = m->gen;
    for(d = f->deps; d && !r; d = d->next) {
        if(d->dropped || (c == '|') != (d->order_only != 0)) continue;
        if(c != '+' && c != '<' && d->file->mark == m->gen) continue;   /* a name is there once */
        if(c == '?' && !all && !newer(m, f, d->file)) continue;
        /* a phony prerequisite after .SECONDARY with no names is no newer file to GNU make 4.3: not in $? (the
           target is made for it all the same) */
        if(c == '?' && !all && d->file->phony && m->all_secondary) continue;
        d->file->mark = m->gen;
        r = auto_word(m, out, &any, d->file->name, part);
        if(c == '<') break;
    }
    return r ? -1 : 1;
}

/* --- commands ----------------------------------------------------------------------------- */

static int ignored(struct mk *m, struct mk_file *f) {
    return m->o.ignore_errors || m->all_ignore || f->ignore;
}

#define P_SILENT 1              /* @ */
#define P_IGNORE 2              /* - */
#define P_ALWAYS 4              /* +, or the line names $(MAKE) */

/* the @ - + at the front of a command: their bits, and *s past them */
static int prefixes(const char **s) {
    int bits = 0;

    for(;; (*s)++) {
        if(**s == '@') bits |= P_SILENT;
        else if(**s == '-') bits |= P_IGNORE;
        else if(**s == '+') bits |= P_ALWAYS;
        else if(!mk_blank((unsigned char)**s)) return bits;
    }
}

/* One recipe line after its expansion: a command, or several when a define's lines came out of
   it; base is the prefixes the makefile's line has, which are every one's. 0, 1 when a command
   failed, -1 when the build must stop. */
static int run_lines(struct mk *m, struct mk_file *f, char *text, int base, int *waited) {
    const char *s;
    char *at = text, *next, *e;
    int bits, status, was = f->exists;
    unsigned long before = f->mtime;

    for(; at; at = next) {
        for(e = at; (e = strchr(e, '\n')) != NULL && e > at && e[-1] == '\\'; e++);     /* a \ takes the line end in */
        next = e ? e + 1 : NULL;
        if(e) *e = 0;
        s = at;
        bits = base | prefixes(&s);
        if(!*s) continue;
        if(m->o.dry_run || !((bits & P_SILENT) || m->o.silent || m->all_silent || f->silent)) {
            print(m, s);
            print(m, "\n");
        }
        if(m->o.dry_run && !(bits & P_ALWAYS)) continue;
        if(!*waited) {
            *waited = 1;
            wait_for_clock(m, f);
        }
        if(mk_export_all(m)) return -1;
        status = m->host->run(m->host->ctx, s);
        if(!status) continue;
        if(status < 0) tc_say(m->diag, TC_ERROR, NULL, 0, "*** [%s] the command could not be started: %s", f->name, strerror(-status));
        else if((bits & P_IGNORE) || ignored(m, f)) tc_say(m->diag, TC_NOTE, NULL, 0, "[%s] Error %d (ignored)", f->name, status);
        else tc_say(m->diag, TC_ERROR, NULL, 0, "*** [%s] Error %d", f->name, status);
        if((bits & P_IGNORE) || ignored(m, f)) continue;
        if(m->delete_on_error && !f->phony && !f->precious) {         /* .PRECIOUS names what is never deleted */
            mk_restat(f);
            if(mk_exists(m, f) && (!was || f->mtime != before) && m->host->remove(m->host->ctx, f->name) >= 0)
                tc_say(m->diag, TC_NOTE, NULL, 0, "*** Deleting file '%s'", f->name);
        }
        return 1;
    }
    return 0;
}

static int run_recipe(struct mk *m, struct mk_file *f) {
    const char *file = m->file, *s;
    struct mk_line *l;
    struct tc_buf b;
    int line = m->line, r = 0, waited = 0, base;

    if(!f->cmd->first) return 0;
    m->ncmds++;
    if(m->o.question) {                         /* out of date: for update() a failure of a kind of its own */
        m->question_hit = 1;
        return 2;
    }
    tc_buf_init(&b);
    m->cur = f;
    for(l = f->cmd->first; l && !r; l = l->next) {
        m->file = f->cmd->file;
        m->line = l->line;
        b.len = 0;
        s = l->text;
        base = prefixes(&s);
        if(strstr(s, "$(MAKE)") || strstr(s, "${MAKE}")) base |= P_ALWAYS;
        if(mk_expand(m, s, strlen(s), &b)) r = -1;
        else if(tc_buf_terminate(&b)) { mk_nomem(m); r = -1; }
        else r = run_lines(m, f, b.p, base, &waited);
    }
    m->cur = NULL;
    m->file = file;
    m->line = line;
    tc_buf_free(&b);
    return r;
}

/* --- one target --------------------------------------------------------------------------- */

static int fail(struct mk *m, struct mk_file *f) {
    m->failed_for_real = 1;
    f->failed = 1;
    f->state = MK_DONE;
    return m->o.keep_going ? 1 : -1;
}

/* f has no rule and is not there: said for the target that needs it. As update(). */
static int no_rule(struct mk *m, struct mk_file *f, struct mk_file *parent) {
    if(parent) tc_say(m->diag, TC_ERROR, NULL, 0, "*** No rule to make target '%s', needed by '%s'.%s", f->name,
                      parent->name, m->o.keep_going ? "" : "  Stop.");
    else tc_say(m->diag, TC_ERROR, NULL, 0, "*** No rule to make target '%s'.%s", f->name, m->o.keep_going ? "" : "  Stop.");
    return fail(m, f);
}

/* Files that wait. A file in the middle of a chain of implicit rules, one that the search found
   its rule and no makefile names (mk_file.chain), is not made for its own sake: GNU make's rule,
   and its manual's ("Chains of Implicit Rules"). The same goes for a file that .SECONDARY or
   .INTERMEDIATE names, and after .SECONDARY with no names for every file but a phony one. How GNU
   make goes about it is not in the manual; this is what GNU make 3.81 and 4.3 do, as the cases
   tests/host/make/chain-*.mkt and secondary-*.mkt and tests/test_make.py's makefiles of every
   shape show it, run every way:

   A target is brought up to date in two passes over its prerequisites. The first updates each one
   that does not wait, in order, and only looks through each one that waits and is missing: what
   it would be made from is gone through in the same way, and whatever there is found newer than
   the target (not the missing file: it has no time) is a reason to make the target. Below a
   missing file a waiting file that is there is looked through too, by its time and then by what
   is below it, and not made. Only when the target must be made, for that or any reason, the
   second pass makes the prerequisites that were looked through, for real and in their order:
   so they come after the others, also under -B and under -k after another prerequisite failed.
   A name with no rule that waits is a mistake only in the second pass. A waiting file is looked
   through anew for every target that needs it, also after its commands ran and did not write it.

   GNU make deletes the chain files and .INTERMEDIATE's when it ends; this make deletes nothing. */

static int waits(struct mk *m, struct mk_file *f) {
    return (f->chain || m->all_secondary) && !f->phony;
}

static int update(struct mk *m, struct mk_file *f, struct mk_file *parent, int depth);
static int look(struct mk *m, struct mk_file *w, struct mk_file *top, int depth);

/* One prerequisite of under, for top, the target whose time decides (under itself, or a target
   above the missing files under is one of). -1: the build ends. Else bits: 1, it failed (-k);
   2, it is a reason to make top. */
static int prerequisite(struct mk *m, struct mk_dep *d, struct mk_file *under, struct mk_file *top, int depth) {
    struct mk_file *g = d->file;
    int exists = !g->phony && mk_exists(m, g), top_there = !top->phony && mk_exists(m, top), r;

    if(under != top && g->state == MK_DONE && g->failed) return 0;      /* seen through a missing file: no matter, unless that file is made */
    if(waits(m, g) && !(g->state == MK_DONE && g->failed) &&
       ((!exists && !g->newest) || (under != top && g->state != MK_DONE))) {    /* only looked through */
        if(exists && top_there && !d->order_only && g->mtime >= top->mtime) return 2;
        r = look(m, g, top, depth);
        return r < 0 || !d->order_only ? r : r & 1;
    }
    r = update(m, g, under, depth);
    if(r < 0) return -1;
    ahead_of_clock(m, g);
    if(r && !exists && !d->order_only) return 3;        /* it failed and is not there: top is out of date all the same */
    return (r ? 1 : 0) | (!d->order_only && top_there && newer(m, top, g) ? 2 : 0);
}

/* w waits and is not made now: what it would be made from, for top. As prerequisite(). */
static int look(struct mk *m, struct mk_file *w, struct mk_file *top, int depth) {
    struct mk_dep *d;
    int was = w->state, res = 0, r;

    if(w->look_gen == m->look_gen && w->look_top == top) return w->look_res;    /* a second way down to it */
    if(depth > MK_GRAPH_DEPTH) {
        tc_say(m->diag, TC_ERROR, NULL, 0, "*** the prerequisites of '%s' are more than %d deep.  Stop.", w->name, MK_GRAPH_DEPTH);
        return -1;
    }
    if(!w->cmd && !w->phony && mk_implicit(m, w) < 0) return -1;
    w->state = MK_BUSY;
    for(d = w->deps; d; d = d->next) {
        if(d->dropped) continue;
        if(d->file->state == MK_BUSY) {
            tc_say(m->diag, TC_NOTE, NULL, 0, "Circular %s <- %s dependency dropped.", w->name, d->file->name);
            d->dropped = 1;
            continue;
        }
        r = prerequisite(m, d, w, top, depth + 1);
        if(r < 0) {
            w->state = (unsigned char)was;
            return -1;
        }
        res |= r;
        if((r & 1) && !m->o.keep_going) break;  /* (-q, below) */
    }
    w->state = (unsigned char)was;
    w->look_gen = m->look_gen;
    w->look_top = top;
    w->look_res = (unsigned char)res;
    return res;
}

/* 0: up to date now. 1: it failed and the build goes on (-k). -1: the build ends. */
static int update(struct mk *m, struct mk_file *f, struct mk_file *parent, int depth) {
    struct mk_dep *d, *last = NULL;
    int r, failed = 0, must, exists, ran = 0;

    if(f->state == MK_DONE) return f->failed;
    if(depth > MK_GRAPH_DEPTH) {
        tc_say(m->diag, TC_ERROR, NULL, 0, "*** the prerequisites of '%s' are more than %d deep.  Stop.", f->name, MK_GRAPH_DEPTH);
        return -1;
    }
    f->state = MK_BUSY;
    if(!f->cmd && !f->phony && mk_implicit(m, f) < 0) return -1;
    exists = !f->phony && mk_exists(m, f);
    must = !exists || m->o.always;
    m->look_gen++;
    for(d = f->deps; d; d = d->next) {          /* the first pass (above) */
        if(d->dropped) continue;
        if(d->file->state == MK_BUSY) {
            tc_say(m->diag, TC_NOTE, NULL, 0, "Circular %s <- %s dependency dropped.", f->name, d->file->name);
            d->dropped = 1;
            continue;
        }
        r = prerequisite(m, d, f, f, depth + 1);
        if(r < 0) return -1;
        if(r & 1) failed = 1;
        if(r & 2) must = 1;
        /* Without -k a failure ends make at once, and this is not reached; but under -q a target that is out of
           date is a failure that only goes up: no more prerequisites are looked at, the ones that waited still
           are (a name with no rule among them is then said), and the next goal has its turn. GNU make 4.3's -q. */
        if(failed && !m->o.keep_going) {
            last = d;
            break;
        }
    }
    if(!f->is_target && !f->cmd) {              /* no rule makes it: a source */
        if(m->default_cmd) f->cmd = m->default_cmd;
        else if(!exists && !failed) return no_rule(m, f, parent);
        else if(!exists) {
            f->failed = 1;
            f->state = MK_DONE;
            return 1;
        }
        else {
            f->failed = (unsigned char)failed;
            f->state = MK_DONE;
            return failed;
        }
    }
    for(d = must ? f->deps : NULL; d; d = d->next) {            /* the second: the ones that were only looked through */
        if(!d->dropped && d->file->state != MK_DONE) {
            r = update(m, d->file, f, depth + 1);
            if(r < 0) return -1;
            if(r) failed = 1;
            if(r && !m->o.keep_going) break;
        }
        if(d == last) break;                    /* the first pass got no further */
    }
    if(failed) {
        f->failed = 1;
        f->state = MK_DONE;
        return 1;
    }
    if(must && f->cmd) {
        ran = f->cmd->first != NULL;
        r = run_recipe(m, f);
        if(r < 0) return -1;
        if(r == 2) {                            /* -q: out of date */
            f->failed = 1;
            f->state = MK_DONE;
            return 1;
        }
        if(r) return fail(m, f);
        mk_restat(f);
    }
    /* What depends on f: made this instant when it is no file now, or would be one only if -n (or -q) had run the
       commands; else its file's time says. A file that waits and is still not there is looked through again. */
    if(must && (f->phony || (ran && (m->o.dry_run || m->o.question)) || (!mk_exists(m, f) && !waits(m, f)))) f->newest = 1;
    f->state = MK_DONE;
    return 0;
}

/* --- -p ----------------------------------------------------------------------------------- */

static void print_cmd(struct mk *m, const struct mk_cmd *c) {
    struct mk_line *l;
    const char *s, *nl;

    for(l = c ? c->first : NULL; l; l = l->next) {
        for(s = l->text; s; s = nl ? nl + 1 : NULL) {
            nl = strchr(s, '\n');
            print(m, "\t");
            m->host->print(m->host->ctx, s, nl ? (size_t)(nl - s) : strlen(s));
            print(m, "\n");
        }
    }
}

/* The macros and the rules as a makefile would say them, in the order they were first met. */
int mk_print_db(struct mk *m) {
    struct mk_macro *v;
    struct mk_file *f;
    struct mk_prule *r;
    struct mk_pdep *pd;
    struct mk_dep *d;
    const char *p, *end;
    int bar;

    print(m, "# make's macros and rules, as it read them\n\n# macros\n");
    for(v = m->macro_first; v; v = v->next) {
        if(v->origin == MK_O_UNDEFINED || v->origin == MK_O_AUTOMATIC) continue;
        print(m, "# ");
        print(m, mk_origin_name(v->origin));
        print(m, v->exported ? ", exported\n" : "\n");
        if(strchr(v->value, '\n')) {
            print(m, "define ");
            print(m, v->name);
            print(m, "\n");
            print(m, v->value);
            print(m, "\nendef\n");
        } else {
            print(m, v->name);
            print(m, v->recursive ? " = " : " := ");
            print(m, v->value);
            print(m, "\n");
        }
    }
    print(m, "\n# rules\n");
    for(f = m->file_first; f; f = f->next) {
        if(!f->is_target || f->suffix_rule) continue;
        if(m->o.no_builtin && f->cmd && f->cmd->builtin) continue;      /* -r, wherever it came from: they are not in force */
        print(m, f->name);
        print(m, ":");
        bar = 0;
        for(d = f->deps; d; d = d->next) {
            if(d->order_only && !bar) { print(m, " |"); bar = 1; }
            print(m, " ");
            print(m, d->file->name);
        }
        print(m, f->phony ? "\n# .PHONY\n" : "\n");
        print_cmd(m, f->cmd);
    }
    print(m, "\n# pattern rules, the suffix rules among them\n");
    for(r = m->prules; r; r = r->next) {
        if(!r->cmd) continue;
        print(m, r->target);
        print(m, ":");
        bar = 0;
        for(pd = r->deps; pd; pd = pd->next) {
            if(pd->order_only && !bar) { print(m, " |"); bar = 1; }
            print(m, " ");
            print(m, pd->name);
        }
        print(m, "\n");
        print_cmd(m, r->cmd);
    }
    print(m, "\n.SUFFIXES:");
    p = m->suffixes.p;
    end = p ? p + m->suffixes.len : p;
    for(; p < end; p += strlen(p) + 1) {
        print(m, " ");
        print(m, p);
    }
    print(m, "\n");
    if(m->default_cmd) {
        print(m, ".DEFAULT:\n");
        print_cmd(m, m->default_cmd);
    }
    return 0;
}

/* --- the goals ---------------------------------------------------------------------------- */

int mk_build(struct mk *m, const char *const *goals, int ngoals) {
    struct mk_macro *v;
    struct mk_file *f;
    struct tc_buf goal;
    const char *one;
    long before;
    int i, r, status = 0;

    if(m->stop || mk_rules_finish(m)) return 2;
    if(m->o.print_db) mk_print_db(m);
    m->file = NULL;
    m->line = 0;
    tc_buf_init(&goal);
    if(!ngoals) {
        v = mk_macro_find(m, ".DEFAULT_GOAL", 13);
        if(v && v->origin != MK_O_UNDEFINED && !mk_expand(m, v->value, strlen(v->value), &goal) && goal.len) {
            if(tc_buf_terminate(&goal)) mk_nomem(m);
            one = goal.p;
        } else one = m->goal ? m->goal->name : NULL;
        if(!one && !m->stop) tc_say(m->diag, TC_ERROR, NULL, 0, "*** No targets.  Stop.");
        goals = &one;
        ngoals = one ? 1 : 0;
        if(!one) status = 2;
    }
    for(i = 0; i < ngoals && !m->stop; i++) {      /* every goal is a name that ought to exist, from the start, as in GNU's (mkrule.c) */
        f = mk_file_get(m, goals[i], strlen(goals[i]), 1);
        if(f) f->mentioned = 1;
    }
    for(i = 0; i < ngoals && !m->stop; i++) {
        f = mk_file_get(m, goals[i], strlen(goals[i]), 1);
        if(!f) { status = 2; break; }
        before = m->ncmds;
        r = update(m, f, NULL, 0);
        if(r < 0) {
            status = 2;
            break;
        }
        if(r && !m->failed_for_real) continue;  /* -q: out of date, and nothing else wrong so far */
        if(r) {
            status = 2;
            tc_say(m->diag, TC_NOTE, NULL, 0, "Target '%s' not remade because of errors.", f->name);
        } else if(m->ncmds == before && !m->o.silent && !m->o.question) {
            print_name(m);
            if(f->cmd) {
                print(m, "'");
                print(m, f->name);
                print(m, "' is up to date.\n");
            } else {
                print(m, "Nothing to be done for '");
                print(m, f->name);
                print(m, "'.\n");
            }
        }
    }
    tc_buf_free(&goal);
    if(!status && m->question_hit) status = 1;
    return m->stop || m->nomem ? 2 : status;
}
