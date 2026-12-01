/*
SurfOS C toolchain: the linker's own structures
----------------------
File: ldint.h   Date: 11/22/26
----------------------
What link.c (the inputs, the symbols, what is reached) and output.c (the layout, the program's
bytes, the map) share. tc.h has ld_run(), the only way in.

A run's memory is one pool (ld_alloc()): pieces are handed out and never given back one by one,
and ld_run() frees the pool whole before it returns, whatever happened. Nothing here points into
anything else of the linker's but the pool and the caller's inputs, which outlive the run. When
the pool cannot grow, the run is marked failed and every later ld_alloc() is NULL: each caller
gives up at once, and ld_run() says "out of memory" a single time.

The layout is user/user.ld's, held in code since this linker reads no script:

    .text    from the base (0x40000000), a page boundary: .text.startup of every object first,
             then every .text and .text.* in the order the objects came and their sections lie
    .rodata  at the next page boundary: .rodata and .rodata.*
    .data    at the next page boundary: .data and .data.*
    .bss     at the next multiple of 4: the common symbols, then .bss and .bss.*
    thrown away: .note.*, .comment, .eh_frame; and every section a program does not load
             (debug information, which this linker does not carry over)

A section of any other name that a program loads goes into a section of its own name: code
after .text, read-only data after .rodata, data after .data, zeroes after .bss, each only as
aligned as it asks, from the end of the last section that has anything in it. An output section
that ends up empty is left out; one of the four above still moves the next of the four to the
boundary it would have started at. GNU's ld does all of this with that script (the last rule was
found by trying it), and the tests hold this file to GNU's addresses byte for byte.
*/

#ifndef _LDINT_H
#define _LDINT_H

#include "ldelf.h"
#include "ar.h"

#define LD_PAGE      4096ul
#define LD_ALIGN_MAX 0x100000ul                 /* a section or a common symbol aligned to more is refused */
#define LD_USER_TOP  TC_LD_TOP                  /* SurfOS: a program ends below the 4 MB kept for its stack (tc.h) */
#define LD_ADDR_TOP  0xfff00000ul               /* any base: no address is ever computed past this */

enum { OS_TEXT, OS_RODATA, OS_DATA, OS_BSS, OS_SCRIPT };        /* the output sections user.ld names */
enum { CL_CODE, CL_RODATA, CL_DATA, CL_BSS };                   /* what kind an output section is */

struct ld_obj;

struct ld_isec {                                /* a section of a loaded object */
    struct ld_obj *obj;
    struct ld_isec *next;                       /* the next input section of the same output section */
    int out;                                    /* its output section's number, or -1: not part of the program */
    unsigned ndx;                               /* its number in the object */
    unsigned rel;                               /* the first SHT_REL section that applies to it, whose own rel is
                                                   the next; 0 at the end */
    unsigned char keep;                         /* reached from the entry, or every section is kept */
    unsigned char first;                        /* .text.startup: ahead of the other code */
    u32 addr;                                   /* where it is in the program */
};

enum { SY_UNDEF, SY_DEF, SY_ABS, SY_COMMON, SY_SCRIPT };

struct ld_sym {                                 /* a symbol the objects share */
    const char *name;
    struct ld_sym *left, *right;                /* in the tree of all of them, by hash and then name (link.c) */
    struct ld_sym *later;                       /* the next in the order the inputs first named them */
    u32 hash;
    unsigned char level;                        /* the tree's balance: a leaf is 1 */
    int state;
    unsigned char weak;                         /* SY_UNDEF: every reference so far is weak; SY_DEF, SY_ABS: a weak
                                                   definition */
    unsigned char type;                         /* STT_ */
    unsigned char used;                         /* a kept section refers to it */
    unsigned char listed;                       /* an input has named it: it is in the order below */
    struct ld_obj *obj;                         /* who defines it, or who asked first; NULL for a script symbol */
    struct ld_obj *said;                        /* the object whose missing reference was said last */
    struct ld_arch *weak_in;                    /* a weak definition: the library that was being read when it came
                                                   (NULL: none), and where that library's walk was (link.c) */
    u32 weak_walk, weak_pos;
    unsigned sec;                               /* SY_DEF: its section in obj */
    u32 value, size, align;                     /* value in its section, or absolute; a common symbol's alignment */
    u32 addr;                                   /* where it is in the program */
};

struct ld_obj {
    struct elf_view v;
    const char *name;                           /* "hello.o", or "libsurf.a(stdio.o)" */
    u32 seq;                                    /* its place in the order the objects were loaded */
    struct ld_isec *sec;                        /* v.shnum of them */
    struct ld_sym **sym;                        /* v.nsym: what each symbol that is not local is */
    u32 *map_first, *map_next;                  /* for the map: each section's first shared symbol, each one's next */
    struct ld_obj *next;
};

struct ld_member {                              /* an object in an archive */
    const char *name;                           /* the member's own name, name_len characters */
    size_t name_len;
    const unsigned char *data;
    size_t size;
    int loaded;
};

struct ld_index {                               /* one symbol an archive's member defines */
    const char *name;
    u32 hash;
    u32 member;
    unsigned char defines;                      /* as data: globally, not as a common symbol and not as a
                                                   function. Measured with GNU's ld, which takes a member for a
                                                   common symbol on just these: of any section, absolute too,
                                                   with or without a type, but never STT_FUNC, never an indirect
                                                   function and never weak */
    unsigned char queued;                       /* it has been put on the archive's list of entries to visit */
    unsigned char dead;                         /* a walk passed it while its name had a weak definition: it gives
                                                   nothing for a common symbol any more (link.c, passed_weak()) */
};

/* An archive's members are taken as GNU's ld takes them: its symbols are walked in the archive's order, the
   member of each symbol that something still asks for is loaded, and the walk is made again for as long as a
   walk loaded anything. Walking the whole index for every walk would cost a walk for each member in the worst
   case, so the entries that can match are kept instead: when a symbol starts being asked for, the archive's
   entries of that name go onto a heap by their place (wanted(), link.c), and the walk visits only those, in
   order: the ones at or after the place it has come to in this walk (now), the others in the next (later). An
   entry is queued once: after its visit its symbol is defined, or its member was loaded for another symbol.
   The entries of a name are found in by_name, the entries' numbers sorted by hash, name and place.

   While a library is read at its place on the command line, a walk is followed by another only when GNU's ld
   would walk again, which it was measured to do when a member loaded in the walk brought a name that is new to
   the link and undefined or common, or asked in earnest for a name that was only weakly referred to (more).
   What waits on the later list when a walk ends without that stays there for the search for undefined symbols
   after the last input: it is then taken only if it is still undefined, never for a common symbol. */
struct ld_arch {
    const char *name;
    struct ld_member *mem;
    u32 nmem;
    struct ld_index *idx;
    u32 nidx;
    u32 *by_name;
    u32 *now, *later;                           /* two heaps of entries' numbers, each with room for nidx */
    u32 nnow, nlater;
    u32 pos;                                    /* where this walk has come to; 0 between searches */
    u32 walk;                                   /* the number of this walk: 1 is the first */
    int more;                                   /* this walk gave GNU's ld a reason to walk again */
    struct ld_arch *next;
};

struct ld_osec {                                /* a section of the program */
    const char *name;
    int kind;                                   /* CL_ */
    struct ld_isec *head, *tail;                /* its input sections in order */
    struct ld_isec *head2, *tail2;              /* .text: the sections that come after every .text.startup */
    u32 flags;                                  /* SHF_, of what was kept */
    int nobits;                                 /* nothing kept in it has bytes in a file */
    int gone;                                   /* the layout's trial found it empty: it is left out (output.c) */
    int in_file;                                /* its bytes are in the file: not zeroes at a program header's end */
    u32 align, addr, size, offset;
    unsigned shndx;                             /* its number in the program's headers; 0 when it is left out */
    unsigned near;                              /* then: the number of the section its symbols are said to be in */
};

struct ld_chunk;

struct ld {
    const struct ld_opts *o;
    struct tc_diag *d;
    struct tc_buf *out;
    int failed;                                 /* memory ran out */

    struct ld_chunk *chunks;                    /* the pool */
    char *room;
    size_t left;

    struct ld_obj *objs, *last_obj;
    u32 nobjs;
    struct ld_arch *archs, *last_arch;
    struct ld_arch *reading;                    /* the library being read at its place on the command line */
    int again;                                  /* every input has been read: the libraries are searched again */
    struct ld_sym *root;                        /* the tree of the symbols */
    u32 nsyms;
    struct ld_sym *first_sym, *last_sym;

    struct ld_osec *osec;                       /* OS_TEXT .. OS_BSS, then the others as they were first met */
    int nosec, cap_osec;
    int *order;                                 /* their numbers in the order of their addresses */
    u32 nloadable;                              /* input sections that are part of the program, kept or not */

    struct ld_isec **work;                      /* sections reached whose relocations wait to be read */
    u32 work_head, work_tail;

    u32 base, top;
    const char *entry;
    struct ld_sym *entry_sym;
    u32 end_text, end_data, start_bss, end_all; /* for etext, edata, __bss_start, end */
};

void *ld_alloc(struct ld *l, size_t n);                         /* zeroed; NULL when memory ran out */
void *ld_array(struct ld *l, size_t count, size_t size);        /* count * size, with the product checked */
char *ld_sprintf(struct ld *l, const char *fmt, ...) TC_PRINTF(2, 3);      /* in the pool; NULL likewise */
void ld_error(struct ld *l, const char *file, const char *fmt, ...) TC_PRINTF(3, 4);

/* what a relocation's symbol turns out to be */
enum { T_ABS, T_SEC, T_SYM };

struct ld_target {
    int kind;
    struct ld_isec *sec;                        /* T_SEC: value is a place in it */
    struct ld_sym *sym;                         /* T_SYM: its addr; also set for any shared symbol */
    u32 value;
};

/* The symbol symndx of o, as a relocation in from at off sees it. With say, what is wrong is said (once a symbol
   and object) and 1 returned; without, a target that cannot be had is the address 0. */
int ld_resolve(struct ld *l, struct ld_obj *o, struct ld_isec *from, u32 off, u32 symndx, struct ld_target *t, int say);

/* output.c: the addresses, then the program into l->out and the map into l->o->map. 0, or 1 when the program
   cannot be laid out (said). */
int ld_layout(struct ld *l);
int ld_write(struct ld *l);

#endif
