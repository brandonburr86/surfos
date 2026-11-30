/*
SurfOS C toolchain: the files of ld, ar and nm
----------------------
File: ldio.c    Date: 11/22/26
----------------------
ldio.h says what this is: the only system calls of the three programs, apart from tcfile.c's
read of a whole file.
*/

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "ldio.h"

#ifndef TC_HOST
#include "saveutil.h"
#else
#include <sys/stat.h>
#endif

/* path's bytes onto b: 0, or -1 with the reason said as "tool: path: why" */
int io_load(const char *tool, const char *path, struct tc_buf *b, size_t limit) {
    int r = tc_load_file(path, b, limit);

    if(!r) return 0;
    if(r == -EFBIG) fprintf(stderr, "%s: %s: larger than %lu MB\n", tool, path, (unsigned long)(limit >> 20));
    else fprintf(stderr, "%s: %s: %s\n", tool, path, strerror(-r));
    return -1;
}

static int io_write_all(int fd, const char *data, size_t len) {
    while(len) {
        long n = (long)write(fd, data, len > 65536 ? 65536 : len);

        if(n <= 0) {
            if(n == 0) errno = EIO;
            return -1;
        }
        data += n;
        len -= (size_t)n;
    }
    return 0;
}

/* The file path becomes these bytes, or stays as it was: 0, or -1 (said). program: one to run. */
int io_save(const char *tool, const char *path, const char *data, size_t len, int program) {
#ifndef TC_HOST
    struct su_save s;
    int r;

    (void)program;                                      /* SurfOS runs any ELF file: there are no modes */
    if(su_begin(&s, path) < 0) {
        su_say(tool, &s, -1);
        return -1;
    }
    if(io_write_all(s.fd, data, len) < 0) {
        fprintf(stderr, "%s: %s: %s\n", tool, s.tmp, strerror(errno));
        su_abort(&s);
        return -1;
    }
    r = su_commit(&s);
    if(r) {
        su_say(tool, &s, r);
        return -1;
    }
    return 0;
#else
    char tmp[1024];
    int fd = -1, k, e;

    for(k = 0; k < 10; k++) {
        if(snprintf(tmp, sizeof(tmp), k ? "%s.%d.tmp" : "%s.tmp", path, k) >= (int)sizeof(tmp)) {
            errno = ENAMETOOLONG;
            break;
        }
        fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, program ? 0777 : 0666);
        if(fd >= 0 || errno != EEXIST) break;
    }
    if(fd < 0) {
        fprintf(stderr, "%s: %s: %s\n", tool, path, strerror(errno));
        return -1;
    }
    k = io_write_all(fd, data, len);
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
        fprintf(stderr, "%s: %s: %s\n", tool, path, strerror(e));
        return -1;
    }
    return 0;
#endif
}

int io_stdout(const char *tool, const char *data, size_t len) {
    if(io_write_all(1, data, len) < 0) {
        fprintf(stderr, "%s: standard output: %s\n", tool, strerror(errno));
        return -1;
    }
    return 0;
}
