/*
SurfOS user program: ar
----------------------
File: armain.c  Date: 11/22/26
----------------------
ar key archive [file...]: libraries of objects, for ld. The key is one letter of what to do and
letters that change it, with or without a "-" in front:

    r   put the files into the archive, each in the place of the member of its name or at the end
    d   delete the named members
    t   list the members (all, or the named ones)
    x   write the members out as files here (all, or the named ones)
    p   write the members' bytes to standard output
    s   make the index again (r and d always write it: the letter is taken with them and adds nothing)
    c   do not say that the archive is new          v   say what is done to each member

archive.c does all of it in memory (ar.h has the format); this file reads the files and writes
them. The archive is replaced the way every SurfOS tool replaces a file (ldio.h): the new one is
written beside it and renamed over it, so a failure leaves the old archive whole. x writes a
member the same way, under the member's own name and never under a path: a name with a "/" or
".." in it is refused, since an archive is a file from anywhere.

A member is written with the date 0, the owner 0/0 and the mode 644, as GNU's ar does with D:
the same files always make the same archive, and SurfOS has neither owners nor modes.

Status 0; 1 when the archive is damaged or a named member is not in it; 2 for a file that cannot
be read or written, memory or the command line.
*/

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "../tc.h"
#include "ar.h"
#include "ldio.h"

static int usage(void) {
    fprintf(stderr, "usage: ar {r|d|t|x|p|s}[csv] archive [file...]\n");
    return 2;
}

/* ar x: 0, 1 (a member refused or not there) or 2 (a file could not be written) */
static int extract(const char *archive, const struct tc_buf *old, const char *const *names, int n, int verbose,
                   struct tc_diag *d) {
    struct ar_reader r;
    struct ar_member m;
    struct ar_pick pick;
    char name[AR_NAME_MAX + 1];
    int got, status = 0;

    if(ar_open(&r, archive, old->p, old->len, d)) return 1;
    if(ar_pick_init(&pick, names, n)) {
        fprintf(stderr, "ar: out of memory\n");
        return 2;
    }
    while((got = ar_next(&r, &m, d)) > 0) {
        if(!ar_pick_take(&pick, &m)) continue;
        memcpy(name, m.name, m.name_len);
        name[m.name_len] = 0;
        if(!ar_name_safe(m.name, m.name_len)) {             /* said without the control characters it may have */
            elf_say(d, TC_ERROR, archive, "member '%s' is not written: its name is a path, or has a control character "
                    "or bytes that are no UTF-8", name);
            status = 1;
            continue;
        }
        if(io_save("ar", name, (const char *)m.data, m.size, 0)) {
            tc_free(pick.hit);
            return 2;
        }
        if(verbose) printf("x - %s\n", name);
    }
    if(got < 0) {
        tc_free(pick.hit);
        return 1;
    }
    if(ar_pick_done(&pick, archive, d)) status = 1;
    return status;
}

int main(int argc, char **argv) {
    struct tc_diag d;
    struct tc_buf old, out, said, *bufs = NULL;
    struct ar_file *files = NULL;
    const char *key, *archive, *p;
    const char *const *names;
    int op = 0, create = 0, verbose = 0, n, i, loaded = 0, status = 2, r, fresh = 0;

    if(argc < 3) return usage();
    key = argv[1][0] == '-' ? argv[1] + 1 : argv[1];
    for(p = key; *p; p++) {
        if(strchr("rdtxp", *p)) {
            if(op && op != 's') return usage();
            op = *p;
        }
        else if(*p == 's') { if(!op) op = 's'; }
        else if(*p == 'c') create = 1;
        else if(*p == 'v') verbose = 1;
        else if(*p != 'D') return usage();              /* D: GNU's deterministic mode, which is all there is */
    }
    if(!op) return usage();
    archive = argv[2];
    names = (const char *const *)(argv + 3);
    n = argc - 3;

    tc_diag_stderr(&d, "ar");
    tc_buf_init(&old);
    tc_buf_init(&out);
    tc_buf_init(&said);
    r = tc_load_file(archive, &old, LD_INPUT_MAX);
    if(r == -ENOENT && op == 'r') {
        fresh = 1;
        if(!create) fprintf(stderr, "ar: creating %s\n", archive);
    }
    else if(r) {
        if(r == -EFBIG) fprintf(stderr, "ar: %s: larger than %lu MB\n", archive, (unsigned long)(LD_INPUT_MAX >> 20));
        else fprintf(stderr, "ar: %s: %s\n", archive, strerror(-r));
        goto done;
    }

    if(op == 't') status = ar_list(archive, old.p, old.len, names, n, verbose, &out, &d);
    else if(op == 'p') status = ar_print(archive, old.p, old.len, names, n, verbose, &out, &d);
    else if(op == 'x') status = extract(archive, &old, names, n, verbose, &d);
    else {
        files = tc_malloc((size_t)(n + 1) * sizeof(*files));
        bufs = tc_malloc((size_t)(n + 1) * sizeof(*bufs));
        if(!files || !bufs) {
            fprintf(stderr, "ar: out of memory\n");
            goto done;
        }
        for(i = 0; i < n; i++) {
            files[i].name = op == 'r' ? ar_base_name(names[i]) : names[i];
            files[i].data = NULL;
            files[i].len = 0;
            if(op != 'r') continue;
            tc_buf_init(&bufs[i]);
            loaded = i + 1;
            if(io_load("ar", names[i], &bufs[i], LD_INPUT_MAX)) goto done;
            files[i].data = bufs[i].p ? bufs[i].p : "";
            files[i].len = bufs[i].len;
        }
        status = ar_update(op == 'r' ? AR_OP_REPLACE : op == 'd' ? AR_OP_DELETE : AR_OP_INDEX, archive,
                           fresh ? NULL : old.p ? old.p : "", old.len, files, op == 's' ? 0 : n, verbose, &out, &said, &d);
        if(!status && io_save("ar", archive, out.p, out.len, 0)) status = 2;
        if(!status && said.len && io_stdout("ar", said.p, said.len)) status = 2;
        tc_buf_free(&out);
    }
    if((op == 't' || op == 'p') && status != 2 && out.len && io_stdout("ar", out.p, out.len)) status = 2;

done:
    for(i = 0; i < loaded; i++) tc_buf_free(&bufs[i]);
    tc_free(files);
    tc_free(bufs);
    tc_buf_free(&old);
    tc_buf_free(&out);
    tc_buf_free(&said);
    return status;
}
