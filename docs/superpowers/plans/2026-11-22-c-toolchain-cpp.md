# The C toolchain, track cpp: the preprocessor

The account of `cpp`, for the review and the integrator. Brief: `2026-11-22-c-toolchain.md`. Branch `tc/cpp`, cut from the
foundation (9f54d1b9).

## What was built

`cpp_run()` as `user/cc/tc.h` declares it, a library with no system call in it, and the program `cpp` over it.

| File | What |
|---|---|
| `user/cc/cpp/cpp.h` | what the files share: tokens, names, hide sets, macros, the open files, the limits |
| `user/cc/cpp/lex.c` | a file made ready in place (line splices out, `\r\n` a newline), the lexer of C99 6.4, and the rule for a space between two tokens written |
| `user/cc/cpp/cpp.c` | `cpp_run()`: the arena, the table of names, messages, the text written with its `# 12 "file"` markers, `_Pragma`, the predefined names and `-D`/`-U` |
| `user/cc/cpp/direct.c` | the files open inside one another, `#include` and where it looks, guards and `#pragma once`, `#if` and its family, `#line`, `#error`, `#pragma` |
| `user/cc/cpp/macro.c` | `#define`, `#undef`, and replacement: hide sets, arguments, `#`, `##`, the four names that change |
| `user/cc/cpp/expr.c` | the value of an `#if`: 64 bits, signed and unsigned |
| `user/cc/cpp/main.c` | the program: options, standard input, the clock, the output; the only file that opens anything |
| `rootfs/man/cpp.txt` | the page |
| `tests/host/test_cpp.c` | the host test (below) |
| `tests/host/cpp/oracle.py`, `tool.py` | every file under `user/` against `gcc -E -P`; the program's own options |
| `Makefile` | `USER_PROGS += cpp` and its block after wkit's line; `$(BUILD)/host/tc/cpp`, `test_cpp` and `unittest-tc-cpp` before the `unittest:` line |
| `tools/qemu-run.py` | one smoke block, marker `echo tc-cpp` |

About 2600 lines of C in the library and its main, 1260 in the test.

## How it works

A file is read whole through the caller's `struct tc_files` and made ready once, in place: every backslash-newline goes,
and the places are kept, so a token is always a run of bytes of the text and lines are still counted as the file has them.
`cpp_read_token()` (direct.c) hands out the text's tokens as one stream: a `#` line is obeyed there and never seen above,
a skipped group is passed over, an included file's tokens come where its line stood. The files open are a list, not calls
inside calls. `cpp_expand_next()` (macro.c) takes tokens from that stream, replaces a macro by putting its replacement
back in front of the stream and looking again, and returns what is not a macro. `cpp_run()` writes each token it gets.

## Decisions a reviewer would ask about

**Hide sets, as the brief asks: Prosser's algorithm.** Every token carries the set of macros it came out of. A name in its
own set is never replaced; a replacement's tokens get the name's set with the macro added, and for a macro with arguments
only what the name and the closing parenthesis share. This gives the standard's examples (6.10.3.5, all in the test) and
GCC's result on everything under `user/`, in the kernel and in Mbed TLS (5.2 million tokens compared, below). **It is not
GCC's algorithm, and one idiom shows it:** GCC forbids a macro only while its replacement is still being read, so a macro's
name that a *later* scan makes may be replaced again. Macro libraries use that for recursion:

```c
#define EMPTY
#define DEFER(id) id EMPTY
#define OBSTRUCT(id) id DEFER(EMPTY)()
#define EXPAND(x) x
#define REPEAT_INDIRECT() REPEAT
#define REPEAT(n) n OBSTRUCT(REPEAT_INDIRECT)()(n)
EXPAND(REPEAT(1))       /* GCC: REPEAT is replaced a second time. Here: 1 REPEAT()(1), REPEAT is hidden for good */
```

The standard's words (6.10.3.4p2) allow both; its committee's own algorithm is the one here. Nothing in SurfOS uses the
idiom. A program ported to SurfOS that does will come out differently, without a message: that is the price. Matching
GCC there means GCC's method, a macro forbidden only while its replacement is being read, and I would not write that
from what I remember of how GCC does it: the brief asks for the hide set and for no other compiler's source.

**Lines are the file's own.** A token is written on the line the file has it on, also after a line splice or a comment of
several lines (GCC keeps a spliced line together and pads below it; cc1's messages are better off with the real line). A
call's whole replacement stands on the line of the macro's name, with the arguments, so the lines written never go back.
`__LINE__` is GCC 12's: in a replacement list the line of the macro's name, in an argument the line it is written on
(measured, not read). Each file that is opened gets a name record of its own, so a header read twice is two texts whose
line 1 is not the same line. Near lines are reached with newlines (up to 8), others with a marker; `-P` writes neither
markers nor empty lines. The markers are `# 12 "file.c"` without GCC's flags, as the brief gives them; reading, `# 12
"file.c" 1 3` is taken too, so the output goes through `cpp` again unchanged (but for the first marker).

**A space where two tokens would otherwise join.** A token is written with one space if the source had white space before
it (indentation at a line's start is kept), and otherwise with a space only when the two would be read back as other
tokens: `cpp_need_space()`. The test writes every pair of the 52 punctuators and 14 other tokens side by side out of
macros, 4356 pairs, and reads each back with the lexer. The rule says yes a little too often and never too seldom: `a..b`
comes out `a. .b`, since `..` could be the start of `...`.

**The predefined names are the brief's and two more:** `__SIZE_TYPE__` as `unsigned int` and `__PTRDIFF_TYPE__` as `int`.
`user/include/stddef.h` says `typedef __SIZE_TYPE__ size_t;` and may not be edited for the compiler's sake; GCC predefines
both, so this is where they belong, and cc1 then sees plain types. Without them no program that includes a header
compiles. The integrator should say so in the brief. Never `__GNUC__`: `tc.h`'s `TC_PRINTF` is then empty, as it means.

**What is here beyond C99, and why.** `__has_include`, since `user/bin/nl.c` asks `#if defined(__has_include)` and gets
`regex.h` and its `-b p` that way: without it nl built by this toolchain would lose a feature silently. `#warning`,
because headers people bring use it and it costs six lines. `defined` made by a macro's replacement (`#define HAS_X
defined(X)`), which the standard leaves undefined and every compiler takes: the `#if` line is replaced a token at a
time, so the name after `defined` is still as written whichever way it came. `__has_include` reads the file to know it is
there (the files interface has only `load`).

**What a mistake costs.** An error is said with its file and line and the run goes on, status 1; the twentieth ends it
(tc.h's rule). A header that is not found is an error and the rest is still read, unlike GCC, which stops there: the next
missing header is worth knowing. A limit that is passed ends the run at once, since what would follow is garbage or never
ends. A macro defined again otherwise is a warning with the place of the first, as in GCC, and the new one counts; a
quote that is not closed on its line is an error where the text is read and nothing in a skipped group, in `#error`'s
text or in a `#pragma`. A `#` that makes a string ending in a lone backslash drops the backslash and says so: the
string would never close and would swallow what follows.

**Directives between a macro's arguments are obeyed** (the standard leaves it undefined; GCC obeys them too, measured),
which falls out of the one stream. A directive ends the search for the `(` after a macro's name, as in GCC. A macro
undefined while its call is being read is kept until the arena is next emptied, so the call never reads freed memory.

**A call lies in one file.** The `(` after a macro's name and the `)` of its arguments are not looked for past the end of
the file the name is in, also an included one. The standard's one stream of tokens would allow it, GCC does not
(measured), and GCC is right for people: a `(` forgotten in a header is said at the header's end, with the header's name,
instead of eating the program that includes it.

**Memory.** Names, macros and the open files are allocated one by one and freed when done with; tokens live in an arena
of 64 KB chunks that is emptied whenever no token is in flight, which at the top of a file is after every token, so a file
of any length costs one chunk. A directive's own tokens go again at its end (mark and release). What one line and its
macros may make before the arena is emptied is bounded in units that are the same on every host (a token, a member of a
hide set, 32 bytes of spelling: a million), so the same source is refused or taken everywhere: 30 lines of macros that
double one another end with `macro expansion too large` and not with all the memory there is. When an allocation fails
the arena refuses everything after it, every loop sees that, and the run ends with `out of memory` and status 2.

**Recursion.** Two places call themselves by what the input says: an argument's own replacement (a call inside an argument
inside an argument) and the parser of `#if`. Both count and stop at 200 with a message. Rescanning, the files open,
arguments' parentheses and conditionals are loops or counters.

**64 bits without a library.** A program of SurfOS links no libgcc, and rt's `libcc.a` is another track's. `#if` does its
arithmetic on `unsigned long long` and looks at the sign itself, and divides a bit at a time (`divide()` in expr.c), so
nothing overflows in C's sense, nothing depends on the host's `long` or on how it shifts a negative number, and `cpp`
links today. Checked against GCC on 108 expressions, the edges of 64 bits among them.

**`#include` looks beside the file that asks**, then in `-I`, then in the system folders, as tc.h says; not in the folders
of the files that included that one. A guarded header (its whole text inside `#ifndef X ... #endif`, nothing but white
space and comments outside, no `#else` at that level) is remembered with X and not read again while X is defined;
`#pragma once` likewise. A path is its text: `a/../x.h`, or another case on FAT, is another file. For a guard that costs
a read; for `#pragma once` it reads the file twice, and the page says so.

**The program.** `-o` goes through `user/bin/saveutil.h` (the file is replaced only when the run had no error, and never
half-written); standard output gets the text also when there were errors, as GCC's does. `<x>` is looked for in
`/initrd/include`, or in the folder `SURFCC_INCLUDE` names (the brief has `SURFCC_LIB` for the libraries; this is its
twin, and lets the host tool use a sysroot). `__DATE__` and `__TIME__` come from the kernel's clock through `time()`.

**`#line 2147483647`** is taken, as C99 asks, and the count stays there: an `int` never overflows.

## What is not there

- **Trigraphs.** `??=` is three characters (the page says so; GCC's default too).
- **GNU's forms:** `#include_next`, `#ident`, `#assert`, named variable arguments (`args...`), `, ## __VA_ARGS__`,
  `__COUNTER__`, `__INCLUDE_LEVEL__`, `__BASE_FILE__`, `__TIMESTAMP__`, `__has_attribute`, `__has_builtin`, `__VA_OPT__`,
  binary constants in `#if`, `$` in names, `\e`. Nothing under `user/` uses one. Each is an error with its line (an unknown
  directive, a parameter list that does not end as it must) or simply a name that is not defined; none is passed over
  in a way that changes what a program means, but for the feature tests, which answer "not there", truthfully.
- **Universal character names** in identifiers, and bytes over 127 as letters: such a byte is a token of its own and goes
  through unchanged (strings and comments hold any bytes).
- **An assembler's mode.** `crt0.S` goes through as it is (checked: its text comes out right). A `.S` with `#` comments or
  lone apostrophes in live text would not; GCC has `-x assembler-with-cpp` for that. The driver should pass
  `__ASSEMBLER__` in `defines` for a `.S`, as GCC defines it: the kernel's headers under `include/` test it.
- **`-M`, `-include`, `-nostdinc`, `-dM`:** not in the brief.
- **`cpp_opts` needs no new field.**

## For the integrator

- `rootfs/man/cpp.txt` has no SEE ALSO: `tests/test_man.py` wants every name there to have a page, and `cc` and `make` have
  none on this branch. Add `SEE ALSO` / `    cc, make` at its end when they do.
- `tcbuf.c` and `tcfile.c` are built by this track's block into objects of its own (`$(BUILD)/user/tc-cpp/`), since nothing
  else builds them yet; the host tool and test compile them from source. No shared rule, so no clash at the merge.
- The host tool is built without `-m32` and with `tests/host/cli/cli_host.h`, as the command-line tools' host builds are,
  for `saveutil.h`. `test_cpp` is built with `$(HOSTFLAGS)` (so at `-m32` in Docker) and `-std=c99 -pedantic-errors`: the
  library is ISO C99 and nothing else, on a 32-bit and a 64-bit host with the same expected bytes.
- `make unittest` now needs GCC for the oracle to mean anything; where `gcc` is another compiler it says so and passes.

## Tests

| What | Where | Count |
|---|---|---|
| `test_cpp`: tables of sources against the bytes written, the standard's examples 3 to 7, `#if`'s arithmetic, every message and limit, include search, guards, markers | `make unittest`, and on the Mac under ASan and UBSan | 27123 checks |
| of which: every pair of tokens side by side read back | | 4356 pairs |
| of which: every allocation of a run refused in turn, on four sources (142, 142, 98 and 103 allocations) | | status 2, the message, nothing left, each time |
| of which: text damaged at random, and text made of the preprocessor's pieces in no order | | 4000 + 4000 runs; `test_cpp long` 40000 + 40000, on the Mac under the sanitizers |
| `tool.py`: the program's options, standard input, `-o`, the statuses | `make unittest` | 20 checks |
| `oracle.py`: every `.c` and `.h` under `user/` against `gcc -E -P` (GCC 12.2), token for token | `make unittest` in Docker | 430 files, 2,070,672 tokens, 0 refused, 0 differ |
| the same over `kernel fs mm net driver shell lib boot arch include tests/host` and Mbed TLS, by hand | Docker, once | 765 files: 642 the same (5,186,788 tokens), 100 refused by both (they need other folders), 23 differ, all through `__has_attribute` or `__has_builtin`, which GCC answers and SurfOS's cpp does not have |
| recursion puzzles, `__LINE__` over several lines, `#line`, 108 `#if` expressions against GCC, by hand | Docker, once | the same but for the idiom above, `#pragma GCC poison` (GCC keeps it to itself) and a marker with flag 2 outside an include (GCC refuses it) |
| the smoke block `echo tc-cpp`: a macro and `#ifdef` from standard input, `-D`, `-I`, a guarded header on FAT under its markers, errors with file and line, `-o` kept on error with no `.tmp` left, `-U`, a wrong option, `__DATE__` | `make test`, SurfOS in QEMU | 9 commands, 17 things expected |

`make unittest` in Docker, and `make test-all` through the suite lock, passed on the tree of these commits on 2026-11-22
(the account's own last lines were written after): 559 smoke checks and 51 of the Files test, at -O0 and at -O2.

Line coverage of the library under `test_cpp` is 98% (llvm-cov on the Mac); what is not reached is a few branches for an
allocation that fails in one particular place.

## Where the code comes from

Written from ISO C99 (5.1.1.2 the phases, 6.4 the tokens, 6.10 the directives, 6.10.3.5 the examples, 6.6 and 6.10.1 for
`#if`) and from the algorithm Dave Prosser wrote for the X3J11 committee, as it is told in public: a token's hide set,
`expand` and `subst`. No preprocessor's or compiler's source was opened. GCC was used as the brief says, as an oracle:
its output on sources, and `-dM` for its predefined names. Where this account says what GCC does, that was measured in
the Docker image (GCC 12.2); the one sentence about GCC's method, under hide sets, is from memory of its manual and was
not checked.
The hash of names is FNV-1a, the layout of the files follows `user/bc/`.

## On the laptop

Nothing of this has run there. In QEMU: the smoke block above, at -O0 and -O2.
