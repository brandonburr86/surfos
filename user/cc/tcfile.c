/*
SurfOS C toolchain: reading a file whole
----------------------
File: tcfile.c  Date: 11/22/26
----------------------
The one piece of tc.h that makes system calls, for the programs' mains. A stage never links it for
itself: cpp reads through the struct tc_files it was given, and the others are handed their bytes.
*/

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "tc.h"

/* Appends path's bytes to out: 0, or a negative errno with out as long as it was. */
int tc_load_file(const char *path, struct tc_buf *out, size_t limit) {
    size_t start = out->len, room;
    int fd, r, err = 0;

    if(!limit) limit = TC_FILE_MAX;
    fd = open(path, O_RDONLY);
    if(fd < 0) return errno ? -errno : -ENOENT;
    for(;;) {
        if(out->len - start >= limit) {
            char one;

            r = (int)read(fd, &one, 1);                 /* exactly the limit is fine; a byte more is not */
            if(r < 0) err = errno ? -errno : -EIO;
            else if(r > 0) err = -EFBIG;
            break;
        }
        room = limit - (out->len - start);
        if(room > 65536) room = 65536;
        if(tc_buf_reserve(out, room)) { err = -ENOMEM; break; }
        r = (int)read(fd, out->p + out->len, room);
        if(r < 0) { err = errno ? -errno : -EIO; break; }
        if(r == 0) break;
        out->len += (size_t)r;
    }
    close(fd);
    if(err) out->len = start;
    return err;
}

int tc_files_real(void *ctx, const char *path, struct tc_buf *out) {
    (void)ctx;
    return tc_load_file(path, out, 0);
}
