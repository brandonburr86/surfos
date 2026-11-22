# The C toolchain, track cpp: the preprocessor

The account of `cpp`, for the review and the integrator. Brief: `2026-11-22-c-toolchain.md`. Branch `tc/cpp`, cut from the
foundation (9f54d1b9). The first round ended at c19d1639; an independent review of it found ten things, and "The
review's round" below says what became of each. The rest of the account is as the code is now.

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

About 2900 lines of C in the library and its main, 1500 in the test.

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
GCC's algorithm, nor clang's, and one idiom shows it.** They forbid a macro only while its replacement is still being read,
so a macro's name that a *later* scan makes is replaced again. Macro libraries build loops on that:

```c
#define EMPTY
#define DEFER(id) id EMPTY
#define OBSTRUCT(id) id DEFER(EMPTY)()
#define EXPAND(x) x
#define REPEAT_INDIRECT() REPEAT
#define REPEAT(n) n OBSTRUCT(REPEAT_INDIRECT)()(n)
EXPAND(REPEAT(1))       /* GCC 12.2 and clang: 1 REPEAT_INDIRECT ()()()(1). Here: 1 REPEAT()(1), REPEAT stays for good */
```

What can be shown: 6.10.3.4p2 forbids replacing a macro's name found "during this scan of the replacement list" and in
"any nested replacements", and says such a name, once not replaced, never is. The REPEAT above is in neither scan: it does
not exist until `REPEAT_INDIRECT ()` is replaced, which happens in a later scan (of EXPAND's argument), after the scan of
REPEAT's own list has ended. So the text does not say this REPEAT must stay, and both compilers measured, and by the
reviewer's word every production compiler, replace it. Prosser's algorithm, which the brief names, keeps it, because a
hide set goes with every token that came out of a replacement, whenever it is scanned. A program brought to SurfOS that
loops this way comes out wrong here, without a message (`REPEAT ( 3, M, ~ ) 3` for a counted loop that should write
`0 1 2 3`). The page says so now, and test_cpp pins the result, so that whoever changes it sees the line.

**There is a small change that gives their result, and it is not made**, as the review's round was told: it is the
integrator's to ask for. A name is marked for good at the moment it is met inside its own hide set (the standard's
"found during this scan": the mark replaces the hide set as the reason it stays), and when an argument has been fully
replaced on its own, its tokens' hide sets are dropped, since the replacements they came out of have ended. That is one
flag on a token and two places in macro.c, 8 lines. Tried outside the tree: it gives GCC's and clang's text for the
idiom above and for the counted loop, keeps all 14,853 checks of test_cpp and the 89,103 of its long run (the idiom's
pinned line apart), the kept sources (665 tokens of GCC's), all 430 files under `user/` against clang, and eight more
puzzles of mine made for it, against GCC and clang. What it has not had is a review, and it is not Prosser's algorithm
any more, which is what the brief asks for by name. The patch is `paint-on-encounter.patch` in the session's
scratchpad, beside the reviewer's folder.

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
(tc.h's rule). A source that cannot be read at all is trouble, status 2, as the other tools have it. A header that is not found is an error and the rest is still read, unlike GCC, which stops there: the next
missing header is worth knowing. A limit that is passed ends the run at once, since what would follow is garbage or never
ends. A macro defined again otherwise is a warning with the place of the first, as in GCC, and the new one counts; a
quote that is not closed on its line is an error where the text is read and nothing in a skipped group, in `#error`'s
text or in a `#pragma`; either way it is one token to the end of its line, as GCC and clang have it, so that the
apostrophe of `don't use this /* old way` opens no comment that would eat the lines after it. A `#` that makes a string ending in a lone backslash drops the backslash and says so: the
string would never close and would swallow what follows.

**A backslash with blanks before its newline joins the lines**, with a warning that names the line (but inside a comment,
where it changes nothing and would only be noise: the lexer says it when it comes by, not the pass that takes the
splices out). C99's letter has no such splice; the integrator decided it, since GCC and clang both do it and code with
blanks after a continuation compiles everywhere else, where here a macro would silently lose its second line. A
backslash that ends the file, with or without its newline, has no line to join: it goes, with a warning.

**Directives between a macro's arguments are obeyed** (the standard leaves it undefined; GCC obeys them too, measured),
which falls out of the one stream. A directive ends the search for the `(` after a macro's name, as in GCC. A macro
undefined while its call is being read is kept until the arena is next emptied, so the call never reads freed memory.

**A call lies in one file.** The `(` after a macro's name and the `)` of its arguments are not looked for past the end of
the file the name is in, also an included one. The standard's one stream of tokens would allow it, GCC does not
(measured), and GCC is right for people: a `(` forgotten in a header is said at the header's end, with the header's name,
instead of eating the program that includes it.

**Memory.** Names, macros and the open files are allocated one by one and freed when done with; tokens live in an arena
of 64 KB chunks that is emptied whenever no token is in flight, which at the top of a file is after every token, so a file
of any length costs one chunk. That holds after a macro's name that is not called, too: the `(` is looked for in the
text itself, quietly, and the text put back, so no token waits (the first round kept the token looked at, and a million
lines of a bare `f` were refused as one line). A directive's own tokens go again at its end (mark and release). What one
line and its macros may cost before the arena is emptied is bounded in units that are the same on every host (a token,
32 bytes of spelling, 2 nodes of a hide set or 16 steps through hide sets: a million), so the same source is refused or
taken everywhere: 30 lines of macros that double one another end with `macro expansion too large` and not with all the
memory there is. When an allocation fails the arena refuses everything after it, every loop sees that, and the run ends
with `out of memory` and status 2.

**No work grows faster than what the budget counts.** The first round's hide sets were lists, searched for every member:
3000 macros that each stand for the next cost the square of that, and the reviewer's 120 KB file ran 39 seconds without
a word. A hide set is now a tree over the names' numbers (the big-endian Patricia tree of Okasaki and Gill's "Fast
Mergeable Integer Maps", 1998): a name is found or added along one path, and two sets are joined or cut by walking both
once. A set has one shape, and a node is made once and found again through a table, so two sets with the same members
are the same pointer however they were made, and what two sets share is not walked at all: that is what keeps a hundred
tokens handed down through 400 macros from being walked 400 times each. Every node gone through is a step, charged to
the budget, so a line stops with its message after a bounded number of steps whatever it is made of. The same class
elsewhere: a `#line "name"` no longer looks through the names there are (it takes a new record unless the name is the
current one), a header's record is found through the table of names and not in a list, and that table doubles as it
fills. The steps are counted (`cpp_steps`, the same number on every host) and test_cpp holds bounds on them: the
reviewer's file now takes 312,951 steps where it took 18,042,005,000, in no time that can be measured. The price: a
node is six words where a list's link was two, and a chain of macros that each stand for the next ends at some 100,000
with the budget's message, where the lists went on (for hours, at that length's square).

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

**`-D` and `-U` take a name**, with its parameters for `-D`, and nothing else: they are read as lines of `#define` and
`#undef`, and a newline in the name would have been a directive of the caller's choosing. A value's newlines become
spaces and it is closed off with an empty comment, so one that ends in a backslash or opens a comment ends on its line.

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
| `test_cpp`: tables of sources against the bytes written, the standard's examples 3 to 7, `#if`'s arithmetic, every message and limit, include search, guards, markers, each finding of the review | `make unittest`, and on the Mac under ASan and UBSan | 14,853 checks |
| in it, as one check each: every pair of tokens side by side read back with the preprocessor's own lexer (4356 pairs); the hide sets' four operations against a model (200 runs of 300, and that equal sets are one pointer) | | |
| in it: bounds on counted steps for chains of macros, arguments handed down, 300,000 names, 200,000 `#line` names, 3000 headers | | 286,179; 493,685; 5,345,653; 1,166,891; 138,744 steps, under bounds of 1, 2, 10, 2.5 and 0.5 million. The first round took 94,864,861 for a tenth of the first and 1,111,980,500 for the second (measured), and by its lists' lengths 5 thousand million, 11 million and 135 million for the others |
| in it: every allocation of a run refused in turn, on four sources (145, 145, 99 and 104 allocations) | | status 2, the message, nothing left, each time |
| in it: text damaged at random, and text made of the preprocessor's pieces in no order | | 4000 + 4000 runs, each a check; `test_cpp long` 40000 + 40000 (89,103 checks), on the Mac under the sanitizers |
| `tool.py`: the program's options, standard input, `-o`, the statuses | `make unittest` | 21 checks |
| `oracle.py`: every `.c` and `.h` under `user/` against `gcc -E -P` (GCC 12.2), token for token | `make unittest` in Docker | 430 files, 2,074,640 tokens, 0 refused, 0 differ |
| `oracle.py`: `tests/host/cpp/kept/`, five sources made to be hard (rescanning puzzles, `__LINE__` over several lines, 108 `#if` expressions, tokens that meet), against GCC's text kept beside them; with a GCC, the kept text against it too | `make unittest`, with or without GCC | 665 tokens, none differ |
| the same over `kernel fs mm net driver shell lib boot arch include tests/host` and Mbed TLS, by hand, in the first round | Docker, once | 765 files: 642 the same (5,186,788 tokens), 100 refused by both (they need other folders), 23 differ, all through `__has_attribute` or `__has_builtin`, which GCC answers and SurfOS's cpp does not have |
| the first round's cpp against this one on 4000 random macro programs, by hand | the Mac, once | the same text, status and messages on all |
| the smoke block `echo tc-cpp`: a macro and `#ifdef` from standard input, `-D`, `-I`, a guarded header on FAT under its markers, errors with file and line, `-o` kept on error with no `.tmp` left, `-U`, a wrong option, `__DATE__` | `make test`, SurfOS in QEMU | 9 commands, 17 things expected |

The first round's account gave 27,123 checks for `test_cpp`. That number counted the 4356 pairs as 4356 checks behind one
comparison judged by the preprocessor's own lexer, and every damaged run twice; both are counted once now, which is why
the number is smaller with more in it.

`make unittest` in Docker, and `make test-all` through the suite lock, passed on the tree of the first round and again on
the tree of the review's round, both on 2026-11-22 (the account's own last lines were written after each): 559 smoke
checks and 51 of the Files test, at -O0 and at -O2.

Line coverage of the library under `test_cpp` is 98% (llvm-cov on the Mac), all of the hide sets' code; what is not reached is a few branches for an
allocation that fails in one particular place.

## Where the code comes from

Written from ISO C99 (5.1.1.2 the phases, 6.4 the tokens, 6.10 the directives, 6.10.3.5 the examples, 6.6 and 6.10.1 for
`#if`) and from the algorithm Dave Prosser wrote for the X3J11 committee, as it is told in public: a token's hide set,
`expand` and `subst`. No preprocessor's or compiler's source was opened. GCC was used as the brief says, as an oracle:
its output on sources, and `-dM` for its predefined names. Where this account says what GCC does, that was measured in
the Docker image (GCC 12.2); the one sentence about GCC's method, under hide sets, is from memory of its manual and was
not checked.
The hash of names is FNV-1a, the layout of the files follows `user/bc/`. The hide sets' trees are from Okasaki and Gill's
paper (ML Workshop, 1998), from its description of the structure; making each node once is hash-consing, as old as Lisp.

## The review's round

An independent review of 9f54d1b9..c19d1639 found no memory fault and no difference from clang in C99's macros, and these:

| # | Found | Now |
|---|---|---|
| 1 | A quote not closed on its line was one byte, so a `/*` after it opened a comment: in a skipped group, `#error` or `#pragma` that ate the lines after, silently | The rest of the line is the token (lex.c). The reviewer's four files are in test_cpp, and the shape that ate an `#elif` |
| 2 | Hide sets were quadratic and the budget did not count the work: 39 s without a message for 120 KB, 179 s before a message for 59 KB | Trees, each node once, and every step charged; names, `#line` names and headers found in a step. Bounds on counted steps in test_cpp. Both files: under 0.05 s; the first is now taken, the second refused at once, as before, for the 2.4 million tokens it makes |
| 3 | Backslash, blanks, newline was no splice, and nothing was said; a file ending in `\` wrote it through | Spliced with a warning, but in comments; the backslash that ends a file goes with a warning |
| 4 | `_Pragma` without `("...")` dropped the tokens it had looked at | They go back in front of the text; only the `_Pragma` is dropped, with the error |
| 5 | A main file that cannot be read was status 1 | 2 |
| 6 | A `-D` name with a newline ran a directive | A name, or refused with a message; `-U` likewise; a value ends on its line |
| 7 | The account said the standard allows both results for the deferred-recursion idiom; the page said nothing | Said as far as it can be shown (above), named in the page, pinned in test_cpp. The small change that would match GCC and clang is described above and not made |
| 8 | 1,200,000 lines of a bare `f` were refused as one line too large | The `(` is looked for in the text and the text put back: nothing waits, the arena is emptied. In test_cpp, with `f;` and with calls between |
| 9 | A `write()` of 0 reported a stale errno | Its own words (main.c) |
| 10 | 4356 of the checks were one comparison; the hand-checked puzzles were not in the suite | Counted once; the puzzles and the `#if` expressions are `tests/host/cpp/kept/`, with GCC's text kept |

Chosen and not asked for: the node table and the names' table grow; `cpp_setup()` and `cpp_teardown()` and the four set
operations are no longer static, for the test of the sets. One thing is now refused that was taken: more than some
100,000 macros that each stand for the next, on one line (the lists took that, in the time of its square).

## On the laptop

Nothing of this has run there. In QEMU: the smoke block above, at -O0 and -O2.
