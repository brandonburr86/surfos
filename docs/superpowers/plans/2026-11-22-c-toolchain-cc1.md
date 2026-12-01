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
  boundary (and the structure's end with it); read and written through the unit of the declared type. In a packed
  structure a bit-field starts at the very next bit, as GCC packs it, and is reached through the one to five bytes
  that hold it (32 bits that start mid-byte span five);
- `packed` and `aligned(n)` with GCC's meaning, on a structure or union and on a single member: `packed` takes a
  member's alignment down to 1 (for a bit-field, the packed rule above), `aligned(n)` then raises it to n and never
  lowers it, and both feed the structure's own alignment and size; `aligned(n)` on a typedef names the same type with
  the alignment n (its size stays), and on an object aligns the object;
- `va_list` is a `char *`; `va_start` is the address after the last named parameter;
- 64-bit `/` and `%` call `__divdi3 __udivdi3 __moddi3 __umoddi3`; everything else on 64 bits is inline (`shld`/`shrd`
  with the test of bit 5 of the count for shifts);
- floating to integer through `fistp` with the control word set to chop for the one instruction; to and from
  `unsigned long long` with the 2^63 and 2^64 corrections, tested at the edges;
- a pointer made a 64-bit integer widens as a signed number does (`(long long)(char *)0x80000000u` is
  `ffffffff80000000`), which is what GCC documents.

## Decisions a reviewer would ask about

- **Floating evaluation is C99's `FLT_EVAL_METHOD` 2** (the integrator's decision after the first review). Every
  operation is done in the x87's 80 bits whatever the operands' types; an operand that has to wait (across a call, or
  because the eight registers are full) waits in 80 bits (`fstpt`/`fldt`); and a value is rounded to its type exactly
  at an assignment (an initialisation, a compound assignment, `++`), a cast that is written, an argument and a
  `return`, by a store and a reload unless the value is known to have its type's precision already (an object, a call's
  result, a constant the type holds exactly). Constants are part of it, as GCC has them: `0.1` is the 80-bit value
  nearest a tenth, of type double, and becomes a double when something rounds it, so `d == 0.1` is false for a double
  `d` holding a tenth and `f * 0.1` multiplies by the 80-bit tenth. An integer made floating is rounded to its new type
  at once, asked for or not (GCC's reading, found by the oracle). What is folded at compile time is worked out the same
  way, so a constant expression gives what the code would. The reference is `gcc -std=c99`, that is
  `-fexcess-precision=standard`; the default of `-std=gnu99` is a faster variant with no definition, and the oracle no
  longer uses it. `run/fpwide.c` holds the four rounding places, the 80-bit waits and the constants; `run/fpconst.c`
  holds the constants alone: an operand's 80 bits whatever its suffix (`0.1f == 0.1` is true), each place that rounds
  one, and the constant with more digits than 80 bits hold, which is rounded twice on its way to a double, as GCC's is.
  A unary `+` is no cast and rounds nothing (the second differential found that it did).
- **Hexadecimal floating constants are read exactly**, with each suffix: after the `p` an `f` is the suffix, before it
  an `f` or an `e` is a digit. rt's `<float.h>` writes its limits so (`0x1.fffffep127F`, `0x1p-1022`,
  `0xf.fffffffffffffffp16380L`); `test_cc1` holds 69 written constants against bits worked out by hand, the subnormal
  and tie cases of each format among them, and `run/fpconst.c` the same against GCC.
- **An integer compared with a floating value** is converted exactly, to the 80 bits the comparison is made in, when
  the floating operand carries more than its type's precision, and is rounded to that operand's type first when it
  does not. Which operands carry it is GCC's rule, measured form by form (the second review's M1; `run/fpcmp.c` is the
  table, 46 forms against 15 pairs of values, each with the six comparisons both ways round): the result of `+ - * /`
  does, and a floating constant, and a sign, a `?:` or a comma over one of those, and a `?:` when either of its
  results does, whichever is chosen and even when the condition is a constant; an object, a member, a compound
  literal, a call, a written cast, an assignment and an integer that was converted do not, nor a sign over one of
  them. So `f + 1.0f == i` and `i < 16777217.0f` compare the integer as it is, and `f == i` compares it as a float.
  Arithmetic always rounds the integer to the other operand's type, and so does a `?:` with an integer on one side.
  What is folded follows the same rule (a constant made by a cast, or from an integer, is marked as having its type's
  precision), so `_Static_assert(16777217.0f == 16777217, "")` holds, as it does for GCC.
- **A NaN that a constant operation makes has two signs, as GCC's has.** For an object of static storage GCC works
  `0.0 / 0.0` out itself, and its NaN takes the two operands' signs together (for `0/0`, `inf/inf`, `0 * inf`; `inf -
  inf` is positive); anywhere else GCC leaves the operation to the x87, whose default NaN is negative. cc1 folds in
  both places, so the folded NaN carries both signs, the static one for `data.c` and the machine's for constants in
  code; a NaN operand is the result, a minus sign turns both over. `run/nan.c` prints 55 of them against GCC.
- **No host floating point.** A Mac's `long double` is not the x87's, and `strtod` differs between libcs. `fp.c` keeps a
  value as sign, exponent and 64 bits of mantissa, works every operation out exactly in 128 bits with a sticky bit and
  rounds once; a decimal constant is read exactly through a big integer (1100 digits kept, the rest only say
  "above"). So `1.0 / 3` in a static initialiser is the same bytes on every host, and they are the bytes GCC writes
  (the oracle's `stress.c` and `fpwide.c` print folded values beside the same arithmetic at run time). Constants go out
  as `.long` words in the smallest of the three formats that holds the value exactly, never `.double`.
- **Memory that runs out, without `setjmp`.** libsurf has no `setjmp` until track rt lands, and the compiler must compile
  itself. Nobody who asks the arenas checks the answer: when `tc_malloc()` has no more, the run is marked stopped, the
  lexer says the file has ended, the parser unwinds by its ordinary paths, the generator writes nothing, and what is
  still asked for comes out of a 128 KB reserve taken at the start. The same stop ends the run after `TC_MAX_ERRORS`.
  `test_cc1` refuses every allocation of several runs in turn: status 2, "out of memory", nothing left allocated.
- **Recursion is bounded by two numbers.** The parser recurses only where the source nests and counts it
  (`MAX_NEST` 150: parentheses, blocks, declarators, braces, casts, unary operators, `?:` and `=` chains). The folder and
  the generator recurse on an expression's tree, whose height is bounded when it is built (`MAX_HEIGHT` 600). What is
  long without being deep is read in loops: `a + b + c ...`, `else if` chains, runs of `case` labels, lists. A type's
  depth of derivation is bounded too (150), since sizes and compatibility walk it: a typedef of a typedef of ... is
  refused there however its declarators are written (one in parentheses is built around a type filled in afterwards,
  and its depth is set right then), and checking a declaration walks its type once, from the inside out.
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
- **Initialisers follow C99 6.7.8 to the letter where it matters.** The size of an array of unknown size is one more
  than the highest index anything in the list reaches, whether written in braces of its own, without them, or through
  a designator. A later initialiser for a whole subobject, or for another member of a union, replaces what was said of
  its parts before (a piece "zeroes again" goes into the list first when anything earlier could lie there); the same
  member of a union designated again is added to, as GCC does. A flexible array member cannot be initialised.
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
any attribute but `packed`, `aligned`, `noreturn`, `format`, `unused`; `packed` anywhere but on a struct's or union's
definition or a member, and `aligned` anywhere but there, on a typedef or on an object (on an enum, a parameter, a
function, a type name they are refused, since GCC would change a layout by them; so are `aligned` on a bit-field, a
typedef that would lower an alignment, an array whose elements are aligned more strictly than their size, as GCC
refuses it too, and a parameter or argument of a type aligned more strictly than 4 bytes, where the ABI's text
does not say what GCC does); an enumerator that does not fit an `int` (GCC
widens the enum to a type cc1 has no enum of); a flexible array member with an initialiser, static or automatic; an
initialised object whose initialiser reaches past 256 MB; an alignment above 16 for an object in a function;
`_Static_assert` inside a structure; a structure with no members; `int f();` followed by a prototype whose parameters
the default promotions would change (`float`, `char`, `short`, `...`), as C99 6.7.5.3p15 and GCC have it.

Since the second review, also: a bit-field whose type is a typedef that raises its alignment (GCC lays such a field
out by rules of its own; one whose typedef names the alignment the type has anyway is taken, and laid out as GCC
does); `packed` with an argument, which GCC refuses too; an attribute after the name inside a declarator's
parentheses, `int (*fp __attribute__((packed)))(void)`, which is a syntax error for GCC as well; an attribute as the
first thing inside those parentheses, `int (__attribute__((packed)) x)`, which GCC takes and cc1 reads as a parameter
list and refuses with whatever that makes of it; `aligned` among a pointer's qualifiers with less than 4, by which
GCC lowers the pointer type's alignment; an old-style definition that does not fit a prototype in sight, or a
prototype that does not fit an old-style definition before it (a different number of parameters either way round, a
`float` or `char` named after a definition whose parameter arrives promoted); a function or object declared inside a
function and then declared otherwise, or `static`, by a later declaration in another block or at file scope; a
function called without a declaration and defined `static` later; a storage class on the `void` of `(void)`.
Since the third: two declarations of one object that are not qualified alike; an `extern` declaration in a block of
an object that is `static` at file scope and hidden there by a local one. Since the fourth round: an object of
static storage, or a file's objects together, beyond the 1020 MB a SurfOS program has (GCC leaves these to the
assembler up to 2 GB).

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

**Everywhere (the Mac too): `tests/host/test_cc1.c`, 351,803 checks on the Mac, 271,802 in Docker** (the difference is
which host arithmetic can serve as a reference):

- `fp.c`: 53 chosen constants and 20,000 random doubles read back against the host's `strtod`/`strtof`; 40,000 random
  operations in float precision against the host's (exact on every host), in double precision where the host's double
  arithmetic rounds once (the Mac), in the x87's extended precision where the host has it (Docker); integers in and out;
  91 constants as a source writes them, compiled, against the bytes they must become (hexadecimal ones with every
  suffix, the limits of `<float.h>`, operands kept in 80 bits, the NaNs of static storage, integers compared with
  constants).
- The parser and type checker: 201 sources that must be refused, each with the line and the words of its first message
  (38 of them from the first review: the flexible array member's initialiser in every form, the enumerator that does
  not fit, `packed` and `aligned` in each place they are refused, `f()` against a prototype, sizes that overflow; 37
  from the second: a prototype against an old-style definition in every way they can disagree, the bit-field of an
  aligned typedef, attributes where GCC does not obey them, what a block said of the file's names; 21 from the
  third: declarations with linkage inside blocks, qualifiers between an object's declarations; 9 from the fourth
  round: static storage no program has room for);
  16 that must be warned about and taken; 67 that must be taken without a word, several of them `_Static_assert`s that
  hold a fix (sizes an initialiser gives, `long` against `unsigned int`, packed sizes, member and typedef attributes, a
  pointer widened, comparisons of integers with constants, declarators in doubled parentheses with the size each
  must have, an old-style definition after each prototype GCC takes it with); file and
  line from the markers; the stop at 20 errors; text without a final 0; the empty file.
- What is written: every line of every output below is a label or starts with an instruction or directive of the
  brief's "The assembly both sides agree on" (an allow-list of what cc1 uses of it).
- Kept expectations: the assembly for the thirteen sources in `tests/host/cc1/expect/` is the text kept beside each
  (some 5,000 lines; `second.c` is the second review's: the integer loaded as it is or rounded first, an old-style
  definition's float after a prototype and without one, the machine's NaN in code and GCC's in data), and the assembly
  for nineteen of the oracle's programs has the digest kept in `digests.txt`. Since the
  Docker run is a 32-bit build and the Mac's a 64-bit one, this is where "the same bytes on every host" is held.
  `test_cc1 DIR --update` writes them anew. Each source is compiled twice in one process: the same bytes.
- Memory: every allocation of three runs refused in turn, and a large source's by steps: status 2, a message, nothing
  left allocated; nothing left after any run of any test. And the reserve: four sources nested 140 deep (parentheses,
  blocks, structures, braces and calls) with every allocation refused in turn take at most 5,976 bytes of the
  131,072 (4,160 on a 32-bit host); the test holds it under a quarter.
- Steps: the work on a type derived 35, 70 and 140 deep, written five ways (with and without parentheses, arrays and
  pointers), counted in types looked at: twice the depth must stay under three times the steps. Chains 400 and 6,000
  deep are refused at once. And an initialiser that gives a union's members 3,000, 6,000 and 12,000 times over, in two
  shapes (two unions given again and again; an array with a union an element): twice as many, under three times the
  steps (the second review's M4).
- Limits: 27 sources nested or chained 100,000 deep, each ending with "nested too deeply" or "too complicated"; and
  what must work: 20,000 `else if`, 20,000 cases, a list of 50,000, a constant of 1150 digits, a function of 40,000
  statements over 2,000 locals.
- Damaged input: 1,500 seeded rounds of sources cut, changed and spliced with pieces of the language; each must end
  with status 0 or 1 and nothing allocated. `test_cc1 DIR fuzz N [seed]` runs more; 630,000 rounds were run on the Mac
  under AddressSanitizer and UndefinedBehaviorSanitizer without a finding, 100,000 of them after the fix round,
  60,000 more after the second review's and 40,000 after the third's. (No
  sanitizer build is part of `make unittest`: such a 32-bit binary hangs in the Docker image, as the other tracks'
  tests note.)

**Where the host runs i386 programs (Docker; skipped with a message on the Mac): `tests/host/cc1/oracle.sh`, 84
checks.** GCC is the reference as `gcc -m32 -std=c99`, whose floating evaluation is the one cc1 has. Sources are
preprocessed by `gcc -E -P` until the toolchain's `cpp` is merged (the script says so in its last line):

- 25 programs of `tests/host/cc1/run/` (integers, control flow, pointers, structures, initialisers, 64-bit integers,
  floating point, variable arguments, bit-fields, the rest of the language twice over, small algorithms, the corners,
  the first review's reproductions in `review.c`, `fpwide.c` and `fpconst.c` for `FLT_EVAL_METHOD` 2, and the second
  review's five, `fpcmp.c`, `oldstyle.c`, `declarator.c`, `attrs.c`, `nan.c`, and the third's three, `blockfn.c`,
  `blockobj.c`, `tdname.c`), each compiled
  by cc1,
  assembled and linked by GCC, run, and compared in output and status with the same source built wholly by GCC.
- The mixing test (`tests/host/cc1/mix/`): 39 functions of every argument and result kind (each integer size, the three
  floating types, structures of 1 to 121 bytes, unions, bit-fields, variadic with structures, a callback, shared
  data, sizes and offsets compared) in one file, their callers in another, in all four pairings.
- cc1 compiled by itself: the first cc1 (GCC's) compiles `user/cc/cc1/*.c` into a second, linked with GCC's objects of
  `main.c`, `tcbuf.c`, `tcfile.c`; the second does, for some 300 sources (every `.c` under `user/` whose headers are in
  the tree, and the tests), exactly as the first: the very same bytes, or the same refusal (the seven with inline
  assembly), and GNU `as` takes everything written.
- Real code with tests of its own: libsurf's `string stdlib ctype time malloc strtod regex math getopt crc32 inflate
  deflate`, bc's `num parse vm lib` and all eight files of awk compiled by cc1, then the existing `test_libc`,
  `test_regex`, `test_strtod`, `test_libm`, `test_getopt`, `test_deflate`, `test_bc` and `test_awk` (92 programs against
  the system's awk) built by GCC and linked with cc1's objects: 809,007 checks of theirs pass. (awk's files reach
  `errno`, which libsurf declares as an `int` and glibc keeps per thread; for them the oracle spells it glibc's way.)
- Generated programs, 43 of them (`tests/host/cc1/gen.py`, by seed, the same program on every host): 12 of 40 objects
  each with random types and random initialisers (braces left out, designators nested, repeated and out of order,
  strings, sizes the initialiser gives), every object as a static one, an automatic one and an automatic one whose
  values are not constants; 12 of 40 structures each with random bit-fields and members, `packed` and `aligned` on
  the structure, on single members, among a pointer's qualifiers and on typedefs, their names now and then in doubled
  parentheses (sizes, offsets, alignments, where each field's bits are, what reads, `+=`, `++`, `--` and promotion
  give); 6 of 400 comparisons each between an integer and a floating expression of random shape (constants, objects,
  arithmetic, casts, signs, `?:`, commas, calls, assignments), at run time and folded; 6 of 40 functions each with a
  prototype and an old-style definition in either order, called before the definition, after it and through a
  pointer; 6 of 60 functions and arrays each declared again inside nested blocks, with a prototype or a size and
  without, before and after the definition, each then called with arguments only a prototype converts or measured
  with `sizeof`; one function of 20,000 statements over 600 locals. Each
  prints what GCC's prints. With the compiler as it was before the fix round each of the first four seeds of both
  kinds fails (prints something else, or is refused); 108 more runs with other seeds were made by hand against the
  fixed one, and after the second review's round 600 more: 150 seeds of each of the four kinds, 100 items each, all as
  GCC has them. No kept or generated program modifies an object twice without a sequence point (clang's
  `-Wunsequenced` over all of them: the table of `fpcmp.c` makes each comparison a statement for that reason).
- Markers: every program above again through `gcc -E` without `-P`: the same assembly byte for byte; and
  `mark/main.c`, which includes a header with a mistake: the messages name `inc.h:4`, `main.c:8` and `main.c:10`.

`make test-all` is not touched by this track (no kernel, library or program changes); it was run on the committed tree
as the brief asks.

## The first review, and what was done about it

An independent review ran its own differential tests against GCC and found five silent miscompilations or hangs and
several lesser faults. Each is fixed, with its reproduction (or its essence) in the tests so that it fails before
the fix: `run/review.c`, `test_cc1`'s tables, `expect/init.c` and `expect/packed.c`, and the generated programs.

| | Finding | What changed |
|---|---|---|
| 1 | `long` with `unsigned int` computed as signed | `c1_usual()` decides by whether the signed type holds every value of the unsigned one: `long` and `unsigned int` meet in `unsigned long` |
| 2 | an array of unknown size got the wrong length without inner braces or through a nested designator (zero-size statics, stores past an automatic) | the count follows the outermost array's index whatever depth the cursor is at; an index is bounded before it can overflow |
| 3 | bit-fields in a packed structure not where GCC puts them | packed: at the very next bit; width 0 still moves to its type's boundary and, at the end, the structure's end with it; a field is reached through the 1 to 5 bytes that hold it (3 and 5 in two parts), so nothing is refused |
| 4 | a later initialiser for a whole subobject or another union member did not replace the earlier ones | a piece "zeroes again" precedes it when anything earlier may lie there; unions remember which member was given |
| 5 | a declarator in parentheses hid a type's depth; checking was cubic (70 s for 3,000 typedefs) | the depth is set right when the parenthesised declarator's type is filled in; `check_type()` walks a type once from the inside out; a test counts steps |
| 6 | a flexible array member's braced initialiser was accepted and wrote past the object | refused in every form, static and automatic |
| 7 | `packed` on an enum and `aligned` on a typedef accepted and ignored | obeyed wherever GCC honours them for layout and cc1 can do it right (below), refused with the line everywhere else |
| 8 | `(s.c = 3)`, `s.c++`, `(0, s.c)`, `s.c += 1` promoted by the declared type | what yields a bit-field's value promotes by its width, as GCC has it |
| 9 | `int f(VOID)` with `typedef void VOID` refused | taken |
| 10 | `int f();` then `int f(float x) { }` accepted | refused, as C99 6.7.5.3p15 and GCC have it; a function called before any declaration is `int f()` for the rest of the file, so the same holds for it |
| 11 | (the integrator's decision) floating evaluation | `FLT_EVAL_METHOD` 2, as described under the decisions above |

After the round, from the first run of the real stages together (rt's corpus through cc1 on SurfOS): **`packed` and
`aligned` on a single member are obeyed**, and `aligned` on a typedef with them, where the first round had refused
them: `char c; int x __attribute__((packed));`, `int y __attribute__((aligned(8)));`, `typedef int T8
__attribute__((aligned(8)));`. The generated layout differential now writes structures with attributes on members,
on the structure and on typedefs, nested in one another, and prints sizes, offsets, alignments (by the offset after a
`char`) and bytes: 12 seeds in the oracle, 30 by hand, all as GCC has them at the first run. The 32 programs of rt's
corpus as it stands in its worktree, `struct_layout.c` among them, go through the cpp track's tool and cc1 on the Mac
(whether they then print what they should is rt's harness to say).

And from rt's note on constants (2026-11-26): a floating constant that is an operand already had the 80 bits of its
text, and hexadecimal constants were already read exactly with their suffixes; both now have tests (`run/fpconst.c`
against GCC, the table of written constants in `test_cc1`). The differential found one thing: a unary `+` was built as
a written cast and so rounded what was under it (`+0.1f == 0.1` was false, `+(x * y) / y` rounded the product); it is
now the value itself. The four programs of rt's corpus that failed with the first version, `float_wide`, `int_const`,
`initialisers` and `struct_layout` (tc/rt 09574cd9), preprocessed with rt's own headers (its `<float.h>` with the
hexadecimal limits), compiled by cc1, assembled and linked by the image's GCC and run, print exactly what rt's
`.expected` files hold; through the cpp track's tool on the Mac the four compile without a word.

The low ones: a pointer widens to 64 bits as a signed number; an enumerator that does not fit an `int` is refused;
`&a[3] - &a[1]`, `&x != 0`, `!&x`, `&x ? 1 : 2`, `&x && &y` and `_Bool b = &x` are constants for static storage (the
image's GCC itself refuses the last); `offsetof` with an index no object has, an initialiser index near 2^31, and
parameters or arguments of 2 GB structures are bounded with messages instead of overflowing (found under
UndefinedBehaviorSanitizer, and tested under it on the Mac); `volatile int v; v;` reads `v`.

What the review had not looked at, looked at once:

- **The reserve after memory runs out** does not wrap: the deepest unwinding tested takes 6 KB of its 128 KB (the
  test above), because once the lexer says the file has ended each level of the parser asks for one small object on
  its way out and the generator asks for nothing.
- **Input from the real `cpp`.** Its host tool, built from branch `tc/cpp` (84ba854d) outside this tree, was put in
  front of cc1 for every `.c` under `user/`: all 287 are preprocessed; the 280 that cc1 takes come out byte for byte as
  they do through `clang -E`, without a warning; the seven with inline assembly are refused at the right file and line
  (`include/surfos/math64.h:20` through its markers). In the tree the oracle does the same with `gcc -E` (above).
- **`inline` followed by a later `extern` declaration:** the function is written as a local symbol and `.globl` follows
  when the declaration is met (`expect/call.c`, run in `run/misc.c`). Only file-scope declarations count, as the
  standard says; nothing was found.
- **Very large functions:** 40,000 statements over 2,000 locals compile (4 MB of assembly) in `test_cc1`; a generated
  one of 20,000 statements runs the same as GCC's. Nothing was found.

Not changed, with the reason: a call's result is taken to have its type's precision, as the standard has a `return`
give it and as cc1's and `gcc -std=c99`'s functions do; a function GCC compiled without `-std=c99` (libsurf today) may
return a value with more, and `(double)f()` or `return f();` then passes it on unrounded, exactly as GCC's own
`-std=c99` code does with the same library. An assignment or an argument rounds it as always.

## The second review, and what was done about it

A second independent review, of the fix round itself, found four things that had to be fixed, two that should be, and
some nits; everything else it tried held. Each fix has a kept test, and the generated differential has the shape that
would have caught it: with the compiler as it was before this round, each of the twelve seeds of the two new kinds
that the oracle runs prints something else than GCC's.

| | Finding | What changed |
|---|---|---|
| M1 | an integer compared with a floating value that carries excess precision was rounded first (`f + 1.0f == i`, `i < 16777217.0f`, folded too) | GCC's rule, measured over 46 forms, and followed at run time and when folding: see "An integer compared with a floating value" above. `run/fpcmp.c`, `gen.py cmp` |
| M2 | a prototype with a `float` parameter and then an old-style definition: caller and callee disagreed; the reverse order was taken where GCC refuses it | as GCC: with the prototype in sight the definition's parameters arrive as it says (each must have the prototype's type or the promoted one, and there must be as many), and every call goes by the prototype; a prototype after an old-style definition must name the promoted types. `run/oldstyle.c`, `gen.py kr` |
| M3 | a bit-field of a typedef with `aligned` was laid out as if the attribute were not there | refused with its line, as `aligned` written on a bit-field is; a typedef that names the type's own alignment is taken (GCC lays it out as any other: measured) |
| M4 | initialisers that change a union's member took time in the square of their number (110 s for 80,000) | the records of which member each union was given are found through a table by offset that doubles as it fills, and a union met again updates its record instead of adding one: under a second for the same file; a step-counted test with both shapes |
| S1 | `int ((x));` was refused as "a type too complicated" (and before that round typed `char ((c))` as `int`) | a pair of parentheses directly inside another leaves a hole that is chained to the outer pair's and filled when that one is, instead of being filled with a copy of a hole. `run/declarator.c`: sizes of char, double, pointer, array and function forms at two to five levels |
| S2 | `packed` among a pointer's qualifiers packed the member | ignored there with a warning, as GCC ignores it; `aligned` there is that pointer type's alignment, as a typedef's would be (so a packed structure overrides it, an array of it is refused, and less than 4 is refused: all measured); `packed(2)` and an attribute after the name inside parentheses are refused, as GCC refuses them. `run/attrs.c`, and the layout generator writes them |
| N1 | a folded NaN was positive where the x87's is negative | both of GCC's signs: see "A NaN that a constant operation makes" above. `run/nan.c` |
| N2 | accepted where GCC errors | fixed: a declaration inside a function is now held against later ones of the same name in other blocks and at file scope (type and `static`); a function called without a declaration cannot be `static` later; `register void` as a parameter list |

Left as they are, with the reason. `int a[(1 ? 1 : 2.0) == 1 ? 3 : 4];` is taken by the image's GCC under the
oracle's flags too (measured: it is an error only with `-pedantic-errors`, "variably modified at file scope"), and
refusing it would need every folded integer to remember whether a floating operand made it: not done. `static int n = sizeof(char[&a[3] - &a[1]]);` is taken by cc1
and refused by GCC, which nevertheless takes `int b[&a[3] - &a[1]];` and `enum { E = &a[3] - &a[1] };`: cc1 treats
the three alike. `int f(void x);` is refused by cc1 and taken by GCC. `int f(a) int a; { } int f(); int f(int,
int);` is refused by cc1, which keeps the definition's list, and taken by GCC, which forgets it after `int f();`.

Where GCC 12 itself is odd cc1 stays as it is, and a later differential need not chase these: `!x` on a floating
expression with excess precision (GCC gives it a floating type; cc1 `int`, as C99 says); `{ .i = gi, .i.b = k }` (GCC
zeroes the rest of `.i`; cc1 keeps `gi`'s members, as clang does); `sizeof((x, s.bf))`; GCC's internal error on some
constant `?:` with mixed floating types (the generator gives both results one type); and a `static` function with a
prototype and then an old-style definition, `static double st(float, int); static double st(x, n) float x; int n; { }`,
which GCC 12 at `-O0` compiles with callers that pass a float and a body that reads a double (the same function
without `static` works): cc1 is consistent there, and the oracle's programs leave the form out.

The process-wide test counters (`c1_steps`, `c1_reserve_peak`) stay as they are, as the integrator said.

## The third review, and what was done about it

A narrow third review found the second round sound, and four older defects beside what that round had touched, all
in declarations:

| | Finding | What changed |
|---|---|---|
| 1 | `double k();` in a block lost the prototype of `k` that was in sight, so `k(1)` passed an `int` (wrong code) | a declaration with linkage inside a function (a function, an `extern` object) takes the composite of its type and that of the declaration of its name in sight, when that one has linkage too: in an enclosing block, in the same block or at file scope (C99 6.2.7p4), and has its linkage (6.2.2p4). `run/blockfn.c`, `gen.py scope` |
| 2 | `extern int a[];` in a block inside one with `extern int a[4];` forgot the size | the same rule: the composite type. `run/blockobj.c` |
| 3 | `extern int x; extern int x;` in one block was refused | taken (only what has no linkage is declared once a block, 6.7p3); `int x; extern int x;` and the reverse in one block are still refused, as GCC refuses them |
| 4 | `int (T);` with `T` a typedef's name was refused in a block, at file scope and as a member | where a declarator must name what it declares (an object, a function, a typedef, a member, an old-style parameter's declaration) a typedef's name after `(` is that name, declared anew; in a parameter declaration and a type name it stays a typedef name (6.7.5.3p11). `run/tdname.c` |

And the nits beside them: what a block said of a name the file has not declared is now kept as the composite of all
that was said, so `extern int a[];`, `a[3]` and `a[4]` in three functions is refused at the third; two declarations of
one object must be qualified alike, in blocks and at file scope (`extern const int x; int x;` is refused, as GCC
refuses it; none of SurfOS's 280 sources does it); and `extern int s;` in a block where the file's `static int s` is
hidden by a local `s` is refused, since it would be external (a function declared so is taken, as GCC takes it).

Measured and left: when the prototype is *not* in sight, hidden by a local object of the same name or said only in
a block that has ended, `double k(); k(1)` passes the `int` for GCC too (both print garbage; the call has no defined
meaning), so cc1 forms no composite there either, only checks that the types go together. The attribute at the start
of a parenthesised declarator and the `_Bool` parameter of an old-style definition stay as they were, as the
integrator said.

With the compiler as it was before this round each of the six `scope` seeds the oracle runs is refused; 150 seeds of
60 items were run by hand against the fixed one, all as GCC has them.

## The fourth round: sizes the assembler and the linker refuse, and the stack note

From the driver's review and the first build of all of SurfOS's programs with the toolchain (291 of 291 sources
through cc1 without an error or a warning; no fault of cc1's was found there).

**An object of static storage that no program has room for is refused by cc1, with its line.** Before, `char
a[0x7ffffff0] = { 1 };` went out as `.zero 2147483631` and the assembler said "a size cannot be 2147483631"; three
static arrays of that size got "section `.bss' would pass 1024 MB" three times; both without a source line and with
status 2. Now: "'a' is too large for a program: 2147483632 bytes, and a program's objects have 1020 MB in all", and,
when several fit singly and not together, "the file's objects are too large together for a program: with 'c' they
pass 1020 MB", at the object that passes it; status 1. The number is `MAX_STATIC` in `cc1.h`: `0x7fc00000 -
TC_LD_BASE`, the room between where the linker starts a SurfOS program (`TC_LD_BASE` in `tc.h`, 0x40000000) and its
`LD_USER_TOP` (`user/cc/ld/ldint.h`, 0x7fc00000). The assembler's own limit is `AS_SEC_MAX` (`user/cc/as/as.h`,
0x3fffffff bytes a section), which is the larger: so the assembler takes whatever cc1 lets through, and the linker
refuses only what does not fit beside the rest of the program, which one file cannot know. The three numbers are
written in three places and must change together; `cc1.h` says so where it defines its own. Counted: every object
with static storage a file defines (initialised, tentative, a function's static, a file-scope compound literal),
each at its alignment. Not counted: string literals and code, which the stages' own 1 GB bound on any output keeps
far below it, and objects only declared `extern`.

cc1 is stricter here than GCC 12, which says "size of array 'a' is too large" only past half the address space and
otherwise leaves the size to the assembler: a static object between 1020 MB and 2 GB is taken by GCC and refused by
cc1.

**Automatic objects and frames, looked at:** nothing to change. A function's objects are held to 1 GB together where
its frame is laid out (`c1_frame_alloc()`, "the function's objects are too large together"), parameters and the
arguments of a call likewise, so the frame's size and every offset from `%ebp` fit 32 bits with room to spare:
`char c[0x3ffffff0]` in a function gives `subl $1073741816,%esp` and `-1073741808(%ebp)`. Whether the stack holds such
a frame is the program's business. A kept source compiles one.

**Every file's assembly ends with `.section .note.GNU-stack,"",@progbits`**, the empty file's too, as GCC's does.
Checked first, with the assembler and the linker of `tc/integration` (9260283d) built as host tools: `as` takes the
line and makes an empty `PROGBITS` section of it; `ld` leaves it out, and a program linked from cc1's object with
the line is byte for byte the program linked without it. In the image GNU ld 2.40 said "missing .note.GNU-stack
section implies executable stack" of cc1's objects and made the stack `RWE`; now it says nothing and the stack is
`RW`. The oracle fails a program whose link draws that warning (with cc1 as it was, every one). All 13 kept `.s`
files and all 19 digests moved by this one line and were regenerated.

## For the integrator

- **tc.h:** nothing more is needed in `struct cc1_opts`. `-w` is `diag.quiet_warnings`; `-Wall` is `warn_all`.
- **The oracle's GCC is `-std=c99`** now, and rt's `float.h` says `FLT_EVAL_METHOD 2`: both follow the integrator's
  decision. Since the fix round cc1 also writes, all within the list: `andw`/`orw` and `andb`/`orb` on memory (packed
  bit-fields of three and five bytes), `andl $n,mem`, `orl %edx,mem`, `shrdl $n,%edx,%eax`, and `fldt` of a 12-byte
  constant.
- **The assembly list:** cc1 stays inside it. The forms the `as` track may want to check it has: `imull $n,%eax,%eax`;
  `pushl $n` and `pushl mem`; `jmp *.LCn(,%eax,4)`; `testb $32,%cl`; `shldl %cl,%eax,%edx`; `fucomp %st(0)`;
  `fstp %st(1)`; `fsub`/`fsubr`/`fdiv`/`fdivr %st(1),%st`; `fildll`/`fistpll`; `movl $sym+4,%eax`; `.zero` in `.bss`;
  `.local` then `.comm name,size,align`; symbols with a dot (`count.3`, a static in a function, as GCC names them);
  `.ascii` with `\ooo`, `\"` and `\\`; `.size f,.L1-f`; `.type x,@object`; `.section .rodata` without flags; `.balign`.
  cc1 writes no `.file` or `.ident`. Since the fourth round every file ends with `.section .note.GNU-stack,"",@progbits`,
  as GCC's does (see that round's section).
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
