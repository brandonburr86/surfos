/*
SurfOS C toolchain: the preprocessor, what its files share
----------------------
File: cpp.h     Date: 11/22/26
----------------------
cpp_run() (../tc.h) turns C source into the text the compiler proper reads. Its files:

    lex.c       a file's text made ready (line splices out), and cut into preprocessing tokens
    cpp.c       cpp_run() itself: a run's memory, names, messages and the text it writes
    direct.c    the files open inside one another, and the lines that start with #
    macro.c     #define, and a macro's replacement
    expr.c      the value of an #if

Everything of a run hangs from one struct cpp on cpp_run()'s stack, so two runs never meet. Memory
is of two kinds. What lasts (names, macros, the open files) is allocated piece by piece and freed
when it is done with or when the run ends. Tokens live in an arena that is emptied whenever no
token is in flight: at the top of the text, between one line's macros and the next.

Written from ISO C99 (6.4 and 6.10, and 5.1.1.2 for the phases); the replacement of macros follows
the algorithm Dave Prosser wrote for the committee that drafted C89, in which every token carries
the set of macros it must not be replaced by (its hide set). The sets are kept as the trees of
Okasaki and Gill's "Fast Mergeable Integer Maps" (1998).

No work here grows faster than what the budgets count, and no memory that lasts. CPP_BUDGET is a line's: a
token, its spelling, the nodes and the steps of the hide sets. CPP_RUN_BUDGET is the whole run's: all that
its lines spent; every token, line's end and directive read, in a group that is left out too; the steps
along a chain of names past the first few, since names can be chosen to fall on one chain; and what stays
to the run's end or is held long: a new name, a file's name, the bytes of a file opened, the places of its
line splices, the bytes written. The files a run opens are counted too (CPP_FILES_MAX).
*/

#ifndef _CPP_H
#define _CPP_H

#include <stddef.h>
#include "../tc.h"

/* --- limits, each with a message ---------------------------------------------------------- */

#define CPP_INCLUDE_MAX 64              /* #include inside #include */
#define CPP_COND_MAX    256             /* #if inside #if */
#define CPP_NEST_MAX    200             /* macro calls inside a call's arguments, and ( in an #if: both recurse */
#define CPP_BUDGET      1000000l        /* what one line and its macros may cost before the arena is emptied: a
                                           token, 32 bytes of spelling, 2 nodes of a hide set or CPP_WALK steps
                                           through hide sets count 1 */
#define CPP_WALK        16
#define CPP_WALK_NODE   8               /* what a new node costs, in steps */
#define CPP_RUN_BUDGET  100000000ul     /* what a whole run may cost, counted as CPP_BUDGET is and never given
                                           back; and a file opened counts 1 for every 32 bytes of it, times the
                                           files it is opened inside of */
#define CPP_CHAIN_FREE  8               /* steps along a chain of names that cost nothing: each one more counts 1 */
#define CPP_NAME_COST   32              /* what a new name costs the run, or a new record of a file's name, since it is
                                           kept to the run's end; and every 2 bytes of it one more */
#define CPP_OUT_BYTES   2               /* bytes of the text written that cost the run 1 */
#define CPP_FILES_MAX   100000l         /* files a run opens, counting each time one is opened */
#define CPP_HASH        4096            /* chains of names to begin with; a power of 2. It doubles as they fill */
#define CPP_HS_HASH     4096            /* chains of hide sets' nodes to begin with, likewise */
#define CPP_LINE_MAX    2147483647l     /* #line's largest */

/* --- tokens ------------------------------------------------------------------------------- */

enum {
    T_EOF, T_NL,                        /* only the lexer gives these: the text's end, a line's end */
    T_IDENT, T_NUMBER, T_CHAR, T_STRING, T_PUNCT,
    T_OTHER,                            /* one byte that is nothing else: $ @ \ `, a quote never closed, a byte over 127 */
    T_HEADER,                           /* <name> or "name" after #include */
    T_PLACEMARKER                       /* an empty argument beside ##, inside a replacement only */
};

/* The punctuators, in cpp_punct[]'s order: longest first, so the first that matches is the token. */
enum {
    P_HASHHASH2,                                                /* %:%: */
    P_ELLIPSIS, P_SHLEQ, P_SHREQ,
    P_ARROW, P_INC, P_DEC, P_SHL, P_SHR, P_LE, P_GE, P_EQ, P_NE, P_ANDAND, P_OROR, P_MULEQ, P_DIVEQ, P_MODEQ,
    P_ADDEQ, P_SUBEQ, P_ANDEQ, P_XOREQ, P_OREQ, P_HASHHASH,
    P_LBRACKET2, P_RBRACKET2, P_LBRACE2, P_RBRACE2, P_HASH2,    /* <: :> <% %> %: */
    P_LBRACKET, P_RBRACKET, P_LPAREN, P_RPAREN, P_LBRACE, P_RBRACE, P_DOT, P_AND, P_STAR, P_PLUS, P_MINUS,
    P_TILDE, P_NOT, P_SLASH, P_PERCENT, P_LT, P_GT, P_XOR, P_OR, P_QUESTION, P_COLON, P_SEMI, P_ASSIGN,
    P_COMMA, P_HASH,
    P_COUNT
};

extern const char *const cpp_punct[P_COUNT];

struct macro;

/* A name: every identifier of the run has one, kept to the run's end, so a token names it by address. */
enum { S_NONE, S_FILE, S_LINE, S_DATE, S_TIME, S_DEFINED, S_VA_ARGS, S_HAS_INCLUDE, S_PRAGMA };

struct seen;

struct sym {
    struct sym *next;                   /* in its chain */
    struct macro *macro;                /* NULL: not defined */
    struct seen *seen;                  /* the name is a path that was read: what is known of the file */
    unsigned long hash;
    unsigned long id;                   /* the names' numbers in the order they were met: a hide set's keys */
    size_t len;
    int pidx;                           /* while a #define is read: which parameter this is, from 1 */
    unsigned char special;              /* S_*: a name the preprocessor itself knows */
    char name[];                        /* with a 0 */
};

/* A file's name as messages, markers and __FILE__ show it: one for every file opened (so two readings of
   one file are two), and one for every #line that changes the name. Kept to the run's end. */
struct fname {
    struct fname *next;
    char name[];
};

/* A hide set: the macros whose replacement a token came out of, as a tree over the names' numbers. A leaf
   is one name; a branch stands over the names that agree above its bit, those with the bit clear on its
   left. A node is never changed once made, and there is one node of a kind (they are found again through
   a table), so that a set has one shape and two sets made alike are the same pointer, whatever way they
   were made. NULL is the empty set. */
struct hs {
    struct hs *l, *r;                   /* a branch's; NULL in a leaf */
    unsigned long key;                  /* a leaf: the name's number. A branch: the bits its names share above bit */
    unsigned long bit;                  /* a branch: the one bit that parts l from r. 0 in a leaf */
    unsigned long hash;                 /* of what it holds: the same on every host */
    struct hs *next;                    /* in its chain of the table */
};

/* A chain of the nodes' table. The nodes go with the arena, so the table is forgotten with it: a chain
   is empty unless its age is the table's. */
struct hs_chain {
    struct hs *head;
    unsigned long age;
};

struct tok {
    struct tok *next;
    const char *s;                      /* the spelling: a name's, cpp_punct[]'s, or bytes in the arena */
    size_t n;
    struct sym *sym;                    /* T_IDENT */
    struct hs *hs;
    struct fname *file;                 /* where it is from, or for a macro's tokens where the macro was named */
    int line;
    unsigned char kind, punct;          /* T_*; P_* when T_PUNCT */
    unsigned char space;                /* white space came before it */
    unsigned char bol, indent;          /* it began its line, after that many columns */
    unsigned char noexp;                /* a macro's name that was met where it may not be replaced: never again */
    unsigned char glued;                /* in assembly, the right side of a ## that made no token: no space before it */
};

/* What the lexer gives: a token still in the file's own text. */
struct raw {
    int kind, punct;
    const char *s;
    size_t n;
    int line;
    int space, bol, indent;
};

struct lexer {
    const char *base, *p, *end;
    unsigned long *splice;              /* offsets in the text where a \ and its newline were taken out, rising;
                                           SPLICE_BLANK in one until it was said */
    size_t nsplice, si;                 /* si: how many of them lie before p and are counted in line */
    int line;                           /* of p */
    int bol;                            /* nothing but white space yet on this line */
};

#define LEX_HEADER      1               /* a header name may come: the token after #include */
#define LEX_NOQUOTE     2               /* say nothing about a quote that is not closed (a skipped group, #error's text) */
#define LEX_NOCOMMENT   4               /* nor about a comment (the text ## made) */
#define LEX_QUIET       (LEX_NOQUOTE | LEX_NOCOMMENT)

#define SPLICE_BLANK    0x80000000ul    /* in a splice's offset: blanks stood between the \ and its newline */
#define SPLICE_LAST     0x40000000ul    /* and: the \ ended the file, with no line after it */
#define SPLICE_AT       0x3ffffffful    /* the offset itself: a file is 16 MB at most */

/* --- macros ------------------------------------------------------------------------------- */

enum { M_TEXT, M_STRINGIFY, M_PASTE };

/* A token of a replacement list. */
struct mtok {
    const char *s;                      /* as struct tok's, but other bytes are in the macro's text */
    size_t n;
    struct sym *sym;
    int param;                          /* the parameter it names (the variable ones are number nparams), or -1 */
    unsigned char kind, punct, space;
    unsigned char op;                   /* M_STRINGIFY: # and its parameter in one; M_PASTE: the ## itself */
};

struct macro {
    struct macro *dead_next;            /* undefined while a replacement may still read it: freed with the arena */
    struct sym **params;
    struct mtok *body;
    char *text;
    int nparams, nbody;
    struct fname *file;                 /* where it was defined */
    int line;
    unsigned char funlike, variadic;
};

/* --- the files being read ----------------------------------------------------------------- */

/* A file that was read once: what lets a second #include of it be skipped. Its path's name points here. */
struct seen {
    struct seen *next;
    struct sym *guard;                  /* the whole file is inside #ifndef guard ... #endif */
    int once;                           /* #pragma once */
};

enum { GUARD_START, GUARD_INSIDE, GUARD_DONE, GUARD_NONE };

struct src {
    struct src *up;                     /* the file that included this one */
    struct fname *name;                 /* as shown; #line changes it */
    char *path;                         /* as opened: "x.h" is looked for beside it */
    struct tc_buf text;
    unsigned long *splice;
    struct lexer lx;
    int cond_base;                      /* the #ifs open when it began: its own are above them */
    struct seen *seen;                  /* NULL for the text the options make */
    int guard;                          /* GUARD_*: how far it has kept the shape of a guarded header */
    int guard_level;
    struct sym *guard_sym;
};

/* The #ifs open. */
#define C_LIVE          1               /* the lines of this group are read */
#define C_TAKEN         2               /* a group of this #if was read, or none may be: no later one is */
#define C_ELSE          4               /* its #else came */
#define C_DEAD          8               /* the #if itself is in a group that is not read */

/* Tokens waiting to be scanned (again), and whether the file follows them. */
struct stream {
    struct tok *head;
    int file;
    int space;                          /* the replacement at head ended in an argument that was empty, with white
                                           space before it: that is before the token the file gives next */
};

struct chunk;

struct cpp_mark {
    struct chunk *chunk;
    size_t used;
    long spent;
};

struct cpp {
    const struct cpp_opts *o;
    struct tc_buf *out;
    struct tc_diag *d;
    int nomem;                          /* an allocation failed: the run ends, status 2 */
    int stop;                           /* the run ends early: a limit, or too many errors */

    struct chunk *chunks;               /* the arena, newest first */
    long spent;                         /* of CPP_BUDGET */
    unsigned long total;                /* of CPP_RUN_BUDGET */
    long files;                         /* opened, of CPP_FILES_MAX */
    int walk;                           /* steps through hide sets not yet charged: CPP_WALK make 1 */
    struct hs_chain *hs_table;          /* hs_size chains */
    size_t hs_size, hs_count;           /* hs_count: the nodes in it at its age */
    unsigned long hs_age;
    int hold;                           /* someone keeps tokens across a read: do not empty the arena */
    int option;                         /* the text being made ready is one -D or -U, not a file */
    struct tc_buf scratch;              /* a spelling being put together */

    struct sym **syms;                  /* nbuckets chains */
    size_t nbuckets;
    unsigned long nsyms;
    struct fname *names;
    struct seen *seen;
    struct macro *dead;

    struct src *src;                    /* the file being read */
    int depth;
    unsigned char cond[CPP_COND_MAX];
    int cond_line[CPP_COND_MAX];
    int ncond;
    int skipping;                       /* the innermost #if's group is not being read */

    struct stream top;                  /* the text itself */
    int nest;

    struct fname *ofile;                /* where the output stands */
    int oline;
    int obol;                           /* at the start of a line */
    int obreak;                         /* a line of the source ended, outside any call's arguments, since the last
                                           token was written */
    int omark;                          /* the next token is written after a marker, wherever it stands */
    struct fname *sfile;                /* where the line of the source being read began: its first token's file */
    int sline;                          /* and line, whatever became of that token */
    size_t opaid;                       /* how much of the text written the run's budget was charged for */
    int pkind, ppunct, plast;           /* the token written last: its kind, and its last byte */
};

/* For tests, as tc_alloc_live is: the steps taken through hide sets and along the chains of names, by every
   run since it was last set to 0, and what the last run that ended had spent of CPP_RUN_BUDGET. A run never
   reads them. */
extern unsigned long cpp_steps, cpp_total;

/* lex.c */
int cpp_clean(struct cpp *c, struct tc_buf *text, unsigned long **splice, size_t *nsplice);
void cpp_lex_init(struct lexer *lx, const char *p, size_t n, unsigned long *splice, size_t nsplice);
void cpp_lex(struct cpp *c, struct lexer *lx, struct raw *r, int flags);
int cpp_need_space(int pkind, int ppunct, int plast, const struct tok *t);

/* cpp.c */
int cpp_setup(struct cpp *c);
void cpp_teardown(struct cpp *c);
void *cpp_alloc(struct cpp *c, size_t n);
int cpp_spend(struct cpp *c, size_t units);
int cpp_spend_run(struct cpp *c, unsigned long units);
void cpp_mark(struct cpp *c, struct cpp_mark *m);
void cpp_release(struct cpp *c, const struct cpp_mark *m);
void cpp_reset(struct cpp *c);
struct sym *cpp_lookup(struct cpp *c, const char *s, size_t n, int make);
struct sym *cpp_intern(struct cpp *c, const char *s, size_t n);
struct fname *cpp_fname(struct cpp *c, const char *name, size_t n);
struct tok *cpp_tok_new(struct cpp *c);
struct tok *cpp_tok_raw(struct cpp *c, const struct raw *r);
struct tok *cpp_tok_text(struct cpp *c, int kind, const char *s, size_t n);
struct tok *cpp_tok_copy(struct cpp *c, const struct tok *t);
void cpp_spell(const struct tok *list, struct tc_buf *b);
int cpp_is(const struct tok *t, int punct);
void cpp_say(struct cpp *c, int kind, int line, const char *fmt, ...) TC_PRINTF(4, 5);
void cpp_say_at(struct cpp *c, int kind, const struct fname *file, int line, const char *fmt, ...) TC_PRINTF(5, 6);
void cpp_emit_pragma(struct cpp *c, struct fname *file, int line, const char *text, size_t n);
void cpp_emit_comment(struct cpp *c, struct fname *file, int line, const char *text, size_t n);

/* direct.c */
enum { READ_ON, READ_PAREN, READ_ARGS };     /* how cpp_read_token() is asked: see there */
struct tok *cpp_read_token(struct cpp *c, int how);
int cpp_push_text(struct cpp *c, const char *shown, const char *path, struct tc_buf *text, struct seen *seen);
void cpp_pop_file(struct cpp *c, int quiet);
void cpp_pragma_once(struct cpp *c);

/* macro.c */
int cpp_hs_has(struct cpp *c, const struct hs *h, unsigned long k);
struct hs *cpp_hs_add(struct cpp *c, struct hs *h, unsigned long k);
struct hs *cpp_hs_union(struct cpp *c, struct hs *a, struct hs *b);
struct hs *cpp_hs_intersect(struct cpp *c, struct hs *a, struct hs *b);
void cpp_define(struct cpp *c, struct tok *t, int line);
void cpp_undef(struct cpp *c, struct tok *t, int line);
void cpp_macro_free(struct macro *m);
struct tok *cpp_expand_next(struct cpp *c, struct stream *st);
struct tok *cpp_expand_list(struct cpp *c, struct tok *list);

/* expr.c */
int cpp_eval(struct cpp *c, struct tok *list, int line);

#endif
