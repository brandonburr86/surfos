/*
SurfOS user program: cpp
----------------------
File: main.c    Date: 11/22/26
----------------------
cpp [-P] [-I dir] [-D name[=value]] [-U name] [-x language] [-o out] [file]: the C preprocessor as a program.
It reads the file, or standard input when there is none or it is -, and writes the text the
compiler proper would read: macros replaced, #include files in place, with # 12 "file" lines
that say where the text is from (-P leaves them out).

All the work is cpp_run()'s (cpp.h); this file is the only one of the preprocessor that opens
anything. <name> is looked for in the -I folders and then in /initrd/include, or in the folder
SURFCC_INCLUDE names. The text goes to standard output, also when there were errors, so that one
can see how far it came; with -o it replaces the file only when all went well, and then as every
tool replaces a file (user/bin/saveutil.h). Status 0, 1 for errors in the source, 2 for trouble.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>
#include "../tc.h"
#include "../../bin/saveutil.h"

struct input {
    const char *name;                   /* the name standard input goes by, or NULL */
    struct tc_buf text;
};

/* A struct tc_files' load: standard input by its name, everything else from its file. */
static int load(void *ctx, const char *path, struct tc_buf *out) {
    struct input *in = ctx;

    if(in->name && !strcmp(path, in->name)) return tc_buf_put(out, in->text.p, in->text.len) ? -ENOMEM : 0;
    return tc_load_file(path, out, 0);
}

static int read_stdin(struct tc_buf *b) {
    long r;

    for(;;) {
        if(b->len > TC_FILE_MAX) {
            fprintf(stderr, "cpp: standard input: too large (%d MB at most)\n", (int)(TC_FILE_MAX >> 20));
            return -1;
        }
        if(tc_buf_reserve(b, 65536)) {
            fprintf(stderr, "cpp: out of memory\n");
            return -1;
        }
        r = (long)read(0, b->p + b->len, 65536);
        if(r < 0) {
            fprintf(stderr, "cpp: standard input: %s\n", strerror(errno));
            return -1;
        }
        if(r == 0) return 0;
        b->len += (size_t)r;
    }
}

/* The text into the file at path, which is replaced only once all of it is written. */
static int write_file(const char *path, const struct tc_buf *b) {
    struct su_save s;
    size_t done = 0;
    long w;
    int r;

    if(su_begin(&s, path) < 0) {
        su_say("cpp", &s, -1);
        return -1;
    }
    while(done < b->len) {
        w = (long)write(s.fd, b->p + done, b->len - done);
        if(w <= 0) {                                    /* 0 is no error of its own, and errno then says nothing */
            fprintf(stderr, "cpp: %s: %s\n", path, w < 0 ? strerror(errno) : "nothing more could be written");
            su_abort(&s);
            return -1;
        }
        done += (size_t)w;
    }
    r = su_commit(&s);
    if(r) {
        su_say("cpp", &s, r);
        return -1;
    }
    return 0;
}

static int write_stdout(const struct tc_buf *b) {
    if((b->len && fwrite(b->p, 1, b->len, stdout) != b->len) || fflush(stdout) == EOF) {
        fprintf(stderr, "cpp: standard output: %s\n", strerror(errno));
        return -1;
    }
    return 0;
}

static int usage(const char *why, const char *what) {
    if(why) fprintf(stderr, "cpp: %s%s%s\n", why, what ? ": " : "", what ? what : "");
    fprintf(stderr, "usage: cpp [-P] [-I dir] [-D name[=value]] [-U name] [-x assembler-with-cpp] [-o out] [file]\n");
    return 2;
}

int main(int argc, char **argv) {
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char **inc, **def, **undef, *sys[1], *path = NULL, *outpath = NULL, *a, *v;
    char date[32], clock[32];
    struct cpp_opts o;
    struct tc_files files;
    struct input in;
    struct tc_diag d;
    struct tc_buf out;
    struct tm *tm;
    time_t t;
    int i, ni = 0, nd = 0, nu = 0, no_markers = 0, assembler = 0, status;

    inc = tc_malloc((size_t)argc * sizeof(*inc));
    def = tc_malloc((size_t)argc * sizeof(*def));
    undef = tc_malloc((size_t)argc * sizeof(*undef));
    if(!inc || !def || !undef) {
        fprintf(stderr, "cpp: out of memory\n");
        return 2;
    }
    for(i = 1; i < argc; i++) {
        a = argv[i];
        if(a[0] != '-' || !a[1]) {
            if(path) return usage("one file at a time", a);
            path = a;
        } else if(!strcmp(a, "-P")) no_markers = 1;
        else if(a[1] == 'I' || a[1] == 'D' || a[1] == 'U' || a[1] == 'o' || a[1] == 'x') {
            v = a[2] ? a + 2 : i + 1 < argc ? argv[++i] : NULL;
            if(!v) return usage("this option needs something after it", a);
            if(a[1] == 'x') {                           /* GCC's spelling, so that what calls GCC's cpp can call this */
                if(!strcmp(v, "assembler-with-cpp")) assembler = 1;
                else if(!strcmp(v, "c")) assembler = 0;
                else return usage("-x takes c or assembler-with-cpp, not", v);
            } else if(a[1] == 'I') inc[ni++] = v;
            else if(a[1] == 'D') def[nd++] = v;
            else if(a[1] == 'U') undef[nu++] = v;
            else outpath = v;
        } else return usage("unknown option", a);
    }

    in.name = NULL;
    tc_buf_init(&in.text);
    if(!path || !strcmp(path, "-")) {
        if(read_stdin(&in.text)) return 2;
        in.name = path = "<stdin>";
    }
    files.load = load;
    files.ctx = &in;

    t = time(NULL);
    tm = localtime(&t);
    date[0] = clock[0] = 0;
    if(tm && tm->tm_mon >= 0 && tm->tm_mon < 12) {
        snprintf(date, sizeof(date), "%.3s %2d %d", months + 3 * tm->tm_mon, tm->tm_mday, 1900 + tm->tm_year);
        snprintf(clock, sizeof(clock), "%02d:%02d:%02d", tm->tm_hour, tm->tm_min, tm->tm_sec);
    }

    sys[0] = getenv("SURFCC_INCLUDE");
    if(!sys[0] || !sys[0][0]) sys[0] = "/initrd/include";
    memset(&o, 0, sizeof(o));
    o.files = &files;
    o.include_dirs = inc;
    o.n_include_dirs = ni;
    o.sys_dirs = sys;
    o.n_sys_dirs = 1;
    o.defines = def;
    o.n_defines = nd;
    o.undefs = undef;
    o.n_undefs = nu;
    o.no_markers = no_markers;
    o.assembler = assembler;
    o.date = date[0] ? date : NULL;
    o.time = clock[0] ? clock : NULL;

    tc_diag_stderr(&d, "cpp");
    tc_buf_init(&out);
    status = cpp_run(&o, path, &out, &d);
    if(status != 2) {
        if(!outpath) {
            if(write_stdout(&out)) status = 2;
        } else if(status == 0 && write_file(outpath, &out)) status = 2;
    }
    tc_buf_free(&out);
    tc_buf_free(&in.text);
    tc_free(inc);
    tc_free(def);
    tc_free(undef);
    return status;
}
