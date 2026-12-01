/*
SurfOS C toolchain: what the stages share
----------------------
File: tc.h      Date: 11/22/26
----------------------
The toolchain is four stages, each a library with one entry point and no system call in it:

    cpp_run()   C source                 ->  preprocessed text, with # line "file" markers
    cc1_run()   preprocessed text        ->  AT&T assembly for the i486 and its x87
    as_run()    AT&T assembly            ->  an ELF32 relocatable object
    ld_run()    objects and archives     ->  a static ELF32 program at 0x40000000

cc runs them in one process, each one's output the next one's input, in memory; cpp, as and ld are
also programs of their own. The formats between them are the ones other tools read and write, so a
stage is tested against GNU's tool for the same step (docs/superpowers/plans/2026-11-22-c-toolchain.md).

The rules every stage keeps:

  - It never prints and never exits. What it has to say goes through tc_say(), and the caller's
    sink prints it (tc_diag_stderr()) or keeps it (a test).
  - All its memory comes from tc_malloc() and tc_realloc() and goes back through tc_free(). When
    a run returns, good or bad, nothing of it is left allocated but the output buffer, which is
    the caller's. Memory that runs out ends the run with status 2 and a message, never a crash.
  - It keeps nothing in statics that a second run would meet: cc a.c b.c runs each stage twice.
  - A run returns 0 for success, 1 for errors in its input (each said), 2 for trouble (memory).
  - The same input gives the same bytes on every host: this source is a cross-compiler on a
    64-bit Mac and a native one on SurfOS.

This file and tcbuf.c are in the language the compiler itself takes; TC_PRINTF is the one place
a GCC extension shows, and only to GCC.
*/

#ifndef _TC_H
#define _TC_H

#include <stddef.h>
#include <stdarg.h>

#ifdef __GNUC__
#define TC_PRINTF(f, a) __attribute__((format(printf, f, a)))
#else
#define TC_PRINTF(f, a)
#endif

/* --- memory ------------------------------------------------------------------------------- */

void *tc_malloc(size_t n);                      /* NULL when there is none (or a test says so) */
void *tc_realloc(void *p, size_t n);            /* NULL likewise, and p is as it was */
void tc_free(void *p);                          /* NULL is fine */
char *tc_strdup(const char *s);
char *tc_strndup(const char *s, size_t n);

/* For tests. tc_alloc_live is the number of blocks not yet freed. With tc_alloc_fail_at at n > 0,
   the n-th allocation from now fails, and every one after it until it is set to 0 again. */
extern long tc_alloc_live;
extern long tc_alloc_fail_at;

/* --- growable bytes ----------------------------------------------------------------------- */

#define TC_BUF_MAX ((size_t)1 << 30)            /* no output of a stage is ever this large */

struct tc_buf {
    char *p;                    /* len bytes, and room for cap; NULL while empty */
    size_t len, cap;
    int failed;                 /* memory ran out or TC_BUF_MAX was passed: sticky. Every later
                                   call does nothing and returns -1, so a stage checks once */
};

void tc_buf_init(struct tc_buf *b);
void tc_buf_free(struct tc_buf *b);                             /* and it is as after tc_buf_init() */
int tc_buf_reserve(struct tc_buf *b, size_t more);              /* room for more bytes: 0 or -1 */
int tc_buf_put(struct tc_buf *b, const void *data, size_t n);   /* 0 or -1 */
int tc_buf_putc(struct tc_buf *b, int c);
int tc_buf_puts(struct tc_buf *b, const char *s);
int tc_buf_zero(struct tc_buf *b, size_t n);                    /* n bytes of 0 */
int tc_buf_printf(struct tc_buf *b, const char *fmt, ...) TC_PRINTF(2, 3);
int tc_buf_vprintf(struct tc_buf *b, const char *fmt, va_list ap);
int tc_buf_terminate(struct tc_buf *b);         /* a 0 after the bytes, not counted in len */

/* Little-endian values, as every format here has them, whatever the host. */
int tc_buf_put16(struct tc_buf *b, unsigned v);
int tc_buf_put32(struct tc_buf *b, unsigned long v);
unsigned tc_get16(const void *p);
unsigned long tc_get32(const void *p);
void tc_set16(void *p, unsigned v);
void tc_set32(void *p, unsigned long v);

/* --- what a stage has to say -------------------------------------------------------------- */

enum { TC_NOTE, TC_WARNING, TC_ERROR, TC_FATAL };       /* TC_FATAL: the run cannot go on (memory) */

#define TC_MAX_ERRORS 20

struct tc_diag {
    void (*say)(void *ctx, int kind, const char *file, int line, const char *text);
    void *ctx;
    int errors, warnings;       /* counted by tc_say(); TC_FATAL counts as an error */
    int fatal;                  /* a TC_FATAL was said */
    int max_errors;             /* 0: TC_MAX_ERRORS. After that many, tc_say() says once that it
                                   stops and tc_too_many() is true: the stage ends its run */
    int quiet_warnings;         /* -w: warnings are counted and not said */
};

/* file may be NULL (no place), line 0 (the file as a whole). text has no newline at its end. */
void tc_say(struct tc_diag *d, int kind, const char *file, int line, const char *fmt, ...) TC_PRINTF(5, 6);
void tc_vsay(struct tc_diag *d, int kind, const char *file, int line, const char *fmt, va_list ap);
int tc_too_many(const struct tc_diag *d);
int tc_status(const struct tc_diag *d, const struct tc_buf *out);       /* 0, 1 or 2, as the rules above:
                                   2 when fatal or out->failed (out may be NULL), 1 when errors */

/* The usual sink: "file:line: error: text" on stderr, or "tool: error: text" without a file.
   tool must stay valid while d is used. */
void tc_diag_stderr(struct tc_diag *d, const char *tool);

/* --- files -------------------------------------------------------------------------------- */

#define TC_FILE_MAX ((size_t)16 << 20)          /* a source, an object or an archive member read whole */

/* How cpp reads a file, so that a test can serve files from memory. load appends the whole file
   to out and returns 0, or a negative errno (-ENOENT when there is none: cpp then tries the next
   folder). */
struct tc_files {
    int (*load)(void *ctx, const char *path, struct tc_buf *out);
    void *ctx;
};

/* The real one, for a program's main (it makes system calls, so it is in tcfile.c, which a stage
   never links for itself): open, read to the end, close. -EFBIG past limit (0: TC_FILE_MAX). */
int tc_load_file(const char *path, struct tc_buf *out, size_t limit);
int tc_files_real(void *ctx, const char *path, struct tc_buf *out);     /* a struct tc_files' load */

/* --- cpp: the preprocessor (user/cc/cpp/) ------------------------------------------------- */

struct cpp_opts {
    const struct tc_files *files;               /* never NULL */
    const char *const *include_dirs;            /* -I, in order: "x" after the file's own folder, and <x> */
    int n_include_dirs;
    const char *const *sys_dirs;                /* after those, for both forms: /initrd/include */
    int n_sys_dirs;
    const char *const *defines;                 /* -D: "NAME" (as 1) or "NAME=text", in order with undefs */
    int n_defines;
    const char *const *undefs;                  /* -U: applied after the predefined names and defines */
    int n_undefs;
    int no_markers;                             /* -P */
    const char *date, *time;                    /* __DATE__ and __TIME__ as C wants them ("Nov 22 2026",
                                                   "12:00:00"); NULL: the standard's "??? ?? ????" forms */
    int assembler;                              /* 11/25/26: the text is assembly (cc's .S files), not C: a line
                                                   whose # is followed by no directive's name goes through as it
                                                   is (assemblers take # for a comment), a quote need not close
                                                   on its line, and __ASSEMBLER__ is defined as 1 */
};

/* path is read through o->files; "-" is not known here (a main reads standard input and serves it). */
int cpp_run(const struct cpp_opts *o, const char *path, struct tc_buf *out, struct tc_diag *d);

/* --- cc1: the compiler proper (user/cc/cc1/) ---------------------------------------------- */

struct cc1_opts {
    const char *name;                           /* the file's name until the first marker says another */
    int warn_all;                               /* -Wall */
};

/* text need not end with a 0; len bytes of it are read. */
int cc1_run(const struct cc1_opts *o, const char *text, size_t len, struct tc_buf *out, struct tc_diag *d);

/* --- as: the assembler (user/cc/as/) ------------------------------------------------------ */

struct as_opts {
    const char *name;                           /* for messages only; an object's STT_FILE symbols come from the
                                                   text's own .file "name" lines, as GNU's as has it, so the same
                                                   text gives the same bytes however it was named (11/25/26) */
};

int as_run(const struct as_opts *o, const char *text, size_t len, struct tc_buf *out, struct tc_diag *d);

/* --- ld: the linker (user/cc/ld/) --------------------------------------------------------- */

#define TC_LD_BASE 0x40000000ul                 /* USER_START: where a SurfOS program is loaded */
#define TC_LD_TOP  0x7fc00000ul                 /* and where it ends: the 4 MB below 2 GB are its stack's. 11/30/26:
                                                   here, so that the three stages that hold a program to it (cc1
                                                   for a file's static storage, as for a section, ld for the
                                                   whole) cannot come apart */

struct ld_input {
    const char *name;                           /* for messages: the path as the user gave it */
    const char *data;                           /* an object or an archive, whole; the caller's */
    size_t len;
};

struct ld_opts {
    const char *entry;                          /* NULL: "_start" */
    unsigned long base;                         /* 0: TC_LD_BASE */
    int gc_sections;                            /* keep only what the entry reaches */
    int strip;                                  /* -s: no symbol table in the output */
    struct tc_buf *map;                         /* -M: a map as text, or NULL */
};

/* The inputs in command-line order; an archive is searched again while it still resolves anything. */
int ld_run(const struct ld_opts *o, const struct ld_input *in, int n, struct tc_buf *out, struct tc_diag *d);

#endif
