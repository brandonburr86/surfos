/*
SurfOS user program: make
----------------------
File: main.c    Date: 11/22/26
----------------------
make [-f file] [-C dir] [-nskBqpire] [NAME=value...] [target...]: brings targets up to date by
the rules of a makefile ("makefile", then "Makefile", in the folder it is started in). The
language and the options are in rootfs/man/make.txt; mk.h says how the program is divided.

This file is the only one that makes a system call. It is make's struct mk_host: a makefile read
whole, a file's time (stat), the clock (time), a command (system(), which on SurfOS is surfsh -c
and answers the command's status itself), $(shell)'s output (popen()), a folder's names
(readdir), the commands' environment (setenv). The same file is the host tool
build/O<n>/host/tc/make, where system() is the host's sh and answers a wait status
(MK_HOST_POSIX, from the Makefile).

Status: 0; 1 for -q when something is out of date; 2 when a command failed, the makefile has a
mistake, an option is wrong, or anything else stops make. This is every other make's convention
(POSIX gives -q its 1), which scripts count on.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <dirent.h>
#include <time.h>
#include <sys/stat.h>
#ifdef MK_HOST_POSIX
#include <sys/wait.h>
#endif
#include "mk.h"

extern char **environ;                          /* unistd.h has it on SurfOS, and not everywhere */

/* The shell that system() runs a command through, which is what $(SHELL) says: never the
   environment's SHELL, and a makefile that sets SHELL changes the macro and nothing else. */
#ifdef MK_HOST_POSIX
#define MK_SHELL "/bin/sh"
#else
#define MK_SHELL "/initrd/bin/surfsh"
#endif

static char level[16];                          /* "" or "[1]": a make that a make started says which */

static void say(void *ctx, int kind, const char *file, int line, const char *text) {
    const char *word = kind == TC_WARNING ? "warning: " : kind == TC_NOTE ? "" : "error: ";

    (void)ctx;
    fflush(stdout);
    if(file && line > 0) fprintf(stderr, "%s:%d: %s%s\n", file, line, word, text);
    else if(file) fprintf(stderr, "%s: %s%s\n", file, word, text);
    else fprintf(stderr, "make%s: %s%s\n", level, kind == TC_WARNING ? word : "", text);
}

static int host_load(void *ctx, const char *path, struct tc_buf *out) {
    size_t got;

    (void)ctx;
    if(strcmp(path, "-")) return tc_load_file(path, out, MK_FILE_MAX);
    for(;;) {
        if(out->len > MK_FILE_MAX) return -EFBIG;
        if(tc_buf_reserve(out, 4096)) return -ENOMEM;
        got = fread(out->p + out->len, 1, 4096, stdin);
        out->len += got;
        if(got < 4096) return ferror(stdin) ? -EIO : 0;
    }
}

static int host_mtime(void *ctx, const char *path, unsigned long *t) {
    struct stat st;

    (void)ctx;
    if(stat(path, &st) < 0) return 0;
    *t = (unsigned long)st.st_mtime;
    return 1;
}

static unsigned long host_now(void *ctx) {
    (void)ctx;
    return (unsigned long)time(NULL);
}

static void host_wait(void *ctx) {
    (void)ctx;
    fflush(stdout);
    sleep(1);
}

/* what system() and pclose() answer, as an exit status */
static int status_of(int r) {
    if(r == -1) return errno ? -errno : -EIO;
#ifdef MK_HOST_POSIX
    if(WIFEXITED(r)) return WEXITSTATUS(r);
    if(WIFSIGNALED(r)) return 128 + WTERMSIG(r);
    return 1;
#else
    return r;
#endif
}

static int host_run(void *ctx, const char *cmd) {
    (void)ctx;
    fflush(stdout);
    errno = 0;
    return status_of(system(cmd));
}

static int host_shell(void *ctx, const char *cmd, struct tc_buf *out) {
    size_t got;
    FILE *f;

    (void)ctx;
    fflush(stdout);
    errno = 0;
    f = popen(cmd, "r");
    if(!f) return errno ? -errno : -EIO;
    while(out->len <= MK_TEXT_MAX && !tc_buf_reserve(out, 4096)) {
        got = fread(out->p + out->len, 1, 4096, f);
        out->len += got;
        if(got < 4096) break;
    }
    errno = 0;
    return status_of(pclose(f));
}

static int host_list(void *ctx, const char *dir, struct tc_buf *out) {
    struct dirent *e;
    DIR *d = opendir(dir);

    (void)ctx;
    if(!d) return errno ? -errno : -ENOENT;
    while((e = readdir(d)) != NULL) {
        if(!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        if(tc_buf_put(out, e->d_name, strlen(e->d_name) + 1)) break;
    }
    closedir(d);
    return 0;
}

static void host_print(void *ctx, const char *text, size_t n) {
    (void)ctx;
    fwrite(text, 1, n, stdout);
}

static int host_setenv(void *ctx, const char *name, const char *value) {
    (void)ctx;
    if(!value) return unsetenv(name) < 0 ? -1 : 0;
    return setenv(name, value, 1) < 0 ? -1 : 0;
}

static int host_remove(void *ctx, const char *path) {
    (void)ctx;
    return remove(path) < 0 ? -1 : 0;
}

/* SurfOS's volumes are FAT, which finds a file whatever the case of its name: a rule's source goes by the spelling its
   folder has (mk.h). The host tool goes by the name the rule asked for, as the other makes there do. */
#ifdef MK_HOST_POSIX
#define MK_FOLDS_CASE 0
#else
#define MK_FOLDS_CASE 1
#endif

static const struct mk_host host = {
    NULL, host_load, host_mtime, host_now, host_wait, host_run, host_shell, host_list, host_print, host_setenv,
    host_remove, MK_FOLDS_CASE
};

static const char help[] =
    "  -f file   read this makefile (- is standard input)\n"
    "  -C dir    go to this folder first\n"
    "  -n        say what would run, and run nothing\n"
    "  -s        do not show the commands\n"
    "  -k        go on after a failure with what does not need it\n"
    "  -B        take every target as out of date\n"
    "  -q        run nothing: status 1 when something is out of date\n"
    "  -p        print the macros and rules\n"
    "  -i        go on when a command fails\n"
    "  -r        no built-in rules\n"
    "  -e        the environment's macros beat the makefile's\n"
    "man make has the rest.\n";

/* The environment's variables as macros, but the three that are make's own business. */
static int environment(struct mk *m, int origin) {
    struct tc_buf name;
    const char *eq;
    char **e;
    int r = 0;

    tc_buf_init(&name);
    for(e = environ; e && *e && !r; e++) {
        eq = strchr(*e, '=');
        if(!eq || eq == *e) continue;
        name.len = 0;
        if(tc_buf_put(&name, *e, (size_t)(eq - *e)) || tc_buf_terminate(&name)) { r = -1; break; }
        if(!strcmp(name.p, "MAKEFLAGS") || !strcmp(name.p, "MAKELEVEL") || !strcmp(name.p, "SHELL")) continue;
        if(strlen(name.p) > MK_NAME_MAX || strlen(eq + 1) > MK_TEXT_MAX) continue;
        r = mk_define(m, name.p, eq + 1, origin, 1);
    }
    tc_buf_free(&name);
    return r;
}

/* NAME=value from the command line (or MAKEFLAGS); NAME:=value is taken the same way */
static int definition(struct mk *m, const char *def) {
    const char *eq = strchr(def, '=');
    struct tc_buf name;
    size_t n = (size_t)(eq - def);
    int r;

    while(n && def[n - 1] == ':') n--;
    tc_buf_init(&name);
    if(tc_buf_put(&name, def, n) || tc_buf_terminate(&name)) r = -1;
    else r = mk_define(m, name.p, eq + 1, MK_O_CMDLINE, 1);
    tc_buf_free(&name);
    return r;
}

/* "GNUmakefile", then "makefile", then "Makefile", as GNU's looks. Where names ignore case (FAT)
   the last two are one file, and the folder's own spelling is the one to say; any other
   spelling of it is read as "makefile". */
static const char *default_makefile(void) {
    static const char *const name[] = { "GNUmakefile", "makefile", "Makefile" };
    struct tc_buf names;
    const char *p, *end;
    unsigned long t;
    int i, found = 3;

    tc_buf_init(&names);
    if(!host_list(NULL, ".", &names) && !names.failed) {
        p = names.p;
        end = p ? p + names.len : p;
        for(; p < end; p += strlen(p) + 1)
            for(i = 0; i < found; i++) if(!strcmp(p, name[i])) found = i;
    }
    tc_buf_free(&names);
    for(i = 0; found == 3 && i < 3; i++) if(host_mtime(NULL, name[i], &t)) found = i;
    return found < 3 ? name[found] : NULL;
}

static int build(struct mk_cmdline *c, struct tc_diag *d, const char *argv0, const char *cwd, int depth) {
    struct tc_buf b;
    struct mk *m = mk_new(&host, d, &c->o);
    char num[16];
    int i, r = 0, status = 2;

    if(!m) return 2;
    tc_buf_init(&b);
    snprintf(num, sizeof(num), "%d", depth);
    if(environment(m, c->o.env_overrides ? MK_O_ENV_OVERRIDE : MK_O_ENV) || mk_define(m, "MAKE", argv0, MK_O_DEFAULT, 0) ||
       mk_define(m, "CURDIR", cwd ? cwd : ".", MK_O_DEFAULT, 0) || mk_define(m, "MAKELEVEL", num, MK_O_DEFAULT, 0) ||
       mk_define(m, "SHELL", MK_SHELL, MK_O_DEFAULT, 0)) goto done;
    if(mk_flags_text(c, &b) || mk_define(m, "MAKEFLAGS", b.p, MK_O_DEFAULT, 1)) goto done;
    b.len = 0;
    for(i = 0; i < c->goals.n; i++) {
        if(i) tc_buf_putc(&b, ' ');
        tc_buf_puts(&b, c->goals.v[i]);
    }
    if(tc_buf_terminate(&b) || mk_define(m, "MAKECMDGOALS", b.p, MK_O_DEFAULT, 0)) goto done;
    for(i = 0; i < c->defs.n; i++) if(definition(m, c->defs.v[i])) goto done;
    snprintf(num, sizeof(num), "%d", depth + 1);        /* for the makes the commands start */
    setenv("MAKELEVEL", num, 1);
    for(i = 0; i < c->files.n && !r; i++) r = mk_read(m, c->files.v[i], 0);
    if(!c->files.n) {
        const char *name = default_makefile();

        if(name) r = mk_read(m, name, 0);
        else if(!c->goals.n) {
            tc_say(d, TC_ERROR, NULL, 0, "*** No targets specified and no makefile found.  Stop.");
            r = 2;
        }
    }
    if(!r) r = mk_flags_reread(m, c);           /* what the makefiles added to MAKEFLAGS */
    status = r ? 2 : mk_build(m, (const char *const *)c->goals.v, c->goals.n);
done:
    if(b.failed) tc_say(d, TC_FATAL, NULL, 0, "*** out of memory.  Stop.");
    tc_buf_free(&b);
    mk_free(m);
    return status;
}

/* $(MAKE): the words that start this make again from a command, wherever the command is run.
   A bare name was found on PATH and will be again. A name with a folder in it that does not
   begin at the root is made whole with the folder make was started in (it must still name make
   after -C or a command's cd), and every character of a path that sh or surfsh would not take as
   part of one word (a blank, a quote, $ and the rest) gets a \ before it, which both keep the
   next character for. A path with a line end or another control character in it cannot be
   written so on one command line: it stays as it was typed. */
static const char *self_name(const char *argv0) {
    static char whole[2048], escaped[4200];
    char start[1024];
    const char *s;
    size_t n = 0;

    if(!strchr(argv0, '/')) return argv0;
    if(argv0[0] != '/' && getcwd(start, sizeof(start))) {
        s = argv0;
        while(s[0] == '.' && s[1] == '/') {
            s += 2;
            while(s[0] == '/') s++;
        }
        if(strlen(start) + strlen(s) + 2 <= sizeof(whole)) {
            snprintf(whole, sizeof(whole), "%s%s%s", start, start[strlen(start) - 1] == '/' ? "" : "/", s);
            argv0 = whole;
        }
    }
    for(s = argv0; *s; s++) {
        if((unsigned char)*s < ' ' || *s == 127 || n + 3 > sizeof(escaped)) return argv0;
        if(!((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9') || strchr("/._-+,:@%=", *s) ||
             (unsigned char)*s >= 128)) escaped[n++] = '\\';
        escaped[n++] = *s;
    }
    escaped[n] = 0;
    return escaped;
}

int main(int argc, char **argv) {
    static char cwd_buf[1024];
    struct mk_cmdline c;
    struct tc_diag d;
    const char *flags = getenv("MAKEFLAGS"), *lvl = getenv("MAKELEVEL"), *cwd, *self;
    int i, r = 0, depth = 0, announce, status;

    memset(&d, 0, sizeof(d));
    d.say = say;
    d.max_errors = 1000000;                     /* with -k every failure is said */
    for(; lvl && *lvl >= '0' && *lvl <= '9' && depth < 1000; lvl++) depth = depth * 10 + (*lvl - '0');
    if(depth) snprintf(level, sizeof(level), "[%d]", depth);
    mk_cmdline_init(&c);
    if(flags) r = mk_flags_parse(&c, flags, &d);
    if(!r) r = mk_args_parse(&c, argc - 1, argv + 1, &d);
    if(r) {
        fputs(mk_usage, stderr);
        mk_cmdline_free(&c);
        return 2;
    }
    if(c.help || c.version) {
        if(c.version) puts("SurfOS make 1.0");
        else {
            fputs(mk_usage, stdout);
            fputs(help, stdout);
        }
        mk_cmdline_free(&c);
        return 0;
    }
    self = self_name(argc > 0 && argv[0] ? argv[0] : "make");   /* before any -C */
    for(i = 0; i < c.dirs.n; i++) {
        if(chdir(c.dirs.v[i]) < 0) {
            fprintf(stderr, "make%s: *** %s: %s.  Stop.\n", level, c.dirs.v[i], strerror(errno));
            mk_cmdline_free(&c);
            return 2;
        }
    }
    cwd = getcwd(cwd_buf, sizeof(cwd_buf));
    announce = cwd && (c.print_dir > 0 || (!c.print_dir && !c.o.silent && (c.dirs.n || depth)));
    if(announce) printf("make%s: Entering directory '%s'\n", level, cwd);
    status = build(&c, &d, self, cwd, depth);
    if(announce) printf("make%s: Leaving directory '%s'\n", level, cwd);
    mk_cmdline_free(&c);
    if(fflush(stdout) == EOF && !status) status = 2;
    return status;
}
