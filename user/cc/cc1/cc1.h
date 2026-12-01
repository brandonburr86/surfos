/*
SurfOS C toolchain: the compiler proper, what its files share
----------------------
File: cc1.h     Date: 11/22/26
----------------------
cc1 turns preprocessed C into AT&T assembly for the i486 and its x87, one function at a time:

    lex.c       the text into tokens; the # line "file" markers
    fp.c        floating constants in integers: the same bits on every host
    type.c      types, their sizes and layout (GCC's for i386), compatibility
    expr.c      expressions into a typed tree, constants folded
    decl.c      declarations, initialisers, function definitions
    stmt.c      statements
    gen.c       the tree into instructions
    data.c      objects with static storage into directives
    cc1.c       cc1_run(), memory, messages, names and scopes

An expression's value is in %eax (%edx:%eax for 64 bits, the x87 stack for floating, an address
in %eax for a structure); operands are pushed and popped; every local is in the frame. There is
no optimiser.

Memory comes from two arenas over tc_malloc(): one for the run (types, file-scope names) and one
that is emptied after every external declaration (the tree). A request never fails as far as its
caller sees: when memory runs out the run is marked stopped, the lexer says the file has ended,
and what little is still asked for comes out of a reserve taken at the start. The same stop ends
the run after TC_MAX_ERRORS errors.

Every name with external linkage in these files starts with c1_ (cc links all four stages).
*/

#ifndef _CC1_H
#define _CC1_H

#include <stddef.h>
#include <stdarg.h>
#include <string.h>
#include "tc.h"

typedef long long i64;                  /* a value of the target's, whatever the host's long is */
typedef unsigned long long u64;

/* --- limits, each with a message ---------------------------------------------------------- */

#define MAX_NEST    150         /* blocks, parentheses, declarators, braces: what the parser recurses on */
#define MAX_HEIGHT  600         /* an expression's tree: what the folder and the generator recurse on */
#define MAX_IDENT   1000        /* an identifier's length */
#define MAX_PARAMS  127
#define MAX_OBJECT  0x7fffffff  /* bytes in an object */
/* What a program's objects of static storage may take. Two limits lie behind it, and this is the smaller: the
   linker places a SurfOS program between TC_LD_BASE (tc.h, 0x40000000) and LD_USER_TOP (user/cc/ld/ldint.h,
   0x7fc00000: the 4 MB under 2 GB are the stack's), and the assembler holds each section to AS_SEC_MAX bytes
   (user/cc/as/as.h, 0x3fffffff). cc1 holds every such object of a file, and all of them together, to it: then
   the assembler takes whatever cc1 lets through, and the linker refuses only what does not fit beside the rest
   of the program, which no one file can know. The three numbers change together or not at all. */
#define MAX_STATIC  (0x7fc00000ul - TC_LD_BASE)
#define MAX_NUMBER  1200        /* characters in a number */

/* --- floating values (fp.c) --------------------------------------------------------------- */

enum { FP_ZERO, FP_NUM, FP_INF, FP_NAN };

/* man * 2^(exp - 63), man's top bit set: the x87's own format, which holds a float and a double too.
   A NaN's exp is its sign where the machine works it out (1: negative), neg its sign in static storage. */
struct fpv {
    int kind, neg, exp;
    u64 man;
};

#define PREC_FLOAT   24
#define PREC_DOUBLE  53
#define PREC_LDOUBLE 64

int c1_fp_parse(const char *s, int len, int prec, struct fpv *r);       /* 0, or -1: not a number */
void c1_fp_round(struct fpv *r, const struct fpv *a, int prec);
void c1_fp_add(struct fpv *r, const struct fpv *a, const struct fpv *b, int prec);
void c1_fp_sub(struct fpv *r, const struct fpv *a, const struct fpv *b, int prec);
void c1_fp_mul(struct fpv *r, const struct fpv *a, const struct fpv *b, int prec);
void c1_fp_div(struct fpv *r, const struct fpv *a, const struct fpv *b, int prec);
int c1_fp_cmp(const struct fpv *a, const struct fpv *b);                /* -1 0 1, or 2: unordered */
void c1_fp_from_int(struct fpv *r, i64 v, int is_unsigned, int prec);
i64 c1_fp_to_int(const struct fpv *a, int is_unsigned);                 /* truncated; out of range as the x87 says */
unsigned c1_fp_float_bits(const struct fpv *a);
u64 c1_fp_double_bits(const struct fpv *a);
void c1_fp_ldouble_bits(const struct fpv *a, u64 *man, unsigned *se);

/* --- tokens (lex.c) ----------------------------------------------------------------------- */

enum {
    T_EOF = 256, T_IDENT, T_INT, T_FLOAT, T_STR,
    T_ARROW, T_INC, T_DEC, T_SHL, T_SHR, T_LE, T_GE, T_EQ, T_NE, T_LAND, T_LOR, T_ELLIPSIS,
    T_ADDEQ, T_SUBEQ, T_MULEQ, T_DIVEQ, T_MODEQ, T_ANDEQ, T_OREQ, T_XOREQ, T_SHLEQ, T_SHREQ,
    K_AUTO, K_BREAK, K_CASE, K_CHAR, K_CONST, K_CONTINUE, K_DEFAULT, K_DO, K_DOUBLE, K_ELSE, K_ENUM,
    K_EXTERN, K_FLOAT, K_FOR, K_GOTO, K_IF, K_INLINE, K_INT, K_LONG, K_REGISTER, K_RESTRICT, K_RETURN,
    K_SHORT, K_SIGNED, K_SIZEOF, K_STATIC, K_STRUCT, K_SWITCH, K_TYPEDEF, K_UNION, K_UNSIGNED, K_VOID,
    K_VOLATILE, K_WHILE, K_BOOL, K_COMPLEX, K_ATTRIBUTE, K_VA_LIST, K_OFFSETOF, K_VA_START, K_VA_ARG,
    K_VA_END, K_VA_COPY, K_HUGE_VAL, K_INFF, K_NANF, K_ISNAN, K_ISINF, K_ISFINITE, K_ASM, K_STATIC_ASSERT,
    K_FUNC
};

struct type;
struct sym;
struct tag;
struct label;
struct node;

struct ident {
    struct ident *hnext;
    const char *name;
    int len;
    int kw;                     /* a keyword's token, or 0 */
    struct sym *sym;            /* what the name means here: its innermost declaration */
    struct tag *tag;            /* the innermost struct, union or enum of the name */
    struct label *label;        /* in the function being read */
    struct sym *hidden;         /* what a declaration inside a function said of the file's function or object of
                                   this name: kept after its block ends, for the later ones to be held to */
    int mark;                   /* the struct being defined that has a member of this name */
};

struct tok {
    int kind;                   /* a character, or one of the above */
    int line;
    const char *file;
    struct ident *id;           /* T_IDENT, and the keywords */
    i64 ival;                   /* T_INT */
    struct type *ty;            /* T_INT, T_FLOAT */
    struct fpv fval;            /* T_FLOAT */
    char *str;                  /* T_STR: len bytes, the 0 at the end not among them */
    int len;
};

/* --- types (type.c) ----------------------------------------------------------------------- */

enum {
    TY_VOID, TY_BOOL, TY_CHAR, TY_SCHAR, TY_UCHAR, TY_SHORT, TY_USHORT, TY_INT, TY_UINT, TY_LONG, TY_ULONG,
    TY_LLONG, TY_ULLONG, TY_FLOAT, TY_DOUBLE, TY_LDOUBLE, TY_ENUM, TY_PTR, TY_ARRAY, TY_FUNC, TY_STRUCT,
    TY_UNION, TY_COUNT
};

#define Q_CONST    1
#define Q_VOLATILE 2
#define Q_RESTRICT 4

struct param {
    struct ident *id;           /* NULL in a declaration that names none */
    struct type *ty;
};

struct type {
    int kind, qual;
    struct type *base;          /* what a pointer points to, an array's element, a function's result */
    int len;                    /* an array's elements; -1 when not known yet */
    struct param *params;       /* a function's */
    int nparams;
    int variadic, oldstyle;     /* oldstyle: f(), nothing known about its arguments */
    int hole;                   /* while a declarator is read: the type its parentheses wait for, not known yet */
    struct tag *tag;            /* struct, union, enum */
    int align;                  /* from a typedef with __attribute__((aligned)): 0 for the type's own */
    int depth;                  /* how many types deep it is derived: bounded, since sizes and checks recurse */
};

struct member {
    struct member *next;
    struct ident *id;           /* NULL: an unnamed bit-field, or an anonymous struct or union */
    struct type *ty;
    int offset;                 /* of the member, or of a bit-field's unit */
    int bits;                   /* a bit-field's width; -1 for an ordinary member */
    int shift;                  /* a bit-field's lowest bit within its unit */
    int unit;                   /* the unit's bytes: 1, 2 or 4; in a packed structure 1 to 5 */
    int packed, align;          /* __attribute__((packed)) and ((aligned(n))) on this one member; 0: none */
};

struct tag {
    struct ident *id;           /* NULL without a name */
    struct tag *outer, *scope_next;
    int kind;                   /* TY_STRUCT, TY_UNION, TY_ENUM */
    int level;
    int complete, defining;
    int size, align;
    int is_unsigned;            /* an enum with no negative value is unsigned int, as GCC has it */
    struct member *members;
    struct type *ty;            /* the type that names it, unqualified */
    int line;
};

/* --- names -------------------------------------------------------------------------------- */

enum { SK_VAR, SK_FUNC, SK_TYPEDEF, SK_ENUM };
enum { LINK_NONE, LINK_INTERNAL, LINK_EXTERNAL };
enum { DEF_NO, DEF_TENTATIVE, DEF_YES };

struct sym {
    struct ident *id;
    struct sym *outer;          /* the declaration this one hides */
    struct sym *scope_next;     /* the others of its scope */
    struct sym *global_next;    /* file scope, in order: the tentative definitions are written at the end */
    struct type *ty;
    const char *label;          /* its name in the assembly; NULL for one in the frame */
    int offset;                 /* from %ebp */
    i64 val;                    /* an enumeration constant's */
    int line;
    const char *file;
    int align;                  /* from __attribute__((aligned)): 0 for the type's */
    unsigned char kind, level, linkage, defined;
    unsigned char inline_only;  /* every declaration so far said inline and none extern: no external definition */
    unsigned char local_def;    /* such a function's body was written as a local symbol */
    unsigned char implicit;     /* declared by a call */
    unsigned char is_param;
    unsigned char kr_float;     /* an old-style definition's float that arrives as a double */
    unsigned char outside;      /* declared inside a function, with linkage: a function, an extern object */
};

struct label {
    struct label *next;
    struct ident *id;
    int lab;
    int defined, used, line;
};

struct scope {
    struct sym *syms;
    struct tag *tags;
};

/* --- the tree ----------------------------------------------------------------------------- */

enum {
    N_ERR,                      /* after an error: an int nobody generates */
    N_ICON, N_FCON, N_STR, N_VAR, N_COMPOUND,
    N_ADDR, N_DEREF, N_MEMBER, N_CAST, N_NEG, N_COM, N_LNOT,
    N_ADD, N_SUB, N_MUL, N_DIV, N_MOD, N_AND, N_OR, N_XOR, N_SHL, N_SHR,
    N_EQ, N_NE, N_LT, N_LE, N_GT, N_GE, N_LAND, N_LOR,
    N_ASSIGN, N_ASSIGNOP, N_POSTINC, N_COMMA, N_COND, N_CALL,
    N_VASTART, N_FPCLASS
};

enum { FPC_ISNAN, FPC_ISINF, FPC_ISFINITE };

struct strlit {
    char *p;
    int len;                    /* with the 0 at the end */
    int lab;                    /* its .LC number once written, or 0 */
};

struct init;

struct node {
    unsigned char op;
    unsigned char sub;          /* N_ASSIGNOP, N_POSTINC: the operation; N_FPCLASS: which */
    unsigned char fpneed;       /* x87 registers its evaluation takes at most; 8 with a call inside */
    unsigned char explicit_cast; /* N_CAST: it was written. N_FCON: a conversion gave it its type's precision */
    unsigned short height;
    unsigned char excess;       /* N_CAST: stands for a ?: one of whose results carried more than its type's precision */
    int line;
    struct type *ty;
    struct type *ty2;           /* N_ASSIGNOP: the type the operation is done in */
    struct node *a, *b, *c;
    struct node *next;          /* a call's arguments, the last one first */
    struct sym *sym;            /* N_VAR, N_COMPOUND */
    struct member *m;           /* N_MEMBER */
    struct strlit *s;           /* N_STR */
    struct init *init;          /* N_COMPOUND */
    struct fpv *f;              /* N_FCON */
    i64 i;                      /* N_ICON; N_POSTINC: the step; N_CALL: the frame offset of a structure result */
};

/* One piece of an initialiser: what goes at off bytes into the object. */
struct init {
    struct init *next;
    int off;
    struct type *ty;
    struct member *bf;          /* the bit-field it fills, or NULL */
    struct node *e;             /* converted to ty; an N_STR for an array of char; NULL: the piece is zeroes again
                                   (a later initialiser replaces what was said of this subobject before) */
};

enum {
    S_EXPR, S_BLOCK, S_IF, S_WHILE, S_DO, S_FOR, S_SWITCH, S_CASE, S_DEFAULT, S_BREAK, S_CONTINUE,
    S_GOTO, S_LABEL, S_RETURN, S_INIT, S_NOP
};

struct swcase {
    struct swcase *next;
    i64 val;
    int lab;
    int line;
};

struct stmt {
    int kind, line;
    struct stmt *next;
    struct node *e, *e2, *e3;
    struct stmt *body, *els, *first;    /* first: a for's own declaration or expression */
    struct sym *sym;                    /* S_INIT */
    struct init *init;
    struct label *label;
    struct swcase *cases;               /* S_SWITCH, sorted by value */
    int ncases, has_default;
    int lab;                            /* S_CASE, S_DEFAULT; S_SWITCH: the default's */
};

/* --- the run ------------------------------------------------------------------------------ */

struct block {
    struct block *next;
    size_t used, cap;
};

struct arena {
    struct block *blocks;       /* the newest first */
};

#define HASH_SIZE 1024
#define RESERVE   (128 * 1024)
#define SMALL_MAX 4096          /* c1_alloc() never asks for more */

struct cc {
    const struct cc1_opts *opts;
    struct tc_diag *diag;
    struct tc_buf *out;
    struct tc_buf ro;           /* read-only data met inside a function, written after it */
    i64 statics;                /* bytes of the file's objects of static storage so far, held to MAX_STATIC */
    int stop;                   /* memory ran out, or too many errors: the lexer says the file has ended */
    int oom;

    struct arena perm, tree;
    char *reserve;
    size_t reserve_used, reserve_total;

    /* lex.c */
    const char *p, *end;
    int line, at_bol;
    const char *file;
    struct tok tok, ahead;
    int has_ahead;
    struct ident *hash[HASH_SIZE];
    struct filename { struct filename *next; char *name; } *files;

    /* names */
    struct scope scopes[MAX_NEST + 8];
    int level;
    struct sym *globals, *globals_tail;
    struct type *basic[TY_COUNT];
    struct type *ty_charptr, *ty_voidptr;
    struct node *err;           /* the one N_ERR */
    int nest;                   /* how deep the parser is */

    /* the function being read */
    struct sym *fn;
    struct sym **params;        /* its parameters, while its code is written */
    int nparams;
    struct label *labels;
    int frame, frame_max;       /* bytes below %ebp in use, and the most there were */
    int va_offset;              /* where the unnamed arguments start, from %ebp */
    int loop_depth, switch_depth;
    struct stmt *cur_switch;
    struct strlit *func_name;   /* __func__, once asked for */
    int returns_value;          /* a return with a value was seen */

    /* gen.c */
    int next_label;
    int depth;                  /* bytes pushed below the frame: a call needs the stack 16-aligned */
    int ret_label, brk_label, cont_label;
    struct stmt *last_stmt;     /* the function body's last statement: a return there needs no jump */
    int lab_2p63, lab_2p64, lab_inf;    /* constants the conversions load, once written */
    int static_count;
    int struct_serial;
};

/* cc1.c */
void *c1_alloc(struct cc *c, size_t n);         /* for the run, zeroed; never NULL */
void *c1_talloc(struct cc *c, size_t n);        /* until the external declaration ends */
void *c1_big(struct cc *c, size_t n);           /* any size, for the tree's time; NULL when there is none */
void c1_tree_reset(struct cc *c);
void c1_out_of_memory(struct cc *c);            /* said once; the run is stopped */
void c1_error(struct cc *c, const char *fmt, ...) TC_PRINTF(2, 3);              /* at the current token */
void c1_error_at(struct cc *c, int line, const char *fmt, ...) TC_PRINTF(3, 4);
void c1_warn(struct cc *c, const char *fmt, ...) TC_PRINTF(2, 3);
void c1_warn_at(struct cc *c, int line, const char *fmt, ...) TC_PRINTF(3, 4);
struct ident *c1_ident(struct cc *c, const char *s, int len);
int c1_deeper(struct cc *c);                    /* 0, said and stopped, when the parser is MAX_NEST deep; else c->nest++ */
void c1_scope_enter(struct cc *c);
void c1_scope_leave(struct cc *c);
struct sym *c1_declare(struct cc *c, struct ident *id, int kind, struct type *ty);      /* in this scope */

/* lex.c */
void c1_lex_init(struct cc *c, const char *text, size_t len);
void c1_next(struct cc *c);
struct tok *c1_peek(struct cc *c);              /* the token after the current one */
int c1_accept(struct cc *c, int kind);
void c1_expect(struct cc *c, int kind);
const char *c1_tok_name(struct cc *c, int kind, char *buf);

/* type.c */
void c1_types_init(struct cc *c);
struct type *c1_ptr(struct cc *c, struct type *base);
struct type *c1_array(struct cc *c, struct type *base, int len);
struct type *c1_func(struct cc *c, struct type *ret);
struct type *c1_qual(struct cc *c, struct type *t, int qual);
struct type *c1_unqual(struct cc *c, struct type *t);
struct type *c1_aligned(struct cc *c, struct type *t, int align);        /* t with another alignment */
extern long c1_steps;                           /* for tests: types looked at by c1_size(), c1_align(), c1_compat() */
extern long c1_reserve_peak;                    /* for tests: the most of the reserve any run has used */
int c1_size(struct type *t);                    /* -1: incomplete */
int c1_align(struct type *t);
int c1_is_int(struct type *t);
int c1_is_fp(struct type *t);
int c1_is_arith(struct type *t);
int c1_is_scalar(struct type *t);
int c1_is_agg(struct type *t);
int c1_is_unsigned(struct type *t);
int c1_is_64(struct type *t);
int c1_is_complete(struct type *t);
int c1_prec(struct type *t);                    /* a floating type's bits of mantissa */
int c1_compat(struct type *a, struct type *b);  /* compatible, qualifiers at the top ignored */
int c1_promoted_compat(struct type *p, struct type *o);     /* a prototype's parameter, an old-style definition's */
struct type *c1_composite(struct cc *c, struct type *a, struct type *b);
struct type *c1_promote(struct cc *c, struct type *t);
struct type *c1_usual(struct cc *c, struct type *a, struct type *b);
struct member *c1_member(struct cc *c, struct type *t, struct ident *id, int *off);
void c1_layout(struct cc *c, struct tag *tag, int packed, int aligned);
const char *c1_type_name(struct type *t, char *buf, size_t n);

/* expr.c */
struct node *c1_expr(struct cc *c);             /* expression */
struct node *c1_assign_expr(struct cc *c);      /* assignment-expression */
int c1_const_int(struct cc *c, i64 *v);         /* a constant-expression; 0 and a message when it is none */
int c1_const_int_or(struct cc *c, i64 *v, const char *otherwise);
struct node *c1_icon(struct cc *c, struct type *ty, i64 v);
struct node *c1_cast(struct cc *c, struct type *ty, struct node *n, int explicit_cast);
struct node *c1_rvalue(struct cc *c, struct node *n);
struct node *c1_convert_assign(struct cc *c, struct type *ty, struct node *n, const char *what);
struct node *c1_cond_value(struct cc *c, struct node *n);       /* a scalar to test */
struct node *c1_node(struct cc *c, int op, struct type *ty, struct node *a, struct node *b);
int c1_is_lvalue(struct node *n);
int c1_is_null(struct node *n);
i64 c1_wrap(struct type *t, i64 v);             /* v as a value of the integer type t */
i64 c1_int_to_int(struct type *from, struct type *to, i64 v);   /* before to's wrapping: a pointer widens signed */
int c1_fold_int(struct type *t, int op, i64 x, i64 y, i64 *r); /* 0: not folded (division by 0) */

/* decl.c */
void c1_translation_unit(struct cc *c);
int c1_starts_type(struct cc *c, struct tok *t);
struct type *c1_type_name_parse(struct cc *c);  /* a type-name, as in a cast */
struct stmt *c1_local_declaration(struct cc *c);
struct init *c1_initializer(struct cc *c, struct type **ty);
int c1_frame_alloc(struct cc *c, int size, int align);
struct sym *c1_anon_object(struct cc *c, struct type *ty);      /* for a compound literal */

/* stmt.c */
struct stmt *c1_block(struct cc *c);            /* the { is the current token */
struct stmt *c1_stmt_new(struct cc *c, int kind);

/* gen.c */
void c1_gen_function(struct cc *c, struct sym *fn, struct stmt *body);
int c1_new_label(struct cc *c);
int c1_string_label(struct cc *c, struct strlit *s);

/* data.c */
void c1_emit_object(struct cc *c, struct sym *s, struct init *init);
void c1_emit_tentative(struct cc *c, struct sym *s);
void c1_emit_string(struct tc_buf *b, const char *p, int len);          /* directives for len bytes */
/* A constant for static storage: an integer, a floating value, or label + i. 0 when e is none. */
struct sval {
    const char *label;
    int lab;                    /* a .LC label instead of a name, when not 0 */
    i64 i;
    struct fpv f;
    int is_fp;
};
int c1_static_value(struct cc *c, struct node *e, struct sval *v);

#endif
