/*
SurfOS C toolchain: the preprocessor's run
----------------------
File: cpp.c     Date: 11/22/26
----------------------
cpp_run() and what a run is made of: the arena its tokens live in, the table of names, the
messages, and the text it writes. The text is the tokens that are left once direct.c has obeyed
the # lines and macro.c has replaced the macros, a line of the source a line of the output, with

    # 12 "file.c"

wherever the next token is not on the line that counting newlines would give (another file, or
more than a few lines on). A token is written with the white space the source had before it, made
one space, and with a space of its own where it would otherwise run into the token before it.
*/

#include <string.h>
#include "cpp.h"

/* --- the arena ---------------------------------------------------------------------------- */

struct chunk {
    struct chunk *next;
    size_t size, used;
};

union align {
    void *p;
    size_t n;
};

#define CHUNK_SIZE      65536
#define ALIGN           sizeof(union align)

/* n bytes that last until the arena is emptied, or NULL: memory ran out, or the run is ending. */
void *cpp_alloc(struct cpp *c, size_t n) {
    struct chunk *ch = c->chunks;
    size_t size;
    char *p;

    if(c->nomem || c->stop) return NULL;
    if(n > TC_BUF_MAX) {
        c->nomem = 1;
        return NULL;
    }
    n = (n + ALIGN - 1) / ALIGN * ALIGN;
    if(!ch || ch->size - ch->used < n) {
        size = n > CHUNK_SIZE ? n : CHUNK_SIZE;
        ch = tc_malloc(sizeof(*ch) + size);
        if(!ch) {
            c->nomem = 1;
            return NULL;
        }
        ch->next = c->chunks;
        ch->size = size;
        ch->used = 0;
        c->chunks = ch;
    }
    p = (char *)(ch + 1) + ch->used;
    ch->used += n;
    return p;
}

/* Counts what one line and its macros make, so that a few lines of macros that double one another
   end with a message and not with all the memory there is. 0, or -1 when that was too much. */
int cpp_spend(struct cpp *c, size_t units) {
    if(c->nomem || c->stop) return -1;
    if(units > (size_t)CPP_BUDGET || c->spent > CPP_BUDGET - (long)units) {
        cpp_say(c, TC_ERROR, c->src ? c->src->lx.line : 0,
                "macro expansion too large (a line and its macros may make %ld tokens)", CPP_BUDGET);
        c->stop = 1;
        return -1;
    }
    if(cpp_spend_run(c, (unsigned long)units)) return -1;
    c->spent += (long)units;
    return 0;
}

/* Counts against the whole run, which no line gives back: what every line spent, the bytes of every file
   opened, the steps along a long chain of names. A text of many lines that each stay inside a line's
   budget, or of names made to fall on one chain, ends here with a message. 0, or -1 when that was too much. */
int cpp_spend_run(struct cpp *c, unsigned long units) {
    if(c->nomem || c->stop) return -1;
    if(units > CPP_RUN_BUDGET - c->total) {
        c->total = CPP_RUN_BUDGET;
        cpp_say(c, TC_ERROR, c->src ? c->src->lx.line : 0,
                "this run is too large (all its lines together may cost what %lu tokens do)", CPP_RUN_BUDGET);
        c->stop = 1;
        return -1;
    }
    c->total += units;
    return 0;
}

void cpp_mark(struct cpp *c, struct cpp_mark *m) {
    m->chunk = c->chunks;
    m->used = c->chunks ? c->chunks->used : 0;
    m->spent = c->spent;
}

/* The nodes of hide sets are going, or some of them: the table that finds them again starts empty. The
   sets that stay are as good as before; only a set made alike later is no longer the same pointer. */
static void forget_nodes(struct cpp *c) {
    size_t i;

    c->hs_count = 0;
    if(++c->hs_age == 0) {                              /* the ages came round: none may look current */
        for(i = 0; i < c->hs_size; i++) c->hs_table[i].age = 0;
        c->hs_age = 1;
    }
}

/* Everything allocated since the mark goes. */
void cpp_release(struct cpp *c, const struct cpp_mark *m) {
    struct chunk *ch;

    forget_nodes(c);
    while((ch = c->chunks) != m->chunk) {
        c->chunks = ch->next;
        tc_free(ch);
    }
    if(ch) ch->used = m->used;
    c->spent = m->spent;
}

/* No token is in flight: the arena is emptied (its first chunk stays for the next line), and the
   macros that were undefined while a replacement might still have read them go. */
void cpp_reset(struct cpp *c) {
    struct chunk *ch;
    struct macro *m;

    while((ch = c->chunks) != NULL && ch->next) {
        c->chunks = ch->next;
        tc_free(ch);
    }
    if(ch) ch->used = 0;
    c->spent = 0;
    forget_nodes(c);
    while((m = c->dead) != NULL) {
        c->dead = m->dead_next;
        cpp_macro_free(m);
    }
}

/* --- names -------------------------------------------------------------------------------- */

unsigned long cpp_steps, cpp_total;

/* Twice the chains, when the names have come to two a chain: looking one up is a step or two however
   many there are, unless they were chosen to fall on one chain (cpp_lookup() counts that). Without the
   memory for it the table stays as it is, which is only slower. */
static void more_chains(struct cpp *c) {
    struct sym **grown, *y, *next;
    size_t i, n = c->nbuckets * 2;

    grown = tc_malloc(n * sizeof(*grown));
    if(!grown) return;
    for(i = 0; i < n; i++) grown[i] = NULL;
    for(i = 0; i < c->nbuckets; i++) {
        for(y = c->syms[i]; y; y = next) {
            next = y->next;
            y->next = grown[y->hash & (n - 1)];
            grown[y->hash & (n - 1)] = y;
        }
    }
    tc_free(c->syms);
    c->syms = grown;
    c->nbuckets = n;
}

/* The name spelled s[0..n), or NULL when there is none; make: it is made when it is new, and NULL then
   means that memory ran out. */
struct sym *cpp_lookup(struct cpp *c, const char *s, size_t n, int make) {
    unsigned long h = 2166136261ul, steps = 0;
    struct sym *y;
    size_t i;

    for(i = 0; i < n; i++) h = ((h ^ (unsigned char)s[i]) * 16777619ul) & 0xfffffffful;
    for(y = c->syms[h & (c->nbuckets - 1)]; y; y = y->next) {
        cpp_steps++;
        steps++;
        if(y->len == n && !memcmp(y->name, s, n)) break;
    }
    if(steps > CPP_CHAIN_FREE) cpp_spend_run(c, steps - CPP_CHAIN_FREE);       /* a chain that long is no accident: */
    if(y) return y;                                                             /* its steps are the run's to pay */
    if(!make) return NULL;
    cpp_spend_run(c, CPP_NAME_COST + (unsigned long)(n / 2));   /* it stays to the run's end: ## can make millions */
    y = tc_malloc(sizeof(*y) + n + 1);
    if(!y) {
        c->nomem = 1;
        return NULL;
    }
    y->macro = NULL;
    y->seen = NULL;
    y->hash = h;
    y->id = c->nsyms++;
    y->len = n;
    y->pidx = 0;
    y->special = S_NONE;
    memcpy(y->name, s, n);
    y->name[n] = 0;
    if(c->nsyms > 2 * c->nbuckets) more_chains(c);
    y->next = c->syms[h & (c->nbuckets - 1)];
    c->syms[h & (c->nbuckets - 1)] = y;
    return y;
}

struct sym *cpp_intern(struct cpp *c, const char *s, size_t n) {
    return cpp_lookup(c, s, n, 1);
}

/* A file's name as it is shown: a record of its own every time, so that the text written tells two
   readings of one file apart, and nothing is searched. */
struct fname *cpp_fname(struct cpp *c, const char *name, size_t n) {
    struct fname *f;

    cpp_spend_run(c, CPP_NAME_COST + (unsigned long)(n / 2));   /* it stays to the run's end: #line can ask for millions */
    f = tc_malloc(sizeof(*f) + n + 1);
    if(!f) {
        c->nomem = 1;
        return NULL;
    }
    memcpy(f->name, name, n);
    f->name[n] = 0;
    f->next = c->names;
    c->names = f;
    return f;
}

/* --- tokens ------------------------------------------------------------------------------- */

/* A token with nothing in it yet. */
struct tok *cpp_tok_new(struct cpp *c) {
    struct tok *t;

    if(cpp_spend(c, 1)) return NULL;
    t = cpp_alloc(c, sizeof(*t));
    if(t) memset(t, 0, sizeof(*t));
    return t;
}

/* A copy of s[0..n) in the arena, with a 0. */
static const char *text_copy(struct cpp *c, const char *s, size_t n) {
    char *p;

    if(cpp_spend(c, n / 32)) return NULL;
    p = cpp_alloc(c, n + 1);
    if(!p) return NULL;
    memcpy(p, s, n);
    p[n] = 0;
    return p;
}

/* The token the lexer just gave, on its own feet: its spelling no longer in the file's text. */
struct tok *cpp_tok_raw(struct cpp *c, const struct raw *r) {
    struct tok *t = cpp_tok_new(c);

    if(!t) return NULL;
    t->kind = (unsigned char)r->kind;
    t->punct = (unsigned char)r->punct;
    t->space = (unsigned char)(r->space || r->bol);     /* the newline before it was white space too */
    t->bol = (unsigned char)r->bol;
    t->indent = (unsigned char)r->indent;
    t->line = r->line;
    t->file = c->src ? c->src->name : NULL;
    t->n = r->n;
    if(r->kind == T_IDENT) {
        t->sym = cpp_intern(c, r->s, r->n);
        if(!t->sym) return NULL;
        t->s = t->sym->name;
    } else if(r->kind == T_PUNCT) t->s = cpp_punct[r->punct];
    else {
        t->s = text_copy(c, r->s, r->n);
        if(!t->s) return NULL;
    }
    return t;
}

/* A new token of that kind spelled s[0..n), which is copied. */
struct tok *cpp_tok_text(struct cpp *c, int kind, const char *s, size_t n) {
    struct tok *t = cpp_tok_new(c);

    if(!t) return NULL;
    t->kind = (unsigned char)kind;
    t->s = text_copy(c, s, n);
    if(!t->s) return NULL;
    t->n = n;
    return t;
}

/* Spellings are never changed, so a copy shares its token's. */
struct tok *cpp_tok_copy(struct cpp *c, const struct tok *t) {
    struct tok *u = cpp_tok_new(c);

    if(!u) return NULL;
    *u = *t;
    u->next = NULL;
    return u;
}

int cpp_is(const struct tok *t, int punct) {
    return t && t->kind == T_PUNCT && t->punct == punct;
}

/* The tokens of list as text, onto b: a space where the source had white space. */
void cpp_spell(const struct tok *list, struct tc_buf *b) {
    const struct tok *t;

    for(t = list; t; t = t->next) {
        if(t != list && t->space) tc_buf_putc(b, ' ');
        tc_buf_put(b, t->s, t->n);
    }
}

/* --- messages ----------------------------------------------------------------------------- */

void cpp_say_at(struct cpp *c, int kind, const struct fname *file, int line, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    tc_vsay(c->d, kind, file ? file->name : NULL, line, fmt, ap);
    va_end(ap);
    if(tc_too_many(c->d)) c->stop = 1;
}

/* About line of the file being read. */
void cpp_say(struct cpp *c, int kind, int line, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    tc_vsay(c->d, kind, c->src && c->src->name ? c->src->name->name : NULL, line, fmt, ap);
    va_end(ap);
    if(tc_too_many(c->d)) c->stop = 1;
}

/* --- the text written --------------------------------------------------------------------- */

/* s as the inside of a string literal. */
static void put_escaped(struct tc_buf *b, const char *s) {
    for(; *s; s++) {
        if(*s == '"' || *s == '\\') tc_buf_putc(b, '\\');
        tc_buf_putc(b, *s);
    }
}

/* The output comes to stand at line of file: by newlines when that is near, by a marker otherwise.
   Without markers (-P) a new line is all a reader of the text needs. */
static void out_sync(struct cpp *c, struct fname *file, int line) {
    struct tc_buf *o = c->out;
    int i;

    if(c->omark || file != c->ofile || line < c->oline || line - c->oline > 8) {
        if(!c->obol) tc_buf_putc(o, '\n');
        if(!c->o->no_markers) {
            tc_buf_printf(o, "# %d \"", line);
            put_escaped(o, file ? file->name : "");
            tc_buf_puts(o, "\"\n");
        }
    } else if(line > c->oline) {
        if(!c->o->no_markers) for(i = c->oline; i < line; i++) tc_buf_putc(o, '\n');
        else if(!c->obol) tc_buf_putc(o, '\n');
    } else return;
    c->ofile = file;
    c->oline = line;
    c->obol = 1;
    c->omark = 0;
}

/* What was written since this was last asked is charged to the run: a token costs one whatever its length,
   and a few lines of a macro that is a string of a megabyte would write all the memory there is. */
static void out_paid(struct cpp *c) {
    size_t n = c->out->len > c->opaid ? (c->out->len - c->opaid) / CPP_OUT_BYTES : 0;

    if(n == 0) return;
    c->opaid += n * CPP_OUT_BYTES;
    cpp_spend_run(c, (unsigned long)n);
}

/* t is written. A line of the text that begins with # is a marker or a #pragma of this file's own (or, in
   assembly, a comment that went through whole), and whoever reads the text takes it so: a token # (or %:,
   which is the same token) that comes to stand first on a line, after a splice or out of a macro, gets a
   space before it.

   C's tokens stand on the lines they were written on, so that the compiler's messages name them. In assembly
   a line is a statement, and the assembler ends one at every newline: there a line of the text is a line of
   the source as the preprocessor reads lines, whole, with its splices, its comments and the arguments of
   its calls, however many lines those were written on. It is written at the line it began on, also when
   its first tokens came to nothing there and the first one written stood lines below (c->sline), and the
   count is put right before the next (out_sync(): empty lines, or a marker). */
static void emit(struct cpp *c, const struct tok *t) {
    struct tc_buf *o = c->out;
    int i, join = 0, line = t->line;

    if(c->o->assembler) {
        if(!c->obol && !c->obreak && t->file == c->ofile) join = 1;
        else {
            if(t->file == c->sfile && c->sline < line) line = c->sline;
            if(!c->obol && t->file == c->ofile && line == c->oline) c->omark = 1;       /* a new statement that has the
                                                           last one's number, past the last number there is: a marker */
        }
        c->obreak = 0;
    }
    if(!join) out_sync(c, t->file, line);
    if(c->obol) {
        i = t->bol ? t->indent : 0;
        if(i == 0 && (t->s[0] == '#' || (t->s[0] == '%' && t->n > 1 && t->s[1] == ':'))) i = 1;
        while(i-- > 0) tc_buf_putc(o, ' ');
    } else if(t->glued && !(c->plast == '/' && (t->s[0] == '/' || t->s[0] == '*'))) {
        /* side by side, as the ## was to make them; but never so that the two open a comment */
    } else if(t->space || cpp_need_space(c->pkind, c->ppunct, c->plast, t)) tc_buf_putc(o, ' ');
    tc_buf_put(o, t->s, t->n);
    c->obol = 0;
    c->pkind = t->kind;
    c->ppunct = t->punct;
    c->plast = t->n ? t->s[t->n - 1] : 0;
    out_paid(c);
}

/* A line of the text's that is written whole, as line of file: first, then text[0..n). */
static void emit_line(struct cpp *c, struct fname *file, int line, const char *first, const char *text, size_t n) {
    struct tc_buf *o = c->out;
    int mid;

    out_sync(c, file, line);
    mid = !c->obol;
    if(mid) {                                           /* _Pragma in the middle of a line: the line is cut in two, */
        c->omark = 1;                                   /* and a marker says of each piece that it is this line */
        out_sync(c, file, line);
    }
    tc_buf_puts(o, first);
    tc_buf_put(o, text, n);
    tc_buf_putc(o, '\n');
    if(mid) c->omark = 1;
    else if(c->oline < CPP_LINE_MAX) c->oline++;
    c->obol = 1;
    out_paid(c);
}

/* A #pragma the preprocessor does not know goes on to the compiler, on a line of its own. Not in assembly:
   the assembler has no use for the line, and one that came between the arguments of a call, or out of a
   _Pragma, would cut a statement in two. GCC's mode drops every pragma too. (#pragma once is obeyed before
   this is asked.) */
void cpp_emit_pragma(struct cpp *c, struct fname *file, int line, const char *text, size_t n) {
    if(c->o->assembler) return;
    emit_line(c, file, line, n ? "#pragma " : "#pragma", text, n);
}

/* In assembly, a line that begins with # and is no directive is the assembler's comment: text[0..n), from
   its # on, goes through as it is. One whose words begin with a digit would read as a marker of this
   file's own (# 12 "file") to whoever takes the text next, so it gets a second #, which keeps it a comment
   and is the only byte ever added. */
void cpp_emit_comment(struct cpp *c, struct fname *file, int line, const char *text, size_t n) {
    size_t i;

    for(i = 1; i < n && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\f' || text[i] == '\v'); i++) { }
    emit_line(c, file, line, i < n && text[i] >= '0' && text[i] <= '9' ? "#" : "", text, n);
}

/* _Pragma("text") in the text, after macros: the same as #pragma text (C99 6.10.9). name is the _Pragma. */
static void pragma_op(struct cpp *c, struct tok *name) {
    struct tok *l, *s = NULL, *r = NULL;
    struct tc_buf *b = &c->scratch;
    const char *p, *end;

    c->hold++;                                          /* name and the tokens after it are all looked at */
    l = cpp_expand_next(c, &c->top);
    if(cpp_is(l, P_LPAREN)) s = cpp_expand_next(c, &c->top);
    if(s && s->kind == T_STRING) r = cpp_expand_next(c, &c->top);
    c->hold--;
    if(!cpp_is(r, P_RPAREN)) {
        if(!c->nomem && !c->stop)
            cpp_say_at(c, TC_ERROR, name->file, name->line, "_Pragma takes a string literal in parentheses");
        if(r) {                                         /* what was looked at is the program's still: it goes */
            r->next = c->top.head;                      /* back in front of the text, in its order, and only */
            c->top.head = r;                            /* the _Pragma itself is dropped */
        }
        if(s) {
            s->next = c->top.head;
            c->top.head = s;
        }
        if(l) {
            l->next = c->top.head;
            c->top.head = l;
        }
        return;
    }
    b->len = 0;
    p = s->s + (s->s[0] == 'L' ? 2 : 1);
    end = s->s + s->n - 1;
    for(; p < end; p++) {
        if(*p == '\\' && p + 1 < end && (p[1] == '"' || p[1] == '\\')) p++;
        tc_buf_putc(b, *p);
    }
    if(b->failed) {
        tc_buf_free(b);
        c->nomem = 1;
        return;
    }
    if(b->len == 4 && !memcmp(b->p, "once", 4)) cpp_pragma_once(c);
    else cpp_emit_pragma(c, name->file, name->line, b->p, b->len);
}

/* --- a run -------------------------------------------------------------------------------- */

/* What the compiler is and what it is for (the brief's list), and the two types stddef.h takes from
   its compiler: on the i386 size_t is unsigned int and ptrdiff_t int. Never __GNUC__. */
static const char predefined[] =
    "#define __STDC__ 1\n"
    "#define __STDC_VERSION__ 199901L\n"
    "#define __STDC_HOSTED__ 1\n"
    "#define __i386__ 1\n"
    "#define __surfos__ 1\n"
    "#define __SURFCC__ 1\n"
    "#define __CHAR_BIT__ 8\n"
    "#define __SIZEOF_INT__ 4\n"
    "#define __SIZEOF_LONG__ 4\n"
    "#define __SIZEOF_POINTER__ 4\n"
    "#define __SIZE_TYPE__ unsigned int\n"
    "#define __PTRDIFF_TYPE__ int\n";

static const struct {
    const char *name;
    int special;
} specials[] = {
    { "__FILE__", S_FILE }, { "__LINE__", S_LINE }, { "__DATE__", S_DATE }, { "__TIME__", S_TIME },
    { "defined", S_DEFINED }, { "__VA_ARGS__", S_VA_ARGS }, { "__has_include", S_HAS_INCLUDE },
    { "_Pragma", S_PRAGMA }
};

/* What a run needs before its first name: the tables. c is all zeroes but for what cpp_run() was given.
   0, or -1 when there is no memory for them. (The test of the hide sets starts a run so, without a source.) */
int cpp_setup(struct cpp *c) {
    struct sym *y;
    size_t i;

    c->syms = tc_malloc(CPP_HASH * sizeof(*c->syms));
    if(!c->syms) {
        c->nomem = 1;
        return -1;
    }
    c->nbuckets = CPP_HASH;
    for(i = 0; i < CPP_HASH; i++) c->syms[i] = NULL;
    c->hs_table = tc_malloc(CPP_HS_HASH * sizeof(*c->hs_table));
    if(!c->hs_table) {
        c->nomem = 1;
        return -1;
    }
    c->hs_size = CPP_HS_HASH;
    for(i = 0; i < CPP_HS_HASH; i++) c->hs_table[i].age = 0;
    c->hs_age = 1;
    for(i = 0; i < sizeof(specials) / sizeof(specials[0]); i++) {
        y = cpp_intern(c, specials[i].name, strlen(specials[i].name));
        if(!y) return -1;
        y->special = (unsigned char)specials[i].special;
    }
    return 0;
}

/* Lines of #define and #undef, read as a file of that name would be, the first of them as that line of
   it. text is taken over. */
static void run_lines(struct cpp *c, const char *name, int line, struct tc_buf *text) {
    if(cpp_push_text(c, name, name, text, NULL)) return;
    c->src->lx.line = line;
    while(cpp_read_token(c, READ_ON)) { }               /* there is nothing but directives in it */
}

/* 1 when s[0..n) is what -D and -U name: an identifier, and where params are allowed its parameters in
   parentheses after it. Nothing else may reach the lines below, where a newline would start a directive. */
static int option_name(const char *s, size_t n, int params) {
    size_t i = 0;

    if(n == 0 || !((s[0] >= 'a' && s[0] <= 'z') || (s[0] >= 'A' && s[0] <= 'Z') || s[0] == '_')) return 0;
    while(i < n && ((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z') || (s[i] >= '0' && s[i] <= '9') || s[i] == '_')) i++;
    if(i == n) return 1;
    if(!params || s[i] != '(' || s[n - 1] != ')') return 0;
    for(i++; i < n - 1; i++)
        if(!((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z') || (s[i] >= '0' && s[i] <= '9') || s[i] == '_' ||
             s[i] == ',' || s[i] == '.' || s[i] == ' ' || s[i] == '\t')) return 0;
    return 1;
}

/* The predefined names, then -D and -U as the lines they stand for. Each option is a text of its own, line
   n of <command-line> for the n-th of them, so that whatever a value ends in (a backslash, a comment it
   opens, half a //) ends with it and never reaches the next one. Nothing is put after a value. */
static void options(struct cpp *c) {
    const struct cpp_opts *o = c->o;
    struct tc_buf b;
    const char *s, *eq;
    int i;

    tc_buf_init(&b);
    tc_buf_puts(&b, predefined);
    if(o->assembler) tc_buf_puts(&b, "#define __ASSEMBLER__ 1\n");     /* as GCC has it: headers ask */
    run_lines(c, "<built-in>", 1, &b);

    c->option = 1;
    for(i = 0; i < o->n_defines + o->n_undefs && !c->nomem && !c->stop; i++) {
        tc_buf_init(&b);
        if(i < o->n_defines) {
            s = o->defines[i];
            eq = strchr(s, '=');
            if(!option_name(s, eq ? (size_t)(eq - s) : strlen(s), 1)) {
                tc_say(c->d, TC_ERROR, "<command-line>", i + 1, "-D %.40s: what is defined must be a name", s);
                if(tc_too_many(c->d)) c->stop = 1;
                continue;
            }
            tc_buf_puts(&b, "#define ");
            if(!eq) {
                tc_buf_puts(&b, s);
                tc_buf_puts(&b, " 1");
            } else {
                tc_buf_put(&b, s, (size_t)(eq - s));
                tc_buf_putc(&b, ' ');
                for(s = eq + 1; *s; s++) tc_buf_putc(&b, *s == '\n' || *s == '\r' ? ' ' : *s);
            }
        } else {
            s = o->undefs[i - o->n_defines];
            if(!option_name(s, strlen(s), 0)) {
                tc_say(c->d, TC_ERROR, "<command-line>", i + 1, "-U %.40s: what is undefined must be a name", s);
                if(tc_too_many(c->d)) c->stop = 1;
                continue;
            }
            tc_buf_puts(&b, "#undef ");
            tc_buf_puts(&b, s);
        }
        run_lines(c, "<command-line>", i + 1, &b);
    }
    c->option = 0;
}

/* Everything of the run goes, but the text it wrote. */
void cpp_teardown(struct cpp *c) {
    struct chunk *ch;
    struct sym *y;
    struct fname *f;
    struct seen *e;
    size_t i;

    while(c->src) cpp_pop_file(c, 1);
    cpp_reset(c);
    while((ch = c->chunks) != NULL) {
        c->chunks = ch->next;
        tc_free(ch);
    }
    tc_buf_free(&c->scratch);
    tc_free(c->hs_table);
    if(c->syms) {
        for(i = 0; i < c->nbuckets; i++) {
            while((y = c->syms[i]) != NULL) {
                c->syms[i] = y->next;
                cpp_macro_free(y->macro);
                tc_free(y);
            }
        }
        tc_free(c->syms);
    }
    while((f = c->names) != NULL) {
        c->names = f->next;
        tc_free(f);
    }
    while((e = c->seen) != NULL) {
        c->seen = e->next;
        tc_free(e);
    }
}

int cpp_run(const struct cpp_opts *o, const char *path, struct tc_buf *out, struct tc_diag *d) {
    struct cpp c;
    struct tc_buf text;
    struct tok *t;
    int r;

    memset(&c, 0, sizeof(c));
    c.o = o;
    c.out = out;
    c.d = d;
    c.top.file = 1;
    c.obol = 1;
    c.opaid = out->len;
    tc_buf_init(&c.scratch);

    if(cpp_setup(&c) == 0) options(&c);
    if(!c.nomem && !c.stop) {
        tc_buf_init(&text);
        r = o->files->load(o->files->ctx, path, &text);
        if(r < 0 && !text.failed) {                     /* no source at all: trouble, not a mistake in one */
            tc_buf_free(&text);
            tc_say(d, TC_FATAL, NULL, 0, "cannot read %s: %s", path, strerror(-r));
        } else if(cpp_push_text(&c, path, path, &text, NULL) == 0) {
            c.files = 1;
            cpp_spend_run(&c, (unsigned long)(c.src->text.len / 32) + 1);
            c.oline = 1;
            c.ofile = c.src->name;
            if(!o->no_markers) {
                tc_buf_puts(out, "# 1 \"");
                put_escaped(out, path);
                tc_buf_puts(out, "\"\n");
            }
            while(!out->failed && (t = cpp_expand_next(&c, &c.top)) != NULL) {
                if(t->kind == T_IDENT && t->sym->special == S_PRAGMA) pragma_op(&c, t);
                else emit(&c, t);
            }
            if(!c.obol) tc_buf_putc(out, '\n');
        }
    }
    cpp_teardown(&c);
    cpp_total = c.total;
    if(c.nomem || out->failed) tc_say(d, TC_FATAL, NULL, 0, "out of memory");
    return tc_status(d, out);
}
