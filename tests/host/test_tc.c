/*
SurfOS host test: what the C toolchain's stages share (user/cc/tc.h)
----------------------
File: test_tc.c Date: 11/22/26
----------------------
The buffer, the messages, the counted memory and the file read whole. Built with the host's
compiler from user/cc/tcbuf.c and tcfile.c as they are:

    cc -std=c99 -Wall -Wextra -Iuser/cc tests/host/test_tc.c user/cc/tcbuf.c user/cc/tcfile.c -o test_tc
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include "tc.h"

static int checks, failures;

#define CHECK(x) do { checks++; if(!(x)) { failures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); } } while(0)

struct kept {
    int n, last_kind, last_line;
    char last_file[64], last_text[600];
};

static void keep(void *ctx, int kind, const char *file, int line, const char *text) {
    struct kept *k = ctx;

    k->n++;
    k->last_kind = kind;
    k->last_line = line;
    snprintf(k->last_file, sizeof(k->last_file), "%s", file ? file : "");
    snprintf(k->last_text, sizeof(k->last_text), "%s", text);
}

static void test_buf(void) {
    struct tc_buf b;
    char big[1000];
    size_t i;

    tc_buf_init(&b);
    CHECK(b.p == NULL && b.len == 0 && !b.failed);
    CHECK(tc_buf_puts(&b, "abc") == 0 && b.len == 3);
    CHECK(tc_buf_putc(&b, 'd') == 0 && b.len == 4);
    CHECK(tc_buf_printf(&b, "%d-%s", 42, "x") == 0);
    CHECK(tc_buf_terminate(&b) == 0 && !strcmp(b.p, "abcd42-x") && b.len == 8);

    memset(big, 'q', sizeof(big));                      /* longer than vprintf's small buffer */
    big[sizeof(big) - 1] = 0;
    CHECK(tc_buf_printf(&b, "[%s]", big) == 0 && b.len == 8 + 999 + 2);
    CHECK(b.p[8] == '[' && b.p[9] == 'q' && b.p[b.len - 2] == 'q' && b.p[b.len - 1] == ']');

    for(i = 0; i < 100000; i++) tc_buf_putc(&b, (int)(i & 0xff));
    CHECK(!b.failed && b.len == 8 + 1001 + 100000 && (unsigned char)b.p[b.len - 1] == ((100000 - 1) & 0xff));
    CHECK(tc_buf_zero(&b, 5) == 0 && b.p[b.len - 1] == 0 && b.p[b.len - 5] == 0);
    tc_buf_free(&b);
    CHECK(b.p == NULL && b.len == 0 && b.cap == 0);
    CHECK(tc_alloc_live == 0);

    tc_buf_init(&b);
    CHECK(tc_buf_put16(&b, 0x1234) == 0 && tc_buf_put32(&b, 0x89abcdeful) == 0 && b.len == 6);
    CHECK((unsigned char)b.p[0] == 0x34 && (unsigned char)b.p[1] == 0x12);
    CHECK((unsigned char)b.p[2] == 0xef && (unsigned char)b.p[5] == 0x89);
    CHECK(tc_get16(b.p) == 0x1234 && tc_get32(b.p + 2) == 0x89abcdeful);
    tc_set32(b.p, 0xffffffffful);                       /* only 32 bits of it */
    CHECK(tc_get32(b.p) == 0xfffffffful);
    tc_buf_free(&b);

    tc_buf_init(&b);                                    /* a size no buffer may have */
    CHECK(tc_buf_reserve(&b, TC_BUF_MAX + 1) == -1 && b.failed);
    CHECK(tc_buf_puts(&b, "x") == -1 && b.len == 0);
    tc_buf_free(&b);
    CHECK(!b.failed && tc_alloc_live == 0);
}

/* every allocation of a small job fails once: the buffer says so and nothing is left */
static void test_memory(void) {
    struct tc_buf b;
    long n;
    int i, failed_once = 0, passed_once = 0;
    char *s;

    for(n = 1; n < 40; n++) {
        tc_buf_init(&b);
        tc_alloc_fail_at = n;
        for(i = 0; i < 3000; i++) tc_buf_printf(&b, "line %d\n", i);
        tc_alloc_fail_at = 0;
        if(b.failed) failed_once = 1;
        else {
            passed_once = 1;
            CHECK(b.len > 3000 * 7);
        }
        CHECK(!b.failed || tc_buf_puts(&b, "more") == -1);
        tc_buf_free(&b);
        CHECK(tc_alloc_live == 0);
    }
    CHECK(failed_once && passed_once);

    tc_alloc_fail_at = 1;
    CHECK(tc_malloc(10) == NULL && tc_strdup("x") == NULL);
    tc_alloc_fail_at = 0;
    s = tc_strndup("hello", 3);
    CHECK(s && !strcmp(s, "hel") && tc_alloc_live == 1);
    tc_alloc_fail_at = 1;
    CHECK(tc_realloc(s, 100) == NULL && !strcmp(s, "hel"));     /* as it was */
    tc_alloc_fail_at = 0;
    tc_free(s);
    tc_free(NULL);
    CHECK(tc_alloc_live == 0);
}

static void test_diag(void) {
    struct tc_diag d;
    struct tc_buf out;
    struct kept k;
    char longtext[2000];
    int i;

    memset(&d, 0, sizeof(d));
    memset(&k, 0, sizeof(k));
    d.say = keep;
    d.ctx = &k;
    tc_buf_init(&out);
    CHECK(tc_status(&d, &out) == 0 && tc_status(&d, NULL) == 0);

    tc_say(&d, TC_WARNING, "a.c", 3, "unused %s", "x");
    CHECK(k.n == 1 && k.last_kind == TC_WARNING && k.last_line == 3 && !strcmp(k.last_file, "a.c"));
    CHECK(!strcmp(k.last_text, "unused x") && d.warnings == 1 && d.errors == 0 && tc_status(&d, &out) == 0);

    d.quiet_warnings = 1;
    tc_say(&d, TC_WARNING, "a.c", 4, "again");
    CHECK(k.n == 1 && d.warnings == 2);

    tc_say(&d, TC_ERROR, "a.c", 5, "bad %d", 7);
    CHECK(k.n == 2 && d.errors == 1 && tc_status(&d, &out) == 1 && !tc_too_many(&d));

    memset(longtext, 'm', sizeof(longtext));
    longtext[sizeof(longtext) - 1] = 0;
    tc_say(&d, TC_NOTE, NULL, 0, "%s", longtext);       /* cut, with ... */
    CHECK(strlen(k.last_text) == 511 && !strcmp(k.last_text + 508, "...") && k.last_file[0] == 0);

    /* a cut never falls inside a UTF-8 character (11/30/26): whatever the place of a two-byte or a three-byte
       character against the limit, what is said is whole characters and then the dots */
    {
        int pad, j, n, said = k.n;

        for(pad = 500; pad <= 512; pad++) {
            char *t = longtext;

            for(j = 0; j < pad; j++) *t++ = 'a';
            for(j = 0; j < 20; j++) {
                if(j & 1) { *t++ = (char)0xc3; *t++ = (char)0xa9; }                     /* e with an acute accent */
                else { *t++ = (char)0xe2; *t++ = (char)0x89; *t++ = (char)0x8b; }       /* the prompt's sign */
            }
            *t = 0;
            tc_say(&d, TC_NOTE, NULL, 0, "%s", longtext);
            n = (int)strlen(k.last_text);
            CHECK(n >= 508 && n <= 511 && !strcmp(k.last_text + n - 3, "..."));
            CHECK(!strncmp(k.last_text, longtext, (size_t)n - 3));
            CHECK(((unsigned char)longtext[n - 3] & 0xc0) != 0x80);                     /* cut where a character begins */
        }
        k.n = said;                                     /* the counts below are of what the stage's run says */
    }

    for(i = 0; i < 100; i++) tc_say(&d, TC_ERROR, "a.c", 10 + i, "error %d", i);
    CHECK(d.errors == TC_MAX_ERRORS && tc_too_many(&d));
    CHECK(k.last_kind == TC_NOTE && strstr(k.last_text, "too many errors"));
    CHECK(k.n == 3 + (TC_MAX_ERRORS - 1) + 1);          /* the errors up to the limit, and the note once */

    tc_say(&d, TC_FATAL, NULL, 0, "out of memory");     /* always said */
    CHECK(d.fatal && k.last_kind == TC_FATAL && tc_status(&d, &out) == 2);

    memset(&d, 0, sizeof(d));
    d.max_errors = 2;
    tc_say(&d, TC_ERROR, "b.c", 1, "one");              /* no sink at all is allowed */
    CHECK(!tc_too_many(&d));
    tc_say(&d, TC_ERROR, "b.c", 2, "two");
    CHECK(tc_too_many(&d) && d.errors == 2);
    out.failed = 1;
    d.errors = 0;
    CHECK(tc_status(&d, &out) == 2);
    out.failed = 0;
    tc_buf_free(&out);
}

static void test_file(void) {
    struct tc_buf b;
    char path[64];
    FILE *f;
    int i;

    snprintf(path, sizeof(path), "/tmp/test_tc.%ld", (long)getpid());
    f = fopen(path, "wb");
    CHECK(f != NULL);
    if(!f) return;
    for(i = 0; i < 200000; i++) fputc(i % 251, f);
    fclose(f);

    tc_buf_init(&b);
    tc_buf_puts(&b, "head");
    CHECK(tc_load_file(path, &b, 0) == 0 && b.len == 4 + 200000);
    CHECK((unsigned char)b.p[4] == 0 && (unsigned char)b.p[4 + 199999] == 199999 % 251);
    b.len = 4;
    CHECK(tc_load_file(path, &b, 200000) == 0 && b.len == 4 + 200000);  /* exactly the limit */
    b.len = 4;
    CHECK(tc_load_file(path, &b, 199999) == -EFBIG && b.len == 4);      /* a byte over */
    CHECK(tc_files_real(NULL, "/tmp/no-such-file-for-test_tc", &b) == -ENOENT && b.len == 4);
    tc_buf_free(&b);
    remove(path);
    CHECK(tc_alloc_live == 0);
}

int main(void) {
    test_buf();
    test_memory();
    test_diag();
    test_file();
    printf("test_tc: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
