/*
SurfOS C toolchain: the preprocessor's files and directives
----------------------
File: direct.c  Date: 11/22/26
----------------------
cpp_read_token() gives the text's tokens one after another as if it were one file: a line that
starts with # is obeyed here and never seen by the caller, a group that an #if leaves out is
passed over, and an #include's file comes in where the line stood. So a macro's arguments may
run over directives. They do not run over a file's end: a call lies in one file, as GCC has it,
so that a ( forgotten in a header is said at the header's end and does not eat the program.

A file is read whole through the caller's struct tc_files, and the files open inside one another
are a list, not calls inside calls: 64 deep costs no stack.

When the text is assembly (cpp_opts' assembler), a line that begins with # and is no directive is
the assembler's comment: it goes through to the output whole, from its # on, nothing in it looked
at, replaced or said. Everything else is as for C.

A header whose whole text sits inside #ifndef NAME ... #endif is remembered with its NAME, and
one that says #pragma once: a later #include of the same path while NAME is defined reads nothing.
Paths are compared as text, and found through the table of names, in one step.
*/

#include <errno.h>
#include <string.h>
#include "cpp.h"

enum {
    D_DEFINE, D_UNDEF, D_INCLUDE, D_LINE, D_ERROR, D_WARNING, D_PRAGMA,
    D_IF, D_IFDEF, D_IFNDEF, D_ELIF, D_ELSE, D_ENDIF,          /* these are looked at in a skipped group too */
    D_COUNT
};

static const char *const dir_name[D_COUNT] = {
    "define", "undef", "include", "line", "error", "warning", "pragma",
    "if", "ifdef", "ifndef", "elif", "else", "endif"
};

static int going(const struct cpp *c) {
    return !c->nomem && !c->stop;
}

static void cond_update(struct cpp *c) {
    c->skipping = c->ncond > 0 && !(c->cond[c->ncond - 1] & C_LIVE);
}

/* --- the files open ----------------------------------------------------------------------- */

/* text becomes the file being read, shown under that name; path is where "x.h" is looked for beside
   it. text is taken over, whatever happens. 0, or -1 with the reason said. */
int cpp_push_text(struct cpp *c, const char *shown, const char *path, struct tc_buf *text, struct seen *seen) {
    struct src *s = NULL;
    size_t nsplice;

    if(text->failed) c->nomem = 1;
    else if(text->len > TC_FILE_MAX) {
        tc_say(c->d, TC_ERROR, shown, 0, "file too large (%d MB at most)", (int)(TC_FILE_MAX >> 20));
        if(tc_too_many(c->d)) c->stop = 1;
    } else {
        s = tc_malloc(sizeof(*s));
        if(!s) c->nomem = 1;
    }
    if(!s) {
        tc_buf_free(text);
        return -1;
    }
    memset(s, 0, sizeof(*s));
    s->text = *text;
    tc_buf_init(text);
    s->path = tc_strdup(path);
    s->name = cpp_fname(c, shown, strlen(shown));       /* a file read twice is two texts, line 1 twice */
    if(!s->path || !s->name || cpp_clean(c, &s->text, &s->splice, &nsplice)) {
        c->nomem = 1;
        tc_free(s->path);
        tc_buf_free(&s->text);
        tc_free(s);
        return -1;
    }
    cpp_lex_init(&s->lx, s->text.p, s->text.len, s->splice, nsplice);
    cpp_spend_run(c, 4 * (unsigned long)nsplice);       /* each was taken out and its place is kept while the file is open */
    s->cond_base = c->ncond;
    s->seen = seen;
    s->guard = GUARD_START;
    s->up = c->src;
    c->src = s;
    c->depth++;
    return 0;
}

/* The file being read is done with. Not quiet: it ended of itself, so an #if it left open is said,
   and if it kept a guarded header's shape to its end that is remembered. */
void cpp_pop_file(struct cpp *c, int quiet) {
    struct src *s = c->src;

    while(c->ncond > s->cond_base) {
        c->ncond--;
        if(!quiet && going(c)) cpp_say(c, TC_ERROR, c->cond_line[c->ncond], "this #if has no #endif");
    }
    cond_update(c);
    if(!quiet && s->guard == GUARD_DONE && s->seen) s->seen->guard = s->guard_sym;
    c->src = s->up;
    c->depth--;
    tc_free(s->path);
    tc_free(s->splice);
    tc_buf_free(&s->text);
    tc_free(s);
}

void cpp_pragma_once(struct cpp *c) {
    if(c->src && c->src->seen) c->src->seen->once = 1;
}

/* --- a directive's line ------------------------------------------------------------------- */

/* The rest of the line is passed over. Its tokens are still read, and each costs the run what a token costs:
   a group that #if leaves out, included again and again, is otherwise a minute's work for no charge. */
static void skip_line(struct cpp *c) {
    struct raw r;
    unsigned long n = 0;

    do {
        cpp_lex(c, &c->src->lx, &r, LEX_NOQUOTE);
        n++;
    } while(r.kind != T_NL && r.kind != T_EOF);
    cpp_spend_run(c, n);
}

/* The rest of the line as tokens. When memory runs out the line is still read to its end. */
static struct tok *line_tokens(struct cpp *c, int flags) {
    struct tok *head = NULL, **tail = &head, *t;
    struct raw r;

    for(;;) {
        cpp_lex(c, &c->src->lx, &r, flags);
        if(r.kind == T_NL || r.kind == T_EOF) break;
        t = cpp_tok_raw(c, &r);
        if(!t) continue;
        *tail = t;
        tail = &t->next;
    }
    return head;
}

static void no_more(struct cpp *c, const struct tok *t, const char *dir, int line) {
    if(t && going(c)) cpp_say(c, TC_WARNING, line, "extra tokens at end of #%s directive", dir);
}

/* list as text in the scratch buffer, with a 0: NULL when memory ran out. */
static const char *spelled(struct cpp *c, const struct tok *list) {
    struct tc_buf *b = &c->scratch;

    b->len = 0;
    cpp_spell(list, b);
    if(tc_buf_terminate(b)) {
        tc_buf_free(b);
        c->nomem = 1;
        return NULL;
    }
    return b->p;
}

/* --- #include ----------------------------------------------------------------------------- */

/* name in the folder dir[0..dn). 1: it is there, and unless probe (or its guard says there is nothing to
   read) it is now the file being read. 0: it is not there. -1: it could not be read (said). */
static int try_path(struct cpp *c, const char *dir, size_t dn, const char *name, size_t n, int line, int probe) {
    struct tc_buf text;
    struct seen *e;
    struct sym *y;
    char *path;
    size_t k = 0;
    int r;

    path = tc_malloc(dn + n + 2);
    if(!path) {
        c->nomem = 1;
        return -1;
    }
    if(dn) {
        memcpy(path, dir, dn);
        k = dn;
        if(path[k - 1] != '/') path[k++] = '/';
    }
    memcpy(path + k, name, n);
    path[k + n] = 0;

    y = cpp_lookup(c, path, k + n, 0);
    e = y ? y->seen : NULL;
    if(e && (e->once || (e->guard && e->guard->macro))) {
        tc_free(path);
        return 1;
    }
    if(c->files >= CPP_FILES_MAX) {                     /* a few files that each include the next a few times are */
        if(going(c))                                    /* soon more openings than anyone can wait for */
            cpp_say(c, TC_ERROR, line, "too many files (a run opens %ld at most)", CPP_FILES_MAX);
        c->stop = 1;
        tc_free(path);
        return -1;
    }
    tc_buf_init(&text);
    r = c->o->files->load(c->o->files->ctx, path, &text);
    if(r >= 0 && !text.failed) {
        c->files++;
        /* (too much: said, and the run is ending.) Its text is held while it is open, under every file that is
           open now: its bytes count once for each of those, or 64 files of 16 MB inside one another are a GB */
        cpp_spend_run(c, ((unsigned long)(text.len / 32) + 1) * (unsigned long)(c->depth > 0 ? c->depth : 1));
    }
    if(text.failed) {
        c->nomem = 1;
        r = -1;
    } else if(r == -ENOENT || r == -ENOTDIR) r = 0;
    else if(!going(c)) r = -1;
    else if(r < 0) {
        cpp_say(c, TC_ERROR, line, "cannot read %s: %s", path, strerror(-r));
        r = -1;
    } else if(probe) r = 1;
    else {
        if(!e) {
            y = cpp_lookup(c, path, k + n, 1);
            e = y ? tc_malloc(sizeof(*e)) : NULL;
            if(e) {
                e->guard = NULL;
                e->once = 0;
                e->next = c->seen;
                c->seen = e;
                y->seen = e;
            } else c->nomem = 1;
        }
        r = e && cpp_push_text(c, path, path, &text, e) == 0 ? 1 : -1;
    }
    tc_buf_free(&text);
    tc_free(path);
    return r;
}

/* "name" is looked for beside the file that asks, then both forms in the -I folders in their order,
   then in the system's. The answers are try_path()'s. */
static int find_include(struct cpp *c, const char *name, size_t n, int angled, int line, int probe) {
    const struct cpp_opts *o = c->o;
    const char *dir, *slash;
    int i, r;

    if(n == 0 || memchr(name, 0, n)) {
        cpp_say(c, TC_ERROR, line, "empty or bad file name in #include");
        return -1;
    }
    if(name[0] == '/') return try_path(c, "", 0, name, n, line, probe);
    if(!angled) {
        dir = c->src->path;
        slash = strrchr(dir, '/');
        r = try_path(c, dir, slash ? (size_t)(slash - dir) + 1 : 0, name, n, line, probe);
        if(r) return r;
    }
    for(i = 0; i < o->n_include_dirs; i++) {
        r = try_path(c, o->include_dirs[i], strlen(o->include_dirs[i]), name, n, line, probe);
        if(r) return r;
    }
    for(i = 0; i < o->n_sys_dirs; i++) {
        r = try_path(c, o->sys_dirs[i], strlen(o->sys_dirs[i]), name, n, line, probe);
        if(r) return r;
    }
    return 0;
}

/* A file's name in tokens: "name", or < and what follows to the next >. *after is the token after it.
   0, or -1 when t starts neither. The name's bytes stay good while the arena does. */
static int header_name(struct cpp *c, struct tok *t, const char **name, size_t *n, int *angled, struct tok **after) {
    struct tok *u, *last = NULL;
    const char *s;
    char *copy;

    if(t && t->kind == T_STRING && t->s[0] == '"') {
        *name = t->s + 1;
        *n = t->n - 2;
        *angled = 0;
        *after = t->next;
        return 0;
    }
    if(!cpp_is(t, P_LT)) return -1;
    for(u = t->next; u && !cpp_is(u, P_GT); u = u->next) last = u;
    if(!u) return -1;
    if(last) last->next = NULL;                         /* the list is cut for a moment, to spell the inside */
    s = spelled(c, last ? t->next : NULL);
    if(last) last->next = u;
    if(!s) return -1;
    copy = cpp_alloc(c, c->scratch.len + 1);
    if(!copy) return -1;
    memcpy(copy, s, c->scratch.len + 1);
    *name = copy;
    *n = c->scratch.len;
    *angled = 1;
    *after = u->next;
    return 0;
}

static void do_include(struct cpp *c, int line) {
    struct src *s = c->src;
    struct tok *t = NULL, *rest = NULL;
    struct raw r;
    const char *name = NULL;
    size_t n = 0;
    int angled = 0, found;

    cpp_lex(c, &s->lx, &r, LEX_HEADER);
    if(r.kind == T_HEADER) {
        name = r.s + 1;                                 /* in the file's own text, which stays */
        n = r.n - 2;
        angled = r.s[0] == '<';
        no_more(c, line_tokens(c, 0), "include", line);
    } else {
        if(r.kind != T_NL && r.kind != T_EOF) {         /* anything else: macros first, then one of the forms */
            t = cpp_tok_raw(c, &r);
            if(t) t->next = line_tokens(c, 0);
            else skip_line(c);
        }
        if(!going(c)) return;
        t = cpp_expand_list(c, t);
        if(!going(c)) return;
        if(header_name(c, t, &name, &n, &angled, &rest) || rest) {
            if(going(c)) cpp_say(c, TC_ERROR, line, "#include expects \"file\" or <file>");
            return;
        }
    }
    if(!going(c)) return;
    if(c->depth > CPP_INCLUDE_MAX) {                    /* a file that includes itself would never end */
        cpp_say(c, TC_ERROR, line, "#include nested too deeply (%d at most)", CPP_INCLUDE_MAX);
        c->stop = 1;
        return;
    }
    found = find_include(c, name, n, angled, line, 0);
    if(found == 0) cpp_say(c, TC_ERROR, line, "%.*s: no such file", n > 200 ? 200 : (int)n, name);
}

/* --- #if ---------------------------------------------------------------------------------- */

static int is_defined(const struct sym *y) {
    return y->macro || y->special == S_FILE || y->special == S_LINE || y->special == S_DATE ||
           y->special == S_TIME || y->special == S_HAS_INCLUDE;
}

static void set_number(struct tok *t, int v) {
    t->kind = T_NUMBER;
    t->s = v ? "1" : "0";
    t->n = 1;
    t->sym = NULL;
}

/* The truth of an #if's line. Its macros are replaced a token at a time, so that when defined or
   __has_include comes, written there or made by a macro, what follows it is still as it was written:
   a name to ask about, not a macro to replace. Then the arithmetic. */
static int if_value(struct cpp *c, struct tok *list, int line) {
    struct tok *head = NULL, **tail = &head, *t, *u, *after;
    struct stream st;
    const char *name;
    size_t n;
    int angled, r;

    if(!going(c)) return 0;
    if(!list) {
        cpp_say(c, TC_ERROR, line, "#if with no expression");
        return 0;
    }
    st.head = list;
    st.file = 0;
    st.space = 0;
    while((t = cpp_expand_next(c, &st)) != NULL) {
        if(t->kind == T_IDENT && t->sym->special == S_DEFINED) {
            u = st.head;
            if(cpp_is(u, P_LPAREN)) {
                u = u->next;
                after = u ? u->next : NULL;
                if(!cpp_is(after, P_RPAREN)) u = NULL;
                else after = after->next;
            } else after = u ? u->next : NULL;
            if(!u || u->kind != T_IDENT) {
                cpp_say(c, TC_ERROR, line, "\"defined\" needs a name after it");
                return 0;
            }
            set_number(t, is_defined(u->sym));
            st.head = after;
        } else if(t->kind == T_IDENT && t->sym->special == S_HAS_INCLUDE) {
            u = st.head;
            if(!cpp_is(u, P_LPAREN) || header_name(c, u->next, &name, &n, &angled, &after) || !cpp_is(after, P_RPAREN)) {
                if(going(c)) cpp_say(c, TC_ERROR, line, "__has_include needs (\"file\") or (<file>) after it");
                return 0;
            }
            r = find_include(c, name, n, angled, line, 1);
            if(r < 0) return 0;
            set_number(t, r);
            st.head = after->next;
        }
        *tail = t;
        tail = &t->next;
    }
    if(!going(c)) return 0;
    return cpp_eval(c, head, line);
}

static void cond_push(struct cpp *c, int live, int line) {
    if(c->ncond == CPP_COND_MAX) {
        cpp_say(c, TC_ERROR, line, "#if nested too deeply (%d at most)", CPP_COND_MAX);
        c->stop = 1;
        return;
    }
    c->cond[c->ncond] = (unsigned char)(c->skipping ? C_TAKEN | C_DEAD : live ? C_LIVE | C_TAKEN : 0);
    c->cond_line[c->ncond] = line;
    c->ncond++;
    cond_update(c);
}

/* #if, #ifdef, #ifndef, #elif, #else, #endif. was_start: nothing but white space came before in this file. */
static void conditional(struct cpp *c, int d, int line, int was_start) {
    struct src *s = c->src;
    struct tok *t;
    unsigned char *f;
    int v = 0;

    if(d == D_IF || d == D_IFDEF || d == D_IFNDEF) {
        if(c->skipping) skip_line(c);                   /* inside a skipped group only its #endif matters */
        else if(d == D_IF) v = if_value(c, line_tokens(c, 0), line);
        else {
            t = line_tokens(c, 0);
            if(!going(c)) return;
            if(!t) cpp_say(c, TC_ERROR, line, "#%s needs a name after it", dir_name[d]);
            else if(t->kind != T_IDENT) cpp_say(c, TC_ERROR, line, "#%s needs a name, not \"%.40s\"", dir_name[d], t->s);
            else {
                v = is_defined(t->sym);
                if(d == D_IFNDEF) v = !v;
                no_more(c, t->next, dir_name[d], line);
                if(d == D_IFNDEF && was_start && c->ncond < CPP_COND_MAX) {
                    s->guard = GUARD_INSIDE;            /* a guarded header starts so */
                    s->guard_sym = t->sym;
                    s->guard_level = c->ncond + 1;
                }
            }
        }
        if(going(c)) cond_push(c, v, line);
        return;
    }

    if(c->ncond == s->cond_base) {
        cpp_say(c, TC_ERROR, line, "#%s without #if", dir_name[d]);
        skip_line(c);
        return;
    }
    f = &c->cond[c->ncond - 1];
    if(d == D_ENDIF) {
        t = line_tokens(c, LEX_NOQUOTE);
        if(!(*f & C_DEAD)) no_more(c, t, "endif", line);
        c->ncond--;
        cond_update(c);
        if(s->guard == GUARD_INSIDE && c->ncond + 1 == s->guard_level) s->guard = GUARD_DONE;
        return;
    }
    if(s->guard == GUARD_INSIDE && c->ncond == s->guard_level) s->guard = GUARD_NONE;
    if(*f & C_ELSE) {
        cpp_say(c, TC_ERROR, line, "#%s after #else", dir_name[d]);
        *f &= (unsigned char)~C_LIVE;
        skip_line(c);
    } else if(d == D_ELSE) {
        if(*f & C_TAKEN) *f &= (unsigned char)~C_LIVE;
        else *f |= C_LIVE | C_TAKEN;
        *f |= C_ELSE;
        t = line_tokens(c, LEX_NOQUOTE);
        if(!(*f & C_DEAD)) no_more(c, t, "else", line);
    } else if(*f & C_TAKEN) {                           /* #elif after a group that was read: not worked out */
        *f &= (unsigned char)~C_LIVE;
        skip_line(c);
    } else if(if_value(c, line_tokens(c, 0), line)) *f |= C_LIVE | C_TAKEN;
    cond_update(c);
}

/* --- #line, #error, #pragma --------------------------------------------------------------- */

/* #line 12 "name", after macros; marker: the line was # 12 "name" 1, as a preprocessor writes them. */
static void do_line(struct cpp *c, struct tok *t, int line, int marker) {
    struct tc_buf *b = &c->scratch;
    struct fname *f = NULL;
    struct tok *u;
    const char *p, *end;
    long v = 0;
    size_t i;

    if(!marker) t = cpp_expand_list(c, t);
    if(!going(c)) return;
    if(!t || t->kind != T_NUMBER) {
        cpp_say(c, TC_ERROR, line, "#line needs a line number");
        return;
    }
    for(i = 0; i < t->n; i++) {
        if(t->s[i] < '0' || t->s[i] > '9' || v > (CPP_LINE_MAX - (t->s[i] - '0')) / 10) {
            cpp_say(c, TC_ERROR, line, "#line: \"%.40s\" is not a line number (1 to %ld)", t->s, CPP_LINE_MAX);
            return;
        }
        v = v * 10 + (t->s[i] - '0');
    }
    if(v == 0 && !marker) cpp_say(c, TC_WARNING, line, "#line 0: lines are counted from 1");
    u = t->next;
    if(u) {
        if(u->kind != T_STRING || u->s[0] != '"') {
            cpp_say(c, TC_ERROR, line, "#line: \"%.40s\" is not a file name in quotes", u->s);
            return;
        }
        b->len = 0;
        p = u->s + 1;
        end = u->s + u->n - 1;
        for(; p < end; p++) {
            if(*p == '\\' && p + 1 < end && (p[1] == '"' || p[1] == '\\')) p++;
            tc_buf_putc(b, *p);
        }
        if(b->failed) {
            tc_buf_free(b);
            c->nomem = 1;
            return;
        }
        if(strlen(c->src->name->name) == b->len && !memcmp(c->src->name->name, b->p ? b->p : "", b->len)) f = c->src->name;
        else f = cpp_fname(c, b->p ? b->p : "", b->len);
        if(!f) return;
        if(!marker) no_more(c, u->next, "line", line);
    }
    c->src->lx.line = (int)v;                           /* the line after this one has that number */
    c->omark = 1;                                       /* and the text says so, even if it stood there already */
    if(f) c->src->name = f;
}

static void directive(struct cpp *c) {
    struct src *s = c->src;
    struct cpp_mark mark;
    struct tok *t;
    struct raw r;
    const char *text;
    int d = -1, line, was_start;

    was_start = s->guard == GUARD_START;
    if(s->guard != GUARD_INSIDE) s->guard = GUARD_NONE;
    cpp_lex(c, &s->lx, &r, LEX_NOQUOTE);
    line = r.line;
    if(r.kind == T_NL || r.kind == T_EOF) return;       /* # alone on its line */
    if(r.kind == T_IDENT) {
        for(d = 0; d < D_COUNT; d++)
            if(strlen(dir_name[d]) == r.n && !memcmp(dir_name[d], r.s, r.n)) break;
        if(d == D_COUNT) d = -1;
    }
    if(c->skipping && d < D_IF) {
        skip_line(c);
        return;
    }

    cpp_mark(c, &mark);                                 /* what the line needs goes again at its end */
    switch(d) {
    case D_DEFINE:
        t = line_tokens(c, 0);
        if(going(c)) cpp_define(c, t, line);
        break;
    case D_UNDEF:
        t = line_tokens(c, 0);
        if(going(c)) cpp_undef(c, t, line);
        break;
    case D_INCLUDE:
        do_include(c, line);
        break;
    case D_LINE:
        do_line(c, line_tokens(c, 0), line, 0);
        break;
    case D_ERROR:
    case D_WARNING:
        text = spelled(c, line_tokens(c, LEX_NOQUOTE));
        if(text && going(c)) cpp_say(c, d == D_ERROR ? TC_ERROR : TC_WARNING, line, "#%s %s", dir_name[d], text);
        break;
    case D_PRAGMA:
        t = line_tokens(c, LEX_NOQUOTE);
        if(!going(c)) break;
        if(t && !t->next && t->kind == T_IDENT && !strcmp(t->s, "once")) cpp_pragma_once(c);
        else {
            text = spelled(c, t);
            if(text) cpp_emit_pragma(c, s->name, line, text, c->scratch.len);
        }
        break;
    case -1:
        if(r.kind == T_NUMBER) {
            t = cpp_tok_raw(c, &r);
            if(t) t->next = line_tokens(c, 0);
            else skip_line(c);
            do_line(c, t, line, 1);
        } else {
            cpp_say(c, TC_ERROR, line, "unknown directive #%.*s", r.n > 40 ? 40 : (int)r.n, r.s);
            skip_line(c);
        }
        break;
    default:
        conditional(c, d, line, was_start);
        break;
    }
    cpp_release(c, &mark);
}

/* --- the text's tokens -------------------------------------------------------------------- */

/* In assembly: 1 when the # at hash, the first thing on its line, begins a directive: one of the names
   above follows it, after blanks. Anything else is the assembler's comment, "# like this", and no
   directive at all, not even an unknown one. (A comment whose first word is a directive's name is taken
   for the directive, as GCC takes it: "# if this fails" is an #if.) */
static int asm_directive(const char *hash, const char *end) {
    const char *p = hash + 1, *q;
    int d;

    while(p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\f' || *p == '\v')) p++;
    for(q = p; q < end && *q >= 'a' && *q <= 'z'; q++) { }              /* every directive's name is small letters */
    if(q < end && ((*q >= 'A' && *q <= 'Z') || (*q >= '0' && *q <= '9') || *q == '_')) return 0;    /* a longer word */
    for(d = 0; d < D_COUNT; d++)
        if(strlen(dir_name[d]) == (size_t)(q - p) && !memcmp(dir_name[d], p, (size_t)(q - p))) return 1;
    return 0;
}

/* The next token of the text, directives obeyed on the way; NULL at the end of the first file, or when
   the run is ending. READ_PAREN: a macro's name was read and its ( is looked for: the ( if the next token
   is one, and NULL otherwise, with that token (or directive, or the file's end) still to come: it is
   looked at quietly and the text is put back as it was found, the ends of lines before that token too, so
   nothing of it is kept in the arena, and what there is to say of it is said when it is read. READ_ARGS: a
   call's arguments are being read, which the file's end ends: NULL, and the end is still to come.

   A line's end read on the way of a plain read ends a line of the source (c->obreak, which assembly's lines
   go by): the ends inside a call's arguments do not, nor those before its (. */
struct tok *cpp_read_token(struct cpp *c, int how) {
    struct lexer before, first;
    struct src *s;
    struct raw r;

    if(!c->src) return NULL;
    first = c->src->lx;
    for(;;) {
        s = c->src;
        if(!s || !going(c)) return NULL;
        before = s->lx;
        cpp_lex(c, &s->lx, &r, how == READ_PAREN ? LEX_QUIET : c->skipping ? LEX_NOQUOTE : 0);
        if(r.kind == T_EOF) {
            if(how == READ_PAREN) s->lx = first;
            if(how != READ_ON) return NULL;             /* the next plain read comes here again */
            cpp_pop_file(c, 0);
            continue;
        }
        if(r.kind == T_NL) {                            /* a line's end is read as a token is, and costs the run */
            cpp_spend_run(c, 1);                        /* as one: empty lines and lines of # alone are not free */
            if(how == READ_ON) c->obreak = 1;
            continue;
        }
        if(how == READ_PAREN) {
            if(r.kind != T_PUNCT || r.punct != P_LPAREN) {
                s->lx = first;
                return NULL;
            }
            s->lx = before;
            cpp_lex(c, &s->lx, &r, 0);                  /* it is the (: read once more, to keep */
        } else if(r.bol && r.kind == T_PUNCT && (r.punct == P_HASH || r.punct == P_HASH2)) {
            if(c->o->assembler && r.punct == P_HASH && !asm_directive(r.s, s->lx.end)) {
                s->lx.p = memchr(r.s, '\n', (size_t)(s->lx.end - r.s));        /* there is one: the text ends in it */
                if(c->skipping) continue;
                if(how == READ_ARGS) {                  /* a comment's line cannot go into the middle of a statement, */
                    cpp_say(c, TC_ERROR, r.line,        /* nor be one of the call's arguments */
                            "a line that begins with # stands between the arguments of a macro: it is left out");
                    continue;
                }
                if(s->guard != GUARD_INSIDE) s->guard = GUARD_NONE;    /* a comment of the assembler's: its line goes */
                cpp_emit_comment(c, s->name, r.line, r.s, (size_t)(s->lx.p - r.s));     /* through whole */
                continue;
            }
            cpp_spend_run(c, 1);
            directive(c);
            continue;
        }
        if(c->skipping) {
            skip_line(c);
            continue;
        }
        if(s->guard != GUARD_INSIDE) s->guard = GUARD_NONE;
        if(how == READ_ON && r.bol) {                   /* a line of the source begins here */
            c->sfile = s->name;
            c->sline = r.line;
        }
        return cpp_tok_raw(c, &r);
    }
}
