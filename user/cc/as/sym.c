/*
SurfOS C toolchain: the assembler
----------------------
File: sym.c     Date: 11/22/26
----------------------
Symbols, sections and what is written into a section. Names are found through indexes that hold
numbers into the run's arrays, so an index's shape never reaches the object: symbols and
sections come out in the order the text first named them, on every host.

A section's attributes when .section gives none are those of the ELF specification's special
sections, and of GNU as for the names a compiler makes of them: .text, .text.*, .init and .fini
are code, .data and .data.* written, .bss and .bss.* written and without contents, .rodata and
.rodata.* read-only data, .note* a note; any other name is neither loaded nor written.
*/

#include <string.h>
#include "as.h"

/* --- names -------------------------------------------------------------------------------- */

/* An index is a balanced binary tree (an AVL tree: Adelson-Velsky and Landis, 1962) over names, compared as
   bytes. A hash table was here first, and names made to collide turned every lookup into a walk over all of
   them; no text can do that to a tree whose two sides never differ in height by more than one. Its height stays
   under 1.45 log2(n), so a lookup is at most that many comparisons whatever the names are and whatever order
   they come in. Nodes are numbered from 1 in the order they were added; 0 is no node. */

#define AS_INDEX_DEPTH 64       /* over 1.45 log2 of any count that fits a long's 31 bits */

static const char *name_of(struct as *a, int which, long i) {
    return which == H_SYM ? a->sym[i]->name : a->sec[i]->name;
}

/* name[0..len) against the name of node n: below 0, 0, above 0 */
static int index_cmp(struct as *a, struct as_index *x, int which, const char *name, size_t len, long n) {
    const char *s = name_of(a, which, x->node[n - 1].idx);
    size_t m = strlen(s);
    int r = memcmp(name, s, len < m ? len : m);

    x->steps++;
    if(r) return r;
    return len < m ? -1 : len > m;
}

static long index_node(struct as *a, struct as_index *x, int which, const char *name, size_t len) {
    long n = x->root;
    int c;

    while(n) {
        c = index_cmp(a, x, which, name, len, n);
        if(!c) return n;
        n = c < 0 ? x->node[n - 1].left : x->node[n - 1].right;
    }
    return 0;
}

/* the number name[0..len) was added with, or -1 */
long as_index_find(struct as *a, struct as_index *x, int which, const char *name, size_t len) {
    long n = index_node(a, x, which, name, len);

    return n ? x->node[n - 1].idx : -1;
}

static int height_of(const struct as_index *x, long n) {
    return n ? x->node[n - 1].height : 0;
}

static void set_height(struct as_index *x, long n) {
    int l = height_of(x, x->node[n - 1].left), r = height_of(x, x->node[n - 1].right);

    x->node[n - 1].height = 1 + (l > r ? l : r);
}

/* n's left child comes up over it; the new top comes back */
static long rotate_right(struct as_index *x, long n) {
    long l = x->node[n - 1].left;

    x->node[n - 1].left = x->node[l - 1].right;
    x->node[l - 1].right = n;
    set_height(x, n);
    set_height(x, l);
    return l;
}

static long rotate_left(struct as_index *x, long n) {
    long r = x->node[n - 1].right;

    x->node[n - 1].right = x->node[r - 1].left;
    x->node[r - 1].left = n;
    set_height(x, n);
    set_height(x, r);
    return r;
}

/* n after one of its sides grew by a node: its height, and a rotation or two when the sides differ by 2 */
static long rebalance(struct as_index *x, long n) {
    long l = x->node[n - 1].left, r = x->node[n - 1].right;
    int d = height_of(x, l) - height_of(x, r);

    if(d > 1) {
        if(height_of(x, x->node[l - 1].left) < height_of(x, x->node[l - 1].right)) x->node[n - 1].left = rotate_left(x, l);
        return rotate_right(x, n);
    }
    if(d < -1) {
        if(height_of(x, x->node[r - 1].right) < height_of(x, x->node[r - 1].left)) x->node[n - 1].right = rotate_right(x, r);
        return rotate_left(x, n);
    }
    set_height(x, n);
    return n;
}

/* idx's name (already in its array, and not yet in the index) is added: 0, or -1 with memory said */
int as_index_add(struct as *a, struct as_index *x, int which, long idx) {
    const char *name = name_of(a, which, idx);
    size_t len = strlen(name);
    long path[AS_INDEX_DEPTH], n, top;
    char right[AS_INDEX_DEPTH];
    struct as_node *q;
    int depth = 0;

    q = as_grow(a, x->node, &x->cap, x->n + 1, sizeof(*x->node));
    if(!q) return -1;
    x->node = q;
    for(n = x->root; n; n = right[depth - 1] ? x->node[n - 1].right : x->node[n - 1].left) {
        if(depth == AS_INDEX_DEPTH) { as_nomem(a); return -1; }        /* cannot be: see AS_INDEX_DEPTH */
        path[depth] = n;
        right[depth++] = index_cmp(a, x, which, name, len, n) > 0;
    }
    q = &x->node[x->n++];
    q->idx = idx;
    q->left = q->right = 0;
    q->height = 1;
    top = x->n;
    while(depth--) {                                    /* back up the way down, each node over its new child */
        n = path[depth];
        if(right[depth]) x->node[n - 1].right = top;
        else x->node[n - 1].left = top;
        top = rebalance(x, n);
    }
    x->root = top;
    return 0;
}

/* --- symbols ------------------------------------------------------------------------------ */

static struct as_sym *sym_new(struct as *a, const char *name, size_t len) {
    struct as_sym *s, **q;

    if(a->nsym >= AS_SYMS_MAX) {
        as_err(a, "more than %ld symbols", AS_SYMS_MAX);
        a->stop = 1;
        return NULL;
    }
    q = as_grow(a, a->sym, &a->csym, a->nsym + 1, sizeof(*a->sym));
    if(!q) return NULL;
    a->sym = q;
    s = as_alloc(a, sizeof(*s));
    if(!s) return NULL;
    memset(s, 0, sizeof(*s));
    s->sec = SEC_UNDEF;
    s->file = a->file;
    s->line = a->line;
    if(name) {
        s->name = tc_strndup(name, len);
        if(!s->name) { as_nomem(a); tc_free(s); return NULL; }
        s->temp = len >= 2 && name[0] == '.' && name[1] == 'L';
    }
    a->sym[a->nsym++] = s;
    return s;
}

struct as_sym *as_sym_get(struct as *a, const char *name, size_t len) {
    long i = as_index_find(a, &a->isym, H_SYM, name, len);
    struct as_sym *s;

    if(i >= 0) return a->sym[i];
    s = sym_new(a, name, len);
    if(!s) return NULL;
    if(as_index_add(a, &a->isym, H_SYM, a->nsym - 1)) return NULL;     /* it stays in the array: the run ends */
    return s;
}

/* A name that .set gave a value is given another, and expressions hold the old symbol. What used the name until
   here keeps the value it had then, as in GNU as: the old symbol stays as it is, out of the object's table, and
   the name goes on as a new one in the old one's place, with its binding, type and size. */
struct as_sym *as_sym_again(struct as *a, struct as_sym *old) {
    long at = as_index_find(a, &a->isym, H_SYM, old->name, strlen(old->name));
    struct as_sym *s = sym_new(a, old->name, strlen(old->name));

    if(!s || at < 0) return NULL;
    s->bind = old->bind;
    s->type = old->type;
    s->vis = old->vis;
    s->used = old->used;
    s->has_size = old->has_size;
    s->size = old->size;
    s->redef = 1;
    old->bind = B_NONE;
    old->past = 1;
    a->sym[a->nsym - 1] = old;                          /* the name keeps its place among the symbols, where */
    a->sym[at] = s;                                     /* the index has it; the old value goes to the end */
    return s;
}

struct as_sym *as_sym_anon(struct as *a) {
    return sym_new(a, NULL, 0);
}

/* .file "name": a symbol among the others, where the text has it, and in no index: its name is no symbol's */
struct as_sym *as_sym_file(struct as *a, const char *name, size_t len) {
    struct as_sym *s = sym_new(a, name, len);

    if(!s) return NULL;
    s->isfile = 1;
    s->temp = 0;
    s->type = STT_FILE;
    s->sec = SEC_ABS;
    return s;
}

int as_sym_define(struct as *a, struct as_sym *s) {
    struct as_sec *sec = a->sec[a->cur];

    if(s->sec != SEC_UNDEF || s->equ) {
        if(s->name) as_err(a, "`%s' is already defined (line %d)", s->name, s->line);
        else as_err(a, "a label defined twice");
        return -1;
    }
    s->sec = a->cur;
    s->off = sec->len;
    s->nins = sec->nins;
    s->value = 0;
    s->file = a->file;
    s->line = a->line;
    return 0;
}

struct as_sym *as_sym_here(struct as *a) {
    struct as_sym *s = as_sym_anon(a);

    if(s) as_sym_define(a, s);
    return s;
}

/* --- numeric labels ----------------------------------------------------------------------- */

static struct as_num *num_get(struct as *a, as_val n) {
    struct as_num *q;
    long cap = a->cnum;
    int i;

    for(i = 0; i < a->nnum; i++)
        if(a->num[i].n == n) return &a->num[i];
    if(a->nnum >= AS_NUMS_MAX) {
        as_err(a, "more than %d different numeric labels", AS_NUMS_MAX);
        return NULL;
    }
    q = as_grow(a, a->num, &cap, a->nnum + 1, sizeof(*a->num));
    if(!q) return NULL;
    a->num = q;
    a->cnum = (int)cap;
    q = &a->num[a->nnum++];
    memset(q, 0, sizeof(*q));
    q->n = n;
    return q;
}

int as_num_label(struct as *a, as_val n) {
    struct as_num *e = num_get(a, n);
    struct as_sym *s;

    if(!e) return -1;
    s = e->next ? e->next : as_sym_anon(a);
    if(!s) return -1;
    e->next = NULL;
    if(as_sym_define(a, s)) return -1;
    e->last = s;
    return 0;
}

struct as_sym *as_num_ref(struct as *a, as_val n, int forward) {
    struct as_num *e = num_get(a, n);
    char buf[24];

    if(!e) return NULL;
    if(!forward) {
        if(!e->last) {
            as_fmt(buf, n);
            as_err(a, "no label `%s:' before this line", buf);
        }
        return e->last;
    }
    if(!e->next) {
        e->next = as_sym_anon(a);
        e->file = a->file;
        e->line = a->line;
    }
    return e->next;
}

/* --- sections ----------------------------------------------------------------------------- */

static int starts(const char *name, size_t len, const char *prefix) {
    size_t n = strlen(prefix);

    return len == n ? !memcmp(name, prefix, n) : len > n && !memcmp(name, prefix, n) && name[n] == '.';
}

static void default_attrs(const char *name, size_t len, unsigned long *flags, unsigned long *type) {
    *type = SHT_PROGBITS;
    *flags = 0;
    if(starts(name, len, ".text") || (len == 5 && (!memcmp(name, ".init", 5) || !memcmp(name, ".fini", 5))))
        *flags = SHF_ALLOC | SHF_EXECINSTR;
    else if(starts(name, len, ".data")) *flags = SHF_ALLOC | SHF_WRITE;
    else if(starts(name, len, ".rodata")) *flags = SHF_ALLOC;
    else if(starts(name, len, ".bss")) {
        *flags = SHF_ALLOC | SHF_WRITE;
        *type = SHT_NOBITS;
    }
    else if(starts(name, len, ".note") && !(len == 15 && !memcmp(name, ".note.GNU-stack", 15)))
        *type = SHT_NOTE;                               /* that one is a mark, not a note: PROGBITS, as GNU as has it */
}

/* The section's number, made if it is new. have: the text gave flags, type and entsize, which a section that
   exists must already have. -1: said. */
int as_sec_get(struct as *a, const char *name, size_t len, int have, unsigned long flags, unsigned long type,
               unsigned long entsize) {
    long i = as_index_find(a, &a->isec, H_SEC, name, len);
    struct as_sec *s, **q;
    long cap = a->csec;

    if(i >= 0) {
        s = a->sec[i];
        if(have && (s->flags != flags || s->type != type || s->entsize != entsize)) {
            as_err(a, "section `%s' was given other flags or another type before", s->name);
            return -1;
        }
        return (int)i;
    }
    if(a->nsec >= AS_SECTIONS_MAX) {
        as_err(a, "more than %d sections", AS_SECTIONS_MAX);
        a->stop = 1;
        return -1;
    }
    q = as_grow(a, a->sec, &cap, a->nsec + 1, sizeof(*a->sec));
    if(!q) return -1;
    a->sec = q;
    a->csec = (int)cap;
    s = as_alloc(a, sizeof(*s));
    if(!s) return -1;
    memset(s, 0, sizeof(*s));
    tc_buf_init(&s->data);
    s->name = tc_strndup(name, len);
    if(!s->name) { as_nomem(a); tc_free(s); return -1; }
    if(have) {
        s->flags = flags;
        s->type = type;
        s->entsize = entsize;
    }
    else default_attrs(name, len, &s->flags, &s->type);
    s->align = 1;
    a->sec[a->nsec++] = s;
    if(as_index_add(a, &a->isec, H_SEC, a->nsec - 1)) return -1;
    return a->nsec - 1;
}

/* --- writing into the section at hand ----------------------------------------------------- */

/* n more bytes in s: its fixed bytes and its fills may not pass AS_SEC_MAX, and the sections with contents not
   pass it all together, so the directive that crosses a limit is the one that is named. (What alignments and
   long jumps add is known only to the layout, which checks again.) */
static int room(struct as *a, struct as_sec *s, unsigned long n) {
    if(n > AS_SEC_MAX - s->len || n > AS_SEC_MAX - s->len - s->fills) {
        as_err(a, "section `%s' would pass %lu MB", s->name, (AS_SEC_MAX >> 20) + 1);
        return -1;
    }
    if(s->type != SHT_NOBITS) {
        if(a->bytes + n > AS_SEC_MAX) {
            as_err(a, "the object would pass %lu MB", (AS_SEC_MAX >> 20) + 1);
            return -1;
        }
        a->bytes += n;
    }
    return 0;
}

int as_put(struct as *a, const void *bytes, unsigned long n) {
    struct as_sec *s = a->sec[a->cur];
    const unsigned char *b = bytes;
    unsigned long i;

    if(room(a, s, n)) return -1;
    if(s->type == SHT_NOBITS) {
        for(i = 0; i < n; i++)
            if(b[i]) {
                as_err(a, "section `%s' has no contents in the object: only zeros can go there", s->name);
                return -1;
            }
    }
    else if(tc_buf_put(&s->data, bytes, n)) { as_nomem(a); return -1; }
    s->len += n;
    return 0;
}

struct as_ins *as_add_ins(struct as *a, struct as_sec *s, int kind) {
    struct as_ins *q = as_grow(a, s->ins, &s->cins, s->nins + 1, sizeof(*s->ins));

    if(!q) return NULL;
    s->ins = q;
    q = &s->ins[s->nins++];
    memset(q, 0, sizeof(*q));
    q->kind = (unsigned char)kind;
    q->at = s->len;
    q->file = a->file;
    q->line = a->line;
    return q;
}

/* n bytes of one value: written out while they are few, an insertion the object's writer fills when many */
int as_put_fill(struct as *a, unsigned long n, int byte) {
    struct as_sec *s = a->sec[a->cur];
    unsigned char small[64];
    struct as_ins *ins;

    if(n <= sizeof(small)) {
        memset(small, byte, sizeof(small));
        return as_put(a, small, n);
    }
    if(room(a, s, n)) return -1;
    if(s->type == SHT_NOBITS) {
        if(byte) {
            as_err(a, "section `%s' has no contents in the object: only zeros can go there", s->name);
            return -1;
        }
        s->len += n;
        return 0;
    }
    ins = as_add_ins(a, s, INS_FILL);
    if(!ins) return -1;
    ins->size = n;
    ins->fill = byte & 0xff;
    s->fills += n;
    return 0;
}

int as_add_fix(struct as *a, unsigned long at, int size, int pcrel, int end, int data, const struct as_expr *e) {
    struct as_sec *s = a->sec[a->cur];
    struct as_fix *q = as_grow(a, s->fix, &s->cfix, s->nfix + 1, sizeof(*s->fix));

    if(!q) return -1;
    s->fix = q;
    q = &s->fix[s->nfix++];
    memset(q, 0, sizeof(*q));
    q->at = at;
    q->nins = s->nins;
    q->size = (unsigned char)size;
    q->pcrel = (unsigned char)pcrel;
    q->end = (unsigned char)end;
    q->data = (unsigned char)data;
    q->e = *e;
    q->file = a->file;
    q->line = a->line;
    return 0;
}

/* A field of size bytes that holds e: its bytes now when e is a number, zeros and a fixup when not. */
int as_put_expr(struct as *a, const struct as_expr *e, int size, int data) {
    struct as_sec *s = a->sec[a->cur];
    unsigned char b[8];
    char num[24];

    if(e->add || e->sub) {
        if(s->type == SHT_NOBITS) {
            as_err(a, "section `%s' has no contents in the object: only zeros can go there", s->name);
            return -1;
        }
        if(as_add_fix(a, s->len, size, 0, 0, data, e)) return -1;
        memset(b, 0, sizeof(b));
        return as_put(a, b, (unsigned long)size);
    }
    if(!as_fits(e->val, size)) {
        as_fmt(num, e->val);
        if(!data) {
            as_err(a, "%s does not fit %d byte%s", num, size, size == 1 ? "" : "s");
            return -1;
        }
        as_warn(a, "%s does not fit %d byte%s: its high bits are dropped", num, size, size == 1 ? "" : "s");
    }
    as_le(b, e->val, size);
    return as_put(a, b, (unsigned long)size);
}

/* The next byte of section secno at a multiple of align, a power of two. fill: the padding's byte, or -1 for
   the section's own (no-ops in code, zeros elsewhere). max: no padding at all when it would take more (0: any). */
int as_align(struct as *a, int secno, unsigned long align, int fill, unsigned long max) {
    struct as_sec *s = a->sec[secno];
    struct as_ins *ins;

    if(align <= 1) return 0;
    if(s->type == SHT_NOBITS && fill > 0) {
        as_err(a, "section `%s' has no contents in the object: only zeros can go there", s->name);
        return -1;
    }
    ins = as_add_ins(a, s, INS_ALIGN);
    if(!ins) return -1;
    ins->align = align;
    ins->fill = fill;
    ins->max = max;
    if(align > s->align) s->align = align;
    return 0;
}
