/*
SurfOS C toolchain: cc, the driver
----------------------
File: cc.h      Date: 11/22/26
----------------------
cc runs the toolchain's four stages in one process, each one's output the next one's input, in
memory: cpp_run(), cc1_run(), as_run() and ld_run() of ../tc.h. Nothing is written but what the
command line asks for, and no other program is started: a stick may be the only place to write,
and SurfOS has no /tmp.

driver.c is all of cc but its system calls. It reads a file, writes one, writes standard output
and says a line only through the struct cc_sys it is handed, so tests/host/test_driver.c runs
whole builds from files it keeps in memory, counts what is left allocated (nothing) and refuses
every allocation in turn. main.c is the program: the only file here that opens anything.
*/

#ifndef _CC_DRIVER_H
#define _CC_DRIVER_H

#include "../tc.h"

#define CC_LINK_MAX ((size_t)64 << 20)          /* an object or a library read whole */

struct cc_sys {
    void *ctx;
    /* path's bytes appended to out: 0, or a negative errno (-EFBIG past limit) with out as it was */
    int (*load)(void *ctx, const char *path, struct tc_buf *out, size_t limit);
    /* The file path becomes these bytes or stays as it was: 0, or -1 with the reason said.
       program: the file is one to run. */
    int (*save)(void *ctx, const char *path, const char *data, size_t len, int program);
    /* bytes to standard output (-E without -o): 0, or -1 with the reason said */
    int (*out)(void *ctx, const char *data, size_t len);
    /* what a stage has to say, as a struct tc_diag's say: file may be NULL, line 0 */
    void (*say)(void *ctx, int kind, const char *file, int line, const char *text);
    /* a line of cc's own, with no place in a source ("cc: hello.c: No such file"), as it is to be read */
    void (*msg)(void *ctx, const char *text);
    /* Are the two names one file by the system's own account, where it knows more than the names say (a link to
       it, both there)? 1 or 0. cc_run() compares the names itself, made whole against cc_env's cwd, and asks
       this besides. NULL where names are all there is: SurfOS has no links. */
    int (*same_file)(void *ctx, const char *a, const char *b);
    /* For tests, NULL in the program: called with what the compiler wrote for path, before the assembler reads
       it, and may put other text there. The only way to see what cc does when the assembler refuses the
       compiler's text, which no source should reach. */
    void (*compiled)(void *ctx, const char *path, struct tc_buf *text);
};

struct cc_env {
    const char *lib_dir;                        /* crt0.o, libsurf.a, libcc.a: /initrd/lib, or SURFCC_LIB */
    const char *include_dir;                    /* <stdio.h>: /initrd/include, or SURFCC_INCLUDE */
    const char *date, *time;                    /* __DATE__ and __TIME__ as struct cpp_opts has them, or NULL */
    const char *cwd;                            /* the working folder, from the root ("/hda1/src"): what a name
                                                   without a leading / is in, when an output is held against the
                                                   inputs. NULL: not known, and such names are compared as given */
};

/* The whole of a run of cc: argv[0] is the program's name and is not looked at. 0, 1 for errors
   in what was compiled or linked (each said), 2 for trouble: the command line, a file that cannot
   be read or written, memory, and a stage that refused another stage's output. */
int cc_run(int argc, char **argv, const struct cc_sys *sys, const struct cc_env *env);

#endif
