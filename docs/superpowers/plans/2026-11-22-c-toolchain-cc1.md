# The C toolchain, track cc1: the compiler proper

Account of the track `tc/cc1` of the brief `2026-11-22-c-toolchain.md`: what was built, the decisions a reviewer
would ask about, what is left out and why, the tests and their counts, and where the code comes from.

## What was built

`user/cc/cc1/`: the compiler as a library with the one entry point `cc1_run()` of `user/cc/tc.h`, preprocessed C in
(with `# line "file"` markers), AT&T assembly for the i486 and its x87 out, and a small `main` for the host tool
`$(BUILD)/host/tc/cc1 [-o out.s] [-Wall] [-w] in.i`. About 7000 lines of C99 in ten files:

| File | What |
|---|---|
| `cc1.h` | what the files share: tokens, types, names, the tree, the run's one `struct cc` |
| `cc1.c` | `cc1_run()`, the two arenas and the reserve, messages, identifiers, scopes |
| `lex.c` | text into tokens; the markers `# 12 "f.c"` and `#line`; `#pragma` lines |
| `fp.c` | floating constants and their arithmetic in integers (no host `double` anywhere in cc1) |
| `type.c` | types, sizes, GCC's i386 layout of structures and bit-fields, compatibility, the conversions |
| `expr.c` | expressions into a typed tree; every implicit conversion a node; constants folded |
| `decl.c` | specifiers, declarators, struct/union/enum, initialisers (C99 6.7.8), external declarations |
| `stmt.c` | statements |
| `gen.c` | the tree into instructions |
| `data.c` | objects with static storage into directives; what a static initialiser may be |
| `main.c` | the host tool |

cc1 is not a SurfOS program of its own (on SurfOS it is a stage inside `cc`, track rt), so there is no `USER_PROGS`
line, no smoke block and no man page. The Makefile gains one block, before `unittest: $(BUILD)/host/test_blibc`:
the host tool, `test_cc1` and the target `unittest-tc-cc1`.

## How it works

- **One external declaration at a time.** A function is parsed to a typed tree, then written; the tree's arena is
  emptied after every external declaration, so memory follows the largest function, not the file.
- **The tree is fully typed.** `expr.c` makes every conversion the language implies a node (`N_CAST`), scales pointer
  arithmetic, turns `a[i]` into `*(a + i)`, `p->m` into `(*p).m`, `++x` into `x += 1`, `va_arg` into a dereference of
  the list moved on. The generator never decides a type.
- **Code in the plainest shape.** A value is in `%eax`, `%edx:%eax`, `%st(0)`, or (a structure) is an address in `%eax`.
  A binary operation evaluates the left operand, pushes it, evaluates the right one, pops. Every local and every
  temporary object (a structure a call returns, a compound literal) has its place in the frame, given while the
  function is read, so the frame's size is known before the first instruction and blocks that do not overlap share
  their room. `%ebx` is never used; `%esi`/`%edi` are saved around `rep movs`/`rep stos`. There is no optimiser. Four
  shortcuts of instruction selection keep the size sane and are all there is: a constant right operand is used in
  place (`addl $4,%eax`); a right operand that is a plain 32-bit variable is loaded straight into `%ecx`; a constant
  or such a variable as an argument is pushed directly; a comparison that only steers a jump sets no 0/1.
- **Constants are folded where the language needs it** (array sizes, `case`, enumerators, static initialisers, bit-field
  widths) and, by the same code, wherever both operands are constants. `&((struct s *)0)->m` folds too, so an offsetof
  written by hand works in an array's size.
- **A switch** is a chain of compares, or a table (`jmp *.LCn(,%eax,4)`) for five or more cases whose span is under
  three times their count; on a 64-bit value always a chain.

## The ABI (GCC's for i386, System V)

Held by the mixing test (below), which builds callee and caller with either compiler in all four pairings:

- arguments pushed right to left, each in a multiple of 4 bytes, removed by the caller; `%esp` 16-aligned at every
  `call` (the generator counts what expressions have pushed and pads before the arguments);
- results in `%eax`, `%edx:%eax`, `%st(0)`; every structure and union, whatever its size, through a hidden first
  argument that the callee removes (`ret $4`) and returns in `%eax`;
- **a result narrower than `int` is extended by the caller.** GCC's functions leave the upper bits of `%eax` as they
  fell, so cc1 extends `char`, `short` and `_Bool` results after a call (the first thing the mixing test found), and
  extends its own before returning; arguments are pushed extended and read by their low bytes;
- `char` signed; `long` 32 bits; `long long` and `double` 8 bytes, aligned 4; `long double` 10 bytes in 12, aligned 4;
  an enum without a negative value is `unsigned int`, as GCC has it;
- bit-fields as the ABI lays them: from the lowest bit, never across a boundary of the declared type's alignment unless
  the type's size still holds them, a named one giving the structure its type's alignment, width 0 moving to the next
  boundary; read and written through the unit of the declared type;
- `va_list` is a `char *`; `va_start` is the address after the last named parameter;
- 64-bit `/` and `%` call `__divdi3 __udivdi3 __moddi3 __umoddi3`; everything else on 64 bits is inline (`shld`/`shrd`
  with the test of bit 5 of the count for shifts);
- floating to integer through `fistp` with the control word set to chop for the one instruction; to and from
  `unsigned long long` with the 2^63 and 2^64 corrections, tested at the edges; a narrowing floating conversion rounds
  through memory, an integer-to-floating one does not (GCC's own model for the x87).

## Decisions a reviewer would ask about

- **No host floating point.** A Mac's `long double` is not the x87's, and `strtod` differs between libcs. `fp.c` keeps a
  value as sign, exponent and 64 bits of mantissa, works every operation out exactly in 128 bits with a sticky bit and
  rounds once to the precision of the constant's type; a decimal constant is read exactly through a big integer
  (1100 digits kept, the rest only say "above"). So `1.0 / 3` in a static initialiser is the same bytes on every host,
  and they are the bytes GCC writes (the oracle's `stress.c` prints folded values beside the same arithmetic at run
  time). Constants go out as `.long` words, never `.double`.
- **Memory that runs out, without `setjmp`.** libsurf has no `setjmp` until track rt lands, and the compiler must compile
  itself. Nobody who asks the arenas checks the answer: when `tc_malloc()` has no more, the run is marked stopped, the
  lexer says the file has ended, the parser unwinds by its ordinary paths, the generator writes nothing, and what is
  still asked for comes out of a 128 KB reserve taken at the start. The same stop ends the run after `TC_MAX_ERRORS`.
  `test_cc1` refuses every allocation of several runs in turn: status 2, "out of memory", nothing left allocated.
- **Recursion is bounded by two numbers.** The parser recurses only where the source nests and counts it
  (`MAX_NEST` 150: parentheses, blocks, declarators, braces, casts, unary operators, `?:` and `=` chains). The folder and
  the generator recurse on an expression's tree, whose height is bounded when it is built (`MAX_HEIGHT` 600). What is
  long without being deep is read in loops: `a + b + c ...`, `else if` chains, runs of `case` labels, lists. A type's
  depth of derivation is bounded too (a typedef of a typedef of ... 5000 deep is refused), since sizes and
  compatibility walk it.
- **The x87's eight registers.** A floating operation keeps its left operand in a register while the right one is
  worked out, unless the right one may need all eight (a call counts as all eight): then the left one waits in 12 bytes
  of the stack. Each node carries the count (`fpneed`). So the register stack is empty at every call, as the ABI wants,
  and an expression nested deeper than eight operands works.
- **AT&T's reversed mnemonics are avoided.** Subtraction and division are written with `%st` as the destination
  (`fsub %st(1),%st` or `fsubr %st(1),%st`, then `fstp %st(1)`), never the `fsubp`/`fsubrp %st,%st(i)` forms whose names
  GNU's AT&T syntax swaps against Intel's manual. `as` and cc1 need not agree about that wart.
- **Floating comparisons** are `fucompp`, `fnstsw %ax`, `sahf` and then the unsigned conditions, with the parity flag for
  "unordered": no `fucomi` (not an i486 instruction), and no use of `%ah`.
- **A tentative definition is `.comm`** (with `.local` for a static one), as the brief says. GCC 10 and later default
  to `-fno-common`; mixing still links (a common symbol joins a definition), and the mixing test passes `-fcommon` to
  GCC only for the pairing in which both files are GCC's.
- **`inline` has C99's meaning.** `static inline` is a static function. A function declared `inline` in every
  declaration and `extern` in none gets this file's own (local) copy; a later declaration without `inline` or with
  `extern` makes it external (`.globl` is written then). SurfOS's Makefile builds programs with `-fgnu89-inline`, under
  which a plain `inline` definition is external; the corpus has only `static inline`.
- **Evaluation order.** A binary operator's left operand first; arguments right to left (they are pushed in that
  order); an assignment's left side's address before its right side. GCC sometimes chooses otherwise (it evaluates the
  right side of `a[f()] += g()` first); both are what the language allows.
- **An initialised object that is all zeroes goes to `.bss`** (`.zero n`); a `const` one to `.rodata`; strings to `.rodata`
  as `.ascii` with three-digit octal escapes. Static data is laid out as an image first, so a designator that
  initialises a place twice and bit-fields sharing a unit come out right.
- **Warnings are few**: a function called without being declared (taken as `int f()`), incompatible pointer types,
  a pointer made from an integer or the reverse without a cast, a discarded qualifier, `return;` in a function that
  returns a value, comparisons of unlike pointers, division by a constant zero, a constant too large for `long long`,
  a multi-character constant, `extern` with an initialiser, no type given. With `-Wall` also: a function that returns
  a value and has no `return` with one, an unknown `#pragma`. The whole corpus compiles without one.

## What cc1 does not do (each an error with its line)

Variable length arrays; `_Complex`; inline assembly; statement expressions; nested functions; `typeof`; case ranges and
designator ranges; computed `goto`; wide string literals (`L'x'` is taken); a bit-field of a 64-bit type; `#pragma pack`;
any attribute but `packed`, `aligned`, `noreturn`, `format`, `unused` (and `packed`/`aligned` on a single member, or
`aligned` on a typedef); a flexible array member with an initialiser; an alignment above 16 for an object in a
function; a packed bit-field that spans five bytes; `_Static_assert` inside a structure; a structure with no members.

Taken beyond C99 because sources and headers use them: anonymous structures and unions as members; `_Static_assert` at
file and block scope (`assert.h` has `static_assert`); `\e`; arithmetic on `void *` (in bytes, as GCC); a label at a
block's end; `int a[0]`; an empty initialiser `{}`; `__attribute__` in the usual places; `__builtin_va_list` and its four
calls, `__builtin_offsetof`, `__builtin_huge_val inff nanf isnan isinf isfinite`. `__SIZE_TYPE__` and
`__PTRDIFF_TYPE__` are known as type names should a preprocessor leave them standing (see "For the integrator").

Not diagnosed though the standard asks for it: a parameter redeclared in its function's outermost block (it is
shadowed instead), an assignment to a structure that has a `const` member, a non-void function whose end can be
reached (only the `-Wall` warning above).

Limits, each with a message: nesting 150, an expression's height 600, an identifier 1000 characters, a number 1200,
127 parameters, an object 2 GB - 1, 20 errors.

## SurfOS's own sources through cc1

Every `.c` of `user/bin/`, `user/bc/`, `user/awk/`, `user/gzip/`, `user/tar/`, `user/diff/` and `user/cc/`, preprocessed
by `gcc -E -nostdinc -U__GNUC__ -Iuser/include` (and by clang for i386 on the Mac), unchanged: **105 of 108 compile,
without a warning even under `-Wall`**, and GNU `as` takes all that cc1 writes for them. The three that do not are the
three with inline assembly.

| | Files | Through cc1 |
|---|---|---|
| `user/bin/*.c` | 69 | 66 |
| `user/bc/` | 5 | 5 |
| `user/awk/` | 8 | 8 |
| `user/gzip/` | 5 | 5 |
| `user/tar/` | 3 | 3 |
| `user/diff/` | 6 | 6 |
| `user/cc/` (`tcbuf.c`, `tcfile.c`, `cc1/*.c`) | 12 | 12 |

The three that do not:

| File | Line | Reason |
|---|---|---|
| `user/bin/crash.c` | 9 | `asm volatile("cli")`: inline assembly (out of the language by the brief) |
| `user/bin/fputest.c` | 42 | `asm volatile("pushfl...")`: inline assembly (CPUID, the SSE registers) |
| `user/bin/ptytest.c` | 1067 | `asm volatile("int $0x80" ...)`: inline assembly (a system call by hand) |

`user/bin/sha256sum.c` includes `mbedtls/sha256.h`: it compiles once Mbed TLS is fetched into `third_party/` (which
`devenv/build.sh` does), and is left out where the headers are not there.

**Beyond the brief's list:** of all 287 `.c` files under `user/` (libsurf, surfsh, Undertow and Wundertow, the servers,
the desktop's programs) **280 compile without a warning**; the other seven all stop at inline assembly: the three
above, and `user/libsurf/printf.c` (line 56, `asm("divl %4" ...)`), `user/libsurf/syscalls.c` (55),
`user/libsurf/fbcore.c` (through `include/surfos/math64.h`, 20) and `user/wsettings/sys.c` (32). Programs link the
`libsurf.a` GCC built, so nothing in this brief depends on those; rt's `TC=surf` list will want to know. Whether what
cc1 writes for these 280 is right is only known for what the oracle runs (below); for the rest it is known to
assemble, and to be the same bytes from the cc1 that cc1 compiled.

**Size and speed** (Docker, cc1's own sources with awk's and bc's, 23 files, 670 KB preprocessed): cc1's text and
read-only data are 248,720 bytes against 221,531 for `gcc -O0 -march=i486` and 214,860 for `-O2`, about 1.12 times;
cc1 compiles the 23 in 0.9 s where `gcc -O0 -S` takes 4.8 s.

## Tests

`make unittest` runs `unittest-tc-cc1`.

**Everywhere (the Mac too): `tests/host/test_cc1.c`, 342,069 checks on the Mac, 262,069 in Docker** (the difference is
which host arithmetic can serve as a reference):

- `fp.c`: 53 chosen constants and 20,000 random doubles read back against the host's `strtod`/`strtof`; 40,000 random
  operations in float precision against the host's (exact on every host), in double precision where the host's double
  arithmetic rounds once (the Mac), in the x87's extended precision where the host has it (Docker); integers in and out.
- The parser and type checker: 95 sources that must be refused, each with the line and the words of its first message;
  14 that must be warned about and taken; 44 that must be taken without a word; file and line from the markers; the stop at 20
  errors; text without a final 0; the empty file.
- What is written: every line of every output below is a label or starts with an instruction or directive of the
  brief's "The assembly both sides agree on" (an allow-list of what cc1 uses of it).
- Kept expectations: the assembly for the ten sources in `tests/host/cc1/expect/` is the text kept beside each
  (3,671 lines), and the assembly for ten of the oracle's programs has the digest kept in `digests.txt`. Since the
  Docker run is a 32-bit build and the Mac's a 64-bit one, this is where "the same bytes on every host" is held.
  `test_cc1 DIR --update` writes them anew. Each source is compiled twice in one process: the same bytes.
- Memory: every allocation of three runs refused in turn, and a large source's by steps: status 2, a message, nothing
  left allocated; nothing left after any run of any test.
- Limits: 27 sources nested or chained 100,000 deep, each ending with "nested too deeply" or "too complicated"; typedef
  chains 5000 deep; and what must work: 20,000 `else if`, 20,000 cases, a list of 50,000, a constant of 1150 digits.
- Damaged input: 1,500 seeded rounds of sources cut, changed and spliced with pieces of the language; each must end
  with status 0 or 1 and nothing allocated. `test_cc1 DIR fuzz N [seed]` runs more; 330,000 rounds were run on the Mac
  under AddressSanitizer and UndefinedBehaviorSanitizer without a finding. (No sanitizer build is part of
  `make unittest`: such a 32-bit binary hangs in the Docker image, as the other tracks' tests note.)

**Where the host runs i386 programs (Docker; skipped with a message on the Mac): `tests/host/cc1/oracle.sh`, 28
checks**, all preprocessed by `gcc -E -P` until the toolchain's `cpp` lands (the script says so in its last line):

- 14 programs of `tests/host/cc1/run/` (integers, control flow, pointers, structures, initialisers, 64-bit integers,
  floating point, variable arguments, bit-fields, the rest of the language twice over, small algorithms, the
  corners), each
  compiled by cc1, assembled and linked by GCC, run, and compared in output and status with the same source built
  wholly by `gcc -m32 -std=gnu99`.
- The mixing test (`tests/host/cc1/mix/`): 39 functions of every argument and result kind (each integer size, the three
  floating types, structures of 1 to 121 bytes, unions, bit-fields, variadic with structures, a callback, shared
  data, sizes and offsets compared) in one file, their callers in another, in all four pairings.
- cc1 compiled by itself: the first cc1 (GCC's) compiles `user/cc/cc1/*.c` into a second, linked with GCC's objects of
  `main.c`, `tcbuf.c`, `tcfile.c`; the second does, for 303 sources (every `.c` under `user/` whose headers are in the
  tree, and the tests), exactly as the first: the very same bytes, or the same refusal (the seven with inline
  assembly), and GNU `as` takes everything written.
- Real code with tests of its own: libsurf's `string stdlib ctype time malloc strtod regex math getopt crc32 inflate
  deflate`, bc's `num parse vm lib` and all eight files of awk compiled by cc1, then the existing `test_libc`,
  `test_regex`, `test_strtod`, `test_libm`, `test_getopt`, `test_deflate`, `test_bc` and `test_awk` (92 programs against
  the system's awk) built by GCC and linked with cc1's objects: 809,007 checks of theirs pass. (awk's files reach
  `errno`, which libsurf declares as an `int` and glibc keeps per thread; for them the oracle spells it glibc's way.)

`make test-all` is not touched by this track (no kernel, library or program changes); it was run on the committed tree
as the brief asks.

## For the integrator

- **tc.h:** nothing more is needed in `struct cc1_opts`. `-w` is `diag.quiet_warnings`; `-Wall` is `warn_all`.
- **The assembly list:** cc1 stays inside it. The forms the `as` track may want to check it has: `imull $n,%eax,%eax`;
  `pushl $n` and `pushl mem`; `jmp *.LCn(,%eax,4)`; `testb $32,%cl`; `shldl %cl,%eax,%edx`; `fucomp %st(0)`;
  `fstp %st(1)`; `fsub`/`fsubr`/`fdiv`/`fdivr %st(1),%st`; `fildll`/`fistpll`; `movl $sym+4,%eax`; `.zero` in `.bss`;
  `.local` then `.comm name,size,align`; symbols with a dot (`count.3`, a static in a function, as GCC names them);
  `.ascii` with `\ooo`, `\"` and `\\`; `.size f,.L1-f`; `.type x,@object`; `.section .rodata` without flags; `.balign`.
  cc1 writes no `.file`, `.ident` or `.note.GNU-stack` (GNU `ld` on Linux remarks on the last; nothing on SurfOS reads it).
- **The assembler track's three rules** (the coordinator's word when `as` was finished) hold for what cc1 writes, by
  construction: no `fsub`/`fsubr`/`fdiv`/`fdivr` with a `%st(i)` destination is written at all (the reversed
  encodings never come up); every instruction carries its size suffix, the x87's memory operands included (`flds`,
  `fildll`, `fistpl`, `movb $0,...`); and every immediate fits its operand as written: the only byte and word
  immediates are `0` and `testb $32`, and a 32-bit one is printed as the signed value of its low 32 bits. No `cmov`, no
  `fucomi`, no `@PLT`; every `.L` name cc1 refers to it also defines.
- **`__SIZE_TYPE__` and `__PTRDIFF_TYPE__`:** `user/include/stddef.h` spells `size_t` and `ptrdiff_t` with them, and the
  brief's list of predefined names does not have them. The cpp track's preprocessor defines them (`unsigned int`,
  `int`; the coordinator's word, 2026-11-22), so cc1 never sees them from it. cc1 still knows the two names as types,
  which only matters for text another preprocessor left them in; it can go when nothing feeds cc1 but `cpp`.
- cc1 emits everything into `.text .rodata .data .bss`; one section a function (for `--gc-sections` to drop what a
  program does not call) would be a small change in `gen.c` if rt's stage 2 wants smaller programs.
- **On the laptop:** none of this has run there; nothing here runs on SurfOS until rt's `cc` exists.

## Where the code comes from

Written for this track from: ISO C99 (6.3 conversions, 6.5 expressions, 6.7 declarations and 6.7.8 initialisation,
6.8 statements); the System V ABI's Intel386 supplement (calling sequence, structure and bit-field layout); Intel's
instruction set reference for the i486 and x87 instructions (the status word's C0, C2, C3 after `fucom`, the control
word's rounding field); and, for what GCC does where the documents leave a choice (enum signedness, extending narrow
results, the precision of floating conversions), GCC's observable output on test programs in the Docker image. No
other compiler's source was opened or remembered for it (not tcc's, chibicc's, lcc's, GCC's or LLVM's). `fp.c`'s
rounding is the textbook guard-and-sticky method; the digests are FNV-1a; `test_cc1`'s random numbers are xorshift.
No third-party code, no new licence.
