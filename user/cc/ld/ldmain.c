/*
SurfOS user program: ld
----------------------
File: ldmain.c  Date: 11/22/26
----------------------
ld [-o file] [-e symbol] [-s] [--gc-sections] [-Ttext address] [-M] [-L dir]... file... [-l name]...

The linker of the C toolchain as a program: it reads the objects and archives whole, hands them
to ld_run() (link.c), and writes the program beside its name and renames it into place, so a
link that fails leaves the last good program (ldio.h). The layout is the one every SurfOS
program has (user/user.ld); there are no linker scripts, no shared libraries and no -r.

-l name is lib<name>.a in the -L folders, in their order, and then in /initrd/lib on SurfOS. It
is read where it stands among the files, but its place does not matter: libraries are searched
again until nothing more is taken from them.

So that a makefile written for GNU's ld needs no change, -m elf_i386, -nostdlib, -static and
--no-gc-sections are taken and mean nothing new. -T with a script is refused: this layout is
the only one.

Status 0, 1 when the link fails for what is in the files, 2 for a file that cannot be read or
written, memory, or the command line.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "../tc.h"
#include "ldelf.h"
#include "ldio.h"

static int usage(void) {
    fprintf(stderr, "usage: ld [-o file] [-e symbol] [-s] [--gc-sections] [-Ttext address] [-M] [-L dir]... "
                    "file... [-l name]...\n");
    return 2;
}

/* the value of an option that may be joined to it or be the next word: "-ofile", "-o file" */
static const char *value(int argc, char **argv, int *i, const char *joined) {
    if(*joined) return joined;
    if(*i + 1 < argc) return argv[++*i];
    fprintf(stderr, "ld: %s needs a value\n", argv[*i]);
    return NULL;
}

/* lib<name>.a from the first folder that has it: 0, or -1 (said) */
static int load_library(const char *name, char **dirs, int ndirs, struct tc_buf *b, char *path, size_t size) {
    int i, r;

    for(i = 0; i < ndirs; i++) {
        if(snprintf(path, size, "%s/lib%s.a", dirs[i], name) >= (int)size) continue;
        r = tc_load_file(path, b, LD_INPUT_MAX);
        if(!r) return 0;
        if(r != -ENOENT) {
            fprintf(stderr, "ld: %s: %s\n", path, strerror(-r));
            return -1;
        }
    }
    fprintf(stderr, "ld: cannot find -l%s (lib%s.a in the -L folders)\n", name, name);
    return -1;
}

int main(int argc, char **argv) {
    struct ld_opts o;
    struct ld_input *in;
    struct tc_buf *bufs, out, map;
    struct tc_diag d;
    char **dirs, *end, *names;
    const char *output = "a.out", *v;
    int i, n = 0, ndirs = 0, status = 2, want_map = 0;

    memset(&o, 0, sizeof(o));
    tc_buf_init(&out);
    tc_buf_init(&map);
    in = tc_malloc((size_t)(argc + 1) * sizeof(*in));
    bufs = tc_malloc((size_t)(argc + 1) * sizeof(*bufs));
    dirs = tc_malloc((size_t)(argc + 2) * sizeof(*dirs));
    names = tc_malloc((size_t)(argc + 1) * 300);                /* a library's path, 300 characters each */
    if(!in || !bufs || !dirs || !names) {
        fprintf(stderr, "ld: out of memory\n");
        goto done;
    }

    /* the folders first: -L after a -l still counts, as with GNU's */
    for(i = 1; i < argc; i++) {
        if(!strncmp(argv[i], "-L", 2)) {
            v = value(argc, argv, &i, argv[i] + 2);
            if(!v) goto done;
            dirs[ndirs++] = (char *)v;
        }
        else if(!strcmp(argv[i], "-o") || !strcmp(argv[i], "-e") || !strcmp(argv[i], "-l") || !strcmp(argv[i], "-m") ||
                !strcmp(argv[i], "-Ttext") || !strcmp(argv[i], "-T") || !strcmp(argv[i], "--entry")) i++;
    }
#ifndef TC_HOST
    dirs[ndirs++] = "/initrd/lib";
#endif

    for(i = 1; i < argc; i++) {
        const char *a = argv[i];

        if(a[0] != '-' || !a[1]) {
            tc_buf_init(&bufs[n]);
            if(io_load("ld", a, &bufs[n], LD_INPUT_MAX)) { n++; goto done; }
            in[n].name = a;
            in[n].data = bufs[n].p;
            in[n].len = bufs[n].len;
            n++;
        }
        else if(!strncmp(a, "-l", 2)) {
            char *path = names + (size_t)n * 300;

            v = value(argc, argv, &i, a + 2);
            if(!v) goto done;
            tc_buf_init(&bufs[n]);
            if(load_library(v, dirs, ndirs, &bufs[n], path, 300)) { n++; goto done; }
            in[n].name = path;
            in[n].data = bufs[n].p;
            in[n].len = bufs[n].len;
            n++;
        }
        else if(!strncmp(a, "-L", 2)) { if(!a[2]) i++; }
        else if(!strncmp(a, "-o", 2)) {
            output = value(argc, argv, &i, a + 2);
            if(!output) goto done;
        }
        else if(!strcmp(a, "--entry")) {
            o.entry = value(argc, argv, &i, "");
            if(!o.entry) goto done;
        }
        else if(!strncmp(a, "--entry=", 8)) o.entry = a + 8;
        else if(a[1] == 'e') {
            o.entry = value(argc, argv, &i, a + 2);
            if(!o.entry) goto done;
        }
        else if(!strcmp(a, "-s") || !strcmp(a, "--strip-all")) o.strip = 1;
        else if(!strcmp(a, "--gc-sections")) o.gc_sections = 1;
        else if(!strcmp(a, "--no-gc-sections")) o.gc_sections = 0;
        else if(!strcmp(a, "-M") || !strcmp(a, "--print-map")) want_map = 1;
        else if(!strncmp(a, "-Ttext", 6) && (!a[6] || a[6] == '=')) {
            v = value(argc, argv, &i, a[6] ? a + 7 : "");
            if(!v) goto done;
            errno = 0;
            o.base = strtoul(v, &end, 0);
            if(!*v || *end || errno || !o.base) {
                fprintf(stderr, "ld: -Ttext: '%s' is no address\n", v);
                goto done;
            }
        }
        else if(!strncmp(a, "-T", 2)) {
            fprintf(stderr, "ld: -T: there are no linker scripts; every program has the layout of user/user.ld\n");
            goto done;
        }
        else if(!strcmp(a, "-m")) {
            v = value(argc, argv, &i, "");
            if(!v) goto done;
            if(strcmp(v, "elf_i386")) {
                fprintf(stderr, "ld: -m %s: only elf_i386\n", v);
                goto done;
            }
        }
        else if(!strcmp(a, "-nostdlib") || !strcmp(a, "-static")) ;
        else if(!strcmp(a, "-r") || !strcmp(a, "--relocatable")) {
            fprintf(stderr, "ld: -r: objects are not joined into an object here; ar makes a library of them\n");
            goto done;
        }
        else {
            fprintf(stderr, "ld: unknown option %s\n", a);
            usage();
            goto done;
        }
    }
    if(!n) {
        usage();
        goto done;
    }
    if(want_map) o.map = &map;
    tc_diag_stderr(&d, "ld");
    status = ld_run(&o, in, n, &out, &d);
    if(!status && io_save("ld", output, out.p, out.len, 1)) status = 2;
    if(!status && want_map && io_stdout("ld", map.p, map.len)) status = 2;

done:
    if(bufs) for(i = 0; i < n; i++) tc_buf_free(&bufs[i]);
    tc_buf_free(&out);
    tc_buf_free(&map);
    tc_free(in);
    tc_free(bufs);
    tc_free(dirs);
    tc_free(names);
    return status;
}
