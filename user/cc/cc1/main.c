/*
SurfOS C toolchain: cc1 as a host tool
----------------------
File: main.c    Date: 11/22/26
----------------------
    cc1 [-o out.s] [-Wall] [-w] in.i

The compiler proper by itself, for the tests and for looking at what it writes: preprocessed C
in, assembly out (on standard output without -o). On SurfOS the stage is inside cc; this program
is only built for the host. Status 0, 1 for errors in the source, 2 for trouble or usage.
*/

#include <stdio.h>
#include <string.h>
#include "tc.h"

int main(int argc, char **argv) {
    const char *in = NULL, *out_name = NULL;
    struct cc1_opts opts;
    struct tc_buf text, out;
    struct tc_diag diag;
    FILE *f;
    int i, status, quiet = 0;

    memset(&opts, 0, sizeof(opts));
    for(i = 1; i < argc; i++) {
        if(!strcmp(argv[i], "-o") && i + 1 < argc) out_name = argv[++i];
        else if(!strcmp(argv[i], "-Wall")) opts.warn_all = 1;
        else if(!strcmp(argv[i], "-w")) quiet = 1;
        else if(argv[i][0] == '-' || in) {
            fprintf(stderr, "usage: cc1 [-o out.s] [-Wall] [-w] in.i\n");
            return 2;
        }
        else in = argv[i];
    }
    if(!in) {
        fprintf(stderr, "usage: cc1 [-o out.s] [-Wall] [-w] in.i\n");
        return 2;
    }
    tc_buf_init(&text);
    tc_buf_init(&out);
    i = tc_load_file(in, &text, 0);
    if(i) {
        fprintf(stderr, "cc1: %s: cannot be read (error %d)\n", in, -i);
        return 2;
    }
    tc_diag_stderr(&diag, "cc1");
    diag.quiet_warnings = quiet;
    opts.name = in;
    status = cc1_run(&opts, text.p ? text.p : "", text.len, &out, &diag);
    if(!status) {
        f = out_name ? fopen(out_name, "wb") : stdout;
        if(!f || (out.len && fwrite(out.p, 1, out.len, f) != out.len) || (out_name ? fclose(f) : fflush(f))) {
            fprintf(stderr, "cc1: %s: cannot be written\n", out_name ? out_name : "standard output");
            status = 2;
        }
    }
    tc_buf_free(&text);
    tc_buf_free(&out);
    return status;
}
