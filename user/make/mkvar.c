/*
SurfOS make: macros
----------------------
File: mkvar.c   Date: 11/22/26
----------------------
The table of macros. Each has an origin, and a new value takes the place of the old one only when
its origin is at least as strong (mk.h's MK_O_ order): the built-in ones give way to the
environment's, those to the makefile's, those to the command line's, and "override" beats them
all. With -e the environment's come in as MK_O_ENV_OVERRIDE, above the makefile's.

A macro is recursive (its value is expanded each time it is used) or simple (expanded once, when
it was set). The commands' environment gets the macros that came from the environment or the
command line and those the makefile exports, with their values expanded, just before a command
or a $(shell) runs: again only when a macro was set since the last time (env_stale), so once
for a whole build.
*/

#include <string.h>
#include "mk.h"

struct mk_macro *mk_macro_find(struct mk *m, const char *name, size_t n) {
    struct mk_macro *v = m->macros[mk_hash(name, n)];

    /* by length: a looked-up name is n bytes and need not end in a 0, and the stored one must not be read past its own */
    for(; v; v = v->hnext) if(strlen(v->name) == n && !memcmp(v->name, name, n)) return v;
    return NULL;
}

int mk_macro_set(struct mk *m, const char *name, size_t n, const char *value, size_t vn, int origin, int recursive) {
    struct mk_macro *v;
    char *copy;
    unsigned h;

    if(!n || n > MK_NAME_MAX) {
        mk_error(m, n ? "a macro's name is longer than %d bytes" : "a macro with no name", MK_NAME_MAX);
        return -1;
    }
    if(vn > MK_TEXT_MAX) {
        mk_error(m, "the value of %.*s is longer than %lu bytes", (int)(n > 40 ? 40 : n), name, (unsigned long)MK_TEXT_MAX);
        return -1;
    }
    v = mk_macro_find(m, name, n);
    if(v && v->origin > origin) {
        v->contested = 1;
        return 1;
    }
    copy = tc_strndup(value, vn);
    if(!copy) { mk_nomem(m); return -1; }
    if(!v) {
        v = mk_alloc(m, sizeof(*v));
        if(v) v->name = mk_strn(m, name, n);
        if(!v || !v->name) { tc_free(copy); return -1; }
        h = mk_hash(name, n);
        v->hnext = m->macros[h];
        m->macros[h] = v;
        if(m->macro_last) m->macro_last->next = v;
        else m->macro_first = v;
        m->macro_last = v;
    } else tc_free(v->value);
    v->value = copy;
    v->origin = (unsigned char)origin;
    v->recursive = (unsigned char)recursive;
    m->env_stale = 1;
    return 0;
}

/* The entry stays (the chunks are never given back) with nothing in it: it reads as not defined. */
void mk_macro_undefine(struct mk *m, const char *name, size_t n) {
    struct mk_macro *v = mk_macro_find(m, name, n);

    if(!v || v->origin > MK_O_FILE) return;
    v->value[0] = 0;
    v->origin = MK_O_UNDEFINED;
    v->exported = 0;
    m->env_stale = 1;
}

const char *mk_origin_name(int origin) {
    static const char *const name[] = { "undefined", "default", "environment", "file", "environment override",
                                        "command line", "override", "automatic" };

    return name[origin >= 0 && origin <= MK_O_AUTOMATIC ? origin : 0];
}

void mk_macros_free(struct mk *m) {
    struct mk_macro *v;

    for(v = m->macro_first; v; v = v->next) tc_free(v->value);
    m->macro_first = m->macro_last = NULL;
    memset(m->macros, 0, sizeof(m->macros));
}

int mk_define(struct mk *m, const char *name, const char *value, int origin, int exported) {
    struct mk_macro *v;
    /* only the command line's is makefile text; the environment's and main's own (MAKE, CURDIR) are taken as they
       are, so that a $ in a path stays one */
    int r = mk_macro_set(m, name, strlen(name), value, strlen(value), origin, origin == MK_O_CMDLINE);

    if(r < 0) return -1;
    v = mk_macro_find(m, name, strlen(name));
    if(v && exported) v->exported = 1;
    if(v && (origin == MK_O_ENV || origin == MK_O_ENV_OVERRIDE)) v->env = 1;
    return 0;
}

/* A name the environment can hold and a shell can use: letters, digits and _. */
static int env_name(const char *s) {
    if(!*s || (*s >= '0' && *s <= '9')) return 0;
    for(; *s; s++)
        if(!((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9') || *s == '_')) return 0;
    return 1;
}

int mk_export_all(struct mk *m) {
    struct mk_macro *v;
    struct tc_buf b;
    const char *file = m->file;
    int line = m->line, r = 0;

    if(!m->env_stale || m->env_busy) return 0;
    m->env_busy = 1;                            /* a $(shell) in a value must not come back here */
    m->env_stale = 0;
    tc_buf_init(&b);
    for(v = m->macro_first; v && !r; v = v->next) {
        if(!env_name(v->name)) continue;
        if(v->env && !v->exported) {            /* unexport of what the environment brought */
            m->host->setenv(m->host->ctx, v->name, NULL);
            continue;
        }
        if(v->origin == MK_O_UNDEFINED) continue;
        if(!v->exported && !(m->export_all && v->origin != MK_O_DEFAULT)) continue;
        b.len = 0;
        if(v->recursive ? mk_expand(m, v->value, strlen(v->value), &b) : tc_buf_puts(&b, v->value)) r = -1;
        else if(tc_buf_terminate(&b)) { mk_nomem(m); r = -1; }
        else if(m->host->setenv(m->host->ctx, v->name, b.p) < 0) {
            m->file = NULL;
            mk_error(m, "*** %s cannot be put into the commands' environment.  Stop.", v->name);
            r = -1;
        }
    }
    if(b.failed) mk_nomem(m);
    tc_buf_free(&b);
    m->env_busy = 0;
    m->file = file;
    m->line = line;
    return r || m->stop ? -1 : 0;
}
