/*
SurfOS host test: the assembler (user/cc/as/)
----------------------
File: test_as.c Date: 11/22/26
----------------------
as_run() driven from memory, against GNU as. The oracle is GNU's object for the same text: the
corpus under tests/host/as/ keeps, beside each .s file, what GNU as --32 (binutils 2.40) made of
it, as the text dump() below prints: each section's attributes and bytes, the relocations by
section, address, type and symbol, the symbols with their binding, type, section, value and size.
This test assembles the .s itself and compares the same dump of its own object, so the bytes are
checked on the Mac too, where there is no GNU as. tests/host/as/oracle.py makes those files, and
in Docker runs GNU's tools afresh on everything, GCC's output of the programs in user/bin included.

Beyond the corpus: the table's shape, messages with their lines, every allocation of a run
refused in turn, nothing left allocated after any run, the same bytes from a second run, limits,
and text damaged byte by byte.

    test_as                 all of it; status 1 when anything fails
    test_as --dump F.o      the dump of an object (GNU's or ours)
    test_as --asm F.s       assemble F.s and print the dump of the result
    test_as --each F.s      F.s a line at a time, each after the lines before the first "#---":
                            A, or R and the message, as as_run() takes or refuses each line
    test_as long            ten times the damaged text

Built by make unittest. On the Mac, under the sanitizers:

    cc -std=c99 -Wall -Wextra -g -fsanitize=address,undefined -Iuser/cc -Iuser/cc/as tests/host/test_as.c \
       user/cc/as/as.c user/cc/as/sym.c user/cc/as/expr.c user/cc/as/dir.c user/cc/as/insn.c user/cc/as/optab.c \
       user/cc/as/out.c user/cc/tcbuf.c -o /tmp/test_as && /tmp/test_as
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "as.h"

static int checks, failures;

#define CHECK(x) do { checks++; if(!(x)) { failures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); } } while(0)

static const char *corpus_dir = "tests/host/as";

/* --- running the assembler ---------------------------------------------------------------- */

struct said {
    int n, errors, warnings, fatal;
    int first_line;             /* of the first error */
    char first[600];            /* its text */
    char all[4000];             /* every message, a line each, as far as it fits */
};

static void keep(void *ctx, int kind, const char *file, int line, const char *text) {
    struct said *k = ctx;
    size_t len = strlen(k->all);

    k->n++;
    if(kind == TC_WARNING) k->warnings++;
    if(kind == TC_FATAL) k->fatal++;
    if(kind == TC_ERROR || kind == TC_FATAL) {
        if(!k->errors) {
            k->first_line = line;
            snprintf(k->first, sizeof(k->first), "%s", text);
        }
        k->errors++;
    }
    snprintf(k->all + len, sizeof(k->all) - len, "%s:%d: %s\n", file ? file : "-", line, text);
}

/* The text goes to the assembler in a block of exactly its size, with no 0 after it, so that a read past its end
   is one the sanitizers see. */
static int run_as(const struct as_opts *o, const char *text, size_t len, struct tc_buf *out, struct said *k) {
    struct tc_diag d;
    char *exact = malloc(len ? len : 1);
    int st;

    if(!exact) { printf("test_as: no memory\n"); exit(2); }
    memcpy(exact, text, len);
    memset(&d, 0, sizeof(d));
    memset(k, 0, sizeof(*k));
    d.say = keep;
    d.ctx = k;
    st = as_run(o, len ? exact : exact + 1, len, out, &d);
    free(exact);
    return st;
}

static int run(const char *text, size_t len, struct tc_buf *out, struct said *k) {
    struct as_opts o;

    o.name = "t.s";
    return run_as(&o, text, len, out, k);
}

static int run_s(const char *text, struct tc_buf *out, struct said *k) {
    return run(text, strlen(text), out, k);
}

/* --- an object as text -------------------------------------------------------------------- */

struct elf {
    const unsigned char *p;
    size_t n;
    unsigned long shoff, shnum, shstrndx;
};

static unsigned long shf(const struct elf *e, unsigned long i, int field) {
    return tc_get32(e->p + e->shoff + i * 40 + (unsigned long)field * 4);
}

/* the string at off of string table section sec, or "?" when it is not one inside the file */
static const char *estr(const struct elf *e, unsigned long sec, unsigned long off) {
    unsigned long start, size;

    if(sec >= e->shnum) return "?";
    start = shf(e, sec, 4);
    size = shf(e, sec, 5);
    if(start > e->n || size > e->n - start || off >= size || e->p[start + size - 1]) return "?";
    return (const char *)e->p + start + off;
}

static const char *sec_name(const struct elf *e, unsigned long i) {
    return i < e->shnum ? estr(e, e->shstrndx, shf(e, i, 0)) : "?";
}

struct lines {
    char **v;
    int n, cap;
};

static void add_line(struct lines *l, const char *s) {
    if(l->n == l->cap) {
        l->cap = l->cap ? l->cap * 2 : 64;
        l->v = realloc(l->v, (size_t)l->cap * sizeof(*l->v));
        if(!l->v) { printf("test_as: no memory\n"); exit(2); }
    }
    l->v[l->n] = malloc(strlen(s) + 1);
    if(!l->v[l->n]) { printf("test_as: no memory\n"); exit(2); }
    strcpy(l->v[l->n++], s);
}

static int by_text(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static void flush_lines(struct lines *l, struct tc_buf *txt) {
    int i;

    qsort(l->v, (size_t)l->n, sizeof(*l->v), by_text);
    for(i = 0; i < l->n; i++) {
        tc_buf_puts(txt, l->v[i]);
        tc_buf_putc(txt, '\n');
        free(l->v[i]);
    }
    free(l->v);
    memset(l, 0, sizeof(*l));
}

/* The object p[0..n) as text into txt: 0, or -1 with why in txt. Sections by name, then relocations, each
   sorted, so that two objects that mean the same give the same text whatever order those tables have; then the
   symbols in the order of the symbol table, each with its number among them, since that order is the order the
   text first named them in both assemblers and a change of it should be seen (.L names apart: GNU as enters
   the few it keeps when it writes the relocations). Left out: the object's own bookkeeping (string tables, section symbols) and .comment, which GNU makes
   of .ident and SurfOS's as does not. */
static int dump(const unsigned char *p, size_t n, struct tc_buf *txt) {
    static const char *const binds[] = { "LOCAL", "GLOBAL", "WEAK" }, *const types[] = { "NOTYPE", "OBJECT", "FUNC" };
    struct lines l;
    struct elf e;
    unsigned long i, j, type, off, size, link, info, count, sym, st, r, named = 0;
    char line[700], where[300];
    const char *name;

    memset(&l, 0, sizeof(l));
    if(n < 52 || memcmp(p, "\177ELF\1\1\1", 7) || tc_get16(p + 16) != 1 || tc_get16(p + 18) != 3) {
        tc_buf_puts(txt, "not an ELF32 i386 relocatable object\n");
        return -1;
    }
    e.p = p;
    e.n = n;
    e.shoff = tc_get32(p + 32);
    e.shnum = tc_get16(p + 48);
    e.shstrndx = tc_get16(p + 50);
    if(tc_get16(p + 46) != 40 || e.shoff > n || e.shnum > (n - e.shoff) / 40 || e.shstrndx >= e.shnum) {
        tc_buf_puts(txt, "section headers outside the file\n");
        return -1;
    }
    for(i = 1; i < e.shnum; i++) {                      /* sections */
        type = shf(&e, i, 1);
        off = shf(&e, i, 4);
        size = shf(&e, i, 5);
        if(type == SHT_SYMTAB || type == SHT_STRTAB || type == SHT_REL || type == SHT_NULL) continue;
        if(!strcmp(sec_name(&e, i), ".comment")) continue;
        if(type != SHT_NOBITS && (off > n || size > n - off)) {
            tc_buf_printf(txt, "section %lu outside the file\n", i);
            return -1;
        }
        snprintf(line, sizeof(line), "section %.200s type=%lu flags=%s%s%s%s%s align=%lu entsize=%lu size=%lu",
                 sec_name(&e, i), type, shf(&e, i, 2) & SHF_ALLOC ? "A" : "", shf(&e, i, 2) & SHF_WRITE ? "W" : "",
                 shf(&e, i, 2) & SHF_EXECINSTR ? "X" : "", shf(&e, i, 2) & SHF_MERGE ? "M" : "",
                 shf(&e, i, 2) & SHF_STRINGS ? "S" : "", shf(&e, i, 8), shf(&e, i, 9), size);
        if(shf(&e, i, 2) & ~(SHF_ALLOC | SHF_WRITE | SHF_EXECINSTR | SHF_MERGE | SHF_STRINGS))
            snprintf(line + strlen(line), sizeof(line) - strlen(line), " otherflags=%lx", shf(&e, i, 2));
        add_line(&l, line);
        if(type == SHT_NOBITS) continue;
        for(j = 0; j < size; j += 32) {                 /* its bytes, kept beside it by the sort: name, then address */
            unsigned long k, m = size - j < 32 ? size - j : 32;

            snprintf(line, sizeof(line), "section %.200s+%08lx ", sec_name(&e, i), j);
            for(k = 0; k < m; k++) snprintf(line + strlen(line), 3, "%02x", p[off + j + k]);
            add_line(&l, line);
        }
    }
    flush_lines(&l, txt);
    for(i = 1; i < e.shnum; i++) {                      /* relocations */
        if(shf(&e, i, 1) != SHT_REL) continue;
        off = shf(&e, i, 4);
        size = shf(&e, i, 5);
        link = shf(&e, i, 6);
        info = shf(&e, i, 7);
        if(off > n || size > n - off || link >= e.shnum || shf(&e, link, 1) != SHT_SYMTAB) {
            tc_buf_printf(txt, "relocation section %lu is not sound\n", i);
            return -1;
        }
        count = shf(&e, link, 5) / 16;
        st = shf(&e, link, 4);
        if(st > n || count * 16 > n - st) { tc_buf_puts(txt, "symbol table outside the file\n"); return -1; }
        for(j = 0; j + 8 <= size; j += 8) {
            r = tc_get32(p + off + j + 4);
            sym = r >> 8;
            if(sym >= count) { tc_buf_puts(txt, "a relocation's symbol outside the table\n"); return -1; }
            if(!sym) strcpy(where, "*ABS*");
            else if((p[st + sym * 16 + 12] & 15) == STT_SECTION)
                snprintf(where, sizeof(where), "section %.200s", sec_name(&e, tc_get16(p + st + sym * 16 + 14)));
            else snprintf(where, sizeof(where), "%.250s", estr(&e, shf(&e, link, 6), tc_get32(p + st + sym * 16)));
            r &= 0xff;                                  /* binutils writes PLT32 for some calls; ld takes it as PC32 */
            snprintf(line, sizeof(line), "reloc %.200s %08lx %s %s", sec_name(&e, info), tc_get32(p + off + j),
                     r == 1 ? "R_386_32" : r == 2 || r == 4 ? "R_386_PC32" : "R_386_other", where);
            add_line(&l, line);
        }
    }
    flush_lines(&l, txt);
    for(i = 1; i < e.shnum; i++) {                      /* symbols */
        if(shf(&e, i, 1) != SHT_SYMTAB) continue;
        off = shf(&e, i, 4);
        size = shf(&e, i, 5);
        if(off > n || size > n - off) { tc_buf_puts(txt, "symbol table outside the file\n"); return -1; }
        for(j = 16; j + 16 <= size; j += 16) {
            const unsigned char *s = p + off + j;
            unsigned bind = s[12] >> 4, ty = s[12] & 15, ndx = tc_get16(s + 14);

            if(ty == STT_SECTION) continue;
            if(ndx == 0) strcpy(where, "UND");
            else if(ndx == SHN_ABS) strcpy(where, "ABS");
            else if(ndx == SHN_COMMON) strcpy(where, "COMMON");
            else snprintf(where, sizeof(where), "%.200s", sec_name(&e, ndx));
            name = estr(&e, shf(&e, i, 6), tc_get32(s));
            if(name[0] == '.' && name[1] == 'L' && ty != STT_FILE) strcpy(line, "symbol-L");   /* GNU adds these late */
            else snprintf(line, sizeof(line), "symbol %04lu", ++named);
            snprintf(line + strlen(line), sizeof(line) - strlen(line), " %.250s %s %s vis=%u %s %08lx %lu", name,
                     bind < 3 ? binds[bind] : "?", ty < 3 ? types[ty] : ty == STT_FILE ? "FILE" : "?", (unsigned)s[13],
                     where, tc_get32(s + 4), tc_get32(s + 8));
            add_line(&l, line);
        }
        snprintf(line, sizeof(line), "symtab locals-first=%s", "yes");
        for(j = 16; j + 16 <= size; j += 16)            /* every local before the first global, as ELF asks */
            if(((p[off + j + 12] >> 4) == STB_LOCAL) != (j / 16 < shf(&e, i, 7)))
                snprintf(line, sizeof(line), "symtab locals-first=%s", "NO");
        add_line(&l, line);
    }
    flush_lines(&l, txt);
    return 0;
}

/* --- files -------------------------------------------------------------------------------- */

static int load(const char *path, struct tc_buf *b) {
    FILE *f = fopen(path, "rb");
    char chunk[65536];
    size_t r;

    if(!f) return -1;
    while((r = fread(chunk, 1, sizeof(chunk), f)) > 0) tc_buf_put(b, chunk, r);
    fclose(f);
    return b->failed ? -1 : 0;
}

/* where two texts first differ, for a failure's message */
static void show_diff(const char *name, const struct tc_buf *got, const struct tc_buf *want) {
    size_t i = 0, a, b;
    int line = 1;

    while(i < got->len && i < want->len && got->p[i] == want->p[i]) {
        if(got->p[i] == '\n') line++;
        i++;
    }
    for(a = i; a > 0 && got->p[a - 1] != '\n'; a--) ;
    for(b = a; b < want->len && want->p[b] != '\n'; b++) ;
    printf("  %s: line %d of the dump differs\n    GNU:  %.*s\n", name, line, (int)(b - a > 160 ? 160 : b - a), want->p + a);
    for(b = a; b < got->len && got->p[b] != '\n'; b++) ;
    printf("    ours: %.*s\n", (int)(b - a > 160 ? 160 : b - a), got->p + a);
}

/* path assembled must dump as expect says: 1 when it does */
static int corpus_file(const char *path, const char *expect) {
    struct tc_buf src, want, obj, got;
    struct said k;
    int ok = 0, st;

    tc_buf_init(&src);
    tc_buf_init(&want);
    tc_buf_init(&obj);
    tc_buf_init(&got);
    if(load(path, &src)) printf("  cannot read %s\n", path);
    else if(load(expect, &want)) printf("  cannot read %s\n", expect);
    else {
        st = run(src.p, src.len, &obj, &k);
        if(st) printf("  %s: status %d: %s", path, st, k.all);
        else if(dump((const unsigned char *)obj.p, obj.len, &got)) printf("  %s: our object: %.*s", path, (int)got.len, got.p);
        else if(got.len != want.len || memcmp(got.p, want.p, got.len)) show_diff(path, &got, &want);
        else ok = 1;
        if(!st && k.errors) { printf("  %s: errors said with status 0\n", path); ok = 0; }
    }
    tc_buf_free(&src);
    tc_buf_free(&want);
    tc_buf_free(&obj);
    tc_buf_free(&got);
    if(tc_alloc_live) { printf("  %s: %ld blocks left allocated\n", path, tc_alloc_live); ok = 0; }
    return ok;
}

/* --- the tests ---------------------------------------------------------------------------- */

/* the table: a name's rows stand together, and each row is sound */
static void test_table(void) {
    long i, j;
    int n, k;

    CHECK(as_noptab > 300);
    CHECK(as_op_find("", 0) == -1 && as_op_find("a", 1) == -1 && as_op_find("mo", 2) == -1 && as_op_find("movq", 4) == -1);
    CHECK(as_op_find("zzz", 3) == -1 && as_op_find("adcx", 4) == -1 && as_op_find("xor", 2) == -1);
    for(i = 0; i < as_noptab; i++) {
        const struct as_op *r = &as_optab[i];

        if(i && strcmp(as_optab[i - 1].name, r->name) > 0) {        /* as_op_find() halves: the names must rise */
            printf("  `%s' stands after `%s'\n", r->name, as_optab[i - 1].name);
            CHECK(0);
        }
        j = as_op_find(r->name, strlen(r->name));
        CHECK(j >= 0 && j <= i && !strcmp(as_optab[j].name, r->name) && (j == 0 || strcmp(as_optab[j - 1].name, r->name)));
        for(n = 0; n < 3 && r->k[n] != K_NONE; n++) ;
        for(k = n; k < 3; k++) CHECK(r->k[k] == K_NONE);
        CHECK(r->nopc >= 1 && r->nopc <= 3);
        CHECK(r->digit <= D_NONE);
        CHECK(strlen(r->name) < 16);
        if(r->flags & F_WBIT) CHECK(!(r->opc[r->nopc - 1] & 1) && (r->sizes & S_B));
        if(r->flags & (F_JMP | F_JCC | F_CALL | F_SHORT)) CHECK(r->k[0] == K_REL && n == 1);
        if(r->flags & F_PREFIX) CHECK(n == 0 && r->nopc == 1);
        CHECK(!((r->sizes & (S_B | S_W | S_L)) && (r->sizes & (X_S | X_L | X_T | X_Q))));
    }
}

/* text's .text section must be exactly these bytes */
static void bytes_are(int line, const char *text, const char *hex) {
    struct tc_buf out, txt;
    struct said k;
    char want[300];
    int st;

    tc_buf_init(&out);
    tc_buf_init(&txt);
    st = run_s(text, &out, &k);
    checks++;
    if(st || dump((const unsigned char *)out.p, out.len, &txt)) {
        failures++;
        printf("FAIL line %d: status %d: %s", line, st, k.all);
    }
    else {
        tc_buf_terminate(&txt);
        snprintf(want, sizeof(want), "section .text+00000000 %s\n", hex);
        if(!strstr(txt.p, want)) {
            failures++;
            printf("FAIL line %d: wanted %s    in\n%s", line, want, txt.p);
        }
    }
    tc_buf_free(&out);
    tc_buf_free(&txt);
    CHECK(tc_alloc_live == 0);
}

#define BYTES(text, hex) bytes_are(__LINE__, text, hex)

/* A few forms by hand: the corpus has them all, but these say what was meant where a reader looks first. Each
   line of bytes is what GNU as 2.40 gives for the text. */
static void test_bytes(void) {
    BYTES("movl %eax, %ebx\n", "89c3");
    BYTES("movl $1, %eax\n", "b801000000");
    BYTES("addl $1, %eax\naddl $128, %ebx\naddl $-129, %eax\n", "83c00181c380000000057fffffff");
    BYTES("movl 8(%ebp), %eax\nmovl (%esp), %ebx\nmovl 0(%ebp), %ebx\n", "8b45088b1c248b5d00");
    BYTES("leal 4(%eax,%ebx,2), %ecx\nmovl (,%eax,4), %ebx\n", "8d4c58048b1c8500000000");
    BYTES("pushl %ebp\npushl $1\npush $300\npopl %ebp\n", "556a01682c0100005d");
    BYTES("1: jmp 1b\nje 1b\n", "ebfe74fc");
    BYTES("jmp 1f\n.skip 200\n1: ret\n", "e9c8000000000000000000000000000000000000000000000000000000000000");
    BYTES("rep movsl\nrep stosb\ncltd\ncwtl\ncbtw\nleave\nret $4\n", "f3a5f3aa99986698c9c20400");
    BYTES("fldl (%eax)\nfstps 4(%esp)\nfildll (%eax)\nfistpq (%eax)\n", "dd00d95c2404df28df38");
    BYTES("fsub %st, %st(2)\nfsub %st(2), %st\nfsubrp\nfnstsw %ax\nsahf\n", "dce2d8e2dee9dfe09e");
    BYTES("movzbl %al, %eax\nmovswl (%eax), %ecx\nsete %al\n", "0fb6c00fbf080f94c0");
    BYTES("imull $3, %eax\nimull $1000, %ebx, %ecx\nshldl $4, %eax, %ebx\n", "6bc00369cbe80300000fa4c304");
    BYTES("call *%ebx\njmp *4(%eax)\nint $0x80\nhlt\n", "ffd3ff6004cd80f4");
    BYTES("k = 5\naddl $k, %eax\nmovl $late, %eax\nlate = 7\n", "83c005b807000000");
    BYTES(".p2align 3\nnop\n.p2align 3\nret\n", "908db42600000000c3");
    BYTES(".long 1+2<<3, 'A, 0x10, 010, 0b101\n.byte -1\n.string \"a\\n\"\n", "11000000410000001000000008000000" "05000000ff610a00");
    BYTES("MOVL %EAX, %EBX; nop # two statements\n/* a comment */ ret\n", "89c390c3");
    /* the review of the first round: a closing quote opens nothing */
    BYTES(".byte 'a'# comment\n.byte 'a';.byte 2\nmovb $'a'/* c */, %al\n.byte ''', 1, '', 2, '\\'', 3\n", "616102b06127012702" "2703");
    /* a name set again: what used it before keeps what it was then; x = x + 1 is the old x and one more */
    BYTES("x = .\njmp x\nnop\nx = . + 1\njmp x\n", "ebfe90ebff");
    BYTES("k = 1\n.byte k\nk = k + 1\n.byte k\nk = k * 5\n.byte k\n", "01020a");
    BYTES(".byte j\nj = 1\n.byte j\nj = 2\n.byte j\n", "010102");
    BYTES(".byte y\n.set y, x\nx = 1\n.byte y\nx = 2\n.byte y\n", "010101");  /* an alias made before its target is set */
    /* names set to differences, in any order and through each other */
    BYTES(".set e, b-c\n.set d, a-e\n.set a, b-c\nb: nop\nc: nop\n.long a, d\n.set g, a+1\n.long g\n", "9090ffffffff0000000000000000");
    /* numbers that wrap in the layout's sums, which no sanitizer may trip on */
    BYTES("foo: nop\n.set x, foo+0x7fffffffffffffff\njmp x+0x7fffffffffffffff\n", "90ebfb");
}

struct bad {
    const char *text;
    int line;
    const char *part;           /* of the first error's text */
};

/* what is wrong is said with its line, the run's status is 1, and nothing is written */
static void test_errors(void) {
    static const struct bad bad[] = {
        { "nop\nfrobl %eax\n", 2, "`frobl' is not an instruction" },
        { "movl %eax\n", 1, "`mov' takes: " },
        { "\n\nmovl %ax, %ebx\n", 3, "sizes do not agree" },
        { "incl\n", 1, "does not take these operands" },
        { "inc (%eax)\n", 1, "needs a size suffix" },
        { "fld (%eax)\n", 1, "needs a size suffix" },
        { "movl %eax, %rbx\n", 1, "`%rbx' is not a register" },
        { "movl (%ax), %ebx\n", 1, "32-bit registers" },
        { "movl (%eax,%esp), %ebx\n", 1, "%esp cannot be an index" },
        { "movl (%eax,%ebx,3), %ecx\n", 1, "a scale is 1, 2, 4 or 8" },
        { "movl (%eax, %ebx\n", 1, "`)' is missing" },
        { "movb $300, %al\n", 1, "does not fit 1 byte" },
        { "movl $1, %eax junk\n", 1, "does not belong after an operand" },
        { "movl $1, %eax, %ebx, %ecx\n", 1, "more than three operands" },
        { "movl $(1+, %eax\n", 1, "a number or a symbol should stand" },
        { "movl $1/0, %eax\n", 1, "division by zero" },
        { "movl $a+b, %eax\n", 1, "two symbols cannot be added" },
        { "movl $a*2, %eax\n", 1, "takes numbers, not symbols" },
        { "movl $12abc, %eax\n", 1, "not written this way" },
        { "movl $0x1ffffffffffffffff, %eax\n", 1, "over 64 bits" },
        { "movl $foo@GOT, %eax\n", 1, "position independent" },
        { "call foo@PLT\n", 1, "position independent" },
        { "jmp 1f\n", 1, "`1f' is used, and no `1:' comes after" },
        { "jmp 1b\n", 1, "no label `1:' before" },
        { "jmp .Lnone\n", 1, "`.Lnone' is used and never defined" },
        { "x:\nnop\nx:\n", 3, "`x' is already defined (line 1)" },
        { "5 nop\n", 1, "cannot start with a number" },
        { "=3\n", 1, "cannot start with `='" },
        { ".frob 1\n", 1, "`.frob' is not known" },
        { ".org 100\n", 1, "`.org' is not known" },
        { ".byte\n.long 1,\n", 2, "a number or a symbol is missing" },
        { ".long a-b\n", 1, "cannot be subtracted" },
        { ".text\na:\n.data\nb:\n.long a-b\n.long b-a\n", 6, "both in one section" },
        { ".byte foo\n", 1, "an address takes 4 bytes, and this field has 1" },
        { ".quad foo\n", 1, "an address takes 4 bytes, and this field has 8" },
        { ".align 3\n", 1, "power of two" },
        { ".p2align 40\n", 1, "an alignment cannot be 40" },
        { ".align 0x200000\n", 1, "not supported" },
        { ".skip -1\n", 1, "a size cannot be -1" },
        { ".skip foo\n", 1, "a number is needed here" },
        { ".bss\n.long 1\n", 2, "only zeros can go there" },
        { ".bss\nnop\n", 2, "an instruction cannot go there" },
        { ".ascii \"abc\n", 1, "does not end on its line" },
        { ".ascii \"\\q\"\n", 1, "not an escape" },
        { ".ascii abc\n", 1, "a string in quotes is missing" },
        { ".section\n", 1, "a section's name is missing" },
        { ".section .x,\"aG\"\n", 1, "flag `G' is not supported" },
        { ".section .x,\"a\",@init_array\n", 1, "type `init_array' is not supported" },
        { ".section .x,\"aM\",@progbits\n", 1, "needs its entry size" },
        { ".section .x,\"a\"\n.section .x,\"aw\"\n", 2, "other flags" },
        { ".text 1\n", 1, "subsections are not supported" },
        { ".popsection\n", 1, "without a .pushsection" },
        { ".globl\n", 1, "a symbol's name is missing" },
        { ".type f, @gnu_indirect_function\n", 1, "is not supported" },
        { ".comm c, 4, 3\n", 1, "power of two" },
        { ".comm c\n", 1, "`,' is missing" },
        { "c:\n.comm c, 4\n", 2, "already defined" },
        { ".comm c, 4\n.local c\n", 2, "common symbol already" },
        { ".local l\nmovl l, %eax\n", 1, "is .local and never defined" },
        { ".set a, a+1\n", 1, "cannot be set to itself" },
        { ".set a, b\n.set b, a\n", 1, "set to itself, or through" },
        { ".set a, undef\n", 1, "has no place in this file" },
        { ". = 100\n", 1, "cannot be assigned to" },
        { "a:\na = 3\n", 2, "already defined" },
        { ".size f, g\n.globl f\nf:\n", 3, "the size of `f' is not a number" },
        { "/* never closed\nnop\n", 1, "a comment that never ends" },
        { "nop\n.intel_syntax noprefix\n", 2, "`.intel_syntax' is not known" },
        { ".att_syntax noprefix\n", 1, "registers are written" },
        { "loop far\n", 1, "only a short form" },
        { "loop 1f\n.skip 200\n1:\n", 1, "this jump reaches -128 to 127" },
        { "jmp a-b\n", 1, "not to a difference" },
        { "rep 5\n", 1, "an instruction should follow `rep'" },
        { "fadd %st(8)\n", 1, "%st(0) to %st(7)" },
        { "movl $1, 5000000000(%eax)\n", 1, "does not fit 32 bits" },
        { "movl $1, ()\n", 1, "a number or a symbol should stand" },
        { "ret $70000\n", 1, "does not fit 2 bytes" },
        { "cmovel %eax, %ebx\n", 1, "`cmovel' is not an instruction" },
        { "fucomip %st(1), %st\n", 1, "`fucomip' is not an instruction" },
        { "# 40 \"orig.S\"\nnop\nbogus\n", 41, "`bogus' is not an instruction" },
        { ".byte ext - .\n", 1, "the distance to `ext', which is not in this section, takes 4 bytes, and this field has 1" },
        { ".text\na:\n.data\nb:\n.quad a - b\n", 5, "the distance to `a', which is not in this section, takes 4 bytes" },
        { ".set a, b-c\n.set d, a-c\nb: nop\nc: nop\n.long a, d\n", 2, "`d' is set to what is neither a number nor a place" },
        { ".set a, b-c\n.set b, a\n.long b\nc: d: nop\n", 1, "`a' is set to itself, or through" },
        { ".text\nb: nop\n.data\nc:\n.set a, b-c\n.long a\n", 5, "labels that are not in one section" },
        { "x:\nx = .\n", 2, "`x' is already defined (line 1)" },
        { ".data\n.skip 0x3fffffff\n\n.byte 1\n", 4, "section `.data' would pass 1024 MB" },
        { ".data\n.skip 0x3ffffff0\n.byte 1\n.p2align 20\n.byte 2\n", 4, "section `.data' would pass 1024 MB" },
        { ".bss\n.skip 0x3fffff00\nnop_never: .skip 1\n\n.comm c, 4\n.local l\n.comm l, 0x400\n", 7, "section `.bss' would pass" },
        { ".data\n.skip 0x20000000, 1\n.text\n\n.skip 0x20000000, 1\n", 5, "the object would pass 1024 MB" },
        { ".file \"unterminated\n", 1, "does not end on its line" },
        { ".section .s,\"aMS\",@progbits,1\nm = .\n.string \"ab\"\n.data\n.long m\n.long m+1\nm = 5\n", 6, "`m' is set again further down" }
    };
    struct tc_buf out;
    struct said k;
    size_t i;
    int st;

    tc_buf_init(&out);
    tc_buf_puts(&out, "kept");
    for(i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        st = run_s(bad[i].text, &out, &k);
        checks++;
        if(st != 1 || k.first_line != bad[i].line || !strstr(k.first, bad[i].part) || out.len != 4 || tc_alloc_live != 1) {
            failures++;
            printf("FAIL error %d: status %d, line %d (wanted %d), `%s' (wanted `%s'), out %lu, live %ld\n", (int)i, st,
                   k.first_line, bad[i].line, k.first, bad[i].part, (unsigned long)out.len, tc_alloc_live);
        }
    }
    tc_buf_free(&out);

    tc_buf_init(&out);                                  /* twenty errors, then it stops and says so */
    {
        struct tc_buf src;

        tc_buf_init(&src);
        for(i = 0; i < 100; i++) tc_buf_puts(&src, "bogus\n");
        st = run(src.p, src.len, &out, &k);
        CHECK(st == 1 && k.errors == TC_MAX_ERRORS && strstr(k.all, "too many errors") && out.len == 0);
        tc_buf_free(&src);
    }
    st = run_s("# 7 \"a.S\"\nbogus\n#APP\n# 99 \"b.c\" 1\nbogus\n# 0 \"\" 2\n#NO_APP\nbogus\n", &out, &k);
    CHECK(st == 1 && strstr(k.all, "a.S:7: ") && strstr(k.all, "b.c:99: ") && strstr(k.all, "t.s:8: "));
    st = run_s(".byte 256\n", &out, &k);                 /* GNU cuts it with a warning too */
    CHECK(st == 0 && k.warnings == 1 && !k.errors && strstr(k.all, "t.s:1: 256 does not fit 1 byte"));
    st = run_s(".comm c, 8\n.comm c, 8\n.comm c, 16\n", &out, &k);      /* the first stands, as in GNU as */
    CHECK(st == 0 && k.warnings == 1 && strstr(k.all, "t.s:3: `c' is a common symbol of 8 bytes already (line 1)"));
    tc_buf_free(&out);
    CHECK(tc_alloc_live == 0);
}

/* the kept corpus: tests/host/as/corpus.txt names each file */
static void test_corpus(void) {
    char list[300], path[400], expect[400], name[200];
    FILE *f;
    int n = 0;

    snprintf(list, sizeof(list), "%s/corpus.txt", corpus_dir);
    f = fopen(list, "r");
    CHECK(f != NULL);
    if(!f) { printf("  cannot read %s (run from the top of the tree)\n", list); return; }
    while(fscanf(f, "%199s", name) == 1) {
        if(name[0] == '#') { if(fscanf(f, "%*[^\n]") < 0) break; continue; }
        if(!strcmp(name, "crt0")) snprintf(path, sizeof(path), "user/libsurf/crt0.S");
        else snprintf(path, sizeof(path), "%s/%s.s", corpus_dir, name);
        snprintf(expect, sizeof(expect), "%s/%s.expect", corpus_dir, name);
        checks++;
        if(!corpus_file(path, expect)) { failures++; printf("FAIL corpus %s\n", name); }
        n++;
    }
    fclose(f);
    CHECK(n >= 10);
    printf("test_as: %d corpus files against GNU as\n", n);
}

static const char small[] =
    "\t.file \"s.c\"\n\t.text\n\t.globl main\n\t.type main, @function\nmain:\n\tpushl %ebp\n\tmovl %esp, %ebp\n"
    "\tmovl $.LC0, (%esp)\n\tcall puts\n\tjmp 1f\n\t.p2align 4\n1:\tmovl count, %eax\n\tleave\n\tret\n"
    "\t.size main, .-main\n\t.section .rodata\n.LC0:\n\t.string \"hello\"\n\t.local count\n\t.comm count,4,4\n"
    "\t.data\n\t.set alias, main+2\ntab:\t.long main, alias, 1b - main\n\t.skip 100, 7\n"
    "\t.section .note.GNU-stack,\"\",@progbits\n";

/* Every allocation of a run refused in turn: status 2, said once, nothing left, nothing written. Three small
   texts, and five of the corpus, whose runs make hundreds of allocations each: sections, symbols, the index's
   nodes, insertions, fixups, relocations, the tables of the object. */
static void test_memory(void) {
    static const char *const texts[] = { small, "nop\n", "x: .long x\n jmp x\n .section .a\n .long y\n" };
    static const char *const files[] = { "sections", "relax", "syntax", "assign", "gcc-crash" };
    struct tc_buf out, good, src;
    struct said k;
    char path[300];
    size_t t;
    long n, most = 0;
    int st, refused = 0;

    for(t = 0; t < sizeof(texts) / sizeof(texts[0]) + sizeof(files) / sizeof(files[0]); t++) {
        tc_buf_init(&src);
        if(t < sizeof(texts) / sizeof(texts[0])) tc_buf_puts(&src, texts[t]);
        else {
            snprintf(path, sizeof(path), "%s/%s.s", corpus_dir, files[t - sizeof(texts) / sizeof(texts[0])]);
            CHECK(load(path, &src) == 0);
        }
        tc_buf_init(&good);
        CHECK(run(src.p, src.len, &good, &k) == 0 && good.len > 52);
        for(n = 1; n < 100000; n++) {
            tc_buf_init(&out);
            tc_alloc_fail_at = n;
            st = run(src.p, src.len, &out, &k);
            tc_alloc_fail_at = 0;
            if(st == 0) {                               /* n is past the run's last allocation */
                CHECK(out.len == good.len && !memcmp(out.p, good.p, good.len) && !k.errors);
                tc_buf_free(&out);
                break;
            }
            refused++;
            checks++;
            if(st != 2 || k.fatal != 1 || !strstr(k.all, "out of memory")) {
                failures++;
                printf("FAIL memory: text %d, allocation %ld: status %d: %s", (int)t, n, st, k.all);
            }
            if(!out.failed) CHECK(out.len == 0);
            tc_buf_free(&out);
            checks++;
            if(tc_alloc_live != 2) {                    /* src's block and good's */
                failures++;
                printf("FAIL memory: text %d, allocation %ld: %ld blocks left\n", (int)t, n, tc_alloc_live - 2);
                tc_alloc_live = 2;
            }
        }
        CHECK(n < 100000 && n > 5);
        if(n > most) most = n;
        tc_buf_free(&good);
        tc_buf_free(&src);
    }
    CHECK(refused > 500 && most > 200 && tc_alloc_live == 0);
    printf("test_as: %d allocations refused, up to %ld in one text\n", refused, most);
}

/* names whose FNV-1a hashes end in the same 16 bits, each on a line with after: such names sent every lookup of
   the first index, a hash table, along all of them (the review of the first round) */
static void colliding_names(struct tc_buf *b, long count, const char *after) {
    static long first[1 << 16];
    unsigned long prime = 16777619ul, inverse = 1, h;
    long i, j, v, made = 0;
    char name[9];
    int k;

    for(k = 0; k < 6; k++) inverse = (inverse * (2 - prime * inverse)) & 0xfffffffful;  /* 1/prime mod 2^32, by Newton */
    for(i = 0; i < 1 << 16; i++) first[i] = -1;
    for(i = 0; i < 26L * 26 * 26 * 26; i++) {           /* a prefix for each state's low 16 bits */
        for(h = 2166136261ul, v = i, k = 0; k < 4; k++, v /= 26) h = ((h ^ (unsigned long)('a' + v % 26)) * prime) & 0xfffffffful;
        if(first[h & 0xffff] < 0) first[h & 0xffff] = i;
    }
    for(j = 0; j < 26L * 26 * 26 * 26 && made < count; j++) {
        for(v = j, k = 4; k < 8; k++, v /= 26) name[k] = (char)('a' + v % 26);
        for(h = 0, k = 7; k >= 4; k--) h = ((h * inverse) ^ (unsigned long)name[k]) & 0xfffffffful;  /* backwards from 0 */
        if(first[h & 0xffff] < 0) continue;
        for(v = first[h & 0xffff], k = 0; k < 4; k++, v /= 26) name[k] = (char)('a' + v % 26);
        name[8] = 0;
        tc_buf_puts(b, name);
        tc_buf_puts(b, after);
        made++;
    }
}

/* The index of names holds its bound whatever the names: 120000 that collide in the old hash, 120000 in rising
   order and in falling order (what unbalances a plain tree). Adding and then finding each takes at most 2 * 25
   comparisons a name, 1.45 log2(120000) being 24.5; the hash table took about 30000 a name for the first set. */
static void test_index(void) {
    enum { N = 120000 };
    struct tc_buf names, out;
    struct tc_diag d;
    struct said k;
    struct as a;
    struct as_sym *syms;
    char *p, *q;
    long i, wrong;
    int set;

    syms = calloc(N + 1, sizeof(*syms));
    CHECK(syms != NULL);
    if(!syms) return;
    for(set = 0; set < 3; set++) {
        tc_buf_init(&names);
        if(set == 0) colliding_names(&names, N, "\n");
        else for(i = 0; i < N; i++) tc_buf_printf(&names, "n%07ld\n", set == 1 ? i : N - 1 - i);
        memset(&a, 0, sizeof(a));
        memset(&d, 0, sizeof(d));
        a.d = &d;
        a.sym = malloc((N + 1) * sizeof(*a.sym));
        CHECK(a.sym != NULL && !names.failed);
        if(!a.sym || names.failed) break;
        for(i = 0, p = names.p; i < N && p < names.p + names.len; i++, p = q + 1) {
            q = strchr(p, '\n');
            *q = 0;
            syms[i].name = p;
            a.sym[i] = &syms[i];
            a.nsym = i + 1;
            if(as_index_add(&a, &a.isym, H_SYM, i)) break;
        }
        CHECK(i == N && !d.errors);
        for(wrong = 0, i = 0; i < a.nsym; i++)
            if(as_index_find(&a, &a.isym, H_SYM, syms[i].name, strlen(syms[i].name)) != i) wrong++;
        CHECK(!wrong && as_index_find(&a, &a.isym, H_SYM, "zzzzzzzzz", 9) == -1);
        checks++;
        if(a.isym.steps > 2ul * 25 * N) {
            failures++;
            printf("FAIL index: set %d: %lu comparisons for %d names\n", set, a.isym.steps, (int)N);
        }
        tc_free(a.isym.node);
        free(a.sym);
        tc_buf_free(&names);
    }
    free(syms);

    tc_buf_init(&names);                                /* and through the assembler: each a label, each used */
    tc_buf_init(&out);
    colliding_names(&names, N, ":\n");
    CHECK(run(names.p, names.len, &out, &k) == 0 && out.len > (size_t)N * (16 + 9));
    tc_buf_free(&names);
    tc_buf_free(&out);
    CHECK(tc_alloc_live == 0);
}

/* a second run meets nothing of the first; an object is appended to what the caller's buffer holds */
static void test_twice(void) {
    struct tc_buf a, b;
    struct said k;

    tc_buf_init(&a);
    tc_buf_init(&b);
    CHECK(run_s(small, &a, &k) == 0);
    tc_buf_puts(&b, "0123456");
    CHECK(run_s(small, &b, &k) == 0);
    CHECK(b.len == a.len + 7 && !memcmp(b.p, "0123456", 7) && !memcmp(b.p + 7, a.p, a.len));
    CHECK(run_s("bogus\n", &b, &k) == 1 && b.len == a.len + 7);
    CHECK(run_s(small, &b, &k) == 0 && b.len == 2 * a.len + 7 && !memcmp(b.p + 7 + a.len, a.p, a.len));
    tc_buf_free(&a);
    tc_buf_free(&b);
    CHECK(tc_alloc_live == 0);
}

/* what the object says of itself, read back field by field: the header, the tables' links */
static void test_elf(void) {
    struct tc_buf out, txt;
    struct said k;
    const unsigned char *p;
    unsigned long shoff, shnum, i, symtab = 0;

    tc_buf_init(&out);
    tc_buf_init(&txt);
    CHECK(run_s(small, &out, &k) == 0 && !k.n);
    p = (const unsigned char *)out.p;
    CHECK(out.len > 52 && !memcmp(p, "\177ELF\1\1\1\0\0\0\0\0\0\0\0\0", 16));
    CHECK(tc_get16(p + 16) == 1 && tc_get16(p + 18) == 3 && tc_get32(p + 20) == 1);    /* ET_REL, EM_386 */
    CHECK(tc_get32(p + 24) == 0 && tc_get32(p + 28) == 0 && tc_get32(p + 36) == 0);     /* no entry, no segments */
    CHECK(tc_get16(p + 40) == 52 && tc_get16(p + 42) == 0 && tc_get16(p + 44) == 0 && tc_get16(p + 46) == 40);
    shoff = tc_get32(p + 32);
    shnum = tc_get16(p + 48);
    CHECK(shoff % 4 == 0 && shoff + shnum * 40 == out.len);
    CHECK(tc_get16(p + 50) == shnum - 1);               /* .shstrtab is the last section */
    for(i = 0; i < 40; i++) CHECK(p[shoff + i] == 0);   /* the null section */
    for(i = 1; i < shnum; i++) {
        const unsigned char *h = p + shoff + i * 40;
        unsigned long type = tc_get32(h + 4);

        CHECK(tc_get32(h + 12) == 0);                   /* no addresses in an object */
        if(type != SHT_NOBITS) CHECK(tc_get32(h + 16) + tc_get32(h + 20) <= shoff);
        if(type == SHT_SYMTAB) {
            symtab = i;
            CHECK(tc_get32(h + 36) == 16 && tc_get32(h + 20) % 16 == 0 && tc_get32(h + 16) % 4 == 0);
            CHECK(tc_get32(p + shoff + tc_get32(h + 24) * 40 + 4) == SHT_STRTAB);
        }
        if(type == SHT_REL) {
            CHECK(tc_get32(h + 36) == 8 && tc_get32(h + 20) % 8 == 0 && tc_get32(h + 8) == SHF_INFO_LINK);
            CHECK(tc_get32(h + 28) == i - 1);           /* right after the section it is for */
        }
    }
    CHECK(symtab != 0);
    CHECK(dump(p, out.len, &txt) == 0);
    tc_buf_terminate(&txt);
    CHECK(strstr(txt.p, "symtab locals-first=yes"));
    CHECK(strstr(txt.p, " main GLOBAL FUNC vis=0 .text 00000000 "));
    CHECK(strstr(txt.p, " puts GLOBAL NOTYPE vis=0 UND 00000000 0"));
    CHECK(strstr(txt.p, " count LOCAL OBJECT vis=0 .bss 00000000 4"));
    CHECK(strstr(txt.p, " alias LOCAL FUNC vis=0 .text 00000002 "));      /* what .set names is main's kind */
    CHECK(!strstr(txt.p, ".LC0"));
    CHECK(strstr(txt.p, "section .note.GNU-stack type=1 flags= align=1 entsize=0 size=0"));    /* a section like any other */
    CHECK(strstr(txt.p, "symbol 0001 s.c LOCAL FILE vis=0 ABS 00000000 0\n") && !strstr(txt.p, "t.s"));   /* .file's name, never the caller's */
    CHECK(strstr(txt.p, "reloc .text 00000006 R_386_32 section .rodata"));
    CHECK(strstr(txt.p, "reloc .text 0000000b R_386_PC32 puts"));
    CHECK(strstr(txt.p, "reloc .data 00000000 R_386_32 main"));
    CHECK(strstr(txt.p, "reloc .data 00000004 R_386_32 section .text"));
    tc_buf_free(&out);
    tc_buf_free(&txt);
    CHECK(tc_alloc_live == 0);
}

/* What an object without debug information has no place for is read and dropped. The object's STT_FILE symbols
   are .file's, in order, and the name the caller gave the text is in no byte of the object. */
static void test_dropped(void) {
    static const char with[] =
        "\t.file 1 \"debug.c\"\n\t.text\n\t.cfi_startproc\nf:\tpushl %ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5, -8\n"
        "\tret\n\t.cfi_endproc\n\t.ident \"GCC: (Debian 12.2.0-14) 12.2.0\"\n\t.code32\n\t.att_syntax\n"
        "\t.note anything, at all\n";
    static const char without[] = "\n\t.text\n\nf:\tpushl %ebp\n\n\n\tret\n";
    struct tc_buf a, b, txt;
    struct tc_diag d;
    struct as_opts o;
    struct said k;
    long before;
    int i;

    tc_buf_init(&a);
    tc_buf_init(&b);
    tc_buf_init(&txt);
    CHECK(run_s(with, &a, &k) == 0 && !k.n);
    CHECK(run_s(without, &b, &k) == 0 && !k.n);
    CHECK(a.len == b.len && !memcmp(a.p, b.p, a.len));
    memset(&d, 0, sizeof(d));
    o.name = NULL;
    a.len = 0;
    CHECK(run_as(&o, without, strlen(without), &a, &k) == 0 && a.len == b.len && !memcmp(a.p, b.p, a.len));
    o.name = "/some/where/else.s";
    a.len = 0;
    CHECK(run_as(&o, without, strlen(without), &a, &k) == 0 && a.len == b.len && !memcmp(a.p, b.p, a.len));
    a.len = 0;
    CHECK(run_as(NULL, without, strlen(without), &a, &k) == 0 && a.len == b.len && !memcmp(a.p, b.p, a.len));
    a.len = 0;
    CHECK(as_run(NULL, NULL, 0, &a, &d) == 0 && a.len > 52 && !d.errors);
    a.len = 0;
    CHECK(run_s("l0:\tnop\n\t.file \"a.c\"\nf:\tret\nl1:\tcall l2\n\t.file \"dir/b c.c\"\nl2:\n\t.globl f\n", &a, &k) == 0 && !k.n);
    CHECK(dump((const unsigned char *)a.p, a.len, &txt) == 0 && !tc_buf_terminate(&txt));
    CHECK(strstr(txt.p, "symbol 0001 a.c LOCAL FILE vis=0 ABS 00000000 0\nsymbol 0002 l0 LOCAL")); /* the first: in front */
    CHECK(strstr(txt.p, "symbol 0003 l1 LOCAL NOTYPE vis=0 .text 00000002 0\nsymbol 0004 l2 LOCAL NOTYPE vis=0 .text 00000007 0\n"
                        "symbol 0005 dir/b c.c LOCAL FILE vis=0 ABS 00000000 0\nsymbol 0006 f GLOBAL"));      /* a later one: where it stood */
    CHECK(strstr(txt.p, "symtab locals-first=yes"));
    CHECK(a.len > b.len);

    /* an escape that is none in .file's name is the character, as in GNU as, and said; the debug form is dropped */
    a.len = txt.len = 0;
    CHECK(run_s("\t.file \"a\\qb.c\"\n\t.file \"t\\tab\\\\back\\\"q\\101.c\"\n\t.file 2 \"dbg\\q.c\"\n", &a, &k) == 0);
    CHECK(k.warnings == 1 && !k.errors && strstr(k.all, "t.s:1: `\\q' is not an escape: taken as `q'"));
    CHECK(dump((const unsigned char *)a.p, a.len, &txt) == 0 && !tc_buf_terminate(&txt));
    CHECK(strstr(txt.p, "symbol 0001 aqb.c LOCAL FILE vis=0 ABS 00000000 0\nsymbol 0002 t\tab\\back\"qA.c LOCAL FILE") &&
          !strstr(txt.p, "dbg"));

    /* .note.GNU-stack is a mark, not a note: PROGBITS without flags, written though empty; other .note* are notes */
    a.len = txt.len = 0;
    CHECK(run_s("\t.section .note.GNU-stack\n\t.section .note.other\n", &a, &k) == 0 && !k.n);
    CHECK(dump((const unsigned char *)a.p, a.len, &txt) == 0 && !tc_buf_terminate(&txt));
    CHECK(strstr(txt.p, "section .note.GNU-stack type=1 flags= align=1 entsize=0 size=0\n"));
    CHECK(strstr(txt.p, "section .note.other type=7 flags= align=1 entsize=0 size=0\n"));

    /* a name set again stands where it first stood, among locals and among globals */
    a.len = txt.len = 0;
    CHECK(run_s("x = 1\nfoo:\n\tnop\n\t.long x\nx = 2\n\t.long x\n\t.globl g1, g2\ng1 = .\ng2:\n\t.long g1\ng1 = .\n", &a, &k) == 0);
    CHECK(dump((const unsigned char *)a.p, a.len, &txt) == 0 && !tc_buf_terminate(&txt));
    CHECK(strstr(txt.p, "symbol 0001 x LOCAL NOTYPE vis=0 ABS 00000002 0\nsymbol 0002 foo LOCAL NOTYPE vis=0 .text 00000000 0\n"
                        "symbol 0003 g1 GLOBAL NOTYPE vis=0 .text 0000000d 0\nsymbol 0004 g2 GLOBAL NOTYPE vis=0 .text 00000009 0\n"));

    /* Setting a name again costs a symbol only when something holds the value it had: 50000 settings of a number
       that is used at once are one symbol, and the run's allocations do not grow with them. */
    a.len = txt.len = 0;
    for(i = 0; i < 50000; i++) tc_buf_printf(&txt, "x = %d\n\t.byte x & 255\n", i);
    tc_alloc_fail_at = 1000000;
    before = tc_alloc_fail_at;
    CHECK(run(txt.p, txt.len, &a, &k) == 0);
    CHECK(before - tc_alloc_fail_at < 100);
    tc_alloc_fail_at = 0;
    a.len = txt.len = 0;                                /* and when each value is held, each is kept, and right */
    tc_buf_puts(&txt, "\t.data\n");
    for(i = 0; i < 300; i++) tc_buf_printf(&txt, "\t.byte y\ny = %d\n", i & 255);
    CHECK(run(txt.p, txt.len, &a, &k) == 0);
    txt.len = 0;
    CHECK(dump((const unsigned char *)a.p, a.len, &txt) == 0 && !tc_buf_terminate(&txt));
    CHECK(strstr(txt.p, "section .data+00000000 0000010203040506") && strstr(txt.p, "symbol 0001 y LOCAL NOTYPE vis=0 ABS 0000002b 0"));
    tc_buf_free(&a);
    tc_buf_free(&b);
    tc_buf_free(&txt);
    CHECK(tc_alloc_live == 0);
}

static int status_of(const char *text, size_t len, struct said *k) {
    struct tc_buf out;
    int st;

    tc_buf_init(&out);
    st = run(text, len, &out, k);
    tc_buf_free(&out);
    return st;
}

/* the limits, each reached: a message or an object, and never long */
static void test_limits(void) {
    struct tc_buf src, out;
    struct said k;
    int i, st;

    tc_buf_init(&src);
    tc_buf_init(&out);

    tc_buf_puts(&src, ".long ");                         /* parentheses and signs: to the limit, and one more */
    for(i = 0; i < AS_DEPTH_MAX - 1; i++) tc_buf_putc(&src, '(');
    tc_buf_putc(&src, '1');
    for(i = 0; i < AS_DEPTH_MAX - 1; i++) tc_buf_putc(&src, ')');
    tc_buf_putc(&src, '\n');
    CHECK(status_of(src.p, src.len, &k) == 0);
    src.len = 0;
    tc_buf_puts(&src, ".long ");
    for(i = 0; i < 100000; i++) tc_buf_putc(&src, '(');
    CHECK(status_of(src.p, src.len, &k) == 1 && strstr(k.first, "nested too deeply"));
    src.len = 0;
    tc_buf_puts(&src, ".long ");
    for(i = 0; i < 100000; i++) tc_buf_putc(&src, i & 1 ? '~' : '-');
    tc_buf_puts(&src, "1\n");
    CHECK(status_of(src.p, src.len, &k) == 1 && strstr(k.first, "nested too deeply"));

    src.len = 0;                                        /* a chain of .set: at the limit, and past it */
    for(i = 0; i < AS_DEPTH_MAX; i++) tc_buf_printf(&src, ".set s%d, s%d+1\n", i, i + 1);
    tc_buf_printf(&src, "s%d:\n.long s0\n", AS_DEPTH_MAX);
    CHECK(status_of(src.p, src.len, &k) == 0);
    src.len = 0;
    for(i = 0; i < AS_DEPTH_MAX + 5; i++) tc_buf_printf(&src, ".set s%d, s%d+1\n", i, i + 1);
    tc_buf_printf(&src, "s%d:\n.long s0\n", AS_DEPTH_MAX + 5);
    CHECK(status_of(src.p, src.len, &k) == 1 && strstr(k.first, "through more than"));

    src.len = 0;                                        /* numeric labels */
    for(i = 0; i < AS_NUMS_MAX; i++) tc_buf_printf(&src, "%d:\n", i);
    CHECK(status_of(src.p, src.len, &k) == 0);
    tc_buf_printf(&src, "%d:\n", AS_NUMS_MAX);
    CHECK(status_of(src.p, src.len, &k) == 1 && strstr(k.first, "different numeric labels"));

    src.len = 0;                                        /* .pushsection */
    for(i = 0; i < AS_STACK_MAX; i++) tc_buf_puts(&src, ".pushsection .a\n");
    CHECK(status_of(src.p, src.len, &k) == 0);
    tc_buf_puts(&src, ".pushsection .a\n");
    CHECK(status_of(src.p, src.len, &k) == 1 && strstr(k.first, "nested more than"));

    src.len = 0;                                        /* a section may not pass 1 GB: said, with no such allocation */
    tc_buf_puts(&src, ".data\n.skip 0x3fffffff\n.byte 1\n");
    CHECK(status_of(src.p, src.len, &k) == 1 && strstr(k.first, "would pass 1024 MB"));
    CHECK(status_of(".bss\n.skip 0x30000000\n.skip 0x30000000\n", 40, &k) == 1 && strstr(k.first, "would pass"));
    CHECK(status_of(".skip 0x40000000\n", 17, &k) == 1 && strstr(k.first, "a size cannot be"));
    CHECK(status_of(".fill 0x1000000, 2, 1\n", 22, &k) == 1 && strstr(k.first, ".fill of more than"));
    CHECK(status_of(".data\n.skip 0x20000000, 1\n.text\n.skip 0x20000000, 1\n", 52, &k) == 1 &&
          strstr(k.first, "the object would pass"));
    st = run_s(".bss\nbig: .skip 0x3ffffff0\n.comm c, 0x7fffffff\n", &out, &k);     /* a large .bss is no bytes */
    CHECK(st == 0 && out.len < 1000);
    out.len = 0;
    st = run_s(".data\n.byte 1\n.skip 1000000\n.byte 2\n.text\n.p2align 20\nnop\n.p2align 20\n", &out, &k);
    CHECK(st == 0 && out.len > 2000000 && out.len < 2100000);
    out.len = 0;

    src.len = 0;                                        /* more sections than an object may have */
    for(i = 0; i <= AS_SECTIONS_MAX; i++) tc_buf_printf(&src, ".section s%d\n", i);
    CHECK(status_of(src.p, src.len, &k) == 1 && strstr(k.first, "more than 30000 sections"));

    /* Each jump reaches its target only while the next one stays short, so a pass of the layout grows one jump:
       the passes are bounded, the result is right either way. */
    src.len = 0;
    for(i = 0; i < 400; i++) tc_buf_printf(&src, "jmp t%d\n.skip 62\n", i);
    for(i = 0; i < 400; i++) tc_buf_printf(&src, "t%d: nop\n", i);
    st = run(src.p, src.len, &out, &k);
    CHECK(st == 0);
    out.len = 0;

    /* 4000 jumps that each fall short by less than the padding before their target: the careful layout would give
       each a pass of its own, runs out of its steps, and the plain one finishes. Whichever decided, every jump
       must land on its own aligned target. */
    src.len = 0;
    for(i = 0; i < 4000; i++) tc_buf_printf(&src, "jmp t%d\n.skip %d\n.p2align 3\nt%d: ret\n", i, 121 + i % 7, i);
    st = run(src.p, src.len, &out, &k);
    CHECK(st == 0 && out.len > 52 + 40);
    if(st == 0) {
        const unsigned char *o = (const unsigned char *)out.p, *h = o + tc_get32(o + 32) + 40;      /* .text's header */
        const unsigned char *code = o + tc_get32(h + 16);
        unsigned long size = tc_get32(h + 20), p = 0, target;
        int shorts = 0, bad = 0;

        for(i = 0; i < 4000 && !bad; i++) {
            if(p + 5 > size) { bad = 1; break; }
            if(code[p] == 0xEB) { target = p + 2 + code[p + 1]; shorts++; }
            else if(code[p] == 0xE9) target = p + 5 + tc_get32(code + p + 1);
            else { bad = 1; break; }
            if(target >= size || target % 8 || code[target] != 0xC3 || target < p + 2 + 121 || target > p + 5 + 127 + 7)
                bad = 1;
            p = target + 1;
        }
        CHECK(!bad && i == 4000 && p == size && shorts > 1000 && shorts < 4000);
    }
    out.len = 0;

    src.len = 0;                                        /* a long line, a long name, many operands' worth of text */
    tc_buf_puts(&src, "movl $");
    for(i = 0; i < 200000; i++) tc_buf_putc(&src, 'x');
    tc_buf_puts(&src, ", %eax\n");
    CHECK(status_of(src.p, src.len, &k) == 0);
    src.len = 0;
    for(i = 0; i < 200000; i++) tc_buf_putc(&src, 'x');
    CHECK(status_of(src.p, src.len, &k) == 1 && strstr(k.first, "is not an instruction"));

    src.len = 0;                                        /* text with no newline at its end, and with none at all */
    tc_buf_puts(&src, "nop");
    CHECK(status_of(src.p, src.len, &k) == 0);
    CHECK(status_of("", 0, &k) == 0);
    CHECK(status_of("nop\0nop\n", 8, &k) == 1 && strstr(k.first, "NUL byte"));

    tc_buf_free(&src);
    tc_buf_free(&out);
    CHECK(tc_alloc_live == 0);
}

static unsigned long seed = 20261122ul;

static unsigned rnd(void) {
    seed = (seed * 1103515245ul + 12345ul) & 0xfffffffful;
    return (unsigned)(seed >> 8);
}

/* Text cut and damaged: any status but a crash, and nothing left allocated. The sanitizers watch on the Mac. */
static void test_damage(int rounds) {
    static const char *const nasty[] = {
        "(", ")", ",", "$", "%", "*", "'", "\"", "\\", ":", ";", "#", "/*", "*/", "=", "-", "+", "<<", ">>", "~", ".",
        "0x", "0b", "1f", "9b", "(%", ",%eax,", "%st(", ".L", "@", "\n", "\t", " ", ".section ", ".set ", ".comm ",
        ".align ", ".skip ", "jmp ", "rep ", ".long ", "%eax", "0xffffffffffffffff", "99999999999999999999", ".-.",
        ".string \"", ".p2align 20\n", ".fill 99999,8,", ".size x, .-x\n", "x = y\n", "y = x\n", "1:", ".text\n", ".bss\n"
    };
    struct tc_buf src, base;
    struct said k;
    char path[300];
    size_t n, at, cut;
    int i, j, st, ok = 0, bad = 0;

    tc_buf_init(&base);
    tc_buf_init(&src);
    for(i = 0; i < 5; i++) {                            /* the hand-written corpus, and instructions of every form */
        static const char *const names[] = { "syntax", "sections", "relax", "assign", "forms" };

        snprintf(path, sizeof(path), "%s/%s.s", corpus_dir, names[i]);
        load(path, &base);
        if(base.len > 70000) base.len = 70000;
    }
    tc_buf_puts(&base, small);
    for(i = 0; i < rounds; i++) {
        src.len = 0;
        at = rnd() % base.len;
        n = 100 + rnd() % 1500;
        if(n > base.len - at) n = base.len - at;
        while(at && base.p[at - 1] != '\n') at--;       /* from a line's start, so that most of it means something */
        tc_buf_put(&src, base.p + at, n);
        for(j = rnd() % 3; j >= 0; j--) {
            at = rnd() % (src.len + 1);
            switch(rnd() % 4) {
            case 0:                                     /* a byte changed */
                if(src.len) src.p[at % src.len] = (char)rnd();
                break;
            case 1: {                                   /* something nasty put in */
                const char *s = nasty[rnd() % (sizeof(nasty) / sizeof(nasty[0]))];
                size_t m = strlen(s);

                if(tc_buf_reserve(&src, m)) break;
                memmove(src.p + at + m, src.p + at, src.len - at);
                memcpy(src.p + at, s, m);
                src.len += m;
                break;
            }
            case 2:                                     /* a piece taken out */
                cut = rnd() % 40;
                if(at + cut > src.len) cut = src.len - at;
                memmove(src.p + at, src.p + at + cut, src.len - at - cut);
                src.len -= cut;
                break;
            default:                                    /* cut short */
                if(rnd() % 4 == 0) src.len = at;
                break;
            }
        }
        st = status_of(src.p ? src.p : "", src.len, &k);        /* run() hands it over in a block of its exact size */
        if(st == 0) ok++;
        else if(st == 1 && k.errors) bad++;
        else {
            failures++;
            printf("FAIL damage round %d: status %d, %d errors\n", i, st, k.errors);
        }
        if(tc_alloc_live != 2) {
            failures++;
            printf("FAIL damage round %d: %ld blocks left\n", i, tc_alloc_live - 2);
            tc_alloc_live = 2;
        }
    }
    checks += rounds;
    CHECK(bad > rounds / 4 && ok > rounds / 50);
    tc_buf_free(&src);
    tc_buf_free(&base);
    CHECK(tc_alloc_live == 0);
    printf("test_as: %d damaged texts: %d refused, %d assembled\n", rounds, bad, ok);
}

/* --- the tool's other uses ---------------------------------------------------------------- */

static int cmd_dump(const char *path, int assemble) {
    struct tc_buf in, obj, txt;
    struct tc_diag d;
    struct as_opts o;
    int st = 0;

    tc_buf_init(&in);
    tc_buf_init(&obj);
    tc_buf_init(&txt);
    if(load(path, &in)) { fprintf(stderr, "test_as: cannot read %s\n", path); return 2; }
    if(assemble) {
        tc_diag_stderr(&d, "test_as");
        o.name = path;
        st = as_run(&o, in.p ? in.p : "", in.len, &obj, &d);
    }
    if(!st) {
        st = dump((const unsigned char *)(assemble ? obj.p : in.p), assemble ? obj.len : in.len, &txt) ? 1 : 0;
        fwrite(txt.p, 1, txt.len, st ? stderr : stdout);
    }
    tc_buf_free(&in);
    tc_buf_free(&obj);
    tc_buf_free(&txt);
    return st;
}

static int cmd_each(const char *path) {
    struct tc_buf in, src, out;
    struct said k;
    size_t pre = 0, i, start;

    tc_buf_init(&in);
    tc_buf_init(&src);
    tc_buf_init(&out);
    if(load(path, &in)) { fprintf(stderr, "test_as: cannot read %s\n", path); return 2; }
    for(i = 0; i + 4 < in.len; i++)
        if((i == 0 || in.p[i - 1] == '\n') && !memcmp(in.p + i, "#---", 4)) { pre = i; break; }
    for(i = 0; i < in.len; i = start) {
        for(start = i; start < in.len && in.p[start] != '\n'; start++) ;
        if(start < in.len) start++;
        if(i < pre || (i == pre && pre)) { puts("A"); continue; }
        src.len = out.len = 0;
        tc_buf_put(&src, in.p, pre);
        tc_buf_put(&src, in.p + i, start - i);
        if(run(src.p, src.len, &out, &k) == 0) puts("A");
        else printf("R %s\n", k.first);
    }
    tc_buf_free(&in);
    tc_buf_free(&src);
    tc_buf_free(&out);
    return 0;
}

int main(int argc, char **argv) {
    int rounds = 3000;

    if(argc == 3 && !strcmp(argv[1], "--dump")) return cmd_dump(argv[2], 0);
    if(argc == 3 && !strcmp(argv[1], "--asm")) return cmd_dump(argv[2], 1);
    if(argc == 3 && !strcmp(argv[1], "--each")) return cmd_each(argv[2]);
    if(argc == 2 && !strcmp(argv[1], "long")) rounds *= 10;
    else if(argc != 1) { fprintf(stderr, "usage: test_as [long | --dump F.o | --asm F.s | --each F.s]\n"); return 2; }
    test_table();
    test_bytes();
    test_errors();
    test_elf();
    test_dropped();
    test_twice();
    test_memory();
    test_index();
    test_limits();
    test_corpus();
    test_damage(rounds);
    printf("test_as: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
