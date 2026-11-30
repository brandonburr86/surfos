/*
SurfOS C toolchain: the linker: inputs, symbols, and what the entry reaches
----------------------
File: link.c    Date: 11/22/26
----------------------
ld_run() takes the inputs in the order they were given. An object is loaded: its sections get
their places in the output sections (ldint.h has the layout), its symbols meet the ones already
known. An archive is searched where it stands: a member is loaded when it defines a symbol that
is still undefined and that something asked for in earnest (a weak reference loads nothing), and
the search goes round until it loads no more. When every input has been read, the archives are
searched again for as long as any of them still gives a member, so the order of libraries on
the command line does not matter (GNU's ld reads each once: what it links, this links the same,
and what it gives up on for the order alone, this links too).

A member is found through an index made here from the members themselves (the symbols each
object defines, in the archive's order). The index in the archive is not read at all: it may be
missing, or older than the members, or a lie. The index is walked in order and the walk made
again while a walk loaded a member, which is GNU's order; only the entries whose symbol is
asked for are visited (ldint.h), so a library costs its size and not its size times its members.

Symbols follow the ELF specification's rules: one strong definition, and a second is an error
that names both; a weak definition gives way to a strong one and to a common symbol; common
symbols of one name become one, as large and as aligned as the largest; a definition takes a
common symbol's place.

Then the entry's section is kept, and every section a kept section's relocations lead to
(--gc-sections), or every section is (without). The same walk checks each relocation it passes:
its place inside its section, its symbol's number, its type (R_386_32 and R_386_PC32, and
R_386_PLT32 taken as the latter; any other is refused by name), and that its symbol is defined
somewhere that is part of the program. Relocations of sections that are dropped are never
looked at, as GNU's ld does not look at them. The walk keeps a queue, not the C stack: an
object decides how deep references go.

Written from the ELF specification and the System V ABI's i386 supplement, with GNU's ld as a
black box for the order of things (its map, its output). No linker's source was read. The hash
of a name is Fowler, Noll and Vo's FNV-1a.
*/

#include <stdio.h>
#include <string.h>
#include "ldint.h"

/* --- the pool, and messages --------------------------------------------------------------- */

struct ld_chunk {
    struct ld_chunk *next;
    size_t size;
};

#define CHUNK ((size_t)65536)

void *ld_alloc(struct ld *l, size_t n) {
    struct ld_chunk *c;
    void *p;

    if(l->failed) return NULL;
    if(n > (size_t)-1 - 64) { l->failed = 1; return NULL; }
    n = (n + 7) & ~(size_t)7;
    if(n > l->left) {
        size_t want = n > CHUNK ? n : CHUNK;

        c = tc_malloc(sizeof(*c) + want);
        if(!c) { l->failed = 1; return NULL; }
        c->next = l->chunks;
        c->size = want;
        l->chunks = c;
        if(n > CHUNK) {                                 /* a large piece has a chunk to itself */
            memset(c + 1, 0, n);
            return c + 1;
        }
        l->room = (char *)(c + 1);
        l->left = want;
    }
    p = l->room;
    l->room += n;
    l->left -= n;
    memset(p, 0, n);
    return p;
}

void *ld_array(struct ld *l, size_t count, size_t size) {
    if(size && count > ((size_t)-1 - 64) / size) { l->failed = 1; return NULL; }
    return ld_alloc(l, count * size);
}

char *ld_sprintf(struct ld *l, const char *fmt, ...) {
    char text[600], *p;
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    if(n < 0) n = 0;
    if((size_t)n >= sizeof(text)) n = (int)sizeof(text) - 1;
    p = ld_alloc(l, (size_t)n + 1);
    if(p) memcpy(p, text, (size_t)n);
    return p;
}

void ld_error(struct ld *l, const char *file, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    elf_vsay(l->d, TC_ERROR, file, fmt, ap);            /* the names in it without their control characters */
    va_end(ap);
}

static void free_pool(struct ld *l) {
    struct ld_chunk *c = l->chunks, *next;

    for(; c; c = next) {
        next = c->next;
        tc_free(c);
    }
    l->chunks = NULL;
}

/* --- the symbols the objects share -------------------------------------------------------- */

/* The table of symbols is a balanced search tree (Arne Andersson's, "Balanced search trees made simple", 1993),
   ordered by a name's hash and then by the name itself. A table of hash chains is a list as soon as a file's
   names are made to collide, and an object is a file from anywhere: 200,000 such names once took this linker
   37 seconds. In the tree a lookup costs at most twice the logarithm of the number of symbols whatever the names
   are, and names are compared only where whole hashes are equal. tests/host/test_ld.c counts the steps. */

static u32 hash_name(const char *s) {
    u32 h = 2166136261ul;

    while(*s) {
        h ^= (unsigned char)*s++;
        h = (h * 16777619ul) & U32_MAX;
    }
    return h;
}

/* how (h, name) stands to g: below 0 before it, 0 the same, above 0 after it */
static int order(u32 h, const char *name, const struct ld_sym *g) {
    ld_steps++;
    if(h != g->hash) return h < g->hash ? -1 : 1;
    return strcmp(name, g->name);
}

static struct ld_sym *find_sym(struct ld *l, const char *name, u32 h) {
    struct ld_sym *g = l->root;
    int c;

    while(g && (c = order(h, name, g)) != 0) g = c < 0 ? g->left : g->right;
    return g;
}

#define TREE_DEPTH 96                           /* twice the logarithm of more symbols than 4 GB of objects hold */

/* g takes its place in the order the symbols were first named, which is the order the program's table has */
static void list_sym(struct ld *l, struct ld_sym *g) {
    if(g->listed) return;
    g->listed = 1;
    if(l->last_sym) l->last_sym->later = g;
    else l->first_sym = g;
    l->last_sym = g;
    l->nsyms++;
}

/* The symbol of that name, made when it is new (*fresh says so); NULL when memory ran out. With list it takes
   its place in the order, if it has none yet: an input names it. Without, it is only wanted (the entry, before
   anything is read), and its place stays the one the inputs give it. */
static struct ld_sym *intern(struct ld *l, const char *name, int list, int *fresh) {
    u32 h = hash_name(name);
    struct ld_sym **path[TREE_DEPTH], **link = &l->root, *g, *t, *c;
    int depth = 0, cmp;

    *fresh = 0;
    while(*link) {
        cmp = order(h, name, *link);
        if(!cmp) {
            if(list) list_sym(l, *link);
            return *link;
        }
        if(depth == TREE_DEPTH) { l->failed = 1; return NULL; }        /* cannot be: the tree is balanced */
        path[depth++] = link;
        link = cmp < 0 ? &(*link)->left : &(*link)->right;
    }
    g = ld_alloc(l, sizeof(*g));
    if(!g) return NULL;
    g->name = name;
    g->hash = h;
    g->state = SY_UNDEF;
    g->level = 1;
    *link = g;
    while(depth) {                                      /* back up the way down: skew, then split, at each node */
        link = path[--depth];
        t = *link;
        c = t->left;
        if(c && c->level == t->level) {                 /* a left child on its parent's level: turn right */
            t->left = c->right;
            c->right = t;
            t = c;
        }
        c = t->right;
        if(c && c->right && c->right->level == t->level) {      /* two right links on one level: turn left, and up */
            t->right = c->left;
            c->left = t;
            c->level++;
            t = c;
        }
        *link = t;
    }
    if(list) list_sym(l, g);
    *fresh = 1;
    return g;
}

/* --- the entries of the archives' indexes that wait for a visit (ldint.h) ------------------ */

static void heap_push(u32 *h, u32 *n, u32 v) {
    u32 i = (*n)++;

    while(i && h[(i - 1) / 2] > v) {
        h[i] = h[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    h[i] = v;
}

static u32 heap_pop(u32 *h, u32 *n) {                   /* the smallest; *n is not 0 */
    u32 top = h[0], v = h[--*n], i = 0, c;

    for(;;) {
        c = 2 * i + 1;
        if(c >= *n) break;
        if(c + 1 < *n && h[c + 1] < h[c]) c++;
        if(h[c] >= v) break;
        h[i] = h[c];
        i = c;
    }
    h[i] = v;
    return top;
}

static void queue_entry(struct ld_arch *a, u32 k) {
    if(a->idx[k].queued) return;
    a->idx[k].queued = 1;                               /* once each: the heaps never hold more than nidx */
    if(k >= a->pos) heap_push(a->now, &a->nnow, k);
    else heap_push(a->later, &a->nlater, k);
}

/* how (h, name) stands to the index's entry e: as order() */
static int index_order(u32 h, const char *name, const struct ld_index *e) {
    ld_steps++;
    if(h != e->hash) return h < e->hash ? -1 : 1;
    return strcmp(name, e->name);
}

/* 1 when the entry's member is to be loaded for g as g is now. g is undefined and asked for in earnest: always.
   Or g is only a common symbol so far, the member defines it as data (ldint.h: struct ld_index), and the library
   is being read at its place on the command line, where the common symbol came before it or from one of its own
   members: that is when GNU's ld, which reads each library once, takes a member for a common symbol (measured:
   "start.o libdef.a tent.o" leaves tent.o's common symbol alone, "start.o tent.o libdef.a" takes def.o). The
   libraries searched again at the end are searched for undefined symbols only. */
static int entry_wanted(const struct ld *l, const struct ld_sym *g, const struct ld_index *e) {
    if(g->state == SY_UNDEF) return !g->weak;
    return g->state == SY_COMMON && e->defines && !e->dead && !l->again;
}

/* The library that is being read has a reason to be walked again, as GNU's ld walks it again (ldint.h) */
static void walk_again(struct ld *l) {
    if(l->reading) l->reading->more = 1;
}

/* g had a weak definition and has just become a common symbol, while library a is read. Every entry of g's
   name that a walk of a passed while the weak definition stood is dead for it: GNU's ld was measured never to
   look at such an entry again, so the member is not taken for the common symbol however the library is walked
   afterwards ("wd.o [def.o, xc.o + a new undefined symbol, udef.o]" leaves c common, where the same with a weak
   reference in place of the weak definition takes def.o). A walk passes every entry in order, whether this
   linker visits it or not, so "passed" is reckoned from the walks' numbers and places: the weak definition came
   at (weak_walk, weak_pos), or before a was read at all, and now is (a->walk, a->pos). */
static void passed_weak(struct ld_arch *a, const struct ld_sym *g) {
    u32 w0 = g->weak_in == a ? g->weak_walk : 1, p0 = g->weak_in == a ? g->weak_pos : 0, w1 = a->walk, p1 = a->pos;
    u32 lo = 0, hi = a->nidx, mid, k;

    while(lo < hi) {
        mid = lo + (hi - lo) / 2;
        if(index_order(g->hash, g->name, &a->idx[a->by_name[mid]]) > 0) lo = mid + 1;
        else hi = mid;
    }
    for(; lo < a->nidx && !index_order(g->hash, g->name, &a->idx[a->by_name[lo]]); lo++) {
        k = a->by_name[lo];
        if(w1 - w0 >= 2 || (k >= p0 && (w0 < w1 || k < p1)) || (k < p1 && w0 < w1)) a->idx[k].dead = 1;
    }
}

/* g has just become something a library may have to answer (entry_wanted()): the entries of its name that
   would be loaded for it wait for a visit, in every archive when it is undefined, and when it is a common symbol
   only in the archive that is being read now, if one is (a library read earlier is not gone back to for it, and
   one read later finds it when it is read). The entries of a name lie together in by_name, which is sorted: the
   first is found by halving, so a library whose names collide costs no more than another. */
static void wanted(struct ld *l, const struct ld_sym *g) {
    struct ld_arch *a;
    u32 lo, hi, mid;

    for(a = l->archs; a; a = a->next) {
        if(g->state == SY_COMMON && a != l->reading) continue;
        lo = 0;
        hi = a->nidx;
        while(lo < hi) {
            mid = lo + (hi - lo) / 2;
            if(index_order(g->hash, g->name, &a->idx[a->by_name[mid]]) > 0) lo = mid + 1;
            else hi = mid;
        }
        for(; lo < a->nidx && !index_order(g->hash, g->name, &a->idx[a->by_name[lo]]); lo++)
            if(entry_wanted(l, g, &a->idx[a->by_name[lo]])) queue_entry(a, a->by_name[lo]);
    }
}

/* the index's entries by hash, name and place: a merge sort, whose cost no order of names makes worse */
static int sort_index(struct ld *l, struct ld_arch *a) {
    u32 *from, *to, *swap, n = a->nidx, width, lo, mid, hi, i, j, k;

    a->by_name = ld_array(l, n ? n : 1, sizeof(*a->by_name));
    to = ld_array(l, n ? n : 1, sizeof(*to));
    if(!a->by_name || !to) return 2;
    from = a->by_name;
    for(i = 0; i < n; i++) from[i] = i;
    for(width = 1; width < n; width *= 2) {
        for(lo = 0; lo < n; lo = hi) {
            mid = n - lo > width ? lo + width : n;
            hi = n - mid > width ? mid + width : n;
            for(i = lo, j = mid, k = lo; k < hi; k++) {
                if(j >= hi || (i < mid && index_order(a->idx[from[i]].hash, a->idx[from[i]].name, &a->idx[from[j]]) <= 0))
                    to[k] = from[i++];                  /* the left one first when they are the same: by place */
                else to[k] = from[j++];
            }
        }
        swap = from;
        from = to;
        to = swap;
    }
    a->by_name = from;
    return 0;
}

/* --- where a section goes ----------------------------------------------------------------- */

/* name is base, or base and a dot and more: user.ld's "*(.text .text.*)" */
static int named(const char *name, const char *base) {
    size_t n = strlen(base);

    return !strncmp(name, base, n) && (name[n] == 0 || name[n] == '.');
}

static int thrown_away(const char *name) {
    return !strncmp(name, ".note.", 6) || !strcmp(name, ".comment") || !strcmp(name, ".eh_frame");
}

#define ORPHANS_MAX 1024

/* the output section for a section that user.ld does not name: one of its own name, made when it is new.
   -1 when there are too many (said) or memory ran out. */
static int orphan_section(struct ld *l, const char *file, const struct elf_sec *s) {
    struct ld_osec *o;
    int i;

    for(i = OS_SCRIPT; i < l->nosec; i++) if(!strcmp(l->osec[i].name, s->name)) return i;
    if(l->nosec - OS_SCRIPT >= ORPHANS_MAX) {
        ld_error(l, file, "more than %d sections with names of their own (%s is one more)", ORPHANS_MAX, s->name);
        return -1;
    }
    if(l->nosec == l->cap_osec) {
        int cap = l->cap_osec * 2;
        struct ld_osec *grown = ld_array(l, (size_t)cap, sizeof(*grown));

        if(!grown) return -1;
        memcpy(grown, l->osec, (size_t)l->nosec * sizeof(*grown));
        l->osec = grown;
        l->cap_osec = cap;
    }
    o = &l->osec[l->nosec];
    o->name = s->name;
    /* as GNU's ld places them: zeroes after .bss whatever their rights, anything writable with the data (code
       that may be written too), then code, then read-only data */
    o->kind = s->type == SHT_NOBITS ? CL_BSS : (s->flags & SHF_WRITE) ? CL_DATA :
              (s->flags & SHF_EXECINSTR) ? CL_CODE : CL_RODATA;
    return l->nosec++;
}

static void append(struct ld_osec *o, struct ld_isec *s, int second) {
    if(second) {
        if(o->tail2) o->tail2->next = s;
        else o->head2 = s;
        o->tail2 = s;
    }
    else {
        if(o->tail) o->tail->next = s;
        else o->head = s;
        o->tail = s;
    }
}

/* --- loading an object -------------------------------------------------------------------- */

/* 0 when section i of o has its place (or none: it is not part of the program); 1 when it is refused (said);
   2 when memory ran out */
static int place_section(struct ld *l, struct ld_obj *o, unsigned i) {
    struct ld_isec *is = &o->sec[i];
    struct elf_sec s, t;
    int out, second = 0;

    elf_sec(&o->v, i, &s);
    is->obj = o;
    is->ndx = i;
    is->out = -1;
    if(s.type == SHT_GROUP) {
        ld_error(l, o->name, "section %s is a section group (COMDAT), which this linker does not do", s.name);
        return 1;
    }
    if(s.type == SHT_REL || s.type == SHT_RELA) {
        if(s.info == 0 || s.info >= o->v.shnum) {
            ld_error(l, o->name, "the relocations in %s are for section %lu, and there is none", s.name, s.info);
            return 1;
        }
        elf_sec(&o->v, (unsigned)s.info, &t);
        if(t.type == SHT_REL || t.type == SHT_RELA) {
            ld_error(l, o->name, "the relocations in %s are for relocations (%s)", s.name, t.name);
            return 1;
        }
        if(s.type == SHT_RELA) {
            if((t.flags & SHF_ALLOC) && !thrown_away(t.name)) {
                ld_error(l, o->name, "%s holds relocations with addends (SHT_RELA), which i386 objects do not have",
                         s.name);
                return 1;
            }
            return 0;
        }
        if(!o->v.symtab || s.link != o->v.symtab || s.entsize != REL_SIZE || s.size % REL_SIZE) {
            ld_error(l, o->name, "the relocations in %s are damaged (their symbol table, or their size)", s.name);
            return 1;
        }
        is->rel = o->sec[s.info].rel;                   /* onto its section's list */
        o->sec[s.info].rel = i;
        return 0;
    }
    if(s.type == SHT_NULL || s.type == SHT_SYMTAB || s.type == SHT_STRTAB || s.type == SHT_DYNSYM) return 0;
    if(!(s.flags & SHF_ALLOC) || thrown_away(s.name)) return 0;
    if(s.flags & SHF_TLS) {
        ld_error(l, o->name, "section %s is thread-local storage, which SurfOS programs do not have", s.name);
        return 1;
    }
    if(s.align > LD_ALIGN_MAX) {
        ld_error(l, o->name, "section %s is aligned to %lu bytes; the most is %lu", s.name, s.align, LD_ALIGN_MAX);
        return 1;
    }
    if(!strcmp(s.name, ".text.startup")) out = OS_TEXT;
    else if(named(s.name, ".text")) { out = OS_TEXT; second = 1; }
    else if(named(s.name, ".rodata")) out = OS_RODATA;
    else if(named(s.name, ".data")) out = OS_DATA;
    else if(named(s.name, ".bss")) out = OS_BSS;
    else {
        out = orphan_section(l, o->name, &s);
        if(out < 0) return l->failed ? 2 : 1;
    }
    is->out = out;
    is->first = (unsigned char)!second;
    append(&l->osec[out], is, second);
    l->nloadable++;
    return 0;
}

static const char *section_name(const struct ld_obj *o, unsigned i) {
    struct elf_sec s;

    elf_sec(&o->v, i, &s);
    return s.name;
}

/* where a definition is, for a message: "hello.o (.text.main)" */
static const char *place_of(struct ld *l, const struct ld_sym *g) {
    const char *p;

    if(!g->obj) return "the linker itself";
    if(g->state != SY_DEF) return g->obj->name;
    p = ld_sprintf(l, "%s (%s)", g->obj->name, section_name(g->obj, g->sec));
    return p ? p : g->obj->name;
}

/* symbol i of o, which is not local, meets the symbol of its name: 0, 1 (said) or 2 */
static int meet_symbol(struct ld *l, struct ld_obj *o, u32 i) {
    struct elf_sym s;
    struct ld_sym *g;
    int fresh, weak, take;

    elf_sym(&o->v, i, &s);
    if(!s.name[0]) {
        ld_error(l, o->name, "symbol %lu is global and has no name", i);
        return 1;
    }
    if(s.type == STT_TLS || s.type == STT_GNU_IFUNC) {
        ld_error(l, o->name, "symbol '%s' is %s, which SurfOS programs do not have", s.name,
                 s.type == STT_TLS ? "thread-local" : "an indirect function");
        return 1;
    }
    g = intern(l, s.name, 1, &fresh);
    if(!g) return 2;
    o->sym[i] = g;
    weak = s.bind == STB_WEAK;

    if(s.shndx == SHN_UNDEF) {
        if(fresh) {
            g->weak = (unsigned char)weak;
            g->obj = o;
            if(!weak) {
                wanted(l, g);
                walk_again(l);                          /* a new undefined symbol */
            }
        }
        else if(g->state == SY_UNDEF && g->weak && !weak) {
            g->weak = 0;                                /* asked for in earnest now: this object is who asks */
            g->obj = o;
            wanted(l, g);
            walk_again(l);
        }
        return 0;
    }
    if(s.shndx == SHN_COMMON) {
        u32 align = s.value ? s.value : 1;

        if((align & (align - 1)) || align > LD_ALIGN_MAX) {
            ld_error(l, o->name, "common symbol '%s' has an alignment of %lu", s.name, align);
            return 1;
        }
        if(g->state == SY_UNDEF || ((g->state == SY_DEF || g->state == SY_ABS) && g->weak)) {
            if(fresh) walk_again(l);                    /* a new common symbol; one whose name was known is none */
            else if(g->state != SY_UNDEF && l->reading) passed_weak(l->reading, g);
            g->state = SY_COMMON;
            g->weak = 0;
            g->type = STT_OBJECT;
            g->obj = o;
            g->size = s.size;
            g->align = align;
            wanted(l, g);                               /* the library being read may define it as data */
        }
        else if(g->state == SY_COMMON) {
            if(s.size > g->size) {
                g->size = s.size;
                g->obj = o;
            }
            if(align > g->align) g->align = align;
        }
        else {                                          /* a definition that stays: see below for what it takes */
            if(g->type == STT_NOTYPE) g->type = STT_OBJECT;
            if(!g->size) g->size = s.size;
        }
        return 0;
    }
    /* a definition, in a section or absolute */
    if(g->state == SY_UNDEF) take = 1;
    else if(g->state == SY_COMMON) take = !weak;        /* a definition takes a common symbol's place; a weak one not */
    else if(g->weak) take = !weak;                      /* weak, then strong: the strong one. Two weak: the first */
    else if(weak) take = 0;
    else {
        ld_error(l, o->name, "multiple definition of '%s': first in %s, and again here (%s)", s.name, place_of(l, g),
                 s.shndx == SHN_ABS ? "an absolute value" : section_name(o, s.shndx));
        return 1;
    }
    if(take) {
        /* A definition that takes a common symbol's place keeps the common symbol's size when it has none of
           its own, and is an object when it has no type, in whichever order the two come: GNU's ld writes the
           symbol so (the fixture "pull"). */
        int common = g->state == SY_COMMON;

        g->state = s.shndx == SHN_ABS ? SY_ABS : SY_DEF;
        g->weak = (unsigned char)weak;
        if(weak) {                                      /* when, by the walk of the library being read (passed_weak()) */
            g->weak_in = l->reading;
            g->weak_walk = l->reading ? l->reading->walk : 0;
            g->weak_pos = l->reading ? l->reading->pos : 0;
        }
        if(!common || s.type != STT_NOTYPE) g->type = (unsigned char)s.type;
        g->obj = o;
        g->sec = s.shndx == SHN_ABS ? 0 : s.shndx;
        g->value = s.value;
        if(!common || s.size) g->size = s.size;
    }
    return 0;
}

/* 0, 1 when the object is refused (said) or 2 when memory ran out */
static int load_object(struct ld *l, const char *name, const unsigned char *data, size_t len) {
    struct ld_obj *o = ld_alloc(l, sizeof(*o));
    unsigned i;
    u32 k;
    int r, status = 0;

    if(!o) return 2;
    o->name = name;
    if(elf_open(&o->v, name, data, len, l->d)) return 1;
    if(o->v.type != ET_REL) {
        ld_error(l, name, "not an object: %s", o->v.type == ET_EXEC ? "a program, which cannot be linked again"
                                                                    : "a shared library, which SurfOS does not have");
        return 1;
    }
    o->sec = ld_array(l, o->v.shnum ? o->v.shnum : 1, sizeof(*o->sec));
    o->sym = ld_array(l, o->v.nsym ? o->v.nsym : 1, sizeof(*o->sym));
    if(!o->sec || !o->sym) return 2;
    for(i = 1; i < o->v.shnum; i++) {
        r = place_section(l, o, i);
        if(r == 2) return 2;
        if(r) status = 1;
        if(tc_too_many(l->d)) return 1;
    }
    for(k = 1; k < o->v.nsym; k++) {
        if(((unsigned)o->v.syms[k * SYM_SIZE + 12] >> 4) == STB_LOCAL) continue;
        r = meet_symbol(l, o, k);
        if(r == 2) return 2;
        if(r) status = 1;
        if(tc_too_many(l->d)) return 1;
    }
    o->seq = l->nobjs++;
    if(l->last_obj) l->last_obj->next = o;
    else l->objs = o;
    l->last_obj = o;
    return status;
}

/* --- archives ----------------------------------------------------------------------------- */

/* "libsurf.a(stdio.o)" in the pool */
static const char *member_name(struct ld *l, const char *arch, const char *name, size_t len) {
    size_t n = strlen(arch);
    char *p = ld_alloc(l, n + len + 3);

    if(!p) return NULL;
    memcpy(p, arch, n);
    p[n] = '(';
    memcpy(p + n + 1, name, len);
    p[n + 1 + len] = ')';
    return p;
}

/* The archive's objects and the symbols they define. A member that is no ELF file is passed over without a
   word, as a text file in a library is nothing to a linker. One that is an ELF file of another kind (for another
   machine, 64-bit, a program) is passed over with a warning that names it. One whose header says it is a 32-bit
   relocatable object for the i386 and that cannot be read as one is damaged, and that is an error: a symbol
   only it defined would otherwise be missing, or a zero, without the link failing. */
static int add_archive(struct ld *l, const char *name, const unsigned char *data, size_t len, struct ld_arch **made) {
    struct ar_reader r;
    struct ar_member m;
    struct elf_view v;
    struct elf_sym s;
    struct ld_arch *a;
    u32 nmem = 0, nidx = 0, i, k = 0, x = 0;
    int got, pass, damaged = 0;

    *made = NULL;
    a = ld_alloc(l, sizeof(*a));
    if(!a) return 2;
    a->name = name;
    a->walk = 1;
    for(pass = 0; pass < 2; pass++) {
        if(ar_open(&r, name, data, len, pass ? NULL : l->d)) return 1;
        while((got = ar_next(&r, &m, pass ? NULL : l->d)) > 0) {
            if(m.kind != AR_FILE || !elf_is_elf(m.data, m.size)) continue;
            if(elf_open(&v, "", m.data, m.size, NULL) || v.type != ET_REL) {
                if(!pass) {
                    const char *full = member_name(l, name, m.name, m.name_len);
                    char why[160];

                    if(!full) return 2;
                    if(elf_says_i386_object(m.data, m.size)) {
                        elf_open(&v, full, m.data, m.size, l->d);       /* says what is wrong with it */
                        damaged = 1;
                        if(tc_too_many(l->d)) return 1;
                        continue;
                    }
                    if(!elf_why_not(m.data, m.size, why, sizeof(why))) snprintf(why, sizeof(why), "not an object");
                    elf_say(l->d, TC_WARNING, full, "passed over: %s", why);
                }
                continue;
            }
            if(pass && k >= a->nmem) break;             /* the two passes count alike; were they not to, nothing is
                                                           written past what the first one counted */
            if(pass) {
                a->mem[k].name = m.name;
                a->mem[k].name_len = m.name_len;
                a->mem[k].data = m.data;
                a->mem[k].size = m.size;
            }
            for(i = 1; i < v.nsym; i++) {
                elf_sym(&v, i, &s);
                if(!ar_sym_indexed(&s)) continue;
                if(pass && x >= a->nidx) break;
                if(pass) {
                    a->idx[x].name = s.name;
                    a->idx[x].hash = hash_name(s.name);
                    a->idx[x].member = k;
                    a->idx[x].defines = (unsigned char)(s.bind == STB_GLOBAL && s.shndx != SHN_COMMON &&
                                                        s.type != STT_FUNC && s.type != STT_GNU_IFUNC);
                    x++;
                }
                else nidx++;
            }
            if(pass) k++;
            else nmem++;
        }
        if(got < 0 || damaged) return 1;
        if(!pass) {
            a->mem = ld_array(l, nmem ? nmem : 1, sizeof(*a->mem));
            a->idx = ld_array(l, nidx ? nidx : 1, sizeof(*a->idx));
            if(!a->mem || !a->idx) return 2;
            a->nmem = nmem;
            a->nidx = nidx;
        }
    }
    /* the entries by name, and those something asks for already onto the list of the first walk */
    a->now = ld_array(l, a->nidx ? a->nidx : 1, sizeof(*a->now));
    a->later = ld_array(l, a->nidx ? a->nidx : 1, sizeof(*a->later));
    if(!a->now || !a->later || sort_index(l, a)) return 2;
    for(i = 0; i < a->nidx; i++) {
        struct ld_sym *g = find_sym(l, a->idx[i].name, a->idx[i].hash);

        if(g && entry_wanted(l, g, &a->idx[i])) queue_entry(a, i);
    }
    if(l->last_arch) l->last_arch->next = a;
    else l->archs = a;
    l->last_arch = a;
    *made = a;
    return 0;
}

/* Members of a are loaded until none of its symbols is one still asked for (ldint.h has how). *took counts
   them. 0, 1 or 2. */
static int search_archive(struct ld *l, struct ld_arch *a, u32 *took) {
    int r, status = 0;

    for(;;) {
        struct ld_member *m;
        struct ld_sym *g;
        const char *full;
        u32 k, *h, n;

        if(!a->nnow) {                                  /* this walk is at its end: the next one, if it has any */
            if(!a->nlater) break;
            if(l->reading == a && !a->more) break;      /* GNU's ld would not walk again (ldint.h) */
            a->more = 0;
            a->walk++;
            h = a->now;
            a->now = a->later;
            a->later = h;
            n = a->nnow;
            a->nnow = a->nlater;
            a->nlater = n;
            a->pos = 0;
        }
        k = heap_pop(a->now, &a->nnow);
        a->pos = k + 1;
        m = &a->mem[a->idx[k].member];
        if(m->loaded) continue;
        g = find_sym(l, a->idx[k].name, a->idx[k].hash);
        if(!g || !entry_wanted(l, g, &a->idx[k])) continue;
        m->loaded = 1;
        full = member_name(l, a->name, m->name, m->name_len);
        if(!full) { status = 2; break; }
        r = load_object(l, full, m->data, m->size);
        if(r == 2) { status = 2; break; }
        if(r) status = 1;
        if(tc_too_many(l->d)) { status = 1; break; }
        (*took)++;
    }
    a->pos = 0;
    return status;
}

/* --- what a relocation's symbol is -------------------------------------------------------- */

/* "in function 'main'", or the section when no symbol is there: who holds the place off in section from */
static const char *holder(struct ld *l, struct ld_obj *o, struct ld_isec *from, u32 off) {
    struct elf_sym s, best;
    const char *p;
    u32 i;
    int have = 0;

    memset(&best, 0, sizeof(best));
    for(i = 1; i < o->v.nsym; i++) {
        elf_sym(&o->v, i, &s);
        if(s.shndx != from->ndx || s.type == STT_SECTION || s.type == STT_FILE || !s.name[0] || s.value > off) continue;
        if(!have || s.value > best.value || (s.value == best.value && s.type == STT_FUNC)) {
            best = s;
            have = 1;
        }
    }
    if(have) p = ld_sprintf(l, best.type == STT_FUNC ? "in function '%s'" : "at '%s'", best.name);
    else p = ld_sprintf(l, "in section %s", section_name(o, from->ndx));
    return p ? p : "";
}

int ld_resolve(struct ld *l, struct ld_obj *o, struct ld_isec *from, u32 off, u32 symndx, struct ld_target *t, int say) {
    struct ld_sym *g = o->sym[symndx];
    struct ld_isec *ts;
    struct elf_sym s;

    t->kind = T_ABS;
    t->sec = NULL;
    t->sym = g;
    t->value = 0;
    if(!g) {                                            /* a local symbol, a section's own among them */
        elf_sym(&o->v, symndx, &s);
        if(s.shndx == SHN_ABS) {
            t->value = s.value;
            return 0;
        }
        if(s.shndx == SHN_UNDEF || s.shndx == SHN_COMMON) {
            if(!symndx) return 0;                       /* the null symbol: the value 0 */
            if(say) ld_error(l, o->name, "%s: a relocation against local symbol %lu, which is not defined",
                             holder(l, o, from, off), symndx);
            return 1;
        }
        if(s.type == STT_TLS) {
            if(say) ld_error(l, o->name, "%s: '%s' is thread-local, which SurfOS programs do not have",
                             holder(l, o, from, off), s.name);
            return 1;
        }
        ts = &o->sec[s.shndx];
        if(ts->out < 0) {
            if(say) ld_error(l, o->name, "%s: a reference into %s, a section that is not part of the program",
                             holder(l, o, from, off), section_name(o, s.shndx));
            return 1;
        }
        t->kind = T_SEC;
        t->sec = ts;
        t->value = s.value;
        return 0;
    }
    g->used = 1;
    switch(g->state) {
    case SY_UNDEF:
        if(g->weak) return 0;                           /* a weak reference to nothing is 0 */
        if(say && g->said != o) {
            g->said = o;
            ld_error(l, o->name, "%s: undefined reference to '%s'", holder(l, o, from, off), g->name);
        }
        return 1;
    case SY_ABS:
        t->value = g->value;
        return 0;
    case SY_DEF:
        ts = &g->obj->sec[g->sec];
        if(ts->out < 0) {
            if(say && g->said != o) {
                g->said = o;
                ld_error(l, o->name, "%s: '%s' is defined in %s, in a section that is not part of the program",
                         holder(l, o, from, off), g->name, place_of(l, g));
            }
            return 1;
        }
        t->kind = T_SEC;
        t->sec = ts;
        t->value = g->value;
        return 0;
    default:                                            /* a common symbol, or one the layout defines */
        t->kind = T_SYM;
        return 0;
    }
}

/* --- what the entry reaches --------------------------------------------------------------- */

static void keep(struct ld *l, struct ld_isec *s) {
    if(s->keep) return;
    s->keep = 1;
    l->work[l->work_tail++] = s;                        /* each section once: the queue holds nloadable */
}

/* the relocations of a kept section: each checked, and what it leads to kept. Errors are said and counted
   by the diag; the walk goes on to say the others. */
static void follow(struct ld *l, struct ld_isec *is) {
    struct ld_obj *o = is->obj;
    struct elf_sec s, rs;
    struct ld_target t;
    unsigned r;
    u32 k, n;
    char buf[24];

    elf_sec(&o->v, is->ndx, &s);
    for(r = is->rel; r; r = o->sec[r].rel) {
        elf_sec(&o->v, r, &rs);
        n = rs.size / REL_SIZE;
        if(n && s.type == SHT_NOBITS) {
            ld_error(l, o->name, "%s has relocations (%s) and no bytes to apply them to", s.name, rs.name);
            return;
        }
        for(k = 0; k < n; k++) {
            const unsigned char *p = o->v.data + rs.offset + k * REL_SIZE;
            u32 off = tc_get32(p), info = tc_get32(p + 4), type = info & 0xff, symndx = info >> 8;

            if(tc_too_many(l->d)) return;
            if(type == R_386_NONE) continue;
            if(type != R_386_32 && type != R_386_PC32 && type != R_386_PLT32) {
                ld_error(l, o->name, "%s: relocation %lu is %s, which this linker does not do "
                         "(R_386_32 and R_386_PC32 only)", rs.name, k, elf_reloc_name(type, buf));
                continue;
            }
            if(!span_ok(off, 4, s.size)) {
                ld_error(l, o->name, "%s: relocation %lu does not fit: it is at 0x%lx, and %s has %lu bytes", rs.name,
                         k, off, s.name, s.size);
                continue;
            }
            if(symndx >= o->v.nsym) {
                ld_error(l, o->name, "%s: relocation %lu names symbol %lu, and there are %lu", rs.name, k, symndx,
                         o->v.nsym);
                continue;
            }
            if(ld_resolve(l, o, is, off, symndx, &t, 1)) continue;
            if(t.kind == T_SEC) keep(l, t.sec);
        }
    }
}

static const char *const script_names[] = {
    "etext", "_etext", "__etext", "edata", "_edata", "__edata", "end", "_end", "__end", "__bss_start"
};

static int reach(struct ld *l) {
    struct ld_obj *o;
    struct ld_sym *g;
    unsigned i;
    size_t k;

    /* the names GNU's own script gives a program that asks for them, when no object or library did */
    for(k = 0; k < sizeof(script_names) / sizeof(script_names[0]); k++) {
        g = find_sym(l, script_names[k], hash_name(script_names[k]));
        if(g && g->state == SY_UNDEF) {
            g->state = SY_SCRIPT;
            g->weak = 0;
            g->type = STT_NOTYPE;
            g->obj = NULL;
        }
    }
    g = find_sym(l, l->entry, hash_name(l->entry));
    if(!g || g->state == SY_UNDEF || g->state == SY_COMMON || g->state == SY_SCRIPT) {
        ld_error(l, NULL, "the entry symbol '%s' is not defined: a program starts with crt0.o", l->entry);
        return 1;
    }
    if(g->state == SY_DEF && g->obj->sec[g->sec].out < 0) {
        ld_error(l, NULL, "the entry symbol '%s' is in %s, a section that is not part of the program", l->entry,
                 place_of(l, g));
        return 1;
    }
    g->used = 1;
    l->entry_sym = g;
    l->work = ld_array(l, l->nloadable ? l->nloadable : 1, sizeof(*l->work));
    if(!l->work) return 2;
    if(l->o->gc_sections) {
        if(g->state == SY_DEF) keep(l, &g->obj->sec[g->sec]);
    }
    else {
        for(o = l->objs; o; o = o->next)
            for(i = 1; i < o->v.shnum; i++) if(o->sec[i].out >= 0) keep(l, &o->sec[i]);
    }
    while(l->work_head < l->work_tail) {
        follow(l, l->work[l->work_head++]);
        if(tc_too_many(l->d)) break;
    }
    return 0;
}

/* --- ld_run ------------------------------------------------------------------------------- */

int ld_run(const struct ld_opts *o, const struct ld_input *in, int n, struct tc_buf *out, struct tc_diag *d) {
    static const char *const names[OS_SCRIPT] = { ".text", ".rodata", ".data", ".bss" };
    struct ld l;
    struct ld_arch *a;
    size_t start = out->len;
    int errors = d->errors, i, r = 0;
    u32 took = 0;

    memset(&l, 0, sizeof(l));
    l.o = o;
    l.d = d;
    l.out = out;
    l.base = o->base ? (u32)o->base : TC_LD_BASE;
    l.entry = o->entry ? o->entry : "_start";
    if(o->base > LD_ADDR_TOP || (l.base & (LD_PAGE - 1))) {
        tc_say(d, TC_ERROR, NULL, 0, "the program's address 0x%lx is no page boundary below 0x%lx", o->base, LD_ADDR_TOP);
        return tc_status(d, out);
    }
    l.top = l.base >= TC_LD_BASE && l.base < LD_USER_TOP ? LD_USER_TOP : LD_ADDR_TOP;
    if(n <= 0) {
        tc_say(d, TC_ERROR, NULL, 0, "no input files");
        return tc_status(d, out);
    }
    l.cap_osec = 16;
    l.osec = ld_array(&l, (size_t)l.cap_osec, sizeof(*l.osec));
    if(l.osec) {
        for(i = 0; i < OS_SCRIPT; i++) {
            l.osec[i].name = names[i];
            l.osec[i].kind = i;                         /* OS_TEXT .. OS_BSS are CL_CODE .. CL_BSS */
        }
        l.nosec = OS_SCRIPT;
    }

    /* The entry is asked for before anything is read, as if an object referred to it: a library that has the
       start file gives it (crt0.o in a library is how some systems ship it, and GNU's ld takes it so). Asking
       gives it no place in the symbol table's order: that stays where the inputs first name it. */
    if(!l.failed) intern(&l, l.entry, 0, &i);

    for(i = 0; i < n && !l.failed && !tc_too_many(d); i++) {
        const unsigned char *data = (const unsigned char *)in[i].data;

        if(ar_is_archive(data, in[i].len) || (in[i].len >= 8 && !memcmp(data, "!<thin>\n", 8))) {
            r = add_archive(&l, in[i].name, data, in[i].len, &a);
            l.reading = a;
            if(a && r != 2) r = search_archive(&l, a, &took);
            l.reading = NULL;
        }
        else if(elf_is_elf(data, in[i].len)) r = load_object(&l, in[i].name, data, in[i].len);
        else {
            tc_say(d, TC_ERROR, in[i].name, 0, "neither an object nor an archive");
            r = 1;
        }
        if(r == 2) break;
    }
    /* the libraries again, for as long as any of them still gives a member for an undefined symbol */
    l.again = 1;
    do {
        took = 0;
        for(a = l.archs; a && !l.failed && !tc_too_many(d); a = a->next)
            if(search_archive(&l, a, &took) == 2) break;
    } while(took && !l.failed && !tc_too_many(d));

    if(!l.failed && d->errors == errors) reach(&l);
    if(!l.failed && d->errors == errors) ld_layout(&l);
    if(!l.failed && d->errors == errors) ld_write(&l);

    free_pool(&l);
    if(l.failed) tc_say(d, TC_FATAL, NULL, 0, "out of memory");
    else if(out->failed)
        tc_say(d, TC_FATAL, NULL, 0, "out of memory for the program, or it would be larger than %lu MB",
               (unsigned long)(TC_BUF_MAX >> 20));
    if(d->errors != errors) out->len = start;           /* never half a program */
    return tc_status(d, out);
}
