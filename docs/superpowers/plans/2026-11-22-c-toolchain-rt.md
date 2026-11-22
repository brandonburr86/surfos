# The C toolchain, track rt

The account of track rt of the brief `2026-11-22-c-toolchain.md`: stage 1, which is the compiler's run-time
library, `setjmp`, the sysroot in the initrd, and the corpus with its harness. Stage 2 (the `cc` driver, its smoke
block, `TC=surf`, the bootstrap) waits for the four stages on `tc/integration` and is not started.

## Stage 1

### What was built

| File | What |
|---|---|
| `user/cc/rt/` (`libcc.h`, six `.c` files) | `libcc.a`: `__udivdi3 __umoddi3 __divdi3 __moddi3`, and `__udivmoddi4 __divmoddi4` |
| `tests/host/test_libcc.c` | the six against the host's own 64-bit division |
| `user/include/setjmp.h`, `user/libsurf/setjmp.S` | `setjmp`, `longjmp` in libsurf |
| `user/bin/libtest.c`, `rootfs/man/libtest.txt` | `libtest setjmp` (existing files: a mode added) |
| `rootfs/share/cc/hello.c`, `rootfs/share/cc/Makefile` | the first program to build on SurfOS, and its makefile |
| `tools/mkimage.py` (existing: `headers` added) | `user/include` copied so that it stands by itself |
| `tests/cc/corpus/` | 29 tests (27 files and 2 folders), each with its `.expected` |
| `tests/cc/run.py` | the harness: `--mode linux`, `--mode surfos`, `--oracle check` and `write` |
| `tests/cc/linuxrt/` | the Linux shim (`crt0.S`, `syscalls.c`) and its own check (`selftest.c`, `regs.S`) |
| `tests/cc/gnu/` | GNU's tools under the names `cpp cc1 as ld`, standing in for the toolchain's |
| `tests/cc/test_sysroot.py` | the sysroot's headers through a preprocessor given nothing else |
| `Makefile` | a block after `USER_PROGS += wkit` (libcc.a, setjmp.o, the sysroot), one before `unittest:` (`unittest-tc-rt`, `tc-rt-expected`, `test-tc-rt-surfos`), and the two initrd rules: one prerequisite and one line each |
| `tools/qemu-run.py` | the block `echo tc-rt` before the filters' |

Existing lines changed: the two initrd rules' first lines (they gained `$(SYSROOT_FILES)`), `libtest`'s header
comment, usage line and `all` mode, two lines of its page, and `tools/mkimage.py`'s `main()` (its first `if`
became an `elif` after the new command). Everything else is insertion.

### libcc.a

**Six functions, a file each.** The brief asks for four. `__udivmoddi4` is the division itself and the other five are
it with a sign put on or a half dropped, so it costs nothing to give it libgcc's name; GCC at `-O2` calls it, and
`__divmoddi4`, when a program wants the quotient and the remainder of one division, so a GCC object built that way
links against libcc.a alone (`int64_div` at `-O2` calls both, and was linked so by hand, with no libgcc named). One
function a file is how libgcc has them, and the reason
is the link: a program that takes `__udivdi3` from one library and `__divmoddi4` from the other never meets a name
twice.

**The algorithm** is in `udivmoddi4.c`'s header: the machine's own division when both numbers fit 32 bits; the
quotient's upper half by the machine when only the divisor does, which leaves a 32-bit quotient to find; then long
division in base 2 with the divisor lined up under the dividend's top bit, so the loop runs as many times as the
dividend has bits above the divisor's and no more. No 64-bit division, no multiplication. The halves are
`unsigned long`: 32 bits on the i486, at least that anywhere.

**A division by zero is the machine's divide error**, as a 32-bit one is, and without a test for it: a zero divisor has
a zero upper half and so always reaches a 32-bit division by its lower half. On SurfOS the program is ended (status
137, seen in QEMU), on Linux by SIGFPE. **`LLONG_MIN / -1`** is `LLONG_MIN` and its remainder 0, as libgcc answers; the
machine's `idiv` would trap. Both are in `libcc.h`.

**The signs** go through unsigned arithmetic (`0 - x`), which is defined for the smallest long long too; the way back
to a negative long long is the conversion both compilers make by keeping the bits.

**The host test compiles the functions under other names** (`-D__udivdi3=cc_udivdi3` and the rest). On a 32-bit host
the compiler's own `/` is a call to `__udivdi3`; without the renaming the test would have held the code to itself.
Checked by breaking the code twice (`>=` to `>`; the remainder's sign dropped): 80,872 and 500,745 failures.

That the divisions in a linked program come from libcc.a and not from the libgcc the GNU stand-in also names was
read once in a link map (`libcc.a(udivdi3.o)`, `libcc.a(udivmoddi4.o)`); the shim's own check is linked with no
libgcc at all.

### setjmp

Six words: `%ebx %esi %edi %ebp`, the stack pointer as it is after `setjmp`'s return, the return address. Nothing of
the x87 (its stack is empty at a call and no code leaves the control word changed across one) and no signal mask
(SurfOS has no signals). `longjmp(env, 0)` returns 1.

`setjmp.h` says `returns_twice` to GCC only (`#ifdef __GNUC__`): cc refuses attributes it does not know, and needs
none here, as it keeps every variable in memory. `setjmp.S` uses only what the brief's dialect lists; the sizes are
differences of two labels, since `.` is not in the list of expressions.

C cannot ask whether the registers come back: GCC keeps nothing in a register across a `setjmp`. `regs.S` in the shim's
check loads all four, loses them, jumps back and compares (and the stack pointer). `libtest setjmp` (10 checks) is the
same from C on SurfOS: both returns, the 0 that becomes 1, a jump from 60 calls down, two notes at once, 20,000
jumps after which a called function's variables are where they were. That last check asks from one place in the
code. Its first version asked from two, and failed at -O2 alone, in the first `test-all` of the finished tree: GCC
does not keep the stack pointer the same at two calls of one function, so the two answers differed with nothing
wrong in `setjmp`.

### The sysroot

`/initrd/include` (43 headers), `/initrd/lib` (`libsurf.a`, `crt0.o`, `libcc.a`), `/initrd/share/cc/hello.c` and
`Makefile`, in both initrds.

**The headers are not a plain copy, and a plain copy would not have worked.** Twelve headers of `user/include/surfos/`
are one line, `#include "../../../include/surfos/win.h"`: the kernel's own file, three folders up. In the initrd there
is nothing three folders up, and `<surf.h>`, `<poll.h>` and `<gui.h>` include nine of them between them, so on
SurfOS none of the three would have compiled; `hello.c` would have, which is how this could have gone unseen. `tools/mkimage.py headers` copies the
folder with each such line replaced by the file's text, then reads the copy back and fails the build if anything in
it includes a file that is not in it. `tests/cc/test_sysroot.py` proves the result with a preprocessor
(`-nostdinc -I` the copy): every header goes through, and the line markers name no file outside the copy.
`user/include` itself is untouched.

**The libraries are copies without GCC's debug information** (`objcopy --strip-debug`): the toolchain neither reads
nor writes it, and it is more than half of them (libsurf.a at -O0: 1,049,998 bytes with, 482,830 without; at -O2
1,624,650 and 437,442). The build's own files keep it.

**What it adds.**

| | before | after | the sysroot's share |
|---|---|---|---|
| initrd, -O0 (`build/images/initrd.tar`) | 17,223,680 | 17,940,480 | 711,168: headers 215,040, libraries 492,544, share 3,584 |
| initrd, -O2 | 28,846,080 | 29,511,680 | 665,600: headers 215,040, libraries 446,976, share 3,584 |

The -O0 figures are two builds measured; the -O2 "before" is worked out from the programs of the last full build
before this work (the volume's `build/O2/initrd.tar` of 11/9, less its firmware). The few KB that are not the
sysroot's are `libtest`, which grew by its new mode. The headers take more room than their 182,837 bytes because a
tar entry is a 512-byte header and whole blocks. So: 0.71 MB at -O0 (4.1 %), 0.67 MB at -O2 (2.3 %).

The USB image is a file of fixed size, 268,435,456 bytes before and after; what grows is the initrd inside it, by
the same sysroot: at -O2 from 31,498,240 bytes (the last full build's) to 32,163,840, which is 665,600 more, of which
the firmware beside it in `/initrd/lib` is 2,651,136 as before. The -O0 image was not built again; its initrd takes
the -O0 sysroot by the same rule.

**Boot, init's retry and memory.** No kernel file changed, and the kernels are the same size as before (3,408,288
bytes at -O0). The initrd is a Multiboot module in memory, so a boot has 0.7 MB less of it free; `toobig` needs 1000 MB
where the smoke test gives 256, and the smoke test, with init's retry (`@boot surfsh=toobig`) and its memory
checks, passes at both levels (see "Tests").

**`/initrd/lib` on the laptop** also holds `firmware/` (the Wi-Fi card's): the driver names its files by their full
path and is not affected by neighbours.

**`hello.c`** prints a line and its arguments and returns 0; its comment says how to build it, and that `/initrd`
cannot be written, so the folder is copied to a disk first. The `Makefile` beside it is three rules (`hello`,
`hello.o`, `clean`) in what the make track's brief lists. Its name is `Makefile`: FAT ignores case.

### The corpus

29 tests, 3,062 lines. Each prints what it worked out, and nothing that depends on where it runs.

| Tests | What they hold the compiler to |
|---|---|
| `hello`, `status` | main's arguments, the exit status, `exit()` from inside a call, `atexit`, stdout written out at the end |
| `int_arith`, `int_conv`, `expressions` | wrapping, `/` and `%` signs, shifts, signed against unsigned, every operator and its precedence, the promotions, each assignment in place on each size, the type of an expression, sizeof |
| `int64_arith`, `int64_div` | 64-bit carries, products, shifts by every count, comparisons across the halves; `/` and `%` through libcc.a |
| `float_arith`, `float_conv`, `float_wide` | the four operations to the bit, NaN and infinities, the zeros, to and from int; to and from the 64-bit integers at the top bit and where one rounding must do; in-between results held in 80 bits |
| `struct_value`, `struct_layout`, `bitfields` | structures passed, returned and assigned, of every size; where members are (`packed`, `aligned`, a double at 4); bit-fields' bytes, signs and promotions |
| `calls`, `variadic`, `funcptr` | every kind of argument and result, twelve at once, mixed; `va_arg` of each kind, `va_copy`; pointers to functions, `qsort` calling back |
| `initialisers`, `switch_stmt`, `control`, `pointers`, `scope`, `types_misc`, `c99` | static and automatic initialisers with designators; dense, sparse, unsigned and 64-bit switches, Duff's device; loops, goto, short circuits; pointer arithmetic; name spaces and linkage inside a file; declarators, enums, unions, old-style definitions; what C99 added |
| `setjmp_jump`, `stdio_file`, `strings`, `memory` | libsurf under the compiler's code: setjmp, every printf conversion, sscanf, a file written, read, sought in, renamed and removed, string.h and ctype.h, malloc |
| `preprocessor/`, `linkage/` | what cpp does (macros, `#` and `##`, the conditionals, headers found beside the file, `#line`); one program from two files |

**The rules the tests keep.** A first draft broke each of them. The third was caught by the stand-in (GCC against
glibc and GCC against libsurf showed different bytes); the first two by reading the drafts again before anything
ran, and only so: with GCC on both sides of the comparison, a test that leans on GCC's order passes until cc1
arrives. A new test wants the same reading.

- Nothing depends on the order in which a call's arguments are worked out (GCC goes right to left; cc need not).
  Two calls with side effects are two statements.
- Nothing undefined: no signed overflow, no shift past the width, no out-of-range conversion from floating point,
  no overlapping `memcpy`, no two unsequenced changes.
- Nothing left over: an automatic structure's padding bits are not shown (`bitfields`' structure with an initialiser
  fills all 32 bits).
- Floating point: a result is kept in a variable of its type before it is used again, so it is rounded once to that
  type whether the compiler keeps the in-between value in a register or in memory. `float_wide` is the one test that
  asks for more, on purpose: that `x * 10 / 10` does not overflow at 1e308, which is C99's FLT_EVAL_METHOD 2 and what
  GCC does for the x87. If cc1 chooses otherwise, that test is the one to argue about, and it says so at its top.

**The oracle** is `gcc -m32 -std=gnu99 -O0 -march=i486 -mfpmath=387 -fexcess-precision=standard` against glibc, in the
build's Docker container: `run.py --oracle write` (`make tc-rt-expected`) made each `.expected` once, and
`--oracle check` in `make unittest` sees that each still is what GCC and glibc say, so a test edited without its
expectation fails there. An expectation is the program's standard output and a last line `[status N]`. Nothing of
it comes from libsurf or from the toolchain, and that libsurf's printf agrees with glibc's on every line of it is
itself a result: all 29 pass unchanged.

**Not in the corpus:** what the language leaves out (variable length arrays, `_Complex`, statement expressions);
programs that must fail to compile (a diagnostic's wording is cc1's own to test); `math.h` (libsurf's libm is exact to
itself, not to glibc's last bit); bit-fields of `long long` (a GCC extension no SurfOS program uses); wide characters.

### The harness

`tests/cc/run.py --tools DIR --mode linux|surfos`. Its header says all of it; the decisions:

- **The stages are called as the brief gives them**: `cpp -I dir -o x.i x.c`, `cc1 -o x.s x.i`, `as -o x.o x.s`,
  `ld -o x --gc-sections crt0.o x.o... libsurf.a libcc.a`. A folder test compiles each `.c` and links them.
- **linux mode** runs the program in a folder of its own and compares its bytes and status. On a host that cannot
  run an i386 Linux program it says so and ends with status 0.
- **surfos mode** puts every program and its expected output into `/initrd/cctest` of a copy of the initrd, boots
  QEMU through `tools/qemu-run.py --shell`, and has SurfOS compare: each program writes to a file on the test disk and
  `cmp` holds it to the expectation, so no program's output has to survive the serial console. What comes back is two
  marks a test (`cct-run-NAME=<status>`, `cct-cmp-NAME=<status>`), written by `echo` with `$?` in them, so that the
  command's own echo is never taken for one. It is not in `make unittest` or `test-all` (a boot); `make
  test-tc-rt-surfos` runs it, against the headers and libraries exactly as the initrd has them.
- **A failure says the stage** (`cpp`, `cc1`, `as`, `ld`, `run`, `output`, `status`) with the tool's own message or
  the first line that differs. Tried on purpose: a wrong expectation, a wrong status, a syntax error, an undefined
  function, a division by zero (signal 8 on Linux, status 137 on SurfOS), a test without an expectation, a tool
  folder that is not there.

**The GNU stand-ins** (`tests/cc/gnu/`) are four small scripts. Three things in them are not obvious:

- `ld` names libgcc after libcc.a. GCC's code calls `__fixunsdfdi` and its kin to turn floating point into an unsigned
  long long, which cc1 does inline; the divisions are found in libcc.a first.
- `cc1` is a hosted compiler (no `-ffreestanding`, which libsurf's own build has): `c99` ends `main` without a return
  and expects status 0, as C99 has it, and cpp says `__STDC_HOSTED__ 1`.
- `cc1` and the oracle say `-fexcess-precision=standard`, and `TC_GNU_O=2` runs the corpus optimised: the same 29
  expectations hold at -O0 and -O2, which is a check of the corpus's floating point rule as much as of GCC.

**The Linux shim** (`tests/cc/linuxrt/`): `crt0.S` for Linux's start of a program, and `syscalls.c`, which defines
every name `user/libsurf/syscalls.c` does (the Makefile compares the two objects' names and fails the build when one
is missing), the file calls for real and the rest as ENOSYS. The Makefile makes `libsurf.a` again with it in the place
of `syscalls.o`. Two things had to be found out:

- **Linux's break does not move for a program at 0x40000000 in the container** (qemu's user mode answers `brk` with
  the old break). `sbrk()` therefore sets aside one anonymous mapping (1 GB, or as much as it gets, not committed
  until written) and moves a break of its own inside it.
- **`struct stat` is SurfOS's**, filled from `stat64`, with `fs` "fat" for a file: libsurf's stdio reads that name to
  decide whether what it read ahead can be read again.

`getdent`, `spawn` and `system` are ENOSYS there: cc needs none. make will, if its tests are to run on the shim.

### Tests

| Where | What | Count |
|---|---|---|
| `make unittest`, anywhere | `test_libcc` | 5,707,635 checks |
| | `tests/cc/test_sysroot.py` | 5 tests |
| `make unittest`, in Docker | the shim's check (`selftest`) | 33 checks |
| | the corpus by GCC and glibc (`--oracle check`) | 29 |
| | the corpus through the harness, GNU stand-ins, libsurf on the shim, -O0 | 29 |
| | the same at -O2 | 29 |
| `make test-all` | the block `echo tc-rt`: `libtest setjmp` and the sysroot's files, 5 commands | 1 check a level |
| by hand, in Docker | `make test-tc-rt-surfos` at O=0 and O=2: the corpus on SurfOS in QEMU against the initrd's sysroot | 29 and 29 |

On the Mac, `make unittest-tc-rt` runs `test_libcc` and `test_sysroot.py` and says that the shim and the corpus are
skipped. `test_libcc` also passes there under `-fsanitize=address,undefined`.

**The runs the commits rest on**, all on the tree as committed (the files' checksums were taken before and compared
after):

- `make test-all`, through the suite lock: 559 checks at -O0 and 559 at -O2, with the files test's 51 at each. It
  was the second run. The first passed at -O0 and failed at -O2 in this track's own block, on `libtest`'s stack check
  (above); the three blocks after it failed with it, as they do when one expect is missed. The block had been run
  alone only at -O0 before; with the check put right it passed alone at -O2 (`06-gates/tools/block.py ... 'echo
  tc-rt'`), and then the whole of both levels did.
- `make unittest`, whole, in Docker: passed (127 of the gate's result lines, none failed), on the tree of the four
  commits and again, whole, on the tip (127 lines again). Between the two is one commit, the stand-in for `ld`
  (`tests/cc/gnu/ld`), which only `unittest-tc-rt` uses; `test-all` was not run again for it.
- `make test-usb`, in part: the -O2 image built from the same tree, under the suite lock, the four scenarios in
  which the initrd is read as a file or pushed as one: `serial` (41 checks), `devloop` (24), `onestick` and
  `no-initrd` (40 together), 105 checks, none failed. The first run was cut off in `onestick` by this session's own
  stop, with `serial` and `devloop` done; the two that were left ran afterwards on the same image file. The other 22
  scenarios were not run, and nothing at -O0: no kernel file changed, and what the laptop's profile reads of this
  work is the initrd's contents. The whole of `test-usb` is the integration gate's.

### What other tracks will meet

- **`user/include/stddef.h` needs `__SIZE_TYPE__` and `__PTRDIFF_TYPE__`**, which are not among the names the brief
  has cpp predefine. No track may edit the header, so cpp (or cc1) has to know them: `unsigned int` and `int`.
- **libsurf is not in the toolchain's language**: `printf.c` and `syscalls.c` use GCC's inline assembly. Programs
  link the libsurf.a GCC built, as the brief says; building libsurf on SurfOS is not in reach of this brief.
- The corpus uses `__builtin_offsetof` with `in.d` and `a[2]` as the member, and on an unnamed structure
  (`struct_layout`); old-style definitions and `int (*)()` (`types_misc`, `funcptr`); `r = setjmp(env)`, which every
  ported program writes though the standard only promises `if(setjmp(env))`.
- A test that fails with a stage and passes with the stand-in for it is that stage's: `--tools` takes a folder of
  links to three stand-ins and the stage under test (tried with four links to the stand-ins; the stand-in for `ld`
  had to learn its own place for that, in a commit of its own after the others).

### Left out, and why

- **Stage 2**: not started, as told.
- **surfos mode in the automatic tests**: it needs a boot and tools that make i386 programs, which until stage 2 only
  Docker has. Run by hand at both levels.
- **A check of libcc.a on SurfOS in the smoke test**: nothing in the initrd links it until `cc` exists; the corpus in
  surfos mode ran `int64_div` there.

### Where the code comes from

Written here, from the arithmetic and from interface facts: C99 (6.3 conversions, 6.5.5 the signs of `/` and `%`,
7.13 setjmp, 5.2.4.2.2 FLT_EVAL_METHOD), the System V ABI for the i386 (which registers a function gives back, where
arguments and results are), the names and argument orders of libgcc's division functions as GCC's manual documents
them (libgcc's "Integer library routines"), Linux's system call numbers and `struct stat64` for the i386 (the manual
pages, the kernel's table). No source of libgcc, compiler-rt or any C library was opened for the divisions, for
setjmp or for the shim. The structure layouts and bit-field bytes in the corpus's expectations are GCC's output, kept
as data.
