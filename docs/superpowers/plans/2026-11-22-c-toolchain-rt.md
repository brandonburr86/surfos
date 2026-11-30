# The C toolchain, track rt

The account of track rt of the brief `2026-11-22-c-toolchain.md`: stage 1, which is the compiler's run-time
library, `setjmp`, the sysroot in the initrd, and the corpus with its harness; then the review of it and its fix
round, at the end. The sections of stage 1 say how things are now, after that round. Stage 2 is not started. The `cc`
driver has since gone to a track of its own (driver); what comes back to this track of stage 2 is `TC=surf` and the
bootstrap, when the four stages are on `tc/integration`.

## Stage 1

### What was built

| File | What |
|---|---|
| `user/cc/rt/` (`libcc.h`, six `.c` files) | `libcc.a`: `__udivdi3 __umoddi3 __divdi3 __moddi3`, and `__udivmoddi4 __divmoddi4` |
| `tests/host/test_libcc.c` | the six against the host's own 64-bit division |
| `user/include/setjmp.h`, `user/libsurf/setjmp.S` | `setjmp`, `longjmp` in libsurf |
| `user/include/float.h`, `stdbool.h`, `iso646.h` | new in the fix round: the three headers a ported program asks for first |
| `user/bin/libtest.c`, `rootfs/man/libtest.txt` | `libtest setjmp` (existing files: a mode added) |
| `rootfs/share/cc/hello.c`, `rootfs/share/cc/Makefile` | the first program to build on SurfOS, and its makefile |
| `tools/mkimage.py` (existing: `headers` added) | `user/include` copied so that it stands by itself |
| `tests/cc/corpus/` | 35 tests (32 files and 3 folders), each with its `.expected` |
| `tests/cc/README` | what a test is, the rules it keeps, how its expected output is made |
| `tests/cc/run.py` | the harness: `--mode linux`, `--mode surfos`, `--oracle check` and `write` |
| `tests/cc/linuxrt/` | the Linux shim (`crt0.S`, `syscalls.c`) and its own check (`selftest.c`, `regs.S`) |
| `tests/cc/gnu/` | GNU's tools under the names `cpp cc1 as ld`, standing in for the toolchain's; `fixuns.c` |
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

No libgcc is on any link line of the tests (since the fix round the stand-in for `ld` names none either), so
every division in them is libcc.a's; the shim's own check calls all six functions by name.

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
jumps after each of which a called function's variables are where they were before any jump.

That last check took three tries, and the history is worth keeping. The first asked from two places in the code and
failed at -O2 alone, in the first `test-all`: GCC does not keep the stack pointer the same at two calls of one
function. The second asked from one place and passed, and could not have failed: the review found that GCC at -O2
had made the probe part of its caller, so the address it compared was in the caller's own frame and said nothing
of the stack pointer. Now the probe is called through a volatile pointer to it, which is a call at every level
(`sj_stack` is a symbol of its own in the -O2 program), the place it is held to is taken before any jump, and the
check was tried against two longjmps broken on purpose in a scratch copy, one that leaves `%esp` 4 bytes high and
one 16 low: it fails for both at -O0 and at -O2, and passes for the real one. `setjmp()` itself stands only where
7.13.1.1 lets it, in `libtest` and in the corpus: as the whole test of an `if` or a `switch`.

### The sysroot

`/initrd/include` (46 headers), `/initrd/lib` (`libsurf.a`, `crt0.o`, `libcc.a`, `libm.a`), `/initrd/share/cc/hello.c`
with a `Makefile` and a `README`, in both initrds.

**`libm.a` is an archive with nothing in it** (11/25/26, from the first run of the real stages together: `cc -lm`
failed for want of a library, and every makefile written for another system says `-lm`). The mathematical
functions are in libsurf.a, which every program is linked with; `libm.a` only lets `-lm` be found. The build makes
it with `ar rcs` and no member (8 bytes, the archive's header), it is copied as it is, and
`tests/cc/test_sysroot.py` sees that it is those 8 bytes and that GNU `ar t` lists nothing in it (where the sysroot
is built; on the Mac, whose `ar` makes no archive without a member, that test says it is skipped). The shim's
folder has a copy, for a `cc` on the host. `rootfs/share/cc/README` says what the sysroot holds and that math
needs no `-lm`.

**The headers are not a plain copy, and a plain copy would not have worked.** Twelve headers of `user/include/surfos/`
are one line, `#include "../../../include/surfos/win.h"`: the kernel's own file, three folders up. In the initrd there
is nothing three folders up, and `<surf.h>`, `<poll.h>` and `<gui.h>` include nine of them between them, so on
SurfOS none of the three would have compiled; `hello.c` would have, which is how this could have gone unseen. `tools/mkimage.py headers` copies the
folder with each such line replaced by the file's text, then reads the copy back and fails the build if anything in
it includes a file that is not in it. `tests/cc/test_sysroot.py` proves the result with a preprocessor
(`-nostdinc -I` the copy): every header goes through, and the line markers name no file outside the copy; the
corpus's `headers` then compiles every one of them with the toolchain and uses something of each. The text put in
ends its line whether the file did or not, and a line that begins inside a comment is never taken for an include
(both from the review; neither bit any of the twelve).

**`float.h`, `stdbool.h` and `iso646.h` are new** (the integrator's decision in the fix round): `user/include` had
none, and no program in the tree includes one, so nothing picks them up differently (checked by grep, Mbed TLS too,
and by `test-all`). `float.h` says `FLT_EVAL_METHOD 2` and writes the largest and smallest numbers in hexadecimal:
with constants evaluated in 80 bits (below), `3.40282347e+38F` is not a float's largest number but that decimal's
nearest 80-bit neighbour, which the corpus caught as wrong bits in `FLT_MAX`.

**The libraries are copies without GCC's debug information** (`objcopy --strip-debug`): the toolchain neither reads
nor writes it, and it is more than half of them (libsurf.a at -O0: 1,049,998 bytes with, 482,830 without; at -O2
1,624,650 and 437,442). The build's own files keep it.

**What it adds.**

| | before | after | the sysroot's share |
|---|---|---|---|
| initrd, -O0 (`build/images/initrd.tar`) | 17,223,680 | 17,940,480 | 718,848: headers 220,160, libraries 493,568, share 5,120 |
| initrd, -O2 | 28,846,080 | 29,521,920 | 673,280: headers 220,160, libraries 448,000, share 5,120 |

The -O0 figures are two builds measured; the -O2 "before" is worked out from the programs of the last full build
before this work (the volume's `build/O2/initrd.tar` of 11/9, less its firmware). The few KB that are not the
sysroot's are `libtest`, which grew by its new mode. The headers take more room than their 185,991 bytes because a
tar entry is a 512-byte header and whole blocks, and the archive's size moves in steps of 10,240. So: 0.72 MB at
-O0 (4.2 %), 0.67 MB at -O2 (2.3 %). The three headers of the fix round are 5,120 bytes of that, `libm.a` and the
folder's README 2,560.

The USB image is a file of fixed size, 268,435,456 bytes before and after; what grows is the initrd inside it, by
the same sysroot: at -O2 from 31,498,240 bytes (the last full build's) to 32,163,840 before the fix round's three
headers (665,600 more; the firmware beside it in `/initrd/lib` is 2,651,136 as before). The image was not built
again after the fix round, nor the -O0 one at all; their initrds take the sysroot by the same rule.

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

35 tests, 3,911 lines. Each prints what it worked out, and nothing that depends on where it runs. `tests/cc/README`
is the corpus's own page: what a test is, the rules, how expectations are made.

| Tests | What they hold the compiler to |
|---|---|
| `hello`, `status`, `input` | the exit status, `exit()` from inside a call, `atexit`, stdout written out at the end; main's arguments, the environment three ways, standard input read to its end |
| `int_arith`, `int_conv`, `int_const`, `expressions` | wrapping, `/` and `%` signs, shifts, signed against unsigned, every operator and its precedence, the promotions, each assignment in place on each size, the type of an expression, sizeof; the type a constant has from its value, base and suffix |
| `int64_arith`, `int64_div` | 64-bit carries, products, shifts by every count, comparisons across the halves; `/` and `%` through libcc.a |
| `float_arith`, `float_conv`, `float_wide` | the four operations to the bit, NaN and infinities, the zeros, to and from int; to and from the 64-bit integers at the top bit and where one rounding must do; how expressions are evaluated (below) |
| `struct_value`, `struct_layout`, `bitfields` | structures passed, returned and assigned, of every size; where members are (`packed`, `aligned`, a double at 4); bit-fields' bytes, signs and promotions |
| `calls`, `variadic`, `funcptr` | every kind of argument and result, twelve at once, mixed; `va_arg` of each kind, `va_copy`; pointers to functions, `qsort` calling back |
| `mixed/` | the toolchain's code and GCC's in one program: every kind of argument and result across the line in both directions (below) |
| `initialisers`, `switch_stmt`, `control`, `pointers`, `scope`, `types_misc`, `c99` | static and automatic initialisers with designators; dense, sparse, unsigned and 64-bit switches, Duff's device; loops, goto, short circuits; pointer arithmetic; name spaces and linkage inside a file; declarators, enums, unions, old-style definitions; what C99 added |
| `setjmp_jump`, `stdio_file`, `strings`, `memory`, `math_lib` | libsurf under the compiler's code: setjmp, every printf conversion, sscanf, a file written, read, sought in, renamed and removed, string.h and ctype.h, malloc; math.h's builtins and doubles coming back from libsurf in the x87's register |
| `std_headers`, `headers` | float.h, stdbool.h, iso646.h, limits.h, stdint.h as values and in `#if`; every header of the sysroot compiled as it is, something of each used |
| `preprocessor/`, `linkage/` | what cpp does (macros, `#` and `##`, the conditionals, headers found beside the file, `#line`); one program from two files |

**The rules the tests keep** are in `tests/cc/README`. A first draft broke most of them, and how each was caught
says what the tools can and cannot do:

- *Nothing depends on the order in which a call's arguments are worked out.* Caught only by reading the drafts
  again: with GCC on both sides of the comparison, a test that leans on GCC's order passes until cc1 arrives.
- *Nothing undefined.* Reading caught most; the review found four more that reading had missed (a negative number
  shifted left, a read one past a row, `r = setjmp(env)`, `offsetof` on a type declared inside it). Since the fix
  round the oracle builds every test a second time with `-fsanitize=undefined,float-cast-overflow` and refuses one
  that runs differently; tried on three tests written wrong on purpose (a shift, an overflow, a cast out of
  range), each named with its line. The sanitizer does not know the last two of the review's four: those are in
  the README as rules.
- *No padding shown.* Caught by the stand-in: GCC against glibc and GCC against libsurf showed different bytes.
- *Floating point results are exact or come from one rounded operation*, but for `float_wide`.

**The oracle** is `gcc -m32 -std=c99 -fexcess-precision=standard -D_GNU_SOURCE -O0 -march=i486 -mfpmath=387` against
glibc, in the build's Docker container: `run.py --oracle write` (`make tc-rt-expected`) made each `.expected` once,
and `--oracle check` in `make unittest` sees that each still is what GCC and glibc say, so a test edited without its
expectation fails there (it did, once, in this work). An expectation is the program's standard output and a last
line `[status N]`. Nothing of it comes from libsurf or from the toolchain, and that libsurf's printf and the exact
part of its libm agree with glibc's on every line is itself a result. One test is the exception, by its nature:
`headers` includes headers that exist nowhere but in the sysroot, so its expectation is made by GCC against libsurf
on the shim ("oracle: libsurf" in its first lines), and it prints only what libsurf cannot get wrong unseen (sizes,
constants, a CRC).

**Floating point** (the integrator's decision of the fix round, which `float_wide` had forced by asking the
question): the toolchain's C is C99's FLT_EVAL_METHOD 2. Operations are done in the x87's 80 bits; a value that
waits, across a call or because eight wait already, waits in 80 bits; a value is rounded to its type at an
assignment, a cast, an argument and a return. `float_wide` holds each: one expression against the same with each
of the four roundings in it, an operand kept across one call, two calls and a long double call, thirteen values
waiting where the x87 has eight registers (with and without a call among them), a comparison made in 80 bits.

*One consequence was not in the decision as it was put, and cc1 has to know it:* under that flag GCC evaluates
**constants** in 80 bits too, as the standard's words for method 2 say ("operations and constants"). `0.1f == 0.1`
is true; `double d = 0.1; d == 0.1` is false; `float f = 0.1f; f == 0.1f` is false. `float_wide` has a line for it,
and `float.h` met it (above). A compiler that reads a floating constant into its own type at once will differ from
the oracle wherever an inexact constant is an operand.

**The mixing test** (`mixed/`): the harness compiles a folder's file named `x.gcc.c` with GCC whatever tools are
under test (the stand-ins' `cpp`, `cc1`, `as`; shown by a tool folder whose `cc1` writes down what it is asked for:
`mixed/main.i` and never the other). `main.c` and `other.gcc.c` include the same `side.h` with two names swapped,
so each defines the same 42 functions (`tc_...`, `gcc_...`) and calls all of the other's: every integer size, float,
double, long double, long long, pointers, ten small structures and a large one as results and as arguments,
bit-fields in structures passed, returned and changed on the way, a variable list written on one side and read on
the other with each kind in it (a `va_list` handed across too), callbacks in both directions, a function that
returns a structure called through a pointer on the other side. The two halves of the output must be the same
lines. With the stand-ins both halves are GCC's, which proves the test and the harness; its worth comes with cc1.
libsurf has no function that returns 64 bits or a structure, so this is where those come back from GCC's code;
doubles come back from libsurf itself in `math_lib` (`strtod`, `atof`, the exact part of math.h).

**Not in the corpus:** what the language leaves out (variable length arrays, `_Complex`, statement expressions);
programs that must fail to compile (a diagnostic's wording is cc1's own to test); the last bit of libm's inexact
functions (libsurf's is exact to itself, not to glibc's); bit-fields of `long long` (a GCC extension no SurfOS
program uses); wide characters; multi-character constants.

### The harness

`tests/cc/run.py --tools DIR --mode linux|surfos`. Its header says all of it; the decisions:

- **The stages are called as the brief gives them**: `cpp -I dir -o x.i x.c`, `cc1 -o x.s x.i`, `as -o x.o x.s`,
  `ld -o x --gc-sections crt0.o x.o... libsurf.a libcc.a`. A folder test compiles each `.c` and links them.
- **A test may have** `NAME.stdin` (its standard input), `NAME.args` (its arguments) and files for GCC; every
  program runs with `CCTEST=corpus` in its environment. `input` uses all of it, on Linux and on SurfOS.
- **linux mode** runs the program in a folder of its own and compares its bytes and status. On a host that cannot
  run an i386 Linux program it says so and ends with status 0.
- **surfos mode** puts every program, its expected output and its input into `/initrd/cctest` of a copy of the
  initrd, boots QEMU through `tools/qemu-run.py --shell`, and has SurfOS compare: each program writes to a file on
  the test disk and `cmp` holds it to the expectation, so no program's output has to survive the serial console.
  What comes back is two marks a test (`cct-run-NAME=<status>`, `cct-cmp-NAME=<status>`), written by `echo` with `$?`
  in them, so that the command's own echo is never taken for one. It is not in `make unittest` or `test-all` (a
  boot); `make test-tc-rt-surfos` runs it, against the headers and libraries exactly as the initrd has them.
- **A failure says the stage** (`cpp`, `cc1`, `as`, `ld`, `run`, `output`, `status`, `undefined behaviour`) with the
  tool's own message or the first line that differs. Tried on purpose: a wrong expectation, a wrong status, a syntax
  error, an undefined function, a division by zero (signal 8 on Linux, status 137 on SurfOS), a test without an
  expectation, a tool folder that is not there, three kinds of undefined behaviour, a helper libcc.a lacks.

**The GNU stand-ins** (`tests/cc/gnu/`) are four small scripts. What is not obvious in them:

- `ld` links exactly what it is given, as SurfOS's `ld` will: no libgcc behind it (the review: with libgcc there, a
  cc1 that called a helper libcc.a lacks would have linked on Linux and failed on SurfOS). Tried with a program
  that needs `__popcountdi2`: the link fails with that name.
- GCC's own code needs three helpers of libgcc, to turn floating point into an unsigned long long, which cc1 does
  inline. The stand-in for `cc1` brings them: `fixuns.c` (written here, from the arithmetic) is compiled at the end
  of every file, its three functions weak.
- `cc1` is a hosted compiler (no `-ffreestanding`, which libsurf's own build has): `c99` ends `main` without a return
  and expects status 0, as C99 has it, and cpp says `__STDC_HOSTED__ 1`.
- `cc1` says `-std=gnu99 -fexcess-precision=standard`, which is the oracle's floating point without c99's
  trigraphs, and `TC_GNU_O=2` runs the corpus optimised: the same 35 expectations hold at -O0 and -O2.

**The Linux shim** (`tests/cc/linuxrt/`): `crt0.S` for Linux's start of a program, and `syscalls.c`, which defines
every name `user/libsurf/syscalls.c` does (the Makefile compares the two objects' names and fails the build when one
is missing), the file calls for real and the rest as ENOSYS. The Makefile makes `libsurf.a` again with it in the place
of `syscalls.o`. What had to be found out or decided:

- **Linux's break does not move for a program at 0x40000000 in the container** (qemu's user mode answers `brk` with
  the old break). `sbrk()` therefore sets aside one anonymous mapping, not committed until written, and moves a
  break of its own inside it.
- **`struct stat` is SurfOS's**, filled from `stat64`, with `fs` "fat" for a file: libsurf's stdio reads that name to
  decide whether what it read ahead can be read again.
- **It keeps SurfOS's limits** (the review: stage 2's bootstrap will run here, and a program that passed here on
  6 MB of stack, 40 descriptors or a gigabyte would then fail on SurfOS). *Stack:* `crt0.S` maps the 4 MB under the
  first 4 MB of stack away before anything runs, so the stack ends where SurfOS's does (`USER_STACK_MAX`) and no
  frame under 4 MB steps over the gap; this holds however the program is started, which a limit set by the harness
  would not. *Descriptors:* 16, the kernel's `NR_OPEN`; `open()` and `pipe()` answer EMFILE for a 17th and `dup2()`
  EBADF past the table, as the kernel does. *Memory:* 128 MB from `sbrk()`. The smoke test's 256 MB machine gives a
  program 148,416 KB with the -O0 initrd (`memhog`, measured) and about 12 MB less with the -O2 one; 128 MB is under
  both, so what fits on the shim fits where SurfOS is tested. The shim's check holds all three, and `selftest
  stack`, which uses 6 MB, must die.

`getdent`, `spawn` and `system` are ENOSYS there: cc needs none. make will, if its tests are to run on the shim.

### Tests

| Where | What | Count |
|---|---|---|
| `make unittest`, anywhere | `test_libcc` | 5,707,635 checks |
| | `tests/cc/test_sysroot.py` | 7 tests |
| `make unittest`, in Docker | the shim's check (`selftest`), and `selftest stack` ended by the 4 MB limit | 42 checks |
| | the corpus by GCC and glibc, and again under GCC's checks for undefined behaviour (`--oracle check`) | 35 |
| | the corpus through the harness, GNU stand-ins, libsurf on the shim, -O0 | 35 |
| | the same at -O2 | 35 |
| `make test-all` | the block `echo tc-rt`: `libtest setjmp` and the sysroot's files, 5 commands | 1 check a level |
| by hand, in Docker | `make test-tc-rt-surfos` at O=0 and O=2: the corpus on SurfOS in QEMU against the initrd's sysroot | 35 and 35 |

On the Mac, `make unittest-tc-rt` runs `test_libcc` and `test_sysroot.py` and says that the shim and the corpus are
skipped. `test_libcc` also passes there under `-fsanitize=address,undefined`.

**The runs the commits rest on:**

- Stage 1 as first committed (e2cadc6a): `make test-all` through the suite lock, 559 checks at -O0 and 559 at -O2
  with the files test's 51 at each, on the second run (the first failed at -O2 in this track's own block, on
  `libtest`'s stack check: see setjmp); `make unittest` whole in Docker, and again on the tip then (90c9ac41);
  of `make test-usb`, the -O2 image's four scenarios in which the initrd is read as a file or pushed as one
  (`serial` 41 checks, `devloop` 24, `onestick` 38, `no-initrd` 2: 105, none failed; the first run was cut off in
  `onestick` by this session's own stop and the two that were left ran afterwards on the same image).
- The fix round with `libm.a`, on the tree as committed (the files' checksums taken before and compared after),
  on 11/26/26: `make unittest`, whole, in Docker (127 of the gate's result lines, none failed; in it the shim's
  check, `selftest stack`, the oracle with its checks and the corpus at -O0 and -O2, 35 of 35 each), then `make
  test-all` through the suite lock: 559 checks at -O0 and 559 at -O2, with the files test's 51 at each. Before
  them, by hand: the block `echo tc-rt` alone at both levels, and the corpus on SurfOS in QEMU at O=0 and O=2
  (35 of 35 each; those two before `libm.a`, which no test of the corpus links).
- On the way there the gates were cut short four times by things outside this work (a usage limit, three
  restarts of the Mac). One of those runs had finished its half: `test-all` passed on the fix round's tree
  without `libm.a` on 11/22 (559 and 559). Nothing rests on it; the runs above are of the final tree.
- `make test-usb` was not run again: the integration gate runs all of it at both levels before any merge.

### What other tracks will meet

- **`user/include/stddef.h` needs `__SIZE_TYPE__` and `__PTRDIFF_TYPE__`**, which are not among the names the brief
  has cpp predefine. No track may edit the header, so cpp (or cc1) has to know them: `unsigned int` and `int`.
- **Floating constants are evaluated in 80 bits** under the decided FLT_EVAL_METHOD 2, as GCC does them (the
  corpus, above): `0.1f == 0.1`. And `float.h`'s limits are hexadecimal floating constants, which cpp and cc1 must
  read (`0x1.fffffep127F`, `0x1p-16382L`); `c99` uses one too.
- **A hosted compiler:** `main` may end without a return (`c99`), and math.h's `isnan`, `isinf` and `isfinite`
  builtins take a float, a double or a long double (`math_lib`).
- **libsurf is not in the toolchain's language**: `printf.c` and `syscalls.c` use GCC's inline assembly. Programs
  link the libsurf.a GCC built, as the brief says; building libsurf on SurfOS is not in reach of this brief.
- **A helper cc1 calls must be in libcc.a**, or the link fails on the stand-in as it would on SurfOS. Today
  that is the six divisions; the unsigned conversions from floating point are cc1's to do inline.
- The corpus uses `__builtin_offsetof` with `in.d` and `a[2]` as the member (`struct_layout`), and old-style
  definitions and `int (*)()` (`types_misc`, `funcptr`).
- **The shim has SurfOS's limits**: a stage that needs more than 4 MB of stack, 16 descriptors or 128 MB fails in
  linux mode as it would on SurfOS, by a signal 11, EMFILE or a null pointer from malloc.
- A test that fails with a stage and passes with the stand-in for it is that stage's: `--tools` takes a folder of
  links to three stand-ins and the stage under test (tried with four links to the stand-ins).

### Left out, and why

- **Stage 2**: not started, as told (and the driver is another track's now).
- **surfos mode in the automatic tests**: it needs a boot and tools that make i386 programs, which until stage 2 only
  Docker has. Run by hand at both levels.
- **A check of libcc.a on SurfOS in the smoke test**: nothing in the initrd links it until `cc` exists; the corpus in
  surfos mode ran `int64_div` and `mixed` there.
- **The rest of `test-usb`** (22 of 26 scenarios, and all of -O0): the integration gate runs all of it at both
  levels before any merge, by the integrator's word.

### Where the code comes from

Written here, from the arithmetic and from interface facts: C99 (6.3 conversions, 6.4.4 constants, 6.5.5 the signs
of `/` and `%`, 7.13 setjmp, 5.2.4.2.2 FLT_EVAL_METHOD and float.h's names), the System V ABI for the i386 (which
registers a function gives back, where arguments and results are), IEEE 754's formats for float.h's numbers, the
names and argument orders of libgcc's division and conversion functions as GCC's manual documents them (libgcc's
"Integer library routines" and "Soft float library routines"), Linux's system call numbers, `mmap2` and `struct
stat64` for the i386 (the manual pages, the kernel's table). No source of libgcc, compiler-rt or any C library was
opened for the divisions, the conversions, setjmp, the headers or the shim. The structure layouts and bit-field
bytes in the corpus's expectations are GCC's output, kept as data.

## The review of stage 1, and its fix round

An independent review of 9f54d1b9..69bc9ae2 found libcc.a and setjmp correct and no regression to the build, the
initrds or the boot. What it found was in the tests and the corpus. Each finding, and what was done:

| | The finding | What changed |
|---|---|---|
| 1 | `libtest`'s stack check could not fail at -O2: GCC had made the probe part of its caller | called through a volatile pointer; held to a place taken before any jump; tried against two longjmps broken on purpose (4 high, 16 low) in a scratch copy: fails for both at -O0 and -O2, passes for the real one |
| 2 | the stand-in for `ld` put libgcc behind libcc.a; the shim's check called four of libcc's six functions | no libgcc on any link line; GCC's three conversion helpers come with the stand-in for `cc1` (`fixuns.c`, weak); the check calls all six by name; a program needing `__popcountdi2` fails at the link, by name |
| 3 | undefined behaviour in the corpus: a negative number shifted left, a read past a row, `r = setjmp(env)`, `offsetof` on a type declared inside it | each rewritten (`setjmp` only as the whole test of an `if` or a `switch`, in `libtest` too); the oracle builds every test again under `-fsanitize=undefined,float-cast-overflow` and refuses one that runs differently, in `make unittest` and when expectations are written |
| 4 | holes: results coming back from GCC's code; no mixing; math.h; the sysroot's other headers; constants' types; standard input, arguments, the environment | six tests: `math_lib`, `mixed/` (with `x.gcc.c` files in the harness), `headers` and `std_headers`, `int_const`, `input` (with `NAME.stdin`, `NAME.args` and `CCTEST=corpus` in the harness) |
| 5 | the shim hid SurfOS's limits | 4 MB of stack (crt0.S), 16 descriptors with EMFILE, 128 MB from `sbrk()` (measured: the harness section says how); the shim's check holds each, and `selftest stack` must die |
| 6 | `mkimage.py headers`: text put in without a line break; an include inside a comment taken for one | the text put in ends its line; a line that begins inside a comment names nothing; two tests in `test_sysroot.py` |
| 7 | (decision) floating point is C99's FLT_EVAL_METHOD 2, and the oracle's flag `-std=c99 -fexcess-precision=standard` | the oracle and the stand-in for `cc1` say so; `float_wide` holds the four places that round, values kept across calls and thirteen deep, comparisons, and constants; `tests/cc/README` says how expectations are made |
| 8 | (decision) `float.h`, `stdbool.h`, `iso646.h` in `user/include` | added; no program in the tree includes one; `std_headers` and `headers` use them |
| 9 | (added 11/25/26, from the real stages' first run together) `cc -lm` finds no library | `/initrd/lib/libm.a`, an archive with nothing in it, made by `ar`; a check in `test_sysroot.py`; `rootfs/share/cc/README` says math is in libsurf |

**Chosen not to do:** nothing of the list. Two things were done differently from how they were put. The stack's
limit is set in `crt0.S` and not by the harness, so that it holds for any way a program is started (stage 2's
bootstrap among them). And `headers` cannot have an expectation made against glibc, since most of the headers exist
only in the sysroot: its expectation is GCC's against libsurf, and it prints only sizes, constants and results
libsurf cannot get wrong unseen.

**Found on the way, and worth the integrator's eye:** constants in 80 bits (above), which follows from the
decision's flag and which the cc1 track should hear with it.
