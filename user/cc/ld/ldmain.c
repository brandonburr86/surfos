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

So that a link line written for GNU's ld needs no change, what such a line carries for a static
i386 program and that is so here anyway is taken and means nothing new: -m elf_i386 (and
-melf_i386), -nostdlib, -static, --no-undefined, --no-gc-sections, and --start-group and
--end-group (libraries are searched again in any case). Every other option is refused by its
name, never taken for something else: -T with a script, -r, and any word this file does not
know. -e's name may be joined to it (-e_start) only when what follows is a name and nothing else.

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

/* 1 when the option is one whose value is the next word */
static int takes_value(const char *a) {
    return !strcmp(a, "-o") || !strcmp(a, "-e") || !strcmp(a, "-l") || !strcmp(a, "-m") || !strcmp(a, "-Ttext") ||
           !strcmp(a, "--entry") || !strcmp(a, "-entry");
}

/* 1 when s can be a symbol's name and nothing else: letters, digits, _ . $, and no digit first */
static int is_name(const char *s) {
    const char *p;

    if(!*s || (*s >= '0' && *s <= '9')) return 0;
    for(p = s; *p; p++)
        if(!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '_' || *p == '.' ||
             *p == '$')) return 0;
    return 1;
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
        if(!strcmp(argv[i], "-L")) {
            v = value(argc, argv, &i, "");
            if(!v) goto done;
            dirs[ndirs++] = (char *)v;
        }
        else if(!strncmp(argv[i], "-L", 2)) dirs[ndirs++] = argv[i] + 2;
        else if(takes_value(argv[i])) i++;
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
        /* the options that are whole words, before any that is a letter with its value joined on: "-export-dynamic"
           is no entry named "xport-dynamic" */
        else if(!strcmp(a, "-s") || !strcmp(a, "--strip-all")) o.strip = 1;
        else if(!strcmp(a, "--gc-sections")) o.gc_sections = 1;
        else if(!strcmp(a, "--no-gc-sections")) o.gc_sections = 0;
        else if(!strcmp(a, "-M") || !strcmp(a, "--print-map")) want_map = 1;
        else if(!strcmp(a, "-nostdlib") || !strcmp(a, "-static") || !strcmp(a, "--no-undefined") ||
                !strcmp(a, "--start-group") || !strcmp(a, "--end-group") || !strcmp(a, "-(") || !strcmp(a, "-)") ||
                !strcmp(a, "-melf_i386")) ;             /* what a link line for GNU's ld carries, and is so here anyway */
        else if(!strcmp(a, "-r") || !strcmp(a, "--relocatable")) {
            fprintf(stderr, "ld: %s: objects are not joined into an object here; ar makes a library of them\n", a);
            goto done;
        }
        else if(!strcmp(a, "-e") || !strcmp(a, "--entry") || !strcmp(a, "-entry")) {
            o.entry = value(argc, argv, &i, "");
            if(!o.entry) goto done;
        }
        else if(!strncmp(a, "--entry=", 8)) o.entry = a + 8;
        else if(!strncmp(a, "-entry=", 7)) o.entry = a + 7;
        else if(!strcmp(a, "-m")) {
            v = value(argc, argv, &i, "");
            if(!v) goto done;
            if(strcmp(v, "elf_i386")) {
                fprintf(stderr, "ld: -m %s: only elf_i386\n", v);
                goto done;
            }
        }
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
            fprintf(stderr, "ld: %s: there are no linker scripts; every program has the layout of user/user.ld\n", a);
            goto done;
        }
        else if(!strncmp(a, "--", 2) || !strcmp(a, "-omagic") || !strncmp(a, "-oformat", 8)) {
            fprintf(stderr, "ld: unknown option %s\n", a);
            usage();
            goto done;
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
        else if(a[1] == 'e' && is_name(a + 2)) o.entry = a + 2;         /* -e_start: a name and nothing else */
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
