/*
SurfOS user program: wstory
--------------------
File: zmachine.h  Date: 12/10/26
--------------------
A Z-machine (zmachine.c): the virtual machine that interactive fiction's story files run on,
versions 1 to 5, 7 and 8, as "The Z-Machine Standards Document" 1.1 (Graham Nelson, 1997-2014)
describes it; saved games are Quetzal files (Martin Frost's "Quetzal: Z-machine Common Save-File
Format Standard" 1.4). Version 6 (pictures and mouse windows) is refused.

The machine makes no system call: it runs a story held in memory until it needs something of the
program (a line typed, a key, a file to save to or read from) or stops, and writes what it prints
to the screen model (screen.h). The program answers and runs it again:

    zm_load(z, bytes, n, screen) once; then zm_run(z, budget) until it says what it waits for:
      ZM_LINE    a line: zm_line(z, text, terminator)
      ZM_KEY     a key: zm_key(z, zscii)
      ZM_SAVE    a file to write: zm_save_data(z, &len) gives the bytes, zm_saved(z, ok) the outcome
      ZM_RESTORE a saved game: zm_restore(z, bytes, n) (0 bytes: none chosen)
      ZM_QUIT    the story ended; ZM_ERROR the story did something no machine can (zm_error(z) says what)
      ZM_RUNNING the budget of instructions ran out: run again (the program stays responsive)

A story file comes from anywhere, so everything it says is checked: every address against the
memory's size, every store into the static part refused, the stacks and the call depth bounded;
an error stops the story, never the program.
*/
#ifndef _WSTORY_ZMACHINE_H
#define _WSTORY_ZMACHINE_H

#include "screen.h"

#define ZM_MAX_FILE (512u * 1024u)      /* version 8's largest story */
#define ZM_STACK 4096                   /* words of the evaluation stack, all frames together */
#define ZM_FRAMES 256                   /* routine calls deep */
#define ZM_UNDO 4                       /* save_undo's states kept */
#define ZM_STREAM3 16                   /* output stream 3's tables nested */
#define ZM_CAPTURE 160                  /* the status line's room name, bytes */

enum { ZM_RUNNING, ZM_LINE, ZM_KEY, ZM_SAVE, ZM_RESTORE, ZM_QUIT, ZM_ERROR };

/* read_char's keys and the line's terminators in ZSCII (the standard's section 3.8) */
#define ZK_DELETE 8
#define ZK_RETURN 13
#define ZK_ESCAPE 27
#define ZK_UP 129
#define ZK_DOWN 130
#define ZK_LEFT 131
#define ZK_RIGHT 132
#define ZK_F1 133

struct zframe {
    unsigned pc;                        /* where the caller goes on */
    unsigned short locals[15];
    unsigned char nlocals, argc;        /* argc: the arguments given */
    short store;                        /* the variable the result goes to, -1 none (a call_n), -2 an interrupt's */
    unsigned short sp;                  /* the evaluation stack's height when the routine began */
};

struct zundo {                          /* save_undo's copy */
    unsigned char *dyn;                 /* the dynamic memory */
    unsigned short stack[ZM_STACK];
    struct zframe frames[ZM_FRAMES];
    unsigned sp, fp, pc;
    int store;                          /* where save_undo's result goes */
    int used;
};

struct zm {
    unsigned char *mem;                 /* the story, its dynamic part as the story changes it */
    unsigned char *orig;                /* the dynamic part as the file has it (restart, Quetzal's CMem) */
    unsigned size;                      /* the file's bytes (what the header says, or less) */
    int version;
    unsigned dyn_end, static_end;       /* the static part begins at dyn_end; high memory from the header */
    unsigned pc, start_pc;
    unsigned short stack[ZM_STACK];
    unsigned sp;
    struct zframe frames[ZM_FRAMES];
    unsigned fp;                        /* frames in use: frames[fp - 1] the routine running (0: the main routine,
                                           version 6's alone have a frame for it) */
    unsigned abbrevs, objects, globals, dict, alphabet, terminators, unicode;
    int state;
    char error[96];
    struct screen *scr;
    /* the read waiting: its buffers, and the store of read_char or aread (versions 5 on) */
    unsigned text_buf, parse_buf;
    int read_store;
    /* save and restore waiting */
    unsigned char *save_buf;
    unsigned save_len;
    int save_store, save_branch;        /* version 4 on: a store; versions 1 to 3: a branch */
    unsigned save_branch_pc;            /* where the branch is read from */
    /* output stream 3 */
    unsigned s3_table[ZM_STREAM3];
    unsigned s3_len[ZM_STREAM3];
    int s3_depth;
    int screen_on;                      /* output stream 1 */
    /* the generator: predictable after random(-n) */
    unsigned rng, rng_seq, rng_seq_max;
    struct zundo undo[ZM_UNDO];
    int undo_next;
    unsigned long steps;                /* instructions run, in all */
    char *capture;                      /* the status line's room name being printed */
    int cap_n;
};

int zm_load(struct zm *z, const unsigned char *file, unsigned n, struct screen *scr, unsigned seed);  /* 0, or -1 and
                                           zm_error() says why */
void zm_free(struct zm *z);
void zm_resized(struct zm *z);         /* the screen model's new size into the header */
int zm_run(struct zm *z, unsigned long budget);
void zm_line(struct zm *z, const char *utf8, int terminator);
void zm_key(struct zm *z, int zscii);
const unsigned char *zm_save_data(struct zm *z, unsigned *len);
void zm_saved(struct zm *z, int ok);
void zm_restore(struct zm *z, const unsigned char *data, unsigned n);
const char *zm_error(const struct zm *z);
int zm_restart(struct zm *z);
void zm_status_line(struct zm *z);     /* versions 1 to 3: the status line drawn now */
int zm_unicode_to_zscii(const struct zm *z, unsigned cp);   /* 0 when it has none */

/* the story's header, for the window's title and tests */
unsigned zm_release(const struct zm *z);
void zm_serial(const struct zm *z, char out[7]);

#endif
