# The C toolchain, track driver: cc

Account of the track `tc/driver` of the brief `2026-11-22-c-toolchain.md` (its "Stage 2" `cc` paragraph and smoke
block, moved here from track rt): what was built, the decisions a reviewer would ask about, **the integration
findings** (this track is the first to run the real stages together), the tests and their counts, what is owed, and
where the code comes from. `TC=surf` and the bootstrap are not this track's and were not started.

## Where this stands (11/25/26)

The work was paused on 11/22 and resumed on 11/25 with Docker off and the disk short, so **everything below was
done on the Mac, and nothing is committed**: the rule is that `make unittest` (in Docker) and `make test-all`
(through the lock) pass on the tree that is committed, and neither has run on this one. The tree is the trial merge
`93cdcccf` plus the uncommitted files of this track.

| | State |
|---|---|
| The joined tree builds | Yes: `./devenv/build.sh O=2` on 11/22, in Docker, exit 0, with no fix needed and no "overriding" warning from make (the six blocks do not collide). Before this track's files were added. |
| `make unittest` on the joined tree | **Not known.** The run of 11/22 was stopped at the pause before it reached any toolchain block (it had passed everything up to `test_fsck`). |
| `cc`: the driver, its main, the Makefile blocks, the man page, the smoke block | Written. Built and tested on the Mac (clang, also under AddressSanitizer and UndefinedBehaviorSanitizer). |
| `make unittest-tc-driver` | Passes on the Mac: `test_driver` 1032 checks, `tool.py` 24 checks; the corpus part says it is skipped there. Not run in Docker. |
| The corpus through the real toolchain | Run on **SurfOS in QEMU** on the Mac (`tests/cc/run.py --mode surfos`), three ways: 30 of 35 pass, 4 fail (all four in cc1), 1 skipped for want of GCC and passing with clang's object in GCC's place. **Not run in `linux` mode** (Docker). |
| The smoke block `echo tc-driver` | Passes in QEMU at -O2 (7 checks), with one substitution: `/initrd/bin/cc` was a `cc` that the Mac's `cc` had compiled and linked (cc1's code), added to a copy of the export's initrd, because GCC's `cc` for SurfOS is built in Docker. |
| `$(BUILD)/user/bin/cc` by GCC, `$(BUILD)/host/tc/cc` by GCC at `-m32` | Not built (Docker). `make -n` resolves both rules. |
| `make test-all` | Not run. |

## What was built

| File | What |
|---|---|
| `user/cc/driver/cc.h` | `cc_run()` and the two structures it is handed: `struct cc_sys` (read a file, replace a file, standard output, a stage's message, a line of cc's own) and `struct cc_env` (the two folders, the date) |
| `user/cc/driver/driver.c` | all of `cc` but its system calls: the command line, the plan (what will be written, held against what is read), each file through its stages, the link (550 lines) |
| `user/cc/driver/main.c` | the program: the only file that opens anything. `saveutil.h` on SurfOS, the host's calls under `TC_HOST` |
| `rootfs/man/cc.txt` | the page |
| `tests/host/test_driver.c` | `cc_run()` from memory with the real four stages |
| `tests/host/driver/tool.py` | the program for what its main adds (real files) |
| `tests/host/driver/corpus.py`, `known.txt` | the corpus of `tests/cc` built by one `cc` command a test, in `linux` mode; the tests known to fail and why |
| `tests/host/driver/tools/` | `cc` under the names `cpp cc1 as ld`, for `tests/cc/run.py --tools` |
| `Makefile` | two insertions: `USER_PROGS += cc` and its block after the `wkit` line; the host block (`$(BUILD)/host/tc/cc`, `test_driver`, `unittest-tc-driver`, `test-tc-driver-corpus`) before `unittest: $(BUILD)/host/test_blibc` |
| `tools/qemu-run.py` | one block, marker `echo tc-driver`, before the filters' block |

`cc [-c] [-S] [-E] [-o out] [-I dir] [-D name[=value]] [-U name] [-L dir] [-l name] [-s] [-w] [-Wall] [-O...] [-g]
file...`, as the brief's paragraph has it. A file by its ending (`.c .i .s .S .o .a`); `.S` goes through `cpp` with
`__ASSEMBLER__` defined; `-E` to standard output or `-o`, `-S` to `file.s`, `-c` to `file.o`, otherwise a link into
`a.out` or `-o`: `crt0.o`, the files in their order, the `-l` libraries, `libsurf.a`, `libcc.a`, with
`--gc-sections`. The folders are `/initrd/lib` and `/initrd/include`, or `SURFCC_LIB` and `SURFCC_INCLUDE`. Every
stage runs in this process on a `struct tc_buf`; the only file a link writes is the program. Status 0, 1, 2.

## Decisions a reviewer would ask about

- **The logic never touches the machine.** `driver.c` reads and writes only through `struct cc_sys`. `test_driver`
  gives it a table of files, and so sees a run's whole effect: which files were written, how often, as a program or
  not, and that a failed build wrote none.
- **One file at a time, and each stage's input freed when the next has its output.** Two buffers swap through the
  stages. A build's memory follows its largest file and, at the link, the objects and libraries together. A build
  of three files makes about 420 allocations of the driver's and the stages' together.
- **A file with errors does not stop the others** (their errors are wanted too), but nothing is linked then.
  Trouble (status 2) stops the run where it is.
- **The plan comes before any work.** What the run will write is held against what it reads, comparing names as FAT
  does (ignoring case): `cc -o hello.c hello.c`, `cc -S x.S` (whose `x.s` is `x.S` on FAT), and `cc -c a/x.c b/x.c`
  (one `x.o` twice) are refused with status 2 before a file is opened. Only names as written are compared: `./x.c`
  and `x.c` are two names to it.
- **`-c` and `-S` write into the folder `cc` runs in**, under the source's own name with another ending, as every
  `cc` does; `-o` names another place.
- **Endings.** `.C .I .O .A` are taken as the small letters (a file from elsewhere on FAT may be listed in
  capitals); `.s` and `.S` are told apart as written, since they mean different things. Any other ending is
  refused (status 2) rather than handed to the linker as GCC does: `cc notes.txt` then says what `cc` takes, where
  the linker would say that the file is no object. `-` (standard input) is not taken.
- **Options are the brief's list and nothing more.** `-O...` and `-g...` are taken (`-g` said once a run, as a line
  of `cc`'s, not an error); every other option is refused with the usage line. So `-Wextra`, `-std=c99`,
  `-pedantic`, `-static` and `-lm` (below) stop a makefile written for GCC with a clear message, rather than being
  passed over.
- **Of `-c -S -E` together, the earliest stop wins.** With `-c`, `-S` or `-E`, `-o` may name what one file is made
  into; with more than one it is refused. A file the mode has nothing to do for (`cc -c x.o`, `cc -E x.i`) is left
  alone with a line saying so, and the status stays 0.
- **Messages.** A stage's message goes out as it is (`file:line: error: text`), through a `struct tc_diag` of the
  driver's own for each stage run, so the limit of 20 errors is each file's and each stage's. A line of `cc`'s own
  is `cc: what: why`. A file that cannot be read is said by `cc` and is status 2: `cc` reads the file on the
  command line itself and serves that copy to `cpp`, so it is read once.
- **The one message that is rewritten.** When `as` refuses what `cc1` wrote, the line it names is a line of text
  nobody can see, and the fault is the toolchain's. It is said against the source's name, as a fault of `cc`'s, and
  the status is 2, not 1. No input was found that reaches this (see "What fit"), so it is the one path of the
  driver that no test runs.
- **An in-memory object's name is its source's** (`hello.c`), for the linker's messages (`hello.c: error: in
  function 'main': undefined reference to 'f'`) and the object's file symbol.
- **`main.c` under `TC_HOST`** writes a file as `as`'s and `ld`'s mains do there (a new file beside it, renamed),
  and gives a program the mode that lets the host run it. The host tool is strict C99 with `_POSIX_C_SOURCE`, at
  `$(HOSTFLAGS)` (so `-m32` in Docker), all four stages in it.
- **The Makefile block names no other track's variable.** `TCCC_STAGES` lists each stage's library files (cpp's
  and ld's by name, cc1's and as's by wildcard without `main.c`, as their own blocks do), and they are compiled
  into objects of `cc`'s own under `$(BUILD)/user/cc/driver/`. That compiles the stages a second time for SurfOS;
  one shared rule would do after the integration. `libcc.a` is named by its path, since rt's rule for it comes
  later in the file, and is linked because the compiler divides 64-bit numbers.
- **`known.txt`.** `corpus.py` in `make unittest` would fail for faults that are other tracks' and open. It takes
  a list of the tests known to fail, each with its reason; one of them failing does not fail the run, one of them
  passing is said (`NOW PASSES`), and any other failure fails it. `make test-tc-driver-corpus` runs the corpus
  three ways with no list, as a report, outside `unittest`.

## The corpus through the real toolchain

**Where and how.** On SurfOS in QEMU (the export of 11/22: `build/docker/build/O2/surfos.bin`, its initrd and a
copy of its test disk), with `tests/cc/run.py --mode surfos` and the sysroot as the initrd has it (`--lib
.../images/initrd/lib --include .../images/initrd/include`). The tools were built on the Mac by clang from the
tree's sources. Three ways, all with the same result:

1. the four stages as four programs (`cpp`, `cc1`, `as`, `ld` from each track's own `main`), as the harness calls
   them;
2. `cc` behind the four names (`tests/host/driver/tools`), a stage at a time;
3. one `cc` command a test (`cc -I ... NAME.c... -o program`: the four stages in one process, in memory).

For the 31 single-file tests that build, routes 1 and 2 make **the same bytes**, object and program (built in
the same folder under the same names). This is not the `linux` mode the task asks for: that needs the Linux shim's
libraries, which GCC builds in Docker.

| Test | Result | |
|---|---|---|
| bitfields, c99, calls, control, expressions, float_arith, float_conv, funcptr, headers, hello, input, int64_arith, int64_div, int_arith, int_conv, linkage, math_lib, memory, pointers, preprocessor, scope, setjmp_jump, status, std_headers, stdio_file, strings, struct_value, switch_stmt, types_misc, variadic | **pass** (30) | output and status as the corpus keeps them |
| mixed | skipped by the harness (no GCC on the Mac); **passes** with clang's object | `other.gcc.c` and `tests/cc/gnu/fixuns.c` compiled by `clang -target i386-unknown-linux-gnu -march=i486 -mno-sse` in GCC's place, `main.c` by `cc`, linked by `cc`: the output is the corpus's. Clang is not GCC: the pairing with GCC itself is owed |
| float_wide | **fails**: cc1 | lines 5, 7, 8, 9, 12 of its output (findings 3 and 4) |
| int_const | **fails**: cc1 | line 15: `floating: 0 1 0`, the corpus has `1 1 0` (finding 4) |
| initialisers | **fails**: cc1 | line 11: `... \| 0 0`, the corpus has `... \| 3 0` (finding 2) |
| struct_layout | **does not compile**: cc1 | `struct_layout.c:26` and `:27` (finding 1) |

## The integration findings

Each with the stage at fault, the smallest input, what happened and what should have. None was fixed here: the
files are their owners'. Nothing blocked the rest, so there is no local patch.

| # | Stage | Smallest input | What it did | What it should do |
|---|---|---|---|---|
| 1 | cc1 (against rt's corpus) | `struct s { char c; int i __attribute__((packed)); char d; };` and `struct a { char c; int i __attribute__((aligned(8))); };` | `error: an attribute on one member is not supported` (cc1's account lists it as left out) | The brief has `packed` and `aligned` obeyed, and `tests/cc/corpus/struct_layout.c` lines 26 and 27 use both on a member: lay the member out as GCC does, or the corpus drops the two lines by the integrator's word |
| 2 | cc1 | `int g[][2] = { 1, 2, 3, 4, 5 };` | **No message, and wrong code:** `.size g,0` and no data; `sizeof(g)` is 0. The count of an array of unknown size comes only from its braced elements: `{ {1, 2}, 3, 4, 5 }` gives 8 bytes, `struct p { int x, y; } e[] = { 1, 2, 3 };` gives 0, `int c[][2][2] = { 1, ..., 8 };` gives 0; the same in a function. With the size written (`int g[3][2]`) or every element braced it is right | 24 bytes, three rows `{1,2} {3,4} {5,0}` (C99 6.7.8 paragraphs 20 and 22). Silent, so the worst of the list |
| 3 | cc1 (against rt's decision of 11/22: `FLT_EVAL_METHOD` 2, a value rounded at an assignment, a cast, an argument and a return) | `double f(double x, double y, double z) { return (double)(x * y) / z; }` and `double t(double x, double y) { return x * y; }` | The cast writes nothing (`fmulp` and straight on to `fdivr`): the product stays in 80 bits. The return leaves the 80-bit product in `%st(0)`. `float` likewise. An assignment does round (`fstpl`, `fldl`) | Round through memory at a cast to the value's own type and at a return, as at an assignment. `float_wide` lines "cast", "return", "sums", "compare" |
| 4 | cc1 (against the same decision) | `int f(void) { return 0.1f == 0.1; }` | Folded to 0: each constant is rounded to its own type. `double r = 0.1; r == 0.1` is 1 and `float f = 0.1f; f == 0.1f` is 1 | The corpus (GCC with `-fexcess-precision=standard`) has 1, 0, 0: a constant is evaluated in 80 bits. `float_wide` "constants", `int_const` line 15. cc1's account says the opposite on purpose ("rounds once to the precision of the constant's type"), so this is a decision to settle between cc1 and rt, not a slip |
| 5 | cpp, for `.S` files (there is no way to tell `cpp_run()` that its text is assembly) | `# a comment line` as a line of `x.S` | `x.S:1: error: unknown directive #a`. The brief gives `as` `#` as a comment, and GCC's preprocessor passes such a line through in an assembly file | A field in `struct cpp_opts` for assembly (the integrator's to add), under which an unknown directive is passed through. Until then the page says to write `/* */` comments in a `.S` file. `crt0.S`, `setjmp.S` and the shim's two `.S` files have none and assemble |
| 6 | cpp, for `.S` files | `movl $1, %eax   # don't` | `error: missing terminating ' character` | The same field: an unclosed quote in assembly text is not an error. (`.ascii "it's"` and `$'a'` are fine) |
| 7 | make, on FAT | a folder on `/hda1` with `x.S` (which has a `#define`) and a makefile `prog: m.o x.o` | `as   -o x.o x.s`, then `x.s:4: error: ... is not an instruction`: FAT's names ignore case, `x.s` "is there", and the built-in `.s.o` rule comes before `.S.o` | On a volume whose names ignore case, one of the two rules cannot be told from the other; `.S.o` (through `cc`, which preprocesses) is the one that builds both kinds if the text has no `#` comments. make's or the integrator's choice; the pages of `cc` (written) and `make` should say it |
| 8 | the sysroot (rt) and `cc` | `cc main.c -lm` | `cc: -lm: there is no libm.a in the -L folders or in /initrd/lib` (status 2). `-lm` is in most makefiles written elsewhere; `math.h`'s functions are in `libsurf.a` | An empty `libm.a` (and `libc.a`) in `/initrd/lib`, or `cc` taking `-lm` and `-lc` as nothing. Left for the integrator: the brief's list of what `cc` links has neither |
| 9 | as and cc1, a remark | any `.c` | An object's file symbol is the path `as` was given (`/long/path/hello.s` by the harness's route, `hello.c` from `cc` in one go), since cc1 writes no `.file` and the markers do not reach `as`. So the object of one source differs with the folder it was built in | Nothing breaks. If objects are ever compared across folders (the bootstrap compares programs), cc1 writing `.file "hello.c"` from the first marker, and `as` keeping it, would make them equal |
| 10 | cc1 and ld, a remark (cc1's account has it) | any program | cc1 puts every function of a file into `.text`, so `--gc-sections` drops nothing of cc1's objects but whole files | Size only: `cc` compiled by `cc` is 341,128 bytes. One section a function in `gen.c`, when someone wants smaller programs |
| 11 | cpp's host tool, a remark | `$(BUILD)/host/tc/cpp` | Its main includes `saveutil.h` on the host too, so it is built without `-m32` and through `tests/host/cli/cli_host.h`, where `as`, `ld`, `cc1` and `cc` are `-m32` builds under `TC_HOST` | Nothing breaks (the bytes written do not depend on the host). One way for all five would be tidier |

**The join itself** produced no finding: six tracks' Makefile blocks and smoke blocks, as rebuilt in `93cdcccf`,
build at -O2 in Docker without a duplicated rule, a shared variable name or an object built twice.

### What fit

Worth as much as the list above, since it is the first time these met:

- **cpp into cc1:** 147 of SurfOS's own sources (`user/cc/` with this driver, `user/make/`, `user/bin/`, `user/bc/`,
  `user/awk/`, `user/gzip/`, `user/tar/`, `user/diff/`) go through the real `cpp`, `cc1` and `as` in one process:
  144 compile without a message, and the 3 that do not are the three with inline assembly that cc1's account
  names (`crash.c:9`, `fputest.c:42`, `ptytest.c:1067`). cc1's own count was made with `gcc -E`; it holds with
  SurfOS's `cpp`. Errors inside an included header and in a `.S` file after an `#include` carry the right file
  and line through the markers.
- **cc1 into as, against a second assembler.** For 180 files (the corpus and the sources above), what cc1 writes
  was assembled by SurfOS's `as` and by clang's assembler for i386 ELF, and `objdump -d`, the relocations and
  the bytes of `.text`, `.rodata` and `.data` compared: **the same for all 180**, jump lengths included; neither
  assembler refuses a line. The only differences are the order of the sections in the file and an empty `.data`
  that `as` always writes. The four hand-written `.S` files through `cpp` and `as` likewise match clang's. C names
  that are registers, mnemonics and directives (`eax`, `st`, `mov`, `ret`, `text`, `globl`, `b`, `f`) are fine.
- **as into ld, with GCC's libsurf:** 31 programs run right on SurfOS.
- **ld and a foreign object:** clang's `other.o` (function sections, `.rodata.cst4`, `.rodata.str1.1`,
  `R_386_PLT32`, `.note.GNU-stack`, `.comment`, a section of a type ld does not know, `.llvm_addrsig`) links with
  cc1's and GCC's code and the program is right.
- **The same bytes on both hosts.** `hello`, `hello -s` and `hello.o` from `cc hello.c` are the same bytes
  (SHA-256) from the Mac's `cc` (clang's build, 64 bits) and from `cc` running on SurfOS in QEMU (cc1's build, 32
  bits): `5d774354...`, `53ca396a...`, `88c2ceab...`.
- **`cc` compiled by `cc`.** The Mac's `cc` compiled and linked `cc` itself for SurfOS against the initrd's
  sysroot; that program, put into a copy of the initrd as `/initrd/bin/cc`, builds `hello` on FAT in 0.06 s
  under QEMU, and the smoke block passes with it. This is not the bootstrap (nothing was compared, and it is
  rt's): it is how the smoke block could be run without Docker.
- **make, rt's sample and cc:** `cp -r /initrd/share/cc /hda1/cc; make` there builds and runs `hello`, a second
  `make` says `'hello' is up to date`, `make clean` works.
- **The harness and the mains:** `tests/cc/run.py` drives the four stages' own programs with the arguments their
  mains take.

## Tests

- **`tests/host/test_driver.c`: 1032 checks**, on the Mac under `-fsanitize=address,undefined` and as `make
  unittest-tc-driver` builds it. The sysroot is made by `cc` in the test (a `crt0.o` from assembly, a `libsurf.a`
  put together without an index, an empty `libcc.a`), so it needs no GCC. Each mode's output and where it goes;
  the endings; `-I -D -U -L -l -s -w -Wall -g -O`; the same program from one run, from objects written first, and
  from a second run; errors with file and line and the three statuses; a failed build writes nothing and leaves
  the program that was there; every file's errors said and nothing linked; the plan's refusals; a save that
  fails; a missing sysroot; **every allocation of a three-file build refused in turn** (420 of them: status 2
  each time, nothing written, nothing left allocated); nothing left allocated after any run. It
  prints three digests so that a Mac's run and Docker's can be held side by side.
- **`tests/host/driver/tool.py`: 24 checks** on the Mac (25 where the host runs i386 programs: the program built
  is run and must end with 42): files really replaced, a program's mode, the user's own `prog.tmp` left alone,
  nothing left beside an output, `-E`, `__DATE__`, the two variables, the statuses.
- **`tests/host/driver/corpus.py`** with `known.txt`, in `make unittest` where i386 programs run: not yet run
  there.
- **The smoke block**, 11 steps: `cc /initrd/share/cc/hello.c -o hello` on `/hda1`, `./hello` with arguments, an
  error with its line and status 1 with the old program still running and no `.tmp` left, `make` in a folder of
  two sources (the built-in rule's `cc -c` twice, then the link), the program, a second `make` that says `'prog'
  is up to date`, the cleanup. Passed in QEMU at -O2 with the substitution named above. One thing it taught: the
  terminal's line holds 255 characters, and a longer smoke command is cut without a word, so the setup is two
  commands.
- `tests/test_man.py` passes with `cc.txt` (its SEE ALSO names all have pages now; `cpp.txt` and `ld.txt` may
  name `cc` too: the integrator's).
- No test reaches the rewritten message for `as` refusing cc1's output.

## What is owed, and needs Docker

1. `./devenv/build.sh O=2` and `./devenv/build.sh unittest` on this tree: GCC's `cc` for SurfOS and the `-m32`
   host tool have never been built; GCC with `-pedantic -Wextra` may warn where clang did not.
2. The corpus in `linux` mode (`make test-tc-driver-corpus`, and `corpus.py` inside `unittest`), and `mixed`
   with GCC's own object. `known.txt` was made from SurfOS's results and may need a line more or less there.
3. The smoke block with GCC's `cc`, at -O0 and -O2, and `make test-all` through the lock.
4. Then the commits. Nothing of this track is committed.

## Left out

- Standard input (`cc -`), `-x`, `-M`, `-std=`, `-W` options other than `-Wall`, `-l` forms other than
  `lib<name>.a`: not in the brief's list; each is refused with a message.
- `TC=surf` and the bootstrap: not this track's.
- **On the laptop** none of this has run: QEMU only.

## Where the code comes from

Written for this track from the brief, `user/cc/tc.h` and the four stages' own mains (how each library is
called), POSIX for what a `cc` command line means (`c99`), and what GCC's driver does when looked at from outside
(which stop wins among `-c -S -E`, where `-c` writes). No other driver's source was opened or remembered for it.
The test's digest is FNV-1a. No third-party code, no new licence.
