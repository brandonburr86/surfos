/*
SurfOS user program: wstory
--------------------
File: files.c   Date: 12/10/26
--------------------
The Text Adventure's files (window.h): a story or a saved game read whole, and a saved game
written. A file the person has is replaced only through user/bin/saveutil.h, as edit replaces
one: a new file beside it, fsynced and renamed over it; a new file is made with O_EXCL and
deleted again when the write fails partway, so nothing half written is left. Apart from the
window, so its host test (tests/host/test_wstory_window.c) builds it with
tests/host/wpaint_host.h, whose file calls fail on request.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "saveutil.h"
#include "window.h"

int wt_read_file(const char *path, unsigned char **data, unsigned *n, unsigned max, char *why, int cap) {
    int fd = open(path, O_RDONLY);
    unsigned char *b;
    unsigned got = 0;
    struct stat st;
    *data = NULL;
    *n = 0;
    if(fd < 0) { snprintf(why, (size_t)cap, "%s", strerror(errno)); return -1; }
    if(fstat(fd, &st) < 0 || !S_ISREG(st.st_mode)) { close(fd); snprintf(why, (size_t)cap, "Not a file"); return -1; }
    if((unsigned long)st.st_size > max) { close(fd); snprintf(why, (size_t)cap, "Too big for a story file"); return -1; }
    b = malloc(st.st_size ? (size_t)st.st_size : 1);
    if(!b) { close(fd); snprintf(why, (size_t)cap, "No memory for it"); return -1; }
    while(got < (unsigned)st.st_size) {
        ssize_t r = read(fd, b + got, (size_t)st.st_size - got);
        if(r < 0 && errno == EINTR) continue;
        if(r <= 0) break;
        got += (unsigned)r;
    }
    close(fd);
    *data = b;
    *n = got;
    return 0;
}

static int write_all(int fd, const unsigned char *d, unsigned n) {
    while(n) {
        ssize_t r = write(fd, d, n);
        if(r < 0 && errno == EINTR) continue;
        if(r <= 0) { if(!errno) errno = EIO; return -1; }
        d += r;
        n -= (unsigned)r;
    }
    return 0;
}

int wt_write_file(const char *path, const unsigned char *data, unsigned n, char *why, int cap) {
    struct stat st;
    int fd, e;
    if(stat(path, &st) == 0) {                          /* a file the person has: replaced as edit replaces one */
        struct su_save s;
        int r;
        if(!S_ISREG(st.st_mode)) { snprintf(why, (size_t)cap, "There is a folder of that name"); return -1; }
        if(su_begin(&s, path) < 0) {
            snprintf(why, (size_t)cap, errno == EBUSY ? "A file beside it wants the disk checked (fsck)" : "%s",
                     strerror(errno));
            return -1;
        }
        if(write_all(s.fd, data, n) < 0) {
            e = errno;
            su_abort(&s);
            snprintf(why, (size_t)cap, "%s", strerror(e));
            return -1;
        }
        r = su_commit(&s);
        if(!r) return 0;
        if(r == SU_KEPT && s.tmp[0]) snprintf(why, (size_t)cap, "The disk failed: the game is in %s", s.tmp);
        else snprintf(why, (size_t)cap, "%s", strerror(errno));
        return -1;
    }
    fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0666);
    if(fd < 0) { snprintf(why, (size_t)cap, "%s", strerror(errno)); return -1; }
    if(write_all(fd, data, n) < 0 || fsync(fd) < 0) {
        e = errno;
        close(fd);
        unlink(path);                                   /* nothing half written is left */
        snprintf(why, (size_t)cap, "%s", strerror(e));
        return -1;
    }
    if(close(fd) < 0) {
        e = errno;
        unlink(path);
        snprintf(why, (size_t)cap, "%s", strerror(e));
        return -1;
    }
    return 0;
}
