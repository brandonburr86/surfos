/*
SurfOS host test: make (user/make/)
----------------------
File: test_make.c       Date: 11/22/26
----------------------
make's own files but main.c, as they are, against a world of the test's: files in memory with
times the test sets, a clock that moves only when the test says, commands that are written down
and not run (touch NAME, rm NAME, false, exit N and nostart act on that world).

What is here is what GNU make cannot be asked (tests/test_make.py asks it the rest):

  - SurfOS's rule for times: a target as old as a prerequisite is out of date; the wait for the
    clock before a recipe, and that a second make then finds nothing to do; a clock that stands
    still; a prerequisite ahead of the clock;
  - what this make refuses, each with its file and line;
  - the limits: references and includes and conditionals too deep, a macro that grows, a line
    that never ends expanding, prerequisites too deep, a circle, too many names for a wildcard;
  - memory: every allocation of a run refused in turn (the run ends with status 2 and "out of
    memory", nothing crashes), and nothing left allocated after any run, good or bad;
  - makefiles damaged at random, from the corpus in tests/host/make/ (pass its folder): no run
    may crash, hang or leave memory behind;
  - the command line and MAKEFLAGS;
  - the rule search where a test needs a file system or a count of its own: the search's steps for
    the shapes that must be quick, its two nets, a file system that folds case; and its written-out
    cases with GNU make's answers, so that they are checked where no GNU make is (the many
    generated makefiles are tests/test_make.py's, against GNU make itself).

    test_make [corpus-folder [long]]

Built and run by make unittest. The sanitizers are the Mac's (a -fsanitize build at -m32 hangs in
the devenv's emulation), by hand:

    cc -std=c99 -Wall -Wextra -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -Iuser/cc -Iuser/make \
       tests/host/test_make.c user/make/mk*.c user/cc/tcbuf.c -o /tmp/test_make && /tmp/test_make tests/host/make long
*/

#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mk.h"

static int checks, failures;

#define CHECK(x) do { checks++; if(!(x)) { failures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); } } while(0)

/* --- the world ---------------------------------------------------------------------------- */

#define FILES_MAX 6000

struct ffile {
    char *name, *text;
    unsigned long mtime;
};

static struct ffile files[FILES_MAX];
static int nfiles;
static unsigned long now;       /* the clock */
static int tick;                /* seconds each command takes */
static int stuck;               /* the clock does not move when waited for */
static int waits;
static int errors_said, quiet;

/* What make wrote. The test's own memory, not tc_malloc()'s: a refused allocation must be one of make's. */
struct text {
    char *p;
    size_t len, cap;
};

static struct text out, err, cmds, envlog;

static void text_put(struct text *t, const char *s, size_t n) {
    if(t->len + n + 1 > t->cap) {
        t->cap = (t->len + n + 1) * 2;
        t->p = realloc(t->p, t->cap);
        if(!t->p) abort();
    }
    memcpy(t->p + t->len, s, n);
    t->len += n;
    t->p[t->len] = 0;
}

static void text_printf(struct text *t, const char *fmt, ...) {
    char line[1200];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    text_put(t, line, strlen(line));
}

static void text_reset(struct text *t) {
    t->len = 0;
    text_put(t, "", 0);
}

static char *copy(const char *s) {
    char *p = malloc(strlen(s) + 1);

    if(!p) abort();
    strcpy(p, s);
    return p;
}

static struct ffile *fs_find(const char *name) {
    int i;

    for(i = 0; i < nfiles; i++) if(!strcmp(files[i].name, name)) return &files[i];
    return NULL;
}

static void fs_put(const char *name, const char *text, unsigned long mtime) {
    struct ffile *f = fs_find(name);

    if(!f) {
        if(nfiles == FILES_MAX) abort();
        f = &files[nfiles++];
        f->name = copy(name);
        f->text = NULL;
    }
    free(f->text);
    f->text = copy(text ? text : "");
    f->mtime = mtime;
}

static void fs_remove(const char *name) {
    struct ffile *f = fs_find(name);

    if(!f) return;
    free(f->name);
    free(f->text);
    *f = files[--nfiles];
}

static void fs_clear(void) {
    while(nfiles) fs_remove(files[0].name);
}

static void world(void) {
    fs_clear();
    now = 1000;
    tick = 0;
    stuck = 0;
    waits = 0;
}

static int h_load(void *ctx, const char *path, struct tc_buf *b) {
    struct ffile *f = fs_find(path);

    (void)ctx;
    if(!strcmp(path, "nul.mk")) return tc_buf_put(b, "A = 1\n\0B = 2\n", 13) ? -ENOMEM : 0;
    if(!strcmp(path, "folder.mk")) return -EISDIR;
    if(strlen(path) > 255) return -ENAMETOOLONG;
    if(!strcmp(path, "broken.mk")) return -EIO;
    if(!f) return -ENOENT;
    return tc_buf_put(b, f->text, strlen(f->text)) ? -ENOMEM : 0;
}

static int fs_folds;            /* the file system finds a name in any case */

static int same_folded(const char *a, const char *b) {
    for(; *a && *b; a++, b++) {
        int x = (unsigned char)*a, y = (unsigned char)*b;

        if(x >= 'A' && x <= 'Z') x += 'a' - 'A';
        if(y >= 'A' && y <= 'Z') y += 'a' - 'A';
        if(x != y) return 0;
    }
    return !*a && !*b;
}

static int h_mtime(void *ctx, const char *path, unsigned long *t) {
    struct ffile *f = fs_find(path);
    size_t n = strlen(path);
    int i;

    (void)ctx;
    for(i = 0; !f && fs_folds && i < nfiles; i++) if(same_folded(files[i].name, path)) f = &files[i];
    if(f) {
        *t = f->mtime;
        return 1;
    }
    for(i = 0; i < nfiles; i++) {               /* a folder is there when something is in it */
        if(!strncmp(files[i].name, path, n) && (files[i].name[n] == '/' || (n && path[n - 1] == '/'))) {
            *t = 1;
            return 1;
        }
    }
    return 0;
}

static unsigned long h_now(void *ctx) {
    (void)ctx;
    return now;
}

static void h_wait(void *ctx) {
    (void)ctx;
    waits++;
    if(!stuck) now++;
}

static int h_run(void *ctx, const char *cmd) {
    char word[128];
    const char *s = cmd;
    int n, status = 0;

    (void)ctx;
    text_printf(&cmds, "%s\n", cmd);
    if(!strncmp(s, "touch ", 6) || !strncmp(s, "rm ", 3)) {
        int touch = s[0] == 't';

        s += touch ? 6 : 3;
        while(sscanf(s, " %127s%n", word, &n) == 1) {
            if(touch) fs_put(word, "", now);
            else fs_remove(word);
            s += n;
        }
    } else if(!strcmp(s, "false")) status = 1;
    else if(!strncmp(s, "exit ", 5)) status = atoi(s + 5);
    else if(!strcmp(s, "nostart")) status = -ENOENT;
    now += (unsigned long)tick;
    return status;
}

/* "echo text" writes text; "nul" a name with a 0 byte in it; "nostart" cannot be started; anything else writes two lines */
static int h_shell(void *ctx, const char *cmd, struct tc_buf *b) {
    (void)ctx;
    if(!strcmp(cmd, "nostart")) return -ENOENT;
    if(!strcmp(cmd, "nul")) tc_buf_put(b, "CC\0clw\n", 7);
    else if(!strcmp(cmd, "nulend")) tc_buf_put(b, "x\n\0", 3);
    else if(!strncmp(cmd, "echo ", 5)) {
        tc_buf_puts(b, cmd + 5);
        tc_buf_putc(b, '\n');
    } else tc_buf_puts(b, "one\ntwo\n\n");
    return 0;
}

static int h_list(void *ctx, const char *dir, struct tc_buf *b) {
    size_t n = !strcmp(dir, ".") ? 0 : strlen(dir);
    const char *rest;
    int i, any = 0;

    (void)ctx;
    for(i = 0; i < nfiles; i++) {
        if(n && (strncmp(files[i].name, dir, n) || (dir[n - 1] != '/' && files[i].name[n] != '/'))) continue;
        rest = files[i].name + n;
        if(n && dir[n - 1] != '/') rest++;
        any = 1;
        if(strchr(rest, '/')) continue;         /* deeper down: its folder's name is not listed here (no test needs it) */
        tc_buf_put(b, rest, strlen(rest) + 1);
    }
    return any || !n ? 0 : -ENOENT;
}

static void h_print(void *ctx, const char *text, size_t n) {
    (void)ctx;
    text_put(&out, text, n);
}

static int h_setenv(void *ctx, const char *name, const char *value) {
    (void)ctx;
    text_printf(&envlog, "%s=%s\n", name, value ? value : "(gone)");
    return 0;
}

static int h_remove(void *ctx, const char *path) {
    (void)ctx;
    text_printf(&cmds, "(make removes %s)\n", path);
    fs_remove(path);
    return 0;
}

static const struct mk_host host = { NULL, h_load, h_mtime, h_now, h_wait, h_run, h_shell, h_list, h_print, h_setenv, h_remove, 0 };
/* the same world on a file system that finds a file whatever the case of its name (fs_folds), told to make or not */
static const struct mk_host folding_host = { NULL, h_load, h_mtime, h_now, h_wait, h_run, h_shell, h_list, h_print, h_setenv, h_remove, 1 };
static const struct mk_host *the_host = &host;
static long search_max;         /* not 0: the rule search's net for the runs that follow, to reach it */
static int rereads;             /* make() also reads MAKEFLAGS back after the makefile, as main does */
static long last_steps;         /* the rule search's steps in the last run */

static void h_say(void *ctx, int kind, const char *file, int line, const char *text) {
    static const char *const word[] = { "", "warning: ", "error: ", "error: " };

    (void)ctx;
    if(kind >= TC_ERROR) errors_said++;
    if(file) text_printf(&err, "%s:%d: %s%s\n", file, line, word[kind], text);
    else text_printf(&err, "make: %s%s\n", kind == TC_WARNING ? word[kind] : "", text);
}

static void reset_texts(void) {
    text_reset(&out); text_reset(&err); text_reset(&cmds); text_reset(&envlog);
}

/* One run of make on the world's "Makefile": the goals are words, defs "NAME=value" words for the
   command line. What it wrote is in out, err and cmds, each ended with a 0. make's memory is
   all back afterwards, or the run counts as failed. */
static int make(const struct mk_opts *opts, const char *goals, const char *defs) {
    static const struct mk_opts none;
    struct mk_cmdline cl;
    struct tc_diag d;
    struct mk *m;
    char *g = copy(goals ? goals : ""), *df = copy(defs ? defs : ""), *argv[32], *w, *eq;
    long before = tc_alloc_live;
    int n = 0, status = 2;

    reset_texts();
    errors_said = 0;
    memset(&d, 0, sizeof(d));
    d.say = h_say;
    d.max_errors = 1000000;
    m = mk_new(the_host, &d, opts ? opts : &none);
    if(m) {
        if(search_max) m->search_max = search_max;
        for(w = strtok(df, " "); w; w = strtok(NULL, " ")) {
            eq = strchr(w, '=');
            *eq = 0;
            mk_define(m, w, eq + 1, MK_O_CMDLINE, 1);
        }
        for(w = strtok(g, " "); w && n < 32; w = strtok(NULL, " ")) argv[n++] = w;
        if(rereads) mk_define(m, "MAKEFLAGS", "", MK_O_DEFAULT, 1);
        status = mk_read(m, "Makefile", 0);
        if(!status && rereads) {
            mk_cmdline_init(&cl);
            if(opts) cl.o = *opts;
            status = mk_flags_reread(m, &cl);
            mk_cmdline_free(&cl);
        }
        if(!status) status = mk_build(m, (const char *const *)argv, n);
        last_steps = m->search_total;
        mk_free(m);
    }
    if(tc_alloc_live != before) {
        failures++;
        printf("FAIL: %ld blocks of make's left after a run\n", tc_alloc_live - before);
    }
    if(status == 2 && !errors_said && !quiet) {
        failures++;
        printf("FAIL: status 2 and nothing said\n");
    }
    free(g);
    free(df);
    return status;
}

static void same(const char *what, int line, const char *got, const char *want) {
    checks++;
    if(!strcmp(got, want)) return;
    failures++;
    printf("FAIL line %d: %s:\n--- got\n%s--- wanted\n%s---\n", line, what, got, want);
}

#define CMDS(want) same("the commands", __LINE__, cmds.p, want)
#define OUT(want) same("standard output", __LINE__, out.p, want)
#define ERR(want) same("the messages", __LINE__, err.p, want)
#define SAYS(text) do { checks++; if(!strstr(err.p, text)) { failures++; printf("FAIL line %d: no \"%s\" in:\n%s", __LINE__, text, err.p); } } while(0)

/* --- times -------------------------------------------------------------------------------- */

static const char prog_mk[] =
    "prog: a.o b.o\n"
    "\ttouch prog\n"
    "%.o: %.c\n"
    "\ttouch $@\n";

static void test_time_rule(void) {
    struct mk_opts o;

    memset(&o, 0, sizeof(o));
    o.no_wait = 1;

    /* older, as old, newer: the first two are out of date (GNU's make would leave the second) */
    world();
    fs_put("Makefile", "out: in\n\ttouch out\n", 1);
    fs_put("in", "", 500);
    fs_put("out", "", 499);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("touch out\n");
    fs_put("out", "", 500);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("touch out\n");
    fs_put("out", "", 501);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("");
    OUT("make: 'out' is up to date.\n");

    /* $? is by the same rule */
    world();
    fs_put("Makefile", "out: a b c\n\tsay $?\n", 1);
    fs_put("a", "", 499);
    fs_put("b", "", 500);
    fs_put("c", "", 501);
    fs_put("out", "", 500);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say b c\n");

    /* without the wait, what is built inside one second is built again by the next make: said in the page */
    world();
    fs_put("Makefile", prog_mk, 1);
    fs_put("a.c", "", 500);
    fs_put("b.c", "", 500);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("touch a.o\ntouch b.o\ntouch prog\n");
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("touch prog\n");                       /* prog is as old as its objects */

    /* a missing target, a phony one, -B */
    world();
    fs_put("Makefile", ".PHONY: all\nall: out\n\tsay all\nout: in\n\ttouch out\n", 1);
    fs_put("in", "", 500);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("touch out\nsay all\n");
    now = 2000;
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say all\n");
    o.always = 1;
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("touch out\nsay all\n");
}

static void test_wait(void) {
    struct mk_opts o;

    memset(&o, 0, sizeof(o));

    /* The sources were written this second. make waits before the objects until the clock is two seconds on, and
       again before the program; the next make finds everything newer than what it was made from. */
    world();
    fs_put("Makefile", prog_mk, 1);
    fs_put("a.c", "", 1000);
    fs_put("b.c", "", 1000);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("touch a.o\ntouch b.o\ntouch prog\n");
    CHECK(waits == 4);
    CHECK(fs_find("a.o")->mtime == 1002 && fs_find("prog")->mtime == 1004);
    waits = 0;
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("");
    CHECK(!waits);

    /* old sources: nothing to wait for before the objects, one step before the program */
    world();
    fs_put("Makefile", prog_mk, 1);
    fs_put("a.c", "", 10);
    fs_put("b.c", "", 20);
    CHECK(make(&o, NULL, NULL) == 0);
    CHECK(waits == 2);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("");

    /* commands that take their time need no wait */
    world();
    tick = 3;
    fs_put("Makefile", prog_mk, 1);
    fs_put("a.c", "", 10);
    fs_put("b.c", "", 20);
    CHECK(make(&o, NULL, NULL) == 0);
    CHECK(waits == 0);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("");

    /* a clock that stands still: three tries, and the build goes on */
    world();
    stuck = 1;
    fs_put("Makefile", "out: in\n\ttouch out\n", 1);
    fs_put("in", "", 1000);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("touch out\n");
    CHECK(waits == 3);

    /* nothing waits under -n or -q, or for a phony target */
    world();
    fs_put("Makefile", ".PHONY: all\nall: in\n\tsay all\nout: in\n\ttouch out\n", 1);
    fs_put("in", "", 1000);
    o.dry_run = 1;
    CHECK(make(&o, "out", NULL) == 0);
    OUT("touch out\n");
    o.dry_run = 0;
    o.question = 1;
    CHECK(make(&o, "out", NULL) == 1);
    o.question = 0;
    CHECK(make(&o, "all", NULL) == 0);
    CHECK(waits == 0);

    /* a prerequisite ahead of the clock: said once, not waited for */
    world();
    fs_put("Makefile", "all: x y\nx: in\n\ttouch x\ny: in\n\ttouch y\n", 1);
    fs_put("in", "", 5000);
    fs_put("x", "", 10);
    fs_put("y", "", 10);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("touch x\ntouch y\n");
    ERR("make: warning: the time of 'in' is ahead of the clock: is the clock right?\n");
    CHECK(waits == 0);
}

/* --- what is built, and what is said ------------------------------------------------------ */

static void test_build(void) {
    struct mk_opts o;

    memset(&o, 0, sizeof(o));
    o.no_wait = 1;

    world();
    fs_put("Makefile",
           "all: a b\n"
           "a:\n\tfalse\n\tsay never\n"
           "b:\n\tsay b\n", 1);
    CHECK(make(&o, NULL, NULL) == 2);
    CMDS("false\n");
    ERR("make: *** [a] Error 1\n");
    o.keep_going = 1;
    CHECK(make(&o, NULL, NULL) == 2);
    CMDS("false\nsay b\n");
    ERR("make: *** [a] Error 1\nmake: Target 'all' not remade because of errors.\n");
    o.keep_going = 0;
    o.ignore_errors = 1;
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("false\nsay never\nsay b\n");
    ERR("make: [a] Error 1 (ignored)\n");
    o.ignore_errors = 0;

    /* a command that cannot be started; a status that is not 1 */
    fs_put("Makefile", "all:\n\t-exit 7\n\tnostart\n", 1);
    CHECK(make(&o, NULL, NULL) == 2);
    SAYS("make: [all] Error 7 (ignored)\n");
    SAYS("make: *** [all] the command could not be started: ");

    /* no rule, with and without the target that wants it */
    fs_put("Makefile", "all: gone\n", 1);
    CHECK(make(&o, NULL, NULL) == 2);
    ERR("make: *** No rule to make target 'gone', needed by 'all'.  Stop.\n");
    CHECK(make(&o, "other", NULL) == 2);
    ERR("make: *** No rule to make target 'other'.  Stop.\n");
    fs_put("Makefile", "", 1);
    CHECK(make(&o, NULL, NULL) == 2);
    ERR("make: *** No targets.  Stop.\n");
    fs_remove("Makefile");
    CHECK(make(&o, NULL, NULL) == 2);
    SAYS("make: *** Makefile: ");

    /* a circle */
    world();
    fs_put("Makefile", "a: b\n\tsay a\nb: c\n\tsay b\nc: a\n\tsay c\n", 1);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say c\nsay b\nsay a\n");
    ERR("make: Circular c <- a dependency dropped.\n");

    /* .DELETE_ON_ERROR takes only what the failed recipe wrote */
    world();
    fs_put("Makefile", ".DELETE_ON_ERROR:\nall: new old\nnew:\n\ttouch new\n\tfalse\nold: in\n\tfalse\n", 1);
    fs_put("in", "", 900);
    fs_put("old", "", 800);
    o.keep_going = 1;
    CHECK(make(&o, NULL, NULL) == 2);
    CMDS("touch new\nfalse\n(make removes new)\nfalse\n");
    CHECK(fs_find("old") && !fs_find("new"));
    o.keep_going = 0;

    /* the commands' environment: once, before the first command; export, unexport, the command line's */
    world();
    fs_put("Makefile", "export A = a $(B)\nB = b\nC = c\nunexport D\nall:\n\tsay 1\n\tsay 2\n", 1);
    CHECK(make(&o, NULL, "D=d E=e") == 0);
    same("the environment", __LINE__, envlog.p, "E=e\nA=a b\n");
    fs_put("Makefile", "X := $(shell echo hi)\nexport Y = $(X)\nall: ; say $(X)\n", 1);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say hi\n");
    same("the environment", __LINE__, envlog.p, "Y=hi\n");     /* set after the $(shell) ran, and there for the command */

    /* -p: the macros and rules, readable as a makefile */
    world();
    fs_put("Makefile", "A := 1\nall: x | y\n\tsay $(A)\n%.o: %.c\n\tcc $<\ndefine two\n1\n2\nendef\n.PHONY: all\n", 1);
    o.print_db = 1;
    o.dry_run = 1;
    CHECK(make(&o, "all", NULL) == 2);         /* x has no rule */
    CHECK(strstr(out.p, "\nA := 1\n") && strstr(out.p, "\nall: x | y\n# .PHONY\n\tsay $(A)\n"));
    CHECK(strstr(out.p, "\n%.o: %.c\n\tcc $<\n") && strstr(out.p, "\ndefine two\n1\n2\nendef\n"));
    CHECK(strstr(out.p, "\n%.o: %.c\n\t$(COMPILE.c) $(OUTPUT_OPTION) $<\n") == NULL);  /* the makefile's took its place */
    CHECK(strstr(out.p, "\n.SUFFIXES: .o .c .s .S\n") != NULL);
}

/* --- what this make refuses, and other mistakes, with their lines ------------------------- */

static void test_refused(void) {
    static const struct {
        const char *text, *says;
    } t[] = {
        { "a:: b\n", "Makefile:1: error: rules with :: are not in SurfOS's make" },
        { "\n\na: CFLAGS = -g\n", "Makefile:3: error: a macro for one target (target: NAME = value) is not in SurfOS's make" },
        { "a: X += 1\n", "Makefile:1: error: a macro for one target" },
        { "%.a %.b: %.c\n", "Makefile:1: error: several pattern targets in one rule are not in SurfOS's make" },
        { "vpath %.c src\n", "Makefile:1: error: vpath is not in SurfOS's make" },
        { ".ONESHELL:\n", "Makefile:1: error: .ONESHELL is not in SurfOS's make" },
        { ".SECONDEXPANSION:\n", "Makefile:1: error: .SECONDEXPANSION is not in SurfOS's make" },
        { "override define X\nendef\n", "Makefile:1: error: override define is not in SurfOS's make" },
        { "X := $(eval A = 1)\n", "Makefile:1: error: the function eval is not in SurfOS's make" },
        { "all:\n\tsay $(realpath .)\n", "Makefile:2: error: the function realpath is not in SurfOS's make" },
        { "A = 1\nnonsense\n", "Makefile:2: error: this is neither a rule nor a macro (a rule's command starts with a tab)" },
        { "two words = 1\n", "Makefile:1: error: this is neither a rule nor a macro: a macro's name is one word" },
        { " = 1\n", "Makefile:1: error: a macro with no name" },
        { ": b\n", "Makefile:1: error: a rule with no target" },
        { "; say\n", "Makefile:1: error: a command with no rule before it" },
        { "ifdef A\n", "Makefile:1: error: a conditional with no endif" },
        { "A = 1\nendif\n", "Makefile:2: error: an endif with no conditional before it" },
        { "else\n", "Makefile:1: error: an else with no conditional before it" },
        { "ifdef A\nelse\nelse\nendif\n", "Makefile:3: error: a second else for one conditional" },
        { "ifeq a b\nendif\n", "Makefile:1: error: ifeq and ifneq take (a,b), \"a\" \"b\" or 'a' 'b'" },
        { "define X\n1\n", "Makefile:1: error: a define with no endef" },
        { "endef\n", "Makefile:1: error: an endef with no define before it" },
        { "override\n", "Makefile:1: error: override wants a macro: NAME = value" },
        { "A = $(B\nall: ; say $(A)\n", "Makefile:2: error: a $( is not closed" },
        { "A = ${B\n$(info $(A))\n", "Makefile:2: error: a ${ is not closed" },
        { "A = $(A) x\n\n$(info $(A))\n", "Makefile:3: error: the macro A refers to itself" },
        { "A = $(B)\nB = $(A)\nall:\n\tsay $(A)\n", "Makefile:4: error: the macro A refers to itself" },
        { "X := $(subst a,b)\n", "Makefile:1: error: the function subst takes 3 arguments, and has 2" },
        { "X := $(word 0,a b)\n", "Makefile:1: error: the function word counts from 1" },
        { "X := $(word x,a b)\n", "Makefile:1: error: the function word wants a number, not 'x'" },
        { "$(error stop here)\n", "Makefile:1: error: stop here" },
        { "include gone.mk\n", "Makefile:1: error: gone.mk: " },
        { "a b: %.o: %.c\n", "Makefile:1: error: the target a does not match the pattern %.o" },
        { "a: b c: d\n", "Makefile:1: error: between a rule's two colons goes one pattern with a %" },
    };
    char name[MK_NAME_MAX + 40];
    size_t i;

    world();
    for(i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
        fs_put("Makefile", t[i].text, 1);
        CHECK(make(NULL, NULL, NULL) == 2);
        CMDS("");
        SAYS(t[i].says);
    }
    /* reading ends at the first mistake */
    fs_put("Makefile", "a:: b\nc:: d\n", 1);
    make(NULL, NULL, NULL);
    CHECK(errors_said == 1);
    /* a warning is no mistake: a second recipe, text after else */
    fs_put("Makefile", "a:\n\tsay 1\na:\n\tsay 2\n", 1);
    CHECK(make(NULL, NULL, NULL) == 0);
    CMDS("say 2\n");
    ERR("Makefile:4: warning: a second recipe for a takes the place of the one at Makefile:2\n");
    /* the mistake's file is the included one's */
    fs_put("Makefile", "A = 1\ninclude sub.mk\n", 1);
    fs_put("sub.mk", "\n\n\nx:: y\n", 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    ERR("sub.mk:4: error: rules with :: are not in SurfOS's make\n");
    /* a 0 byte in a makefile; a name that is too long */
    fs_put("Makefile", "\ninclude nul.mk\n", 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    ERR("Makefile:2: error: nul.mk: a makefile is text, and this has a 0 byte\n");
    memset(name, 'n', sizeof(name) - 1);
    name[sizeof(name) - 1] = 0;
    memcpy(name + sizeof(name) - 8, ": ; x\n", 7);
    fs_put("Makefile", name, 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("Makefile:1: error: a name is longer than 1024 bytes");
    name[MK_NAME_MAX + 10] = 0;
    strcat(name, " = 1\n");
    fs_put("Makefile", name, 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("Makefile:1: error: a macro's name is longer than 1024 bytes");
}

/* --- limits ------------------------------------------------------------------------------- */

static void test_limits(void) {
    struct tc_buf b;
    char name[32];
    int i, k;

    tc_buf_init(&b);
    world();

    /* a makefile that includes itself, and one that is not there but is optional */
    fs_put("Makefile", "-include gone.mk\ninclude Makefile\n", 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("Makefile:1: error: makefiles include makefiles more than 16 deep");

    /* a macro that doubles itself 40 times: the text may not pass a megabyte */
    b.len = 0;
    tc_buf_puts(&b, "X0 = xxxxxxxxxxxxxxxx\n");
    for(i = 1; i <= 40; i++) tc_buf_printf(&b, "X%d = $(X%d)$(X%d)\n", i, i - 1, i - 1);
    tc_buf_puts(&b, "all: ; say $(X40)\n");
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("Makefile:42: error: the text grows past 1048576 bytes");
    CMDS("");

    /* references 100 deep */
    b.len = 0;
    for(i = 1; i <= 100; i++) tc_buf_printf(&b, "Y%d = $(Y%d)\n", i, i - 1);
    tc_buf_puts(&b, "Z := $(Y100)\n");
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("Makefile:101: error: references are more than 64 deep");

    /* a call that calls itself for ever */
    fs_put("Makefile", "f = $(call f,$(1)x)\nZ := $(call f,a)\n", 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("Makefile:2: error: ");

    /* work that makes no text: loops inside loops */
    fs_put("Makefile",
           "L := 0 1 2 3 4 5 6 7 8 9\n"
           "L2 := $(foreach a,$(L),$(L))\n"
           "L4 := $(foreach a,$(L2),$(L2))\n"
           "Z := $(foreach a,$(L4),$(filter no%,$(L4)))\n", 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("Makefile:4: error: this line takes more than 5000000 steps to expand");

    /* conditionals 65 deep */
    b.len = 0;
    for(i = 0; i < 65; i++) tc_buf_puts(&b, "ifndef A\n");
    for(i = 0; i < 65; i++) tc_buf_puts(&b, "endif\n");
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("Makefile:65: error: conditionals are more than 64 deep");

    /* prerequisites 300 deep; 150 is fine */
    b.len = 0;
    for(i = 0; i < 300; i++) tc_buf_printf(&b, "t%d: t%d\n", i, i + 1);
    tc_buf_puts(&b, "t300: ; say bottom\n");
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("make: *** the prerequisites of 't201' are more than 200 deep.  Stop.");
    CHECK(make(NULL, "t150", NULL) == 0);
    CMDS("say bottom\n");

    /* a pattern rule that would make a name from a longer name, for ever: the search ends */
    fs_put("Makefile", "%: %.x\n\tsay $@\n%.x: %.x.x\n\tsay $@\nall: thing\n", 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("make: *** No rule to make target 'thing', needed by 'all'.  Stop.");

    /* a wildcard with more names than it may give; one under the limit comes sorted */
    world();
    for(i = 0; i < 5000; i++) {
        snprintf(name, sizeof(name), "f%04d.c", 4999 - i);
        fs_put(name, "", 1);
    }
    fs_put("Makefile", "X := $(wildcard *.c)\n", 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("Makefile:1: error: more than 4096 names match *.c");
    fs_put("Makefile", "$(info $(wordlist 1,3,$(wildcard f00*.c)) $(words $(wildcard f0*.c)) $(words $(wildcard f[0-2]??7.?)))\nall: ;\n", 1);
    CHECK(make(NULL, NULL, NULL) == 0);
    OUT("f0000.c f0001.c f0002.c 1000 300\nmake: 'all' is up to date.\n");

    /* a line and a value at the limit of a megabyte */
    world();
    b.len = 0;
    tc_buf_puts(&b, "A = ");
    for(i = 0; i < 70000; i++) tc_buf_puts(&b, "0123456789abcdef");
    tc_buf_puts(&b, "\nall: ;\n");
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("Makefile:1: error: a line is longer than 1048576 bytes");
    /* and a value that grows past it line by line: the message has the macro's name and no more */
    b.len = 0;
    for(i = 0; i < 70; i++) {
        tc_buf_puts(&b, "GROWS += ");
        for(k = 0; k < 1000; k++) tc_buf_puts(&b, "0123456789abcdef");
        tc_buf_puts(&b, "\n");
    }
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    ERR("Makefile:66: error: the value of GROWS is longer than 1048576 bytes\n");
    tc_buf_free(&b);
}

/* --- memory ------------------------------------------------------------------------------- */

/* Every allocation of a run refused in turn: each such run ends with status 2 and says why.
   Returns how many allocations the run makes. */
static long starve(const struct mk_opts *o, const char *goals) {
    long n, total;
    int status;

    quiet = 1;
    tc_alloc_fail_at = 1L << 30;                /* first only counted */
    make(o, goals, "V=1");
    total = (1L << 30) - tc_alloc_fail_at;
    for(n = 1; n <= total; n++) {
        tc_alloc_fail_at = n;
        status = make(o, goals, "V=1");
        checks++;
        if(status != 2 || !strstr(err.p, "out of memory")) {
            failures++;
            printf("FAIL: allocation %ld of %ld refused: status %d, and it said:\n%s", n, total, status, err.p);
            break;
        }
    }
    tc_alloc_fail_at = 0;
    quiet = 0;
    CHECK(total > 20);
    return total;
}

static const char big_mk[] =
    "include inc.mk\n"
    "-include gone.mk\n"
    "SRCS := $(wildcard src/*.c)\n"
    "OBJS = $(patsubst src/%.c,build/%.o,$(SRCS)) $(EXTRA:%=build/%.o)\n"
    "EXTRA += gen\n"
    "export MODE ?= debug\n"
    "ifeq ($(MODE),debug)\n"
    "CFLAGS += -g $(call flag,O0)\n"
    "else\n"
    "CFLAGS += $(call flag,O2)\n"
    "endif\n"
    "flag = -$(1)\n"
    "define banner\n"
    "say building $@\n"
    "say from $(words $^) files\n"
    "endef\n"
    ".PHONY: all clean\n"
    "all: build/app lib.y\n"
    "build/app: $(OBJS) | build\n"
    "\t@$(banner)\n"
    "\ttouch $@ $(sort $(foreach o,$^,$(notdir $(o))))\n"
    "build/%.o: src/%.c hdr.h\n"
    "\ttouch $@ $(CFLAGS) $(if $(V),loud,quiet) $* $(<F) $(@D)\n"
    "build/gen.o: gen.c\n"
    "\ttouch $@\n"
    "$(filter %.y,lib.y other.z): %.y: %.x\n"
    "\ttouch $@ $*\n"
    ".x.z:\n"
    "\ttouch $@\n"
    ".SUFFIXES: .x .z\n"
    "build:\n"
    "\ttouch build/.dir\n"
    "clean:\n"
    "\t-rm build/app\n";

static void test_memory(void) {
    struct mk_opts o;
    long n;

    memset(&o, 0, sizeof(o));
    world();
    tick = 2;
    fs_put("Makefile", big_mk, 1);
    fs_put("inc.mk", "CFLAGS = -Wall\n", 1);
    fs_put("src/a.c", "", 10);
    fs_put("src/b.c", "", 20);
    fs_put("hdr.h", "", 30);
    fs_put("gen.c", "", 40);
    fs_put("lib.x", "", 50);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("touch build/a.o -Wall -g -O0 quiet a a.c build\n"        /* with which the folder is there: its rule does not run */
         "touch build/b.o -Wall -g -O0 quiet b b.c build\n"
         "touch build/gen.o\n"
         "say building build/app\n"
         "say from 3 files\n"
         "touch build/app a.o b.o gen.o\n"
         "touch lib.y lib\n");
    same("the environment", __LINE__, envlog.p, "MODE=debug\n");
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("");
    OUT("make: Nothing to be done for 'all'.\n");

    /* the same build with every allocation refused in turn, then with nothing to build, -n, -p and a failure */
    fs_remove("build/a.o"); fs_remove("build/b.o"); fs_remove("build/gen.o");
    fs_remove("build/app"); fs_remove("lib.y");
    o.dry_run = 1;
    n = starve(&o, NULL);
    printf("test_make: a build of 7 commands is %ld allocations, each refused in turn\n", n);
    o.print_db = 1;
    starve(&o, "all clean");
    o.print_db = o.dry_run = 0;
    o.keep_going = 1;
    fs_put("Makefile", "all: a b\na: gone\nb: ; false\n$(error with $(words a b) words)\n", 1);
    starve(&o, NULL);
    fs_put("Makefile", "X := $(sort $(wildcard src/*.c) z a)\nall: ; touch $(X) $(shell echo s)\n\tfalse\n.DELETE_ON_ERROR:\n", 1);
    starve(&o, NULL);
}

/* --- the review of 11/22/26 --------------------------------------------------------------- */

/* What the independent review of the track found, each held here (docs/superpowers/plans/2026-11-22-c-toolchain-make.md,
   "The fix round"). The ones only the program shows (a relative $(MAKE), $(SHELL), MAKEFLAGS from a makefile, GNUmakefile)
   are tests/test_make.py's. */
static void test_review(void) {
    static const struct mk_opts none;
    struct mk_cmdline c;
    struct tc_diag d;
    struct tc_buf b;
    struct mk_opts o;
    struct mk *m;
    char name[1100];
    int i;

    memset(&o, 0, sizeof(o));
    memset(&d, 0, sizeof(d));
    d.say = h_say;
    o.no_wait = 1;
    o.keep_going = 1;
    tc_buf_init(&b);

    /* 1: .PRECIOUS is obeyed for the targets it names, as in GNU's (where a pattern is about chain files and no
       names say nothing: tests/host/make/precious-forms.mkt asks GNU): the others still go */
    world();
    fs_put("Makefile", ".DELETE_ON_ERROR:\n.PRECIOUS: kept also\nall: kept also gone\nkept also gone:\n\ttouch $@\n\tfalse\n", 1);
    CHECK(make(&o, NULL, NULL) == 2);
    CMDS("touch kept\nfalse\ntouch also\nfalse\ntouch gone\nfalse\n(make removes gone)\n");
    CHECK(fs_find("kept") && fs_find("also") && !fs_find("gone"));

    /* 2: MAKEFLAGS of another make: an option's argument is no letters of this make's */
    reset_texts();
    mk_cmdline_init(&c);
    CHECK(mk_flags_parse(&c, " -Oline", &d) == 0 && !c.o.dry_run && !c.o.ignore_errors && !c.o.env_overrides);
    CHECK(mk_flags_parse(&c, " -Iinclude -I sink -o skipped -W never", &d) == 0);
    CHECK(!c.o.dry_run && !c.o.silent && !c.o.keep_going && !c.o.ignore_errors && !c.o.print_db && !c.o.env_overrides && !c.o.no_builtin);
    CHECK(mk_flags_parse(&c, "k -j8 -Otarget --jobserver-auth=3,4 -l2.5 -l", &d) == 0 && c.o.keep_going && c.jobs_said && !c.o.dry_run);
    CHECK(mk_flags_parse(&c, " -sOrecurse -C nowhere -B -- V=1", &d) == 0 && c.o.silent && c.o.always && c.defs.n == 1 && !c.files.n && !c.dirs.n);
    CHECK(mk_flags_parse(&c, " -nt", &d) == 2);        /* a touch that is asked for is still refused */
    mk_cmdline_free(&c);
    reset_texts();

    /* 3: a 0 byte in a command's output is dropped, and a name is found by its length, never past its 0 */
    world();
    fs_put("Makefile", "CC = cc\nN := $(shell nul)\nM != nul\n$(info [$(N)] [$(M)] [$(origin $(N))] [$(words $(N))])\nall: ;\n", 1);
    CHECK(make(NULL, NULL, NULL) == 0);
    OUT("[CCclw] [CCclw] [undefined] [1]\nmake: 'all' is up to date.\n");
    m = mk_new(&host, &d, &none);
    CHECK(m != NULL);
    if(m) {
        CHECK(mk_macro_find(m, "CC", 2) != NULL && !mk_macro_find(m, "CC\0clw", 6) && !mk_macro_find(m, "C", 1));
        CHECK(mk_file_get(m, "out", 3, 1) != NULL && !mk_file_get(m, "out\0x", 5, 0) && mk_file_get(m, "out", 3, 0) != NULL);
        mk_free(m);
    }

    /* 4: undefine with a blank before the name, whatever order a compiler takes a call's arguments in */
    fs_put("Makefile", "E :=\nX := 1\nundefine $(E) X\n$(info [$(X)] $(origin X))\nall: ;\n", 1);
    CHECK(make(NULL, NULL, NULL) == 0);
    OUT("[] undefined\nmake: 'all' is up to date.\n");

    /* 6: -include passes over a file that is not there, and nothing else */
    fs_put("Makefile", "-include gone.mk\n-include nul.mk\n", 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    ERR("Makefile:2: error: nul.mk: a makefile is text, and this has a 0 byte\n");
    fs_put("Makefile", "-include gone.mk\nsinclude folder.mk\n", 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("Makefile:2: error: folder.mk: ");
    fs_put("Makefile", "-include broken.mk\n", 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    SAYS("Makefile:1: error: broken.mk: ");

    /* 7: a # in the command after a rule's ; is the shell's; before the ; it is a comment still */
    fs_put("Makefile", "all: a b ; say \"#hi\" there # and this\na: # no ; here\nb: ; say $(X) \\#b\nX = x# gone\n", 1);
    CHECK(make(NULL, NULL, NULL) == 0);
    CMDS("say x \\#b\nsay \"#hi\" there # and this\n");

    /* 9: MAKEFLAGS as the makefiles left it: -k from a makefile is this make's -k */
    world();
    fs_put("Makefile", "MAKEFLAGS += -k\nall: a b\na:\n\tfalse\nb:\n\tsay b\n", 1);
    mk_cmdline_init(&c);
    reset_texts();
    m = mk_new(&host, &d, &c.o);
    CHECK(m && !mk_define(m, "MAKEFLAGS", "", MK_O_DEFAULT, 1) && !mk_read(m, "Makefile", 0));
    if(m) {
        CHECK(mk_flags_reread(m, &c) == 0 && c.o.keep_going);
        CHECK(mk_build(m, NULL, 0) == 2);
        CMDS("false\nsay b\n");
        mk_free(m);
    }
    mk_cmdline_free(&c);

    /* the lows. call with more arguments than it can number; or and and likewise */
    world();
    b.len = 0;
    tc_buf_puts(&b, "f = $(31)\nX := $(call f");
    for(i = 1; i <= 31; i++) tc_buf_printf(&b, ",a%d", i);
    tc_buf_puts(&b, ")\nY := $(call f");
    for(i = 1; i <= 32; i++) tc_buf_printf(&b, ",a%d", i);
    tc_buf_puts(&b, ")\n");
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    ERR("Makefile:3: error: the function call has more than 31 arguments\n");
    /* a command of $(shell) that cannot be started is said, and make goes on */
    fs_put("Makefile", "X := $(shell nostart)\nall: ; say [$(X)]\n", 1);
    CHECK(make(NULL, NULL, NULL) == 0);
    CMDS("say []\n");
    SAYS("Makefile:1: warning: the command of $(shell) or != could not be started: ");
    /* pattern and plain targets in one rule */
    fs_put("Makefile", "a %.o: x\n\tsay $@\n", 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    ERR("Makefile:1: error: a rule's targets are patterns (with a %) or plain names, not both\n");
    /* a define keeps the empty lines it begins with */
    fs_put("Makefile", "define X\n\n\na\n\nendef\n$(info [$(X)])\nall: ;\n", 1);
    CHECK(make(NULL, NULL, NULL) == 0);
    OUT("[\n\na\n]\nmake: 'all' is up to date.\n");
    /* \\ before a # are halved: \\# is a \\ and a comment, \\\\\\# a \\ and a # */
    fs_put("Makefile", "A = a\\\\#b\nB = a\\\\\\#b\nC = a\\#b\n$(info [$(A)] [$(B)] [$(C)])\nall: ;\n", 1);
    CHECK(make(NULL, NULL, NULL) == 0);
    OUT("[a\\] [a\\#b] [a#b]\nmake: 'all' is up to date.\n");
    /* the automatic macros are automatic wherever they are asked about; call of a built-in function */
    fs_put("Makefile", "$(info $(origin @) $(origin <D) $(origin nope) [$(call subst,a,b,banana)] [$(call words,x y)])\n"
                       "all: ; say $(origin @) $(origin ^) $(origin CC)\n", 1);
    CHECK(make(NULL, NULL, NULL) == 0);
    OUT("undefined automatic undefined [bbnbnb] [2]\nsay automatic automatic default\n");
    /* $() in a command: no name, nothing read, nothing written */
    fs_put("Makefile", "all: ; say [$()] [${}]\n", 1);
    CHECK(make(NULL, NULL, NULL) == 0);
    CMDS("say [] []\n");
    /* a prerequisite ahead of the clock is said when the target is missing too, and after another decided */
    world();
    fs_put("Makefile", "out: old ahead\n\ttouch out\n", 1);
    fs_put("old", "", 10);
    fs_put("ahead", "", 9000);
    CHECK(make(&o, NULL, NULL) == 0);
    ERR("make: warning: the time of 'ahead' is ahead of the clock: is the clock right?\n");
    fs_put("out", "", 5);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("touch out\n");
    ERR("make: warning: the time of 'ahead' is ahead of the clock: is the clock right?\n");
    /* a name at the limit of 1024 bytes: the rules that would add a suffix to it do not apply, and that is all */
    world();
    memset(name, 'n', 1022);
    name[1022] = 0;
    b.len = 0;
    tc_buf_printf(&b, "all: %s\n\tsay made\n%s:\n\tsay long\n", name, name);
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say long\nsay made\n");
    ERR("");
    b.len = 0;
    tc_buf_printf(&b, "all: %s\n\tsay made\n", name);
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    fs_put(name, "", 10);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say made\n");

    /* work that makes no text is counted: a megabyte of a's searched for a's and a b */
    world();
    b.len = 0;
    tc_buf_puts(&b, "A := aaaaaaaa\n");
    for(i = 0; i < 15; i++) tc_buf_puts(&b, "A := $(A)$(A)\n");
    tc_buf_puts(&b, "B := $(A)$(A)\nX := $(subst $(A)b,x,$(B))\n");
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    ERR("Makefile:18: error: this line takes more than 5000000 steps to expand\n");
    b.len = 0;
    tc_buf_puts(&b, "A := aaaaaaaa\n");
    for(i = 0; i < 15; i++) tc_buf_puts(&b, "A := $(A)$(A)\n");
    tc_buf_puts(&b, "B := $(A)$(A)\nX := $(findstring $(A)b,$(B))\n");
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    CHECK(make(NULL, NULL, NULL) == 2);
    ERR("Makefile:18: error: this line takes more than 5000000 steps to expand\n");
    /* an honest megabyte goes through */
    fs_put("Makefile", "A := aaaaaaab\nA := $(A)$(A)$(A)$(A)$(A)$(A)$(A)$(A)\nA := $(A)$(A)$(A)$(A)$(A)$(A)$(A)$(A)\n"
                       "A := $(A)$(A)$(A)$(A)$(A)$(A)$(A)$(A)\nA := $(A)$(A)$(A)$(A)$(A)$(A)$(A)$(A)\n"
                       "$(info $(words $(subst ab,a b,$(A))) [$(findstring aab,$(A))] [$(findstring bb,$(A))])\nall: ;\n", 1);
    CHECK(make(NULL, NULL, NULL) == 0);
    OUT("4097 [aab] []\nmake: 'all' is up to date.\n");
    tc_buf_free(&b);
}

/* --- the second review -------------------------------------------------------------------- */

/* pairs of pattern rules: %.o from %.s<i>, %.s<i> from %.t<i>, each with a command */
static void pairs(struct tc_buf *b, int n) {
    int i;

    b->len = 0;
    tc_buf_puts(b, "all: a.o\n");
    for(i = 0; i < n; i++) tc_buf_printf(b, "%%.o: %%.s%d\n\tsay from s%d\n%%.s%d: %%.t%d\n\tsay gen s%d\n", i, i, i, i, i);
    tc_buf_terminate(b);
}

/* What the review of the fix round found (the account's "The second fix round"). */
static void test_review2(void) {
    struct mk_cmdline c;
    struct tc_diag d;
    struct tc_buf b;
    struct mk_opts o;
    struct mk *m;
    char name[400];
    long steps = 0;

    memset(&o, 0, sizeof(o));
    memset(&d, 0, sizeof(d));
    d.say = h_say;
    o.no_wait = 1;
    tc_buf_init(&b);

    /* N1: twenty ways to a.o, each a chain of two rules, and only the last one's source is there. The built-in
       rules stand beside them. The target is made, whether it is missing or stale, and nothing is said. */
    world();
    pairs(&b, 20);
    fs_put("Makefile", b.p, 1);
    fs_put("a.t19", "", 500);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say gen s19\nsay from s19\n");
    ERR("");
    fs_put("a.o", "", 100);                     /* there, and older than what its chain starts from */
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say gen s19\nsay from s19\n");
    ERR("");
    OUT("say gen s19\nsay from s19\n");
    /* the work is names times rules: 45 rules, and the names of three searches (all, a.o, a.s19), 11,695 looks in
       the whole run. The search that began again at every level took more than 100,000 for a.o alone (and gave up);
       this one must stay far under that. */
    reset_texts();
    m = mk_new(&host, &d, &o);
    CHECK(m && !mk_read(m, "Makefile", 0) && mk_build(m, NULL, 0) == 0);
    if(m) steps = m->search_total;
    mk_free(m);
    CHECK(steps > 0 && steps < 30000);
    /* six rules for any name, and a target that none of them makes: no rule, and nothing else to say */
    world();
    fs_put("Makefile", "all: prog\n%: %.x0\n\tsay 0\n%: %.x1\n\tsay 1\n%: %.x2\n\tsay 2\n%: %.x3\n\tsay 3\n%: %.x4\n\tsay 4\n"
                       "%: %.x5\n\tsay 5\n", 1);
    CHECK(make(&o, NULL, NULL) == 2);
    ERR("make: *** No rule to make target 'prog', needed by 'all'.  Stop.\n");
    fs_put("prog.x5", "", 10);
    fs_put("README", "", 10);
    fs_put("Makefile", "all: prog README\n%: %.x0\n\tsay 0\n%: %.x1\n\tsay 1\n%: %.x2\n\tsay 2\n%: %.x3\n\tsay 3\n%: %.x4\n\tsay 4\n"
                       "%: %.x5\n\tsay 5 $<\n", 1);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say 5 prog.x5\n");
    ERR("");
    /* a rule for any name makes no file in the middle of a chain, as in GNU's */
    world();
    fs_put("Makefile", "all: x.b\n%.b: %.a\n\tsay b\n%: %.in\n\tsay any\n", 1);
    fs_put("x.a.in", "", 10);
    CHECK(make(&o, NULL, NULL) == 2);
    ERR("make: *** No rule to make target 'x.b', needed by 'all'.  Stop.\n");
    /* (the limits of that round are gone in the third: test_review3() has the nets that took their place) */

    /* N2: .PRECIOUS with a pattern keeps what a rule with that target pattern made, a suffix rule's too */
    world();
    o.keep_going = 1;
    fs_put("Makefile", ".DELETE_ON_ERROR:\n.PRECIOUS: %.o\nall: a.o b.x c.o\n%.o: %.c\n\ttouch $@\n\tfalse\n"
                       "%.x: %.c\n\ttouch $@\n\tfalse\nc.o: c.c\n\ttouch $@\n\tfalse\n", 1);
    fs_put("a.c", "", 10); fs_put("b.c", "", 10); fs_put("c.c", "", 10);
    CHECK(make(&o, NULL, NULL) == 2);
    CMDS("touch a.o\nfalse\ntouch b.x\nfalse\n(make removes b.x)\ntouch c.o\nfalse\n(make removes c.o)\n");
    CHECK(fs_find("a.o") && !fs_find("b.x") && !fs_find("c.o"));
    world();
    fs_put("Makefile", ".c.o:\n\ttouch $@\n\tfalse\n.DELETE_ON_ERROR:\n.PRECIOUS: %.o\nall: a.o\n", 1);
    fs_put("a.c", "", 10);
    CHECK(make(&o, NULL, NULL) == 2);
    CMDS("touch a.o\nfalse\n");
    CHECK(fs_find("a.o") != NULL);
    o.keep_going = 0;

    /* N3: what a makefile adds to MAKEFLAGS when the command line had a macro lands after the --: it is an option
       all the same, a word with - in front is never a macro, and the makes below get a value in order */
    world();
    fs_put("Makefile", "MAKEFLAGS += -k --no-print-directory --x=y\nall: a b\na:\n\tfalse\nb:\n\tsay b\n", 1);
    mk_cmdline_init(&c);
    c.o.no_wait = 1;
    reset_texts();
    m = mk_new(&host, &d, &c.o);
    CHECK(m && !mk_define(m, "MAKEFLAGS", " --no-wait -- V=1", MK_O_DEFAULT, 1) && !mk_read(m, "Makefile", 0));
    if(m) {
        CHECK(mk_flags_reread(m, &c) == 0 && c.o.keep_going && c.print_dir == -1);
        CHECK(!strcmp(mk_macro_find(m, "MAKEFLAGS", 9)->value, "k --no-wait --no-print-directory -- V=1"));
        CHECK(mk_build(m, NULL, 0) == 2);
        CMDS("false\nsay b\n");
        same("the environment", __LINE__, envlog.p, "MAKEFLAGS=k --no-wait --no-print-directory -- V=1\n");
        mk_free(m);
    }
    mk_cmdline_free(&c);

    /* N5: -r from a makefile is -r from the command line: only the suffixes the makefiles name are left */
    world();
    fs_put("a.c", "", 10);
    fs_put("Makefile", "MAKEFLAGS += -r\n.c.o:\n\tsay own\nall: a.o\n", 1);
    mk_cmdline_init(&c);
    reset_texts();
    m = mk_new(&host, &d, &c.o);
    CHECK(m && !mk_define(m, "MAKEFLAGS", "", MK_O_DEFAULT, 1) && !mk_read(m, "Makefile", 0) && !mk_flags_reread(m, &c));
    if(m) {
        CHECK(mk_build(m, NULL, 0) == 2);
        ERR("make: *** No rule to make target 'a.o', needed by 'all'.  Stop.\n");
        mk_free(m);
    }
    mk_cmdline_free(&c);
    o.no_builtin = 1;
    fs_put("Makefile", ".c.o:\n\tsay own\nall: a.o\n", 1);
    CHECK(make(&o, NULL, NULL) == 2);
    ERR("make: *** No rule to make target 'a.o', needed by 'all'.  Stop.\n");
    fs_put("Makefile", ".SUFFIXES: .c .o\n.c.o:\n\tsay own\nall: a.o\n", 1);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say own\n");
    o.no_builtin = 0;

    /* N6: MAKEFLAGS written by hand */
    reset_texts();
    mk_cmdline_init(&c);
    CHECK(mk_flags_parse(&c, "-L -n", &d) == 0 && c.o.dry_run);        /* -L takes no argument */
    mk_cmdline_free(&c);
    mk_cmdline_init(&c);
    CHECK(mk_flags_parse(&c, "Oline", &d) == 0 && !c.o.dry_run && !c.o.ignore_errors && !c.o.env_overrides);
    CHECK(mk_flags_parse(&c, "k/d", &d) == 0 && !c.o.keep_going);       /* no word of flags: none taken */
    CHECK(mk_flags_parse(&c, "ks", &d) == 0 && c.o.keep_going && c.o.silent);
    CHECK(mk_flags_parse(&c, "--touch", &d) == 2 && mk_flags_parse(&c, "nt", &d) == 2);
    CHECK(mk_flags_parse(&c, "n -- V=1 -s --frob=1 W=2", &d) == 0 && c.o.silent && c.defs.n == 2);
    mk_cmdline_free(&c);
    reset_texts();

    /* the small ones: a 0 byte after the last line end; call of a built-in with too few arguments; $(origin @) in a
       recipe when a makefile set @; -include of a name too long to be a file's */
    world();
    memset(name, 'n', 300);
    name[300] = 0;
    b.len = 0;
    tc_buf_printf(&b, "X := $(shell nulend)\n@ = x\n-include %s\n$(info [$(X)] [$(call firstword)] [$(call dir)])\n"
                      "all: ; say $(origin @) $@\n", name);
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    CHECK(make(&o, NULL, NULL) == 0);
    OUT("[x] [] []\nsay automatic all\n");
    ERR("");
    tc_buf_free(&b);
}

/* --- the third review: the rule search ---------------------------------------------------- */

static int parse(struct mk_cmdline *c, const char *line);

/* A file in the middle of a chain of implicit rules that is not there is not made for its own sake (mkbuild.c).
   The corpus asks GNU make about the shapes; here is what only this make has: the missing file counts as being as
   old as the newest file below it, and SurfOS's rule for times goes through it (not newer is out of date). */
static void test_chain(void) {
    static const char rules[] = "all: x.c\n%.c: %.b\n\tsay c\n\ttouch $@\n%.b: %.a\n\tsay b\n\ttouch $@\n";
    struct mk_opts o;

    memset(&o, 0, sizeof(o));
    o.no_wait = 1;
    o.no_builtin = 1;
    world();
    tick = 1;
    now = 100;
    fs_put("Makefile", rules, 1);
    fs_put("x.a", "", 10);
    fs_put("x.c", "", 20);                      /* newer than x.a: nothing to do, and x.b is not made */
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("");
    OUT("make: Nothing to be done for 'all'.\n");
    CHECK(!fs_find("x.b"));
    o.question = 1;
    CHECK(make(&o, NULL, NULL) == 0);
    o.question = 0;
    o.always = 1;                               /* -B: everything, the middle file too */
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say b\ntouch x.b\nsay c\ntouch x.c\n");
    o.always = 0;
    fs_remove("x.b");
    fs_put("x.c", "", 10);                      /* as old as x.a: out of date, through the file that is not there */
    o.question = 1;
    CHECK(make(&o, NULL, NULL) == 1);
    CMDS("");
    o.question = 0;
    o.dry_run = 1;
    CHECK(make(&o, NULL, NULL) == 0);
    OUT("say b\ntouch x.b\nsay c\ntouch x.c\n");
    CHECK(!fs_find("x.b"));
    o.dry_run = 0;
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say b\ntouch x.b\nsay c\ntouch x.c\n");
    ERR("");
    fs_remove("x.b");                           /* and now there is nothing to do again: x.c is newer than x.a */
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("");
    /* two middle files, the upper one there and older than the source: the lower is made for it, then the rest */
    world();
    now = 100;
    fs_put("Makefile", "all: x.d\n%.d: %.c\n\tsay d\n\ttouch $@\n%.c: %.b\n\tsay c\n\ttouch $@\n%.b: %.a\n\tsay b\n\ttouch $@\n", 1);
    fs_put("x.c", "", 10);
    fs_put("x.a", "", 20);
    fs_put("x.d", "", 30);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say b\ntouch x.b\nsay c\ntouch x.c\nsay d\ntouch x.d\n");
    /* the commands of a file that waited fail: what needed it is not made, with -k and without */
    world();
    now = 100;
    fs_put("Makefile", "all: x.c other\n%.c: %.b\n\tsay c\n%.b: %.a\n\tfalse\nother:\n\tsay other\n", 1);
    fs_put("x.a", "", 10);
    CHECK(make(&o, NULL, NULL) == 2);
    CMDS("false\n");
    ERR("make: *** [x.b] Error 1\n");
    o.keep_going = 1;
    CHECK(make(&o, NULL, NULL) == 2);
    CMDS("false\nsay other\n");
    SAYS("make: *** [x.b] Error 1");
    o.keep_going = 0;
    /* .SECONDARY with no names: a target with commands of its own waits too; a goal never does */
    world();
    now = 100;
    fs_put("Makefile", ".SECONDARY:\nall: a\na: b\n\tsay a\n\ttouch $@\nb: src\n\tsay b\n\ttouch $@\n", 1);
    fs_put("src", "", 10);
    fs_put("a", "", 20);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("");
    CHECK(make(&o, "b", NULL) == 0);
    CMDS("say b\ntouch b\n");
    CHECK(make(&o, NULL, NULL) == 0);           /* b is there now, and newer than a */
    CMDS("say a\ntouch a\n");
    ERR("");
}

/* The fourth review: what GNU make cannot be asked, or is asked by the corpus and kept here for hosts without one. */
static void test_review4(void) {
    struct mk_cmdline c;
    struct tc_diag d;
    struct tc_buf b;
    struct mk_opts o;
    int i;

    memset(&o, 0, sizeof(o));
    memset(&d, 0, sizeof(d));
    d.say = h_say;
    o.no_wait = 1;
    o.no_builtin = 1;
    /* S5: what is not done is said. VPATH is a macro like any other, and gets a warning with its line; grouped
       targets are refused like ::, not read as a target called & */
    world();
    fs_put("Makefile", "VPATH = src:lib\nall:\n\tsay ok\n", 1);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say ok\n");
    ERR("Makefile:1: warning: VPATH is not supported: files are looked for where they are named\n");
    fs_put("Makefile", "all: a\na b &: c\n\tsay x\n", 1);
    CHECK(make(&o, NULL, NULL) == 2);
    CMDS("");
    ERR("Makefile:2: error: rules with &: are not in SurfOS's make\n");
    /* MAKEFLAGS as a GNU make above writes a macro whose name begins with -: bare, after its --. A dry run it is not;
       an option a makefile added after the -- (MAKEFLAGS += -k) still is one */
    reset_texts();
    mk_cmdline_init(&c);
    CHECK(mk_flags_parse(&c, " -- -n=1", &d) == 0 && !c.o.dry_run && c.defs.n == 1);
    mk_cmdline_free(&c);
    mk_cmdline_init(&c);
    CHECK(mk_flags_parse(&c, "k -- V=1 -n", &d) == 0 && c.o.dry_run && c.o.keep_going && c.defs.n == 1);
    mk_cmdline_free(&c);
    /* -q: a target out of date ends its goal, not the run: the next goal's mistake is still said, with status 2;
       under -k everything is looked at */
    world();
    fs_put("Makefile", "all: t1 t2\nt1:\n\tsay t1\nt2: nosrc\n\tsay t2\n", 1);
    o.question = 1;
    CHECK(make(&o, "t1", NULL) == 1);
    ERR("");
    CHECK(make(&o, "t1 nothere", NULL) == 2);
    ERR("make: *** No rule to make target 'nothere'.  Stop.\n");
    CHECK(make(&o, NULL, NULL) == 1);
    ERR("");
    o.keep_going = 1;
    CHECK(make(&o, NULL, NULL) == 2);
    SAYS("No rule to make target 'nosrc', needed by 't2'.");
    CMDS("");
    o.question = o.keep_going = 0;
    /* S1: under -n a target without commands is not "made": prog stays as up to date as the run finds it */
    world();
    fs_put("Makefile", "prog: x.h\n\tsay prog\nx.h: y.h\n", 1);
    fs_put("x.h", "", 10);
    fs_put("prog", "", 20);
    fs_put("y.h", "", 30);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("");
    o.dry_run = 1;
    CHECK(make(&o, NULL, NULL) == 0);
    OUT("make: 'prog' is up to date.\n");
    o.dry_run = 0;
    /* $|: a name that is a prerequisite of the other kind too is not in it */
    world();
    fs_put("Makefile", "t: x.a | x.a y.a\n\tsay [$|] [$^]\nx.a y.a: ;\n", 1);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say [y.a] [x.a]\n");
    /* the table of names grows: 6,000 targets (it begins with 1,024 buckets and grows at four names to a bucket) */
    world();
    tc_buf_init(&b);
    tc_buf_puts(&b, "all:");
    for(i = 0; i < 6000; i++) tc_buf_printf(&b, " t%d", i);
    tc_buf_puts(&b, "\n%:\n\tsay $@\n");
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    tc_buf_free(&b);
    CHECK(make(&o, NULL, NULL) == 0);
    CHECK(strstr(cmds.p, "say t0\nsay t1\n") == cmds.p && strstr(cmds.p, "\nsay t5999\nsay all\n"));
    ERR("");
}

static void test_review3(void) {
    struct mk_cmdline c;
    struct tc_diag d;
    struct tc_buf b;
    struct mk_opts o;
    long steps;
    int i, k, mode;

    memset(&o, 0, sizeof(o));
    memset(&d, 0, sizeof(d));
    d.say = h_say;
    o.no_wait = 1;
    tc_buf_init(&b);

    /* 2: the rule found for a file in the middle of a chain is the one it is built by. Found from the top again,
       px.d and x.d would take "%.d: %.f", whose x.f is made from x.d: a circle. */
    world();
    tick = 1;
    o.no_builtin = 1;
    fs_put("Makefile", "all: px.b\n%.d: %.f\n\tsay d-f $@\n\ttouch $@\n%.f: %.d\n\tsay f-d $@\n\ttouch $@\n"
                       "%.d: %.e %.d.f\n\tsay d-e $@\n\ttouch $@\np%.e:\n\tsay e $@\n\ttouch $@\n"
                       "p%.f: %\n\tsay pf $@ $<\n\ttouch $@\n%.b: %.f\n\tsay b $@\n\ttouch $@\n", 1);
    fs_put("x.f", "", 10);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say e px.e\ntouch px.e\nsay d-f x.d\ntouch x.d\nsay pf px.d.f x.d\ntouch px.d.f\nsay d-e px.d\ntouch px.d\n"
         "say f-d px.f\ntouch px.f\nsay b px.b\ntouch px.b\n");
    ERR("make: Circular x.f <- x.d dependency dropped.\n");      /* x.f is there and has a rule from x.d: GNU says this too */
    world();
    tick = 1;
    o.no_builtin = 0;
    fs_put("Makefile", "all: x.b\n%.d: %.f\n\tsay d-f\n\ttouch $@\n%.f: %.d\n\tsay f-d\n\ttouch $@\n%.d: %.e\n\tsay d-e\n\ttouch $@\n"
                       "%.e: %.src\n\tsay e\n\ttouch $@\n%.b: %.f\n\tsay b\n\ttouch $@\n", 1);
    fs_put("x.src", "", 10);
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say e\ntouch x.e\nsay d-e\ntouch x.d\nsay f-d\ntouch x.f\nsay b\ntouch x.b\n");
    ERR("");

    /* What GNU make does and its manual does not say (mkrule.c; GNU make 3.81 and 4.3 gave each of these outputs).
       A rule that fails leaves behind what was found below its prerequisites: x.e's "%.e: %.a common" finds x.a
       (from x.d, from x.src) and fails on "common"; x.a is forgotten, x.d stays a name that ought to exist, with
       its rule. So x.g takes "%.g: %.d" and x.f does not take "%.f: %.a"; asked for before x.e, both take x.src. */
    world();
    tick = 1;
    o.no_builtin = 1;
    o.dry_run = 1;
    fs_put("Makefile", "%.e: %.a common\n\tsay $@ from $^\n%.a: %.d\n\tsay $@ from $^\n%.d: %.src\n\tsay $@ from $^\n"
                       "%.e: %.k\n\tsay $@ from $^\n%.k: %.src\n\tsay $@ from $^\n%.f: %.a\n\tsay $@ from $^\n"
                       "%.f: %.src\n\tsay $@ from $^\n%.g: %.d\n\tsay $@ from $^\n%.g: %.src\n\tsay $@ from $^\n", 1);
    fs_put("x.src", "", 10);
    CHECK(make(&o, "x.e x.f x.g", NULL) == 0);
    OUT("say x.k from x.src\nsay x.e from x.k\nsay x.f from x.src\nsay x.d from x.src\nsay x.g from x.d\n");
    CHECK(make(&o, "x.f x.g x.e", NULL) == 0);
    OUT("say x.f from x.src\nsay x.g from x.src\nsay x.k from x.src\nsay x.e from x.k\n");
    ERR("");
    /* A name that could not be made once cannot be made again: x.a fails as x.c's prerequisite while its only
       rule, "%.a: %.c", is in use; then x.c is found another way and x.a with it; then x.b needs x.a as its own
       missing prerequisite, and x.a is not searched for again. GNU make says "No rule" for x.e; the manual's
       algorithm would build it. y.e is built: its y.b has a rule of its own. */
    world();
    tick = 1;
    fs_put("Makefile", "all: y.e x.e\n%.d: %.a %.d\n\tsay r0 $@ from $^\n%.d: %.e\n\tsay r1 $@ from $^\n%.e: %.a %.b\n\tsay r2 $@ from $^\n"
                       "%.c: %.a %.d\n\tsay r3 $@ from $^\n%.c: %.d\n\tsay r4 $@ from $^\n%.a: %.c\n\tsay r5 $@ from $^\n"
                       "%.b: %.c %.a\n\tsay r6 $@ from $^\n%.b: %\n\tsay r7 $@ from $^\n%.d: %.e %.d\n\tsay r8 $@ from $^\n"
                       "y.b:\n\tsay explicit $@\n", 1);
    CHECK(make(&o, NULL, NULL) == 2);
    OUT("say explicit y.b\nsay r1 y.d from \nsay r4 y.c from y.d\nsay r5 y.a from y.c\nsay r2 y.e from y.a y.b\n");
    ERR("make: Circular y.d <- y.e dependency dropped.\nmake: *** No rule to make target 'x.e', needed by 'all'.  Stop.\n");
    /* A rule taken for a name replaces one that a search further down left for the same name: all.a is found
       "%.a: %.b" while it is all.c's prerequisite, and then gets "%.a: %.c", by which it was being searched for. */
    world();
    tick = 1;
    fs_put("Makefile", "all:\n%: %.a\n\tsay r1 $@ from $^\n%.c: %.a\n\tsay r2 $@ from $^\n"
                       "%.a: %.c\n\tsay r3 $@ from $^\n%.b: %\n\tsay r4 $@ from $^\n%.b: %.a %.c\n\tsay r5 $@ from $^\n"
                       "%.a: %.b\n\tsay r6 $@ from $^\n", 1);
    CHECK(make(&o, NULL, NULL) == 0);
    OUT("say r2 all.c from \nsay r3 all.a from all.c\nsay r1 all from all.a\n");
    ERR("make: Circular all.c <- all.a dependency dropped.\n");
    /* seed 124971 of the test of generated makefiles this round began with: x.a is found "%.a: %.d" for
       "%.e: %.a common", which fails; x.d stays, and x.b's "%.b: %.a" finds x.a made from x.d again, although
       x.c ought to exist by then and "%.a: %.c" would do. */
    world();
    tick = 1;
    o.keep_going = 1;
    fs_put("Makefile", "all: px.e x.e\n%.c: %.b\n\tsay r0 $@ from $^\n%.e: %.a common\n\tsay r1 $@ from $^\n"
                       "%.d: %.b %.e\n\tsay r2 $@ from $^\n%.a: %.d\n\tsay r3 $@ from $^\n%.a: %.a\n\tsay r4 $@ from $^\n"
                       "%.b: %.a\n\tsay r5 $@ from $^\n%.b: %.d common\n\tsay r6 $@ from $^\np%.c:\n\tsay r7 $@ from $^\n"
                       "%.a: %.c\n\tsay r8 $@ from $^\n%.e: %.c\n\tsay r9 $@ from $^\n", 1);
    fs_put("x.b", "", 305);
    fs_put("x.b.d", "", 236);
    fs_put("px.b", "", 454);
    fs_put("x", "", 359);
    CHECK(make(&o, "px.e x.e", NULL) == 0);
    /* (x.d and x.a are files in the middle of a chain that are not there, and x.b is newer than nothing below them:
       none of the three is made, test_chain()) */
    OUT("say r7 px.c from \nsay r9 px.e from px.c\nsay r0 x.c from x.b\nsay r9 x.e from x.c\n");
    ERR("make: Circular x.d <- x.b dependency dropped.\nmake: Circular x.d <- x.e dependency dropped.\n");
    o.keep_going = 0;
    /* seed 1357866: rules that make names longer ("%.a: %.a.a") end by themselves, in few steps */
    world();
    tick = 1;
    o.no_builtin = 0;
    fs_put("Makefile", "all: x.c x.a\n%.a: %.d\n\tsay r0 $@ from $^\n%.a: %.a.a\n\tsay r1 $@ from $^\n"
                       "%.d: %.d.a\n\tsay r2 $@ from $^\n%.b: %.b\n\tsay r3 $@ from $^\n%.a: %.c common\n\tsay r4 $@ from $^\n"
                       "%.a: %.a.d\n\tsay r5 $@ from $^\n%.d: %.a\n\tsay r6 $@ from $^\n%.b: %.b.a\n\tsay r7 $@ from $^\n"
                       "%.c: %.a %.c\n\tsay r8 $@ from $^\n%.c: %.b\n\tsay r9 $@ from $^\n", 1);
    fs_put("x.b", "", 199);
    fs_put("y.d", "", 168);
    fs_put("px.a", "", 313);
    fs_put("px.a.d", "", 420);
    fs_put("px.b", "", 193);
    fs_put("px.b.d", "", 116);
    fs_put("x", "", 466);
    fs_put("common", "", 108);
    CHECK(make(&o, "x.c x.a", NULL) == 0);
    OUT("say r4 x.a from common\nsay r8 x.c from x.a\nmake: 'x.a' is up to date.\n");
    ERR("make: Circular x.a <- x.c dependency dropped.\nmake: Circular x.c <- x.c dependency dropped.\n");
    printf("test_make: rules that make names longer: %ld steps of the rule search\n", last_steps);
    CHECK(last_steps < 100000);
    o.dry_run = 0;

    /* 3: no length is too long for a chain; what needs no making is not searched into trouble */
    world();
    b.len = 0;
    tc_buf_puts(&b, "all: x.s1\n");
    for(i = 1; i <= 12; i++) tc_buf_printf(&b, "%%.s%d: %%.s%d\n\tsay s%d\n", i, i + 1, i);
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    fs_put("x.s13", "", 10);
    o.no_builtin = 1;
    o.dry_run = 1;
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("");
    OUT("say s12\nsay s11\nsay s10\nsay s9\nsay s8\nsay s7\nsay s6\nsay s5\nsay s4\nsay s3\nsay s2\nsay s1\n");
    fs_remove("x.s13");
    fs_put("x.s1", "", 10);
    CHECK(make(&o, NULL, NULL) == 0);
    OUT("make: Nothing to be done for 'all'.\n");
    ERR("");
    fs_remove("x.s1");
    fs_put("x.s5", "", 10);
    CHECK(make(&o, NULL, NULL) == 0);
    OUT("say s4\nsay s3\nsay s2\nsay s1\n");
    o.no_builtin = 0;
    world();
    fs_put("Makefile", "all: prog.c\nclean: ; say cleaning\n%.c: %.g1\n\tsay c\n%.g1: %.g2\n\tsay g1\n%.g2: %.g3\n\tsay g2\n"
                       "%.g3: %.g4\n\tsay g3\n%.g4: %.g5\n\tsay g4\n%.g5: %.g6\n\tsay g5\n", 1);
    fs_put("prog.g6", "", 10);
    CHECK(make(&o, NULL, NULL) == 0);
    OUT("say g5\nsay g4\nsay g3\nsay g2\nsay g1\nsay c\n");
    ERR("");

    /* 4: the rule chosen for a target is the same whichever goal is asked for first */
    world();
    b.len = 0;
    tc_buf_puts(&b, "%.a: %.s1\n\tsay a from $<\n%.a: %.alt\n\tsay a from $<\n%.alt: %.src\n\tsay alt\n");
    for(i = 1; i <= 9; i++) tc_buf_printf(&b, "%%.s%d: %%.s%d\n\tsay s%d\n", i, i + 1, i);
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    fs_put("y.s10", "", 10);
    fs_put("y.src", "", 10);
    o.no_builtin = 1;
    CHECK(make(&o, "y.a y.s3", NULL) == 0);
    OUT("say s9\nsay s8\nsay s7\nsay s6\nsay s5\nsay s4\nsay s3\nsay s2\nsay s1\nsay a from y.s1\nmake: 'y.s3' is up to date.\n");
    CHECK(make(&o, "y.s3 y.a", NULL) == 0);
    OUT("say s9\nsay s8\nsay s7\nsay s6\nsay s5\nsay s4\nsay s3\nsay s2\nsay s1\nsay a from y.s1\n");

    /* 5: under -n a target whose commands would have run is there for the rules after it */
    world();
    fs_put("Makefile", "%: %.sh\n\tsay any $@\n\ttouch $@\n%.out: %.gen\n\tsay out $@\n", 1);
    fs_put("x.gen.sh", "", 10);
    CHECK(make(&o, "x.gen x.out", NULL) == 0);
    OUT("say any x.gen\ntouch x.gen\nsay out x.out\n");
    o.dry_run = 0;
    CHECK(make(&o, "x.gen x.out", NULL) == 0);
    CMDS("say any x.gen\ntouch x.gen\nsay out x.out\n");
    o.no_builtin = 0;

    /* the shapes GNU make does at once are nowhere near the net (5,000,000 steps for one target): 2,000 pairs of
       rules with only the last one's source there, with the built-in rules and without; 56 rules among 8 suffixes
       and no source at all; the same with one source */
    for(mode = 0; mode < 2; mode++) {
        world();
        b.len = 0;
        tc_buf_puts(&b, "all: a.o\n");
        for(i = 0; i < 2000; i++) tc_buf_printf(&b, "%%.o: %%.s%d\n\tsay from s%d\n%%.s%d: %%.t%d\n\tsay gen s%d\n", i, i, i, i, i);
        tc_buf_terminate(&b);
        fs_put("Makefile", b.p, 1);
        fs_put("a.t1999", "", 500);
        fs_put("a.o", "", 100);
        o.no_builtin = mode;
        CHECK(make(&o, NULL, NULL) == 0);
        CMDS("say gen s1999\nsay from s1999\n");
        ERR("");
        steps = last_steps;
        printf("test_make: 2,000 pairs of rules%s: %ld steps of the rule search in the whole run\n", mode ? " with -r" : "", steps);
        CHECK(steps > 0 && steps < 500000);
    }
    o.no_builtin = 0;
    world();
    b.len = 0;
    tc_buf_puts(&b, "all: x.a\n");
    for(i = 0; i < 8; i++) for(k = 0; k < 8; k++) if(i != k) tc_buf_printf(&b, "%%.%c: %%.%c\n\tsay %c from %c\n", 'a' + i, 'a' + k, 'a' + i, 'a' + k);
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    /* (x.a is named by "all", so it ought to exist, and x.b can be made from it: GNU makes of this what follows) */
    CHECK(make(&o, NULL, NULL) == 0);
    CMDS("say b from a\nsay a from b\n");
    ERR("make: Circular x.b <- x.a dependency dropped.\n");
    printf("test_make: 56 rules among 8 suffixes and no source: %ld steps\n", last_steps);
    CHECK(last_steps < 20000);
    fs_put("Makefile", strchr(b.p, '\n') + 1, 1);      /* without "all": a target in the middle that nothing names */
    tc_buf_puts(&b, "q%.z: %.a\n\tsay z\n");
    tc_buf_terminate(&b);
    fs_put("Makefile", strchr(b.p, '\n') + 1, 1);
    CHECK(make(&o, "qx.z", NULL) == 2);
    ERR("make: *** No rule to make target 'qx.z'.  Stop.\n");
    CHECK(last_steps < 20000);
    fs_put("x.h", "", 10);
    CHECK(make(&o, "qx.z", NULL) == 0);
    CMDS("say a from h\nsay z\n");
    CHECK(last_steps < 20000);
    /* 1,980 rules among 45 suffixes and no source, which GNU make 3.81 answers too. The search goes as deep as GNU
       make's (a name is searched for again and again until one of its searches has failed): with 80 suffixes it
       is past the net of 2,000 levels, and says so (GNU make 3.81 dies of a signal there, 4.3 in the devenv at 45). */
    for(mode = 45; mode <= 80; mode += 35) {
        world();
        b.len = 0;
        tc_buf_puts(&b, "q%.z: %.s0\n\tsay z\n");
        for(i = 0; i < mode; i++) for(k = 0; k < mode; k++) if(i != k) tc_buf_printf(&b, "%%.s%d: %%.s%d\n\tsay %d from %d\n", i, k, i, k);
        tc_buf_terminate(&b);
        fs_put("Makefile", b.p, 1);
        o.no_builtin = 1;
        CHECK(make(&o, "qx.z", NULL) == 2);
        if(mode == 45) ERR("make: *** No rule to make target 'qx.z'.  Stop.\n");
        else ERR("make: *** the rules that could make 'qx.z' follow one another more than 2000 deep.  Stop.\n");
        printf("test_make: %d rules among %d suffixes and no source: %ld steps\n", mode * (mode - 1), mode, last_steps);
        CHECK(last_steps < 2000000);
        fs_put("x.s44", "", 10);
        CHECK(make(&o, "qx.z", NULL) == 0);
        CMDS("say 0 from 44\nsay z\n");
        CHECK(last_steps < 2000000);
    }
    o.no_builtin = 0;

    /* the nets, reached on purpose. The search's steps, with a net of 100 for the test: it ends with the target's
       name and status 2, whether the target is missing or only stale; never with "no rule", never with "nothing
       to be done". */
    world();
    b.len = 0;
    for(i = 0; i < 7; i++) for(k = 0; k < 7; k++) if(i != k) tc_buf_printf(&b, "%%.%c: %%.%c\n\tsay x\n", 'a' + i, 'a' + k);
    tc_buf_puts(&b, "q%.z: %.a\n\tsay z\n");
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    o.no_builtin = 1;
    CHECK(make(&o, "qx.z", NULL) == 2);
    ERR("make: *** No rule to make target 'qx.z'.  Stop.\n");
    CHECK(last_steps > 100);
    search_max = 100;
    CHECK(make(&o, "qx.z", NULL) == 2);
    CMDS("");
    ERR("make: *** the search for a rule that makes 'qx.z' took more than 100 steps.  Stop.\n");
    fs_put("qx.z", "", 5);
    CHECK(make(&o, "qx.z", NULL) == 2);
    OUT("");
    ERR("make: *** the search for a rule that makes 'qx.z' took more than 100 steps.  Stop.\n");
    search_max = 0;
    /* and the stack's. 150 rules one after another are a chain like any other. The search finds a chain of 1,500
       too; building it is the other recursion, over prerequisites, whose net is 200 levels (MK_GRAPH_DEPTH, there
       since the first round). 2,100 rules in one chain are past the search's own net. Each is said with a name. */
    world();
    b.len = 0;
    for(i = 0; i < 2100; i++) tc_buf_printf(&b, "%%.c%d: %%.c%d\n\tsay c%d\n", i, i + 1, i);
    tc_buf_terminate(&b);
    fs_put("Makefile", b.p, 1);
    fs_put("x.c2100", "", 10);
    o.dry_run = 1;
    CHECK(make(&o, "x.c1950", NULL) == 0);
    ERR("");
    CHECK(strstr(out.p, "say c2099\nsay c2098\n") == out.p && strstr(out.p, "\nsay c1951\nsay c1950\n"));
    CHECK(make(&o, "x.c600", NULL) == 2);
    ERR("make: *** the prerequisites of 'x.c801' are more than 200 deep.  Stop.\n");
    CHECK(make(&o, "x.c0", NULL) == 2);
    OUT("");
    ERR("make: *** the rules that could make 'x.c0' follow one another more than 2000 deep.  Stop.\n");
    o.dry_run = 0;
    o.no_builtin = 0;

    /* 1: MAKEFLAGS as GNU make 3.81 writes it: the first word holds its letters, not only this make's */
    reset_texts();
    mk_cmdline_init(&c);
    CHECK(mk_flags_parse(&c, "Rrn", &d) == 0 && c.o.dry_run && c.o.no_builtin && !c.o.keep_going);
    mk_cmdline_free(&c);
    mk_cmdline_init(&c);
    CHECK(mk_flags_parse(&c, "nd", &d) == 0 && c.o.dry_run);
    CHECK(mk_flags_parse(&c, "pn", &d) == 0 && c.o.print_db);
    mk_cmdline_free(&c);
    mk_cmdline_init(&c);
    CHECK(mk_flags_parse(&c, "nL", &d) == 0 && c.o.dry_run);
    CHECK(mk_flags_parse(&c, "kRd", &d) == 0 && c.o.keep_going);
    mk_cmdline_free(&c);
    mk_cmdline_init(&c);
    CHECK(mk_flags_parse(&c, "Oline", &d) == 0 && !c.o.dry_run && !c.o.ignore_errors && !c.o.env_overrides);    /* O is no such letter */
    CHECK(mk_flags_parse(&c, "n=1", &d) == 0 && !c.o.dry_run && c.defs.n == 1);
    CHECK(mk_flags_parse(&c, "bmt", &d) == 2);         /* a touch that is asked for is refused */
    mk_cmdline_free(&c);

    /* 7: a macro of the command line whose name begins with - goes down, and comes back, as a macro */
    CHECK(parse(&c, "-- -n=1 V=2") == 0 && c.defs.n == 2 && !c.o.dry_run);
    b.len = 0;
    CHECK(mk_flags_text(&c, &b) == 0);
    same("MAKEFLAGS", __LINE__, b.p, " -- \\-n=1 V=2");
    mk_cmdline_free(&c);
    mk_cmdline_init(&c);
    CHECK(mk_flags_parse(&c, b.p, &d) == 0 && !c.o.dry_run && c.defs.n == 2 && !strcmp(c.defs.v[0], "-n=1"));
    mk_cmdline_free(&c);
    reset_texts();

    /* 6: call of a built-in with too few arguments is the mistake it is when written out; with none at all, a
       function of one argument gives nothing */
    world();
    fs_put("Makefile", "$(info [$(call firstword)] [$(call dir)] [$(call strip)] [$(call origin)] [$(call words)])\nall: ;\n", 1);
    CHECK(make(NULL, NULL, NULL) == 0);
    OUT("[] [] [] [] []\nmake: 'all' is up to date.\n");
    {
        static const char *const few[] = { "$(call subst,a)", "$(call word)", "$(call if)", "$(call foreach,x)", "$(call filter,a)",
                                           "$(call patsubst,a,b)", "$(call or)", "$(call addprefix)" };
        for(i = 0; i < (int)(sizeof(few) / sizeof(few[0])); i++) {
            b.len = 0;
            tc_buf_printf(&b, "\nX := %s\n", few[i]);
            tc_buf_terminate(&b);
            fs_put("Makefile", b.p, 1);
            CHECK(make(NULL, NULL, NULL) == 2);
            SAYS("Makefile:2: error: the function ");
            SAYS(" argument");
        }
    }

    /* 8: -p after a makefile put -r into MAKEFLAGS does not list the built-in rules as if they were in force */
    world();
    fs_put("Makefile", "MAKEFLAGS += -r\nall: ;\n.c.o:\n\tsay own\n", 1);
    o.print_db = 1;
    rereads = 1;
    CHECK(make(&o, NULL, NULL) == 0);
    CHECK(!strstr(out.p, "$(LINK.o)") && !strstr(out.p, "$(COMPILE.c)") && strstr(out.p, "\n.c.o:\n\tsay own\n") && strstr(out.p, "\n.SUFFIXES:\n"));
    fs_put("Makefile", "all: ;\n", 1);
    CHECK(make(&o, NULL, NULL) == 0);
    CHECK(strstr(out.p, "\n%.o: %.c\n\t$(COMPILE.c) $(OUTPUT_OPTION) $<\n") != NULL);
    o.print_db = 0;
    /* 9: with MAKEFLAGS read back, every allocation refused in turn still says what happened */
    fs_put("Makefile", "MAKEFLAGS += -k $(X) --no-print-directory\nX = -s\nall: a\na: ; say a\n", 1);
    starve(&o, NULL);
    rereads = 0;
    /* 9: ./%.o in .PRECIOUS is %.o */
    world();
    fs_put("Makefile", ".DELETE_ON_ERROR:\n.PRECIOUS: ./%.o\na.o: a.c\n%.o: %.c\n\ttouch $@\n\tfalse\n", 1);
    fs_put("a.c", "", 10);
    CHECK(make(&o, NULL, NULL) == 2);
    CMDS("touch a.o\nfalse\n");

    /* A file system that finds a file whatever the case of its name (FAT). The rules for .s and .S are two rules:
       the source is the one whose spelling the folder has, and the recipe gets that spelling. */
    world();
    fs_folds = 1;
    the_host = &folding_host;
    o.dry_run = 1;
    fs_put("Makefile", "", 1);
    fs_put("x.S", "", 10);
    CHECK(make(&o, "x.o", NULL) == 0);
    OUT("cc   -c -o x.o x.S\n");                /* through cc, which preprocesses it: not as, which x.s would mean */
    fs_remove("x.S");
    fs_put("x.s", "", 10);
    CHECK(make(&o, "x.o", NULL) == 0);
    OUT("as   -o x.o x.s\n");
    fs_remove("x.s");
    fs_put("X.S", "", 10);                      /* the stem in another case: still the .S rule, and the folder's name */
    CHECK(make(&o, "x.o", NULL) == 0);
    OUT("cc   -c -o x.o X.S\n");
    fs_remove("X.S");
    fs_put("sub/Y.s", "", 10);
    CHECK(make(&o, "sub/y.o", NULL) == 0);
    OUT("as   -o sub/y.o sub/Y.s\n");
    fs_put("x.C", "", 10);                      /* there is no rule for .C (C++ in other makes): it is not taken for .c */
    CHECK(make(&o, "x.o", NULL) == 2);
    ERR("make: *** No rule to make target 'x.o'.  Stop.\n");
    fs_remove("x.C");
    fs_put("x.c", "", 10);
    CHECK(make(&o, "x.o x", NULL) == 0);
    OUT("cc    -c -o x.o x.c\ncc   x.o   -o x\n");
    /* a makefile's own pattern rules and suffix rules go by the folder's spelling too */
    fs_put("Makefile", ".SUFFIXES: .q .Q .z\n.q.z:\n\tsay small $<\n.Q.z:\n\tsay big $<\n%.out: %.in\n\tsay in $<\n%.out: %.IN\n\tsay IN $<\n", 1);
    fs_put("a.Q", "", 10);
    fs_put("b.IN", "", 10);
    fs_put("c.q", "", 10);
    CHECK(make(&o, "a.z b.out c.z", NULL) == 0);
    OUT("say big a.Q\nsay IN b.IN\nsay small c.q\n");
    /* told nothing (the host tool on a Mac, whose folders fold case too): the first rule whose name answers, as
       the makes there have it */
    the_host = &host;
    CHECK(make(&o, "a.z b.out", NULL) == 0);
    OUT("say small a.q\nsay in b.in\n");
    /* and where case counts, the spelling is all there is */
    fs_folds = 0;
    CHECK(make(&o, "a.z b.out", NULL) == 0);
    OUT("say big a.Q\nsay IN b.IN\n");
    the_host = &folding_host;                   /* told to look, on a file system that does not fold: nothing changes */
    fs_put("a.q", "", 10);
    CHECK(make(&o, "a.z b.out", NULL) == 0);
    OUT("say small a.q\nsay IN b.IN\n");
    the_host = &host;
    tc_buf_free(&b);
}

/* --- the command line --------------------------------------------------------------------- */

static int parse(struct mk_cmdline *c, const char *line) {
    char *copy_ = copy(line), *argv[32], *w;
    struct tc_diag d;
    int n = 0, r;

    memset(&d, 0, sizeof(d));
    d.say = h_say;
    reset_texts();
    mk_cmdline_init(c);
    for(w = strtok(copy_, " "); w && n < 32; w = strtok(NULL, " ")) argv[n++] = w;
    r = mk_args_parse(c, n, argv, &d);
    free(copy_);
    return r;
}

static void test_args(void) {
    struct mk_cmdline c, c2;
    struct tc_diag d;
    struct tc_buf b;
    long before;

    reset_texts();
    before = tc_alloc_live;
    memset(&d, 0, sizeof(d));
    d.say = h_say;
    tc_buf_init(&b);
    CHECK(parse(&c, "-nk -f one.mk -ftwo.mk -C dir --directory=sub CC=gcc all X= -- -odd clean") == 0);
    CHECK(c.o.dry_run && c.o.keep_going && !c.o.silent);
    CHECK(c.files.n == 2 && !strcmp(c.files.v[0], "one.mk") && !strcmp(c.files.v[1], "two.mk"));
    CHECK(c.dirs.n == 2 && !strcmp(c.dirs.v[1], "sub"));
    CHECK(c.defs.n == 2 && !strcmp(c.defs.v[0], "CC=gcc") && !strcmp(c.defs.v[1], "X="));
    CHECK(c.goals.n == 3 && !strcmp(c.goals.v[1], "-odd"));
    mk_cmdline_free(&c);
    CHECK(parse(&c, "-sBqpire -j 4 -j8 -j x --jobs=3 --keep-going -S --no-wait --no-print-directory -w") == 0);
    CHECK(c.o.silent && c.o.always && c.o.question && c.o.print_db && c.o.ignore_errors && c.o.no_builtin && c.o.env_overrides);
    CHECK(!c.o.keep_going && c.o.no_wait && c.print_dir == 1 && c.jobs_said);
    CHECK(c.goals.n == 1 && !strcmp(c.goals.v[0], "x"));
    mk_cmdline_free(&c);
    CHECK(parse(&c, "-t") == 2);
    ERR("make: -t: nothing on SurfOS can set a file's time\n");
    mk_cmdline_free(&c);
    CHECK(parse(&c, "--touch") == 2);          /* the long name of -t is refused as -t is */
    ERR("make: -t: nothing on SurfOS can set a file's time\n");
    mk_cmdline_free(&c);
    CHECK(parse(&c, "-x") == 2);
    ERR("make: -x is no option of make\n");
    mk_cmdline_free(&c);
    CHECK(parse(&c, "--frobnicate") == 2);
    mk_cmdline_free(&c);
    CHECK(parse(&c, "all -f") == 2);
    ERR("make: -f wants a file\n");
    mk_cmdline_free(&c);
    CHECK(parse(&c, "-j4x") == 2);
    mk_cmdline_free(&c);

    /* MAKEFLAGS: what one make writes the next one reads */
    CHECK(parse(&c, "-nsk --no-wait A=1 B=a\\b all") == 0);
    CHECK(c.defs.n == 2);
    tc_free(c.defs.v[1]);
    c.defs.v[1] = tc_strdup("B=two words\\here");
    CHECK(mk_flags_text(&c, &b) == 0);
    same("MAKEFLAGS", __LINE__, b.p, "nsk --no-wait -- A=1 B=two\\ words\\\\here");
    mk_cmdline_init(&c2);
    CHECK(mk_flags_parse(&c2, b.p, &d) == 0);
    CHECK(c2.o.dry_run && c2.o.silent && c2.o.keep_going && c2.o.no_wait && !c2.o.always);
    CHECK(c2.defs.n == 2 && !strcmp(c2.defs.v[1], "B=two words\\here") && !c2.goals.n);
    mk_cmdline_free(&c2);
    mk_cmdline_free(&c);
    /* GNU's spellings of it, and nothing at all */
    mk_cmdline_init(&c2);
    CHECK(mk_flags_parse(&c2, " -k -- X=1", &d) == 0 && c2.o.keep_going && c2.defs.n == 1);
    CHECK(mk_flags_parse(&c2, "", &d) == 0);
    CHECK(mk_flags_parse(&c2, "w -Rd -j4 --jobserver-auth=3,4 --frob", &d) == 0 && c2.print_dir == 1);   /* another make's own words */
    CHECK(mk_flags_parse(&c2, "t", &d) == 2);
    mk_cmdline_free(&c2);
    b.len = 0;
    mk_cmdline_init(&c2);
    CHECK(mk_flags_text(&c2, &b) == 0 && !b.len);
    mk_cmdline_free(&c2);
    tc_buf_free(&b);
    reset_texts();
    CHECK(tc_alloc_live == before);
}

/* --- the parts ---------------------------------------------------------------------------- */

static void test_parts(void) {
    struct mk_str v[6], stem;
    int i;

    CHECK(mk_glob_match("*.c", 3, "a.c", 3) && !mk_glob_match("*.c", 3, "a.h", 3) && mk_glob_match("*", 1, "", 0));
    CHECK(mk_glob_match("a*b*c", 5, "aXbYbZc", 7) && !mk_glob_match("a*b*c", 5, "aXbYbZ", 6));
    CHECK(mk_glob_match("?[a-c][!x]", 10, "zby", 3) && !mk_glob_match("?[a-c][!x]", 10, "zbx", 3));
    CHECK(mk_glob_match("[]]", 3, "]", 1) && mk_glob_match("[", 1, "[", 1) && mk_glob_match("[a", 2, "[a", 2));
    CHECK(mk_glob_match("***a", 4, "bbba", 4) && !mk_glob_match("a", 1, "", 0) && mk_glob_match("[^a]", 4, "b", 1));
    CHECK(mk_pat_match("%.c", 3, "x.c", 3, &stem) && stem.n == 1 && mk_pat_match("%", 1, "", 0, &stem) && !stem.n);
    CHECK(mk_pat_match("lib%.a", 6, "libm.a", 6, &stem) && stem.n == 1 && *stem.p == 'm');
    CHECK(!mk_pat_match("lib%.a", 6, "lib.b", 5, &stem) && !mk_pat_match("abc%abc", 7, "abcbc", 5, &stem));
    CHECK(mk_pat_match("plain", 5, "plain", 5, &stem) && !mk_pat_match("plain", 5, "plain2", 6, &stem));
    v[0].p = "b"; v[1].p = "abc"; v[2].p = "ab"; v[3].p = ""; v[4].p = "B"; v[5].p = "ab";
    for(i = 0; i < 6; i++) v[i].n = strlen(v[i].p);
    mk_sort(v, 6);
    CHECK(!*v[0].p && !strcmp(v[1].p, "B") && !strcmp(v[2].p, "ab") && !strcmp(v[3].p, "ab") && !strcmp(v[4].p, "abc") &&
          !strcmp(v[5].p, "b"));
    CHECK(mk_dir_len("a/b/c", 5) == 4 && mk_dir_len("abc", 3) == 0 && mk_suffix_at("a.b/c", 5) == -1 && mk_suffix_at("a/b.c.d", 7) == 5);
    CHECK(mk_hash("abc", 3) == mk_hash("abc", 3) && mk_hash("", 0) == 2166136261ul % MK_HASH);
}

/* --- damaged makefiles -------------------------------------------------------------------- */

static unsigned long seed = 20261122ul;

static unsigned long rnd(void) {
    seed ^= (seed << 13) & 0xfffffffful;
    seed ^= seed >> 17;
    seed ^= (seed << 5) & 0xfffffffful;
    return seed &= 0xfffffffful;
}

/* a case of the corpus into the world: its @file and @touch lines */
static int load_case(const char *path) {
    static char text[65536];
    char name[160], *p, *line, *end, *body = NULL;
    FILE *f = fopen(path, "rb");
    size_t n;
    int count = 0;

    if(!f) return 0;
    n = fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
    text[n] = 0;
    world();
    name[0] = 0;
    for(line = text; *line; line = end) {
        end = strchr(line, '\n');
        end = end ? end + 1 : line + strlen(line);
        if(*line != '@' || line[1] == '@') continue;    /* @@ begins a line of the file (its extra @ stays: no harm here) */
        if(name[0] && body) {                   /* the file before this line ends here */
            char keep = *line;

            *line = 0;
            fs_put(name, body, (unsigned long)(100 + 10 * count++));
            *line = keep;
        }
        name[0] = 0;
        body = NULL;
        if(!strncmp(line, "@file ", 6)) {
            sscanf(line + 6, "%159s", name);
            body = end;
        } else if(!strncmp(line, "@touch ", 7)) {
            char keep = end[-1];

            end[-1] = 0;
            for(p = strtok(line + 7, " "); p; p = strtok(NULL, " ")) fs_put(p, "", (unsigned long)(100 + 10 * count++));
            end[-1] = keep;
        }
    }
    if(name[0] && body) fs_put(name, body, (unsigned long)(100 + 10 * count++));
    return fs_find("Makefile") != NULL;
}

static const char *const bits[] = { "$(", ")", "${", "}", "%", ":", "=", "\\\n", "\t", "\n", "ifeq (", "endif\n", "else\n",
                                        "define X\n", "endef\n", "include Makefile\n", "$(foreach a,$(L),", ",", "$(call f,",
                                        "$@", "$$", ";", "|", "#", "+=", ":=", "$(X)", "$(wildcard *)", "$(shell x)", "::",
                                        ".PHONY:", ".SUFFIXES:", "%.o: %.c\n", "\\", "*", "-include ", "export ", "override ",
                                        "$(patsubst %,%%,", "$(if ", "$(or ", "$(sort ", "$(word 99999999999,", "$(subst ,,",
                                        "a", "b.o", "x.c", " ", " ", "all", "$<", "$^", "$*", "$(@D)", "$(A:%.c=%.o)", "A", "f",
                                        "L", "X", "ifdef A\n", "ifndef A\n", "else ifeq (a,b)\n", "%", "%.c", "\ttouch $@\n",
                                        "\tfalse\n", "\t@-+", ".DEFAULT:", ".SILENT:", ".IGNORE:", ".DELETE_ON_ERROR:\n",
                                        "$(dir ", "$(notdir ", "$(join ", "$(addprefix ", "$(wordlist 2,1,", "$(filter %,",
                                        "$(origin ", "$(value ", "$(flavor ", "$(error ", "$(info ", "undefine ", "unexport ",
                                        "?=", "!=", "::=", "$(1)", "$(0)", "$(and ", "$(strip ", "$(findstring ", "'", "\"",
                                        "(", "ifeq \"a\" 'a'\n", "sinclude ", "vpath ", "$(eval ", "\r\n" };

static void damage(char *t, size_t cap) {
    size_t n = strlen(t), at, len, k;
    const char *bit;
    int kind = (int)(rnd() % 6);

    if(!n) kind = 2;
    at = n ? rnd() % n : 0;
    if(kind == 0) t[at] = (char)(1 + rnd() % 255);                     /* a byte changed */
    else if(kind == 1) {                                                /* a piece gone */
        len = 1 + rnd() % 40;
        if(at + len > n) len = n - at;
        memmove(t + at, t + at + len, n - at - len + 1);
    } else if(kind == 2 || kind == 3) {                                 /* a piece of make's own language put in */
        bit = bits[rnd() % (sizeof(bits) / sizeof(bits[0]))];
        k = strlen(bit);
        if(n + k + 1 < cap) {
            memmove(t + at + k, t + at, n - at + 1);
            memcpy(t + at, bit, k);
        }
    } else if(kind == 4) t[at] = 0;                                     /* cut short */
    else {                                                              /* a piece twice */
        len = 1 + rnd() % 60;
        if(at + len > n) len = n - at;
        if(n + len + 1 < cap) {
            memmove(t + at + len, t + at, n - at + 1);
            memcpy(t + at + len, t + at, len);
        }
    }
}

static void test_damaged(const char *dir, int rounds) {
    static char text[70000];
    char path[600], saved[65536];
    struct mk_opts o;
    struct dirent *e;
    DIR *d = opendir(dir);
    int cases = 0, runs = 0, i, k, status;

    if(!d) {
        printf("test_make: no corpus at %s: the damaged makefiles are skipped\n", dir);
        return;
    }
    quiet = 1;
    while((e = readdir(d)) != NULL) {
        size_t n = strlen(e->d_name);

        if(n < 5 || strcmp(e->d_name + n - 4, ".mkt")) continue;
        snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
        if(!load_case(path)) continue;
        cases++;
        snprintf(saved, sizeof(saved), "%s", fs_find("Makefile")->text);
        for(i = 0; i < rounds; i++) {
            snprintf(text, sizeof(text), "%s", saved);
            for(k = 1 + (int)(rnd() % 4); k > 0; k--) damage(text, sizeof(text));
            fs_put("Makefile", text, 1);
            memset(&o, 0, sizeof(o));
            o.no_wait = (int)(rnd() & 1);
            o.dry_run = (int)(rnd() % 3 == 0);
            o.keep_going = (int)(rnd() & 1);
            o.print_db = (int)(rnd() % 8 == 0);
            status = make(&o, rnd() % 4 ? NULL : "all a.o", NULL);
            checks++;
            runs++;
            if(status < 0 || status > 2) {
                failures++;
                printf("FAIL: %s damaged: status %d\n", e->d_name, status);
            }
        }
    }
    closedir(d);
    CHECK(cases > 50);
    printf("test_make: %d damaged makefiles from %d cases\n", runs, cases);
    /* and makefiles that are nothing but pieces of the language in any order */
    world();
    fs_put("x.c", "", 10);
    fs_put("b.o", "", 20);
    for(i = 0; i < rounds * 20; i++) {
        size_t at = 0;

        for(k = 5 + (int)(rnd() % 120); k > 0; k--) {
            const char *bit = bits[rnd() % (sizeof(bits) / sizeof(bits[0]))];

            if(at + strlen(bit) + 2 > 4000) break;
            strcpy(text + at, bit);
            at += strlen(bit);
        }
        text[at] = 0;
        fs_put("Makefile", text, 1);
        memset(&o, 0, sizeof(o));
        o.no_wait = 1;
        o.keep_going = (int)(rnd() & 1);
        o.dry_run = (int)(rnd() & 1);
        status = make(&o, rnd() % 3 ? NULL : "all b.o", NULL);
        checks++;
        if(status < 0 || status > 2) {
            failures++;
            printf("FAIL: pieces: status %d\n", status);
        }
    }
    quiet = 0;
    printf("test_make: %d makefiles of pieces\n", rounds * 20);
}

int main(int argc, char **argv) {
    test_parts();
    test_time_rule();
    test_wait();
    test_build();
    test_refused();
    test_limits();
    test_memory();
    test_review();
    test_review2();
    test_args();
    test_review3();
    test_chain();
    test_review4();
    if(argc > 1) test_damaged(argv[1], argc > 2 ? 2000 : 100);
    fs_clear();
    free(out.p); free(err.p); free(cmds.p); free(envlog.p);
    CHECK(tc_alloc_live == 0);
    printf("test_make: %d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
