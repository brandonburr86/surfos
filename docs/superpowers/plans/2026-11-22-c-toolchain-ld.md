# The C toolchain, track ld: the account

Branch `tc/ld`, worktree `06-restoration-tc-ld`, cut from the foundation 9f54d1b9. The brief is
`2026-11-22-c-toolchain.md`; this is what the track built, each decision a reviewer would ask about, what was left out,
the tests and their counts, and where the code comes from.

## What was built

| File | What |
|---|---|
| `user/cc/ld/ldelf.h`, `elfread.c` | the ELF32 numbers, and the reader that trusts nothing: `elf_open()` checks a whole file once, `elf_sec()` and `elf_sym()` then cannot fail. No allocation, no structure laid over bytes. |
| `user/cc/ld/ldint.h`, `link.c` | `ld_run()`: the inputs, the symbols, the libraries, what the entry reaches (`--gc-sections`), every relocation checked |
| `user/cc/ld/output.c` | the layout of `user/user.ld`, the program's bytes, the relocations applied, the symbol table, the map (`-M`) |
| `user/cc/ld/ar.h`, `archive.c` | archives read (`ar_open()`, `ar_next()`), written with their index (`ar_write()`), and what `ar` does to one (`ar_update()`, `ar_list()`, `ar_print()`), all in memory |
| `user/cc/ld/nm.h`, `nmlist.c` | `nm`'s text for an object, a program or an archive |
| `user/cc/ld/ldmain.c`, `armain.c`, `nmmain.c`, `ldio.h`, `ldio.c` | the three programs: the only files that open anything. `ldio.c` writes a file through `user/bin/saveutil.h` |
| `Makefile` | `USER_PROGS += ld ar nm` and their block; the host tools `$(BUILD)/host/tc/ld`, `ar`, `nm`; `test_ld` and `unittest-tc-ld`; the `TC_LD` switch |
| `tests/host/test_ld.c` | the libraries driven from memory (below) |
| `tests/host/ld/` | `src/` the fixtures' sources, `mkfix.sh` which makes `fix/` from them in the build's Docker image, `fix/` the kept files (76, 524 KB), `elfcmp.py` (two programs held against each other, with a reader of its own), `tcld.py` (the `TC_LD` switch's stand-in for `$(LD)`), `oracle.py` (the three programs against the kept files and, where they are installed, against GNU's tools), `smoke-tcld.py` (the smoke test on a `TC_LD=1` initrd, below) |
| `tools/qemu-run.py` | one block in `SMOKE`, marker `echo tc-ld` |
| `rootfs/share/ld/` | `start.obj`, `main.obj`, `libsay.a`: what the smoke block links on SurfOS (3.3 KB in the initrd; copies of three kept fixtures, which `oracle.py` checks) |
| `rootfs/man/ld.txt`, `ar.txt`, `nm.txt` | the pages |

The libraries are 2,290 lines of C and 460 of headers, the three mains and `ldio.c` 520, the test 1,810, the
Python beside it 580.

## Decisions

**The layout is user.ld's, in code, and GNU's byte for byte.** There is no script reader: `ldint.h` states the layout, and
`output.c` holds it. Where GNU's ld with `-T user/user.ld` leaves a choice the script does not show, GNU's choice was
found by trying it (its map, `readelf`), never from its source:

- the order inside an output section is the order of the files and, within a file, of its sections (`*(.text .text.*)`
  is one pattern list, so `.text` and `.text.f` of one object stay in the object's order); `.text.startup` of every
  file comes first; a library's members are in the order they were taken;
- a member is taken by walking the library's symbols in the archive's order (members in order, each one's symbols in
  its symbol table's order), taking the member of the first symbol that is still undefined, and walking again until a
  walk takes nothing. This is the order GNU's ld shows for every program SurfOS has;
- gaps between sections of code are filled with `66 90` pairs and a last `90`; other gaps with zeroes;
- an output section that ends up empty is left out; one of the script's four still moves the place the next of the
  four starts from to its own (page) boundary, and a section of another name starts from the end of the last section
  that has anything. The fixtures `edge-a` to `edge-f`, `orphans` and `commons` hold these;
- sections of other names (`.mycode`, `.mydata`): code after `.text`, read-only data after `.rodata`, data after
  `.data`, zeroes after `.bss`, each as aligned as its most aligned part;
- program headers: sections that follow each other with the same rights are one (`.data` and `.bss`), and sections
  that share a page are one with the rights of both, as GNU's are. Each one's place in the file is its address modulo
  4096 (Linux maps a program so; SurfOS reads it), the first at 0x1000.

**Strings are not merged.** GNU's ld joins equal strings of `SHF_MERGE` sections (`.rodata.str1.1`), and folds a
string into the tail of a longer one. This linker places those sections as they are. It costs 64 bytes of `sed`'s
5,447 bytes of read-only data and nothing in `hello`, and it is the one place where the two linkers' outputs differ for
SurfOS's programs. Joining them GNU's way would have meant taking its algorithm from memory of its source, which the
brief rules out; a way of my own would have saved those bytes and made the outputs differ everywhere. So the tests give
GNU's ld copies of the objects with the merge marks taken off (`objcopy --set-section-flags`), give this linker the
objects as they are, and require the two programs to be the same bytes.

**The index in an archive is never read.** `ld` makes its own from the members, with the code `ar` writes the index
with. An archive without an index, with a stale one or with a lying one links the same, and one untrusted table less
is parsed. The order is the one GNU's `ar` writes, so nothing changes against GNU's ld.

**Libraries are searched again.** After the last input every library is searched again while any still gives a
member (the brief). For the command lines GNU's ld accepts, the result is GNU's; `liba2.a liba1.a` with a dependency
back into the first links here and not there. The walks over a library's symbols are not made whole: when a symbol
starts being asked for, the library's entries of that name go onto a heap by their place in the index, and a walk
visits only those, in order (`ldint.h`, `wanted()`). The order is the plain walk's, entry for entry; the cost is each
entry once, where the plain walk costs a walk for every member in the worst case. A test links a library of 20,000
members that each need the one before.

**Common symbols** get their room at the start of `.bss` in the order they were first seen, each aligned as the most
aligned of its declarations and as large as the largest. GNU's ld places them in the order of its hash table, which
cannot be had without its source, so where objects have common symbols the two programs agree on everything but the
places inside `.bss` (the fixture `commons`; `elfcmp.py --commons`). GCC's objects have none (`-fno-common` is its
default); `cc1`'s tentative definitions will.

**What is refused, by name:** any relocation but `R_386_32`, `R_386_PC32`, `R_386_PLT32` (and `R_386_NONE`, which
does nothing); section groups (COMDAT); thread-local storage; indirect functions; `SHT_RELA` for a loaded section;
alignments above 1 MB; more than 1,024 section names of an object's own; a program that would reach the 4 MB SurfOS
keeps for the stack (0x7fc00000). Relocations of sections that are left out are never looked at, as GNU's are not: an
object with a reference to nothing links under `--gc-sections` when nothing reaches that reference.

**Debug sections are not carried over.** Nothing a program does not load is in the output (`.debug_*`, `.comment`).
The brief puts debug information out of scope; GNU's `hello` is 153 KB, this one's 22 KB, with the same loaded bytes.

**The names `etext`, `edata`, `end`, `__bss_start`** (and `_etext`, `__etext`, `_edata`, `__edata`, `_end`, `__end`)
are defined for a program that refers to them and that no object or library defines, as `PROVIDE` would:
`tests/host/ld/src/names.ld` is user.ld with those lines, and the fixture `names` is GNU's link with it. `end` is the
end of everything the program loads.

**Untrusted input.** `elf_open()` holds every offset and size against the file's length with a test that cannot wrap
(`span_ok()`), every name against its string table (which must end in a 0), every section index against the count,
before anything else reads the file; a relocation's place and symbol are checked in the walk that follows it, and
again in `relocate()` where the bytes are written. Values of the format are kept in `unsigned long` and never summed
before the sum is known to fit 32 bits, so the 64-bit Mac and 32-bit SurfOS decide alike. The archive reader never
moves backwards and never follows an offset: a member that is an archive is just bytes. Nothing recurses: what the
entry reaches is walked with a queue (a test links a chain of 20,000 sections).

**Memory.** One pool a run (`ld_alloc()`), freed whole when `ld_run()` returns; `ar` and `nm` hold one array each.
A run that fails leaves `out` as long as it was: never half a program.

**Files.** `ld` and `ar` write a file beside its name and rename it (`saveutil.h`); `ar x` writes each member so too,
and refuses a member whose name is a path. The host tools (`-DTC_HOST`) do the same with POSIX calls, since
`saveutil.h` reads SurfOS's `struct stat`; a program there gets mode 0777 less the umask, for rt's Linux mode.

**`ar` is always deterministic** (GNU's `D`): date 0, owner 0/0, mode 644 for what it adds; a member it carries over
keeps its header. `ar rc` of the same files is the same bytes as GNU's `ar rcsD`.

**The `TC_LD` switch.** `make TC_LD=1` links every user program with `$(BUILD)/host/tc/ld` through
`tests/host/ld/tcld.py`, which takes `-T user/user.ld` out (any other script is an error) and passes the rest;
`TC_LD=check` also links each with GNU's ld and fails the build on any difference. A stamp in `$(BUILD)/user/bin`
makes the programs link again when the linker changes hands, in either direction, so a default build never ships
programs the other linker made. Without `TC_LD` the block adds one `test -f` to a make run and nothing else.

**`rootfs/share/ld/`** is a folder of this track's own, beside rt's `rootfs/share/cc/` (its `hello.c` and
`Makefile`): `start.obj`, `main.obj` and `libsay.a`, 3.3 KB together, which the smoke block links on SurfOS. The brief
names no owner for it. No file of it has a name or a path of rt's, so the two folders merge without touching, and
rt's rule for the initrd copies `rootfs/` whole as today's does. The block needs them because on this branch the
initrd has no `crt0.o` or `libsurf.a` to link against; once rt's `/initrd/lib` is there the integrator may point the
block at that instead and drop the folder (`oracle.py` has one check that the three files are the kept fixtures).

**tc.h** was enough: no field is missing from `struct ld_opts` or `struct ld_input`. `-L`, `-l` and `-M`'s printing
are the main's.

## What was left out

- String merging, and debug information in the output (above).
- `-r`, linker scripts, shared libraries, PIC: out of the brief's scope; each is refused with a sentence.
- `ar`'s `m`, `q`, `u`, positions and thin archives; `nm`'s `-a`, `-S` and other formats. The pages say so.
- A common symbol does not make `ld` take a library member that defines it (GNU's ld does in one corner case).
- The symbols' table is a hash table with chains: an object made so that its names all collide costs time (never
  memory or safety). GNU's ld is no different there.
- The pages' SEE ALSO name only each other: `cc`, `as` and `make` have no pages on this branch, and
  `tests/test_man.py` fails on a name without one. The integrator may add them.
- `make TC_LD=1 test-all` does not run whole: one check of the smoke test counts on a program's size (Tests, below).
- On the laptop: nothing of this has run there.

## Tests

`make unittest` runs `unittest-tc-ld`: `test_ld` and `oracle.py`.

**`test_ld`** (99,529 checks; 98,873 damaged files): see its header. In short: 16 programs GNU's ld linked, linked
again and held to GNU's addresses, bytes, program headers and symbols; each output's checksum a constant, the same on
the 64-bit Mac and in the image's 32-bit build; symbols' rules in both orders on objects made byte by byte; the
relocations' arithmetic; over 30 damaged objects each refused in the words expected; libraries in any order, twice, without
an index, in BSD's format, 20,000 members deep; `ar`'s bytes against GNU's, its listing, deleting, replacing; 17 damaged archives; `nm`
against GNU nm's text in four modes on five files; every allocation of ten jobs refused in turn; and every kept file
cut at each length, each field of its headers set to nine wild values, and random damage, through the linker, `ar`
and `nm`, with nothing left allocated after any. Line coverage of the five library files by this test is 98% (clang's
`llvm-cov`); what it does not reach is the 256 MB limits.

**`oracle.py`** (96 checks on the Mac, where there are no GNU binutils for the i386; more in the image, where it also
has GNU's ld link the kept objects now, GNU's `ar` and `ld` read an archive `ar` wrote and the reverse, and GNU's `nm`
and `readelf` read programs `ld` linked).

**Sanitizers** (the Mac's clang, `-fsanitize=address,undefined`): `test_ld long` and `test_ld long SEED` for 24 seeds,
3.4 million damaged files, clean (half of them on the code as committed). The command is in the test's header.

**Every SurfOS program against GNU's ld:** `make TC_LD=check user` at `O=0` and `O=2` in the image links all 100
user programs (`ld`, `ar` and `nm` among them) with both linkers and compares each: every loaded section's address and bytes, every program header,
every symbol. All agree.

**On SurfOS, in QEMU:** the smoke block `echo tc-ld` links a program from two objects and a library on `/hda1` with
the `ld` that runs on SurfOS, runs it, lists it with `nm`, shows a failed link leaving the old program, takes the
library apart with `ar`, makes it again and links from it to the same bytes.

**The smoke test from an initrd this linker linked (`TC_LD=1`):** 558 of its 559 checks run and pass at `-O0` and at
`-O2`, with all 100 programs linked by `$(BUILD)/host/tc/ld`: `hello`, `bc`, `awk`, `sed`, `diff`, `gzip`, `tar` and
every other program the test starts. The one that does not run is `@ftpd-abort`, and `make TC_LD=1 test-all` as it
stands stops there with an exception in the harness. That check needs a file so large that a transfer of it waits
for room: `BIG.BIN`, four copies of `/initrd/bin/undertow`, "2.5 MB" in its comment. GNU's `undertow` is 670 KB
and 926 KB, most of it GCC's debug sections; this linker's is 440 KB and 430 KB, `BIG.BIN` 1.7 MB, the transfer does
not wait and the FTP session gets out of step. It is the file's size, not its bytes (`TC_LD=check` holds `undertow`
to GNU's link byte for byte), and the smoke test's lines are not this track's to change. `tests/host/ld/smoke-tcld.py`
runs the harness as it is with that check left out when `BIG.BIN` is under 2.5 MB, and says so in its place; that is
how the 558 were run, through the suite lock. **For the integrator:** `BIG_BIN` made of as many copies as give
2.5 MB (and the three checks' `* 4` with it) lets `make TC_LD=1 test-all` run whole, and rt's `TC=surf` initrd, which
has no debug sections either, will need the same. (The initrd of that run is 7.2 MB at `-O2`; GNU's, with the debug
sections, 29.7 MB.)

## Where the code comes from

Written for this track from: the ELF specification (Tool Interface Standard, Portable Formats Specification 1.2), the
System V ABI's Intel386 supplement (the relocations, their numbers and arithmetic), the `ar(4)`/`ar(5)` manual pages
of System V and BSD, the manuals of GNU's `ld`, `ar` and `nm`, and what those three programs do, looked at from
outside: `ld -M`, `readelf`, `objdump`, `od`. No source of GNU's binutils, gold, lld, mold, tcc or any other linker
or archiver was opened or reproduced. The hash of a symbol's name is Fowler, Noll and Vo's FNV-1a; the test's random
numbers are Marsaglia's xorshift.
