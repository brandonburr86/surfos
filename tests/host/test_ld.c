/*
SurfOS host test: the linker, the archives and nm's listing (user/cc/ld/)
----------------------
File: test_ld.c Date: 11/22/26
----------------------
link.c, output.c, elfread.c, archive.c and nmlist.c as they are, driven from memory: nothing here
runs a program or needs GNU's tools. What GNU's tools made is kept in tests/host/ld/fix/
(tests/host/ld/mkfix.sh): objects GCC compiled with SurfOS's flags, archives GNU's ar wrote, what
GNU's nm printed, and the programs GNU's ld linked from those objects with user/user.ld. The tests:

  - every program GNU's ld linked, linked again here: the same entry, the same loaded sections at
    the same addresses and the same places in the file with the same bytes, the same program
    headers (their alignment and place in the file too), every symbol at GNU's place (the objects'
    common symbols apart, which GNU orders by its hash table), the local symbols in GNU's order;
    among them a library's member taken for a common symbol when it defines it as data and never
    when it defines a function, a library that stands before the common symbol and gives nothing,
    a name that was weak before a library's member made it common (nine cells and four orders),
    common symbols under --gc-sections, the start file taken from a library, symbols outside
    their sections, an empty aligned .bss both ways GNU lays it out, a hole of whole pages,
    writable code, read-only zeroes, each section header's alignment;
  - the shared symbols in the order the inputs first name them, whatever the entry is called;
  - the same bytes on every host: each output's checksum is a constant below, the same on the
    64-bit Mac and in the 32-bit build of the Docker image;
  - libraries in any order, without an index, in BSD's format, and one of 20000 members that each
    need the one before; weak and common symbols, each rule in both orders, on objects made here
    byte by byte; the relocations' arithmetic; --gc-sections through a chain 20000 sections long;
  - every message: an undefined reference with its object and function, a second definition with
    both places, a relocation that does not fit or that ld does not do, by name; a library's
    damaged member (an error) and its foreign one (a warning); names printed as UTF-8 with every
    control and every byte that is none written out;
  - archives: the bytes ar writes are GNU ar's (ar rcsD), member for member; what it reads, lists,
    deletes and replaces; names that would leave the folder;
  - nm's text against GNU nm's;
  - memory: every allocation of a run refused in turn, and nothing left allocated after any run;
  - files from anywhere: every fixture cut at each length, every field of its headers set to wild
    values, and random damage, through the linker, the archive code and nm.

Built and run by `make unittest` (unittest-tc-ld), from the repository's top. `test_ld long` does
ten times the random damage, and `test_ld long SEED` other damage for each number. The sanitizers
are never part of `make unittest`; on the Mac:

    cc -std=c99 -pedantic -Wall -Wextra -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined \
       -DTC_HOST -Iuser/cc/ld tests/host/test_ld.c user/cc/ld/link.c user/cc/ld/output.c user/cc/ld/elfread.c \
       user/cc/ld/archive.c user/cc/ld/nmlist.c user/cc/tcbuf.c user/cc/tcfile.c -o /tmp/test_ld && /tmp/test_ld long
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ldelf.h"
#include "ar.h"
#include "nm.h"

static int checks, failures;

#define CHECK(x) do { checks++; if(!(x)) { failures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); } } while(0)

#define FIX "tests/host/ld/fix/"

/* --- what the tools say ------------------------------------------------------------------- */

struct said {
    int n;
    size_t len;
    char text[16384];
};

static void keep(void *ctx, int kind, const char *file, int line, const char *text) {
    static const char *const word[] = { "note", "warning", "error", "fatal" };
    struct said *s = ctx;
    int n;

    (void)line;
    s->n++;
    if(s->len >= sizeof(s->text) - 1) return;
    n = snprintf(s->text + s->len, sizeof(s->text) - s->len, "%s: %s: %s\n", file ? file : "ld", word[kind], text);
    if(n > 0) s->len += (size_t)n;
    if(s->len >= sizeof(s->text)) s->len = sizeof(s->text) - 1;
}

static void diag_init(struct tc_diag *d, struct said *s) {
    memset(d, 0, sizeof(*d));
    memset(s, 0, sizeof(*s));
    d->say = keep;
    d->ctx = s;
}

/* --- files -------------------------------------------------------------------------------- */

#define FILES_MAX 192

/* Every file the tools are handed here is in a block of exactly its size, so that a read one byte past a file's
   end is a read past its block, which the sanitizers see. A buffer that grew, or a block with room to spare,
   would hide it. */
static void *exact_copy(const void *p, size_t n) {
    void *q = malloc(n);

    if(n && !q) { printf("FAIL: no memory\n"); exit(1); }
    if(n) memcpy(q, p, n);
    return q;
}

static struct {
    char name[64];
    struct tc_buf b;                            /* p is exact_copy()'s, len and cap the file's length */
} files[FILES_MAX];
static int nfiles;
static long held;                               /* what tc_alloc_live is at rest: nothing */

#define CLEAN() CHECK(tc_alloc_live == held)

/* a fixture, read once and kept until the end */
static const struct tc_buf *fix(const char *name) {
    struct tc_buf b;
    char path[160];
    int i;

    for(i = 0; i < nfiles; i++) if(!strcmp(files[i].name, name)) return &files[i].b;
    if(nfiles == FILES_MAX) { printf("FAIL: too many fixtures\n"); exit(1); }
    snprintf(files[nfiles].name, sizeof(files[nfiles].name), "%s", name);
    snprintf(path, sizeof(path), FIX "%s", name);
    tc_buf_init(&b);
    if(tc_load_file(path, &b, 0)) {
        printf("FAIL: cannot read %s (run from the repository's top)\n", path);
        exit(1);
    }
    files[nfiles].b.p = exact_copy(b.p, b.len);
    files[nfiles].b.len = files[nfiles].b.cap = b.len;
    files[nfiles].b.failed = 0;
    tc_buf_free(&b);
    return &files[nfiles++].b;
}

static void free_files(void) {
    while(nfiles) free(files[--nfiles].b.p);
}

static struct ld_input input_of(const char *name) {
    const struct tc_buf *b = fix(name);
    struct ld_input in;

    in.name = name;
    in.data = b->p;
    in.len = b->len;
    return in;
}

/* the fixtures named in a list ending with NULL, linked: ld_run()'s status */
static int link_names(const struct ld_opts *o, const char *const *names, struct tc_buf *out, struct said *s) {
    struct ld_input in[32];
    struct tc_diag d;
    int n = 0;

    for(; names[n]; n++) in[n] = input_of(names[n]);
    diag_init(&d, s);
    return ld_run(o, in, n, out, &d);
}

static u32 checksum(const void *data, size_t len) {
    const unsigned char *p = data;
    u32 h = 2166136261ul;

    while(len--) h = ((h ^ *p++) * 16777619ul) & U32_MAX;
    return h;
}

/* --- two programs held against each other ------------------------------------------------- */

static const char *sym_section(const struct elf_view *v, const struct elf_sym *s, struct elf_sec *sec) {
    if(s->shndx == SHN_ABS) return "ABS";
    elf_sec(v, s->shndx, sec);
    return sec->name;
}

/* the differences between the program GNU's ld linked and ours, printed; their number */
static int differs(const char *what, const struct tc_buf *gnu, const struct tc_buf *ours, int commons) {
    struct elf_view g, t;
    struct elf_sec a, b;
    struct elf_sym x, y;
    struct tc_diag d;
    struct said s;
    unsigned i, j, gp, tp;
    unsigned char *taken;
    u32 k, m, gsyms = 0, tsyms = 0;
    int bad = 0;

    diag_init(&d, &s);
    if(elf_open(&g, "gnu", gnu->p, gnu->len, &d) || elf_open(&t, "ours", ours->p, ours->len, &d)) {
        printf("  %s: not read: %s", what, s.text);
        return 1;
    }
    if(g.type != ET_EXEC || t.type != ET_EXEC) { printf("  %s: not a program\n", what); bad++; }
    if(g.entry != t.entry) { printf("  %s: entry 0x%lx, GNU's 0x%lx\n", what, t.entry, g.entry); bad++; }

    /* the loaded sections with any size, in order */
    for(i = 1, j = 1;;) {
        for(; i < g.shnum; i++) { elf_sec(&g, i, &a); if((a.flags & SHF_ALLOC) && a.size) break; }
        for(; j < t.shnum; j++) { elf_sec(&t, j, &b); if((b.flags & SHF_ALLOC) && b.size) break; }
        if(i >= g.shnum || j >= t.shnum) {
            if(i < g.shnum) { printf("  %s: GNU has section %s, ours not\n", what, a.name); bad++; }
            if(j < t.shnum) { printf("  %s: ours has section %s, GNU not\n", what, b.name); bad++; }
            break;
        }
        if(strcmp(a.name, b.name) || a.addr != b.addr || (a.size != b.size && !(commons && !strcmp(a.name, ".bss"))) ||
           (a.type == SHT_NOBITS) != (b.type == SHT_NOBITS) || ((a.flags ^ b.flags) & 7)) {
            printf("  %s: section %s at 0x%lx size 0x%lx flags %lx; GNU's %s at 0x%lx size 0x%lx flags %lx\n", what,
                   b.name, b.addr, b.size, b.flags, a.name, a.addr, a.size, a.flags);
            bad++;
        }
        else if(!commons && a.type != SHT_NOBITS && memcmp(g.data + a.offset, t.data + b.offset, a.size)) {
            for(k = 0; g.data[a.offset + k] == t.data[b.offset + k]; k++) ;
            printf("  %s: section %s differs from 0x%lx on\n", what, a.name, a.addr + k);
            bad++;
        }
        if(a.offset != b.offset) {                      /* sh_offset, of a section of zeroes too */
            printf("  %s: section %s is at 0x%lx in the file by its header; GNU's at 0x%lx\n", what, b.name, b.offset, a.offset);
            bad++;
        }
        if(a.align != b.align) {                        /* sh_addralign */
            printf("  %s: section %s is aligned to %lu by its header; GNU's to %lu\n", what, b.name, b.align, a.align);
            bad++;
        }
        i++;
        j++;
    }

    /* the program headers: PT_LOAD's address, sizes, rights, alignment and place in the file */
    gp = tc_get16(g.data + 44);
    tp = tc_get16(t.data + 44);
    for(i = 0, j = 0;;) {
        const unsigned char *p, *q;

        for(; i < gp; i++) if(tc_get32(g.data + tc_get32(g.data + 28) + i * PH_SIZE) == PT_LOAD) break;
        for(; j < tp; j++) if(tc_get32(t.data + tc_get32(t.data + 28) + j * PH_SIZE) == PT_LOAD) break;
        if(i >= gp || j >= tp) {
            if(i < gp || j < tp) { printf("  %s: not the same number of program headers\n", what); bad++; }
            break;
        }
        p = g.data + tc_get32(g.data + 28) + i * PH_SIZE;
        q = t.data + tc_get32(t.data + 28) + j * PH_SIZE;
        if(tc_get32(p + 8) != tc_get32(q + 8) || tc_get32(p + 16) != tc_get32(q + 16) ||
           (tc_get32(p + 20) != tc_get32(q + 20) && !commons) || tc_get32(p + 24) != tc_get32(q + 24)) {
            printf("  %s: program header at 0x%lx (%lx/%lx, %lx); GNU's at 0x%lx (%lx/%lx, %lx)\n", what, tc_get32(q + 8),
                   tc_get32(q + 16), tc_get32(q + 20), tc_get32(q + 24), tc_get32(p + 8), tc_get32(p + 16),
                   tc_get32(p + 20), tc_get32(p + 24));
            bad++;
        }
        if((tc_get32(q + 4) - tc_get32(q + 8)) & 4095) {
            printf("  %s: program header at 0x%lx is at 0x%lx in the file\n", what, tc_get32(q + 8), tc_get32(q + 4));
            bad++;
        }
        if(tc_get32(p + 4) != tc_get32(q + 4) || tc_get32(p + 28) != tc_get32(q + 28)) {       /* p_offset, p_align */
            printf("  %s: program header at 0x%lx: offset 0x%lx aligned 0x%lx; GNU's offset 0x%lx aligned 0x%lx\n", what,
                   tc_get32(q + 8), tc_get32(q + 4), tc_get32(q + 28), tc_get32(p + 4), tc_get32(p + 28));
            bad++;
        }
        i++;
        j++;
    }

    /* every symbol GNU placed is one of ours, and we have no other */
    taken = calloc(t.nsym ? t.nsym : 1, 1);
    for(k = 1; k < g.nsym; k++) {
        const char *gsec;
        int loose;

        elf_sym(&g, k, &x);
        if(x.type > STT_FUNC || x.shndx == SHN_UNDEF) continue;
        gsyms++;
        gsec = sym_section(&g, &x, &a);
        loose = commons && !strcmp(gsec, ".bss");
        for(m = 1; m < t.nsym; m++) {
            if(taken[m]) continue;
            elf_sym(&t, m, &y);
            if(y.type > STT_FUNC || y.shndx == SHN_UNDEF) continue;
            if(strcmp(x.name, y.name) || x.size != y.size || x.type != y.type || x.bind != y.bind) continue;
            if(!loose && x.value != y.value) continue;
            if(strcmp(gsec, sym_section(&t, &y, &b))) continue;
            taken[m] = 1;
            break;
        }
        if(m >= t.nsym) {
            if(bad < 12) printf("  %s: GNU has %s at 0x%lx (size %lu, in %s), ours not\n", what, x.name, x.value, x.size, gsec);
            bad++;
        }
    }
    for(m = 1; m < t.nsym; m++) {
        elf_sym(&t, m, &y);
        if(y.type > STT_FUNC || y.shndx == SHN_UNDEF) continue;
        tsyms++;
        if(!taken[m] && g.nsym) {
            if(bad < 12) printf("  %s: ours has %s at 0x%lx, GNU not\n", what, y.name, y.value);
            bad++;
        }
    }
    free(taken);
    if(g.nsym && gsyms != tsyms) { printf("  %s: %lu symbols, GNU %lu\n", what, tsyms, gsyms); bad++; }
    /* the local symbols come in GNU's order (the shared ones cannot: GNU's order for those is its hash table's) */
    for(k = 1, m = 1; !bad && g.nsym;) {
        for(; k < g.nsym; k++) { elf_sym(&g, k, &x); if(x.bind == STB_LOCAL && x.type <= STT_FUNC && x.shndx != SHN_UNDEF) break; }
        for(; m < t.nsym; m++) { elf_sym(&t, m, &y); if(y.bind == STB_LOCAL && y.type <= STT_FUNC && y.shndx != SHN_UNDEF) break; }
        if(k >= g.nsym || m >= t.nsym) break;
        if(strcmp(x.name, y.name)) {
            printf("  %s: local symbol %lu is %s, GNU's %s\n", what, m, y.name, x.name);
            bad++;
        }
        k++;
        m++;
    }
    return bad;
}

/* --- the programs GNU's ld linked --------------------------------------------------------- */

static const char *const multi[] = { "start.obj", "m_main.obj", "m_util.obj", "m_strong.obj", "m_asm.obj", "liba1.lib",
                                     "liba2.lib", NULL };
static const char *const orphans[] = { "o_start.obj", "o_body.obj", "o_more.obj", NULL };
static const char *const commons_prog[] = { "o_start.obj", "c_body.obj", "c_more.obj", NULL };
static const char *const names_prog[] = { "n_start.obj", NULL };
static const char *const edge_a[] = { "x_a.obj", NULL }, *const edge_b[] = { "x_b.obj", NULL };
static const char *const edge_c[] = { "x_c.obj", NULL }, *const edge_d[] = { "x_d.obj", NULL };
static const char *const edge_e[] = { "x_e.obj", NULL }, *const edge_f[] = { "x_f.obj", NULL };
static const char *const pad_a[] = { "x_pa.obj", "x_z8.obj", NULL }, *const pad_b[] = { "x_pb.obj", "x_z8.obj", NULL };
static const char *const pull_prog[] = { "k_main.obj", "libk.lib", NULL };
static const char *const entry_prog[] = { "k_user.obj", "libstart.lib", NULL };
static const char *const entry_first[] = { "libstart.lib", "k_user.obj", NULL };
static const char *const biased_prog[] = { "b_tab.obj", NULL };
static const char *const com_fn[] = { "q_main.obj", "libfn.lib", NULL };
static const char *const com_kinds[] = { "q_kinds.obj", "libkinds.lib", NULL };
static const char *const lib_early[] = { "q_start.obj", "libdef.lib", "q_tent.obj", NULL };
static const char *const lib_late[] = { "q_start.obj", "q_tent.obj", "libdef.lib", NULL };
static const char *const lib_same[] = { "q_m3.obj", "libdf.lib", NULL };
static const char *const lib_before[] = { "q_m3.obj", "libdef.lib", "libf.lib", NULL };
static const char *const lib_empty[] = { "q_start.obj", "libempty.lib", NULL };
static const char *const gap_prog[] = { "q_gap.obj", NULL }, *const wcode_prog[] = { "q_wx.obj", NULL };
static const char *const rozero_prog[] = { "q_rz.obj", NULL };
static const char *const weak_n1_in[] = { "r_wn.obj", "libw1.lib", NULL };
static const char *const weak_n2_in[] = { "r_wn.obj", "libw2.lib", NULL };
static const char *const weak_n3_in[] = { "r_wn.obj", "libw3.lib", NULL };
static const char *const weak_u1_in[] = { "r_wu.obj", "libw1.lib", NULL };
static const char *const weak_u2_in[] = { "r_wu.obj", "libw2.lib", NULL };
static const char *const weak_u3_in[] = { "r_wu.obj", "libw3.lib", NULL };
static const char *const weak_d1_in[] = { "r_wd.obj", "libw1.lib", NULL };
static const char *const weak_d2_in[] = { "r_wd.obj", "libw2.lib", NULL };
static const char *const weak_d3_in[] = { "r_wd.obj", "libw3.lib", NULL };
static const char *const same_1_in[] = { "r_mr.obj", "libs1.lib", NULL };
static const char *const same_2_in[] = { "r_mr.obj", "libs2.lib", NULL };
static const char *const same_3_in[] = { "r_mr.obj", "libs3.lib", NULL };
static const char *const same_4_in[] = { "r_mr.obj", "libs4.lib", NULL };
static const char *const com_ifunc_in[] = { "r_m.obj", "libifn.lib", NULL };
static const char *const gc_unused_in[] = { "r_u.obj", NULL };
static const char *const gc_commons_in[] = { "r_u4.obj", "r_u2.obj", "r_u3.obj", NULL };
static const char *const balign_in[] = { "r_al.obj", NULL };
static const char *const say_prog[] = { "s_start.obj", "s_main.obj", "libsay.lib", NULL };
static const char *const hello[] = { "crt0.obj", "hello.obj", "libmini.lib", NULL };

static void one_link(const char *gnu, const char *const *inputs, int gc, int strip, const char *entry, int commons,
                     u32 sum) {
    struct ld_opts o;
    struct tc_buf out, again;
    struct said s;
    int r;

    memset(&o, 0, sizeof(o));
    o.gc_sections = gc;
    o.strip = strip;
    o.entry = entry;
    tc_buf_init(&out);
    tc_buf_init(&again);
    r = link_names(&o, inputs, &out, &s);
    CHECK(r == 0 && s.n == 0);
    if(r || s.n) printf("  %s: status %d: %s", gnu, r, s.text);
    else {
        CHECK(differs(gnu, fix(gnu), &out, commons) == 0);
        CHECK(link_names(&o, inputs, &again, &s) == 0 && again.len == out.len && !memcmp(again.p, out.p, out.len));
        CHECK(checksum(out.p, out.len) == sum);
        if(checksum(out.p, out.len) != sum) printf("  %s: checksum 0x%08lxul\n", gnu, checksum(out.p, out.len));
    }
    tc_buf_free(&out);
    tc_buf_free(&again);
    CLEAN();
}

static void test_links(void) {
    one_link("multi-gc.gnu", multi, 1, 0, NULL, 0, 0xbe953da1ul);
    one_link("multi-all.gnu", multi, 0, 0, NULL, 0, 0x2ba6a3d3ul);
    one_link("multi-entry.gnu", multi, 1, 0, "other_entry", 0, 0xc8a96e35ul);
    one_link("multi-strip.gnu", multi, 1, 1, NULL, 0, 0xe6156e65ul);
    one_link("orphans-gc.gnu", orphans, 1, 0, NULL, 0, 0xdf2f33b1ul);
    one_link("orphans-all.gnu", orphans, 0, 0, NULL, 0, 0xc457acd9ul);
    one_link("commons.gnu", commons_prog, 1, 0, NULL, 1, 0x6787924cul);
    one_link("names.gnu", names_prog, 0, 0, NULL, 0, 0xe3d27ed8ul);
    one_link("edge-a.gnu", edge_a, 0, 0, NULL, 0, 0xc199a57cul);
    one_link("edge-b.gnu", edge_b, 0, 0, NULL, 0, 0xc9e4d871ul);
    one_link("edge-c.gnu", edge_c, 0, 0, NULL, 0, 0x0edf8eadul);
    one_link("edge-d.gnu", edge_d, 0, 0, NULL, 0, 0xcbcfc789ul);
    one_link("edge-e.gnu", edge_e, 0, 0, NULL, 0, 0x0a08c1ddul);
    one_link("edge-f.gnu", edge_f, 0, 0, NULL, 0, 0xc87a126ful);
    one_link("hello.gnu", hello, 1, 0, NULL, 0, 0xf8db4579ul);
    one_link("say.gnu", say_prog, 1, 0, NULL, 0, 0xe3e51445ul);
    one_link("pad-a.gnu", pad_a, 0, 0, NULL, 0, 0x75685372ul);
    one_link("pad-b.gnu", pad_b, 0, 0, NULL, 0, 0xf2b612b8ul);
    one_link("pull.gnu", pull_prog, 0, 0, NULL, 0, 0x464004d9ul);
    one_link("entry.gnu", entry_prog, 0, 0, NULL, 0, 0xf74b0170ul);
    one_link("entry-first.gnu", entry_first, 0, 0, NULL, 0, 0x3edefa14ul);
    one_link("biased.gnu", biased_prog, 0, 0, NULL, 0, 0xc7c8f849ul);
    /* a common symbol and the libraries, as GNU's ld was measured (11/26/26): a function's member is never taken
       for it (com-fn: the program's "int index;" and a library's index()); a member that defines it as data is,
       of any section, with or without a type, absolute too, and one that calls it a function is not (com-kinds);
       a library read before the common symbol appeared is not gone back to (lib-early, lib-before), one read
       after it gives its member (lib-late), and so does the library whose own member brought the common symbol,
       on its next walk (lib-same) */
    one_link("com-fn.gnu", com_fn, 0, 0, NULL, 0, 0xf0b6a271ul);
    one_link("com-kinds.gnu", com_kinds, 0, 0, NULL, 0, 0x8eec6fc0ul);
    one_link("lib-early.gnu", lib_early, 0, 0, NULL, 0, 0xed7ce143ul);
    one_link("lib-late.gnu", lib_late, 0, 0, NULL, 0, 0xe0c9903cul);
    one_link("lib-same.gnu", lib_same, 0, 0, NULL, 0, 0xac2674c7ul);
    one_link("lib-before.gnu", lib_before, 0, 0, NULL, 0, 0xdd7fe334ul);
    one_link("lib-empty.gnu", lib_empty, 0, 0, NULL, 0, 0x9168a024ul);    /* an archive with nothing in it: libm.a */
    /* a name that is new, weakly referred to or weakly defined when a library's member makes it a common symbol:
       the nine cells and the four orders of test_weak_then_common() as GNU's ld linked them; an indirect function's
       member; common symbols under --gc-sections; sh_addralign of a .bss whose start is aligned less than what
       is in it (11/30/26) */
    one_link("weak-n1.gnu", weak_n1_in, 0, 0, NULL, 0, 0xc32ed7d2ul);
    one_link("weak-n2.gnu", weak_n2_in, 0, 0, NULL, 0, 0x24b36cc6ul);
    one_link("weak-n3.gnu", weak_n3_in, 0, 0, NULL, 0, 0xc32ed7d2ul);
    one_link("weak-u1.gnu", weak_u1_in, 0, 0, NULL, 0, 0x1a31a027ul);
    one_link("weak-u2.gnu", weak_u2_in, 0, 0, NULL, 0, 0x915ec0c5ul);
    one_link("weak-u3.gnu", weak_u3_in, 0, 0, NULL, 0, 0xe92d9db0ul);
    one_link("weak-d1.gnu", weak_d1_in, 0, 0, NULL, 0, 0xb871a10eul);
    one_link("weak-d2.gnu", weak_d2_in, 0, 0, NULL, 0, 0x7ab34d42ul);
    one_link("weak-d3.gnu", weak_d3_in, 0, 0, NULL, 0, 0x3fdbed5bul);
    one_link("same-1.gnu", same_1_in, 0, 0, NULL, 0, 0x7ef12b54ul);
    one_link("same-2.gnu", same_2_in, 0, 0, NULL, 0, 0x7ef12b54ul);
    one_link("same-3.gnu", same_3_in, 0, 0, NULL, 0, 0xf8454b2cul);
    one_link("same-4.gnu", same_4_in, 0, 0, NULL, 0, 0xf8454b2cul);
    one_link("com-ifunc.gnu", com_ifunc_in, 0, 0, NULL, 0, 0xee78e792ul);
    one_link("gc-unused.gnu", gc_unused_in, 1, 0, NULL, 0, 0x10670f9dul);
    one_link("gc-commons.gnu", gc_commons_in, 1, 0, NULL, 0, 0x12aae671ul);
    one_link("balign.gnu", balign_in, 0, 0, NULL, 0, 0x32b5bf69ul);
    /* corners of the layout: two headers at a hole of whole pages, the second aligned as its section; writable
       code with the data; read-only zeroes after .bss */
    one_link("gap.gnu", gap_prog, 0, 0, NULL, 0, 0x21138e3dul);
    one_link("wcode.gnu", wcode_prog, 0, 0, NULL, 0, 0x1599813dul);
    one_link("rozero.gnu", rozero_prog, 0, 0, NULL, 0, 0xa63b98eaul);
}

/* --- objects made here, byte by byte ------------------------------------------------------ */

struct bsec {
    const char *name;
    u32 type, flags, align;
    const void *data;                           /* NULL: zeroes (or SHT_NOBITS) */
    u32 size;
};

struct bsym {
    const char *name;
    u32 value, size;
    unsigned bind, type, shndx;                 /* shndx: 1 is the first of the bsec */
};

struct brel {
    unsigned sec;                               /* the section the relocation is in: 1 is the first */
    u32 off, sym, type;                         /* sym: 1 is the first of the bsym */
};

struct bopts {                                  /* damage on purpose */
    u32 rel_entsize, rel_link, rel_info, rel_type;      /* nonzero: instead of the right value */
    int rel_info_set;
};

/* An ELF32 relocatable object: the sections, then one SHT_REL section for each section that has relocations,
   .symtab, .strtab, .shstrtab, the headers. */
static void build(struct tc_buf *o, const struct bsec *secs, unsigned nsecs, const struct bsym *syms, unsigned nsyms,
                  const struct brel *rels, unsigned nrels, const struct bopts *opt) {
    struct tc_buf names, strs, heads;
    unsigned i, k, nrelsecs = 0, symtab_ndx, total;
    u32 off, count;

    tc_buf_init(&names);
    tc_buf_init(&strs);
    tc_buf_init(&heads);
    tc_buf_putc(&names, 0);
    tc_buf_putc(&strs, 0);
    for(i = 1; i <= nsecs; i++) {
        for(k = 0; k < nrels; k++) if(rels[k].sec == i) break;
        if(k < nrels) nrelsecs++;
    }
    symtab_ndx = nsecs + nrelsecs + 1;
    total = symtab_ndx + 3;

    tc_buf_zero(o, EH_SIZE);
    tc_buf_zero(&heads, SH_SIZE);
    for(i = 0; i < nsecs; i++) {
        while(o->len % 4) tc_buf_putc(o, 0);
        off = (u32)o->len;
        if(secs[i].type != SHT_NOBITS) {
            if(secs[i].data) tc_buf_put(o, secs[i].data, secs[i].size);
            else tc_buf_zero(o, secs[i].size);
        }
        tc_buf_put32(&heads, (u32)names.len);
        tc_buf_puts(&names, secs[i].name);
        tc_buf_putc(&names, 0);
        tc_buf_put32(&heads, secs[i].type);
        tc_buf_put32(&heads, secs[i].flags);
        tc_buf_put32(&heads, 0);
        tc_buf_put32(&heads, off);
        tc_buf_put32(&heads, secs[i].size);
        tc_buf_put32(&heads, 0);
        tc_buf_put32(&heads, 0);
        tc_buf_put32(&heads, secs[i].align);
        tc_buf_put32(&heads, 0);
    }
    for(i = 1; i <= nsecs; i++) {
        count = 0;
        while(o->len % 4) tc_buf_putc(o, 0);
        off = (u32)o->len;
        for(k = 0; k < nrels; k++) {
            if(rels[k].sec != i) continue;
            tc_buf_put32(o, rels[k].off);
            tc_buf_put32(o, (rels[k].sym << 8) | rels[k].type);
            count++;
        }
        if(!count) continue;
        tc_buf_put32(&heads, (u32)names.len);
        tc_buf_puts(&names, ".rel");
        tc_buf_puts(&names, secs[i - 1].name);
        tc_buf_putc(&names, 0);
        tc_buf_put32(&heads, opt && opt->rel_type ? opt->rel_type : SHT_REL);
        tc_buf_put32(&heads, 0);
        tc_buf_put32(&heads, 0);
        tc_buf_put32(&heads, off);
        tc_buf_put32(&heads, count * REL_SIZE);
        tc_buf_put32(&heads, opt && opt->rel_link ? opt->rel_link : symtab_ndx);
        tc_buf_put32(&heads, opt && opt->rel_info_set ? opt->rel_info : i);
        tc_buf_put32(&heads, 4);
        tc_buf_put32(&heads, opt && opt->rel_entsize ? opt->rel_entsize : REL_SIZE);
    }
    while(o->len % 4) tc_buf_putc(o, 0);
    off = (u32)o->len;
    tc_buf_zero(o, SYM_SIZE);
    for(i = 0; i < nsyms; i++) {
        tc_buf_put32(o, syms[i].name && syms[i].name[0] ? (u32)strs.len : 0);
        if(syms[i].name && syms[i].name[0]) {
            tc_buf_puts(&strs, syms[i].name);
            tc_buf_putc(&strs, 0);
        }
        tc_buf_put32(o, syms[i].value);
        tc_buf_put32(o, syms[i].size);
        tc_buf_putc(o, (int)((syms[i].bind << 4) | syms[i].type));
        tc_buf_putc(o, 0);
        tc_buf_put16(o, syms[i].shndx);
    }
    tc_buf_put32(&heads, (u32)names.len);
    tc_buf_put(&names, ".symtab", 8);
    tc_buf_put32(&heads, SHT_SYMTAB);
    tc_buf_put32(&heads, 0);
    tc_buf_put32(&heads, 0);
    tc_buf_put32(&heads, off);
    tc_buf_put32(&heads, (nsyms + 1) * SYM_SIZE);
    tc_buf_put32(&heads, symtab_ndx + 1);
    tc_buf_put32(&heads, 1);
    tc_buf_put32(&heads, 4);
    tc_buf_put32(&heads, SYM_SIZE);
    off = (u32)o->len;
    tc_buf_put(o, strs.p, strs.len);
    tc_buf_put32(&heads, (u32)names.len);
    tc_buf_put(&names, ".strtab", 8);
    tc_buf_put32(&heads, SHT_STRTAB);
    tc_buf_put32(&heads, 0);
    tc_buf_put32(&heads, 0);
    tc_buf_put32(&heads, off);
    tc_buf_put32(&heads, (u32)strs.len);
    tc_buf_zero(&heads, 16);
    off = (u32)o->len;
    tc_buf_put32(&heads, (u32)names.len);
    tc_buf_put(&names, ".shstrtab", 10);
    tc_buf_put(o, names.p, names.len);
    tc_buf_put32(&heads, SHT_STRTAB);
    tc_buf_put32(&heads, 0);
    tc_buf_put32(&heads, 0);
    tc_buf_put32(&heads, off);
    tc_buf_put32(&heads, (u32)names.len);
    tc_buf_zero(&heads, 16);
    while(o->len % 4) tc_buf_putc(o, 0);
    off = (u32)o->len;
    tc_buf_put(o, heads.p, heads.len);
    memcpy(o->p, "\177ELF\1\1\1", 7);
    tc_set16(o->p + 16, ET_REL);
    tc_set16(o->p + 18, EM_386);
    tc_set32(o->p + 20, 1);
    tc_set32(o->p + 32, off);
    tc_set16(o->p + 40, EH_SIZE);
    tc_set16(o->p + 46, SH_SIZE);
    tc_set16(o->p + 48, total);
    tc_set16(o->p + 50, total - 1);
    tc_buf_free(&names);
    tc_buf_free(&strs);
    tc_buf_free(&heads);
}

#define COUNT(a) ((unsigned)(sizeof(a) / sizeof((a)[0])))
#define AX (SHF_ALLOC | SHF_EXECINSTR)
#define AW (SHF_ALLOC | SHF_WRITE)

/* buffers linked as "a.o", "b.o", ...: ld_run()'s status */
static int link_bufs(const struct ld_opts *o, struct tc_buf *const *bufs, int n, struct tc_buf *out, struct said *s) {
    static const char *const names[] = { "a.o", "b.o", "c.o", "d.o" };
    static const struct ld_opts plain;
    struct ld_input in[4];
    struct tc_diag d;
    int i, r;

    memset(in, 0, sizeof(in));
    for(i = 0; i < n; i++) {
        in[i].name = names[i];
        in[i].data = exact_copy(bufs[i]->p, bufs[i]->len);
        in[i].len = bufs[i]->len;
    }
    diag_init(&d, s);
    r = ld_run(o ? o : &plain, in, n, out, &d);
    for(i = 0; i < n; i++) free((void *)in[i].data);
    return r;
}

/* a symbol of a linked program: 1 when it is there, with its value, size and section's name */
static int find_symbol(const struct tc_buf *prog, const char *name, u32 *value, u32 *size, const char **section) {
    struct elf_view v;
    struct elf_sym y;
    struct elf_sec sec;
    u32 i;

    if(elf_open(&v, "program", prog->p, prog->len, NULL)) return 0;
    for(i = 1; i < v.nsym; i++) {
        elf_sym(&v, i, &y);
        if(strcmp(y.name, name)) continue;
        if(value) *value = y.value;
        if(size) *size = y.size;
        if(section) *section = y.shndx == SHN_ABS ? "ABS" : y.shndx == SHN_UNDEF ? "UND" : (elf_sec(&v, y.shndx, &sec), sec.name);
        return 1;
    }
    return 0;
}

/* the bytes of a loaded section of a linked program, or NULL */
static const unsigned char *section_bytes(const struct tc_buf *prog, const char *name, u32 *addr, u32 *size) {
    struct elf_view v;
    struct elf_sec sec;
    unsigned i;

    if(elf_open(&v, "program", prog->p, prog->len, NULL)) return NULL;
    for(i = 1; i < v.shnum; i++) {
        elf_sec(&v, i, &sec);
        if(strcmp(sec.name, name)) continue;
        if(addr) *addr = sec.addr;
        if(size) *size = sec.size;
        return sec.type == SHT_NOBITS ? (const unsigned char *)"" : v.data + sec.offset;
    }
    return NULL;
}

/* the relocations' arithmetic, on an object whose every byte is known */
static void test_relocations(void) {
    static const unsigned char code[16] = { 4, 0, 0, 0, 0xfc, 0xff, 0xff, 0xff, 0xfc, 0xff, 0xff, 0xff, 8, 0, 0, 0 };
    static const unsigned char fn[4] = { 0xc3, 0x90, 0x90, 0x90 };
    static const struct bsec secs[] = {
        { ".text.startup", SHT_PROGBITS, AX, 1, code, 16 },
        { ".text.f", SHT_PROGBITS, AX, 1, fn, 4 },
        { ".data", SHT_PROGBITS, AW, 4, NULL, 12 },
    };
    static const struct bsym syms[] = {
        { "", 0, 0, STB_LOCAL, STT_SECTION, 3 },
        { "_start", 0, 0, STB_GLOBAL, STT_NOTYPE, 1 },
        { "d", 4, 4, STB_GLOBAL, STT_OBJECT, 3 },
        { "f", 0, 4, STB_GLOBAL, STT_FUNC, 2 },
        { "nothing", 0, 0, STB_WEAK, STT_NOTYPE, 0 },
    };
    static const struct brel rels[] = {
        { 1, 0, 3, R_386_32 }, { 1, 4, 4, R_386_PC32 }, { 1, 8, 4, R_386_PLT32 }, { 1, 12, 1, R_386_32 },
        { 3, 0, 5, R_386_32 }, { 3, 8, 4, R_386_PC32 }, { 3, 4, 0, R_386_NONE }, { 3, 4000000, 99, R_386_NONE },
    };
    struct tc_buf o, out, *list[1];
    struct ld_opts opts;
    struct said s;
    const unsigned char *text, *data;
    u32 base = TC_LD_BASE, taddr, daddr, f = 0;

    tc_buf_init(&o);
    tc_buf_init(&out);
    build(&o, secs, COUNT(secs), syms, COUNT(syms), rels, COUNT(rels), NULL);
    list[0] = &o;
    CHECK(link_bufs(NULL, list, 1, &out, &s) == 0 && s.n == 0);
    if(s.n) printf("  %s", s.text);
    text = section_bytes(&out, ".text", &taddr, NULL);
    data = section_bytes(&out, ".data", &daddr, NULL);
    CHECK(text && data && taddr == base && daddr == base + 0x1000);
    CHECK(find_symbol(&out, "f", &f, NULL, NULL) && f == base + 16);
    if(text && data) {
        CHECK(tc_get32(text) == daddr + 4 + 4);                 /* the symbol and the addend in the bytes */
        CHECK(tc_get32(text + 4) == ((f - (taddr + 4) - 4) & U32_MAX));
        CHECK(tc_get32(text + 8) == ((f - (taddr + 8) - 4) & U32_MAX));
        CHECK(tc_get32(text + 12) == daddr + 8);                /* a section's own symbol */
        CHECK(tc_get32(data) == 0);                             /* a weak reference to nothing */
        CHECK(tc_get32(data + 8) == ((f - (daddr + 8)) & U32_MAX));     /* backwards across a page: it wraps */
        CHECK(tc_get32(data + 4) == 0);                         /* R_386_NONE does nothing, wherever it points */
    }
    CHECK(!find_symbol(&out, "nothing", NULL, NULL, NULL));

    /* the same at another address */
    memset(&opts, 0, sizeof(opts));
    opts.base = 0x50000000ul;
    out.len = 0;
    CHECK(link_bufs(&opts, list, 1, &out, &s) == 0);
    text = section_bytes(&out, ".text", &taddr, NULL);
    CHECK(text && taddr == 0x50000000ul && tc_get32(text) == 0x50001008ul);
    opts.base = 0x50000100ul;
    out.len = 0;
    CHECK(link_bufs(&opts, list, 1, &out, &s) == 1 && strstr(s.text, "page boundary") && out.len == 0);
    opts.base = 0xfff01000ul;
    CHECK(link_bufs(&opts, list, 1, &out, &s) == 1 && strstr(s.text, "page boundary"));
    tc_buf_free(&o);
    tc_buf_free(&out);
    CLEAN();
}

/* one object that defines or asks for "x" in the way given, and has a function that uses it */
enum { X_STRONG, X_WEAK, X_COMMON8, X_COMMON16, X_UNDEF, X_WEAKREF, X_ABS,
       X_FUNC, X_CODE_LABEL, X_CODE_OBJECT, X_DATA_FUNC, X_DATA_LABEL };  /* a definition in code or data, of a type or none */

static void build_x(struct tc_buf *o, int how, int with_start) {
    static const unsigned char code[8] = { 0xb8, 0, 0, 0, 0, 0xc3, 0x90, 0x90 };
    static const unsigned char value[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    struct bsec secs[2];
    struct bsym syms[3];
    struct brel rels[1];

    memset(secs, 0, sizeof(secs));
    memset(syms, 0, sizeof(syms));
    secs[0].name = with_start ? ".text.startup" : ".text.user";
    secs[0].type = SHT_PROGBITS;
    secs[0].flags = AX;
    secs[0].align = 1;
    secs[0].data = code;
    secs[0].size = 8;
    secs[1].name = ".data.x";
    secs[1].type = SHT_PROGBITS;
    secs[1].flags = AW;
    secs[1].align = 4;
    secs[1].data = value;
    secs[1].size = 8;
    syms[0].name = with_start ? "_start" : "user";
    syms[0].size = 6;
    syms[0].bind = STB_GLOBAL;
    syms[0].type = STT_FUNC;
    syms[0].shndx = 1;
    syms[1].name = "x";
    syms[1].bind = how == X_WEAK || how == X_WEAKREF ? STB_WEAK : STB_GLOBAL;
    syms[1].type = STT_OBJECT;
    switch(how) {
    case X_STRONG: case X_WEAK: syms[1].shndx = 2; syms[1].value = 4; syms[1].size = 4; break;
    case X_COMMON8: syms[1].shndx = SHN_COMMON; syms[1].value = 4; syms[1].size = 8; break;
    case X_COMMON16: syms[1].shndx = SHN_COMMON; syms[1].value = 8; syms[1].size = 16; break;
    case X_ABS: syms[1].shndx = SHN_ABS; syms[1].value = 0x1234; break;
    case X_FUNC: syms[1].shndx = 1; syms[1].value = 5; syms[1].size = 1; syms[1].type = STT_FUNC; break;
    case X_CODE_LABEL: syms[1].shndx = 1; syms[1].value = 5; syms[1].type = STT_NOTYPE; break;
    case X_CODE_OBJECT: syms[1].shndx = 1; syms[1].value = 4; syms[1].size = 4; break;
    case X_DATA_FUNC: syms[1].shndx = 2; syms[1].value = 4; syms[1].type = STT_FUNC; break;
    case X_DATA_LABEL: syms[1].shndx = 2; syms[1].value = 4; syms[1].type = STT_NOTYPE; break;
    default: syms[1].shndx = SHN_UNDEF; syms[1].type = STT_NOTYPE; break;
    }
    rels[0].sec = 1;
    rels[0].off = 1;
    rels[0].sym = 2;
    rels[0].type = R_386_32;
    build(o, secs, 2, syms, 2, rels, 1, NULL);
}

/* a and b linked, a first: where x ended up */
static int link_x(int a, int b, u32 *value, u32 *size, const char **section, struct said *s) {
    static char kept[64];
    struct tc_buf oa, ob, out, *list[2];
    int r;

    tc_buf_init(&oa);
    tc_buf_init(&ob);
    tc_buf_init(&out);
    build_x(&oa, a, 1);
    build_x(&ob, b, 0);
    list[0] = &oa;
    list[1] = &ob;
    r = link_bufs(NULL, list, 2, &out, s);
    *value = *size = 0;
    *section = "";
    if(!r && !find_symbol(&out, "x", value, size, section)) *section = "(none)";
    snprintf(kept, sizeof(kept), "%s", *section);       /* the name is in the program, which goes */
    *section = kept;
    if(r) CHECK(out.len == 0);
    tc_buf_free(&oa);
    tc_buf_free(&ob);
    tc_buf_free(&out);
    return r;
}

static void test_symbols(void) {
    struct said s;
    const char *sec;
    u32 v, size, data = TC_LD_BASE + 0x1000;

    /* the first object's .data.x is at data, the second's 8 bytes on: x is 4 into its own */
    CHECK(link_x(X_STRONG, X_UNDEF, &v, &size, &sec, &s) == 0 && v == data + 4 && !strcmp(sec, ".data"));
    CHECK(link_x(X_UNDEF, X_STRONG, &v, &size, &sec, &s) == 0 && v == data + 12 && !strcmp(sec, ".data"));
    CHECK(link_x(X_STRONG, X_WEAK, &v, &size, &sec, &s) == 0 && v == data + 4);         /* weak gives way, */
    CHECK(link_x(X_WEAK, X_STRONG, &v, &size, &sec, &s) == 0 && v == data + 12);        /* in either order */
    CHECK(link_x(X_WEAK, X_WEAK, &v, &size, &sec, &s) == 0 && v == data + 4);           /* two weak: the first */
    CHECK(link_x(X_COMMON8, X_COMMON16, &v, &size, &sec, &s) == 0 && size == 16 && !strcmp(sec, ".bss") && v % 8 == 0);
    CHECK(link_x(X_COMMON16, X_COMMON8, &v, &size, &sec, &s) == 0 && size == 16 && !strcmp(sec, ".bss") && v % 8 == 0);
    CHECK(link_x(X_COMMON8, X_STRONG, &v, &size, &sec, &s) == 0 && v == data + 12 && !strcmp(sec, ".data"));
    CHECK(link_x(X_STRONG, X_COMMON8, &v, &size, &sec, &s) == 0 && v == data + 4 && !strcmp(sec, ".data"));
    CHECK(link_x(X_WEAK, X_COMMON8, &v, &size, &sec, &s) == 0 && size == 8 && !strcmp(sec, ".bss"));
    CHECK(link_x(X_COMMON8, X_WEAK, &v, &size, &sec, &s) == 0 && size == 8 && !strcmp(sec, ".bss"));
    CHECK(link_x(X_COMMON8, X_UNDEF, &v, &size, &sec, &s) == 0 && size == 8 && !strcmp(sec, ".bss"));
    CHECK(link_x(X_ABS, X_UNDEF, &v, &size, &sec, &s) == 0 && v == 0x1234 && !strcmp(sec, "ABS"));
    CHECK(link_x(X_WEAKREF, X_WEAKREF, &v, &size, &sec, &s) == 0 && !strcmp(sec, "(none)"));    /* 0, and no symbol */
    CHECK(link_x(X_WEAKREF, X_STRONG, &v, &size, &sec, &s) == 0 && v == data + 12);

    CHECK(link_x(X_STRONG, X_STRONG, &v, &size, &sec, &s) == 1 && s.n == 1);
    CHECK(strstr(s.text, "b.o: error: multiple definition of 'x': first in a.o (.data.x), and again here (.data.x)"));
    CHECK(link_x(X_STRONG, X_ABS, &v, &size, &sec, &s) == 1 && strstr(s.text, "an absolute value"));
    CHECK(link_x(X_UNDEF, X_UNDEF, &v, &size, &sec, &s) == 1 && s.n == 2);
    CHECK(strstr(s.text, "a.o: error: in function '_start': undefined reference to 'x'"));
    CHECK(strstr(s.text, "b.o: error: in function 'user': undefined reference to 'x'"));
    CHECK(link_x(X_UNDEF, X_WEAKREF, &v, &size, &sec, &s) == 1 && s.n == 2);            /* asked in earnest once */
    CHECK(link_x(X_WEAKREF, X_UNDEF, &v, &size, &sec, &s) == 1 && s.n == 2);
    CLEAN();
}

/* one damaged object after another: each is refused with the words that say what is wrong */
static void damaged(const struct bsec *secs, unsigned nsecs, const struct bsym *syms, unsigned nsyms, const struct brel *rels,
                    unsigned nrels, const struct bopts *opt, const char *words) {
    struct tc_buf o, out, *list[1];
    struct said s;
    int r;

    tc_buf_init(&o);
    tc_buf_init(&out);
    build(&o, secs, nsecs, syms, nsyms, rels, nrels, opt);
    list[0] = &o;
    r = link_bufs(NULL, list, 1, &out, &s);
    CHECK(r == 1 && strstr(s.text, words) && out.len == 0);
    if(r != 1 || !strstr(s.text, words)) printf("  wanted \"%s\", status %d: %s", words, r, s.text);
    tc_buf_free(&o);
    tc_buf_free(&out);
    CLEAN();
}

static void test_damaged(void) {
    static const unsigned char code[8] = { 0xb8, 0, 0, 0, 0, 0xc3, 0x90, 0x90 };
    static struct bsec secs[] = {
        { ".text.startup", SHT_PROGBITS, AX, 1, code, 8 },
        { ".data", SHT_PROGBITS, AW, 4, NULL, 8 },
        { ".bss", SHT_NOBITS, AW, 4, NULL, 8 },
        { ".comment", SHT_PROGBITS, 0, 1, NULL, 8 },
    };
    static struct bsym syms[] = {
        { "", 0, 0, STB_LOCAL, STT_SECTION, 4 },
        { "_start", 0, 6, STB_GLOBAL, STT_FUNC, 1 },
        { "d", 0, 4, STB_GLOBAL, STT_OBJECT, 2 },
        { "in_comment", 0, 0, STB_GLOBAL, STT_OBJECT, 4 },
        { "tls", 0, 4, STB_GLOBAL, STT_TLS, 2 },
    };
    static struct brel rel[1] = { { 1, 1, 3, R_386_32 } };
    struct bopts opt;
    struct bsym save;

    rel[0].off = 5;                                     /* the last byte it would write is one past the end */
    damaged(secs, 4, syms, 4, rel, 1, NULL, "relocation 0 does not fit: it is at 0x5, and .text.startup has 8 bytes");
    rel[0].off = 0xfffffffful;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "does not fit");
    rel[0].off = 4;                                     /* the last place that fits */
    rel[0].sym = 6;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "relocation 0 names symbol 6, and there are 5");
    rel[0].sym = 0xfffffful;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "names symbol 16777215");
    rel[0].sym = 3;
    rel[0].type = 3;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "relocation 0 is R_386_GOT32, which this linker does not do");
    rel[0].type = 43;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "R_386_GOT32X");
    rel[0].type = 99;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "is type 99,");
    rel[0].type = 12;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "is type 12,");
    rel[0].type = R_386_32;
    rel[0].sym = 1;                                     /* the section symbol of .comment */
    damaged(secs, 4, syms, 4, rel, 1, NULL, "in function '_start': a reference into .comment, a section that is not part");
    rel[0].sym = 4;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "'in_comment' is defined in a.o (.comment), in a section that is not part");
    rel[0].sym = 3;
    rel[0].sec = 3;                                     /* relocations for zeroes */
    rel[0].off = 0;
    damaged(secs, 4, syms, 4, rel, 1, NULL, ".bss has relocations (.rel.bss) and no bytes to apply them to");
    rel[0].sec = 1;
    rel[0].off = 1;

    memset(&opt, 0, sizeof(opt));
    opt.rel_entsize = 12;
    damaged(secs, 4, syms, 4, rel, 1, &opt, "the relocations in .rel.text.startup are damaged");
    memset(&opt, 0, sizeof(opt));
    opt.rel_link = 1;
    damaged(secs, 4, syms, 4, rel, 1, &opt, "the relocations in .rel.text.startup are damaged");
    memset(&opt, 0, sizeof(opt));
    opt.rel_info_set = 1;
    damaged(secs, 4, syms, 4, rel, 1, &opt, "are for section 0, and there is none");
    opt.rel_info = 5;                                   /* themselves */
    damaged(secs, 4, syms, 4, rel, 1, &opt, "are for relocations (.rel.text.startup)");
    {                                                   /* for the symbol table, which no program loads: they are
                                                           never looked at, and the object links */
        struct tc_buf o, out, *list[1];
        struct said s;

        opt.rel_info = 6;
        tc_buf_init(&o);
        tc_buf_init(&out);
        build(&o, secs, 4, syms, 4, rel, 1, &opt);
        list[0] = &o;
        CHECK(link_bufs(NULL, list, 1, &out, &s) == 0 && s.n == 0);
        tc_buf_free(&o);
        tc_buf_free(&out);
    }
    memset(&opt, 0, sizeof(opt));
    opt.rel_type = SHT_RELA;
    damaged(secs, 4, syms, 4, rel, 1, &opt, "relocations with addends (SHT_RELA)");

    damaged(secs, 4, syms, 5, rel, 1, NULL, "symbol 'tls' is thread-local");
    save = syms[0];
    syms[0].name = "local_tls";
    syms[0].type = STT_TLS;
    syms[0].shndx = 2;
    rel[0].sym = 1;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "in function '_start': 'local_tls' is thread-local");
    syms[0].type = STT_NOTYPE;
    syms[0].shndx = SHN_UNDEF;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "a relocation against local symbol 1, which is not defined");
    syms[0] = save;
    rel[0].sym = 3;
    save = syms[1];
    syms[1].name = "";
    damaged(secs, 4, syms, 4, rel, 1, NULL, "symbol 2 is global and has no name");
    syms[1] = save;
    syms[1].type = STT_GNU_IFUNC;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "an indirect function");
    syms[1] = save;
    syms[1].shndx = SHN_COMMON;                         /* an entry that is no place */
    damaged(secs, 4, syms, 4, rel, 1, NULL, "the entry symbol '_start' is not defined");
    syms[1].value = 3;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "common symbol '_start' has an alignment of 3");
    syms[1] = save;
    syms[1].shndx = 4;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "the entry symbol '_start' is in a.o (.comment), a section that is not part");
    syms[1] = save;

    secs[1].align = 0x200000ul;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "section .data is aligned to 2097152 bytes; the most is 1048576");
    secs[1].align = 4;
    secs[1].flags = AW | SHF_TLS;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "section .data is thread-local storage");
    secs[1].flags = AW;
    secs[2].size = 0x3fc00000ul;                        /* zeroes up to the stack's room: one byte too many */
    damaged(secs, 4, syms, 4, rel, 1, NULL, "a.o: error: the program is too large: with section .bss (0x3fc00000 bytes) it "
            "would pass 0x7fc00000, where SurfOS keeps");
    secs[2].size = 0xfffffff0ul;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "a.o: error: the program is too large: with section .bss (0xfffffff0 bytes)");
    secs[2].size = 8;
    save = syms[2];
    syms[2].shndx = SHN_COMMON;                         /* a common symbol of a size no program has room for */
    syms[2].value = 4;
    syms[2].size = 0xfffffff0ul;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "a.o: error: the program is too large: with common symbol d (0xfffffff0 bytes)");
    syms[2] = save;
    secs[3].type = SHT_GROUP;
    damaged(secs, 4, syms, 4, rel, 1, NULL, "section .comment is a section group (COMDAT)");
    secs[3].type = SHT_PROGBITS;
    secs[0].size = 0;                                   /* an entry in a section without a byte, and nothing else kept */
    rel[0].sec = 2;
    rel[0].off = 0;
    {
        struct ld_opts gc;
        struct tc_buf o, out, *list[1];
        struct said s;

        memset(&gc, 0, sizeof(gc));
        gc.gc_sections = 1;
        tc_buf_init(&o);
        tc_buf_init(&out);
        build(&o, secs, 4, syms, 4, NULL, 0, NULL);
        list[0] = &o;
        CHECK(link_bufs(&gc, list, 1, &out, &s) == 1 && strstr(s.text, "the program is empty") && out.len == 0);
        tc_buf_free(&o);
        tc_buf_free(&out);
    }
    secs[0].size = 8;
    rel[0].sec = 1;
    rel[0].off = 1;
    CLEAN();
}

/* --gc-sections through a chain of 20000 sections, each of which refers to the next, and the last to the
   first: a queue, not the C stack. Five more that nothing refers to are left out. */
static void test_chain(void) {
    enum { N = 20000, EXTRA = 5 };
    static const unsigned char code[8] = { 0xe8, 0xfc, 0xff, 0xff, 0xff, 0xc3, 0x90, 0x90 };
    struct bsec *secs = calloc(N + EXTRA, sizeof(*secs));
    struct bsym *syms = calloc(N + EXTRA + 1, sizeof(*syms));
    struct brel *rels = calloc(N, sizeof(*rels));
    struct tc_buf o, out, *list[1];
    struct ld_opts opts;
    struct said s;
    u32 size = 0;
    unsigned i;

    for(i = 0; i < N + EXTRA; i++) {
        secs[i].name = i ? ".text.link" : ".text.startup";
        secs[i].type = SHT_PROGBITS;
        secs[i].flags = AX;
        secs[i].align = 1;
        secs[i].data = code;
        secs[i].size = 8;
        syms[i].bind = STB_LOCAL;
        syms[i].type = STT_SECTION;
        syms[i].shndx = i + 1;
    }
    syms[N + EXTRA].name = "_start";
    syms[N + EXTRA].bind = STB_GLOBAL;
    syms[N + EXTRA].shndx = 1;
    for(i = 0; i < N; i++) {
        rels[i].sec = i + 1;
        rels[i].off = 1;
        rels[i].sym = (i + 1) % N + 1;
        rels[i].type = R_386_PC32;
    }
    tc_buf_init(&o);
    tc_buf_init(&out);
    build(&o, secs, N + EXTRA, syms, N + EXTRA + 1, rels, N, NULL);
    list[0] = &o;
    memset(&opts, 0, sizeof(opts));
    opts.gc_sections = 1;
    CHECK(link_bufs(&opts, list, 1, &out, &s) == 0 && s.n == 0);
    CHECK(section_bytes(&out, ".text", NULL, &size) && size == N * 8);
    out.len = 0;
    opts.gc_sections = 0;
    CHECK(link_bufs(&opts, list, 1, &out, &s) == 0 && s.n == 0);
    CHECK(section_bytes(&out, ".text", NULL, &size) && size == (N + EXTRA) * 8);
    tc_buf_free(&o);
    tc_buf_free(&out);
    free(secs);
    free(syms);
    free(rels);
    CLEAN();
}

/* more names of their own than the linker keeps: said, not searched for ever */
static void test_many_names(void) {
    enum { N = 1100 };
    static char names[N][12];
    struct bsec *secs = calloc(N + 1, sizeof(*secs));
    struct bsym sym;
    struct tc_buf o, out, *list[1];
    struct said s;
    unsigned i;

    secs[0].name = ".text.startup";
    secs[0].type = SHT_PROGBITS;
    secs[0].flags = AX;
    secs[0].align = 1;
    secs[0].size = 4;
    for(i = 1; i <= N; i++) {
        snprintf(names[i - 1], sizeof(names[0]), ".own%u", i);
        secs[i] = secs[0];
        secs[i].name = names[i - 1];
    }
    memset(&sym, 0, sizeof(sym));
    sym.name = "_start";
    sym.bind = STB_GLOBAL;
    sym.shndx = 1;
    tc_buf_init(&o);
    tc_buf_init(&out);
    build(&o, secs, N + 1, &sym, 1, NULL, 0, NULL);
    list[0] = &o;
    CHECK(link_bufs(NULL, list, 1, &out, &s) == 1 && strstr(s.text, "more than 1024 sections with names of their own"));
    o.len = 0;
    build(&o, secs, 1000, &sym, 1, NULL, 0, NULL);      /* 999 such names are fine */
    CHECK(link_bufs(NULL, list, 1, &out, &s) == 0 && s.n == 0);
    CHECK(section_bytes(&out, ".own999", NULL, NULL) != NULL);
    tc_buf_free(&o);
    tc_buf_free(&out);
    free(secs);
    CLEAN();
}

/* 5000 symbols in one object and 5000 references to them in another: the symbols' table grows several times,
   and every one is still found */
static void test_many_symbols(void) {
    enum { N = 5000 };
    static char names[N][8];
    struct bsec sec[1];
    struct bsym *syms = calloc(N + 1, sizeof(*syms));
    struct brel *rels = calloc(N, sizeof(*rels));
    struct tc_buf a, b, out, *list[2];
    struct said s;
    const unsigned char *text;
    u32 taddr = 0, v = 0;
    unsigned i, wrong = 0;

    memset(sec, 0, sizeof(sec));
    sec[0].name = ".text.startup";
    sec[0].type = SHT_PROGBITS;
    sec[0].flags = AX;
    sec[0].align = 4;
    sec[0].size = N * 4;
    syms[0].name = "_start";
    syms[0].bind = STB_GLOBAL;
    syms[0].shndx = 1;
    for(i = 0; i < N; i++) {
        snprintf(names[i], sizeof(names[i]), "f%u", i);
        syms[i + 1].name = names[i];
        syms[i + 1].bind = STB_GLOBAL;
        syms[i + 1].shndx = SHN_UNDEF;
        rels[i].sec = 1;
        rels[i].off = i * 4;
        rels[i].sym = i + 2;
        rels[i].type = R_386_32;
    }
    tc_buf_init(&a);
    tc_buf_init(&b);
    tc_buf_init(&out);
    build(&a, sec, 1, syms, N + 1, rels, N, NULL);
    sec[0].name = ".text";
    for(i = 0; i < N; i++) {                            /* f<i> is 4 * (N - i) into the second object's code */
        syms[i].name = names[i];
        syms[i].bind = STB_GLOBAL;
        syms[i].type = STT_FUNC;
        syms[i].shndx = 1;
        syms[i].value = 4 * (N - i) - 4;
    }
    build(&b, sec, 1, syms, N, NULL, 0, NULL);
    list[0] = &a;
    list[1] = &b;
    CHECK(link_bufs(NULL, list, 2, &out, &s) == 0 && s.n == 0);
    text = section_bytes(&out, ".text", &taddr, NULL);
    CHECK(text != NULL);
    for(i = 0; text && i < N; i++) if(tc_get32(text + 4 * i) != taddr + N * 4 + 4 * (N - i) - 4) wrong++;
    CHECK(wrong == 0);
    CHECK(find_symbol(&out, "f4999", &v, NULL, NULL) && v == taddr + N * 4);
    tc_buf_free(&a);
    tc_buf_free(&b);
    tc_buf_free(&out);
    free(syms);
    free(rels);
    CLEAN();
}

/* --- what ld says about the fixtures ------------------------------------------------------ */

static void refused(const char *const *inputs, int gc, const char *words) {
    struct ld_opts o;
    struct tc_buf out;
    struct said s;
    int r;

    memset(&o, 0, sizeof(o));
    o.gc_sections = gc;
    tc_buf_init(&out);
    r = link_names(&o, inputs, &out, &s);
    CHECK(r == 1 && strstr(s.text, words) && out.len == 0);
    if(r != 1 || !strstr(s.text, words)) printf("  wanted \"%s\", status %d: %s", words, r, s.text);
    tc_buf_free(&out);
    CLEAN();
}

static void test_messages(void) {
    static const char *const undef[] = { "start.obj", "m_main.obj", "m_util.obj", "m_strong.obj", "m_asm.obj", "e_undef.obj",
                                         "liba1.lib", "liba2.lib", NULL };
    static const char *const dup[] = { "start.obj", "m_main.obj", "m_util.obj", "m_strong.obj", "m_asm.obj", "e_dup.obj",
                                       "liba1.lib", "liba2.lib", NULL };
    static const char *const got[] = { "start.obj", "m_main.obj", "m_util.obj", "m_strong.obj", "m_asm.obj", "e_got.obj",
                                       "liba1.lib", "liba2.lib", NULL };
    static const char *const tls[] = { "start.obj", "e_tls.obj", NULL };
    static const char *const group[] = { "start.obj", "e_group.obj", NULL };
    static const char *const x64[] = { "start.obj", "e_x64.obj", NULL };
    static const char *const prog[] = { "start.obj", "multi-gc.gnu", NULL };
    static const char *const text[] = { "start.obj", "m_main.obj.nm", NULL };
    static const char *const noentry[] = { "m_util.obj", NULL };
    static const char *const nolib[] = { "start.obj", "m_main.obj", "m_util.obj", "m_strong.obj", "m_asm.obj", "liba1.lib",
                                         NULL };
    struct ld_opts o;
    struct tc_buf out;
    struct tc_diag d;
    struct said s;

    refused(undef, 0, "e_undef.obj: error: in function 'needs_missing': undefined reference to 'missing_function'");
    refused(undef, 0, "e_undef.obj: error: in function 'needs_missing': undefined reference to 'missing_data'");
    refused(dup, 1, "e_dup.obj: error: multiple definition of 'pick': first in m_main.obj (.text.pick), and again here "
                    "(.text.pick)");
    refused(got, 0, "e_got.obj: error: .rel.text: relocation 0 is R_386_GOT32X, which this linker does not do");
    refused(tls, 0, "e_tls.obj: error: section .tdata.per_thread is thread-local storage");
    refused(group, 0, "e_group.obj: error: section .group is a section group (COMDAT)");
    refused(x64, 0, "e_x64.obj: error: not a 32-bit little-endian ELF file");
    refused(prog, 0, "multi-gc.gnu: error: not an object: a program, which cannot be linked again");
    refused(text, 0, "m_main.obj.nm: error: neither an object nor an archive");
    refused(noentry, 0, "ld: error: the entry symbol '_start' is not defined: a program starts with crt0.o");
    refused(nolib, 1, "liba1.lib(l_a.o): error: in function 'lib_a': undefined reference to 'lib_b'");

    /* with --gc-sections what nothing reaches is never looked at: the object with the missing function links */
    memset(&o, 0, sizeof(o));
    o.gc_sections = 1;
    tc_buf_init(&out);
    CHECK(link_names(&o, undef, &out, &s) == 0 && s.n == 0 && out.len > 0);
    CHECK(link_names(&o, got, &out, &s) == 0 && s.n == 0);
    o.entry = "no_such_entry";
    out.len = 0;
    CHECK(link_names(&o, multi, &out, &s) == 1 && strstr(s.text, "the entry symbol 'no_such_entry' is not defined"));
    diag_init(&d, &s);
    CHECK(ld_run(&o, NULL, 0, &out, &d) == 1 && strstr(s.text, "no input files"));
    tc_buf_free(&out);
    CLEAN();
}

/* libraries in any order, before the objects, twice, and without an index: the same program */
static void test_libraries(void) {
    static const char *const swapped[] = { "start.obj", "m_main.obj", "m_util.obj", "m_strong.obj", "m_asm.obj", "liba2.lib",
                                           "liba1.lib", NULL };
    static const char *const twice[] = { "start.obj", "m_main.obj", "m_util.obj", "m_strong.obj", "m_asm.obj", "liba1.lib",
                                         "liba2.lib", "liba1.lib", "liba2.lib", NULL };
    static const char *const noindex[] = { "start.obj", "m_main.obj", "m_util.obj", "m_strong.obj", "m_asm.obj",
                                           "noindex.lib", "liba2.lib", NULL };
    static const char *const first[] = { "liba1.lib", "liba2.lib", "start.obj", "m_main.obj", "m_util.obj", "m_strong.obj",
                                         "m_asm.obj", NULL };
    struct ld_opts o;
    struct tc_buf want, out, map;
    struct said s;
    u32 a = 0, b = 0, c = 0;

    memset(&o, 0, sizeof(o));
    o.gc_sections = 1;
    tc_buf_init(&want);
    tc_buf_init(&out);
    tc_buf_init(&map);
    CHECK(link_names(&o, multi, &want, &s) == 0);
    CHECK(link_names(&o, twice, &out, &s) == 0 && out.len == want.len && !memcmp(out.p, want.p, out.len));
    out.len = 0;
    CHECK(link_names(&o, noindex, &out, &s) == 0 && out.len == want.len && !memcmp(out.p, want.p, out.len));
    out.len = 0;
    CHECK(link_names(&o, first, &out, &s) == 0 && s.n == 0);
    CHECK(find_symbol(&out, "lib_a", &a, NULL, NULL) && find_symbol(&out, "lib_b", &b, NULL, NULL) &&
          find_symbol(&out, "lib_c", &c, NULL, NULL));
    out.len = 0;
    /* GNU's ld gives up on this order (lib_c is asked for after liba1 was read); here liba1 is read again */
    CHECK(link_names(&o, swapped, &out, &s) == 0 && s.n == 0);
    CHECK(find_symbol(&out, "lib_a", &a, NULL, NULL) && find_symbol(&out, "lib_b", &b, NULL, NULL) &&
          find_symbol(&out, "lib_c", &c, NULL, NULL) && a < b && b < c);
    CHECK(!find_symbol(&out, "lib_unused", NULL, NULL, NULL) && !find_symbol(&out, "long_named", NULL, NULL, NULL));

    /* the map: every part, the libraries' members by name, and what was left out */
    out.len = 0;
    o.map = &map;
    CHECK(link_names(&o, multi, &out, &s) == 0 && tc_buf_terminate(&map) == 0);
    CHECK(strstr(map.p, "entry _start at 0x40000000") && strstr(map.p, "\n.text ") && strstr(map.p, "\n.bss "));
    CHECK(strstr(map.p, "liba1.lib(l_a.o)") && strstr(map.p, "liba2.lib(l_b.o)") && strstr(map.p, " main\n"));
    CHECK(strstr(map.p, "left out (--gc-sections)") && strstr(map.p, ".text.never_called"));
    CHECK(!strstr(map.p, "l_unused.o"));
    map.len = 0;
    out.len = 0;
    CHECK(link_names(&o, commons_prog, &out, &s) == 0 && tc_buf_terminate(&map) == 0);
    CHECK(strstr(map.p, "(common)") && strstr(map.p, " com3\n") && strstr(map.p, "0x10 "));
    map.len = 0;
    out.len = 0;
    CHECK(link_names(&o, names_prog, &out, &s) == 0 && tc_buf_terminate(&map) == 0);
    CHECK(strstr(map.p, "__bss_start") && strstr(map.p, "(defined by the linker)"));
    tc_buf_free(&want);
    tc_buf_free(&out);
    tc_buf_free(&map);
    CLEAN();
}

/* A library of 20000 members, each of which needs the member before it: the worst order there is for a linker
   that walks the whole index again after every member it takes (20000 walks of 20000 symbols). Each entry of the
   index is visited once here. */
static void test_long_library(void) {
    enum { N = 20000 };
    static const unsigned char code[8] = { 0xe8, 0xfc, 0xff, 0xff, 0xff, 0xc3, 0x90, 0x90 };
    static char names[N][8], members[N][12];
    struct tc_buf *objs = calloc(N, sizeof(*objs)), start, lib, out;
    struct ar_file *f = calloc(N, sizeof(*f));
    struct bsec sec;
    struct bsym syms[2];
    struct brel rel;
    struct ld_input in[2];
    struct ld_opts o;
    struct tc_diag d;
    struct said s;
    u32 size = 0, first = 0, last = 0;
    int i;

    memset(&sec, 0, sizeof(sec));
    sec.name = ".text";
    sec.type = SHT_PROGBITS;
    sec.flags = AX;
    sec.align = 1;
    sec.data = code;
    sec.size = 8;
    memset(syms, 0, sizeof(syms));
    syms[0].bind = syms[1].bind = STB_GLOBAL;
    syms[0].type = STT_FUNC;
    syms[0].shndx = 1;
    rel.sec = 1;
    rel.off = 1;
    rel.sym = 2;
    rel.type = R_386_PC32;
    for(i = 0; i < N; i++) {
        snprintf(names[i], sizeof(names[i]), "s%d", i);
        snprintf(members[i], sizeof(members[i]), "m%d.o", i);
        syms[0].name = names[i];
        syms[1].name = i ? names[i - 1] : "";
        tc_buf_init(&objs[i]);
        build(&objs[i], &sec, 1, syms, i ? 2 : 1, &rel, i ? 1 : 0, NULL);
        f[i].name = members[i];
        f[i].data = objs[i].p;
        f[i].len = objs[i].len;
    }
    tc_buf_init(&start);
    tc_buf_init(&lib);
    tc_buf_init(&out);
    diag_init(&d, &s);
    CHECK(ar_update(AR_OP_REPLACE, "long.a", NULL, 0, f, N, 0, &lib, NULL, &d) == 0 && s.n == 0);
    sec.name = ".text.startup";
    syms[0].name = "_start";
    syms[1].name = names[N - 1];
    build(&start, &sec, 1, syms, 2, &rel, 1, NULL);
    in[0].name = "start.o";
    in[0].data = start.p;
    in[0].len = start.len;
    in[1].name = "long.a";
    in[1].data = lib.p;
    in[1].len = lib.len;
    memset(&o, 0, sizeof(o));
    CHECK(ld_run(&o, in, 2, &out, &d) == 0 && s.n == 0);
    CHECK(section_bytes(&out, ".text", NULL, &size) && size == 8 + N * 8);
    /* taken from the last to the first, so that is their order in the program */
    CHECK(find_symbol(&out, "s19999", &last, NULL, NULL) && find_symbol(&out, "s0", &first, NULL, NULL));
    CHECK(last == TC_LD_BASE + 8 && first == TC_LD_BASE + N * 8);
    for(i = 0; i < N; i++) tc_buf_free(&objs[i]);
    tc_buf_free(&start);
    tc_buf_free(&lib);
    tc_buf_free(&out);
    free(objs);
    free(f);
    CLEAN();
}

/* --- archives ----------------------------------------------------------------------------- */

static struct ar_file file_of(const char *member, const char *fixture) {
    const struct tc_buf *b = fix(fixture);
    struct ar_file f;

    f.name = member;
    f.data = b->p;
    f.len = b->len;
    return f;
}

static int same(const struct tc_buf *a, const struct tc_buf *b) {
    return a->len == b->len && !memcmp(a->p, b->p, a->len);
}

/* a text the tools wrote (ended with a 0 by tc_buf_terminate()) holds these words, or is them; never true of a
   buffer that a failed call left empty */
static int has(const struct tc_buf *b, const char *words) {
    return b->p && strstr(b->p, words) != NULL;
}

static int is(const struct tc_buf *b, const char *text) {
    return b->p && !strcmp(b->p, text);
}

/* --- where things are in the file, and in the symbol table ----------------------------------- */

/* field f (0 type, 4 offset, 8 address, 16 size in the file, 20 in memory, 24 rights, 28 alignment) of the
   program's n-th header */
static u32 header_word(const struct tc_buf *prog, unsigned n, unsigned f) {
    const unsigned char *p = (const unsigned char *)prog->p;

    if(prog->len < 52 || n >= tc_get16(p + 44) || tc_get32(p + 28) + (n + 1) * 32ul > prog->len) return U32_MAX;
    return tc_get32(p + tc_get32(p + 28) + n * 32 + f);
}

/* sh_offset of the program's section of that name; U32_MAX when it has none */
static u32 file_place(const struct tc_buf *prog, const char *name) {
    struct elf_view v;
    struct elf_sec sec;
    unsigned i;

    if(elf_open(&v, "program", prog->p, prog->len, NULL)) return U32_MAX;
    for(i = 1; i < v.shnum; i++) {
        elf_sec(&v, i, &sec);
        if(!strcmp(sec.name, name)) return sec.offset;
    }
    return U32_MAX;
}

/* the number of the symbol of that name in the program's table; 0 when it has none */
static u32 symbol_number(const struct tc_buf *prog, const char *name) {
    struct elf_view v;
    struct elf_sym y;
    u32 i;

    if(elf_open(&v, "program", prog->p, prog->len, NULL)) return 0;
    for(i = 1; i < v.nsym; i++) {
        elf_sym(&v, i, &y);
        if(!strcmp(y.name, name)) return i;
    }
    return 0;
}

/* What the section headers and the program headers say about the file, each value GNU's (the kept programs are
   held to them whole in test_links(); here each rule is written down once, so that a change to one is a failure
   that names it and not only another checksum):
     - a header with nothing in the file has the offset of its address within its page (0 for a .bss alone),
       and its section the place its bytes would have had;
     - zeroes at a header's end are said to be where that header's bytes end in the file, unaligned, however
       many sections of them there are;
     - a header's alignment is its most aligned section's when that is more than a page, and its bytes are
       placed in the file by that. */
static void test_file_places(void) {
    struct ld_opts o;
    struct tc_buf out;
    struct said s;

    memset(&o, 0, sizeof(o));
    tc_buf_init(&out);
    CHECK(link_names(&o, edge_a, &out, &s) == 0);               /* .text, and a .bss on a page of its own */
    CHECK(header_word(&out, 1, 4) == 0 && header_word(&out, 1, 16) == 0 && header_word(&out, 1, 8) == TC_LD_BASE + 0x1000);
    CHECK(file_place(&out, ".bss") == 0x2000 && header_word(&out, 1, 28) == 0x1000);
    out.len = 0;
    CHECK(link_names(&o, edge_c, &out, &s) == 0);               /* 15 bytes of code and data, then .bss at 0x10 */
    CHECK(file_place(&out, ".bss") == 0x100f && header_word(&out, 0, 16) == 0xf && header_word(&out, 0, 20) == 0x38);
    out.len = 0;
    CHECK(link_names(&o, orphans, &out, &s) == 0);              /* .bss and .mybss after it: the same place */
    CHECK(file_place(&out, ".bss") == 0x1034 && file_place(&out, ".mybss") == 0x1034);
    out.len = 0;
    CHECK(link_names(&o, edge_f, &out, &s) == 0);               /* data aligned to 8192 at 0x40001000 */
    CHECK(header_word(&out, 1, 28) == 0x2000 && header_word(&out, 1, 4) == 0x3000 && file_place(&out, ".data") == 0x3000);
    CHECK(header_word(&out, 0, 28) == 0x1000 && header_word(&out, 0, 4) == 0x1000);
    out.len = 0;
    CHECK(link_names(&o, gap_prog, &out, &s) == 0);             /* three headers: the hole is in neither */
    CHECK(header_word(&out, 2, 8) == TC_LD_BASE + 0x4000 && header_word(&out, 2, 4) == 0x4000 && header_word(&out, 2, 28) == 0x4000);
    CHECK(header_word(&out, 1, 16) == 4 && out.len < 0x5000);
    tc_buf_free(&out);
    CLEAN();
}

/* The shared symbols are in the program's table in the order the inputs first name them, whatever the entry is
   called: asking for the entry before anything is read gives it no place. (GNU's order is its hash table's, so
   no kept program can hold this; the order is written down here.) */
static void test_symbol_order(void) {
    static const unsigned char code[8] = { 0xb8, 0, 0, 0, 0, 0xc3, 0x90, 0x90 };
    static const struct bsec sec[] = { { ".text", SHT_PROGBITS, AX, 1, code, 8 } };
    static const struct bsym a_syms[] = { { "_start", 0, 0, STB_GLOBAL, STT_FUNC, 1 }, { "zeta", 0, 0, STB_GLOBAL, STT_NOTYPE, 0 },
                                          { "alpha", 4, 0, STB_GLOBAL, STT_FUNC, 1 } };
    static const struct bsym b_syms[] = { { "beta", 0, 0, STB_GLOBAL, STT_FUNC, 1 }, { "zeta", 2, 0, STB_GLOBAL, STT_FUNC, 1 },
                                          { "entry2", 4, 0, STB_GLOBAL, STT_FUNC, 1 } };
    static const struct brel rel[] = { { 1, 1, 2, R_386_32 } };
    static const char *const want[] = { "_start", "zeta", "alpha", "beta", "entry2" };
    struct tc_buf a, b, out, *list[2];
    struct ld_opts o;
    struct said s;
    unsigned k;
    int pass;

    tc_buf_init(&a);
    tc_buf_init(&b);
    tc_buf_init(&out);
    build(&a, sec, 1, a_syms, 3, rel, 1, NULL);
    build(&b, sec, 1, b_syms, 3, NULL, 0, NULL);
    list[0] = &a;
    list[1] = &b;
    for(pass = 0; pass < 2; pass++) {                           /* the entry _start, then the entry entry2 */
        memset(&o, 0, sizeof(o));
        o.entry = pass ? "entry2" : NULL;
        out.len = 0;
        CHECK(link_bufs(&o, list, 2, &out, &s) == 0 && s.n == 0);
        for(k = 0; k < 5; k++) CHECK(symbol_number(&out, want[k]) == k + 1);
    }
    /* the kept programs the review named: other_entry stays the fifteenth symbol, and user comes before _start */
    memset(&o, 0, sizeof(o));
    o.gc_sections = 1;
    o.entry = "other_entry";
    out.len = 0;
    CHECK(link_names(&o, multi, &out, &s) == 0 && symbol_number(&out, "other_entry") == 15);
    memset(&o, 0, sizeof(o));
    out.len = 0;
    CHECK(link_names(&o, entry_prog, &out, &s) == 0 && symbol_number(&out, "user") && symbol_number(&out, "_start"));
    CHECK(symbol_number(&out, "user") < symbol_number(&out, "_start"));
    tc_buf_free(&a);
    tc_buf_free(&b);
    tc_buf_free(&out);
    CLEAN();
}

/* --- libraries and what is not yet defined ------------------------------------------------- */

/* the first object and a library of one member (member.o), each made by build_x(), linked in that order (or the
   library first): where x ended up, and whether the member was taken (it defines "user", or "_start") */
static int link_x_lib(int first, int first_start, int member, int lib_first, u32 *size, const char **section, int *taken,
                      struct said *s) {
    static char kept[64];
    struct tc_buf oa, om, lib, out;
    struct ar_file f;
    struct ld_input in[2];
    struct ld_opts o;
    struct tc_diag d;
    int r;

    tc_buf_init(&oa);
    tc_buf_init(&om);
    tc_buf_init(&lib);
    tc_buf_init(&out);
    build_x(&oa, first, first_start);
    build_x(&om, member, !first_start);
    f.name = "member.o";
    f.data = om.p;
    f.len = om.len;
    diag_init(&d, s);
    CHECK(ar_update(AR_OP_REPLACE, "lib.a", NULL, 0, &f, 1, 0, &lib, NULL, &d) == 0 && s->n == 0);
    in[lib_first ? 1 : 0].name = "first.o";
    in[lib_first ? 1 : 0].data = exact_copy(oa.p, oa.len);
    in[lib_first ? 1 : 0].len = oa.len;
    in[lib_first ? 0 : 1].name = "lib.a";
    in[lib_first ? 0 : 1].data = exact_copy(lib.p, lib.len);
    in[lib_first ? 0 : 1].len = lib.len;
    memset(&o, 0, sizeof(o));
    diag_init(&d, s);
    r = ld_run(&o, in, 2, &out, &d);
    *size = 0;
    *section = "";
    if(!r && !find_symbol(&out, "x", NULL, size, section)) *section = "(none)";
    snprintf(kept, sizeof(kept), "%s", *section);
    *section = kept;
    *taken = !r && find_symbol(&out, first_start ? "user" : "_start", NULL, NULL, NULL);
    free((void *)in[0].data);
    free((void *)in[1].data);
    tc_buf_free(&oa);
    tc_buf_free(&om);
    tc_buf_free(&lib);
    tc_buf_free(&out);
    return r;
}

/* A common symbol takes the member of a library that defines it as data, as GNU's ld does (measured in the
   build's image, 11/26/26; the kept programs com-fn, com-kinds and lib-* are GNU's own links of the same cases):
   the toolchain's own compiler writes .comm for "int limit;", and the library's "int limit = 100;" is the value
   the program must see. A member that has it only as a common symbol, or weakly, is not taken for it, and
   neither is one that defines the name as a function: "int index;" in a program is not the C library's index(),
   and taking that member would put the program's variable on the library's code. What counts is the symbol's
   type and nothing else: a label without a type is data wherever it is, a function is none even in .data. And
   the library must be read after the common symbol appeared: one that came before it on the command line is
   not gone back to for it (it is for an undefined symbol). */
static void test_common_library(void) {
    struct said s;
    const char *sec;
    u32 size;
    int taken;

    CHECK(link_x_lib(X_COMMON8, 1, X_STRONG, 0, &size, &sec, &taken, &s) == 0 && taken && !strcmp(sec, ".data") && size == 4);
    CHECK(link_x_lib(X_COMMON8, 1, X_WEAK, 0, &size, &sec, &taken, &s) == 0 && !taken && !strcmp(sec, ".bss") && size == 8);
    CHECK(link_x_lib(X_COMMON8, 1, X_COMMON16, 0, &size, &sec, &taken, &s) == 0 && !taken && !strcmp(sec, ".bss") && size == 8);
    /* never a function's member, in code or in data; the common symbol stays what it was */
    CHECK(link_x_lib(X_COMMON8, 1, X_FUNC, 0, &size, &sec, &taken, &s) == 0 && !taken && !strcmp(sec, ".bss") && size == 8);
    CHECK(link_x_lib(X_COMMON8, 1, X_DATA_FUNC, 0, &size, &sec, &taken, &s) == 0 && !taken && !strcmp(sec, ".bss") && size == 8);
    CHECK(s.n == 0);
    /* a label without a type and an object are data, in code too, and an absolute value is; the definition
       keeps the common symbol's size when it has none of its own */
    CHECK(link_x_lib(X_COMMON8, 1, X_CODE_LABEL, 0, &size, &sec, &taken, &s) == 0 && taken && !strcmp(sec, ".text") && size == 8);
    CHECK(link_x_lib(X_COMMON8, 1, X_CODE_OBJECT, 0, &size, &sec, &taken, &s) == 0 && taken && !strcmp(sec, ".text") && size == 4);
    CHECK(link_x_lib(X_COMMON8, 1, X_DATA_LABEL, 0, &size, &sec, &taken, &s) == 0 && taken && !strcmp(sec, ".data") && size == 8);
    CHECK(link_x_lib(X_COMMON8, 1, X_ABS, 0, &size, &sec, &taken, &s) == 0 && taken && !strcmp(sec, "ABS"));
    /* the library first, the common symbol after it: nothing asked when the library was read, and it is not
       read again for a common symbol, whatever its member defines */
    CHECK(link_x_lib(X_COMMON8, 1, X_STRONG, 1, &size, &sec, &taken, &s) == 0 && !taken && !strcmp(sec, ".bss") && size == 8);
    CHECK(link_x_lib(X_COMMON8, 1, X_DATA_LABEL, 1, &size, &sec, &taken, &s) == 0 && !taken && !strcmp(sec, ".bss"));
    CHECK(link_x_lib(X_COMMON8, 1, X_FUNC, 1, &size, &sec, &taken, &s) == 0 && !taken && !strcmp(sec, ".bss"));
    /* undefined: any member that has it is taken, one that has it as a common symbol or as a function too,
       and from a library that came first as well (the libraries are searched again for what is undefined) */
    CHECK(link_x_lib(X_UNDEF, 1, X_COMMON16, 0, &size, &sec, &taken, &s) == 0 && taken && !strcmp(sec, ".bss") && size == 16);
    CHECK(link_x_lib(X_UNDEF, 1, X_WEAK, 0, &size, &sec, &taken, &s) == 0 && taken && !strcmp(sec, ".data"));
    CHECK(link_x_lib(X_UNDEF, 1, X_FUNC, 0, &size, &sec, &taken, &s) == 0 && taken && !strcmp(sec, ".text"));
    CHECK(link_x_lib(X_UNDEF, 1, X_STRONG, 1, &size, &sec, &taken, &s) == 0 && taken && !strcmp(sec, ".data"));
    /* a weak reference, or a definition of the program's own, takes nothing */
    CHECK(link_x_lib(X_WEAKREF, 1, X_STRONG, 0, &size, &sec, &taken, &s) == 0 && !taken && !strcmp(sec, "(none)"));
    CHECK(link_x_lib(X_WEAK, 1, X_STRONG, 0, &size, &sec, &taken, &s) == 0 && !taken && !strcmp(sec, ".data"));
    CHECK(link_x_lib(X_STRONG, 1, X_STRONG, 0, &size, &sec, &taken, &s) == 0 && !taken);

    /* the entry is asked for from the start: the start file may be the library's member, wherever the library is */
    CHECK(link_x_lib(X_STRONG, 0, X_UNDEF, 0, &size, &sec, &taken, &s) == 0 && taken && s.n == 0);
    CHECK(link_x_lib(X_STRONG, 0, X_UNDEF, 1, &size, &sec, &taken, &s) == 0 && taken && s.n == 0);
    CLEAN();
}

/* --- a name that is weak, or new, when a library's member makes it a common symbol ------------- */

enum { C_NONE, C_COMMON, C_WEAKREF, C_WEAKDEF, C_DATA, C_IFUNC };
enum { E_NONE, E_WEAKREF, E_GLOBAL, E_COMMON, E_WEAKDEF, E_ABS };

struct piece {                                  /* an object of the cases below */
    const char *name;                           /* how the tables name it */
    const char *defines;                        /* a function it defines, or NULL */
    const char *calls[2];                       /* what it refers to in earnest */
    int c;                                      /* what "c" is in it */
    int extra;                                  /* another name, new to the link: what kind */
};

static const struct piece pieces[] = {
    /* the programs' first objects */
    { "N", "_start", { "x", NULL }, C_NONE, E_NONE },           /* c is never named before the library */
    { "U", "_start", { "x", NULL }, C_WEAKREF, E_NONE },        /* a weak reference to c */
    { "D", "_start", { "x", NULL }, C_WEAKDEF, E_NONE },        /* a weak definition of c */
    { "R", "_start", { "r", "x" }, C_NONE, E_NONE },            /* asks for r and x */
    { "r", "_start", { "r", NULL }, C_NONE, E_NONE },           /* asks for r only */
    { "C", "_start", { NULL, NULL }, C_COMMON, E_NONE },        /* a common symbol of its own */
    /* the libraries' members */
    { "def", NULL, { NULL, NULL }, C_DATA, E_NONE },            /* "int c = 5;" */
    { "xc", "x", { NULL, NULL }, C_COMMON, E_NONE },            /* x, and "int c;" */
    { "xcu", "x", { "u", NULL }, C_COMMON, E_NONE },            /* the same, asking for u, which is new */
    { "udef", "u", { NULL, NULL }, C_NONE, E_NONE },
    { "wref", "r", { NULL, NULL }, C_WEAKREF, E_NONE },         /* r, with a weak reference to c */
    { "wdef", "r", { NULL, NULL }, C_WEAKDEF, E_NONE },         /* r, with a weak definition of c */
    { "wrefy", "r", { "x", NULL }, C_WEAKREF, E_NONE },         /* the same two, asking for x */
    { "wdefy", "r", { "x", NULL }, C_WEAKDEF, E_NONE },
    { "xc+weakref", "x", { NULL, NULL }, C_COMMON, E_WEAKREF }, /* xc with another new name, of each kind */
    { "xc+global", "x", { NULL, NULL }, C_COMMON, E_GLOBAL },
    { "xc+common", "x", { NULL, NULL }, C_COMMON, E_COMMON },
    { "xc+weakdef", "x", { NULL, NULL }, C_COMMON, E_WEAKDEF },
    { "xc+abs", "x", { NULL, NULL }, C_COMMON, E_ABS },
    { "ifn", NULL, { NULL, NULL }, C_IFUNC, E_NONE },           /* c, an indirect function */
};

static void build_piece(struct tc_buf *o, const struct piece *p) {
    static const unsigned char code[16] = { 0xb8, 0, 0, 0, 0, 0xb8, 0, 0, 0, 0, 0xb8, 0, 0, 0, 0, 0xc3 };
    static const unsigned char five[8] = { 5, 0, 0, 0, 9, 0, 0, 0 };
    struct bsec secs[2];
    struct bsym syms[6];
    struct brel rels[3];
    unsigned nsyms = 0, nrels = 0, i;

    memset(secs, 0, sizeof(secs));
    memset(syms, 0, sizeof(syms));
    memset(rels, 0, sizeof(rels));
    secs[0].name = ".text";
    secs[0].type = SHT_PROGBITS;
    secs[0].flags = AX;
    secs[0].align = 1;
    secs[0].data = code;
    secs[0].size = 16;
    secs[1].name = ".data";
    secs[1].type = SHT_PROGBITS;
    secs[1].flags = AW;
    secs[1].align = 4;
    secs[1].data = five;
    secs[1].size = 8;
    if(p->defines) {
        syms[nsyms].name = p->defines;
        syms[nsyms].bind = STB_GLOBAL;
        syms[nsyms].type = STT_FUNC;
        syms[nsyms++].shndx = 1;
    }
    for(i = 0; i < 2 && p->calls[i]; i++) {
        syms[nsyms].name = p->calls[i];
        syms[nsyms++].bind = STB_GLOBAL;
        rels[nrels].sec = 1;
        rels[nrels].off = 1 + 5 * nrels;
        rels[nrels].sym = nsyms;
        rels[nrels++].type = R_386_32;
    }
    if(p->c != C_NONE) {
        syms[nsyms].name = "c";
        syms[nsyms].bind = p->c == C_WEAKREF || p->c == C_WEAKDEF ? STB_WEAK : STB_GLOBAL;
        syms[nsyms].type = p->c == C_WEAKREF ? STT_NOTYPE : p->c == C_IFUNC ? STT_GNU_IFUNC : STT_OBJECT;
        syms[nsyms].size = p->c == C_WEAKREF || p->c == C_IFUNC ? 0 : 4;
        syms[nsyms].value = p->c == C_COMMON ? 4 : p->c == C_WEAKDEF ? 4 : 0;
        syms[nsyms].shndx = p->c == C_COMMON ? SHN_COMMON : p->c == C_WEAKREF ? SHN_UNDEF : p->c == C_IFUNC ? 1 : 2;
        nsyms++;
        if(p->c == C_WEAKREF || p->c == C_COMMON) {     /* and it refers to c */
            rels[nrels].sec = 1;
            rels[nrels].off = 1 + 5 * nrels;
            rels[nrels].sym = nsyms;
            rels[nrels++].type = R_386_32;
        }
    }
    if(p->extra != E_NONE) {
        syms[nsyms].name = "another";
        syms[nsyms].bind = p->extra == E_WEAKREF || p->extra == E_WEAKDEF ? STB_WEAK : STB_GLOBAL;
        syms[nsyms].shndx = p->extra == E_WEAKREF ? SHN_UNDEF : p->extra == E_COMMON ? SHN_COMMON :
                            p->extra == E_ABS ? SHN_ABS : 1;
        syms[nsyms].value = p->extra == E_COMMON ? 4 : p->extra == E_ABS ? 5 : 0;
        syms[nsyms].size = p->extra == E_COMMON ? 4 : 0;
        nsyms++;
    }
    build(o, secs, 2, syms, nsyms, rels, nrels, NULL);
}

/* The program's first object and a library of the members named (in that order), linked: 'D' when the library's
   def was taken for c (c is in .data with def's value), 'B' when c stayed a common symbol, '?' otherwise */
static char cell(const char *first, const char *members, int *status) {
    struct tc_buf objs[8], lib, out;
    struct ar_file f[8];
    struct ld_input in[2];
    struct ld_opts o;
    struct tc_diag d;
    struct said s;
    static char names[8][16];
    const char *section = "";
    const unsigned char *data;
    u32 value = 0, addr = 0;
    unsigned n = 0, i, k;
    char got = '?';

    tc_buf_init(&lib);
    tc_buf_init(&out);
    for(k = 0; k < sizeof(pieces) / sizeof(pieces[0]); k++) if(!strcmp(pieces[k].name, first)) break;
    tc_buf_init(&objs[0]);
    build_piece(&objs[0], &pieces[k]);
    while(*members) {
        size_t len = strcspn(members, " ");

        for(k = 0; k < sizeof(pieces) / sizeof(pieces[0]); k++)
            if(strlen(pieces[k].name) == len && !memcmp(pieces[k].name, members, len)) break;
        n++;
        tc_buf_init(&objs[n]);
        build_piece(&objs[n], &pieces[k]);
        snprintf(names[n], sizeof(names[n]), "%s.o", pieces[k].name);
        f[n - 1].name = names[n];
        f[n - 1].data = objs[n].p;
        f[n - 1].len = objs[n].len;
        members += len;
        while(*members == ' ') members++;
    }
    diag_init(&d, &s);
    CHECK(ar_update(AR_OP_REPLACE, "lib.a", NULL, 0, f, (int)n, 0, &lib, NULL, &d) == 0 && s.n == 0);
    in[0].name = "first.o";
    in[0].data = exact_copy(objs[0].p, objs[0].len);
    in[0].len = objs[0].len;
    in[1].name = "lib.a";
    in[1].data = exact_copy(lib.p, lib.len);
    in[1].len = lib.len;
    memset(&o, 0, sizeof(o));
    diag_init(&d, &s);
    *status = ld_run(&o, in, 2, &out, &d);
    if(!*status && find_symbol(&out, "c", &value, NULL, &section)) {
        data = section_bytes(&out, ".data", &addr, NULL);
        if(!strcmp(section, ".bss")) got = 'B';
        else if(!strcmp(section, ".data") && data && tc_get32(data + (value - addr)) == 5) got = 'D';
        else if(!strcmp(section, ".data")) got = 'W';   /* the weak definition's value: nothing replaced it */
    }
    free((void *)in[0].data);
    free((void *)in[1].data);
    for(i = 0; i <= n; i++) tc_buf_free(&objs[i]);
    tc_buf_free(&lib);
    tc_buf_free(&out);
    return got;
}

/* What GNU's ld does when a member of a library makes c a common symbol and a member of the same library defines
   c as data, by what c was before and where the members stand: measured in the build's image (11/30/26), every
   line below; the kept programs weak-* and same-* are GNU's own links of the first thirteen. GNU's ld walks a
   library's index, takes what is asked for, and walks again only when a member it took brought a name new to
   the link that is undefined or common, or asked in earnest for a name so far only weakly referred to. A member
   that makes a known weak name common is no reason to walk again, so the defining member that stands before it
   is not taken; and an entry a walk passed while its name had a weak definition is never looked at again. */
static void test_weak_then_common(void) {
    static const struct { const char *first, *members; char want; } cases[] = {
        /* the nine cells: c never named, weakly referred to, weakly defined, against three libraries */
        { "N", "def xc", 'D' }, { "N", "def xcu udef", 'D' }, { "N", "xc def", 'D' },
        { "U", "def xc", 'B' }, { "U", "def xcu udef", 'D' }, { "U", "xc def", 'D' },
        { "D", "def xc", 'B' }, { "D", "def xcu udef", 'B' }, { "D", "xc def", 'D' },
        /* the weak name comes from an earlier member of the same library: the four orders, and three more */
        { "R", "def wref xc", 'B' }, { "R", "wref def xc", 'B' }, { "R", "def wdef xc", 'B' }, { "R", "wdef def xc", 'B' },
        { "R", "xc def wref", 'D' }, { "R", "wref xc def", 'D' }, { "R", "wdef xc def", 'D' },
        /* with a walk again (xcu asks for u): the entry passed while c was weakly defined is dead, the one passed
           before the weak definition came is not, and a weak reference kills nothing */
        { "R", "def wdef xcu udef", 'D' }, { "R", "wdef def xcu udef", 'B' },
        { "R", "def wref xcu udef", 'D' }, { "R", "wref def xcu udef", 'D' },
        /* the weak name comes in the first walk and the common symbol in the second */
        { "r", "xc def wdefy", 'D' }, { "r", "xc wdefy def", 'B' }, { "r", "def xc wdefy", 'B' },
        { "r", "xc def wrefy", 'D' }, { "r", "xc wrefy def", 'D' }, { "r", "def xc wrefy", 'B' },
        /* what makes GNU's ld walk again: of a new name, only a common symbol (and an undefined one, above) */
        { "U", "def xc+weakref", 'B' }, { "U", "def xc+global", 'B' }, { "U", "def xc+common", 'D' },
        { "U", "def xc+weakdef", 'B' }, { "U", "def xc+abs", 'B' },
        /* a member that defines c as an indirect function is not data: not taken, and the link does not fail */
        { "C", "ifn", 'B' },
    };
    unsigned i;
    int status;
    char got;

    for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        got = cell(cases[i].first, cases[i].members, &status);
        CHECK(status == 0 && got == cases[i].want);
        if(status || got != cases[i].want)
            printf("  %s [%s]: %c (status %d), GNU's ld %c\n", cases[i].first, cases[i].members, got, status, cases[i].want);
    }
    CLEAN();
}

/* Under --gc-sections a common symbol has room only when something that is kept refers to it: GNU's ld leaves
   out the ones nothing reaches (measured: ".comm unused,4096,4096" beside a 4-byte .bss gives a .bss of 4 bytes),
   and one that only dropped code refers to. Without --gc-sections every common symbol is kept. */
static void test_unused_commons(void) {
    static const unsigned char code[16] = { 0xb8, 0, 0, 0, 0, 0xb8, 0, 0, 0, 0, 0xc3, 0x90, 0x90, 0x90, 0x90, 0x90 };
    static const struct bsec secs[] = {
        { ".text.startup", SHT_PROGBITS, AX, 1, code, 16 }, { ".text.dead", SHT_PROGBITS, AX, 1, code, 16 },
        { ".bss", SHT_NOBITS, AW, 4, NULL, 4 },
    };
    static const struct bsym syms[] = {
        { "_start", 0, 0, STB_GLOBAL, STT_FUNC, 1 }, { "dead", 0, 0, STB_GLOBAL, STT_FUNC, 2 }, { "v", 0, 4, STB_GLOBAL, STT_OBJECT, 3 },
        { "unused", 4096, 4096, STB_GLOBAL, STT_OBJECT, SHN_COMMON }, { "deadc", 64, 64, STB_GLOBAL, STT_OBJECT, SHN_COMMON },
        { "livec", 8, 8, STB_GLOBAL, STT_OBJECT, SHN_COMMON },
    };
    static const struct brel rels[] = { { 1, 1, 3, R_386_32 }, { 1, 6, 6, R_386_32 }, { 2, 1, 5, R_386_32 } };
    struct tc_buf o, out, map, *list[1];
    struct ld_opts opts;
    struct said s;
    u32 v = 0, livec = 0, size = 0, addr = 0;

    tc_buf_init(&o);
    tc_buf_init(&out);
    tc_buf_init(&map);
    build(&o, secs, 3, syms, 6, rels, 3, NULL);
    list[0] = &o;
    memset(&opts, 0, sizeof(opts));
    opts.gc_sections = 1;
    opts.map = &map;
    CHECK(link_bufs(&opts, list, 1, &out, &s) == 0 && s.n == 0 && tc_buf_terminate(&map) == 0);
    CHECK(section_bytes(&out, ".bss", &addr, &size) && addr == TC_LD_BASE + 0x1000 && size == 12);
    CHECK(find_symbol(&out, "livec", &livec, NULL, NULL) && livec == addr && find_symbol(&out, "v", &v, NULL, NULL) && v == addr + 8);
    CHECK(!find_symbol(&out, "unused", NULL, NULL, NULL) && !find_symbol(&out, "deadc", NULL, NULL, NULL));
    CHECK(has(&map, "left out") && has(&map, "0x1000     unused\n") && has(&map, "0x40       deadc\n"));
    out.len = 0;
    opts.gc_sections = 0;
    opts.map = NULL;
    CHECK(link_bufs(&opts, list, 1, &out, &s) == 0 && s.n == 0);
    CHECK(section_bytes(&out, ".bss", &addr, &size) && size > 0x1000 && find_symbol(&out, "unused", NULL, NULL, NULL) &&
          find_symbol(&out, "deadc", NULL, NULL, NULL));
    tc_buf_free(&o);
    tc_buf_free(&out);
    tc_buf_free(&map);
    CLEAN();
}

/* A library's member that is an ELF file of another kind (an object for another machine, a program) is passed
   over with a warning that names it, and the link goes on. One whose header says it is an i386 object and that
   cannot be read as one is damaged: that is an error with the member's name, whether anything needs it or not,
   since what only it defined would otherwise be missing without a word, or a zero where a program's common
   symbol was to be the library's value. A member that is no ELF file at all is nothing to a linker, and an
   archive with no members at all (the C library's libm.a is one) is a library that gives nothing. */
static void test_foreign_member(void) {
    static const char *const members[][2] = { { "l_a.o", "l_a.obj" }, { "x64.o", "e_x64.obj" }, { "l_c.o", "l_c.obj" },
                                              { "prog.o", "edge-e.gnu" }, { "cut.o", "l_unused.obj" } };
    struct ar_file f[6];
    struct ld_input in[8];
    struct ld_opts o;
    struct tc_buf lib, out, want;
    struct tc_diag d;
    struct said s;
    void *copy;
    int i, n;

    tc_buf_init(&lib);
    tc_buf_init(&out);
    tc_buf_init(&want);
    for(i = 0; i < 5; i++) f[i] = file_of(members[i][0], members[i][1]);
    f[5].name = "notes.txt";
    f[5].data = "a text file in a library\n";
    f[5].len = 25;
    f[4].len = 300;                                     /* its section headers are past this */
    diag_init(&d, &s);
    CHECK(ar_update(AR_OP_REPLACE, "odd.a", NULL, 0, f, 6, 0, &lib, NULL, &d) == 0 && s.n == 3 && d.warnings == 3 && d.errors == 0);
    CHECK(strstr(s.text, "x64.o: warning: left out of the index: not a 32-bit little-endian ELF file"));
    CHECK(strstr(s.text, "prog.o: warning: left out of the index: not an object"));
    CHECK(strstr(s.text, "cut.o: warning: left out of the index: the section headers lie outside the file"));
    memset(&o, 0, sizeof(o));
    o.gc_sections = 1;
    for(n = 0; n < 5; n++) in[n] = input_of(multi[n]);
    in[5].name = "odd.a";
    in[6] = input_of("liba2.lib");

    /* the damaged member: an error that names it, and no program, though nothing needs what it had */
    copy = exact_copy(lib.p, lib.len);
    in[5].data = copy;
    in[5].len = lib.len;
    diag_init(&d, &s);
    CHECK(ld_run(&o, in, 7, &out, &d) == 1 && d.errors == 1 && out.len == 0);
    CHECK(strstr(s.text, "odd.a(cut.o): error: the section headers lie outside the file"));
    CHECK(strstr(s.text, "odd.a(x64.o): warning: passed over: not a 32-bit little-endian ELF file"));
    free(copy);

    /* without it: the foreign object and the program are passed over, each with a warning, and the program is
       the one the same line links without them */
    lib.len = 0;
    diag_init(&d, &s);
    CHECK(ar_update(AR_OP_REPLACE, "odd.a", NULL, 0, f, 4, 0, &lib, NULL, &d) == 0 && d.warnings == 2);
    f[4] = f[5];
    lib.len = 0;
    CHECK(ar_update(AR_OP_REPLACE, "odd.a", NULL, 0, f, 5, 0, &lib, NULL, &d) == 0);
    copy = exact_copy(lib.p, lib.len);
    in[5].data = copy;
    in[5].len = lib.len;
    diag_init(&d, &s);
    CHECK(ld_run(&o, in, 7, &out, &d) == 0 && s.n == 2 && d.warnings == 2 && d.errors == 0);
    CHECK(strstr(s.text, "odd.a(x64.o): warning: passed over: not a 32-bit little-endian ELF file"));
    CHECK(strstr(s.text, "odd.a(prog.o): warning: passed over: not an object"));
    CHECK(link_names(&o, multi, &want, &s) == 0 && same(&out, &want));
    free(copy);

    /* a program's common symbol that only a damaged member defines: the link fails, it does not give a zero */
    {
        struct tc_buf first, member;
        struct ar_file one;
        struct ld_input two[2];

        tc_buf_init(&first);
        tc_buf_init(&member);
        build_x(&first, X_COMMON8, 1);
        build_x(&member, X_STRONG, 0);
        one.name = "member.o";
        one.data = member.p;
        one.len = member.len - 40;                      /* its last section header is cut off */
        lib.len = 0;
        out.len = 0;
        diag_init(&d, &s);
        CHECK(ar_update(AR_OP_REPLACE, "lib.a", NULL, 0, &one, 1, 0, &lib, NULL, &d) == 0 && d.warnings == 1);
        two[0].name = "first.o";
        two[0].data = exact_copy(first.p, first.len);
        two[0].len = first.len;
        two[1].name = "lib.a";
        two[1].data = exact_copy(lib.p, lib.len);
        two[1].len = lib.len;
        memset(&o, 0, sizeof(o));
        diag_init(&d, &s);
        CHECK(ld_run(&o, two, 2, &out, &d) == 1 && d.errors == 1 && out.len == 0 && strstr(s.text, "lib.a(member.o): error: "));
        free((void *)two[0].data);
        free((void *)two[1].data);

        /* an archive with nothing in it, and one with only a text file: libraries that give nothing */
        two[1].name = "libm.a";
        two[1].data = exact_copy("!<arch>\n", 8);
        two[1].len = 8;
        two[0].data = exact_copy(first.p, first.len);
        diag_init(&d, &s);
        CHECK(ld_run(&o, two, 2, &out, &d) == 0 && s.n == 0 && out.len > 0);
        free((void *)two[1].data);
        lib.len = 0;
        out.len = 0;
        CHECK(ar_update(AR_OP_REPLACE, "txt.a", NULL, 0, &f[5], 1, 0, &lib, NULL, &d) == 0 && s.n == 0);
        two[1].name = "txt.a";
        two[1].data = exact_copy(lib.p, lib.len);
        two[1].len = lib.len;
        CHECK(ld_run(&o, two, 2, &out, &d) == 0 && s.n == 0 && out.len > 0);
        free((void *)two[0].data);
        free((void *)two[1].data);
        tc_buf_free(&first);
        tc_buf_free(&member);
    }
    tc_buf_free(&lib);
    tc_buf_free(&out);
    tc_buf_free(&want);
    CLEAN();
}

/* A symbol may lie outside its section: "table + 400" as a biased base, "table - 4". GNU's as writes them, the
   format sets no bound, and the value is only ever added to an address. ld links them, nm lists them, and ar's
   index has them. */
static void test_symbols_outside(void) {
    static const unsigned char code[8] = { 0xb8, 0, 0, 0, 0, 0xc3, 0x90, 0x90 };
    static const struct bsec secs[] = {
        { ".text.startup", SHT_PROGBITS, AX, 1, code, 8 },
        { ".data", SHT_PROGBITS, AW, 4, NULL, 16 },
    };
    static const struct bsym syms[] = {
        { "_start", 0, 6, STB_GLOBAL, STT_FUNC, 1 },
        { "table", 0, 16, STB_GLOBAL, STT_OBJECT, 2 },
        { "biased", 400, 0, STB_GLOBAL, STT_NOTYPE, 2 },
        { "before", 0xfffffffcul, 0, STB_GLOBAL, STT_NOTYPE, 2 },
    };
    static const struct brel rels[] = { { 1, 1, 3, R_386_32 } };
    struct tc_buf o, out, lib, text, *list[1];
    struct ar_file f;
    struct nm_opts no;
    struct tc_diag d;
    struct said s;
    const unsigned char *code_out;
    u32 table = 0, v = 0;

    tc_buf_init(&o);
    tc_buf_init(&out);
    tc_buf_init(&lib);
    tc_buf_init(&text);
    build(&o, secs, 2, syms, 4, rels, 1, NULL);
    list[0] = &o;
    CHECK(link_bufs(NULL, list, 1, &out, &s) == 0 && s.n == 0);
    if(s.n) printf("  %s", s.text);
    CHECK(find_symbol(&out, "table", &table, NULL, NULL) && table == TC_LD_BASE + 0x1000);
    CHECK(find_symbol(&out, "biased", &v, NULL, NULL) && v == table + 400);
    CHECK(find_symbol(&out, "before", &v, NULL, NULL) && v == table - 4);
    code_out = section_bytes(&out, ".text", NULL, NULL);
    CHECK(code_out && tc_get32(code_out + 1) == table + 400);
    memset(&no, 0, sizeof(no));
    diag_init(&d, &s);
    CHECK(nm_list(&no, "b.o", o.p, o.len, 0, &text, &d) == 0 && s.n == 0 && tc_buf_terminate(&text) == 0);
    CHECK(has(&text, "fffffffc D before\n") && has(&text, "00000190 D biased\n"));
    f.name = "b.o";
    f.data = o.p;
    f.len = o.len;
    CHECK(ar_update(AR_OP_REPLACE, "b.a", NULL, 0, &f, 1, 0, &lib, NULL, &d) == 0 && s.n == 0);
    CHECK(lib.len > 80 && lib.p[8] == '/' && tc_get32(lib.p + 68) == 0x04000000ul);        /* an index of four symbols */
    tc_buf_free(&o);
    tc_buf_free(&out);
    tc_buf_free(&lib);
    tc_buf_free(&text);
    CLEAN();
}

/* --- names that are made to collide, and a count of steps ---------------------------------- */

/* n names whose FNV-1a hashes agree in their low 20 bits (the reviewer's collide.c: a last character that makes
   them so), 10 characters each with the 0 */
static char *colliding_names(unsigned n) {
    const u32 prime = 16777619ul, mask = 0xffffful;
    char *names = malloc((size_t)n * 10);
    u32 inv = prime, want, h, c, i;
    unsigned found = 0;
    int j, k;

    for(k = 0; k < 5; k++) inv = (inv * ((2 - prime * inv) & U32_MAX)) & U32_MAX;       /* the prime's inverse mod 2^32 */
    want = (0x12345ul * inv) & mask;
    for(i = 0; found < n; i++) {
        char *t = names + (size_t)found * 10;

        snprintf(t, 9, "s%07lx", i);
        h = 2166136261ul;
        for(j = 0; j < 8; j++) h = ((h ^ (unsigned char)t[j]) * prime) & U32_MAX;
        c = (h ^ want) & 0xff;
        if(c < 0x21 || c > 0x7e || ((h ^ c) & mask) != want) continue;
        t[8] = (char)c;
        t[9] = 0;
        found++;
    }
    return names;
}

/* The linker's searches take a bounded number of steps whatever the names are. 20,000 names whose hashes agree
   in their low 20 bits were one chain of a hash table: 200 million steps to link the object that defines them,
   and as many again for the library whose index has them. In a balanced tree and a sorted index each lookup is a
   few dozen. The count is ld_steps; no clock is read. */
static void test_colliding_names(void) {
    enum { N = 20000, ASKED = 2000 };
    char *names = colliding_names(N);
    struct bsec sec[1];
    struct bsym *syms = calloc(N + 1, sizeof(*syms));
    struct brel *rels = calloc(ASKED, sizeof(*rels));
    struct tc_buf obj, start, lib, out, *list[1];
    struct ar_file f;
    struct ld_input in[2];
    struct ld_opts o;
    struct tc_diag d;
    struct said s;
    u32 v = 0, text = 0;
    unsigned i;

    memset(sec, 0, sizeof(sec));
    sec[0].name = ".text";
    sec[0].type = SHT_PROGBITS;
    sec[0].flags = AX;
    sec[0].align = 4;
    sec[0].size = N * 4;
    for(i = 0; i < N; i++) {
        syms[i].name = names + (size_t)i * 10;
        syms[i].bind = STB_GLOBAL;
        syms[i].type = STT_FUNC;
        syms[i].shndx = 1;
        syms[i].value = i * 4;
    }
    syms[N].name = "_start";
    syms[N].bind = STB_GLOBAL;
    syms[N].shndx = 1;
    tc_buf_init(&obj);
    tc_buf_init(&start);
    tc_buf_init(&lib);
    tc_buf_init(&out);
    build(&obj, sec, 1, syms, N + 1, NULL, 0, NULL);
    list[0] = &obj;
    ld_steps = 0;
    CHECK(link_bufs(NULL, list, 1, &out, &s) == 0 && s.n == 0);
    CHECK(ld_steps < 100ul * N);
    if(ld_steps >= 100ul * N) printf("  %lu steps for %d colliding names in an object\n", ld_steps, N);
    CHECK(find_symbol(&out, names + 10 * 12345, &v, NULL, NULL) && v == TC_LD_BASE + 4 * 12345);

    /* the same names in a library's index, and a program that asks for 2000 of them */
    obj.len = 0;
    build(&obj, sec, 1, syms, N, NULL, 0, NULL);
    f.name = "many.o";
    f.data = obj.p;
    f.len = obj.len;
    diag_init(&d, &s);
    CHECK(ar_update(AR_OP_REPLACE, "many.a", NULL, 0, &f, 1, 0, &lib, NULL, &d) == 0 && s.n == 0);
    sec[0].name = ".text.startup";
    sec[0].size = ASKED * 4;
    syms[0].name = "_start";
    syms[0].type = STT_NOTYPE;
    syms[0].value = 0;
    for(i = 0; i < ASKED; i++) {
        syms[i + 1].name = names + (size_t)(i * 7) * 10;
        syms[i + 1].shndx = SHN_UNDEF;
        syms[i + 1].value = 0;
        syms[i + 1].type = STT_NOTYPE;
        rels[i].sec = 1;
        rels[i].off = i * 4;
        rels[i].sym = i + 2;
        rels[i].type = R_386_32;
    }
    build(&start, sec, 1, syms, ASKED + 1, rels, ASKED, NULL);
    in[0].name = "start.o";
    in[0].data = exact_copy(start.p, start.len);
    in[0].len = start.len;
    in[1].name = "many.a";
    in[1].data = exact_copy(lib.p, lib.len);
    in[1].len = lib.len;
    memset(&o, 0, sizeof(o));
    out.len = 0;
    diag_init(&d, &s);
    ld_steps = 0;
    CHECK(ld_run(&o, in, 2, &out, &d) == 0 && s.n == 0);
    CHECK(ld_steps < 100ul * N);
    if(ld_steps >= 100ul * N) printf("  %lu steps for %d colliding names in a library\n", ld_steps, N);
    CHECK(find_symbol(&out, names + 10 * 7, &v, NULL, NULL) && section_bytes(&out, ".text", &text, NULL) &&
          v == text + ASKED * 4 + 4 * 7);
    free((void *)in[0].data);
    free((void *)in[1].data);
    tc_buf_free(&obj);
    tc_buf_free(&start);
    tc_buf_free(&lib);
    tc_buf_free(&out);
    free(syms);
    free(rels);
    free(names);
    CLEAN();
}

/* The map of an object with 20,000 sections and a symbol in each: each symbol is passed once (a search of all
   the symbols for every section was 400 million steps here, and 11 seconds for 60,000) */
static void test_map_steps(void) {
    enum { N = 20000 };
    static char names[N][8];
    struct bsec *secs = calloc(N, sizeof(*secs));
    struct bsym *syms = calloc(N, sizeof(*syms));
    struct tc_buf o, out, map, *list[1];
    struct ld_opts opts;
    struct said s;
    unsigned i;

    for(i = 0; i < N; i++) {
        snprintf(names[i], sizeof(names[i]), i ? "m%u" : "_start", i);
        secs[i].name = i ? ".text.part" : ".text.startup";
        secs[i].type = SHT_PROGBITS;
        secs[i].flags = AX;
        secs[i].align = 1;
        secs[i].size = 2;
        syms[i].name = names[i];
        syms[i].bind = STB_GLOBAL;
        syms[i].type = STT_FUNC;
        syms[i].shndx = i + 1;
    }
    tc_buf_init(&o);
    tc_buf_init(&out);
    tc_buf_init(&map);
    build(&o, secs, N, syms, N, NULL, 0, NULL);
    list[0] = &o;
    memset(&opts, 0, sizeof(opts));
    opts.map = &map;
    ld_steps = 0;
    CHECK(link_bufs(&opts, list, 1, &out, &s) == 0 && s.n == 0 && tc_buf_terminate(&map) == 0);
    CHECK(ld_steps < 100ul * N);
    if(ld_steps >= 100ul * N) printf("  %lu steps for the map of %d sections\n", ld_steps, N);
    CHECK(has(&map, " m19999\n") && has(&map, " m1\n"));
    tc_buf_free(&o);
    tc_buf_free(&out);
    tc_buf_free(&map);
    free(secs);
    free(syms);
    CLEAN();
}

/* Sections of names of their own are put in the order in which each first has something kept. Looking that up
   for every comparison of the sort walked the inputs --gc-sections had dropped again and again: 1,024 such
   sections given by 400 objects, none of them reached, were 200 million steps. It is looked up once a section,
   and ld_steps counts the walk and the sort. */
static void test_order_steps(void) {
    enum { SECTIONS = 1024, OBJECTS = 400 };
    static const unsigned char code[8] = { 0xc3, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
    static char names[SECTIONS][8];
    static const struct bsec start_sec[] = { { ".text.startup", SHT_PROGBITS, AX, 1, code, 8 } };
    static const struct bsym start_sym[] = { { "_start", 0, 1, STB_GLOBAL, STT_FUNC, 1 } };
    struct bsec *secs = calloc(SECTIONS, sizeof(*secs));
    struct ld_input *in = calloc(OBJECTS + 1, sizeof(*in));
    struct tc_buf start, part, out;
    struct ld_opts o;
    struct tc_diag d;
    struct said s;
    void *copy_start, *copy_part;
    unsigned i;

    for(i = 0; i < SECTIONS; i++) {
        snprintf(names[i], sizeof(names[i]), "own%u", i);
        secs[i].name = names[i];
        secs[i].type = SHT_PROGBITS;
        secs[i].flags = SHF_ALLOC;
        secs[i].align = 1;
        secs[i].size = 1;
    }
    tc_buf_init(&start);
    tc_buf_init(&part);
    tc_buf_init(&out);
    build(&start, start_sec, 1, start_sym, 1, NULL, 0, NULL);
    build(&part, secs, SECTIONS, NULL, 0, NULL, 0, NULL);
    copy_start = exact_copy(start.p, start.len);
    copy_part = exact_copy(part.p, part.len);
    in[0].name = "start.o";
    in[0].data = copy_start;
    in[0].len = start.len;
    for(i = 1; i <= OBJECTS; i++) {                     /* the same object 400 times: it defines no symbol */
        in[i].name = "part.o";
        in[i].data = copy_part;
        in[i].len = part.len;
    }
    memset(&o, 0, sizeof(o));
    o.gc_sections = 1;
    diag_init(&d, &s);
    ld_steps = 0;
    CHECK(ld_run(&o, in, OBJECTS + 1, &out, &d) == 0 && s.n == 0);
    CHECK(ld_steps < 4ul * SECTIONS * OBJECTS);
    if(ld_steps >= 4ul * SECTIONS * OBJECTS) printf("  %lu steps to order %d sections of %d objects\n", ld_steps, SECTIONS, OBJECTS);
    /* and with everything kept, the order is the one they were given in */
    o.gc_sections = 0;
    out.len = 0;
    ld_steps = 0;
    CHECK(ld_run(&o, in, 3, &out, &d) == 0 && s.n == 0 && ld_steps < 4ul * SECTIONS * 2 + 100);
    CHECK(file_place(&out, "own0") < file_place(&out, "own1") && file_place(&out, "own1022") < file_place(&out, "own1023"));
    free(copy_start);
    free(copy_part);
    free(secs);
    free(in);
    tc_buf_free(&start);
    tc_buf_free(&part);
    tc_buf_free(&out);
    CLEAN();
}

/* --- names from a file on their way to a terminal ----------------------------------------- */

/* A member, a symbol and a section named with an escape sequence that clears the screen: ar, nm and ld print
   the names with every control character written out as \xNN, in listings, in the map and in messages. */
static void test_escaped_names(void) {
    static const unsigned char code[8] = { 0xb8, 0, 0, 0, 0, 0xc3, 0x90, 0x90 };
    static const struct bsec secs[] = { { ".text\033[2J", SHT_PROGBITS, AX, 1, code, 8 } };
    static const struct bsym syms[] = { { "_start", 0, 0, STB_GLOBAL, STT_FUNC, 1 }, { "sy\033[2Jm", 4, 0, STB_GLOBAL, STT_FUNC, 1 },
                                        { "gone\033\a", 0, 0, STB_GLOBAL, STT_NOTYPE, 0 } };
    static const struct brel rels[] = { { 1, 1, 3, R_386_32 } };
    struct tc_buf o, ar, out, map, said;
    struct ar_file f;
    struct ld_input in[1];
    struct ld_opts lo;
    struct nm_opts no;
    struct tc_diag d;
    struct said s;
    const char *names[1];

    tc_buf_init(&o);
    tc_buf_init(&ar);
    tc_buf_init(&out);
    tc_buf_init(&map);
    tc_buf_init(&said);
    build(&o, secs, 1, syms, 2, NULL, 0, NULL);
    f.name = "ctl\033[2Jx";
    f.data = o.p;
    f.len = o.len;
    diag_init(&d, &s);
    CHECK(ar_update(AR_OP_REPLACE, "e.a", NULL, 0, &f, 1, 1, &ar, &said, &d) == 0 && tc_buf_terminate(&said) == 0);
    CHECK(is(&said, "a - ctl\\x1b[2Jx\n"));
    CHECK(ar_list("e.a", ar.p, ar.len, NULL, 0, 0, &out, &d) == 0 && tc_buf_terminate(&out) == 0 && is(&out, "ctl\\x1b[2Jx\n"));
    out.len = 0;
    CHECK(ar_list("e.a", ar.p, ar.len, NULL, 0, 1, &out, &d) == 0 && tc_buf_terminate(&out) == 0);
    CHECK(has(&out, " 1970 ctl\\x1b[2Jx\n") && out.p && !memchr(out.p, 033, out.len));
    out.len = 0;
    CHECK(ar_print("e.a", ar.p, ar.len, NULL, 0, 1, &out, &d) == 0 && out.len > 20 && !memcmp(out.p, "\n<ctl\\x1b[2Jx>\n\n\177ELF", 20));
    out.len = 0;
    names[0] = "no\033such";
    CHECK(ar_list("e.a", ar.p, ar.len, names, 1, 0, &out, &d) == 1 && strstr(s.text, "no member no\\x1bsuch") && !strchr(s.text, 033));
    ar.len -= 20;                                       /* cut: the message names the archive, whose name is the user's */
    diag_init(&d, &s);
    CHECK(ar_list("e\033.a", ar.p, ar.len, NULL, 0, 0, &out, &d) == 1 && strstr(s.text, "e\\x1b.a: error: ") && !strchr(s.text, 033));
    ar.len += 20;

    memset(&no, 0, sizeof(no));
    out.len = 0;
    diag_init(&d, &s);
    CHECK(nm_list(&no, "e.a", ar.p, ar.len, 0, &out, &d) == 0 && tc_buf_terminate(&out) == 0);
    CHECK(is(&out, "\nctl\\x1b[2Jx:\n00000000 T _start\n00000004 T sy\\x1b[2Jm\n"));

    /* ld: the map, and a message that names a symbol, a section and a member */
    memset(&lo, 0, sizeof(lo));
    lo.map = &map;
    in[0].name = "e.a";
    in[0].data = ar.p;
    in[0].len = ar.len;
    out.len = 0;
    CHECK(ld_run(&lo, in, 1, &out, &d) == 0 && s.n == 0 && tc_buf_terminate(&map) == 0);
    CHECK(has(&map, " .text\\x1b[2J ") && has(&map, " sy\\x1b[2Jm\n") && has(&map, " e.a(ctl\\x1b[2Jx)\n") &&
          map.p && !memchr(map.p, 033, map.len));
    o.len = 0;
    ar.len = 0;
    out.len = 0;
    build(&o, secs, 1, syms, 3, rels, 1, NULL);
    f.data = o.p;
    f.len = o.len;
    CHECK(ar_update(AR_OP_REPLACE, "e.a", NULL, 0, &f, 1, 0, &ar, NULL, &d) == 0);
    in[0].data = ar.p;
    in[0].len = ar.len;
    lo.map = NULL;
    diag_init(&d, &s);
    CHECK(ld_run(&lo, in, 1, &out, &d) == 1 && s.n == 1);
    CHECK(strstr(s.text, "e.a(ctl\\x1b[2Jx): error: in function '_start': undefined reference to 'gone\\x1b\\x07'"));
    CHECK(!strchr(s.text, 033) && !strchr(s.text, '\a'));
    tc_buf_free(&o);
    tc_buf_free(&ar);
    tc_buf_free(&out);
    tc_buf_free(&map);
    tc_buf_free(&said);
    CLEAN();
}

/* nm's letters are GNU nm's, measured on sections of every right and name: code is t, loaded or not and even
   when it is zeroes; zeroes are b whatever their rights (a read-only section of zeroes is what the kept program
   rozero has); of what a program does not load, debug information is N for a local symbol too, what may be
   written is ?, the rest n; an indirect function is i, local, global or weak. */
static void test_nm_letters(void) {
    static const struct bsec secs[] = {
        { "rozero", SHT_NOBITS, SHF_ALLOC, 1, NULL, 4 }, { "zw", SHT_NOBITS, AW, 1, NULL, 4 },
        { "zx", SHT_NOBITS, AX, 1, NULL, 4 }, { "ro", SHT_PROGBITS, SHF_ALLOC, 1, NULL, 4 },
        { ".debug_x", SHT_PROGBITS, 0, 1, NULL, 4 }, { ".comment", SHT_PROGBITS, 0, 1, NULL, 4 },
        { "nw", SHT_PROGBITS, SHF_WRITE, 1, NULL, 4 }, { "nx", SHT_PROGBITS, SHF_EXECINSTR, 1, NULL, 4 },
        { ".text", SHT_PROGBITS, AX, 1, NULL, 4 }, { ".line", SHT_PROGBITS, 0, 1, NULL, 4 },
        { ".stabstr", SHT_PROGBITS, 0, 1, NULL, 4 }, { ".zdebug_y", SHT_PROGBITS, 0, 1, NULL, 4 },
        { ".gnu.linkonce.wi.q", SHT_PROGBITS, 0, 1, NULL, 4 }, { ".gnu.debuglink", SHT_PROGBITS, 0, 1, NULL, 4 },
        { "nwz", SHT_NOBITS, SHF_WRITE, 1, NULL, 4 },
    };
    static const struct bsym syms[] = {
        { "a_ro", 0, 0, STB_GLOBAL, STT_NOTYPE, 1 }, { "b_w", 0, 0, STB_GLOBAL, STT_NOTYPE, 2 },
        { "c_x", 0, 0, STB_GLOBAL, STT_NOTYPE, 3 }, { "d_r", 0, 0, STB_GLOBAL, STT_NOTYPE, 4 },
        { "e_debug_local", 0, 0, STB_LOCAL, STT_NOTYPE, 5 }, { "f_debug", 0, 0, STB_GLOBAL, STT_NOTYPE, 5 },
        { "g_comment_local", 0, 0, STB_LOCAL, STT_NOTYPE, 6 }, { "h_comment", 0, 0, STB_GLOBAL, STT_NOTYPE, 6 },
        { "i_written_local", 0, 0, STB_LOCAL, STT_NOTYPE, 7 }, { "j_written", 0, 0, STB_GLOBAL, STT_NOTYPE, 7 },
        { "k_code_local", 0, 0, STB_LOCAL, STT_NOTYPE, 8 }, { "l_code", 0, 0, STB_GLOBAL, STT_NOTYPE, 8 },
        { "m_ifunc_local", 0, 0, STB_LOCAL, STT_GNU_IFUNC, 9 }, { "n_ifunc", 0, 0, STB_GLOBAL, STT_GNU_IFUNC, 9 },
        { "o_ifunc_weak", 0, 0, STB_WEAK, STT_GNU_IFUNC, 9 }, { "p_line", 0, 0, STB_LOCAL, STT_NOTYPE, 10 },
        { "q_stab", 0, 0, STB_LOCAL, STT_NOTYPE, 11 }, { "r_zdebug", 0, 0, STB_LOCAL, STT_NOTYPE, 12 },
        { "s_linkonce", 0, 0, STB_LOCAL, STT_NOTYPE, 13 }, { "t_debuglink", 0, 0, STB_LOCAL, STT_NOTYPE, 14 },
        { "u_zeroes", 0, 0, STB_LOCAL, STT_NOTYPE, 15 },
    };
    static const char want[] =
        "00000000 B a_ro\n00000000 B b_w\n00000000 T c_x\n00000000 R d_r\n00000000 N e_debug_local\n00000000 N f_debug\n"
        "00000000 n g_comment_local\n00000000 N h_comment\n00000000 ? i_written_local\n00000000 ? j_written\n"
        "00000000 t k_code_local\n00000000 T l_code\n00000000 i m_ifunc_local\n00000000 i n_ifunc\n00000000 i o_ifunc_weak\n"
        "00000000 N p_line\n00000000 N q_stab\n00000000 N r_zdebug\n00000000 N s_linkonce\n00000000 n t_debuglink\n"
        "00000000 b u_zeroes\n";
    struct tc_buf o, text;
    struct nm_opts no;
    struct tc_diag d;
    struct said s;

    tc_buf_init(&o);
    tc_buf_init(&text);
    build(&o, secs, 15, syms, 21, NULL, 0, NULL);
    memset(&no, 0, sizeof(no));
    diag_init(&d, &s);
    CHECK(nm_list(&no, "z.o", o.p, o.len, 0, &text, &d) == 0 && s.n == 0 && tc_buf_terminate(&text) == 0);
    CHECK(is(&text, want));
    if(text.p && !is(&text, want)) printf("  nm: %s", text.p);
    tc_buf_free(&o);
    tc_buf_free(&text);
    CLEAN();
}

/* A message longer than a line of the tools can be is cut between characters and ends in "...": never in the
   middle of a UTF-8 character or of a \xNN, wherever the cut falls. (tc_vsay() cuts at a fixed byte; elf_vsay()
   cuts first.) */
static void test_long_message(void) {
    static const unsigned char code[8] = { 0xb8, 0, 0, 0, 0, 0xc3, 0x90, 0x90 };
    static const struct bsec secs[] = { { ".text", SHT_PROGBITS, AX, 1, code, 8 } };
    static const struct brel rels[] = { { 1, 1, 2, R_386_32 } };
    static char name[1024];
    struct bsym syms[2];
    struct tc_buf o, out, *list[1];
    struct said s;
    unsigned pad, i;
    size_t n, k;
    int ctl;

    memset(syms, 0, sizeof(syms));
    syms[0].name = "_start";
    syms[0].bind = syms[1].bind = STB_GLOBAL;
    syms[0].type = STT_FUNC;
    syms[0].shndx = 1;
    syms[1].name = name;
    list[0] = &o;
    tc_buf_init(&o);
    tc_buf_init(&out);
    for(ctl = 0; ctl < 2; ctl++) {
        for(pad = 0; pad < 4; pad++) {                  /* the cut falls at each byte of a character in turn */
            memset(name, 'x', pad + 1);
            for(i = 0; i < 250; i++) memcpy(name + pad + 1 + 3 * i, ctl ? "\033\a\x9b" : "\xe2\x82\xac", 3);
            name[pad + 1 + 750] = 0;
            o.len = 0;
            build(&o, secs, 1, syms, 2, rels, 1, NULL);
            CHECK(link_bufs(NULL, list, 1, &out, &s) == 1 && s.n == 1);
            n = strlen(s.text);
            CHECK(n > 400 && n < 540 && !strcmp(s.text + n - 4, "...\n") && strstr(s.text, "undefined reference to 'x"));
            /* what stands before the "..." is whole: a euro sign, or a \xNN */
            if(ctl) CHECK(n > 8 && s.text[n - 8] == '\\' && s.text[n - 7] == 'x');
            else CHECK(n > 7 && !memcmp(s.text + n - 7, "\xe2\x82\xac", 3));
            for(k = 0; k < n; k++) if((unsigned char)s.text[k] < 32 && s.text[k] != '\n') break;
            CHECK(k == n);
        }
    }
    tc_buf_free(&o);
    tc_buf_free(&out);
    CLEAN();
}

/* SurfOS's console draws UTF-8, and a terminal that does takes U+009B, one character, for the start of an escape
   sequence as it takes ESC [. So a name's bytes go through only as well-formed UTF-8 of characters that are no
   controls: C0, DEL, C1 (the byte alone, or U+0080 to U+009F encoded) and every byte that is part of no
   well-formed sequence are written \xNN. */
static void test_escaped_utf8(void) {
    static const struct { const char *raw, *shown; } cases[] = {
        { "plain_name.1", "plain_name.1" },
        { "caf\xc3\xa9", "caf\xc3\xa9" },                               /* U+00E9, two bytes: as it is */
        { "\xe2\x89\x8b" "wave", "\xe2\x89\x8b" "wave" },             /* U+224B, three */
        { "\xf0\x9f\x8c\x8a", "\xf0\x9f\x8c\x8a" },                 /* U+1F30A, four */
        { "l\x1b\x07\x9bt", "l\\x1b\\x07\\x9bt" },                 /* the review's symbol: C0, and a C1 byte alone */
        { "a\xc2\x9b" "2J", "a\\xc2\\x9b" "2J" },                     /* U+009B in UTF-8: CSI in one character */
        { "\xc2\x80\xc2\x9f\xc2\xa0", "\\xc2\\x80\\xc2\\x9f\xc2\xa0" },   /* U+0080, U+009F; U+00A0 is no control */
        { "x\x7fy", "x\\x7fy" },
        { "\xc0\x80", "\\xc0\\x80" },                                 /* overlong forms */
        { "\xe0\x80\x80", "\\xe0\\x80\\x80" },
        { "\xf0\x80\x80\x80", "\\xf0\\x80\\x80\\x80" },
        { "\xed\xa0\x80", "\\xed\\xa0\\x80" },                     /* a surrogate */
        { "\xf4\x90\x80\x80", "\\xf4\\x90\\x80\\x80" },         /* past U+10FFFF */
        { "\xf5\x80\x80\x80", "\\xf5\\x80\\x80\\x80" },
        { "a\x80z", "a\\x80z" },                                         /* a continuation byte alone */
        { "a\xc3", "a\\xc3" },                                           /* cut before its second byte */
        { "a\xe2\x89", "a\\xe2\\x89" },
        { "\xc3(", "\\xc3(" },                                           /* a lead byte and no continuation */
        { "\xff\xfe", "\\xff\\xfe" },
    };
    static const unsigned char code[8] = { 0xb8, 0, 0, 0, 0, 0xc3, 0x90, 0x90 };
    static const struct bsec secs[] = { { ".text", SHT_PROGBITS, AX, 1, code, 8 } };
    static const struct bsym syms[] = { { "_start", 0, 0, STB_GLOBAL, STT_FUNC, 1 }, { "l\x1b\x07\x9bt", 4, 0, STB_GLOBAL, STT_FUNC, 1 },
                                        { "caf\xc3\xa9", 5, 0, STB_GLOBAL, STT_FUNC, 1 },
                                        { "gone\xc2\x9b", 0, 0, STB_GLOBAL, STT_NOTYPE, 0 } };
    static const struct brel rels[] = { { 1, 1, 4, R_386_32 } };
    struct tc_buf o, ar, out, map, b;
    struct ar_file f;
    struct ld_input in[1];
    struct ld_opts lo;
    struct nm_opts no;
    struct tc_diag d;
    struct said s;
    char text[80];
    unsigned i;
    size_t n;

    tc_buf_init(&b);
    for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        n = elf_escape(text, sizeof(text), cases[i].raw, strlen(cases[i].raw));
        CHECK(n == strlen(cases[i].shown) && !strcmp(text, cases[i].shown));
        if(strcmp(text, cases[i].shown)) printf("  case %u: %s\n", i, text);
        b.len = 0;
        elf_put_name(&b, cases[i].raw, strlen(cases[i].raw));
        CHECK(b.len == strlen(cases[i].shown) && !memcmp(b.p, cases[i].shown, b.len));
    }
    /* what does not fit is cut between characters: never half of one, and never half an escape */
    CHECK(elf_escape(text, 7, "caf\xc3\xa9\xc3\xa9", 7) == 5 && !strcmp(text, "caf\xc3\xa9"));
    CHECK(elf_escape(text, 6, "ab\x1b\x1b", 4) == 2 && !strcmp(text, "ab"));
    CHECK(elf_escape(text, 7, "ab\x1b\x1b", 4) == 6 && !strcmp(text, "ab\\x1b"));
    tc_buf_free(&b);

    /* through the tools: ar's listings of a member named with U+009B, nm, ld's map and a message */
    tc_buf_init(&o);
    tc_buf_init(&ar);
    tc_buf_init(&out);
    tc_buf_init(&map);
    build(&o, secs, 1, syms, 3, NULL, 0, NULL);
    f.name = "m\xc2\x9b" "1";
    f.data = o.p;
    f.len = o.len;
    diag_init(&d, &s);
    CHECK(ar_update(AR_OP_REPLACE, "u.a", NULL, 0, &f, 1, 1, &ar, &out, &d) == 0 && tc_buf_terminate(&out) == 0);
    CHECK(is(&out, "a - m\\xc2\\x9b" "1\n"));
    out.len = 0;
    CHECK(ar_list("u.a", ar.p, ar.len, NULL, 0, 0, &out, &d) == 0 && tc_buf_terminate(&out) == 0 && is(&out, "m\\xc2\\x9b" "1\n"));
    out.len = 0;
    CHECK(ar_list("u.a", ar.p, ar.len, NULL, 0, 1, &out, &d) == 0 && tc_buf_terminate(&out) == 0 && has(&out, " 1970 m\\xc2\\x9b" "1\n"));
    out.len = 0;
    CHECK(ar_print("u.a", ar.p, ar.len, NULL, 0, 1, &out, &d) == 0 && out.len > 22 && !memcmp(out.p, "\n<m\\xc2\\x9b" "1>\n\n\177ELF", 19));
    memset(&no, 0, sizeof(no));
    out.len = 0;
    CHECK(nm_list(&no, "u.a", ar.p, ar.len, 0, &out, &d) == 0 && tc_buf_terminate(&out) == 0);
    CHECK(is(&out, "\nm\\xc2\\x9b" "1:\n00000000 T _start\n00000005 T caf\xc3\xa9\n00000004 T l\\x1b\\x07\\x9bt\n"));
    if(out.p && !is(&out, "\nm\\xc2\\x9b" "1:\n00000000 T _start\n00000005 T caf\xc3\xa9\n00000004 T l\\x1b\\x07\\x9bt\n")) printf("  nm: %s", out.p);
    memset(&lo, 0, sizeof(lo));
    lo.map = &map;
    in[0].name = "u.a";
    in[0].data = ar.p;
    in[0].len = ar.len;
    out.len = 0;
    CHECK(ld_run(&lo, in, 1, &out, &d) == 0 && s.n == 0 && tc_buf_terminate(&map) == 0);
    CHECK(has(&map, " l\\x1b\\x07\\x9bt\n") && has(&map, " caf\xc3\xa9\n") && has(&map, " u.a(m\\xc2\\x9b" "1)\n") &&
          map.p && !memchr(map.p, 0x9b, map.len) && !memchr(map.p, 033, map.len));
    o.len = 0;
    ar.len = 0;
    out.len = 0;
    build(&o, secs, 1, syms, 4, rels, 1, NULL);
    f.data = o.p;
    f.len = o.len;
    CHECK(ar_update(AR_OP_REPLACE, "u.a", NULL, 0, &f, 1, 0, &ar, NULL, &d) == 0);
    in[0].data = ar.p;
    in[0].len = ar.len;
    lo.map = NULL;
    diag_init(&d, &s);
    CHECK(ld_run(&lo, in, 1, &out, &d) == 1 && s.n == 1);
    CHECK(strstr(s.text, "u.a(m\\xc2\\x9b" "1): error: in function '_start': undefined reference to 'gone\\xc2\\x9b'"));
    CHECK(!strchr(s.text, 0x9b) && !strchr(s.text, 033));
    tc_buf_free(&o);
    tc_buf_free(&ar);
    tc_buf_free(&out);
    tc_buf_free(&map);
    CLEAN();
}

/* an archive with BSD's long names and BSD's index, made by hand from the fixtures' objects */
static void bsd_archive(struct tc_buf *o) {
    static const char *const members[][2] = { { "l_a.o", "l_a.obj" }, { "l_unused.o", "l_unused.obj" }, { "l_c.o", "l_c.obj" },
                                              { "a_very_long_member_name_indeed.o", "a_very_long_member_name_indeed.obj" } };
    unsigned i;

    tc_buf_puts(o, "!<arch>\n");
    tc_buf_printf(o, "%-16s%-12d%-6d%-6d%-8o%-10d`\n", "#1/20", 0, 501, 20, 0100644, 20 + 8);
    tc_buf_put(o, "__.SYMDEF SORTED\0\0\0\0", 20);
    tc_buf_zero(o, 8);
    for(i = 0; i < 4; i++) {
        const struct tc_buf *b = fix(members[i][1]);
        unsigned n = (unsigned)strlen(members[i][0]), padded = (n + 3) & ~3u;

        if(i == 0) {                            /* one short name in the header itself, as BSD writes those */
            tc_buf_printf(o, "%-16s%-12d%-6d%-6d%-8o%-10lu`\n", members[i][0], 1700000000, 501, 20, 0100644,
                          (unsigned long)b->len);
        }
        else {
            tc_buf_printf(o, "#1/%-13u%-12d%-6d%-6d%-8o%-10lu`\n", padded, 1700000000, 501, 20, 0100644,
                          (unsigned long)(b->len + padded));
            tc_buf_put(o, members[i][0], n);
            tc_buf_zero(o, padded - n);
        }
        tc_buf_put(o, b->p, b->len);
        if(o->len & 1) tc_buf_putc(o, '\n');
    }
}

static void test_archives(void) {
    static const char *const a1[] = { "l_a", "l_unused", "l_c", "a_very_long_member_name_indeed" };
    struct ar_file f[8];
    struct tc_buf out, said, other, text;
    struct tc_diag d;
    struct said s;
    struct ar_reader r;
    struct ar_member m;
    const char *names[2];
    char member[4][64], obj[4][64];
    int i, n;

    tc_buf_init(&out);
    tc_buf_init(&said);
    tc_buf_init(&other);
    tc_buf_init(&text);
    diag_init(&d, &s);
    for(i = 0; i < 4; i++) {
        snprintf(member[i], sizeof(member[i]), "%s.o", a1[i]);
        snprintf(obj[i], sizeof(obj[i]), "%s.obj", a1[i]);
        f[i] = file_of(member[i], obj[i]);
    }

    /* the bytes GNU's ar wrote (ar rcsD), from the same members */
    CHECK(ar_update(AR_OP_REPLACE, "new.a", NULL, 0, f, 4, 1, &out, &said, &d) == 0 && s.n == 0);
    CHECK(same(&out, fix("liba1.lib")));
    CHECK(tc_buf_terminate(&said) == 0 && !strcmp(said.p, "a - l_a.o\na - l_unused.o\na - l_c.o\n"
                                                         "a - a_very_long_member_name_indeed.o\n"));
    out.len = 0;
    f[4] = file_of("l_unused.o", "l_unused.obj");
    f[5] = file_of("l_b.o", "l_b.obj");
    CHECK(ar_update(AR_OP_REPLACE, "new.a", NULL, 0, f + 4, 2, 0, &out, NULL, &d) == 0 && same(&out, fix("liba2.lib")));
    out.len = 0;
    f[4].name = "notes.txt";
    f[4].data = "a text file in a library\n";
    f[4].len = 25;
    f[5] = f[0];
    f[6].name = "odd.txt";
    f[6].data = "odd";
    f[6].len = 3;
    f[7] = f[3];
    CHECK(ar_update(AR_OP_REPLACE, "new.a", NULL, 0, f + 4, 4, 0, &out, NULL, &d) == 0 && same(&out, fix("mixed.lib")));
    out.len = 0;
    CHECK(ar_update(AR_OP_INDEX, "noindex.lib", fix("noindex.lib")->p, fix("noindex.lib")->len, NULL, 0, 0, &out, NULL, &d)
          == 0 && same(&out, fix("liba1.lib")));
    out.len = 0;
    CHECK(ar_update(AR_OP_REPLACE, "new.a", NULL, 0, NULL, 0, 0, &out, NULL, &d) == 0 && out.len == 8 &&
          !memcmp(out.p, "!<arch>\n", 8));              /* ar rc x.a: an archive of nothing */

    /* what it reads */
    CHECK(ar_open(&r, "liba1.lib", fix("liba1.lib")->p, fix("liba1.lib")->len, &d) == 0);
    CHECK(ar_next(&r, &m, &d) == 1 && m.kind == AR_INDEX);
    CHECK(ar_next(&r, &m, &d) == 1 && m.kind == AR_NAMES);
    for(i = 0; i < 4; i++) {
        CHECK(ar_next(&r, &m, &d) == 1 && m.kind == AR_FILE && ar_name_is(&m, member[i]));
        CHECK(m.size == fix(obj[i])->len && !memcmp(m.data, fix(obj[i])->p, m.size) && m.mode == 0644 && m.date == 0);
    }
    CHECK(ar_next(&r, &m, &d) == 0 && ar_next(&r, &m, &d) == 0 && s.n == 0);

    /* ar t, ar tv, ar p, ar pv */
    out.len = 0;
    CHECK(ar_list("liba1.lib", fix("liba1.lib")->p, fix("liba1.lib")->len, NULL, 0, 0, &out, &d) == 0);
    CHECK(tc_buf_terminate(&out) == 0 && !strcmp(out.p, "l_a.o\nl_unused.o\nl_c.o\na_very_long_member_name_indeed.o\n"));
    out.len = 0;
    names[0] = "odd.txt";
    names[1] = "notes.txt";
    CHECK(ar_list("mixed.lib", fix("mixed.lib")->p, fix("mixed.lib")->len, names, 2, 1, &out, &d) == 0);
    CHECK(tc_buf_terminate(&out) == 0 && !strcmp(out.p, "rw-r--r-- 0/0     25 Jan  1 00:00 1970 notes.txt\n"
                                                        "rw-r--r-- 0/0      3 Jan  1 00:00 1970 odd.txt\n"));
    out.len = 0;
    CHECK(ar_print("mixed.lib", fix("mixed.lib")->p, fix("mixed.lib")->len, names, 1, 0, &out, &d) == 0);
    CHECK(out.len == 3 && !memcmp(out.p, "odd", 3));
    out.len = 0;
    CHECK(ar_print("mixed.lib", fix("mixed.lib")->p, fix("mixed.lib")->len, names, 2, 1, &out, &d) == 0);
    CHECK(tc_buf_terminate(&out) == 0 && !strcmp(out.p, "\n<notes.txt>\n\na text file in a library\n\n<odd.txt>\n\nodd"));
    out.len = 0;
    names[1] = "not-there";
    CHECK(ar_list("mixed.lib", fix("mixed.lib")->p, fix("mixed.lib")->len, names, 2, 0, &out, &d) == 1 && s.n == 1);
    CHECK(strstr(s.text, "mixed.lib: error: no member not-there"));
    diag_init(&d, &s);
    out.len = 0;
    CHECK(ar_print("mixed.lib", fix("mixed.lib")->p, fix("mixed.lib")->len, names + 1, 1, 0, &out, &d) == 1 && s.n == 1);
    diag_init(&d, &s);

    /* ar d: what is left is the archive of the other members; a name that is not there changes nothing */
    out.len = 0;
    said.len = 0;
    f[4].name = "l_unused.o";
    CHECK(ar_update(AR_OP_DELETE, "liba1.lib", fix("liba1.lib")->p, fix("liba1.lib")->len, f + 4, 1, 1, &out, &said, &d) == 0);
    CHECK(tc_buf_terminate(&said) == 0 && !strcmp(said.p, "d - l_unused.o\n"));
    f[4] = f[0];
    f[5] = f[2];
    f[6] = f[3];
    CHECK(ar_update(AR_OP_REPLACE, "new.a", NULL, 0, f + 4, 3, 0, &other, NULL, &d) == 0 && same(&out, &other));
    out.len = 0;
    f[4].name = "l_b.o";
    CHECK(ar_update(AR_OP_DELETE, "liba1.lib", fix("liba1.lib")->p, fix("liba1.lib")->len, f + 4, 1, 0, &out, NULL, &d) == 1);
    CHECK(strstr(s.text, "liba1.lib: error: no member l_b.o") && out.len == 0);
    diag_init(&d, &s);

    /* ar r on a member that is there: its place is kept, the index is the new one, the rest is as it was */
    out.len = 0;
    said.len = 0;
    f[4] = file_of("l_c.o", "l_b.obj");
    f[5] = file_of("zz.o", "l_unused.obj");
    CHECK(ar_update(AR_OP_REPLACE, "liba1.lib", fix("liba1.lib")->p, fix("liba1.lib")->len, f + 4, 2, 1, &out, &said, &d) == 0);
    CHECK(tc_buf_terminate(&said) == 0 && !strcmp(said.p, "r - l_c.o\na - zz.o\n"));
    other.len = 0;
    CHECK(ar_list("x", out.p, out.len, NULL, 0, 0, &other, &d) == 0 && tc_buf_terminate(&other) == 0);
    CHECK(!strcmp(other.p, "l_a.o\nl_unused.o\nl_c.o\na_very_long_member_name_indeed.o\nzz.o\n"));
    {
        struct nm_opts no;

        memset(&no, 0, sizeof(no));
        no.externs_only = 1;
        CHECK(nm_list(&no, "x", out.p, out.len, 0, &text, &d) == 0 && tc_buf_terminate(&text) == 0);
        CHECK(strstr(text.p, "\nl_c.o:\n00000000 T lib_b\n") && !strstr(text.p, " T lib_c\n"));
    }

    /* BSD's format: names in front of the members, __.SYMDEF; ld links from it as from GNU's */
    out.len = 0;
    other.len = 0;
    bsd_archive(&other);
    CHECK(ar_list("bsd.a", other.p, other.len, NULL, 0, 1, &out, &d) == 0 && tc_buf_terminate(&out) == 0 && s.n == 0);
    CHECK(strstr(out.p, "rw-r--r-- 501/20    744 Nov 14 22:13 2023 l_a.o\n"));
    CHECK(strstr(out.p, " l_unused.o\n") && strstr(out.p, " l_c.o\n") && strstr(out.p, " a_very_long_member_name_indeed.o\n"));
    CHECK(!strstr(out.p, "SYMDEF"));
    {
        struct ld_input in[8];
        struct ld_opts o;
        struct tc_buf prog, want;

        memset(&o, 0, sizeof(o));
        o.gc_sections = 1;
        tc_buf_init(&prog);
        tc_buf_init(&want);
        for(n = 0; n < 5; n++) in[n] = input_of(multi[n]);
        in[5].name = "bsd.a";
        in[5].data = other.p;
        in[5].len = other.len;
        in[6] = input_of("liba2.lib");
        CHECK(ld_run(&o, in, 7, &prog, &d) == 0 && s.n == 0);
        CHECK(link_names(&o, multi, &want, &s) == 0 && same(&prog, &want));
        tc_buf_free(&prog);
        tc_buf_free(&want);
        diag_init(&d, &s);
    }

    /* dates: a leap day, and a year that is none though it divides by four */
    {
        static const u32 when[] = { 951782400ul, 951868799ul, 4107542400ul, 4294967295ul };
        static const char *const text_of[] = { "Feb 29 00:00 2000", "Feb 29 23:59 2000", "Mar  1 00:00 2100", "Feb  7 06:28 2106" };

        for(i = 0; i < 4; i++) {
            other.len = 0;
            out.len = 0;
            tc_buf_printf(&other, "!<arch>\n%-16s%-12lu%-6d%-6d%-8o%-10d`\n", "x/", when[i], 0, 0, 0755, 0);
            CHECK(ar_list("d.a", other.p, other.len, NULL, 0, 1, &out, &d) == 0 && tc_buf_terminate(&out) == 0);
            CHECK(!strncmp(out.p, "rwxr-xr-x 0/0      0 ", 21) && !strncmp(out.p + 21, text_of[i], 17) && !strcmp(out.p + 38, " x\n"));
        }
    }

    /* an index of the 64-bit kind is passed over like the others; more members than ar rewrites is said */
    other.len = 0;
    out.len = 0;
    tc_buf_printf(&other, "!<arch>\n%-16s%-12d%-6d%-6d%-8o%-10d`\n12345678%-16s%-12d%-6d%-6d%-8o%-10d`\nabc\n", "/SYM64/", 0, 0, 0,
                  0, 8, "x.txt/", 0, 0, 0, 0644, 3);
    CHECK(ar_list("s.a", other.p, other.len, NULL, 0, 0, &out, &d) == 0 && tc_buf_terminate(&out) == 0 && !strcmp(out.p, "x.txt\n"));
    other.len = 0;
    out.len = 0;
    tc_buf_puts(&other, "!<arch>\n");
    for(i = 0; i < AR_MEMBERS_MAX + 1; i++) tc_buf_printf(&other, "%-16s%-12d%-6d%-6d%-8o%-10d`\n", "m/", 0, 0, 0, 0644, 0);
    CHECK(ar_update(AR_OP_INDEX, "many.a", other.p, other.len, NULL, 0, 0, &out, NULL, &d) == 1 && out.len == 0);
    CHECK(strstr(s.text, "many.a: error: more than 65536 members"));
    diag_init(&d, &s);
    other.len -= AR_HDR;                                /* exactly the most: fine, and one more by ar r is not */
    CHECK(ar_update(AR_OP_INDEX, "many.a", other.p, other.len, NULL, 0, 0, &out, NULL, &d) == 0 && same(&out, &other));
    out.len = 0;
    f[4] = file_of("one-more.o", "l_a.obj");
    CHECK(ar_update(AR_OP_REPLACE, "many.a", other.p, other.len, f + 4, 1, 0, &out, NULL, &d) == 1 && out.len == 0);
    diag_init(&d, &s);

    /* names ar x may write, and the name a path has as a member */
    CHECK(ar_name_safe("a.o", 3) && ar_name_safe("with space", 10) && ar_name_safe("..x", 3) && ar_name_safe(".hidden", 7));
    CHECK(!ar_name_safe("", 0) && !ar_name_safe(".", 1) && !ar_name_safe("..", 2) && !ar_name_safe("a/b", 3));
    CHECK(!ar_name_safe("/etc/passwd", 11) && !ar_name_safe("..\\x", 4) && !ar_name_safe("a\nb", 3) && !ar_name_safe("a\0b", 3));
    CHECK(!strcmp(ar_base_name("/hda1/lib/one.o"), "one.o") && !strcmp(ar_base_name("one.o"), "one.o") &&
          !strcmp(ar_base_name("dir/"), ""));
    f[4].name = "";
    out.len = 0;
    CHECK(ar_update(AR_OP_REPLACE, "new.a", NULL, 0, f + 4, 1, 0, &out, NULL, &d) == 1 && strstr(s.text, "a member's name"));
    diag_init(&d, &s);
    f[4].name = "dir/x.o";
    CHECK(ar_update(AR_OP_REPLACE, "new.a", NULL, 0, f + 4, 1, 0, &out, NULL, &d) == 1 && out.len == 0);

    tc_buf_free(&out);
    tc_buf_free(&said);
    tc_buf_free(&other);
    tc_buf_free(&text);
    CLEAN();
}

/* archives that are damaged, each said with what is wrong */
static void bad_archive(const char *literal, size_t len, const char *words) {
    char *bytes = exact_copy(literal, len);
    struct tc_buf out;
    struct tc_diag d;
    struct said s;
    struct ld_input in[2];
    struct ld_opts o;
    int r;

    tc_buf_init(&out);
    diag_init(&d, &s);
    r = ar_list("bad.a", bytes, len, NULL, 0, 1, &out, &d);
    CHECK(r == 1 && strstr(s.text, words));
    if(r != 1 || !strstr(s.text, words)) printf("  wanted \"%s\", status %d: %s", words, r, s.text);
    out.len = 0;
    CHECK(ar_update(AR_OP_INDEX, "bad.a", bytes, len, NULL, 0, 0, &out, NULL, &d) == 1 && out.len == 0);
    CHECK(ar_print("bad.a", bytes, len, NULL, 0, 0, &out, &d) == 1);
    if(len >= 8 && !memcmp(bytes, "!<", 2)) {           /* and ld refuses it as a library */
        memset(&o, 0, sizeof(o));
        in[0] = input_of("start.obj");
        in[1].name = "bad.a";
        in[1].data = bytes;
        in[1].len = len;
        diag_init(&d, &s);
        out.len = 0;
        CHECK(ld_run(&o, in, 2, &out, &d) == 1 && strstr(s.text, words) && out.len == 0);
    }
    tc_buf_free(&out);
    free(bytes);
    CLEAN();
}

#define HDR(name, size) name "0           0     0     644     " size "`\n"

static void test_bad_archives(void) {
    char big[8 + 60 + 300];

    bad_archive("hello, world", 12, "not an archive");
    bad_archive("!<arch>", 7, "not an archive");
    bad_archive("!<thin>\n" HDR("x.o/            ", "4         "), 68, "a thin archive");
    bad_archive("!<arch>\n" "x.o/      ", 18, "the archive ends inside a member's header (byte 8)");
    bad_archive("!<arch>\n" HDR("x.o/            ", "4         ") "ab", 70, "says 4 bytes, and 2 are left");
    bad_archive("!<arch>\n" HDR("x.o/            ", "4294967295") "abcd", 72, "says 4294967295 bytes");
    bad_archive("!<arch>\n" HDR("x.o/            ", "99999999999"), 68, "no member header where one should be");
    bad_archive("!<arch>\n" HDR("x.o/            ", "4x        ") "abcd", 72, "has no size that can be read");
    bad_archive("!<arch>\n" HDR("x.o/            ", "-4        ") "abcd", 72, "has no size that can be read");
    bad_archive("!<arch>\n" HDR("/5              ", "4         ") "abcd", 72, "a name that is not in the archive's name table");
    bad_archive("!<arch>\n" HDR("//              ", "4         ") "ab/\n" HDR("/4              ", "0         "), 132,
                "a name that is not in the archive's name table");
    bad_archive("!<arch>\n" HDR("//              ", "4         ") "ab/\n" HDR("/x              ", "0         "), 132,
                "a name that is not in the archive's name table");
    bad_archive("!<arch>\n" HDR("#1/9            ", "4         ") "abcd", 72, "a name longer than the member");
    bad_archive("!<arch>\n" HDR("#1/             ", "4         ") "abcd", 72, "a name longer than the member");
    bad_archive("!<arch>\n" HDR("                ", "0         "), 68, "has no name");
    bad_archive("!<arch>\n" HDR("/               ", "0         ") HDR("x/              ", "0         ") "junk", 132,
                "the archive ends inside a member's header (byte 128)");
    memset(big, 'n', sizeof(big));
    memcpy(big, "!<arch>\n" HDR("#1/300          ", "300       "), 68);
    bad_archive(big, sizeof(big), "a name of more than 255 characters");
    CLEAN();
}

/* --- nm ----------------------------------------------------------------------------------- */

static void test_nm(void) {
    static const char *const files_of[] = { "m_main.obj", "m_asm.obj", "c_body.obj", "liba1.lib", "multi-gc.gnu" };
    static const char *const ends[] = { ".nm", ".nm-g", ".nm-u", ".nm-n" };
    struct nm_opts o;
    struct tc_buf out, prog;
    struct tc_diag d;
    struct said s;
    struct ld_opts lo;
    char name[80];
    unsigned i, k;

    tc_buf_init(&out);
    tc_buf_init(&prog);
    for(i = 0; i < COUNT(files_of); i++) {
        for(k = 0; k < 4; k++) {
            const struct tc_buf *b = fix(files_of[i]), *want;

            memset(&o, 0, sizeof(o));
            o.externs_only = k == 1;
            o.undefined_only = k == 2;
            o.numeric = k == 3;
            snprintf(name, sizeof(name), "%s%s", files_of[i], ends[k]);
            want = fix(name);
            diag_init(&d, &s);
            out.len = 0;
            CHECK(nm_list(&o, files_of[i], b->p, b->len, 0, &out, &d) == 0 && s.n == 0);
            CHECK(same(&out, want));
            if(!same(&out, want)) printf("  %s differs from GNU nm's\n", name);
        }
    }
    /* the program this linker makes lists as the one GNU's ld made */
    memset(&lo, 0, sizeof(lo));
    lo.gc_sections = 1;
    memset(&o, 0, sizeof(o));
    out.len = 0;
    diag_init(&d, &s);
    CHECK(link_names(&lo, multi, &prog, &s) == 0);
    diag_init(&d, &s);
    CHECK(nm_list(&o, "prog", prog.p, prog.len, 0, &out, &d) == 0 && same(&out, fix("multi-gc.gnu.nm")));
    out.len = 0;
    CHECK(nm_list(&o, "prog", prog.p, prog.len, 1, &out, &d) == 0 && out.len > 7 && !memcmp(out.p, "\nprog:\n", 7));
    /* a stripped program has no symbols, which is said and is no error; a text file is none of the kinds */
    prog.len = 0;
    lo.strip = 1;
    CHECK(link_names(&lo, multi, &prog, &s) == 0);
    diag_init(&d, &s);
    out.len = 0;
    CHECK(nm_list(&o, "stripped", prog.p, prog.len, 0, &out, &d) == 0 && out.len == 0 && strstr(s.text, "stripped: note: no symbols"));
    diag_init(&d, &s);
    CHECK(nm_list(&o, "text", "some text\n", 10, 0, &out, &d) == 1 && strstr(s.text, "neither an object, a program nor an archive"));
    tc_buf_free(&out);
    tc_buf_free(&prog);
    CLEAN();
}

/* --- memory: every allocation of a run refused in turn ------------------------------------ */

static int job_link(int which, struct said *s) {
    static const char *const undef[] = { "start.obj", "e_undef.obj", "m_main.obj", NULL };
    struct ld_opts o;
    struct tc_buf out, map;
    int r;

    memset(&o, 0, sizeof(o));
    tc_buf_init(&out);
    tc_buf_init(&map);
    o.gc_sections = which != 1;
    if(which == 0) o.map = &map;
    r = link_names(&o, which == 0 ? multi : which == 1 ? orphans : which == 2 ? hello : undef, &out, s);
    if(r) CHECK(out.len == 0);
    tc_buf_free(&out);
    tc_buf_free(&map);
    return which == 3 && r == 1 ? 0 : r;                /* the last one is refused for its input: that is its end */
}

static int job_ar(int which, struct said *s) {
    struct ar_file f[3];
    struct tc_buf out, said;
    struct tc_diag d;
    struct nm_opts no;
    const char *names[2];
    const struct tc_buf *a = fix("liba1.lib");
    int r;

    tc_buf_init(&out);
    tc_buf_init(&said);
    diag_init(&d, s);
    memset(&no, 0, sizeof(no));
    names[0] = "l_c.o";
    names[1] = "l_a.o";
    f[0] = file_of("l_a.o", "l_a.obj");
    f[1] = file_of("new.o", "l_b.obj");
    f[2] = file_of("a_name_longer_than_sixteen.o", "l_c.obj");
    switch(which) {
    case 0:  r = ar_update(AR_OP_REPLACE, "liba1.lib", a->p, a->len, f, 3, 1, &out, &said, &d); break;
    case 1:  r = ar_update(AR_OP_DELETE, "liba1.lib", a->p, a->len, f, 1, 1, &out, &said, &d); break;
    case 2:  r = ar_list("liba1.lib", a->p, a->len, names, 2, 1, &out, &d); break;
    case 3:  r = ar_print("liba1.lib", a->p, a->len, names, 2, 1, &out, &d); break;
    case 4:  r = nm_list(&no, "liba1.lib", a->p, a->len, 1, &out, &d); break;
    default: r = nm_list(&no, "m_main.obj", fix("m_main.obj")->p, fix("m_main.obj")->len, 1, &out, &d); break;
    }
    tc_buf_free(&out);
    tc_buf_free(&said);
    return r;
}

static void starve(int (*job)(int, struct said *), int which) {
    struct said s;
    long n;
    int r = 2, refusals = 0;

    for(n = 1; n < 5000 && r; n++) {
        tc_alloc_fail_at = n;
        r = job(which, &s);
        tc_alloc_fail_at = 0;
        CHECK(tc_alloc_live == held);
        if(tc_alloc_live != held) { printf("  job %d: allocation %ld refused: %ld blocks left\n", which, n, tc_alloc_live - held); break; }
        if(r) {
            refusals++;
            CHECK(r == 2 && s.n >= 1 && strstr(s.text, "out of memory"));
            if(r != 2 || !strstr(s.text, "out of memory")) { printf("  job %d: allocation %ld refused: status %d: %s", which, n, r, s.text); break; }
        }
    }
    CHECK(r == 0 && refusals > 0);
}

static void test_memory(void) {
    int i;

    fix("libmini.lib");                                 /* everything read before an allocation is refused */
    fix("crt0.obj");
    fix("hello.obj");
    fix("e_undef.obj");
    fix("l_b.obj");
    for(i = 0; i < 3; i++) fix(orphans[i]);
    for(i = 0; i < 4; i++) starve(job_link, i);
    for(i = 0; i < 6; i++) starve(job_ar, i);
    CLEAN();
}

/* --- files from anywhere ------------------------------------------------------------------ */

static long fuzz_runs;

static void quiet(void *ctx, int kind, const char *file, int line, const char *text) {
    (void)ctx; (void)kind; (void)file; (void)line; (void)text;
}

/* damaged bytes through everything that reads a file: as the input in place slot of the program "multi" (or of
   hello, for slot 7 and up), as an archive for ar, as a file for nm. Nothing may crash, and nothing stay allocated. */
static void feed(const char *given, size_t len, int slot) {
    char *data = exact_copy(given, len);                /* a block of exactly len bytes: see exact_copy() */
    struct ld_input in[8];
    struct ld_opts o;
    struct tc_diag d;
    struct tc_buf out, said;
    struct elf_view v;
    struct nm_opts no;
    struct ar_file f;
    int n, i;

    memset(&d, 0, sizeof(d));
    d.say = quiet;
    tc_buf_init(&out);
    tc_buf_init(&said);
    elf_open(&v, "fuzz", data, len, &d);
    if(slot >= 7) {
        for(n = 0; hello[n]; n++) in[n] = input_of(hello[n]);
        i = slot - 7;
    }
    else {
        for(n = 0; multi[n]; n++) in[n] = input_of(multi[n]);
        i = slot;
    }
    in[i].name = "fuzz";
    in[i].data = data;
    in[i].len = len;
    memset(&o, 0, sizeof(o));
    o.gc_sections = (int)(fuzz_runs & 1);
    o.map = fuzz_runs % 5 == 0 ? &said : NULL;
    memset(&d, 0, sizeof(d));
    d.say = quiet;
    i = ld_run(&o, in, n, &out, &d);
    if(i) CHECK(out.len == 0);
    else {                                              /* what it links from damaged input is still a sound file */
        memset(&d, 0, sizeof(d));
        d.say = quiet;
        CHECK(elf_open(&v, "linked", out.p, out.len, &d) == 0 && v.type == ET_EXEC);
    }
    memset(&no, 0, sizeof(no));
    no.numeric = (int)(fuzz_runs & 2);
    out.len = 0;
    memset(&d, 0, sizeof(d));
    d.say = quiet;
    nm_list(&no, "fuzz", data, len, 1, &out, &d);
    out.len = 0;
    ar_list("fuzz", data, len, NULL, 0, 1, &out, &d);
    out.len = 0;
    ar_print("fuzz", data, len, NULL, 0, 1, &out, &d);
    out.len = 0;
    ar_update(AR_OP_INDEX, "fuzz", data, len, NULL, 0, 0, &out, NULL, &d);
    out.len = 0;
    f.name = "l_c.o";
    f.data = data;
    f.len = len;
    ar_update(AR_OP_REPLACE, "liba1.lib", fix("liba1.lib")->p, fix("liba1.lib")->len, &f, 1, 0, &out, NULL, &d);
    tc_buf_free(&out);
    tc_buf_free(&said);
    free(data);
    fuzz_runs++;
    if(tc_alloc_live != held) {
        CHECK(tc_alloc_live == held);
        printf("  run %ld (slot %d, %lu bytes) left %ld blocks\n", fuzz_runs, slot, (unsigned long)len, tc_alloc_live - held);
        exit(1);
    }
}

static u32 rnd_state = 0x2545f491ul;

static u32 rnd(void) {                                  /* xorshift32 (Marsaglia), in 32 bits on every host */
    rnd_state ^= (rnd_state << 13) & U32_MAX;
    rnd_state ^= rnd_state >> 17;
    rnd_state ^= (rnd_state << 5) & U32_MAX;
    return rnd_state;
}

static void fuzz_file(const char *name, int slot, int rounds) {
    static const u32 wild[] = { 0, 1, 0x7ffffffful, 0x80000000ul, 0xfffffffful, 0xfffffff0ul, 0x10000ul, 0xff00ul, 0xfff1ul };
    const struct tc_buf *b = fix(name);
    char *copy = malloc(b->len + 16);
    size_t len = b->len, n, step, at;
    unsigned k;
    int i;

    /* cut at every length (a long file: at every length of its first 600 bytes and its last 300, and at steps between) */
    step = len > 6000 ? len / 400 : 1;
    for(n = 0; n < len; n += (n < 600 || n + 300 >= len) ? 1 : step) {
        memcpy(copy, b->p, n);
        feed(copy, n, slot);
    }
    /* every 32-bit and 16-bit field of the file's own tables set to wild values: for an object the header, the
       section headers, the symbols and the relocations; for an archive every character of every header */
    if(elf_is_elf(b->p, len)) {
        struct elf_view v;
        struct elf_sec sec;
        unsigned char *mark = calloc(len + 1, 1);
        unsigned si;

        memset(mark, 1, len < EH_SIZE ? len : EH_SIZE);
        if(!elf_open(&v, name, b->p, len, NULL)) {
            if(v.shnum) memset(mark + v.shoff, 1, v.shnum * SH_SIZE);
            for(si = 1; si < v.shnum; si++) {
                elf_sec(&v, si, &sec);
                if((sec.type == SHT_SYMTAB || sec.type == SHT_REL) && sec.size < 3000) memset(mark + sec.offset, 1, sec.size);
            }
        }
        for(at = 0; at + 4 <= len; at += 2) {
            if(!mark[at]) continue;
            for(k = 0; k < COUNT(wild); k++) {
                memcpy(copy, b->p, len);
                if(at % 4 == 0) tc_set32(copy + at, wild[k]);
                else tc_set16(copy + at, (unsigned)(wild[k] & 0xffff));
                feed(copy, len, slot);
            }
        }
        free(mark);
    }
    else if(ar_is_archive(b->p, len)) {
        static const char chars[] = { '0', '9', ' ', '/', '#', '`', '\n', 0, (char)0xff, '-' };
        struct ar_reader r;
        struct ar_member m;

        ar_open(&r, name, b->p, len, NULL);
        while(ar_next(&r, &m, NULL) > 0) {
            for(at = m.hdr; at < m.hdr + AR_HDR; at++) {
                for(k = 0; k < COUNT(chars); k++) {
                    memcpy(copy, b->p, len);
                    copy[at] = chars[k];
                    feed(copy, len, slot);
                }
            }
            if(m.kind != AR_FILE) {                     /* the index and the name table: every byte of theirs */
                for(at = 0; at < m.size && at < 200; at++) {
                    memcpy(copy, b->p, len);
                    copy[(size_t)(m.data - (const unsigned char *)b->p) + at] ^= 0xff;
                    feed(copy, len, slot);
                }
            }
        }
    }
    /* random damage: a few bytes changed, a piece cut out, a piece doubled */
    for(i = 0; i < rounds; i++) {
        memcpy(copy, b->p, len);
        n = len;
        switch(rnd() % 4) {
        case 0: case 1:
            for(k = 1 + rnd() % 6; k; k--) copy[rnd() % len] = (char)rnd();
            break;
        case 2:
            at = rnd() % len;
            step = 1 + rnd() % 64;
            if(at + step > len) step = len - at;
            memmove(copy + at, copy + at + step, len - at - step);
            n = len - step;
            break;
        default:
            at = rnd() % len;
            step = 1 + rnd() % 16;
            if(at + step > len) step = len - at;
            memmove(copy + at + step, copy + at, len - at);
            n = len + step;
            break;
        }
        feed(copy, n, slot);
    }
    free(copy);
}

static void test_fuzz(int scale) {
    fuzz_file("start.obj", 0, 300 * scale);
    fuzz_file("m_main.obj", 1, 600 * scale);
    fuzz_file("m_util.obj", 2, 300 * scale);            /* with debug sections */
    fuzz_file("m_strong.obj", 3, 300 * scale);
    fuzz_file("m_asm.obj", 4, 300 * scale);
    fuzz_file("liba1.lib", 5, 600 * scale);
    fuzz_file("liba2.lib", 6, 300 * scale);
    fuzz_file("mixed.lib", 5, 300 * scale);
    fuzz_file("noindex.lib", 5, 200 * scale);
    fuzz_file("crt0.obj", 7, 200 * scale);
    fuzz_file("hello.obj", 8, 200 * scale);
    fuzz_file("libmini.lib", 9, 300 * scale);
    fuzz_file("multi-gc.gnu", 1, 200 * scale);          /* a program, for nm, and where ld wants an object */
    fuzz_file("c_body.obj", 1, 100 * scale);
    printf("test_ld: %ld damaged files through the linker, ar and nm\n", fuzz_runs);
    CLEAN();
}

int main(int argc, char **argv) {
    int scale = argc > 1 && !strcmp(argv[1], "long") ? 10 : 1;

    if(argc > 2) rnd_state = (u32)(strtoul(argv[2], NULL, 0) & U32_MAX) | 1;    /* other damage: test_ld long SEED */

    test_links();
    test_file_places();
    test_symbol_order();
    test_relocations();
    test_symbols();
    test_damaged();
    test_chain();
    test_many_names();
    test_many_symbols();
    test_messages();
    test_libraries();
    test_long_library();
    test_common_library();
    test_weak_then_common();
    test_unused_commons();
    test_foreign_member();
    test_symbols_outside();
    test_colliding_names();
    test_map_steps();
    test_order_steps();
    test_escaped_names();
    test_escaped_utf8();
    test_nm_letters();
    test_long_message();
    test_archives();
    test_bad_archives();
    test_nm();
    test_memory();
    test_fuzz(scale);
    free_files();
    CHECK(tc_alloc_live == 0);
    printf("test_ld: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
