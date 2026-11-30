/*
SurfOS C toolchain: ELF32 for the i386, as ld, ar and nm read it
----------------------
File: ldelf.h   Date: 11/22/26
----------------------
The numbers of the format (the ELF specification, and the System V ABI's supplement for the
i386), and a reader that trusts nothing: an object or a program is a file from anywhere.

elf_open() looks at every section header and every symbol once, and says what is wrong with
the first that is. After it returned 0, elf_sec() and elf_sym() cannot fail and never read
outside the file: every offset and size was held against the file's length, every name ends
inside its string table, every section index names a section. A symbol's value is not held
against anything: the format puts no bound on it (an assembler writes "table - 4" as a symbol
before its section's start), and nothing here or in the linker reads through one. It is only
ever added to an address. Nothing is allocated, and no
field is read by laying a structure over the bytes: tc_get16() and tc_get32() take them apart,
so a 64-bit or a big-endian host reads the same values.

A value of the format is kept in an unsigned long, which has 32 bits on SurfOS and 64 on the
Mac. No sum of two of them is taken before it is known to fit 32 bits, so both hosts decide
alike: span_ok() is the test for "size bytes at off lie inside total".
*/

#ifndef _LDELF_H
#define _LDELF_H

#include "../tc.h"

typedef unsigned long u32;                      /* a value of the format: never above 0xffffffff */

#define U32_MAX 0xfffffffful

/* An object, a program or a whole archive handed to these tools is at most this long, so sizes
   and offsets inside one always fit 32 bits with room to spare. */
#define LD_INPUT_MAX ((size_t)256 << 20)

#define EH_SIZE  52                             /* the file header */
#define SH_SIZE  40                             /* a section header */
#define PH_SIZE  32                             /* a program header */
#define SYM_SIZE 16                             /* a symbol */
#define REL_SIZE 8                              /* a relocation without an addend */

enum { ET_REL = 1, ET_EXEC = 2, ET_DYN = 3 };
enum { EM_386 = 3 };

enum {
    SHT_NULL = 0, SHT_PROGBITS = 1, SHT_SYMTAB = 2, SHT_STRTAB = 3, SHT_RELA = 4, SHT_NOTE = 7,
    SHT_NOBITS = 8, SHT_REL = 9, SHT_DYNSYM = 11, SHT_GROUP = 17, SHT_SYMTAB_SHNDX = 18
};

#define SHF_WRITE     0x1ul
#define SHF_ALLOC     0x2ul
#define SHF_EXECINSTR 0x4ul
#define SHF_MERGE     0x10ul
#define SHF_STRINGS   0x20ul
#define SHF_GROUP     0x200ul
#define SHF_TLS       0x400ul

#define SHN_UNDEF     0u
#define SHN_LORESERVE 0xff00u
#define SHN_ABS       0xfff1u
#define SHN_COMMON    0xfff2u

enum { STB_LOCAL = 0, STB_GLOBAL = 1, STB_WEAK = 2 };
enum { STT_NOTYPE = 0, STT_OBJECT = 1, STT_FUNC = 2, STT_SECTION = 3, STT_FILE = 4, STT_COMMON = 5, STT_TLS = 6,
       STT_GNU_IFUNC = 10 };

enum { R_386_NONE = 0, R_386_32 = 1, R_386_PC32 = 2, R_386_PLT32 = 4 };

enum { PT_LOAD = 1 };
#define PF_X 1ul
#define PF_W 2ul
#define PF_R 4ul

struct elf_sec {
    const char *name;                           /* in the file's table of section names, where a 0 ends it */
    u32 type, flags, addr, offset, size, link, info, align, entsize;
    /* align is 1 where the file says 0. Unless the type is SHT_NOBITS or SHT_NULL, the size bytes at offset
       are inside the file. link is the number of a section. */
};

struct elf_sym {
    const char *name;                           /* in the symbol table's strings; "" when it has none */
    u32 value, size;
    unsigned shndx;                             /* SHN_UNDEF, SHN_ABS, SHN_COMMON or a section's number */
    unsigned bind, type;                        /* STB_ and STT_; bind is one of the three above */
};

struct elf_view {
    const char *name;                           /* for messages */
    const unsigned char *data;
    size_t len;
    unsigned type;                              /* ET_REL, ET_EXEC or ET_DYN */
    u32 entry;
    u32 shoff;
    unsigned shnum;                             /* 0: the file has no section headers */
    const unsigned char *shstr;                 /* the section names, shstr_size bytes of which the last is 0 */
    u32 shstr_size;
    unsigned symtab;                            /* the symbol table's section, or 0 when there is none */
    const unsigned char *syms;
    u32 nsym;                                   /* the null symbol counts */
    const unsigned char *strtab;                /* the symbols' names, the last byte 0; NULL when strtab_size is 0 */
    u32 strtab_size;
};

/* 1 when size bytes at off lie inside total, without a sum that could wrap */
int span_ok(u32 off, u32 size, size_t total);

int elf_is_elf(const void *data, size_t len);   /* the four bytes every ELF file starts with */

/* 0 when the file is an ELF32 file for the i386 that the accessors below may walk; 1 when not, said through d
   as an error of name's (d may be NULL: nothing is said). */
int elf_open(struct elf_view *v, const char *name, const void *data, size_t len, struct tc_diag *d);
void elf_sec(const struct elf_view *v, unsigned i, struct elf_sec *s);          /* i < v->shnum */
void elf_sym(const struct elf_view *v, u32 i, struct elf_sym *s);               /* i < v->nsym */

/* a relocation type's name for a message: "R_386_GOT32", or "type 99" in buf (at least 24 bytes) */
const char *elf_reloc_name(u32 type, char *buf);

/* Names from a file (a symbol, a section, an archive's member) are bytes from anywhere, and what ld, ar and nm
   print goes to a terminal: a control character in one is never passed on. SurfOS's console draws UTF-8, so a
   well-formed UTF-8 sequence of a character that is no control goes through as it is; a C0 control, DEL, a C1
   control (as a byte, or as U+0080 to U+009F in UTF-8: U+009B is an escape sequence's start in one character)
   and every byte that is no part of a well-formed sequence is written as \xNN (an escape that clears the screen
   is seen as text), by each of these:
     elf_put_name()  len bytes of a name onto a buffer
     elf_escape()    the same into out, at most size bytes with the 0 that ends it; what does not fit is cut,
                     between characters
     elf_vsay()      a message through d, as tc_vsay() gives it, with its file name and its text written so:
                     the names a message holds need no care where it is made. A message of more than 504
                     bytes is cut there, between characters, and ends in "...": tc_vsay() would cut it at a
                     fixed byte */
int elf_name_plain(const char *name, size_t len);       /* 1 when nothing in it would be written \xNN */
void elf_put_name(struct tc_buf *b, const char *name, size_t len);
size_t elf_escape(char *out, size_t size, const char *name, size_t len);
void elf_vsay(struct tc_diag *d, int kind, const char *file, const char *fmt, va_list ap);
void elf_say(struct tc_diag *d, int kind, const char *file, const char *fmt, ...) TC_PRINTF(4, 5);

/* The text of what elf_open() would say about a file that it refuses, in text (size bytes): for a caller that
   passes such a file over and only warns. 0 when the file is sound ("" then), 1 when not. */
int elf_why_not(const void *data, size_t len, char *text, size_t size);

/* 1 when the file's first 20 bytes say it is a relocatable object for the i386, 32-bit and little-endian,
   whatever follows them: a file that says so and that elf_open() refuses is a damaged object, not a foreign one. */
int elf_says_i386_object(const void *data, size_t len);

/* For tests: the number of steps the linker's searches have taken (comparisons of names in its table of symbols
   and its libraries' indexes, symbols passed over by the map) since a test last set it to 0. A table that a
   file's names could turn into a list would show here, whatever the machine's speed. Nothing reads it but tests. */
extern unsigned long ld_steps;

#endif
