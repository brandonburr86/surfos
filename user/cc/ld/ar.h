/*
SurfOS C toolchain: archives
----------------------
File: ar.h      Date: 11/22/26
----------------------
An archive is "!<arch>\n" and then members, each a header of 60 characters and its bytes, padded
to an even length. This is the format of System V's ar as GNU's ar writes it, which is what
libsurf.a is: a member's name ends in "/", a name longer than 15 characters is kept in the member
"//" and written as "/" and its place there, and the member "/" is the index: for every symbol
an object of the archive defines, the place of that object's header. BSD's long names ("#1/20",
the name in front of the bytes) are read too, and BSD's index (__.SYMDEF) is passed over.

archive.c reads one (ar_open(), ar_next()), writes one with its index (ar_write()) and does what
the program ar does to one (ar_update(), ar_list(), ar_print()), all in memory: armain.c is the
only file that opens anything. ld reads archives with the same reader, and never trusts the
index it finds: it makes its own from the members, as ar_write() does, so an archive without an
index, or with a stale one, links the same.

An archive is a file from anywhere. Every header's numbers are read digit by digit, every size
is held against the bytes that are left, and a name is never followed out of the name table.
A member that is itself an archive is just bytes: nothing here descends into it, so there is no
loop to follow. A "thin" archive, whose members are other files' names, is refused.
*/

#ifndef _LD_AR_H
#define _LD_AR_H

#include "ldelf.h"

#define AR_MAGIC     "!<arch>\n"
#define AR_MAGIC_LEN 8
#define AR_HDR       60
#define AR_NAME_MAX  255                        /* a member's name; a longer one is refused, written or read */
#define AR_MEMBERS_MAX 65536                    /* members of one archive ar will rewrite */

enum { AR_FILE, AR_INDEX, AR_NAMES };           /* what a member is: a file; "/" or BSD's index; "//" */

struct ar_reader {
    const char *file;                           /* for messages */
    const unsigned char *data;
    size_t len, pos;
    const unsigned char *names;                 /* the "//" member, once it was passed */
    size_t names_len;
};

struct ar_member {
    int kind;
    const char *name;                           /* name_len characters, with no 0 after them */
    size_t name_len;
    const unsigned char *data;
    size_t size;
    u32 date, uid, gid, mode;
    size_t hdr;                                 /* where its header is in the archive */
};

int ar_is_archive(const void *data, size_t len);

/* 0, or 1 when data is no archive (said through d as an error of file's; d may be NULL) */
int ar_open(struct ar_reader *r, const char *file, const void *data, size_t len, struct tc_diag *d);
/* the next member: 1, 0 at the end, -1 when the archive is damaged there (said) */
int ar_next(struct ar_reader *r, struct ar_member *m, struct tc_diag *d);

/* 1 when m's name is name (0-ended) */
int ar_name_is(const struct ar_member *m, const char *name);
/* 1 when a file of that name may be made here by ar x: not empty, not "." or "..", no "/" or "\" in it,
   no control character (C1 too) and no byte that is not UTF-8: a name that is printed as it is (ldelf.h). FAT
   refuses more, and says so itself. */
int ar_name_safe(const char *name, size_t len);
/* the part of a path after its last "/": the name a file has as a member */
const char *ar_base_name(const char *path);

/* 1 when the symbol belongs in an archive's index: one an object defines for others (global or weak, a common
   symbol too, as GNU's ar has it) */
int ar_sym_indexed(const struct elf_sym *s);

struct ar_item {                                /* a member to write */
    const char *name;
    size_t name_len;
    const unsigned char *data;
    size_t size;
    u32 date, uid, gid, mode;
};

/* The archive of these members, with "/" when any object among them defines a symbol and "//" when a name
   needs it. 0; 1 when a name cannot be written (said); 2 when memory ran out (out->failed). A member that is an
   ELF file and is not in the index (an object for another machine, a damaged one, a program) is said as a
   warning with the reason, since a linker will not find what it defines; a member that is no ELF file at all
   has nothing to index, and nothing is said. */
int ar_write(const struct ar_item *items, size_t n, struct tc_buf *out, struct tc_diag *d);

struct ar_file {                                /* a file for ar r: name is the member's name */
    const char *name;
    const void *data;
    size_t len;
};

enum { AR_OP_REPLACE, AR_OP_DELETE, AR_OP_INDEX };

/* What ar r, ar d and ar s do, old (old_len bytes, or NULL for an archive that is not there yet) to out:
     AR_OP_REPLACE  each file takes the place of the first member of its name, or goes to the end
     AR_OP_DELETE   the first member of each name goes (names: files[i].name)
     AR_OP_INDEX    nothing but the index made again
   With verbose, said gets "a - name", "r - name", "d - name" lines. 0; 1 for a damaged archive or a name that
   is not there (said: out is not to be written); 2 when memory ran out. Members written before keep their
   dates and modes; a new one has date 0, owner 0/0 and mode 644, so the same files make the same bytes. */
int ar_update(int op, const char *file, const void *old, size_t old_len, const struct ar_file *files, int nfiles,
              int verbose, struct tc_buf *out, struct tc_buf *said, struct tc_diag *d);

/* Which members a command's names pick: the first member of each name; with no names, every member.
   ar_pick_init() is 0, or 2 when memory ran out. ar_pick_done() frees, and is 1 when a name picked nothing
   (said as an error of file's). */
struct ar_pick {
    const char *const *names;
    int n;
    unsigned char *hit;
};

int ar_pick_init(struct ar_pick *p, const char *const *names, int n);
int ar_pick_take(struct ar_pick *p, const struct ar_member *m);
int ar_pick_done(struct ar_pick *p, const char *file, struct tc_diag *d);

/* ar t: the members' names, or with verbose a line as ls -l's. names (n of them; none: every member) picks
   members; one that is not there is an error. 0, 1 or 2 as above. */
int ar_list(const char *file, const void *data, size_t len, const char *const *names, int n, int verbose,
            struct tc_buf *out, struct tc_diag *d);
/* ar p: the members' bytes, with verbose "\n<name>\n\n" before each */
int ar_print(const char *file, const void *data, size_t len, const char *const *names, int n, int verbose,
             struct tc_buf *out, struct tc_diag *d);

#endif
