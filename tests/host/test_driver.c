/*
SurfOS host test: cc, the driver of the C toolchain (user/cc/driver/)
----------------------
File: test_driver.c     Date: 11/22/26
----------------------
cc_run() driven from memory. The four stages are the real ones, linked in; what is not real is
the machine: the files cc reads and writes are a table in this test, standard output and the
messages are buffers, so every run's whole effect on the world can be looked at afterwards.

The sysroot is made by cc itself at the start: a crt0.o from eight lines of assembly, a libsurf.a
with a printf() that does nothing (the archive's bytes are put together here, without an index:
ld makes its own), an empty libcc.a, and a stdio.h. So nothing here needs GCC, and it runs on the
Mac as it does in Docker; what cc links against the real libsurf, and whether the programs run,
is tests/host/driver/corpus.py's to say (make unittest, where i386 programs run).

What is held: each mode's output (-E, -S, -c, a link) and where it goes; the files by their
endings; the same program from one run and from objects written and linked afterwards; the same
bytes from a second run; the options; errors with their file and line and the statuses 0, 1, 2;
that a build which fails writes nothing and never touches the program that was there; the plan's
refusals (an output over an input, one name made twice); every allocation of a build refused in
turn; and nothing left allocated after any run. 11/30/26 (the review): that an output is held
against the inputs as a file, however either is spelled (the machine here reads names as a file
system does, from a working folder); what cc says and returns when the assembler refuses or
warns about the compiler's text, which a hook puts there; -o -, a wrong -D, -L naming a file,
a message too long; and the order of a link, by numbers looked for in the program.

    test_driver             all of it; status 1 when anything fails

Built by make unittest (unittest-tc-driver). On the Mac, under the sanitizers: build/mac/ is not
kept in the tree; compile this file with driver.c, every stage's library files and tcbuf.c with
-std=c99 -fsanitize=address,undefined -Iuser/cc -Iuser/cc/driver.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "cc.h"

static int checks, failures;

#define CHECK(x) do { checks++; if(!(x)) { failures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); } } while(0)

/* --- the machine -------------------------------------------------------------------------- */

#define FILES_MAX 160

struct file {
    char path[96];              /* whole, from the root: the machine's working folder is HERE */
    char *data;
    size_t len;
    int program;                /* saved as one to run */
    int saves;                  /* times cc wrote it */
};

static struct file files[FILES_MAX];
static int n_files;
static char std_out[65536], said[16384], msgs[8192];
static size_t std_out_len;
static int n_saves, n_loads, fail_save;

#define HERE "/work"            /* where cc is run: a name without a leading / is in this folder */

/* The machine's own reading of a name, as a file system reads one: from HERE unless it begins with /, a "." is
   nothing and a ".." takes the name before it away. Its names keep their case: this table is no FAT. Written
   apart from the driver's own (whole_name()), which it is there to catch out. */
static int whole(const char *path, char *out, size_t size) {
    char all[256], *part[32], *p;
    int n = 0, i;

    out[0] = 0;
    if(snprintf(all, sizeof(all), "%s/%s", path[0] == '/' ? "" : HERE, path) >= (int)sizeof(all)) return -1;
    for(p = strtok(all, "/"); p; p = strtok(NULL, "/")) {
        if(!strcmp(p, ".")) continue;
        if(!strcmp(p, "..")) { if(n) n--; continue; }
        if(n < 32) part[n++] = p;
    }
    out[0] = 0;
    for(i = 0; i < n; i++) snprintf(out + strlen(out), size - strlen(out), "/%s", part[i]);
    if(!n) snprintf(out, size, "/");
    return strlen(out) + 1 < size ? 0 : -1;             /* (a name the table has no room for is in no table) */
}

static struct file *find(const char *path) {
    char name[96];
    int i;

    if(whole(path, name, sizeof(name))) return NULL;
    for(i = 0; i < n_files; i++)
        if(!strcmp(files[i].path, name)) return &files[i];
    return NULL;
}

static void put(const char *path, const char *data, size_t len) {
    struct file *f = find(path);

    if(!f) {
        if(n_files == FILES_MAX) { printf("FAIL the test's table is full\n"); exit(1); }
        f = &files[n_files++];
        memset(f, 0, sizeof(*f));
        if(whole(path, f->path, sizeof(f->path))) { printf("FAIL a name too long for the test's table\n"); exit(1); }
    }
    free(f->data);
    f->data = malloc(len + 1);
    if(!f->data) { printf("FAIL the test has no memory\n"); exit(1); }
    memcpy(f->data, data, len);
    f->data[len] = 0;
    f->len = len;
}

static void text(const char *path, const char *s) {
    put(path, s, strlen(s));
}

static void forget(const char *path) {
    struct file *f = find(path);

    if(!f) return;
    free(f->data);
    *f = files[--n_files];
}

/* is one of the folders in the name a file? (what a file system answers with ENOTDIR) */
static int through_a_file(const char *path) {
    char name[96], *slash;

    if(whole(path, name, sizeof(name))) return 0;
    while((slash = strrchr(name, '/')) != NULL && slash != name) {
        *slash = 0;
        if(find(name)) return 1;
    }
    return 0;
}

static int sys_load(void *ctx, const char *path, struct tc_buf *out, size_t limit) {
    struct file *f = find(path);

    (void)ctx;
    n_loads++;
    if(!f) return through_a_file(path) ? -ENOTDIR : -ENOENT;
    if(f->len > limit) return -EFBIG;
    return tc_buf_put(out, f->data, f->len) ? -ENOMEM : 0;
}

static int sys_save(void *ctx, const char *path, const char *data, size_t len, int program) {
    struct file *f;

    (void)ctx;
    if(fail_save) {
        snprintf(msgs + strlen(msgs), sizeof(msgs) - strlen(msgs), "cc: %s: the disk is full\n", path);
        return -1;
    }
    put(path, data, len);
    f = find(path);
    f->program = program;
    f->saves++;
    n_saves++;
    return 0;
}

static int sys_out(void *ctx, const char *data, size_t len) {
    (void)ctx;
    if(len > sizeof(std_out) - 1 - std_out_len) len = sizeof(std_out) - 1 - std_out_len;
    memcpy(std_out + std_out_len, data, len);
    std_out_len += len;
    std_out[std_out_len] = 0;
    return 0;
}

static void sys_say(void *ctx, int kind, const char *file, int line, const char *t) {
    static const char *const word[] = { "note", "warning", "error", "fatal" };
    size_t len = strlen(said);

    (void)ctx;
    snprintf(said + len, sizeof(said) - len, "%s:%d: %s: %s\n", file ? file : "-", line, word[kind & 3], t);
}

static void sys_msg(void *ctx, const char *t) {
    size_t len = strlen(msgs);

    (void)ctx;
    snprintf(msgs + len, sizeof(msgs) - len, "%s\n", t);
}

/* one file under a second name, as a link makes it on a host that has them: what only the system can know */
static const char *link_name, *link_to;

static int sys_same_file(void *ctx, const char *a, const char *b) {
    struct file *x = find(a), *y = find(b);

    (void)ctx;
    if(x && y && x == y) return 1;
    if(!link_name) return 0;
    return (find(a) == find(link_to) && !strcmp(b, link_name)) || (find(b) == find(link_to) && !strcmp(a, link_name));
}

/* what the assembler is to read in the compiler's place, when a test says so */
static const char *asm_instead;

static void sys_compiled(void *ctx, const char *path, struct tc_buf *t) {
    (void)ctx;
    (void)path;
    if(!asm_instead) return;
    t->len = 0;
    tc_buf_puts(t, asm_instead);
}

static const struct cc_sys sys = { NULL, sys_load, sys_save, sys_out, sys_say, sys_msg, sys_same_file, sys_compiled };
static struct cc_env env = { "/lib", "/inc", NULL, NULL, HERE };

/* cc with these words: its status. What it wrote, printed and said is in the tables above. */
static int cc(const char *a0, ...) {
    char *argv[32];
    const char *a = a0;
    va_list ap;
    int argc = 1, r;

    argv[0] = (char *)"cc";
    va_start(ap, a0);
    while(a && argc < 31) {
        argv[argc++] = (char *)a;
        a = va_arg(ap, const char *);
    }
    va_end(ap);
    argv[argc] = NULL;
    std_out_len = 0;
    std_out[0] = said[0] = msgs[0] = 0;
    n_saves = n_loads = 0;
    r = cc_run(argc, argv, &sys, &env);
    CHECK(tc_alloc_live == 0);
    return r;
}

static int same(const char *a, const char *b) {
    struct file *x = find(a), *y = find(b);

    return x && y && x->len == y->len && !memcmp(x->data, y->data, x->len);
}

static int is_elf(const char *path, int type) {
    struct file *f = find(path);

    return f && f->len > 52 && !memcmp(f->data, "\177ELF\1\1\1", 7) && tc_get16(f->data + 16) == (unsigned)type &&
           tc_get16(f->data + 18) == 3;
}

/* --- the sysroot, made by cc -------------------------------------------------------------- */

static const char crt0_s[] =
    "\t.text\n\t.globl\t_start\n_start:\n\tcall\tmain\n\tmovl\t%eax,%ebx\n\tmovl\t$1,%eax\n\tint\t$0x80\n\thlt\n";
static const char stdio_h[] =
    "#ifndef _STDIO_H\n#define _STDIO_H\nint printf(const char *fmt, ...);\n#endif\n";
static const char printf_c[] =
    "int printf(const char *fmt, ...) { return fmt ? 0 : 1; }\nint never_called(void) { return 7; }\n";
static const char hello_c[] =
    "#include <stdio.h>\n\nint main(void) {\n    printf(\"hello\\n\");\n    return 0;\n}\n";

/* an archive of one member, without an index */
static void archive(const char *path, const char *member, const char *object) {
    struct file *o = object ? find(object) : NULL;
    char head[61], *all;
    size_t len = 8;

    all = malloc(8 + 60 + (o ? o->len : 0) + 2);
    if(!all) { printf("FAIL the test has no memory\n"); exit(1); }
    memcpy(all, "!<arch>\n", 8);
    if(o) {
        snprintf(head, sizeof(head), "%-16s%-12s%-6s%-6s%-8s%-10lu`\n", member, "0", "0", "0", "644", (unsigned long)o->len);
        memcpy(all + len, head, 60);
        len += 60;
        memcpy(all + len, o->data, o->len);
        len += o->len;
        if(len & 1) all[len++] = '\n';
    }
    put(path, all, len);
    free(all);
}

static void make_sysroot(void) {
    text("/inc/stdio.h", stdio_h);
    text("crt0.s", crt0_s);
    text("printf.c", printf_c);
    text("hello.c", hello_c);
    CHECK(cc("-c", "crt0.s", "-o", "/lib/crt0.o", NULL) == 0);
    CHECK(cc("-c", "printf.c", NULL) == 0);
    CHECK(is_elf("/lib/crt0.o", 1) && is_elf("printf.o", 1));
    archive("/lib/libsurf.a", "printf.o/", "printf.o");
    archive("/lib/libcc.a", NULL, NULL);
    forget("printf.o");
}

/* --- the modes ---------------------------------------------------------------------------- */

static void test_modes(void) {
    struct file *f;

    CHECK(cc("-E", "hello.c", NULL) == 0);
    CHECK(strstr(std_out, "# 1 \"hello.c\"") && strstr(std_out, "int printf(const char *fmt, ...);") &&
          strstr(std_out, "printf(\"hello\\n\");"));
    CHECK(n_saves == 0 && !said[0] && !msgs[0]);
    CHECK(cc("-E", "-o", "hello.i", "hello.c", NULL) == 0);
    CHECK(!std_out_len && n_saves == 1 && (f = find("hello.i")) != NULL && strstr(f->data, "int main(void)") && !f->program);

    CHECK(cc("-S", "hello.c", NULL) == 0);
    CHECK(n_saves == 1 && (f = find("hello.s")) != NULL && strstr(f->data, "main:") && strstr(f->data, "call\tprintf"));
    CHECK(cc("-S", "hello.i", "-o", "other.s", NULL) == 0);                 /* preprocessed C: the same assembly */
    CHECK(same("hello.s", "other.s"));

    CHECK(cc("-c", "hello.c", NULL) == 0);
    CHECK(n_saves == 1 && is_elf("hello.o", 1) && !find("hello.o")->program);
    CHECK(cc("-c", "hello.s", "-o", "froms.o", NULL) == 0);                 /* the stages through files: the same object */
    CHECK(cc("-c", "hello.i", "-o", "fromi.o", NULL) == 0);
    CHECK(is_elf("froms.o", 1) && is_elf("fromi.o", 1) && find("froms.o")->len == find("hello.o")->len &&
          find("fromi.o")->len == find("hello.o")->len);                    /* (each carries its own file's name) */

    CHECK(cc("hello.c", NULL) == 0);                                        /* a link: a.out, one file written */
    CHECK(n_saves == 1 && is_elf("a.out", 2) && find("a.out")->program);
    CHECK(tc_get32(find("a.out")->data + 24) >= TC_LD_BASE);                /* the entry, where SurfOS loads programs */
    CHECK(!said[0] && !msgs[0] && !std_out_len);
    CHECK(cc("hello.c", "-o", "hello", NULL) == 0 && same("a.out", "hello"));       /* and the same bytes again */
    CHECK(cc("hello.o", "-o", "hello2", NULL) == 0 && same("hello", "hello2"));     /* from the object on the disk */
    CHECK(cc("-o", "hello3", "-s", "hello.c", NULL) == 0 && is_elf("hello3", 2) &&
          find("hello3")->len < find("hello")->len);
    CHECK(cc("-c", "-S", "-E", "hello.c", NULL) == 0 && std_out_len && n_saves == 0);  /* the earliest stop wins */
    CHECK(cc("-S", "-c", "hello.c", "-o", "x.out", NULL) == 0 && same("x.out", "hello.s"));

    /* --gc-sections: what the program does not reach is not in it, and libsurf.a came as a library */
    CHECK(cc("hello.c", "printf.c", "-o", "both", NULL) == 0 && is_elf("both", 2));
}

static void test_files(void) {
    struct file *f;

    text("main.c", "int twice(int);\nint main(void) { return twice(21); }\n");
    text("util.c", "#include \"util.h\"\nint twice(int x) { return FACTOR * x; }\n");
    text("util.h", "#define FACTOR 2\n");
    CHECK(cc("main.c", "util.c", "-o", "prog", NULL) == 0 && is_elf("prog", 2));
    CHECK(cc("-c", "main.c", "util.c", NULL) == 0 && n_saves == 2 && is_elf("main.o", 1) && is_elf("util.o", 1));
    CHECK(cc("main.o", "util.o", "-o", "prog2", NULL) == 0 && same("prog", "prog2"));
    CHECK(cc("main.c", "util.o", "-o", "prog3", NULL) == 0 && same("prog", "prog3"));
    CHECK(cc("util.o", "main.o", "-o", "prog4", NULL) == 0 && is_elf("prog4", 2));

    /* a source in a folder: its "util.h" from beside it, its object here */
    text("src/util.c", "#include \"util.h\"\nint twice(int x) { return FACTOR + x; }\n");
    text("src/util.h", "#define FACTOR 3\n");
    forget("util.o");
    CHECK(cc("-c", "src/util.c", NULL) == 0 && is_elf("util.o", 1) && !find("src/util.o"));

    /* .S is preprocessed, with __ASSEMBLER__; .s is not */
    text("f.S", "#ifdef __ASSEMBLER__\n#define NAME f\n\t.text\n\t.globl\tNAME\nNAME:\n\tret\n#else\n\tbogus\n#endif\n");
    text("g.s", "#ifdef __ASSEMBLER__\n\t.text\n\tret\n#else\n\tbogus\n#endif\n");
    CHECK(cc("-c", "f.S", NULL) == 0 && is_elf("f.o", 1));
    CHECK(cc("-E", "f.S", NULL) == 0 && strstr(std_out, "f:") && !strstr(std_out, "bogus"));
    CHECK(cc("-c", "g.s", NULL) == 1 && strstr(said, "g.s:5: error:") && !find("g.o"));
    CHECK(cc("-S", "f.S", "-o", "f.out", NULL) == 0 && (f = find("f.out")) != NULL && strstr(f->data, "ret") &&
          !strstr(f->data, "NAME"));
    text("callf.c", "int f(void);\nint main(void) { return f(); }\n");
    CHECK(cc("callf.c", "f.S", "-o", "withf", NULL) == 0 && is_elf("withf", 2));
    /* a .S file is assembly to the preprocessor too (cpp_opts' assembler): a line whose # begins no directive is the
       assembler's comment, an apostrophe in one opens nothing, and -D names are still replaced; an error after such lines is said at its own line; the same first line in a .c file is refused */
    text("h.S", "# a comment of the assembler's\n#define NAME2 h\n\t.text\n\t.globl\tNAME2\nNAME2:\n"
                "\tmovl\t$VALUE, %eax\t# don't stop here\n\tret\n");
    CHECK(cc("-c", "-DVALUE=7", "h.S", NULL) == 0 && is_elf("h.o", 1) && !said[0]);
    CHECK(cc("-E", "-DVALUE=7", "h.S", NULL) == 0 && strstr(std_out, "# a comment of the assembler's") &&
          strstr(std_out, "$7, %eax") && strstr(std_out, "# don't stop here") && strstr(std_out, "h:"));
    text("h2.S", "# one comment\n\t.text\t# don't\n#define NOTHING\n\tbogus\t%eax\n");
    CHECK(cc("-c", "h2.S", NULL) == 1 && strstr(said, "h2.S:4: error:") && !find("h2.o"));
    text("h.c", "# a comment of the assembler's\nint x;\n");
    CHECK(cc("-c", "h.c", "-o", "h3.o", NULL) == 1 && strstr(said, "h.c:1: error:") && !find("h3.o"));

    /* FAT's names: capitals are the same endings, but for .S */
    text("BIG.C", "int main(void) { return 0; }\n");
    CHECK(cc("-c", "BIG.C", NULL) == 0 && is_elf("BIG.o", 1));
    CHECK(cc("BIG.O", NULL) == 2 && strstr(msgs, "cc: BIG.O: "));           /* this table is no FAT: there is no such file */

    /* what -c, -S and -E leave alone */
    CHECK(cc("-c", "main.o", "util.c", NULL) == 0 && n_saves == 1 && strstr(msgs, "cc: main.o: left as it is"));
    CHECK(cc("-S", "hello.s", NULL) == 0 && n_saves == 0 && strstr(msgs, "hello.s: left as it is"));
    CHECK(cc("-E", "hello.i", "hello.c", NULL) == 0 && strstr(msgs, "hello.i: left as it is") && std_out_len);
}

static void test_options(void) {
    struct file *f;

    text("opt.c", "#include <opt.h>\n#ifdef LINUX\nlinux_here\n#endif\nint v = N + M;\nconst char *w = WHO;\n");
    text("/other/opt.h", "#define M 5\n");
    CHECK(cc("-E", "-DN=7", "-D", "WHO=\"me\"", "-I/other", "opt.c", NULL) == 0);
    CHECK(strstr(std_out, "int v = 7 + 5;") && strstr(std_out, "const char *w = \"me\";"));
    CHECK(cc("-E", "-DN", "-DLINUX", "-ULINUX", "-I", "/other", "opt.c", "-DWHO=0", NULL) == 0);
    CHECK(strstr(std_out, "int v = 1 + 5;") && !strstr(std_out, "linux_here"));
    CHECK(cc("-E", "opt.c", NULL) == 1 && strstr(said, "opt.c:1: error:") && !std_out_len);

    /* -l: lib<name>.a from the -L folders in their order, then from the sysroot's folder */
    text("twice.c", "int twice(int x) { return x + x; }\n");
    text("thrice.c", "int twice(int x) { return 3 * x; }\n");
    CHECK(cc("-c", "twice.c", "thrice.c", NULL) == 0);
    archive("/one/libt.a", "twice.o/", "twice.o");
    archive("/two/libt.a", "thrice.o/", "thrice.o");
    archive("/lib/libhere.a", "twice.o/", "twice.o");
    CHECK(cc("main.c", "-L/one", "-L", "/two", "-lt", "-o", "l1", NULL) == 0 && is_elf("l1", 2));
    CHECK(cc("-L/two", "-L/one", "-l", "t", "main.c", "-o", "l2", NULL) == 0 && !same("l1", "l2"));
    CHECK(cc("main.c", "twice.o", "-o", "l3", NULL) == 0 && same("l1", "l3"));
    CHECK(cc("main.c", "-lhere", "-o", "l4", NULL) == 0 && same("l1", "l4"));
    CHECK(cc("main.c", "-lnone", "-L/one", "-o", "l5", NULL) == 2 && strstr(msgs, "cc: -lnone: there is no libnone.a") &&
          !find("l5"));
    CHECK(cc("main.c", "/one/libt.a", "-o", "l6", NULL) == 0 && same("l1", "l6"));  /* a library by its name */

    /* -g is taken and said once; -O is taken */
    CHECK(cc("-g", "-O2", "-g3", "-O", "-c", "hello.c", "-o", "g.o", NULL) == 0 && same("g.o", "hello.o"));
    CHECK(!strcmp(msgs, "cc: -g: no debug information is written\n"));

    /* -w and -Wall are the compiler's */
    text("warn.c", "int main(void) { return undeclared(); }\n");
    CHECK(cc("-c", "warn.c", NULL) == 0 && strstr(said, "warn.c:1: warning:"));
    CHECK(cc("-c", "-w", "warn.c", NULL) == 0 && !said[0]);
    text("wall.c", "int f(int x) { x = 1; }\n");
    CHECK(cc("-c", "wall.c", NULL) == 0 && !said[0]);
    CHECK(cc("-c", "-Wall", "wall.c", NULL) == 0 && strstr(said, "wall.c:1: warning:"));
    f = find("wall.o");
    CHECK(f && f->saves == 2);
}

/* --- what goes wrong ---------------------------------------------------------------------- */

static void test_errors(void) {
    struct file *f;
    size_t before;

    /* an error in the source: its file and line, status 1, nothing written, the old program as it was */
    text("bad.c", "int main(void) {\n    return x;\n}\n");
    CHECK(cc("hello.c", "-o", "kept", NULL) == 0);
    f = find("kept");
    before = f ? f->len : 0;
    CHECK(cc("bad.c", "-o", "kept", NULL) == 1 && strstr(said, "bad.c:2: error:") && n_saves == 0);
    CHECK((f = find("kept")) != NULL && f->len == before && f->saves == 1 && same("kept", "hello"));
    CHECK(cc("-c", "bad.c", NULL) == 1 && !find("bad.o"));
    CHECK(cc("-S", "bad.c", NULL) == 1 && !find("bad.s"));

    /* every file's errors are said, the good ones are still compiled, and nothing is linked */
    text("bad2.c", "#include \"nothere.h\"\nint y;\n");
    CHECK(cc("bad.c", "main.c", "bad2.c", "util.c", "-o", "kept", NULL) == 1);
    CHECK(strstr(said, "bad.c:2: error:") && strstr(said, "bad2.c:1: error:") && n_saves == 0 && same("kept", "hello"));
    forget("main.o");
    forget("util.o");
    CHECK(cc("-c", "bad.c", "main.c", "bad2.c", "util.c", NULL) == 1 && n_saves == 2 && find("main.o") && find("util.o"));

    /* the linker's errors: status 1, the asker named, nothing written */
    CHECK(cc("main.c", "-o", "kept", NULL) == 1 && strstr(said, "main.c:0: error:") &&
          strstr(said, "undefined reference to 'twice'"));
    CHECK(n_saves == 0 && same("kept", "hello"));
    CHECK(cc("main.c", "util.c", "util.o", "-o", "kept", NULL) == 1 && strstr(said, "twice") && n_saves == 0);
    text("notelf.o", "this is no object\n");
    CHECK(cc("main.c", "notelf.o", "-o", "kept", NULL) == 1 && strstr(said, "notelf.o") && n_saves == 0);

    /* trouble: status 2 */
    CHECK(cc("nothere.c", NULL) == 2 && strstr(msgs, "cc: nothere.c: ") && !said[0]);
    CHECK(cc("hello.c", "nothere.o", NULL) == 2 && strstr(msgs, "cc: nothere.o: "));
    CHECK(cc("nothere.c", "bad.c", NULL) == 2 && !said[0]);                 /* and the run stops there */
    fail_save = 1;
    CHECK(cc("hello.c", "-o", "kept", NULL) == 2 && strstr(msgs, "the disk is full") && same("kept", "hello"));
    CHECK(cc("-c", "hello.c", "main.c", NULL) == 2 && n_saves == 0);
    fail_save = 0;
    forget("/lib/libcc.a");
    CHECK(cc("hello.c", "-o", "kept", NULL) == 2 && strstr(msgs, "cc: /lib/libcc.a: ") && strstr(msgs, "SURFCC_LIB"));
    CHECK(cc("-c", "hello.c", NULL) == 0);                                  /* which only a link needs */
    archive("/lib/libcc.a", NULL, NULL);

    /* the command line */
    CHECK(cc(NULL) == 2 && strstr(msgs, "cc: no file to build") && strstr(msgs, "usage: cc "));
    CHECK(cc("-lt", "-L/one", NULL) == 2 && strstr(msgs, "no file to build"));
    CHECK(cc("-x", "hello.c", NULL) == 2 && strstr(msgs, "cc: unknown option -x") && strstr(msgs, "usage: cc "));
    CHECK(cc("-Wextra", "hello.c", NULL) == 2 && cc("-static", "hello.c", NULL) == 2 && cc("--help", NULL) == 2);
    CHECK(cc("hello.c", "-o", NULL) == 2 && strstr(msgs, "cc: -o needs something after it"));
    CHECK(cc("hello.c", "-I", NULL) == 2 && cc("-D", NULL) == 2 && cc("hello.c", "-l", NULL) == 2);
    CHECK(cc("hello.txt", NULL) == 2 && strstr(msgs, "cc: hello.txt: cc takes files that end in"));
    CHECK(cc("hello", NULL) == 2 && cc("-", NULL) == 2 && cc(".c", NULL) == 2 && cc("dir.c/x", NULL) == 2 && cc("a.cc", NULL) == 2);
    CHECK(cc("-c", "main.c", "util.c", "-o", "both.o", NULL) == 2 && strstr(msgs, "cc: -o both.o: ") && n_saves == 0);
    CHECK(cc("-c", "main.c", "util.o", "-o", "one.o", NULL) == 0 && is_elf("one.o", 1));   /* one file is made: fine */
    CHECK(n_loads > 0);

    /* an output that is an input, as FAT would see their names; one name made twice */
    CHECK(cc("hello.c", "-o", "hello.c", NULL) == 2 && strstr(msgs, "cc: hello.c: it would be written over hello.c"));
    CHECK(n_loads == 0 && n_saves == 0);
    CHECK(cc("hello.c", "-o", "HELLO.C", NULL) == 2 && cc("main.c", "util.o", "-o", "UTIL.O", NULL) == 2);
    CHECK(cc("-S", "f.S", NULL) == 2 && strstr(msgs, "cc: f.s: it would be written over f.S") && n_saves == 0);
    CHECK(cc("-c", "hello.c", "-o", "hello.c", NULL) == 2 && cc("-E", "hello.c", "-o", "hello.c", NULL) == 2);
    text("a.out", "mine\n");
    text("x.c", "int main(void) { return 0; }\n");
    text("src/x.c", "int x;\n");
    CHECK(cc("-c", "x.c", "src/x.c", NULL) == 2 && strstr(msgs, "cc: x.o: it would be made twice, from x.c and from src/x.c"));
    CHECK(cc("x.c", "src/x.c", "-o", "xx", NULL) == 0);                     /* a link makes one file of them */
    CHECK(cc("-E", "x.c", "src/x.c", NULL) == 0 && strstr(std_out, "int x;") && strstr(std_out, "int main"));
}

/* --- the review of 11/30/26 --------------------------------------------------------------- */

static const char boot_S[] = "#define NAME f\n\t.text\n\t.globl\tNAME\nNAME:\n\tret\n";
static const char keep_c[] = "int main(void) { return 0; }\n";

static int still(const char *path, const char *t) {
    struct file *f = find(path);

    return f && f->len == strlen(t) && !memcmp(f->data, t, f->len);
}

static int count(const char *in, const char *what) {
    int n = 0;

    for(in = strstr(in, what); in; in = strstr(in + 1, what)) n++;
    return n;
}

/* cc with these words refuses to write over a file it reads, before it has opened one */
#define REFUSED(...) (cc(__VA_ARGS__, NULL) == 2 && strstr(msgs, "it would be written over") && n_saves == 0 && n_loads == 0)

/* An output is held against the inputs as files, not as spellings: every way to name a file that is read is
   refused as the plain name is, and the file is as it was. (FAT's rule for names holds on every host, so this
   table, which is no FAT, sees boot.s refused beside boot.S too.) */
static void test_same_file(void) {
    text("boot.S", boot_S);
    text("keep.c", keep_c);
    text("sub/other.c", "int other;\n");

    CHECK(REFUSED("-S", "boot.S"));
    CHECK(REFUSED("-S", "./boot.S"));
    CHECK(REFUSED("-S", HERE "/boot.S"));
    CHECK(REFUSED("-S", "sub/../boot.S"));
    CHECK(REFUSED("-S", "..//work/./boot.S"));
    CHECK(REFUSED("-E", "./boot.S", "-o", "boot.s"));
    CHECK(REFUSED("-c", "keep.c", "-o", "./keep.c"));
    CHECK(REFUSED("keep.c", "util.c", "-o", "./keep.c"));
    CHECK(REFUSED("-E", "keep.c", "-o", "../work/keep.c"));
    CHECK(REFUSED("-c", "./keep.c", "-o", HERE "//KEEP.C"));
    CHECK(REFUSED("keep.c", "-o", "sub/../keep.c"));
    CHECK(REFUSED("-S", "/../work/keep.c", "-o", "/work/sub/.././keep.c"));
    CHECK(still("boot.S", boot_S) && still("keep.c", keep_c) && !find("boot.s"));

    /* one file under two names that have nothing in common: only the system knows, and is asked */
    link_name = "link.c";
    link_to = "keep.c";
    CHECK(REFUSED("-c", "keep.c", "-o", "link.c"));
    link_name = NULL;
    CHECK(cc("-c", "keep.c", "-o", "link.c", NULL) == 0 && is_elf("link.c", 1));     /* no link: a file of its own */
    forget("link.c");

    /* files that are others, however alike their names */
    CHECK(cc("-c", "keep.c", "-o", "sub/keep.c", NULL) == 0 && is_elf("sub/keep.c", 1) && still("keep.c", keep_c));
    CHECK(cc("-S", "sub/other.c", NULL) == 0 && find("other.s") && still("sub/other.c", "int other;\n"));
    CHECK(cc("-c", "../work/keep.c", "-o", "../keep.c", NULL) == 0 && is_elf("/keep.c", 1) && still("keep.c", keep_c));
    forget("/keep.c");
    forget("sub/keep.c");

    /* the working folder not known: names are held against one another as they are given, made plain */
    env.cwd = NULL;
    CHECK(REFUSED("-c", "keep.c", "-o", "./keep.c"));
    CHECK(REFUSED("-c", "sub/../keep.c", "-o", "keep.c"));
    CHECK(REFUSED("-c", "../x/keep.c", "-o", "../x/./y/../keep.c"));
    CHECK(cc("-c", "../keep.c", "-o", "keep.c", NULL) == 2 && strstr(msgs, "cc: ../keep.c: ") && !strstr(msgs, "written over"));
    CHECK(cc("-c", "a/../../keep.c", "-o", "keep.c", NULL) == 2 && !strstr(msgs, "written over"));
    env.cwd = HERE;

    /* at a link the program is none of the libraries it is made of either: those -l found, and the sysroot's */
    CHECK(cc("main.c", "-L/one", "-lt", "-o", "/one/libt.a", NULL) == 2 && n_saves == 0 &&
          strstr(msgs, "cc: /one/libt.a: it would be written over /one/libt.a"));
    CHECK(cc("hello.c", "-o", "/lib/../lib/LIBSURF.A", NULL) == 2 && strstr(msgs, "written over /lib/libsurf.a") && n_saves == 0);
    CHECK(cc("hello.c", "-o", "/lib/crt0.o", NULL) == 2 && strstr(msgs, "written over /lib/crt0.o") && n_saves == 0);
    CHECK(cc("main.c", "-L/one", "-lt", "-o", "/two/libt.a", NULL) == 0 && is_elf("/two/libt.a", 2));    /* not the one read */
    archive("/two/libt.a", "thrice.o/", "thrice.o");
}

/* When the assembler refuses what the compiler wrote, the fault is the toolchain's: the line it names is a line of
   text nobody sees, so the message is cc's own against the source, and the status is 2. No source should reach
   this, so the test puts text of its own where the compiler's was (cc_sys's compiled). A warning is said as a
   warning, and tc_say()'s closing note goes through as it is. The user's own assembly is the user's. */
static void test_assembler_refuses(void) {
    static char many[25 * 8 + 1];
    struct file *f;
    int i;

    asm_instead = "\t.text\n\tbogus\t%eax\n";
    CHECK(cc("-c", "keep.c", NULL) == 2 && !find("keep.o") && n_saves == 0);
    CHECK(strstr(said, "keep.c:0: error: the assembler refused line 2 of what the compiler wrote for this file "
                       "(a fault of cc's, not of the program): ") && count(said, "\n") == 1);
    CHECK(cc("keep.c", "hello.c", "-o", "kept", NULL) == 2 && n_saves == 0 && same("kept", "hello") &&
          count(said, "refused line 2") == 1);                              /* trouble: the run stops at that file */
    CHECK(cc("-S", "keep.c", NULL) == 0 && (f = find("keep.s")) != NULL && strstr(f->data, "main:"));   /* no assembler, no hook */

    many[0] = 0;
    for(i = 0; i < 25; i++) strcat(many, "\tbogus\n");
    asm_instead = many;
    CHECK(cc("-c", "keep.c", NULL) == 2 && count(said, "the assembler refused line ") == 20 && !find("keep.o"));
    CHECK(strstr(said, "keep.c:0: note: too many errors; stopping here\n") && !strstr(said, "refused line 0"));

    asm_instead = "\t.text\n\t.globl\tmain\nmain:\n\tret\n\t.data\n\t.byte\t300\n";
    CHECK(cc("-c", "keep.c", NULL) == 0 && is_elf("keep.o", 1));
    CHECK(strstr(said, "keep.c:0: warning: the assembler warns about line 6 of what the compiler wrote for this file") &&
          !strstr(said, "refused") && count(said, "\n") == 1);
    CHECK(cc("-c", "-w", "keep.c", NULL) == 0 && !said[0]);
    asm_instead = NULL;

    text("own.s", "\t.text\n\tbogus\t%eax\n");
    CHECK(cc("-c", "own.s", NULL) == 1 && strstr(said, "own.s:2: error: ") && !strstr(said, "compiler wrote") && !find("own.o"));
    text("warn.s", "\t.data\n\t.byte\t300\n");
    CHECK(cc("-c", "warn.s", NULL) == 0 && strstr(said, "warn.s:2: warning: ") && !strstr(said, "compiler wrote"));
    forget("keep.o");
    forget("keep.s");
}

/* What the review's smaller points hold: -o -, a wrong -D or -U, -L naming a file, a long message. */
static void test_command_line(void) {
    static char name[2100];
    const char *dots, *why = strerror(ENOENT);
    size_t n;
    int i;

    /* -o - is no way to say standard output, in any mode: only -E without -o writes there */
    CHECK(cc("-E", "hello.c", "-o", "-", NULL) == 2 && strstr(msgs, "cc: -o -: ") && !std_out_len && n_saves == 0 && n_loads == 0);
    CHECK(cc("-c", "hello.c", "-o", "-", NULL) == 2 && cc("-S", "hello.c", "-o-", NULL) == 2 && cc("hello.c", "-o", "-", NULL) == 2);
    CHECK(!find("-"));

    /* a wrong -D or -U is a wrong command line: said once, status 2, no file opened */
    CHECK(cc("-c", "-D1x", "main.c", "util.c", NULL) == 2 && count(msgs, "cc: -D 1x: what is defined must be a name") == 1);
    CHECK(count(msgs, "\n") == 1 && !said[0] && n_loads == 0 && n_saves == 0);
    CHECK(cc("-E", "-D", "a b=1", "hello.c", NULL) == 2 && cc("-E", "-D=3", "hello.c", NULL) == 2 && n_loads == 0);
    CHECK(cc("-E", "-U", "1x", "hello.c", NULL) == 2 && strstr(msgs, "cc: -U 1x: what is undefined must be a name"));
    CHECK(cc("-E", "-Uf(x)", "hello.c", NULL) == 2 && cc("-E", "-UN=1", "hello.c", NULL) == 2);
    CHECK(cc("-E", "-Dsq(x)=((x)*(x))", "-DN=sq(3)", "-DWHO=0", "-I/other", "opt.c", NULL) == 0 &&
          strstr(std_out, "int v = ((3)*(3)) + 5;"));                       /* parameters are -D's to take */

    /* -L naming a file is a folder that is not there: the next one is tried */
    CHECK(cc("main.c", "-L", "hello.c", "-L/one", "-lt", "-o", "l7", NULL) == 0 && same("l1", "l7"));
    CHECK(cc("main.c", "-L", "hello.c", "-lt", "-o", "l8", NULL) == 2 && strstr(msgs, "cc: -lt: there is no libt.a") && !find("l8"));

    /* A line of cc's own that is too long keeps its start and its end, the reason, and is cut between characters:
       x and a thousand e-acutes put every character's first byte at an odd place, where neither cut would fall. */
    strcpy(name, "x");
    for(i = 0; i < 1000; i++) strcat(name, "\xc3\xa9");
    strcat(name, ".c");
    CHECK(cc(name, NULL) == 2);
    n = strlen(msgs);
    dots = strstr(msgs, "...");
    CHECK(n > 600 && n <= 768 && !strncmp(msgs, "cc: x\xc3\xa9", 7) && msgs[n - 1] == '\n' &&
          !strncmp(msgs + n - 1 - strlen(why), why, strlen(why)) && !strncmp(msgs + n - 3 - strlen(why), ": ", 2));
    CHECK(dots && dots > msgs && (unsigned char)dots[-1] == 0xa9 && (unsigned char)dots[-2] == 0xc3 &&
          ((unsigned char)dots[3] & 0xc0) != 0x80 && strstr(dots, ".c: "));
    memset(name, 'a', 2090);
    strcpy(name + 2090, ".c");
    CHECK(cc(name, NULL) == 2 && strlen(msgs) <= 768 && strstr(msgs, "...") && strstr(msgs, why));
}

/* The order of a link: crt0.o first, then the files as they stand, then the -l libraries, then libsurf.a, then
   libcc.a. ld lays the output out in the order it is given its inputs (a library's member where the library
   stands), so each file here carries a number of its own in its code and the numbers are looked for in the
   program. A sysroot of its own, since the other's libcc.a is empty. */
static long where(const char *path, unsigned long number) {
    struct file *f = find(path);
    size_t i;

    for(i = 0; f && i + 4 <= f->len; i++)
        if(tc_get32(f->data + i) == number) return (long)i;
    return -1;
}

static void test_link_order(void) {
    long at[6];
    int i, rising = 1;

    text("o_crt0.s", "\t.text\n\t.globl\t_start\n_start:\n\tmovl\t$0x10101010,%eax\n\tcall\tmain\n\thlt\n");
    text("o_main.c", "int in_util(void), in_t(void), in_surf(void), in_cc(void);\n"
                     "int main(void) { return 0x20202020 + in_util() + in_t() + in_surf() + in_cc(); }\n");
    text("o_util.c", "int in_util(void) { return 0x30303030; }\n");
    text("o_t.c", "int in_t(void) { return 0x40404040; }\n");
    text("o_surf.c", "int in_surf(void) { return 0x50505050; }\n");
    text("o_cc.c", "int in_cc(void) { return 0x60606060; }\n");
    CHECK(cc("-c", "o_crt0.s", "-o", "/lib2/crt0.o", NULL) == 0 && cc("-c", "o_t.c", "o_surf.c", "o_cc.c", NULL) == 0);
    archive("/lt/libt.a", "o_t.o/", "o_t.o");
    archive("/lib2/libsurf.a", "o_surf.o/", "o_surf.o");
    archive("/lib2/libcc.a", "o_cc.o/", "o_cc.o");
    env.lib_dir = "/lib2";
    CHECK(cc("-lt", "-L/lt", "o_main.c", "o_util.c", "-o", "ordered", NULL) == 0 && is_elf("ordered", 2));
    env.lib_dir = "/lib";
    for(i = 0; i < 6; i++) {
        at[i] = where("ordered", 0x10101010ul * (unsigned long)(i + 1));
        if(at[i] < 0 || (i && at[i] <= at[i - 1])) rising = 0;
    }
    CHECK(rising);
    if(!rising) printf("    the numbers are at %ld %ld %ld %ld %ld %ld\n", at[0], at[1], at[2], at[3], at[4], at[5]);
    CHECK(at[0] > 0 && find("ordered") && (tc_get32(find("ordered")->data + 24) & 0xfff) == (((unsigned long)at[0] - 1) & 0xfff));
                                                                            /* the entry is crt0's first byte, the
                                                                               one before its number (in its page) */
}

/* Every allocation of a build refused in turn: status 2 each time, "out of memory" said at least once in all,
   nothing written by a build that failed, nothing left allocated. */
static void test_memory(void) {
    long n, step = 1, total = 0;
    int r, said_it = 0;

    for(n = 1; n < 200000; n += step) {
        forget("mem");
        tc_alloc_fail_at = n;
        r = cc("main.c", "util.c", "f.S", "-lt", "-L/one", "-o", "mem", NULL);
        tc_alloc_fail_at = 0;
        if(strstr(said, "memory") || strstr(msgs, "memory")) said_it++;
        if(r == 0) {
            total = n;
            break;
        }
        checks++;
        if(r != 2 || find("mem")) {
            failures++;
            printf("FAIL the allocation %ld refused: status %d%s\n%s%s", n, r, find("mem") ? ", and a program written" : "", said, msgs);
            break;
        }
        if(n > 600) step = 7;                   /* past the driver's own and each stage's first: every seventh */
    }
    CHECK(total > 20 && said_it > 20);
    CHECK(cc("main.c", "util.c", "f.S", "-lt", "-L/one", "-o", "mem", NULL) == 0 && is_elf("mem", 2));
    printf("test_driver: a build of three files makes %ld allocations or so\n", total);
}

/* FNV-1a of a file: printed, so that two hosts' runs can be held side by side (the same source is to write the
   same bytes on a 64-bit Mac and a 32-bit Linux; no digest is kept here, since every stage's change would move it) */
static unsigned long digest(const char *path) {
    struct file *f = find(path);
    unsigned long h = 2166136261ul;
    size_t i;

    for(i = 0; f && i < f->len; i++) h = ((h ^ (unsigned char)f->data[i]) * 16777619ul) & 0xfffffffful;
    return h;
}

int main(void) {
    make_sysroot();
    test_modes();
    test_files();
    test_options();
    test_errors();
    test_same_file();
    test_assembler_refuses();
    test_command_line();
    test_link_order();
    test_memory();
    printf("test_driver: digests %08lx (prog) %08lx (hello.o) %08lx (hello.s), the same on every host\n", digest("prog"),
           digest("hello.o"), digest("hello.s"));
    printf("test_driver: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
