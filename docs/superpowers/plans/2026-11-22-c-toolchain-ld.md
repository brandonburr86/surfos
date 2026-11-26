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
| `tests/host/ld/` | `src/` the fixtures' sources, `mkfix.sh` which makes `fix/` from them in the build's Docker image, `fix/` the kept files (98, 644 KB), `elfcmp.py` (two programs held against each other, with a reader of its own), `tcld.py` (the `TC_LD` switch's stand-in for `$(LD)`), `oracle.py` (the three programs against the kept files and, where they are installed, against GNU's tools), `layouts.py` (random programs for the layout, linked by both linkers), `smoke-tcld.py` (the smoke test on a `TC_LD=1` initrd, below) |
| `tools/qemu-run.py` | one block in `SMOKE`, marker `echo tc-ld` |
| `rootfs/share/ld/` | `start.obj`, `main.obj`, `libsay.a`: what the smoke block links on SurfOS (3.3 KB in the initrd; copies of three kept fixtures, which `oracle.py` checks) |
| `rootfs/man/ld.txt`, `ar.txt`, `nm.txt` | the pages |

The libraries are 2,710 lines of C and 540 of headers, the three mains and `ldio.c` 550, the test 2,390, the
Python beside it 920.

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
  that has anything. Which sections are empty is settled in a trial pass in which sections of other names start
  where the script has come to (after an empty `.data`'s page boundary), and a section empty there stays out even
  where its final place would need padding for an aligned, empty input: its symbols are at its unaligned start.
  The fixtures `edge-a` to `edge-f`, `orphans`, `commons`, `pad-a` and `pad-b` hold these;
- sections of other names (`.mycode`, `.mydata`): zeroes after `.bss` whatever their rights, anything writable
  after `.data` (code that may be written too), other code after `.text`, other read-only data after `.rodata`, each
  as aligned as its most aligned part, in the order in which a kept section of theirs first comes (under
  `--gc-sections` a dropped input does not count);
- a symbol of a section that is left out is said to be in a neighbouring section, as GNU's ld says it: the rule
  is `neighbour()` in `output.c`, fitted to every arrangement tried;
- program headers: a new one where code begins or ends, where a writable section follows a header with nothing
  writable, and at a hole of a whole page or more; sections that share a page are one header with the rights of
  both; zeroes that may not be written stay with `.bss`. Each one's place in the file is its address modulo 4096
  (Linux maps a program so; SurfOS reads it), the first at 0x1000, and one with no bytes in the file has a place
  inside the first page.

**Strings are not merged.** GNU's ld joins equal strings of `SHF_MERGE` sections (`.rodata.str1.1`), and folds a
string into the tail of a longer one. This linker places those sections as they are. It costs 64 bytes of `sed`'s
5,447 bytes of read-only data and nothing in `hello`, and it is the one place where the two linkers' outputs differ for
SurfOS's programs. Joining them GNU's way would have meant taking its algorithm from memory of its source, which the
brief rules out; a way of my own would have saved those bytes and made the outputs differ everywhere. So the tests give
GNU's ld copies of the objects with the merge marks taken off (`objcopy --set-section-flags`), give this linker the
objects as they are, and require the two programs to be the same bytes.

**The index in an archive is never read.** `ld` makes its own from the members, with the code `ar` writes the index
with. An archive without an index, with a stale one or with a lying one links the same, and one untrusted table less
is parsed. The order is the one GNU's `ar` writes, so nothing changes against GNU's ld. A member that is an ELF file
and no i386 object (one for another machine, a damaged one, a program) gives no symbols and is passed over with a
warning that names it; `ar` says the same of such a member when it writes an index without it. A member that is no
ELF file at all (a text file) is nothing to either, and nothing is said: that is the reading taken of "for any
reason", since a library may carry such files and a warning for each at every link would hide the ones that matter.

**Libraries are searched again.** After the last input every library is searched again while any still gives a
member (the brief). This is not always GNU's result for a command line GNU's ld accepts, and the first account was
wrong to say so. Where GNU's ld would end with an undefined reference, this links: `liba2.a liba1.a` with a
dependency back into the first. And where GNU's ld links, a library early on the line can here give a member that
GNU's never takes: with `--gc-sections start.o mh.o rt.o libA.a libB.a`, `mh.o` holding a weak `hook`, libB's member
an unreachable function that calls `baz`, and libA's member `baz` and a strong `hook`, GNU's program has `mh.o`'s
`hook` and this one libA's (the reviewer's case `rs1`). `ld.txt` says so with that example, and says how to make
the two agree: a library after everything that needs it. The walks over a library's symbols are not made whole:
when a symbol starts being asked for, the library's entries of that name go onto a heap by their place in the index,
and a walk visits only those, in order (`ldint.h`, `wanted()`). The order is the plain walk's, entry for entry; the
cost is each entry once. A test links a library of 20,000 members that each need the one before.

**The entry is asked for from the start,** as if an object referred to it, so a start file that is a library's
member is taken, wherever the library stands (GNU's ld does the same: the fixtures `entry` and `entry-first`).

**Common symbols** get their room at the start of `.bss` in the order they were first seen, each aligned as the most
aligned of its declarations and as large as the largest. GNU's ld places them in the order of its hash table, which
cannot be had without its source, so where objects have common symbols the two programs agree on everything but the
places inside `.bss` (the fixture `commons`; `elfcmp.py --commons`). GCC's objects have none (`-fno-common` is its
default); `cc1`'s tentative definitions are common symbols, so these rules are the ordinary case for the toolchain's
own compiler: a symbol that is so far only common takes the member of a library that defines it outright (not as
another common symbol, and not weakly: GNU's ld was tried on each), and a definition that takes a common symbol's
place keeps the common symbol's size and is an object when it has no size or type of its own (the fixture `pull`).

**What is refused, by name:** any relocation but `R_386_32`, `R_386_PC32`, `R_386_PLT32` (and `R_386_NONE`, which
does nothing); section groups (COMDAT); thread-local storage; indirect functions; `SHT_RELA` for a loaded section;
alignments above 1 MB; more than 1,024 section names of an object's own; a program that would reach the 4 MB SurfOS
keeps for the stack (0x7fc00000). Relocations of sections that are left out are never looked at, as GNU's are not: an
object with a reference to nothing links under `--gc-sections` when nothing reaches that reference. A symbol whose
value lies outside its section is not refused: the format sets no bound, an assembler writes `table - 4` so, and
nothing reads through a value.

**Options are whole words first.** `ld` matches the options that are words before any that is a letter with its
value joined on, so `-export-dynamic` is an unknown option and not an entry named `xport-dynamic`; `-eNAME` is an
entry only when NAME is a name and nothing else. What a GNU link line for a static i386 program carries and that is
so here anyway is taken and means nothing new (`-m elf_i386`, `-melf_i386`, `-nostdlib`, `-static`,
`--no-undefined`, `--no-gc-sections`, `--start-group`, `--end-group`); every other option is refused by name. `ar`
takes `D` (it is how `ar` works) and refuses `u`, `m`, `q`.

**Names from a file are printed without their control characters.** A symbol's, a section's or a member's name
reaches a terminal in `nm`'s and `ar`'s listings, in `ld`'s map and in every message; each control character in one
is written as `\xNN` (`elf_put_name()`, `elf_vsay()`), so a member named with an escape sequence clears no screen.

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
entry reaches is walked with a queue (a test links a chain of 20,000 sections). No search is a list that a file's
names can lengthen: the symbols are a balanced tree (Andersson's) ordered by hash and then name, a library's index
is sorted and searched by halving, and the map takes each section's symbols from a list made in one pass. The
first table was hash chains, and 200,000 names made to collide took 37 seconds; `ld_steps` counts the comparisons,
and tests hold them to a bound for 20,000 such names, in an object and in a library, and for a map of 20,000
sections.

**Memory.** One pool a run (`ld_alloc()`), freed whole when `ld_run()` returns; `ar` and `nm` hold one array each.
A run that fails leaves `out` as long as it was: never half a program.

**Files.** `ld` and `ar` write a file beside its name and rename it (`saveutil.h`); `ar x` writes each member so too,
and refuses a member whose name is a path. The host tools (`-DTC_HOST`) do the same with POSIX calls, since
`saveutil.h` reads SurfOS's `struct stat`; a program there gets mode 0777 less the umask, for rt's Linux mode.

**`ar` is always deterministic** (GNU's `D`): date 0, owner 0/0, mode 644 for what it adds; a member it carries over
keeps its header. `ar rc` of the same files is the same bytes as GNU's `ar rcsD`.

**The `TC_LD` switch.** `make TC_LD=1` links every user program with `$(BUILD)/host/tc/ld` through
`tests/host/ld/tcld.py`, which takes `-T user/user.ld` out (any other script is an error) and passes the rest;
`TC_LD=check` also links each with GNU's ld and fails the build on any difference. Any other value, `0` too, is an
error. With `TC_LD` the programs depend on the linker and on `tcld.py` as on their objects, so a changed linker
links them again. Who linked them last is the text of a file beside them, which the programs depend on and whose
rule rewrites it only when the linker changes hands, in either direction; that happens when make builds, and
nothing is deleted or written while make reads the Makefile (`make -n` is safe). A tree in which `TC_LD` was never
used has no such file and no rule for one. `oracle.py` runs these very lines, taken out of the Makefile, in a small
makefile whose linking writes who linked.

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
- With `--gc-sections`, GNU's ld sometimes keeps an empty `.bss` (and an empty program header for it) when a
  symbol of an empty, aligned `.bss` input is referred to; this leaves it out, and the symbol, at the same address,
  is said to be in a neighbouring section. Two of the 600 random programs below show it. No rule for when GNU's
  does was found from outside.
- The pages' SEE ALSO name only each other: `cc`, `as` and `make` have no pages on this branch, and
  `tests/test_man.py` fails on a name without one. The integrator may add them.
- `make TC_LD=1 test-all` does not run whole: one check of the smoke test counts on a program's size (Tests, below).
- On the laptop: nothing of this has run there.

## Tests

`make unittest` runs `unittest-tc-ld`: `test_ld` and `oracle.py`.

**`test_ld`** (99,631 checks; 98,873 damaged files): see its header. In short: 22 programs GNU's ld linked, linked
again and held to GNU's addresses, bytes, program headers and symbols; each output's checksum a constant, the same on
the 64-bit Mac and in the image's 32-bit build; symbols' rules in both orders on objects made byte by byte; a
library's member taken for a common symbol, and not for a weak or a common definition; the entry from a library;
the relocations' arithmetic; over 30 damaged objects each refused in the words expected; a member that is no i386
object passed over; symbols outside their sections; libraries in any order, twice, without an index, in BSD's
format, 20,000 members deep; a bound on the steps of every search for 20,000 names made to collide and for a map of
20,000 sections; names with escape sequences in every listing and message; `ar`'s bytes against GNU's, its listing,
deleting, replacing; 17 damaged archives; `nm` against GNU nm's text in four modes on six files; every allocation of
ten jobs refused in turn; and every kept file cut at each length, each field of its headers set to nine wild values,
and random damage, through the linker, `ar` and `nm`, each damaged file in a block of exactly its size, with nothing
left allocated after any.

**`oracle.py`** (145 checks on the Mac, where there are no GNU binutils for the i386; more in the image, where
it also has GNU's ld link the kept objects now, GNU's `ar` and `ld` read an archive `ar` wrote and the reverse, GNU's
`nm` and `readelf` read programs `ld` linked, and a hundred random programs of `layouts.py` linked by both linkers
with and without `--gc-sections`). It runs the three programs as a person would: options that are refused by name,
the statuses, a failed link that leaves the old program, and the Makefile's `TC_LD` lines under make itself.

**Random layouts** (`tests/host/ld/layouts.py`, written for the review's round after the reviewer's own generator
showed what the fixtures had not): programs of one to three objects with sections of every kind, size and
alignment. Of 600 links (seeds 1 to 300, with and without `--gc-sections`) all 600 are GNU's program byte for byte.

**Sanitizers** (the Mac's clang, `-fsanitize=address,undefined`): `test_ld long` on the tree as committed, one run at
a time: 136,673 damaged files, each in a block of exactly its size, clean. (Before the review 3.4 million had run
clean in blocks with room to spare, which a read past a file's end could have hidden; the reviewer ran 12 million
in exact blocks and found none.) The command is in the test's header.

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

## The review's round

An independent review of 9f54d1b9..f496ec08 found no memory fault and five medium faults; all were real. What
changed, by its numbers:

1. **A common symbol takes a library's member that defines it outright** (`entry_wanted()`, `wanted()` at the
   moment a symbol becomes common). The first account called this a corner; with `.comm` for every tentative
   definition it is the ordinary case. `test_common_library`, the fixture `pull`.
2. **No search is a chain.** The symbols are a balanced tree, a library's index is sorted; `ld_steps` and
   `test_colliding_names` hold the bound (270,000 steps for 20,000 colliding names, where the chains took 200
   million).
3. **A symbol outside its section is taken** (`elfread.c` no longer bounds a value), and `ar` warns when an ELF
   member is left out of the index. `test_symbols_outside`, the fixture `biased`.
4. **`TC_LD`** makes the programs depend on the linker; nothing is deleted while make reads the Makefile; only `1`
   and `check` are taken. `oracle.py`'s `tcld_switch()` runs the Makefile's own lines.
5. **The entry is asked for from the start.** `test_common_library`'s last two checks, the fixtures `entry` and
   `entry-first`.
6. **A member that is no i386 object is passed over with a warning.** `test_foreign_member`.
7. **Options are whole words first; `u` is refused; names from a file are escaped.** `oracle.py`,
   `test_escaped_names`.
8. **Every damaged file is in a block of exactly its size** (`exact_copy()`), and the map takes each section's
   symbols from a list (`test_map_steps`).
9. **The words about searching libraries again** are corrected above and in `ld.txt`, with the reviewer's example.

The lows: an empty aligned section is laid out in GNU's two passes (padding where GNU pads, none where it does
not); a symbol of an empty section is in the neighbour GNU names; program headers part where GNU's do, at holes
too; a writable and executable section of another name goes with the data, and zeroes that may not be written
after `.bss`; a header without bytes has its place inside the file's first page. Two things beyond the list came
out of the same comparison: sections of other names are ordered by their first kept input (under `--gc-sections`
GNU's order differs from the order of appearance), and a definition that replaces a common symbol keeps the
common symbol's size and type when it has none. One thing stays as it was and is in "What was left out": GNU's
empty `.bss` under `--gc-sections`.

## Where the code comes from

Written for this track from: the ELF specification (Tool Interface Standard, Portable Formats Specification 1.2), the
System V ABI's Intel386 supplement (the relocations, their numbers and arithmetic), the `ar(4)`/`ar(5)` manual pages
of System V and BSD, the manuals of GNU's `ld`, `ar` and `nm`, and what those three programs do, looked at from
outside: `ld -M`, `readelf`, `objdump`, `od`. No source of GNU's binutils, gold, lld, mold, tcc or any other linker
or archiver was opened or reproduced; the layout's rules for empty sections, their symbols and the program headers
are fitted to what GNU's ld was seen to write for the cases in `tests/host/ld/src/` and for `layouts.py`'s programs.
The hash of a symbol's name is Fowler, Noll and Vo's FNV-1a; the tree of symbols is Arne Andersson's ("Balanced
search trees made simple", 1993); the tests' random numbers are Marsaglia's xorshift.
