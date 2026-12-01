# The C toolchain, track driver: cc

Account of the track `tc/driver` of the brief `2026-11-22-c-toolchain.md` (its "Stage 2" `cc` paragraph and smoke
block, moved here from track rt): what was built, the decisions a reviewer would ask about, **the integration
findings** (this track is the first to run the real stages together), the tests and their counts, what is owed, and
where the code comes from. `TC=surf` and the bootstrap are not this track's and were not started.

## Where this stands (11/30/26)

Two rounds on 11/30. **The first** ran what was owed since 11/25 (when Docker was off and nothing was committed), on
`tc/integration` ba5db0f1, which held five tracks and not make: `unittest` in Docker, the corpus three ways, `cc` on
SurfOS in QEMU, the smoke test. **The second**, after the integrator's word: `tc/integration` 9260283d merged (make,
the sixth track), and the independent review of this track answered ("The review of 11/30/26" below). "Gates" says
which commit each run was made on.

| | State |
|---|---|
| `make unittest` (Docker) | Passes, with `test_driver`, `tool.py` and the corpus through `cc` in it |
| The corpus, 35 tests, on the Linux shim | All 35 pass, three ways, and the three ways make the same programs byte for byte; so does each test built in two steps |
| `tests/host/driver/known.txt` | Names no test. The four of 11/25 (all cc1's) pass |
| `cc` as GCC builds it for SurfOS | Built at -O0 and -O2; on SurfOS in QEMU it does everything "cc on SurfOS" below lists |
| The smoke block `echo tc-driver` | Passes whole, its `make -C CCM` steps and the review's step included |
| The review of 11/30/26 | One must, two shoulds, the nits and the tests' blind spots: each mended with a test that fails when the mend is taken out |
| The findings of 11/25 | Re-measured: 1 to 9 are closed, 10 and 11 are remarks that stand. No new fault in a stage was found |

## What was built

| File | What |
|---|---|
| `user/cc/driver/cc.h` | `cc_run()` and the two structures it is handed: `struct cc_sys` (read a file, replace a file, standard output, a stage's message, a line of cc's own; whether two names are one file by the system's account; a hook for tests) and `struct cc_env` (the two folders, the date, the working folder) |
| `user/cc/driver/driver.c` | all of `cc` but its system calls: the command line, the plan (what will be written, held against what is read), each file through its stages, the link (674 lines) |
| `user/cc/driver/main.c` | the program: the only file that opens anything. `saveutil.h` on SurfOS, the host's calls under `TC_HOST`; an output that is no regular file written where it is |
| `rootfs/man/cc.txt` | the page |
| `tests/host/test_driver.c` | `cc_run()` from memory with the real four stages |
| `tests/host/driver/tool.py` | the program for what its main adds (real files) |
| `tests/host/driver/corpus.py`, `known.txt` | the corpus of `tests/cc` built by one `cc` command a test, in `linux` mode; the tests known to fail and why (none) |
| `tests/host/driver/tools/` | `cc` under the names `cpp cc1 as ld`, for `tests/cc/run.py --tools` |
| `Makefile` | two insertions: `USER_PROGS += cc` and its block after the `wkit` line; the host block (`$(BUILD)/host/tc/cc`, `test_driver`, `unittest-tc-driver`, `test-tc-driver-corpus`) before `unittest: $(BUILD)/host/test_blibc` |
| `tools/qemu-run.py` | one block, marker `echo tc-driver`, before the filters' block |

`cc [-c] [-S] [-E] [-o out] [-I dir] [-D name[=value]] [-U name] [-L dir] [-l name] [-s] [-w] [-Wall] [-O...] [-g]
file...`, as the brief's paragraph has it. A file by its ending (`.c .i .s .S .o .a`); `.S` goes through `cpp` as
assembly (`cpp_opts.assembler`); `-E` to standard output or `-o`, `-S` to `file.s`, `-c` to `file.o`, otherwise a
link into `a.out` or `-o`: `crt0.o`, the files in their order, the `-l` libraries, `libsurf.a`, `libcc.a`, with
`--gc-sections`. The folders are `/initrd/lib` and `/initrd/include`, or `SURFCC_LIB` and `SURFCC_INCLUDE`. Every
stage runs in this process on a `struct tc_buf`; the only file a link writes is the program. Status 0, 1, 2.

## Decisions a reviewer would ask about

- **The logic never touches the machine.** `driver.c` reads and writes only through `struct cc_sys`. `test_driver`
  gives it a table of files, and so sees a run's whole effect: which files were written, how often, as a program or
  not, and that a failed build wrote none.
- **One file at a time, and each stage's input freed when the next has its output.** Two buffers swap through the
  stages. A build's memory follows its largest file and, at the link, the objects and libraries together. A build
  of three files makes about 400 allocations of the driver's and the stages' together.
- **A file with errors does not stop the others** (their errors are wanted too), but nothing is linked then.
  Trouble (status 2) stops the run where it is.
- **The plan comes before any work.** What the run will write is held against what it reads: `cc -o hello.c
  hello.c`, `cc -S x.S` (whose `x.s` is `x.S` on FAT), and `cc -c a/x.c b/x.c` (one `x.o` twice) are refused with
  status 2 before a file is opened.
- **Files are compared, not spellings** (the review, 1). Each name is made whole first: from the working folder,
  which the caller hands over in `cc_env` (the library makes no system call), with `.`, `..` and doubled slashes
  taken out; whole names are compared as FAT compares names. The caller is asked besides (`cc_sys`'s `same_file`):
  on the host that is the same device and file number when both are there, which catches a link; SurfOS has no
  links and passes none. So `cc -S ./boot.S`, `cc -c keep.c -o ../src/keep.c` and `cc -c keep.c -o link-to-keep`
  are refused as the plain names are. **FAT's rule holds on every host**: `-o KEEP.C` beside `keep.c` is refused
  on the Mac and in Docker too, so that a makefile does not learn the difference on the stick. **Every file on
  the command line counts**, also one the mode leaves as it is (`cc -c x.c y.o -o y.o`). What a `-l` names is
  found only at the link: there the program is held against those libraries and the sysroot's three, before `ld`
  runs. cc cannot know of a file it was not given: on FAT `cc -S x.c` writes `x.s` over an `x.S` in that folder
  (the page says so).
- **`-c` and `-S` write into the folder `cc` runs in**, under the source's own name with another ending, as every
  `cc` does; `-o` names another place.
- **Endings.** `.C .I .O .A` are taken as the small letters (a file from elsewhere on FAT may be listed in
  capitals); `.s` and `.S` are told apart as written, since they mean different things. Any other ending is
  refused (status 2) rather than handed to the linker as GCC does: `cc notes.txt` then says what `cc` takes, where
  the linker would say that the file is no object. `-` (standard input) is not taken.
- **A `.S` file is assembly to the preprocessor** (11/30/26). The integrator gave `struct cpp_opts` the field
  `assembler` on 11/25 for exactly this (findings 5 and 6 below); `cc` sets it for a `.S` file and no longer passes
  `-D__ASSEMBLER__` itself, since `cpp` defines the name there. `# a comment` and `# don't` in a `.S` file go
  through to `as`.
- **Options are the brief's list and nothing more.** `-O...` and `-g...` are taken and nothing is said of them
  (until 11/30 `cc` said once a run that `-g` writes no debug information: the first build of all of SurfOS's
  programs through `cc` printed that line 298 times, and the integrator had it removed); every other option is
  refused with the usage line. So `-Wextra`, `-std=c99`,
  `-pedantic` and `-static` stop a makefile written for GCC with a clear message, rather than being passed over.
  `-lm` is found since track rt put an empty `libm.a` into the sysroot; `-lc` is not (there is no `libc.a`).
  A `-D` or `-U` that names no name is a wrong command line (once, status 2), by cpp's own rule for what a name
  is; a `-L` folder that is not there, or is a file, is passed over. `-o -` is refused in every mode.
- **Of `-c -S -E` together, the earliest stop wins.** With `-c`, `-S` or `-E`, `-o` may name what one file is made
  into; with more than one it is refused. A file the mode has nothing to do for (`cc -c x.o`, `cc -E x.i`) is left
  alone with a line saying so, and the status stays 0.
- **Messages.** A stage's message goes out as it is (`file:line: error: text`), through a `struct tc_diag` of the
  driver's own for each stage run, so the limit of 20 errors is each file's and each stage's. A line of `cc`'s own
  is `cc: what: why`. A file that cannot be read is said by `cc` and is status 2: `cc` reads the file on the
  command line itself and serves that copy to `cpp`, so it is read once. A line of `cc`'s own is at most 768
  bytes: a longer one is cut in its middle, where the name is, so that the reason at its end stays, and never
  inside a UTF-8 character.
- **The one message that is rewritten.** When `as` refuses what `cc1` wrote, the line it names is a line of text
  nobody can see, and the fault is the toolchain's. It is said against the source's name, as a fault of `cc`'s, and
  the status is 2, not 1. Only errors are said so; a warning is "the assembler warns about line N of what the
  compiler wrote", and `tc_say`'s closing note ("too many errors; stopping here") goes through as it is (the
  review, 3). The corpus and 135 of SurfOS's own sources never reach this; the reviewer found two sources that do
  (an object of 2 GB: cc1's to refuse, and gone to that track), so `test_driver` reaches it through a hook of its
  own (`cc_sys`'s `compiled`, NULL in the program), which puts a test's text where the compiler's was.
- **An in-memory object's name is its source's** (`hello.c`), for the linker's messages (`hello.c: error: in
  function 'main': undefined reference to 'f'`). It names nothing inside the object: `as` writes a file symbol only
  from a `.file` line of the text, and `cc1` writes none.
- **An output that is there and is no regular file is written where it is** (the review, 4): `-o /dev/null`, a
  pipe. Nothing is renamed over a device; as root on the host, where the build's cross compiler runs, the rename
  would have worked. On SurfOS a device is a file of the file system `devfs` (`struct stat` has no type for one),
  as `fetch` tells them. A folder is refused by the open. **Left as they are, on purpose:** an output that is a
  symbolic link or a read-only file on the host is replaced by the rename (a new file under that name), as
  `as`'s and `ld`'s host tools do; and a `cc` ended while it writes leaves its `out.tmp`, which no later run
  removes, since a `.tmp` it did not make may be the user's (the page says to delete it).
- **`main.c` under `TC_HOST`** writes a file as `as`'s and `ld`'s mains do there (a new file beside it, renamed),
  and gives a program the mode that lets the host run it. The host tool is strict C99 with `_POSIX_C_SOURCE`, at
  `$(HOSTFLAGS)` (so `-m32` in Docker), all four stages in it. GCC 12 with `-pedantic -Wextra` says nothing about it.
- **The Makefile block names no other track's variable.** `TCCC_STAGES` lists each stage's library files (cpp's
  and ld's by name, cc1's and as's by wildcard without `main.c`, as their own blocks do), and they are compiled
  into objects of `cc`'s own under `$(BUILD)/user/cc/driver/`. That compiles the stages a second time for SurfOS;
  one shared rule would do after the integration. `libcc.a` is named by its path, since rt's rule for it comes
  later in the file, and is linked because the compiler divides 64-bit numbers.
- **`known.txt`.** `corpus.py` in `make unittest` takes a list of the tests known to fail for a fault that is
  another track's and open, each with its reason; one of them failing does not fail the run, one of them passing
  is said (`NOW PASSES`), and any other failure fails it. The list is empty now and the mechanism stays for the
  next such fault. `make test-tc-driver-corpus` runs the corpus three ways with no list, as a report, outside
  `unittest`.

## The corpus through the real toolchain

In Docker, on the Linux shim (`linux` mode: libsurf with the shim's system calls, the programs run as i386 Linux
programs), with the tools GCC built at `-m32` from the tree's sources. `make test-tc-driver-corpus`, three ways:

1. the four stages as four programs (`cpp`, `cc1`, `as`, `ld` from each track's own `main`), as the harness calls
   them: `tests/cc: 35 tests, 35 passed, 0 failed`;
2. `cc` behind the four names (`tests/host/driver/tools`), a stage at a time: `35 tests, 35 passed, 0 failed`;
3. one `cc` command a test (`cc -I ... NAME.c... -o program`: the four stages in one process, in memory), which is
   also what `make unittest` runs: `35 tests through one cc each, 35 passed, 0 failed`.

`mixed` is among them with GCC's own object (`other.gcc.c` by GCC 12, `main.c` by `cc`, linked by `cc`).

**The three ways make the same bytes.** All 35 programs are the same file on the three routes. Of the 146 files
that routes 1 and 2 both leave (every `.i`, `.s`, `.o` and program), 145 are the same; the one that differs is
`preprocessor/main.i`, in its `__TIME__` (the two runs were six seconds apart). Routes 1 and 2 build in different
folders, so an object does not depend on where it was built (finding 9).

On 11/25 four tests failed, all in cc1: float_wide, initialisers, int_const, struct_layout. With cc1 as merged they
pass, and `known.txt` is empty.

## cc on SurfOS (QEMU)

The tree built in Docker (`./devenv/build.sh O=2`, and `O=0`), run under QEMU 11.1 on the Mac with 256 MB, the test
disk as `/hda1` (FAT16) and a copy of the initrd with the test sources added as `/initrd/cctest`. `cc` is the
program GCC built: 1,219,464 bytes at -O2 with its debug sections (the second largest program in the initrd),
760,996 at -O0; the initrd is 32,389,120 and 19,701,760 bytes (first round, 0ef9cbb8, before make and the review;
after them `cc` is 1,230,016 bytes at -O2 and the initrd 32,860,160). All of this was typed at surfsh, at both
levels, with the same results:

| What | Result |
|---|---|
| `cc /initrd/share/cc/hello.c -o /hda1/hello`, `/hda1/hello one "two words"` | status 0; the program prints its arguments; 22,176 bytes (20,904 with `-s`) |
| a source with an error, over an existing `hello` | `/initrd/cctest/err.c:3: error: 'nothing' is not declared`, status 1; `hello` still runs; no `*.tmp` beside it |
| `cc -c a.c b.c`, then `cc a.o b.o -o two` | two objects in the folder `cc` runs in; the program runs. `cc a.c b.c -o twob` makes the same bytes (`cmp`) |
| `cc -S` | `two2.s`, cc1's text |
| `cc -E -DEXTRA=2 -I dir file.c`, to a pipe and to `-o usei.i`; `cc usei.i -o prog` | the header's and the option's macros replaced; the `.i` compiles and the program returns 42 |
| `-I` or `-D` left out | `usei.c:2: error: val.h: no such file`, and `usei.c:4: error: #error EXTRA is not defined`; status 1, nothing written |
| a `.S` file with `#include`, `#define`, `# a comment ... don't`; a `.s` file; both with a `.c` in one command, and as objects | assembled, linked, the program returns 42; the two ways make the same bytes |
| `ar rc libmine.a two2.o`, `cc main.c -L. -lmine`; `cc main.c libmine.a` | both link and run, the same bytes |
| `-lnothere`; a function nowhere | `cc: -lnothere: there is no libnothere.a in the -L folders or in /initrd/lib`, status 2; `two1.c: error: in function 'main': undefined reference to 'twice'`, status 1; nothing written |
| printf with `%f %e %g %.17g`, `sqrt`, 64-bit `/` and `%` by a value not known when compiling (libcc), `-lm` | six lines, each the same as GCC 12's program prints for the same source (`gcc -m32 -std=c99 -fexcess-precision=standard`, in Docker) |
| no `-o` | `a.out` |
| `cc`; `cc -std=c99 x.c`; `cc nothere.c`; `cc notes.txt`; `-o /initrd/x` | the usage line; `unknown option -std=c99`; `No such file or directory`; what endings `cc` takes; `Read-only file system`: status 2 each |
| `-g -O2 -Wall -w` | taken (`cc` then still said `cc: -g: no debug information is written`; it says nothing now) |
| the disk full (`df`: 0 KB), then `cc fp.c -o hello` over an existing `hello`, `cc -c fp.c`, `cc -c two2.c -o G1` over an empty file | `cc: hello.tmp: No space left on device`, status 2 each; `hello` still runs and is the same size, `G1` is as it was, no `*.tmp` and no `fp.o` left; after `rm` of the large file the same command works |
| memory short (-O0): `memhog hold` has all a program may have | `surfsh: cc: Out of memory`, status 126 (the program is not loaded); when memhog gives it back, `cc` works again |
| a boot with 36 MB (77 pages above the kernel's reserve), -O0 | `cc: out of memory`, status 2, for `hello.c`, `fp.c`, `decl.c` and two files at once; nothing written, no `*.tmp`. With 40 MB all four work. (At -O2, 48 MB: `/initrd/bin/cc: out of memory for the stack`, status 127, from the loader; 52 MB: all four work) |

After the merge and the review (the working tree that became 5de90b0d, -O2):

| What | Result |
|---|---|
| `cp -r /initrd/share/cc /hda1/cc; cd /hda1/cc; make` | `cc  -c hello.c`, `cc -o hello hello.o`; `./hello a` runs; a second `make`: `'hello' is up to date`; `make clean`. 3.21 s by `time`, nearly all of it make's wait for FAT's clock |
| a folder with `m.c`, `x.S` (an `#include`, a `#define`, a `#` comment), `p.s` and a makefile `prog: m.o x.o p.o` | make's built-in rules: `cc -c -o m.o m.c`, `cc -c -o x.o x.S`, `as -o p.o p.s`, then the link; the program returns 42; a second `make` has nothing to do (finding 7) |
| `cc -c hello.c -o /dev/null` | status 0 |
| `cc -S x.S`; `cc -c m.c -o ../F7/M.C` from the folder `F7`; `cc -S ./bad.c -o /hda1/BAD.C` | `it would be written over x.S` (`m.c`, `./bad.c`), `which is read`: status 2, the file as it was |

**How long.** By surfsh's `time` (the clock ticks 100 times a second), at -O2: `cc hello.c -o hello` 0.04 to 0.08 s
into a new file and 0.15 s over an existing one (replacing a file costs about 0.1 s more than writing a new one);
the floating point program 0.19 to 0.22 s; `cc -c` of `user/cc/driver/driver.c` (19 KB and two headers) 0.20 to 0.23
s; of `user/cc/cc1/decl.c`, the toolchain's largest source (70 KB), 0.30 to 0.34 s; `expr.c gen.c stmt.c` in one
command (117 KB) 0.35 s. At -O0 the same within a few hundredths (0.06 s and 0.19 s for hello, 0.19, 0.18 and 0.32 s
for the next three). This is QEMU's emulation on the Mac, not the laptop.

**How much memory.** `memstat`'s "fewest left" (the fewest free pages since boot) fell to 53,473 during `cc hello.c`
and to 53,426 during `decl.c`, from 53,859 free at an idle prompt: about 1.5 MB for the first program and 1.7 MB for
the toolchain's largest file, the shell's own share included. At a link `libsurf.a` (437 KB) is read whole.

## Gates

| Gate | Commit | Result |
|---|---|---|
| `./devenv/build.sh unittest` | 9ac28071 | **failed**, in `tests/test_man.py` only: `cc.txt` named `make` under SEE ALSO, and `make` has no page in this base |
| `./devenv/build.sh unittest` | 468f8b07 | passed. `test_driver: 1006 checks, 0 failures`; `cc tool: 25 checks, 0 failures`; `corpus.py: 35 tests through one cc each, 35 passed, 0 failed, 0 known to fail`, with `NOW PASSES` for each of the four names then in `known.txt` |
| `./devenv/build.sh test-tc-driver-corpus` | 0ef9cbb8 | the three reports above, 35 of 35 each |
| `./devenv/build.sh O=2` | 0ef9cbb8 | builds, no warning |
| `suite-lock.sh tc-driver ./devenv/build.sh test-all` | 0ef9cbb8 | **failed at -O0, as it must without make**: `SMOKE TEST FAILED: 20 of 558 checks` (so -O2 was not reached). The first failure is the driver's block at `make -C CCM` (its five steps before that pass); `06-gates/tools/block.py` on the same build shows the missed expect is make's `-c -o main.o main.c`, with the five steps before it passed. The other 19 come after it (the filters' and find's blocks, telnetd and telnet's checks, `dmesg`) and pass in the next row's run, where the block ends cleanly |
| the smoke test without those two steps (`build/driver-qemu/nomake.py`, in Docker, through the lock) | 0ef9cbb8 (at -O2 the volume also held the draft of this account, a docs file) | `SMOKE TEST PASSED: 563 checks` at -O0, and again at -O2. Not a gate: the harness was changed for the run (nothing in the tree was), to see everything but make |
| `./devenv/build.sh unittest` | 376119d5 (the first round's last commit) | stopped by hand at the review's arrival, before it had reached the toolchain's blocks: the tree was about to change. No result |
| `git merge --no-ff tc/integration` (9260283d) | 6bf9ebdf | the two conflicts (both blocks at one place in the Makefile and in the smoke table) were resolved by git's recorded resolution of the trial merge; checked line by line: no line of either side is lost, make's block first and whole |
| `./devenv/build.sh unittest-tc-driver` (the driver's block alone) | the review's working tree, the host's code as it is in 5de90b0d | `35 tests through one cc each and again in two steps, 35 passed, 0 failed, cc's statuses right`; `test_driver: 1143 checks, 0 failures`; `cc tool: 41 checks, 0 failures` |
| the driver's smoke block alone (`06-gates/tools/block.py`, -O2, on the Mac) | the working tree that became 5de90b0d | `SMOKE TEST PASSED: 7 checks`: the block whole, with make |
| `./devenv/build.sh unittest` and `suite-lock.sh tc-driver ./devenv/build.sh test-all` | the commit that holds this account | run after this text was written; their closing lines are in the track's report to the integrator, since a line added here afterwards would make a tree no gate ran on |

## The integration findings

The list of 11/25, each re-measured on 11/30 with the stages as merged. Nothing here was fixed in a stage's file by
this track.

| # | Stage | Smallest input | On 11/25 | Now |
|---|---|---|---|---|
| 1 | cc1 | `struct s { char c; int i __attribute__((packed)); char d; };` and `struct a { char c; int i __attribute__((aligned(8))); };` | `error: an attribute on one member is not supported` | **Closed.** Sizes 6 and 16, `i` at 1 and 8, `d` at 5, as GCC lays them out; `struct_layout` passes |
| 2 | cc1 | `int g[][2] = { 1, 2, 3, 4, 5 };` | size 0, no data, no message | **Closed.** `.size g,24`; `struct p e[] = { 1, 2, 3 }` 16; `int c[][2][2]` of eight 32; `initialisers` passes |
| 3 | cc1 | `double f(double x, double y, double z) { return (double)(x * y) / z; }`, `double t(double x, double y) { return x * y; }` | the cast and the return did not round | **Closed.** `fstpl`, `fldl` after the product at the cast and before each return; `float_wide` passes |
| 4 | cc1 | `int f(void) { return 0.1f == 0.1; }` | folded to 0 | **Closed.** `movl $1,%eax`; `int_const` passes |
| 5 | cpp, for `.S` | `# a comment line` | `error: unknown directive #a` | **Closed** by `cpp_opts.assembler`, which `cc` now sets (96fe2ba4): it had not, and until that commit `cc x.S` still failed so |
| 6 | cpp, for `.S` | `movl $1, %eax   # don't` | `error: missing terminating ' character` | **Closed**, the same way |
| 7 | make, on FAT | a folder with `x.S` and a makefile `prog: m.o x.o` | make's `.s.o` rule took `x.S` for `x.s` | **Closed** by make's rule that a suffix goes by the name the folder holds. On `/hda1` in QEMU, after the merge: `cc -c -o x.o x.S` for the file with the `#define`, `as -o p.o p.s` beside it, and the program runs |
| 8 | the sysroot and `cc` | `cc main.c -lm` | `cc: -lm: there is no libm.a` | **Closed** by rt's empty `libm.a`: `cc fp.c -lm` links on SurfOS. `-lc` is still refused (no `libc.a`); nothing was met that says it |
| 9 | as and cc1, a remark | any `.c` | an object's file symbol was the path `as` was given | **Closed** by the decision that `as` writes one only from `.file`: the 35 tests' objects are the same bytes built in two folders |
| 10 | cc1 and ld, a remark | any program | every function of a file in one `.text`, so `--gc-sections` drops whole files only | **Stands**, size only: three functions, one `.text` |
| 11 | cpp's host tool, a remark | `$(BUILD)/host/tc/cpp` | its main includes `saveutil.h` on the host too, built another way than the other four | **Stands**; nothing breaks |

**New on 11/30:** no fault in a stage. Three things of the integration's:

- `rootfs/man/cc.txt` could not name `make` under SEE ALSO until make's page was in the tree (`tests/test_man.py`
  refuses a name without a page, and `unittest` failed there on 9ac28071). With the merge the name is back, and
  the toolchain's pages name one another (a2a3b4b2).
- A smoke block that fails half way leaves its shell and its files, and the blocks after it fail for that. With
  make missing, `test-all` on the first base showed 20 failures for one cause.
- SurfOS's `struct stat` calls a device a regular file (`type` is file or folder only; `fs` is `"devfs"`). `cc`
  now asks as `fetch` does; a program that only looks at the type would rename a new file "over" `/dev/null` and
  be told the file system is read-only, as `cc` was until the smoke step showed it.

### What fit

- **The whole of SurfOS's programs** (the integrator's news of 11/30, track rt's `make TC=surf`, not a run of this
  track's): 291 of 291 sources compiled by `cc`, the smoke test passes on that initrd at both levels, and `cc`
  compiled itself to the same bytes on the Linux shim. No fault of the driver's was found there; one decision came
  of it (`-g` is silent).

- **cpp into cc1 into as:** 139 of SurfOS's own sources (`user/cc/` with this driver, `user/bin/`, `user/bc/`,
  `user/awk/`, `user/gzip/`, `user/tar/`, `user/diff/`) through `cc -c` on the Mac: 135 compile without a message;
  three have inline assembly, which cc1 refuses by design (`crash.c:9`, `fputest.c:42`, `ptytest.c:1067`), and
  `sha256sum.c` wants Mbed TLS's headers, which were not on the command line. (Counted in the first round, before `user/make/` was in the tree.)
- **The same bytes on both hosts.** `test_driver`'s three digests (a program, an object, cc1's text) are the same
  from clang's 64-bit build on the Mac and GCC's `-m32` build in Docker: `84af3061`, `1dc14af7`, `3d35cc6d`.
- **as into ld, with GCC's libsurf, on SurfOS:** every program in the table above runs.
- **ld and GCC's object:** `mixed` links cc1's code with GCC 12's and runs right.
- **The join:** the six blocks of the Makefile (five tracks and this one) build at -O0 and -O2 without a
  duplicated rule or an "overriding" warning.

## The review of 11/30/26

An independent review of 9ac28071 (rechecked at 0ef9cbb8), brought by the integrator. Each point with what `cc` does
now and the test that holds it. Every test named was seen to fail with its mend taken out again (22 changes to
`driver.c` and `main.c` made one at a time on the Mac, `make unittest-tc-driver` after each; the one that only a
host with case in its names can show was run in Docker).

| # | The review | Now | Held by |
|---|---|---|---|
| 1, 2 (must) | An output was held against the inputs by their names as written, so `cc -S ./boot.S`, `cc -E ./boot.S -o boot.s`, `cc -c keep.c -o ./keep.c`, `cc keep.c util.c -o ./keep.c`, `cc -E keep.c -o ../t/keep.c` destroyed a source with status 0 | Files are compared: whole names (from `cc_env`'s working folder) by FAT's rule, and the system's own answer for a link (`cc_sys`'s `same_file`). Each of those commands: `it would be written over ..., which is read`, status 2, no file opened. At a link, the libraries too (45e155cb) | `test_driver` (twelve spellings, a link, the folder not known, files that are others, three libraries); `tool.py` (a symbolic link either way round, a hard link, a folder reached through a link, `./`, the full path, `../here/`, `KEEP.C`); a smoke step on FAT |
| 3 (should) | (a) `tc_say`'s closing note was rewritten as "the assembler refused line 0"; (b) a warning would be said as "refused"; (c) nothing tested the path | Notes go through as they are; a warning is "warns about line N", the object written, silent with `-w`; an error is "refused line N", status 2 (f119f292) | `test_driver` through the hook `compiled`: one bad line (`-c` and a link: status 2, nothing written, the run stops), 25 bad lines (20 said, then the note), `.byte 300`, and the same texts as the user's own `.s` (status 1, as's own words) |
| 4 (should) | `-o /dev/null` failed, and as root the host's save would rename a file over the device; `-o -` | What is there and no regular file is written where it is, on the host and on SurfOS; `-o -` is refused in every mode (1a24d6fe) | `tool.py`: a folder (refused, nothing beside it), a pipe (the object read from its other end, still a pipe), `/dev/null` (when not root: as root a regression would be the test breaking its machine, and the pipe is the same code), `-o -`; `test_driver`: `-o -` in four modes; the smoke step: `-o /dev/null` on SurfOS |
| nits | the usage line against the page | `[-O...] [-g]` in it (0694ace1) | `tool.py` reads the page's SYNOPSIS and holds the line to it |
| | a bad `-D` said once a file, status 1 | once, status 2, no file opened; `-U` too; `-Dsq(x)=...` is still taken | `test_driver` |
| | `-L` naming a file | passed over as a folder that is not there | `test_driver` (its machine answers ENOTDIR through a file) |
| | `msgf()` cut inside a character and lost the reason | cut in the middle with `...`, the end kept, both cuts between UTF-8 characters | `test_driver`: a name of a thousand two-byte characters placed so that both cuts would fall inside one |
| | the page | which kinds `-E`, `-S`, `-c` take and that the others are left as they are; trouble stops the run; the new file beside the old one until the rename; `cc -S x.c` over an `x.S` on FAT (5de90b0d) | `tests/test_man.py` (its shape) |
| left, and said | FAT's rule on every host; files named and not read still held against the outputs; no cleanup of `out.tmp` after a kill; symbolic links and read-only outputs replaced | as the review left them: "Decisions" and the page | |
| blind spots | the order of a link | | `test_driver`: six files with a number each in their code, found in the program in the order crt0.o, the files, `-l`, libsurf.a, libcc.a; the entry is crt0's first byte (24619f10) |
| | the status after the assembler refuses | | as 3 |
| | a leftover after a save that failed | | `tool.py`: no file may pass 64 bytes (`RLIMIT_FSIZE`), so the write into the new file fails: status 2, the old program whole, no `.tmp`, for a file that was there and one that was not |
| | the corpus only one way | | `corpus.py` builds each of the 35 again as `cc -c` (headers through `SURFCC_INCLUDE` alone), then `cc` of the objects: the same bytes as the one-command program, run and compared again; and cc's status for six builds that must fail or pass (1, 1, 1, 2, 2, 0), with or without a program left |

## Tests

- **`tests/host/test_driver.c`: 1143 checks**, the same count and digests on the Mac and in Docker. The sysroot is
  made by `cc` in the test (a `crt0.o` from assembly, a `libsurf.a` put together without an index, an empty
  `libcc.a`), so it needs no GCC. Its machine is a table of files read as a file system reads names, from a working
  folder, by a reader of its own. Each mode's output and where it goes; the endings; a `.S` file's comments and
  apostrophes, with a `-D` name replaced in it and an error's line after them; `-I -D -U -L -l -s -w -Wall -g -O`;
  the same program from one run, from objects written first, and from a second run; errors with file and line and
  the three statuses; a failed build writes nothing and leaves the program that was there; every file's errors said
  and nothing linked; the plan's refusals, by every spelling; the assembler refusing and warning about the
  compiler's text; the order of a link; a save that fails; a missing sysroot; **every allocation of a three-file
  build refused in turn** (417 of them: status 2 each time, nothing written, nothing left allocated); nothing left
  allocated after any run. (1032 checks on 11/25, 1006 after the first round: the stages make fewer allocations
  now, and each is a few checks.)
- **`tests/host/driver/tool.py`: 41 checks** in Docker and on the Mac (in Docker the program built is run and must
  end with 42; on the Mac, not being root, `-o /dev/null` is tried): files really replaced, a program's mode, the
  user's own `prog.tmp` left alone, nothing left beside an output, a save that fails half way, outputs that are no
  regular files, one file under two names, `-E`, `__DATE__`, the two variables, the statuses, the usage line.
- **`tests/host/driver/corpus.py`** in `make unittest` where i386 programs run: 35 of 35, each built twice.
- **The smoke block**, 12 steps: `cc /initrd/share/cc/hello.c -o hello` on `/hda1`, `./hello` with arguments, an
  error with its line and status 1 with the old program still running and no `.tmp` left, an output that is an
  input by another spelling and `-o /dev/null`, `make` in a folder of two sources (the built-in rule's `cc -c`
  twice, then the link), the program, a second `make` that says `'prog' is up to date`, the cleanup. The
  terminal's line holds 255 characters, and a longer smoke command is cut without a word, so the setup is two
  commands.
- `tests/test_man.py` passes with `cc.txt` and the SEE ALSO lines of the toolchain's seven pages.

## What is owed

1. The final gates on the tip, `unittest` and `test-all` through the lock: run after this text (see "Gates").
2. A second look by the reviewer at the mends, if the integrator wants one.
3. Two sources that reach the assembler's refusal today, both an object of 2 GB (`char a[0x7ffffff0] = { 1 };`
   and three `static char x[0x7ffffff0];`), are cc1's to refuse with file and line; the integrator took them to
   that track. `cc` then says the toolchain's fault, status 2, which is true.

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
