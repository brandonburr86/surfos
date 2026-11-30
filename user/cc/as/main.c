/*
SurfOS user program: as
----------------------
File: main.c    Date: 11/22/26
----------------------
as [-o out.o] [--32] [file | -]: assembles AT&T i386 assembly into an ELF32 relocatable object,
a.out when -o names none. The text comes from the file, or from standard input for - or no file.
This is the only file of the assembler that opens anything: as_run() (as.h) is handed the text
and gives back the object's bytes.

The object is written whole or not at all. On SurfOS it goes into a new file beside its name and
is renamed over it (user/bin/saveutil.h), as every tool replaces a file there; built for the
host (TC_HOST), where the tests and the cross build run it, the same is done with the host's own
calls. Status 0, 1 for errors in the text, 2 for trouble or a wrong command line.
*/

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include "../tc.h"

#ifndef TC_HOST
#include "../../bin/saveutil.h"
#endif

static int usage(void) {
    fprintf(stderr, "usage: as [-o out.o] [--32] [file | -]\n");
    return 2;
}

/* Standard input to its end, TC_FILE_MAX at most: 0, or a negative errno. */
static int read_stdin(struct tc_buf *in) {
    int r;

    for(;;) {
        if(in->len > TC_FILE_MAX) return -EFBIG;
        if(tc_buf_reserve(in, 65536)) return -ENOMEM;
        r = (int)read(0, in->p + in->len, 65536);
        if(r < 0) return errno ? -errno : -EIO;
        if(r == 0) return 0;
        in->len += (size_t)r;
    }
}

static int write_all(int fd, const char *p, size_t n) {
    int r;

    while(n) {
        r = (int)write(fd, p, n > 65536 ? 65536 : n);
        if(r <= 0) return -1;
        p += r;
        n -= (size_t)r;
    }
    return 0;
}

/* The object into path: 0, or 2 with the reason said. */
static int save(const char *path, const struct tc_buf *out) {
#ifdef TC_HOST
    char tmp[1024];
    int fd;

    if(snprintf(tmp, sizeof(tmp), "%s.tmp%ld", path, (long)getpid()) >= (int)sizeof(tmp)) {
        fprintf(stderr, "as: %s: the name is too long\n", path);
        return 2;
    }
    fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if(fd < 0 || write_all(fd, out->p, out->len) || close(fd) || rename(tmp, path)) {
        fprintf(stderr, "as: %s: %s\n", path, strerror(errno));
        if(fd >= 0) unlink(tmp);
        return 2;
    }
    return 0;
#else
    struct su_save s;
    int r;

    if(su_begin(&s, path) < 0) {
        su_say("as", &s, -1);
        return 2;
    }
    if(write_all(s.fd, out->p, out->len)) {
        su_abort(&s);
        fprintf(stderr, "as: %s: %s\n", path, strerror(errno));
        return 2;
    }
    r = su_commit(&s);
    if(r) {
        su_say("as", &s, r);
        return 2;
    }
    return 0;
#endif
}

int main(int argc, char **argv) {
    const char *in_name = NULL, *out_name = "a.out";
    struct tc_buf in, out;
    struct tc_diag d;
    struct as_opts o;
    int i, r, status;

    for(i = 1; i < argc; i++) {
        if(!strcmp(argv[i], "-o")) {
            if(++i >= argc) return usage();
            out_name = argv[i];
        }
        else if(!strncmp(argv[i], "-o", 2)) out_name = argv[i] + 2;
        else if(!strcmp(argv[i], "--32")) continue;
        else if(!strcmp(argv[i], "--64") || !strcmp(argv[i], "--x32")) {
            fprintf(stderr, "as: %s: only 32-bit objects are made\n", argv[i]);
            return 2;
        }
        else if(argv[i][0] == '-' && argv[i][1]) return usage();
        else if(in_name) return usage();
        else in_name = argv[i];
    }
    tc_buf_init(&in);
    tc_buf_init(&out);
    if(!in_name || !strcmp(in_name, "-")) {
        in_name = "standard input";
        r = read_stdin(&in);
    }
    else r = tc_load_file(in_name, &in, 0);
    if(r) {
        fprintf(stderr, "as: %s: %s\n", in_name, r == -EFBIG ? "the text is over 16 MB" : strerror(-r));
        tc_buf_free(&in);
        return 2;
    }
    tc_diag_stderr(&d, "as");
    o.name = in_name;
    status = as_run(&o, in.p ? in.p : "", in.len, &out, &d);
    if(!status) status = save(out_name, &out);
    tc_buf_free(&in);
    tc_buf_free(&out);
    return status;
}
