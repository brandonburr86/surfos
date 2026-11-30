/*
SurfOS make: what its files share
----------------------
File: mk.h      Date: 11/22/26
----------------------
make reads makefiles and brings targets up to date: POSIX's make with the parts of GNU's that
people's makefiles count on (docs/superpowers/plans/2026-11-22-c-toolchain.md, "make"; the page is
rootfs/man/make.txt, the account docs/superpowers/plans/2026-11-22-c-toolchain-make.md).

    mkutil.c    memory that goes all at once, names, words, % and wildcard patterns, a sort
    mkvar.c     macros: the table, who may set what, the environment's part
    mkexpand.c  $(...) and the functions
    mkread.c    a makefile's lines: continuations, comments, conditionals, include, define,
                assignments, rules and their recipes
    mkrule.c    targets, pattern rules, the old suffix rules, the search for an implicit rule
    mkbuild.c   what is out of date, the order, the recipes, the messages, -p
    mkargs.c    the command line and MAKEFLAGS
    main.c      the program: the only file that makes a system call

Everything but main.c reaches the world through struct mk_host, so tests/host/test_make.c gives it
files, a clock and commands of its own. It never prints and never exits: text for standard output
goes through the host's print, everything else through the struct tc_diag it was given. All its
memory is tc_malloc()'s, and mk_free() leaves none.

The rule for times is SurfOS's, not GNU's: a target is out of date when it is missing or NOT NEWER
than a prerequisite. FAT keeps two-second steps and nothing can set a file's time, so with GNU's
rule (older than) a change inside the step of the last build would be missed for ever. To keep a
build from being repeated for that reason alone, make waits before a recipe until the clock is
past the step of the newest prerequisite (MK_STEP; mkbuild.c).

A makefile is untrusted: the limits below are checked with a message and the line, and nothing
recurses on the input without one of them.

This source is in the language SurfOS's own compiler takes (the brief, "It compiles itself").
*/

#ifndef _MK_H
#define _MK_H

#include <stddef.h>
#include "tc.h"

/* --- limits ------------------------------------------------------------------------------- */

#define MK_FILE_MAX      ((size_t)4 << 20)      /* a makefile */
#define MK_TEXT_MAX      ((size_t)1 << 20)      /* what one line may expand to; a macro's value */
#define MK_NAME_MAX      1024                   /* a target's or a macro's name */
#define MK_EXPAND_DEPTH  64                     /* references inside references */
#define MK_STEPS_MAX     5000000L               /* references, words matched and names tried for one line */
#define MK_INCLUDE_DEPTH 16
#define MK_COND_DEPTH    64                     /* conditionals inside conditionals */
#define MK_GRAPH_DEPTH   200                    /* a target's prerequisite's prerequisite's ... */
#define MK_SEARCH_MAX    5000000L               /* steps of the search for one target's implicit rule: a net, never a decision */
#define MK_CHAIN_NET     2000                   /* implicit rules one after another: the stack's net, likewise */
#define MK_GLOB_MAX      4096                   /* names one wildcard gives */
#define MK_CALL_ARGS     32                     /* $(call)'s arguments, and or's and and's */
#define MK_STEP          2                      /* seconds: FAT's step for a file's time */

/* --- the world ---------------------------------------------------------------------------- */

struct mk_host {
    void *ctx;
    /* The file's bytes appended to out: 0, or a negative errno. "-" is standard input. */
    int (*load)(void *ctx, const char *path, struct tc_buf *out);
    /* 1 and its time in seconds when path is there (a file or a folder), 0 when not. */
    int (*mtime)(void *ctx, const char *path, unsigned long *t);
    unsigned long (*now)(void *ctx);            /* the clock the files' times are on */
    void (*wait)(void *ctx);                    /* about a second goes by */
    /* A recipe line through the shell: its exit status (0 to 255), or a negative errno when it
       could not be started. */
    int (*run)(void *ctx, const char *cmd);
    /* $(shell): what the command writes appended to out; the status as run's. */
    int (*shell)(void *ctx, const char *cmd, struct tc_buf *out);
    /* The names in a folder, each followed by a 0, in any order, without . and ..: 0, or a
       negative errno. */
    int (*list)(void *ctx, const char *dir, struct tc_buf *out);
    void (*print)(void *ctx, const char *text, size_t n);       /* standard output, in order with the commands' */
    /* For the commands: name gets the value, or with NULL leaves the environment. 0 or negative. */
    int (*setenv)(void *ctx, const char *name, const char *value);
    int (*remove)(void *ctx, const char *path);                 /* .DELETE_ON_ERROR: 0 or negative */
    /* The file system finds a file whatever the case of its name (FAT): then an implicit rule's source is
       taken by the spelling its folder has, read through list, so that x.S is never the .s rule's. 0 on a
       host where the other makes go by the name the rule asked for. */
    int folds_case;
};

struct mk_opts {
    int dry_run;                /* -n: say the commands, run only those with + or $(MAKE) */
    int silent;                 /* -s */
    int keep_going;             /* -k */
    int always;                 /* -B: everything is out of date */
    int question;               /* -q: status 1 when something would run, and nothing runs */
    int print_db;               /* -p */
    int ignore_errors;          /* -i */
    int no_builtin;             /* -r: no built-in rules (the macros stay) */
    int env_overrides;          /* -e: the environment's macros beat the makefile's */
    int no_wait;                /* --no-wait: never wait for the clock (the header says why it does) */
};

/* Where a macro's value came from, in the order of who wins: a later kind replaces an earlier. */
enum {
    MK_O_UNDEFINED, MK_O_DEFAULT, MK_O_ENV, MK_O_FILE, MK_O_ENV_OVERRIDE, MK_O_CMDLINE, MK_O_OVERRIDE,
    MK_O_AUTOMATIC
};

struct mk;

/* d must outlive the struct mk. NULL when there is no memory (said). The built-in macros and,
   without o->no_builtin, the built-in rules are there afterwards. */
struct mk *mk_new(const struct mk_host *h, struct tc_diag *d, const struct mk_opts *o);
void mk_free(struct mk *m);

/* A macro from outside: the environment (MK_O_ENV), the command line (MK_O_CMDLINE), main's own
   (MK_O_DEFAULT). exported: the commands get it in their environment. 0, or -1 (said). */
int mk_define(struct mk *m, const char *name, const char *value, int origin, int exported);

/* Reads a makefile through the host. optional: a file that is not there is no error.
   0, or 2 for a mistake in it or trouble (said, with the line). */
int mk_read(struct mk *m, const char *path, int optional);

/* Brings the goals up to date (none: the makefile's first target). 0; 1 with -q when something
   is out of date; 2 when a command failed, a target has no rule, or for trouble. */
int mk_build(struct mk *m, const char *const *goals, int ngoals);

/* --- the command line (mkargs.c) ---------------------------------------------------------- */

struct mk_list {
    char **v;                   /* n strings, each tc_strdup()'s */
    int n, cap;
};

struct mk_cmdline {
    struct mk_opts o;
    struct mk_list files;       /* -f */
    struct mk_list dirs;        /* -C */
    struct mk_list defs;        /* NAME=value */
    struct mk_list goals;
    int version, help;
    int print_dir;              /* -w: 1; --no-print-directory: -1 */
    int jobs_said;              /* -j was given: one job at a time all the same */
};

void mk_cmdline_init(struct mk_cmdline *c);
void mk_cmdline_free(struct mk_cmdline *c);
/* The words of a command line (argv[1] on), or of MAKEFLAGS: 0, or 2 (said) for one that is not
   known or lacks its argument, or for no memory. */
int mk_args_parse(struct mk_cmdline *c, int argc, char *const *argv, struct tc_diag *d);
int mk_flags_parse(struct mk_cmdline *c, const char *makeflags, struct tc_diag *d);
/* MAKEFLAGS as the makefiles left it, once they are read: what they added is in force from then on (c and m). */
int mk_flags_reread(struct mk *m, struct mk_cmdline *c);
/* MAKEFLAGS for the makes that the commands start: the letters, then the macros. 0 or -1. */
int mk_flags_text(const struct mk_cmdline *c, struct tc_buf *out);
extern const char mk_usage[];

/* --- inside ------------------------------------------------------------------------------- */

struct mk_macro {
    struct mk_macro *hnext;     /* the same bucket */
    struct mk_macro *next;      /* in the order they were first set, for -p */
    char *name;
    char *value;                /* tc_malloc()'s; never NULL */
    unsigned char origin;       /* MK_O_ */
    unsigned char recursive;    /* expanded when used (=), not when set (:=) */
    unsigned char exported;
    unsigned char busy;         /* being expanded: a reference to itself is said, not followed */
    unsigned char env;          /* the environment has it: unexport must take it out again */
    unsigned char contested;    /* something weaker tried to set it (origin says "environment override" only then) */
};

struct mk_line {
    struct mk_line *next;
    char *text;                 /* one command as the makefile has it, its tab gone */
    int line;
};

struct mk_cmd {                 /* a recipe; the targets of one rule share it */
    struct mk_line *first, *last;
    const char *file;
    int line;
    unsigned char builtin;      /* replaced without a warning */
};

struct mk_file;

struct mk_dep {
    struct mk_dep *next;
    struct mk_file *file;
    unsigned char order_only;   /* after |: built first, and never a reason to rebuild */
    unsigned char dropped;      /* it closed a circle */
};

enum { MK_NEW, MK_BUSY, MK_DONE };

struct mk_file {
    struct mk_file *hnext;
    struct mk_file *next;       /* in the order the makefiles named them */
    char *name;
    struct mk_dep *deps, *deps_tail;
    struct mk_cmd *cmd;         /* NULL: no recipe (one without lines is still a recipe) */
    const char *stem;           /* what % matched, for $* */
    unsigned long mtime;
    unsigned long mark;         /* against a name twice in $^ */
    unsigned char is_target;    /* a rule names it at the left */
    unsigned char mentioned;    /* it "ought to exist": a makefile's rule names it, it is a goal, or a rule in force needs it */
    unsigned char phony, silent, ignore;
    unsigned char precious;     /* .PRECIOUS: never deleted, whatever .DELETE_ON_ERROR says */
    unsigned char state;        /* MK_NEW, MK_BUSY, MK_DONE */
    unsigned char failed;
    unsigned char stat_done, exists;
    unsigned char newest;       /* remade just now, as far as anything that depends on it goes */
    unsigned char searched;     /* the implicit rule search was made (or a search for a target above gave it its rule) */
    unsigned char spelled;      /* on a host that folds case: the folder has the name in exactly this spelling */
    unsigned char impossible;   /* its search as a rule's missing prerequisite failed once: never made by an implicit rule in this run */
    unsigned char chain;        /* a file in the middle of a chain of implicit rules: the search found it its rule and no makefile
                                   names it; or one that .SECONDARY or .INTERMEDIATE names */
    unsigned char look_res;     /* what looking through it found, for the target look_top in the pass look_gen (mkbuild.c) */
    unsigned long look_gen;
    struct mk_file *look_top;
    unsigned char suffix_rule;  /* ".c.o": a rule's name, no file */
    unsigned char is_goal;
};

struct mk_prule {               /* a pattern rule: one target with a % in it */
    struct mk_prule *next;      /* in the makefiles' order */
    char *target;
    struct mk_pdep *deps;
    struct mk_cmd *cmd;
    unsigned char any;          /* the target is % alone */
    unsigned char in_use;       /* in the chain being tried: not twice */
    /* set when the last makefile is read (mk_rules_index()): */
    unsigned long seq;          /* its place in that order */
    const char *post;           /* the target's text after the %, post_len bytes */
    size_t post_len;
    struct mk_prule *chain;     /* the next rule in its bucket of by_post, or of the others */
};

struct mk_pdep {
    struct mk_pdep *next;
    char *name;                 /* with or without a % */
    unsigned char order_only;
};

struct mk_chunk;

#define MK_HASH 1024            /* buckets, for the macros and the rules; the files' table begins with as many */

struct mk {
    const struct mk_host *host;
    struct tc_diag *diag;
    struct mk_opts o;
    struct mk_chunk *chunks;                    /* mk_alloc()'s memory */
    struct mk_macro *macros[MK_HASH], *macro_first, *macro_last;
    struct mk_file **files, *files_first[MK_HASH];      /* the files by name: the table grows with them (mk_file_get()) */
    size_t file_buckets, file_count;
    struct mk_file *file_first, *file_last;
    struct mk_prule *prules, *prules_tail;
    struct mk_prule **by_post;                  /* MK_HASH buckets: the rules "%suffix", by the suffix */
    struct mk_prule *others;                    /* the rest: a prefix before the %, a / in it, or % alone */
    struct mk_cmd *default_cmd;                 /* .DEFAULT's */
    struct tc_buf suffixes;                     /* .SUFFIXES: each followed by a 0 */
    struct mk_file *goal;                       /* the first target of the makefiles */
    int nomem;                                  /* memory ran out: said once, and everything ends */
    int stop;                                   /* a mistake was said: the reading or the build ends */
    int all_silent, all_ignore;                 /* .SILENT: and .IGNORE: with no names */
    int all_secondary;                          /* .SECONDARY: with no names: every file waits until it is needed (mkbuild.c) */
    unsigned long look_gen;                     /* goes up for every target's first pass over its prerequisites */
    int delete_on_error;
    struct tc_buf precious;                     /* .PRECIOUS's patterns, each followed by a 0 */
    struct tc_buf own_suffixes;                 /* the suffixes the makefiles named: all that -r leaves */
    int export_all;                             /* export alone */
    int builtin;                                /* the built-in text is being read */
    int rules_done;                             /* the suffix rules were made pattern rules */

    /* reading */
    const char *file;                           /* for messages: the makefile being read, or a recipe's */
    int line;
    int include_depth;

    /* expanding */
    int depth;
    long steps;
    struct mk_file *cur;                        /* the target whose recipe is expanded: $@ and the rest */

    /* building */
    long search_steps;                          /* steps of the search for the target being searched for */
    long search_max;                            /* its net, MK_SEARCH_MAX (a test sets a smaller one) */
    long search_total;                          /* and in the whole run (a test reads it) */
    int search_over, search_deep;               /* that search passed MK_SEARCH_MAX, or MK_CHAIN_NET */
    long ncmds;                                 /* commands run, or said under -n */
    int question_hit;                           /* -q found a target out of date */
    int failed_for_real;                        /* a recipe failed or a target had no rule: not only -q's "out of date" */
    int future_said;
    unsigned long clock;                        /* the clock as last read (mkbuild.c, ahead_of_clock()) */
    int env_stale;                              /* a macro was set since the commands' environment was */
    int env_busy;
    unsigned long gen;                          /* for mk_file.mark */
};

/* mkutil.c */
struct mk_str {
    const char *p;
    size_t n;
};
void *mk_alloc(struct mk *m, size_t n);         /* zeroed; freed by mk_free() only. NULL: m->nomem is set */
char *mk_strn(struct mk *m, const char *s, size_t n);
void mk_chunks_free(struct mk *m);
void mk_nomem(struct mk *m);                    /* says it once */
unsigned mk_hash(const char *s, size_t n);
unsigned long mk_hash_whole(const char *s, size_t n);
int mk_blank(int c);                            /* a space or a tab */
int mk_space(int c);                            /* those, and the line ends */
int mk_word(const char **p, const char *end, struct mk_str *w);         /* the next word: 1, or 0 at the end */
size_t mk_trim(const char **p, size_t n);       /* without the blanks at both ends: the new length */
int mk_pat_match(const char *pat, size_t pn, const char *w, size_t wn, struct mk_str *stem);
int mk_pat_put(struct tc_buf *out, const char *pat, size_t pn, const char *stem, size_t sn);
int mk_has_glob(const char *s, size_t n);
int mk_glob_match(const char *pat, size_t pn, const char *name, size_t nn);
void mk_sort(struct mk_str *v, size_t n);
size_t mk_dir_len(const char *s, size_t n);     /* the part up to and with the last / */
int mk_suffix_at(const char *s, size_t n);      /* where the suffix's dot is, or -1 */
int mk_known_suffix(struct mk *m, const char *s, size_t n);     /* is s one of .SUFFIXES? */
size_t mk_ends_with_suffix(struct mk *m, const char *name, size_t n);   /* that suffix's length, or 0 */
void mk_error(struct mk *m, const char *fmt, ...) TC_PRINTF(2, 3);      /* at m->file:m->line, and m->stop */
void mk_warn(struct mk *m, const char *fmt, ...) TC_PRINTF(2, 3);

/* mkvar.c */
struct mk_macro *mk_macro_find(struct mk *m, const char *name, size_t n);
/* 0 set, 1 left alone because what is there outranks origin, -1 no memory or a bad name (said) */
int mk_macro_set(struct mk *m, const char *name, size_t n, const char *value, size_t vn, int origin, int recursive);
void mk_macro_undefine(struct mk *m, const char *name, size_t n);
const char *mk_origin_name(int origin);
void mk_macros_free(struct mk *m);
int mk_export_all(struct mk *m);                /* the exported macros into the commands' environment, once */

/* mkexpand.c */
int mk_expand(struct mk *m, const char *s, size_t n, struct tc_buf *out);       /* 0, or -1 (said) */
int mk_glob(struct mk *m, const char *pat, size_t n, struct tc_buf *out, int *count);   /* names, each with a 0 */
int mk_put(struct mk *m, struct tc_buf *out, const char *s, size_t n);          /* 0, or -1 past MK_TEXT_MAX */
const char *mk_ref_end(const char *s, const char *end);         /* s[0] is ( or {: its partner, or NULL */
const char *mk_find_outside(const char *s, const char *end, int c);     /* the first c in no $(...), or NULL */
int mk_shell(struct mk *m, const char *cmd, size_t n, struct tc_buf *out);      /* $(shell) and != */

/* mkread.c */
int mk_read_text(struct mk *m, const char *name, const char *text, size_t len);

/* mkrule.c */
struct mk_file *mk_file_get(struct mk *m, const char *name, size_t n, int create);
int mk_file_dep(struct mk *m, struct mk_file *f, struct mk_file *dep, int order_only);
int mk_prule_add(struct mk *m, const char *target, size_t tn, struct mk_pdep *deps, struct mk_cmd *cmd);
int mk_rules_finish(struct mk *m);              /* after the last makefile: the suffix rules */
int mk_implicit(struct mk *m, struct mk_file *f);       /* gives f a rule's prerequisites and recipe: 1, 0 none, -1 */
int mk_exists(struct mk *m, struct mk_file *f); /* by the host, once until mk_restat() */
void mk_restat(struct mk_file *f);

/* mkbuild.c */
int mk_auto(struct mk *m, const char *name, size_t n, struct tc_buf *out);      /* $@ and the rest: 1 when name is one */
int mk_print_db(struct mk *m);

#endif
