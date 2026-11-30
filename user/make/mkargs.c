/*
SurfOS make: the command line and MAKEFLAGS
----------------------
File: mkargs.c  Date: 11/22/26
----------------------
make [-f file] [-C dir] [-nskBqpire] [NAME=value...] [target...]

    -f file   read this makefile ("-": standard input); several add up
    -C dir    go to dir first
    -n        say what would run, and run nothing (but + lines and those with $(MAKE))
    -s        do not show the commands
    -k        after a failure, still make what does not need the failed target
    -S        take -k back
    -B        take every target as out of date
    -q        run nothing; status 0 when all is up to date, 1 when not
    -p        print the macros and rules read, then go on
    -i        go on when a command fails
    -r        no built-in rules
    -e        the environment's macros beat the makefile's
    -w        say which folder make works in (a make that make started does it by itself)
    -j [n]    taken, and one command runs at a time all the same
    --no-wait --no-print-directory --version --help, and GNU's long names for the letters

-t (touch) is refused: nothing on SurfOS can set a file's time.

MAKEFLAGS carries the letters and the command line's macros to a make that a recipe starts:
"nk -- CC=gcc OPT=a\ b". Its first word is letters when it has no = and no - in front; the words
after -- are macros, with \ before a blank or a \ inside one. mk_flags_text() writes what
mk_flags_parse() reads. MAKEFLAGS may also be another make's (the host tool under GNU make): the
letters and words this make does not know are passed over there, an option's argument with it,
where on the command line they are mistakes; -t is refused in both. A makefile may add to it
("MAKEFLAGS += -k"): mk_flags_reread() takes that up once the makefiles are read.
*/

#include <string.h>
#include "mk.h"

const char mk_usage[] =
    "usage: make [-f file] [-C dir] [-nskBqpire] [NAME=value...] [target...]\n";

void mk_cmdline_init(struct mk_cmdline *c) {
    memset(c, 0, sizeof(*c));
}

static void list_free(struct mk_list *l) {
    int i;

    for(i = 0; i < l->n; i++) tc_free(l->v[i]);
    tc_free(l->v);
    l->v = NULL;
    l->n = l->cap = 0;
}

void mk_cmdline_free(struct mk_cmdline *c) {
    list_free(&c->files);
    list_free(&c->dirs);
    list_free(&c->defs);
    list_free(&c->goals);
}

static int list_add(struct mk_list *l, const char *s, size_t n, struct tc_diag *d) {
    char **v, *copy;
    int cap;

    if(l->n == l->cap) {
        cap = l->cap ? l->cap * 2 : 8;
        v = tc_realloc(l->v, (size_t)cap * sizeof(*v));
        if(!v) goto nomem;
        l->v = v;
        l->cap = cap;
    }
    copy = tc_strndup(s, n);
    if(!copy) goto nomem;
    l->v[l->n++] = copy;
    return 0;
nomem:
    tc_say(d, TC_FATAL, NULL, 0, "*** out of memory.  Stop.");
    return -1;
}

static int bad(struct tc_diag *d, const char *what, const char *arg) {
    tc_say(d, TC_ERROR, NULL, 0, what, arg);
    return 2;
}

/* one letter: 0 when it is known and takes no argument */
static int letter(struct mk_cmdline *c, int ch, struct tc_diag *d) {
    char text[2];

    switch(ch) {
    case 'n': c->o.dry_run = 1; break;
    case 's': c->o.silent = 1; break;
    case 'k': c->o.keep_going = 1; break;
    case 'S': c->o.keep_going = 0; break;
    case 'B': c->o.always = 1; break;
    case 'q': c->o.question = 1; break;
    case 'p': c->o.print_db = 1; break;
    case 'i': c->o.ignore_errors = 1; break;
    case 'r': c->o.no_builtin = 1; break;
    case 'e': c->o.env_overrides = 1; break;
    case 'w': c->print_dir = 1; break;
    case 'v': c->version = 1; break;
    case 'h': c->help = 1; break;
    case 't': return bad(d, "-t: nothing on SurfOS can set a file's time%s", "");
    default:
        text[0] = (char)ch;
        text[1] = 0;
        return bad(d, "-%s is no option of make", text);
    }
    return 0;
}

static int all_digits(const char *s) {
    if(!*s) return 0;
    for(; *s; s++) if(*s < '0' || *s > '9') return 0;
    return 1;
}

static const struct {
    const char *name;
    int letter;
} long_names[] = {
    { "just-print", 'n' }, { "dry-run", 'n' }, { "recon", 'n' }, { "silent", 's' }, { "quiet", 's' },
    { "keep-going", 'k' }, { "no-keep-going", 'S' }, { "stop", 'S' }, { "always-make", 'B' }, { "question", 'q' },
    { "print-data-base", 'p' }, { "ignore-errors", 'i' }, { "no-builtin-rules", 'r' },
    { "environment-overrides", 'e' }, { "print-directory", 'w' }, { "version", 'v' }, { "help", 'h' },
    { "touch", 't' },
};

/* --name or --name=value */
static int long_option(struct mk_cmdline *c, const char *a, struct tc_diag *d) {
    const char *eq = strchr(a, '=');
    size_t n = eq ? (size_t)(eq - a) : strlen(a), i;

    if(n == 4 && !memcmp(a, "file", 4) && eq) return list_add(&c->files, eq + 1, strlen(eq + 1), d) ? 2 : 0;
    if(n == 8 && !memcmp(a, "makefile", 8) && eq) return list_add(&c->files, eq + 1, strlen(eq + 1), d) ? 2 : 0;
    if(n == 9 && !memcmp(a, "directory", 9) && eq) return list_add(&c->dirs, eq + 1, strlen(eq + 1), d) ? 2 : 0;
    if(n == 4 && !memcmp(a, "jobs", 4)) { c->jobs_said = 1; return 0; }
    if(!eq && !strcmp(a, "no-wait")) { c->o.no_wait = 1; return 0; }
    if(!eq && !strcmp(a, "no-print-directory")) { c->print_dir = -1; return 0; }
    for(i = 0; !eq && i < sizeof(long_names) / sizeof(long_names[0]); i++)
        if(!strcmp(a, long_names[i].name)) return letter(c, long_names[i].letter, d);
    return bad(d, "--%s is no option of make", a);
}

/* is --a one of ours? MAKEFLAGS may come from another make, whose own words are passed over */
static int known_long(const char *a) {
    size_t n = strcspn(a, "="), i;

    if((n == 4 && !memcmp(a, "jobs", 4)) || !strcmp(a, "no-wait") || !strcmp(a, "no-print-directory")) return 1;
    for(i = 0; i < sizeof(long_names) / sizeof(long_names[0]); i++) if(!strcmp(a, long_names[i].name)) return 1;
    return 0;
}

static int is_macro(const char *a) {
    const char *eq = strchr(a, '=');

    return eq && eq != a;
}

int mk_args_parse(struct mk_cmdline *c, int argc, char *const *argv, struct tc_diag *d) {
    const char *a, *o;
    int i, r, options = 1;

    for(i = 0; i < argc; i++) {
        a = argv[i];
        if(!options || a[0] != '-' || !a[1]) {
            if(list_add(is_macro(a) ? &c->defs : &c->goals, a, strlen(a), d)) return 2;
            continue;
        }
        if(a[1] == '-') {
            if(!a[2]) options = 0;
            else if((r = long_option(c, a + 2, d)) != 0) return r;
            continue;
        }
        for(o = a + 1; *o; o++) {
            if(*o == 'f' || *o == 'C') {        /* the rest of the word, or the next word, is its argument */
                const char *arg = o[1] ? o + 1 : i + 1 < argc ? argv[++i] : NULL;

                if(!arg) return bad(d, *o == 'f' ? "-f wants a file%s" : "-C wants a folder%s", "");
                if(list_add(*o == 'f' ? &c->files : &c->dirs, arg, strlen(arg), d)) return 2;
                break;
            }
            if(*o == 'j') {                     /* -j, -j4, -j 4 */
                c->jobs_said = 1;
                if(!o[1] && i + 1 < argc && all_digits(argv[i + 1])) i++;
                else if(o[1] && !all_digits(o + 1)) return bad(d, "-j wants a number, not %s", o + 1);
                break;
            }
            if((r = letter(c, *o, d)) != 0) return r;
        }
    }
    return 0;
}

/* One letter of MAKEFLAGS: this make's own are taken (-t is refused as on the command line),
   any other is another make's and means nothing here. */
static int flag_letter(struct mk_cmdline *c, int ch, struct tc_diag *d) {
    return ch && strchr("nskSBqpirewt", ch) ? letter(c, ch, d) : 0;
}

/* MAKEFLAGS: what this make wrote for the make a command starts (mk_flags_text()), what a
   makefile added to that, or what another make left in the environment.

   - A word with no - in front and an = in it is a macro, wherever it stands.
   - The first word, when it has neither, is a word of flags when every character of it is a
     letter GNU make writes there for an option that takes no argument (GNU 3.81 writes "Rrn" for
     -nR): then each letter that is this make's sets its flag, t is refused, and the others are
     passed over one by one. A word with any other character ("Oline") is no word of flags.
   - A word with one - is letters, up to the first that takes an argument in GNU make (-I -O -l
     -o -W -j -f -C -E): what follows that letter in the word is its argument, or the next word
     is when nothing follows, and both are passed over whole, since "-Oline" is no -n and
     "-Otarget" no -t.
   - A word with -- is one of this make's long names, --touch (refused), or nobody's.
   - -- alone is only where the macros begin, as this make writes it: a makefile's
     "MAKEFLAGS += -k" lands after it when the command line had a macro, and is an option all the
     same. A macro of the command line whose name begins with - (make -- -n=1) is written with a
     \ before it, and a word that begins with a \ is never an option; GNU make writes it bare, after
     its --, and there a word of the form -NAME=value is the macro it is in GNU make. */
int mk_flags_parse(struct mk_cmdline *c, const char *s, struct tc_diag *d) {
    struct tc_buf w;
    const char *o;
    int first = 1, skip = 0, after = 0, plain, r = 0;

    tc_buf_init(&w);
    while(*s && !r) {
        while(*s == ' ') s++;
        if(!*s) break;
        w.len = 0;
        plain = *s == '\\';                     /* a \ before the first character: the word is no option, whatever it begins with */
        for(; *s && *s != ' '; s++) {
            if(*s == '\\' && s[1]) s++;
            tc_buf_putc(&w, *s);
        }
        if(tc_buf_terminate(&w)) {
            tc_say(d, TC_FATAL, NULL, 0, "*** out of memory.  Stop.");
            r = 2;
        } else if(skip) skip = 0;               /* the argument of the letter before it */
        else if(w.p[0] != '-' || plain || (after && w.p[1] != '-' && is_macro(w.p))) {       /* (after --: GNU make's "-- -n=1") */
            if(is_macro(w.p)) r = list_add(&c->defs, w.p, w.len, d) ? 2 : 0;
            else if(first && strspn(w.p, "bBdehikLmnpqrRsStvw") == w.len) for(o = w.p; *o && !r; o++) r = flag_letter(c, *o, d);
        } else if(w.p[1] != '-') {
            for(o = w.p + 1; *o && !r; o++) {
                if(strchr("IOlWojfCE", *o)) {
                    if(*o == 'j') c->jobs_said = 1;
                    skip = !o[1] && *o != 'j' && *o != 'l' && *o != 'O';        /* those three may stand alone */
                    break;
                }
                r = flag_letter(c, *o, d);
            }
        } else if(!w.p[2]) after = 1;
        else if(known_long(w.p + 2)) r = long_option(c, w.p + 2, d);
        first = 0;
    }
    tc_buf_free(&w);
    return r;
}

/* After the makefiles are read: MAKEFLAGS as they left it. "MAKEFLAGS += -k" in a makefile
   is this make's -k from then on, as in GNU's; what was decided before the makefiles were
   read stays (-e, -C, -f). Options only come on this way: the command line's stay. The macro
   is then written anew in this make's own form, so that the make a command starts gets the
   options before the -- and the macros after it, whatever order the makefile left them in. */
int mk_flags_reread(struct mk *m, struct mk_cmdline *c) {
    struct mk_macro *v = mk_macro_find(m, "MAKEFLAGS", 9);
    struct mk_cmdline now;
    struct tc_buf b;
    int r = 0;

    if(!v || v->origin == MK_O_UNDEFINED || m->stop) return m->stop ? 2 : 0;
    tc_buf_init(&b);
    mk_cmdline_init(&now);
    now.o = c->o;
    now.print_dir = c->print_dir;
    if(v->recursive) r = mk_expand(m, v->value, strlen(v->value), &b) ? 2 : 0;
    else tc_buf_puts(&b, v->value);
    if(tc_buf_terminate(&b)) { mk_nomem(m); r = 2; }
    if(!r) r = mk_flags_parse(&now, b.p, m->diag);
    if(!r) {
        now.o.env_overrides = c->o.env_overrides;
        c->o = now.o;
        c->print_dir = now.print_dir;
        m->o = now.o;
        b.len = 0;
        if(mk_flags_text(&now, &b)) { mk_nomem(m); r = 2; }
        else if(mk_macro_set(m, "MAKEFLAGS", 9, b.p, b.len, v->origin, 0) < 0) r = 2;
    }
    mk_cmdline_free(&now);
    tc_buf_free(&b);
    return r;
}

int mk_flags_text(const struct mk_cmdline *c, struct tc_buf *out) {
    const char *s;
    int i;

    if(c->o.dry_run) tc_buf_putc(out, 'n');
    if(c->o.silent) tc_buf_putc(out, 's');
    if(c->o.keep_going) tc_buf_putc(out, 'k');
    if(c->o.always) tc_buf_putc(out, 'B');
    if(c->o.question) tc_buf_putc(out, 'q');
    if(c->o.ignore_errors) tc_buf_putc(out, 'i');
    if(c->o.no_builtin) tc_buf_putc(out, 'r');
    if(c->o.env_overrides) tc_buf_putc(out, 'e');
    if(c->print_dir > 0) tc_buf_putc(out, 'w');
    if(c->o.no_wait) tc_buf_puts(out, " --no-wait");
    if(c->print_dir < 0) tc_buf_puts(out, " --no-print-directory");
    if(c->defs.n) tc_buf_puts(out, " --");
    for(i = 0; i < c->defs.n; i++) {
        tc_buf_putc(out, ' ');
        for(s = c->defs.v[i]; *s; s++) {
            if(*s == ' ' || *s == '\\' || (*s == '-' && s == c->defs.v[i])) tc_buf_putc(out, '\\');
            tc_buf_putc(out, *s);
        }
    }
    return tc_buf_terminate(out);
}
