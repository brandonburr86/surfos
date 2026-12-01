/*
SurfOS user program: cc
----------------------
File: main.c    Date: 11/22/26
----------------------
cc [-c] [-S] [-E] [-o out] [-I dir] [-D name[=value]] [-U name] [-L dir] [-l name] [-s] [-w]
   [-Wall] [-O...] [-g] file...: the C compiler of SurfOS. cc hello.c -o hello makes a program.

This is the only file of cc that opens anything; the rest is cc_run() (cc.h, driver.c), which
runs the preprocessor, the compiler proper, the assembler and the linker in this one process and
hands each one's output to the next in memory. The headers a program includes with <name> are in
/initrd/include, or in the folder SURFCC_INCLUDE names; crt0.o, libsurf.a and libcc.a, which every
program is linked with, are in /initrd/lib, or in the folder SURFCC_LIB names.

A file is written whole or not at all: on SurfOS into a new file beside its name, which is
renamed over it (user/bin/saveutil.h), as every tool replaces a file there, so a build that fails
leaves the last good program and nobody ever runs half of one. Built for the host (TC_HOST: the
cross compiler of the tests and of the build), the same is done with the host's own calls, since
saveutil.h reads SurfOS's struct stat, and a program gets the mode that lets the host run it.
An output that is there and is no regular file (-o /dev/null, a pipe) is written where it is, on
both: a device is not something to rename a file over, and as root on the host that would work.

Status 0, 1 for errors in what was compiled or linked, 2 for trouble or a wrong command line.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include "cc.h"

#include <sys/stat.h>
#ifndef TC_HOST
#include "../../bin/saveutil.h"
#endif

static int load(void *ctx, const char *path, struct tc_buf *out, size_t limit) {
    (void)ctx;
    return tc_load_file(path, out, limit);
}

/* all of the bytes, or -1 and errno */
static int write_all(int fd, const char *data, size_t len) {
    long n;

    while(len) {
        n = (long)write(fd, data, len > 65536 ? 65536 : len);
        if(n <= 0) {
            if(n == 0) errno = EIO;                     /* no error of its own, and nothing went */
            return -1;
        }
        data += n;
        len -= (size_t)n;
    }
    return 0;
}

/* Is path there and something other than a regular file (a device, a pipe, a folder)? On SurfOS a device is a
   file of the file system devfs (struct stat has no type for one), as fetch tells them. */
static int not_a_file(const char *path) {
    struct stat st;

    if(stat(path, &st) < 0) return 0;
#ifndef TC_HOST
    return !S_ISREG(st.type) || !strcmp(st.fs, "devfs");
#else
    return !S_ISREG(st.st_mode);
#endif
}

/* The bytes into what path names, as it stands: 0, or -1 (said). For what is no regular file. */
static int save_in_place(const char *path, const char *data, size_t len) {
    int fd = open(path, O_WRONLY), e;

    if(fd >= 0 && write_all(fd, data, len) == 0) {
        if(close(fd) == 0) return 0;
        fd = -1;
    }
    e = errno;
    if(fd >= 0) close(fd);
    fprintf(stderr, "cc: %s: %s\n", path, strerror(e));
    return -1;
}

static int save(void *ctx, const char *path, const char *data, size_t len, int program) {
#ifndef TC_HOST
    struct su_save s;
    int r;

    (void)ctx;
    (void)program;                                      /* SurfOS runs any ELF file: there are no modes */
    if(not_a_file(path)) return save_in_place(path, data, len);
    if(su_begin(&s, path) < 0) {
        su_say("cc", &s, -1);
        return -1;
    }
    if(write_all(s.fd, data, len) < 0) {
        fprintf(stderr, "cc: %s: %s\n", s.tmp, strerror(errno));
        su_abort(&s);
        return -1;
    }
    r = su_commit(&s);
    if(r) {
        su_say("cc", &s, r);
        return -1;
    }
    return 0;
#else
    char tmp[1024];
    int fd = -1, k, e;

    (void)ctx;
    if(not_a_file(path)) return save_in_place(path, data, len);
    for(k = 0; k < 10; k++) {
        if(snprintf(tmp, sizeof(tmp), k ? "%s.%d.tmp" : "%s.tmp", path, k) >= (int)sizeof(tmp)) {
            errno = ENAMETOOLONG;
            break;
        }
        fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, program ? 0777 : 0666);
        if(fd >= 0 || errno != EEXIST) break;
    }
    if(fd < 0) {
        fprintf(stderr, "cc: %s: %s\n", path, strerror(errno));
        return -1;
    }
    k = write_all(fd, data, len);
    e = errno;
    if(close(fd) < 0 && !k) {
        k = -1;
        e = errno;
    }
    if(!k && rename(tmp, path) < 0) {
        k = -1;
        e = errno;
    }
    if(k) {
        unlink(tmp);
        fprintf(stderr, "cc: %s: %s\n", path, strerror(e));
        return -1;
    }
    return 0;
#endif
}

static int out(void *ctx, const char *data, size_t len) {
    (void)ctx;
    if(write_all(1, data, len) < 0) {
        fprintf(stderr, "cc: standard output: %s\n", strerror(errno));
        return -1;
    }
    return 0;
}

static void say(void *ctx, int kind, const char *file, int line, const char *text) {
    struct tc_diag *sink = ctx;

    sink->say(sink->ctx, kind, file, line, text);
}

static void msg(void *ctx, const char *text) {
    (void)ctx;
    fprintf(stderr, "%s\n", text);
}

#ifdef TC_HOST
/* one file under two names: the host has links, and a folder may be reached by more than one path */
static int same_file(void *ctx, const char *a, const char *b) {
    struct stat x, y;

    (void)ctx;
    return stat(a, &x) == 0 && stat(b, &y) == 0 && x.st_dev == y.st_dev && x.st_ino == y.st_ino;
}
#endif

int main(int argc, char **argv) {
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    char date[32], clock[32], here[1024];
    struct tc_diag sink;
    struct cc_sys sys;
    struct cc_env env;
    struct tm *tm;
    time_t t;

    tc_diag_stderr(&sink, "cc");
    memset(&sys, 0, sizeof(sys));
    sys.ctx = &sink;
    sys.load = load;
    sys.save = save;
    sys.out = out;
    sys.say = say;
    sys.msg = msg;
#ifdef TC_HOST
    sys.same_file = same_file;
#endif

    env.lib_dir = getenv("SURFCC_LIB");
    if(!env.lib_dir || !env.lib_dir[0]) env.lib_dir = "/initrd/lib";
    env.include_dir = getenv("SURFCC_INCLUDE");
    if(!env.include_dir || !env.include_dir[0]) env.include_dir = "/initrd/include";

    t = time(NULL);                                     /* __DATE__ and __TIME__, in C's shapes */
    tm = localtime(&t);
    date[0] = clock[0] = 0;
    if(tm && tm->tm_mon >= 0 && tm->tm_mon < 12) {
        snprintf(date, sizeof(date), "%.3s %2d %d", months + 3 * tm->tm_mon, tm->tm_mday, 1900 + tm->tm_year);
        snprintf(clock, sizeof(clock), "%02d:%02d:%02d", tm->tm_hour, tm->tm_min, tm->tm_sec);
    }
    env.date = date[0] ? date : NULL;
    env.time = clock[0] ? clock : NULL;
    env.cwd = getcwd(here, sizeof(here));               /* NULL when it does not fit: names are compared as given */

    return cc_run(argc, argv, &sys, &env);
}
