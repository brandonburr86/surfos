/*
SurfOS user program: nm
----------------------
File: nmmain.c  Date: 11/22/26
----------------------
nm [-gun] [file...]: the symbols of objects, programs and archives (a.out when no file is named).
-g only the symbols other files see, -u only the undefined ones, -n in the order of their
values. The listing is nmlist.c's (nm.h has the letters); this file only reads the files and
writes the text.

Status 0, 1 when a file is damaged or of no kind nm reads, 2 for a file that cannot be read,
memory or the command line.
*/

#include <stdio.h>
#include <string.h>
#include "../tc.h"
#include "nm.h"
#include "ldio.h"

static int usage(void) {
    fprintf(stderr, "usage: nm [-gun] [file...]\n");
    return 2;
}

int main(int argc, char **argv) {
    static char *const standard[] = { "a.out", NULL };
    struct nm_opts o;
    struct tc_diag d;
    struct tc_buf file, text;
    char *const *names;
    const char *p;
    int i = 1, n, status = 0, r;

    memset(&o, 0, sizeof(o));
    for(; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        if(!strcmp(argv[i], "--")) {
            i++;
            break;
        }
        for(p = argv[i] + 1; *p; p++) {
            if(*p == 'g') o.externs_only = 1;
            else if(*p == 'u') o.undefined_only = 1;
            else if(*p == 'n' || *p == 'v') o.numeric = 1;
            else return usage();
        }
    }
    names = i < argc ? argv + i : standard;
    n = i < argc ? argc - i : 1;
    tc_diag_stderr(&d, "nm");
    for(i = 0; i < n; i++) {
        tc_buf_init(&file);
        tc_buf_init(&text);
        if(io_load("nm", names[i], &file, LD_INPUT_MAX)) r = 2;
        else {
            r = nm_list(&o, names[i], file.p, file.len, n > 1, &text, &d);
            if(r != 2 && io_stdout("nm", text.p, text.len)) r = 2;
        }
        tc_buf_free(&file);
        tc_buf_free(&text);
        if(r > status) status = r;
        if(r == 2) break;
    }
    return status;
}
