/*
SurfOS C toolchain: cc1's run, its memory, its messages and its names
----------------------
File: cc1.c     Date: 11/22/26
----------------------
cc1_run() is the stage's one entry point (tc.h). Everything a run uses hangs off one struct cc on
the heap, so a second run meets nothing of the first.

Memory. Two arenas of 64 KB blocks: one lasts the run, one is emptied after each external
declaration, which keeps a long file's tree from piling up. Nobody who asks checks the answer.
When tc_malloc() has no more, the run is marked stopped (the lexer then says the file has ended,
so the parser unwinds by its ordinary paths and the generator writes nothing) and requests are
served from a reserve taken at the start. The unwinding asks for little: a statement or a node
for each level it is deep, and the parser is never deeper than MAX_NEST.
*/

#include "cc1.h"

#define BLOCK_SIZE (64 * 1024)
#define HDR ((sizeof(struct block) + 15) & ~(size_t)15)

void c1_out_of_memory(struct cc *c) {
    if(!c->oom) tc_say(c->diag, TC_FATAL, c->file, 0, "out of memory");
    c->oom = c->stop = 1;
}

/* For tests: the most of the reserve that any run has asked for after its memory ran out. It must stay far
   below RESERVE: past that the reserve is handed out a second time, and two objects share their bytes. */
long c1_reserve_peak;

/* After memory ran out: from the reserve, and round again if even that is used up. */
static void *reserve_alloc(struct cc *c, size_t n) {
    char *p;

    if(n > SMALL_MAX) n = SMALL_MAX;
    c->reserve_total += n;
    if((long)c->reserve_total > c1_reserve_peak) c1_reserve_peak = (long)c->reserve_total;
    if(c->reserve_used + n > RESERVE) c->reserve_used = 0;
    p = c->reserve + c->reserve_used;
    c->reserve_used += n;
    memset(p, 0, n);
    return p;
}

static void *arena_alloc(struct cc *c, struct arena *a, size_t n) {
    struct block *b = a->blocks;
    char *p;

    n = (n + 7) & ~(size_t)7;
    if(c->oom) return reserve_alloc(c, n);
    if(!b || b->cap - b->used < n) {
        b = tc_malloc(HDR + BLOCK_SIZE);
        if(!b) {
            c1_out_of_memory(c);
            return reserve_alloc(c, n);
        }
        b->next = a->blocks;
        b->used = 0;
        b->cap = BLOCK_SIZE;
        a->blocks = b;
    }
    p = (char *)b + HDR + b->used;
    b->used += n;
    memset(p, 0, n);
    return p;
}

void *c1_alloc(struct cc *c, size_t n) {
    return arena_alloc(c, &c->perm, n);
}

void *c1_talloc(struct cc *c, size_t n) {
    return arena_alloc(c, &c->tree, n);
}

/* A block of its own in the tree's arena, behind the one being filled. */
void *c1_big(struct cc *c, size_t n) {
    struct block *b;

    if(n <= SMALL_MAX) return c1_talloc(c, n);
    if(c->oom) return NULL;
    b = tc_malloc(HDR + n);
    if(!b) {
        c1_out_of_memory(c);
        return NULL;
    }
    b->used = b->cap = n;
    if(c->tree.blocks) {
        b->next = c->tree.blocks->next;
        c->tree.blocks->next = b;
    }
    else {
        b->next = NULL;
        c->tree.blocks = b;
    }
    memset((char *)b + HDR, 0, n);
    return (char *)b + HDR;
}

static void arena_free(struct arena *a, int keep_one) {
    struct block *b = a->blocks, *next, *kept = NULL;

    for(; b; b = next) {
        next = b->next;
        if(keep_one && !kept && b->cap == BLOCK_SIZE) {
            kept = b;
            kept->used = 0;
            kept->next = NULL;
        }
        else tc_free(b);
    }
    a->blocks = kept;
}

/* Between two external declarations: nothing of the tree is referred to any more, but for a string
   the lexer may already have read (an error, but its bytes must stay). */
void c1_tree_reset(struct cc *c) {
    if(c->tok.kind == T_STR || (c->has_ahead && c->ahead.kind == T_STR)) return;
    arena_free(&c->tree, 1);
}

/* --- messages ----------------------------------------------------------------------------- */

static void say(struct cc *c, int kind, int line, const char *fmt, va_list ap) {
    if(c->stop) return;                         /* what follows a stop is the stop's doing */
    tc_vsay(c->diag, kind, c->tok.file ? c->tok.file : c->file, line, fmt, ap);
    if(tc_too_many(c->diag)) c->stop = 1;
}

void c1_error(struct cc *c, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    say(c, TC_ERROR, c->tok.line, fmt, ap);
    va_end(ap);
}

void c1_error_at(struct cc *c, int line, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    say(c, TC_ERROR, line, fmt, ap);
    va_end(ap);
}

void c1_warn(struct cc *c, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    say(c, TC_WARNING, c->tok.line, fmt, ap);
    va_end(ap);
}

void c1_warn_at(struct cc *c, int line, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    say(c, TC_WARNING, line, fmt, ap);
    va_end(ap);
}

/* The parser calls this where it recurses; the caller takes c->nest down again. */
int c1_deeper(struct cc *c) {
    if(c->nest >= MAX_NEST) {
        c1_error(c, "nested too deeply");
        c->stop = 1;
        return 0;
    }
    c->nest++;
    return 1;
}

/* --- names and scopes --------------------------------------------------------------------- */

struct ident *c1_ident(struct cc *c, const char *s, int len) {
    unsigned h = 2166136261u;
    struct ident *id;
    char *name;
    int i;

    for(i = 0; i < len; i++) h = ((h ^ (unsigned char)s[i]) * 16777619u) & 0xffffffffu;
    h &= HASH_SIZE - 1;
    for(id = c->hash[h]; id; id = id->hnext)
        if(id->len == len && !memcmp(id->name, s, (size_t)len)) return id;
    id = c1_alloc(c, sizeof(*id));
    name = c1_alloc(c, (size_t)len + 1);
    memcpy(name, s, (size_t)len);
    id->name = name;
    id->len = len;
    id->hnext = c->hash[h];
    c->hash[h] = id;
    return id;
}

void c1_scope_enter(struct cc *c) {
    if(c->level < MAX_NEST + 7) c->level++;     /* the parser's own limit stops it long before */
    c->scopes[c->level].syms = NULL;
    c->scopes[c->level].tags = NULL;
}

void c1_scope_leave(struct cc *c) {
    struct sym *s;
    struct tag *t;

    for(s = c->scopes[c->level].syms; s; s = s->scope_next)
        if(s->id->sym == s) s->id->sym = s->outer;
    for(t = c->scopes[c->level].tags; t; t = t->scope_next)
        if(t->id && t->id->tag == t) t->id->tag = t->outer;
    c->scopes[c->level].syms = NULL;
    c->scopes[c->level].tags = NULL;
    if(c->level > 0) c->level--;
}

struct sym *c1_declare(struct cc *c, struct ident *id, int kind, struct type *ty) {
    struct sym *s = c->level ? c1_talloc(c, sizeof(*s)) : c1_alloc(c, sizeof(*s));

    s->id = id;
    s->kind = (unsigned char)kind;
    s->ty = ty;
    s->level = (unsigned char)c->level;
    s->line = c->tok.line;
    s->file = c->tok.file;
    s->outer = id->sym;
    id->sym = s;
    s->scope_next = c->scopes[c->level].syms;
    c->scopes[c->level].syms = s;
    return s;
}

/* --- the run ------------------------------------------------------------------------------ */

static const struct {
    const char *name;
    int kw;
} keywords[] = {
    { "auto", K_AUTO }, { "break", K_BREAK }, { "case", K_CASE }, { "char", K_CHAR }, { "const", K_CONST },
    { "continue", K_CONTINUE }, { "default", K_DEFAULT }, { "do", K_DO }, { "double", K_DOUBLE },
    { "else", K_ELSE }, { "enum", K_ENUM }, { "extern", K_EXTERN }, { "float", K_FLOAT }, { "for", K_FOR },
    { "goto", K_GOTO }, { "if", K_IF }, { "inline", K_INLINE }, { "int", K_INT }, { "long", K_LONG },
    { "register", K_REGISTER }, { "restrict", K_RESTRICT }, { "return", K_RETURN }, { "short", K_SHORT },
    { "signed", K_SIGNED }, { "sizeof", K_SIZEOF }, { "static", K_STATIC }, { "struct", K_STRUCT },
    { "switch", K_SWITCH }, { "typedef", K_TYPEDEF }, { "union", K_UNION }, { "unsigned", K_UNSIGNED },
    { "void", K_VOID }, { "volatile", K_VOLATILE }, { "while", K_WHILE }, { "_Bool", K_BOOL },
    { "_Complex", K_COMPLEX }, { "_Imaginary", K_COMPLEX }, { "__attribute__", K_ATTRIBUTE },
    { "__attribute", K_ATTRIBUTE }, { "__builtin_va_list", K_VA_LIST }, { "__builtin_offsetof", K_OFFSETOF },
    { "__builtin_va_start", K_VA_START }, { "__builtin_va_arg", K_VA_ARG }, { "__builtin_va_end", K_VA_END },
    { "__builtin_va_copy", K_VA_COPY }, { "__builtin_huge_val", K_HUGE_VAL }, { "__builtin_inff", K_INFF },
    { "__builtin_nanf", K_NANF }, { "__builtin_isnan", K_ISNAN }, { "__builtin_isinf", K_ISINF },
    { "__builtin_isfinite", K_ISFINITE }, { "asm", K_ASM }, { "__asm__", K_ASM }, { "__asm", K_ASM },
    { "_Static_assert", K_STATIC_ASSERT }, { "__func__", K_FUNC }
};

/* stddef.h spells size_t and ptrdiff_t with names GCC's preprocessor defines. Should a preprocessor
   leave them standing, they are these types here too. */
static void builtin_typedef(struct cc *c, const char *name, struct type *ty) {
    struct sym *s = c1_declare(c, c1_ident(c, name, (int)strlen(name)), SK_TYPEDEF, ty);

    s->line = 0;
}

int cc1_run(const struct cc1_opts *o, const char *text, size_t len, struct tc_buf *out, struct tc_diag *d) {
    const char *name = o && o->name ? o->name : "<input>";
    struct cc *c = tc_malloc(sizeof(*c));
    size_t i;

    if(c) {
        memset(c, 0, sizeof(*c));
        c->reserve = tc_malloc(RESERVE);
    }
    if(!c || !c->reserve) {
        tc_free(c);
        tc_say(d, TC_FATAL, name, 0, "out of memory");
        return 2;
    }
    c->opts = o;
    c->diag = d;
    c->out = out;
    tc_buf_init(&c->ro);
    c->next_label = 1;
    c1_lex_init(c, text, len);
    c->file = c1_ident(c, name, (int)strlen(name))->name;
    for(i = 0; i < sizeof(keywords) / sizeof(keywords[0]); i++)
        c1_ident(c, keywords[i].name, (int)strlen(keywords[i].name))->kw = keywords[i].kw;
    c1_types_init(c);
    builtin_typedef(c, "__SIZE_TYPE__", c->basic[TY_UINT]);
    builtin_typedef(c, "__PTRDIFF_TYPE__", c->basic[TY_INT]);
    c->err = c1_alloc(c, sizeof(struct node));
    c->err->op = N_ERR;
    c->err->ty = c->basic[TY_INT];

    c1_next(c);
    c1_translation_unit(c);

    if((out->failed || c->ro.failed) && !c->oom) c1_out_of_memory(c);
    arena_free(&c->tree, 0);
    arena_free(&c->perm, 0);
    tc_buf_free(&c->ro);
    tc_free(c->reserve);
    tc_free(c);
    return tc_status(d, out);
}
