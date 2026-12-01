/*
SurfOS C toolchain: cc, the driver
----------------------
File: driver.c  Date: 11/22/26
----------------------
    cc [-c] [-S] [-E] [-o out] [-I dir] [-D name[=value]] [-U name] [-L dir] [-l name] [-s] [-w]
       [-Wall] [-O...] [-g] file...

All of cc but its system calls (cc.h). A file is taken by its ending:

    .c      C: preprocessed, compiled, assembled
    .i      C that is preprocessed already: compiled, assembled
    .S      assembly for the preprocessor (__ASSEMBLER__ is defined, # a comment goes through): preprocessed, assembled
    .s      assembly: assembled
    .o .a   an object, a library: linked

FAT's names ignore case, so .C .I .O and .A are taken as the small letters; .s and .S are the two
that mean different things, and are told apart as they are written. Any other ending is refused.

-E stops after the preprocessor (standard output, or -o), -S after the compiler (file.s), -c after
the assembler (file.o); without them the objects are linked into a.out, or -o: crt0.o first, then
the files in their order, then the -l libraries, libsurf.a and libcc.a, and only what the program
reaches is kept (--gc-sections). What a stage makes for the next one stays in memory; the one
file a link writes is the program.

Each file goes through its stages by itself, and what one stage wrote is freed as soon as the
next has read it, so the memory a build needs follows its largest file and, at the link, the
objects and libraries together. A file with errors does not stop the others (their errors are
wanted too), but nothing is linked then. Trouble (status 2) stops the run where it is.

What a stage says goes on as it is, with one exception: when the assembler refuses what the
compiler wrote, the line it names is a line of text nobody can see, and the fault is the
toolchain's, not the program's. That is said so, against the source's name, and is trouble.
*/

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include "cc.h"

enum { K_C, K_I, K_ASM, K_ASMCPP, K_OBJ, K_LIB };       /* K_LIB: -l name, looked for at the link */
enum { M_LINK, M_OBJ, M_ASM, M_CPP };                   /* where a run stops: later means earlier */

struct input {
    const char *path;           /* as it was given; K_LIB: the name after -l */
    int kind;
    char *target;               /* the file this one is made into when -o names none, or NULL */
    char *found;                /* K_LIB: where the library was found */
    struct tc_buf obj;          /* at the link: the object or the library */
};

struct cc {
    const struct cc_sys *sys;
    const struct cc_env *env;
    struct input *in;
    const char **inc, **def, **undef, **libdirs;
    int n_in, n_inc, n_def, n_undef, n_libdirs;
    const char *output;
    int mode, strip, quiet, warn_all;
    const char *main_path;              /* the file cpp is preprocessing, served from memory */
    const struct tc_buf *main_text;
};

/* what a stage says, on its way out */
struct relay {
    struct cc *c;
    const char *src;            /* the file being built */
    int generated;              /* the assembler is reading what the compiler wrote */
};

#define MSG_MAX  768            /* a line of cc's own is at most this long */
#define MSG_TAIL 256            /* and when it is cut, this much of its end stays: the reason */

/* is this byte inside a UTF-8 character, after its first byte? */
static int inside(char ch) {
    return ((unsigned char)ch & 0xc0) == 0x80;
}

/* A line of cc's own: "cc: " and the text. Most are "name: why", and a name may be as long as the command line
   lets it be. One that does not fit is cut in its middle, where the name is, with "..." there: the reason at the
   end is what the reader needs, and what is left of the name still starts as the name does. Neither cut falls
   inside a UTF-8 character (the console draws what it is given), as tc_vsay() cuts. */
static void msgf(struct cc *c, const char *fmt, ...) {
    char full[4096], text[MSG_MAX];
    size_t n, head, tail;
    va_list ap;
    int r;

    strcpy(full, "cc: ");
    va_start(ap, fmt);
    r = vsnprintf(full + 4, sizeof(full) - 4, fmt, ap);
    va_end(ap);
    if(r < 0) strcpy(full + 4, "(a message that could not be formatted)");
    n = strlen(full);
    if(n < sizeof(text)) {
        c->sys->msg(c->sys->ctx, full);
        return;
    }
    head = sizeof(text) - 1 - 3 - MSG_TAIL;
    while(head > 0 && inside(full[head])) head--;
    tail = n - MSG_TAIL;
    while(tail < n && inside(full[tail])) tail++;
    if(r >= 0 && (size_t)r >= sizeof(full) - 4) tail = n;       /* longer than full: its end was never written */
    memcpy(text, full, head);
    strcpy(text + head, "...");
    strcpy(text + head + 3, full + tail);
    c->sys->msg(c->sys->ctx, text);
}

/* (rootfs/man/cc.txt has the same words under SYNOPSIS; tests/host/driver/tool.py holds the two together) */
static int usage(struct cc *c) {
    c->sys->msg(c->sys->ctx, "usage: cc [-c] [-S] [-E] [-o out] [-I dir] [-D name[=value]] [-U name] [-L dir] "
                             "[-l name] [-s] [-w] [-Wall] [-O...] [-g] file...");
    return 2;
}

static int no_memory(struct cc *c) {
    msgf(c, "out of memory");
    return 2;
}

static const char *why(int r) {
    if(r == -EFBIG) return "the file is too large";
    if(r == -ENOMEM) return "out of memory";
    return strerror(-r);
}

static void relay_say(void *ctx, int kind, const char *file, int line, const char *text) {
    struct relay *r = ctx;
    const struct cc_sys *sys = r->c->sys;
    char own[640];

    if(r->generated && (kind == TC_ERROR || kind == TC_WARNING)) {
        snprintf(own, sizeof(own), "the assembler %s line %d of what the compiler wrote for this file "
                                   "(a fault of cc's, not of the program): %.400s",
                 kind == TC_ERROR ? "refused" : "warns about", line, text);
        sys->say(sys->ctx, kind, r->src, 0, own);
        return;
    }
    sys->say(sys->ctx, kind, file, line, text);          /* a note ("too many errors") and memory: as they are */
}

static void relay_init(struct tc_diag *d, struct relay *r, struct cc *c, const char *src, int generated) {
    r->c = c;
    r->src = src;
    r->generated = generated;
    memset(d, 0, sizeof(*d));
    d->say = relay_say;
    d->ctx = r;
    d->quiet_warnings = c->quiet;
}

/* A struct tc_files' load: the file on the command line from the copy cc read, every other from its file. */
static int serve(void *ctx, const char *path, struct tc_buf *out) {
    struct cc *c = ctx;

    if(c->main_path && !strcmp(path, c->main_path))
        return tc_buf_put(out, c->main_text->p, c->main_text->len) ? -ENOMEM : 0;
    return c->sys->load(c->sys->ctx, path, out, TC_FILE_MAX);
}

static int lower(int ch) {
    return ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch;
}

/* the same name, as FAT sees names */
static int same_name(const char *a, const char *b) {
    while(*a && lower((unsigned char)*a) == lower((unsigned char)*b)) a++, b++;
    return !*a && !*b;
}

/* A file's whole name: path made absolute against the working folder, with no "." or ".." and no doubled slash
   left in it, so that every spelling of one file gives one name ("./x.c", "sub/../x.c", "/hda1/src/x.c"). Where
   the working folder is not known (cwd NULL), a name without a leading / stays without one and a ".." that leads
   out of it stays: such names are still told from one another, only not from one that begins with /. NULL: no
   memory. */
static char *whole_name(const char *cwd, const char *path) {
    size_t n = strlen(path) + 2, o = 0, floor = 0, k;
    char *s, *p, *end;
    int rooted, dots;

    if(path[0] != '/' && cwd) n += strlen(cwd) + 1;
    s = tc_malloc(n);
    if(!s) return NULL;
    if(path[0] != '/' && cwd) snprintf(s, n, "%s/%s", cwd, path);
    else strcpy(s, path);
    rooted = s[0] == '/';
    for(p = s; *p; p = end) {                   /* each name is written at or before where it was read */
        while(*p == '/') p++;
        for(end = p; *end && *end != '/'; end++) { }
        k = (size_t)(end - p);
        dots = k == 2 && p[0] == '.' && p[1] == '.';
        if(k == 0 || (k == 1 && p[0] == '.')) continue;
        if(dots && (rooted || o > floor)) {     /* the name before it goes, with its slash; above / there is none */
            while(o > floor && s[o - 1] != '/') o--;
            if(o > floor) o--;
            continue;
        }
        if(rooted || o > 0) s[o++] = '/';
        memmove(s + o, p, k);
        o += k;
        if(dots) floor = o;                     /* a ".." that leads out of an unknown folder: nothing takes it back */
    }
    if(o == 0) s[o++] = rooted ? '/' : '.';
    s[o] = 0;
    return s;
}

/* Are the two names one file? 1, 0, or -1 for no memory. By their whole names, compared as FAT compares names
   (on every host: what is refused on a stick is refused on the Mac too, so a makefile does not learn the
   difference there); and where the system knows more than names do (a link), by what it says. */
static int one_file(struct cc *c, const char *a, const char *b) {
    char *wa = whole_name(c->env->cwd, a), *wb = whole_name(c->env->cwd, b);
    int r = !wa || !wb ? -1 : same_name(wa, wb);

    tc_free(wa);
    tc_free(wb);
    if(r == 0 && c->sys->same_file && c->sys->same_file(c->sys->ctx, a, b)) r = 1;
    return r;
}

/* what -D and -U name: an identifier, and for -D its parameters in parentheses after it (cpp's own rule, held
   here so that a wrong one is said once, as a wrong command line, and not once for every file) */
static int is_name(const char *s, size_t n, int params) {
    size_t i = 0;

    if(n == 0 || !((s[0] >= 'a' && s[0] <= 'z') || (s[0] >= 'A' && s[0] <= 'Z') || s[0] == '_')) return 0;
    while(i < n && ((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z') || (s[i] >= '0' && s[i] <= '9') ||
                    s[i] == '_')) i++;
    if(i == n) return 1;
    if(!params || s[i] != '(' || s[n - 1] != ')') return 0;
    for(i++; i < n - 1; i++)
        if(!((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z') || (s[i] >= '0' && s[i] <= '9') ||
             s[i] == '_' || s[i] == ',' || s[i] == '.' || s[i] == ' ' || s[i] == '\t')) return 0;
    return 1;
}

static int kind_of(const char *path) {
    const char *dot = strrchr(path, '.'), *slash = strrchr(path, '/');

    if(!dot || dot == path || (slash && dot <= slash + 1) || !dot[1] || dot[2]) return -1;
    switch(dot[1]) {
    case 'c': case 'C': return K_C;
    case 'i': case 'I': return K_I;
    case 's': return K_ASM;
    case 'S': return K_ASMCPP;
    case 'o': case 'O': case 'a': case 'A': return K_OBJ;
    }
    return -1;
}

/* does a file of this kind make a file in this mode, and with which ending? 0: none */
static int ending_for(int kind, int mode) {
    if(kind == K_OBJ || kind == K_LIB) return 0;
    if(mode == M_OBJ) return 'o';
    if(mode == M_ASM) return kind == K_ASM ? 0 : 's';
    if(mode == M_CPP) return kind == K_C ? 'i' : kind == K_ASMCPP ? 's' : 0;
    return 0;
}

/* dir/file.x for the path and the ending: the file's own name with another letter, in this folder */
static char *target_name(const char *path, int ending) {
    const char *base = strrchr(path, '/');
    size_t n;
    char *s;

    base = base ? base + 1 : path;
    n = strlen(base);
    s = tc_strdup(base);
    if(s) s[n - 1] = (char)ending;              /* kind_of() saw the dot and one letter */
    return s;
}

static char *join(const char *dir, const char *a, const char *b, const char *c) {
    size_t n = strlen(dir) + 1 + strlen(a) + strlen(b) + strlen(c) + 1;
    char *s = tc_malloc(n);

    if(s) snprintf(s, n, "%s/%s%s%s", dir, a, b, c);
    return s;
}

/* an option's value, joined to it or the next word: -Idir, -I dir */
static const char *value(struct cc *c, int argc, char **argv, int *i) {
    const char *a = argv[*i];

    if(a[2]) return a + 2;
    if(*i + 1 < argc) return argv[++*i];
    msgf(c, "%s needs something after it", a);
    return NULL;
}

/* The command line into c: 0, or 2 (said). */
static int parse(struct cc *c, int argc, char **argv) {
    const char *a, *v;
    int i, k;

    for(i = 1; i < argc; i++) {
        a = argv[i];
        if(a[0] != '-' || !a[1]) {
            k = kind_of(a);
            if(k < 0) {
                msgf(c, "%s: cc takes files that end in .c .i .s .S .o or .a", a);
                return 2;
            }
            c->in[c->n_in].path = a;
            c->in[c->n_in++].kind = k;
        }
        else if(!strcmp(a, "-c")) { if(c->mode < M_OBJ) c->mode = M_OBJ; }
        else if(!strcmp(a, "-S")) { if(c->mode < M_ASM) c->mode = M_ASM; }
        else if(!strcmp(a, "-E")) c->mode = M_CPP;
        else if(!strcmp(a, "-s")) c->strip = 1;
        else if(!strcmp(a, "-w")) c->quiet = 1;
        else if(!strcmp(a, "-Wall")) c->warn_all = 1;
        else if(a[1] == 'o' || a[1] == 'I' || a[1] == 'D' || a[1] == 'U' || a[1] == 'L' || a[1] == 'l') {
            v = value(c, argc, argv, &i);
            if(!v) return usage(c);
            if(!*v) {
                msgf(c, "-%c needs something after it", a[1]);
                return usage(c);
            }
            switch(a[1]) {
            case 'o':
                if(!strcmp(v, "-")) {           /* in every mode: only -E with no -o writes standard output */
                    msgf(c, "-o -: -o names a file; cc -E without -o writes to standard output");
                    return 2;
                }
                c->output = v;
                break;
            case 'I': c->inc[c->n_inc++] = v; break;
            case 'D':
                if(!is_name(v, strchr(v, '=') ? (size_t)(strchr(v, '=') - v) : strlen(v), 1)) {
                    msgf(c, "-D %s: what is defined must be a name", v);
                    return 2;
                }
                c->def[c->n_def++] = v;
                break;
            case 'U':
                if(!is_name(v, strlen(v), 0)) {
                    msgf(c, "-U %s: what is undefined must be a name", v);
                    return 2;
                }
                c->undef[c->n_undef++] = v;
                break;
            case 'L': c->libdirs[c->n_libdirs++] = v; break;
            default:
                c->in[c->n_in].path = v;
                c->in[c->n_in++].kind = K_LIB;
            }
        }
        else if(a[1] == 'O' || a[1] == 'g') ;   /* taken, and nothing said: there is no optimiser to steer and no
                                                   debug information to write, and every makefile has both (11/30/26:
                                                   a line for each -g was 298 lines in a build of SurfOS's programs) */
        else {
            msgf(c, "unknown option %s", a);
            return usage(c);
        }
    }
    return 0;
}

/* What the run will write, held against what it reads before anything is done: 0, or 2 (said). Files are
   compared, not spellings (one_file()): cc -S ./boot.S and cc -c keep.c -o ../src/keep.c are refused as cc -S
   boot.S and cc -c keep.c -o keep.c are. Every file on the command line counts, also one the mode leaves alone.
   What a -l names is found only at the link, and is held against the program there. */
static int plan(struct cc *c) {
    const char *out, *other;
    int i, j, e, r, files = 0, made = 0;

    for(i = 0; i < c->n_in; i++) {
        if(c->in[i].kind != K_LIB) files++;
        e = ending_for(c->in[i].kind, c->mode);
        if(!e) continue;
        made++;
        if(c->mode == M_CPP || c->output) continue;             /* -E writes standard output when -o names nothing */
        c->in[i].target = target_name(c->in[i].path, e);
        if(!c->in[i].target) return no_memory(c);
    }
    if(!files) {
        msgf(c, "no file to build");
        return usage(c);
    }
    if(c->mode != M_LINK && c->output && made > 1) {
        msgf(c, "-o %s: with -c, -S or -E it names what one file is made into, and here are %d", c->output, made);
        return 2;
    }
    for(i = 0; i < c->n_in; i++) {
        out = c->mode == M_LINK ? (c->output ? c->output : "a.out") : c->in[i].target ? c->in[i].target :
              ending_for(c->in[i].kind, c->mode) ? c->output : NULL;
        if(!out) continue;
        for(j = 0; j < c->n_in; j++) {
            other = c->in[j].path;
            r = c->in[j].kind != K_LIB ? one_file(c, out, other) : 0;
            if(r < 0) return no_memory(c);
            if(r) {
                msgf(c, "%s: it would be written over %s, which is read", out, other);
                return 2;
            }
            if(c->mode != M_LINK && j < i && c->in[j].target && c->in[i].target &&
               same_name(c->in[j].target, c->in[i].target)) {
                msgf(c, "%s: it would be made twice, from %s and from %s", out, other, c->in[i].path);
                return 2;
            }
        }
        if(c->mode == M_LINK) break;                            /* one output, held against every input once */
    }
    return 0;
}

/* A stage's result into its file, or standard output: 0, or 2 (said by the system's side). */
static int emit(struct cc *c, const struct input *in, const struct tc_buf *b) {
    const char *path = c->output ? c->output : in->target;

    if(!path) return c->sys->out(c->sys->ctx, b->p ? b->p : "", b->len) ? 2 : 0;
    return c->sys->save(c->sys->ctx, path, b->p ? b->p : "", b->len, 0) ? 2 : 0;
}

/* One file through the stages the mode asks of it: 0, 1 or 2. At a link its object stays in in->obj. */
static int build(struct cc *c, struct input *in) {
    const char *sys_dirs[1];
    struct tc_buf text, next, *cur = &text, *nxt = &next, *t;
    struct tc_files files;
    struct cpp_opts po;
    struct cc1_opts co;
    struct as_opts ao;
    struct tc_diag d;
    struct relay r;
    int status = 0, kind = in->kind, generated = 0;

    if(!ending_for(kind, c->mode) && c->mode != M_LINK) {
        if(kind != K_LIB)
            msgf(c, "%s: left as it is: %s", in->path, c->mode == M_OBJ ? "nothing is linked with -c" :
                 c->mode == M_ASM ? "-S has nothing to do for it" : "-E preprocesses .c and .S files");
        return 0;
    }
    if(kind == K_LIB) return 0;                                 /* looked for at the link */
    if(kind == K_OBJ) {
        status = c->sys->load(c->sys->ctx, in->path, &in->obj, CC_LINK_MAX);
        if(status) {
            msgf(c, "%s: %s", in->path, why(status));
            return 2;
        }
        return 0;
    }

    tc_buf_init(&text);
    tc_buf_init(&next);
    status = c->sys->load(c->sys->ctx, in->path, &text, TC_FILE_MAX);
    if(status) {
        msgf(c, "%s: %s", in->path, why(status));
        status = 2;
        goto done;
    }

    if(kind == K_C || kind == K_ASMCPP) {
        sys_dirs[0] = c->env->include_dir;
        files.load = serve;
        files.ctx = c;
        memset(&po, 0, sizeof(po));
        po.files = &files;
        po.include_dirs = c->inc;
        po.n_include_dirs = c->n_inc;
        po.sys_dirs = sys_dirs;
        po.n_sys_dirs = 1;
        po.defines = c->def;
        po.n_defines = c->n_def;
        po.undefs = c->undef;
        po.n_undefs = c->n_undef;
        po.date = c->env->date;
        po.time = c->env->time;
        po.assembler = kind == K_ASMCPP;                        /* # a comment, don't: the assembler's, not cpp's */
        c->main_path = in->path;
        c->main_text = cur;
        relay_init(&d, &r, c, in->path, 0);
        status = cpp_run(&po, in->path, nxt, &d);
        c->main_path = NULL;
        if(status) goto done;
        tc_buf_free(cur);
        t = cur, cur = nxt, nxt = t;
        if(c->mode == M_CPP) {
            status = emit(c, in, cur);
            goto done;
        }
    }

    if(kind == K_C || kind == K_I) {
        memset(&co, 0, sizeof(co));
        co.name = in->path;
        co.warn_all = c->warn_all;
        relay_init(&d, &r, c, in->path, 0);
        status = cc1_run(&co, cur->p ? cur->p : "", cur->len, nxt, &d);
        if(status) goto done;
        tc_buf_free(cur);
        t = cur, cur = nxt, nxt = t;
        generated = 1;
    }
    if(c->mode == M_ASM) {
        status = emit(c, in, cur);
        goto done;
    }

    if(generated && c->sys->compiled) c->sys->compiled(c->sys->ctx, in->path, cur);     /* a test's own text */
    memset(&ao, 0, sizeof(ao));
    ao.name = in->path;
    relay_init(&d, &r, c, in->path, generated);
    status = as_run(&ao, cur->p ? cur->p : "", cur->len, nxt, &d);
    if(status) {
        if(generated) status = 2;                               /* the toolchain's fault, said so by the relay */
        goto done;
    }
    tc_buf_free(cur);
    t = cur, cur = nxt, nxt = t;
    if(c->mode == M_OBJ) {
        status = emit(c, in, cur);
        goto done;
    }
    in->obj = *cur;                                             /* the link's now, freed with the inputs */
    tc_buf_init(cur);

done:
    tc_buf_free(&text);
    tc_buf_free(&next);
    return status;
}

/* lib<name>.a from the first folder that has it, into in->obj: 0, or 2 (said) */
static int find_library(struct cc *c, struct input *in) {
    const char *dir;
    int i, r;

    for(i = 0; i <= c->n_libdirs; i++) {
        dir = i < c->n_libdirs ? c->libdirs[i] : c->env->lib_dir;
        tc_free(in->found);
        in->found = join(dir, "lib", in->path, ".a");
        if(!in->found) return no_memory(c);
        r = c->sys->load(c->sys->ctx, in->found, &in->obj, CC_LINK_MAX);
        if(!r) return 0;
        if(r != -ENOENT && r != -ENOTDIR) {      /* (-L naming a file is a folder that is not there) */
            msgf(c, "%s: %s", in->found, why(r));
            return 2;
        }
    }
    msgf(c, "-l%s: there is no lib%s.a in the -L folders or in %s", in->path, in->path, c->env->lib_dir);
    return 2;
}

/* The objects into the program: 0, 1 or 2. */
static int link_all(struct cc *c) {
    static const char *const std_name[3] = { "crt0.o", "libsurf.a", "libcc.a" };
    struct tc_buf std[3], out;
    char *std_path[3] = { NULL, NULL, NULL };
    struct ld_input *li;
    struct ld_opts lo;
    struct tc_diag d;
    struct relay r;
    const char *program = c->output ? c->output : "a.out", *name;
    int i, n = 0, pass, status = 0;

    tc_buf_init(&out);
    for(i = 0; i < 3; i++) tc_buf_init(&std[i]);
    li = tc_malloc(((size_t)c->n_in + 3) * sizeof(*li));
    if(!li) {
        status = no_memory(c);
        goto done;
    }
    for(i = 0; i < 3 && !status; i++) {
        std_path[i] = join(c->env->lib_dir, std_name[i], "", "");
        if(!std_path[i]) status = no_memory(c);
        else {
            status = c->sys->load(c->sys->ctx, std_path[i], &std[i], CC_LINK_MAX);
            if(status) {
                msgf(c, "%s: %s (what every program is linked with; SURFCC_LIB names another folder)",
                     std_path[i], why(status));
                status = 2;
            }
        }
    }
    for(i = 0; i < c->n_in && !status; i++)
        if(c->in[i].kind == K_LIB) status = find_library(c, &c->in[i]);
    for(i = 0; i < c->n_in + 3 && !status; i++) {               /* the program is none of the libraries it is made of */
        name = i < 3 ? std_path[i] : c->in[i - 3].kind == K_LIB ? c->in[i - 3].found : NULL;
        pass = name ? one_file(c, program, name) : 0;
        if(pass < 0) status = no_memory(c);
        else if(pass) {
            msgf(c, "%s: it would be written over %s, which is read", program, name);
            status = 2;
        }
    }
    if(status) goto done;

    li[n].name = std_path[0];
    li[n].data = std[0].p;
    li[n++].len = std[0].len;
    for(pass = 0; pass < 2; pass++)                             /* the files in their order, then the -l libraries */
        for(i = 0; i < c->n_in; i++) {
            if((c->in[i].kind == K_LIB) != pass) continue;
            li[n].name = pass ? c->in[i].found : c->in[i].path;
            li[n].data = c->in[i].obj.p;
            li[n++].len = c->in[i].obj.len;
        }
    for(i = 1; i < 3; i++) {
        li[n].name = std_path[i];
        li[n].data = std[i].p;
        li[n++].len = std[i].len;
    }

    memset(&lo, 0, sizeof(lo));
    lo.gc_sections = 1;
    lo.strip = c->strip;
    relay_init(&d, &r, c, NULL, 0);
    status = ld_run(&lo, li, n, &out, &d);
    if(!status && c->sys->save(c->sys->ctx, program, out.p ? out.p : "", out.len, 1)) status = 2;

done:
    tc_buf_free(&out);
    for(i = 0; i < 3; i++) {
        tc_buf_free(&std[i]);
        tc_free(std_path[i]);
    }
    tc_free(li);
    return status;
}

int cc_run(int argc, char **argv, const struct cc_sys *sys, const struct cc_env *env) {
    struct cc c;
    size_t words = (size_t)(argc > 0 ? argc : 0) + 1;
    int i, s, status;

    memset(&c, 0, sizeof(c));
    c.sys = sys;
    c.env = env;
    c.in = tc_malloc(words * sizeof(*c.in));
    c.inc = tc_malloc(words * sizeof(*c.inc));
    c.def = tc_malloc(words * sizeof(*c.def));
    c.undef = tc_malloc(words * sizeof(*c.undef));
    c.libdirs = tc_malloc(words * sizeof(*c.libdirs));
    if(c.in)
        for(i = 0; i < (int)words; i++) {
            c.in[i].path = NULL;
            c.in[i].kind = K_OBJ;
            c.in[i].target = c.in[i].found = NULL;
            tc_buf_init(&c.in[i].obj);
        }
    if(!c.in || !c.inc || !c.def || !c.undef || !c.libdirs) {
        status = no_memory(&c);
        goto done;
    }

    status = parse(&c, argc, argv);
    if(!status) status = plan(&c);
    if(status) goto done;

    for(i = 0; i < c.n_in && status < 2; i++) {
        s = build(&c, &c.in[i]);
        if(s > status) status = s;
    }
    if(!status && c.mode == M_LINK) status = link_all(&c);

done:
    if(c.in)
        for(i = 0; i < (int)words; i++) {
            tc_free(c.in[i].target);
            tc_free(c.in[i].found);
            tc_buf_free(&c.in[i].obj);
        }
    tc_free(c.in);
    tc_free(c.inc);
    tc_free(c.def);
    tc_free(c.undef);
    tc_free(c.libdirs);
    return status;
}
