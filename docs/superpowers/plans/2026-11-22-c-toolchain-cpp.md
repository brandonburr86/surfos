# The C toolchain, track cpp: the preprocessor

The account of `cpp`, for the review and the integrator. Brief: `2026-11-22-c-toolchain.md`. Branch `tc/cpp`, cut from the
foundation (9f54d1b9). The first round ended at c19d1639; an independent review of it found ten things, and "The
review's round" below says what became of each (84ba854d). A second review of that round found four more and judged
the change the first had been told of and not made; the integrator added a mode for assembly. "The second round"
says what became of each. A third review (of 84ba854d..5ed0b810) found one fault in the assembler's mode that had to
go and five things besides: "The third round". A fourth, narrow review (of 5ed0b810..fdf7bf13) found no wrong output
in C, no crash, leak or hang, and four things to mend, two in assembly and two in what the run's budget counts: "The
fourth round" at the end. The rest of the account is as the code is now.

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

About 3100 lines of C in the library and its main, 1850 in the test.

## How it works

A file is read whole through the caller's `struct tc_files` and made ready once, in place: every backslash-newline goes,
and the places are kept, so a token is always a run of bytes of the text and lines are still counted as the file has them.
`cpp_read_token()` (direct.c) hands out the text's tokens as one stream: a `#` line is obeyed there and never seen above,
a skipped group is passed over, an included file's tokens come where its line stood. The files open are a list, not calls
inside calls. `cpp_expand_next()` (macro.c) takes tokens from that stream, replaces a macro by putting its replacement
back in front of the stream and looking again, and returns what is not a macro. `cpp_run()` writes each token it gets.

## Decisions a reviewer would ask about

**Hide sets, from Prosser's algorithm, and at one point as GCC and clang have it.** Every token carries the set of
macros it came out of. A replacement's tokens get the name's set with the macro added, and for a macro with arguments
only what the name and the closing parenthesis share; a name met in its own set is not replaced. That gives the
standard's examples (6.10.3.5, all in the test).

Where the standard's text is open, the toolchain's rule is to do as GCC and clang do (the integrator's decision in the
second round), and it is open here: 6.10.3.4p2 forbids replacing a macro's name found "during this scan of the
replacement list" and in "any nested replacements", and says such a name, once not replaced, never is. With hide sets
kept for good, as Prosser has them, a name is also refused that was never found during such a scan: one that a *later*
scan makes out of tokens that once came out of the macro. Macro libraries build loops on exactly that name:

```c
#define EMPTY
#define DEFER(id) id EMPTY
#define OBSTRUCT(id) id DEFER(EMPTY)()
#define EXPAND(x) x
#define REPEAT_INDIRECT() REPEAT
#define REPEAT(n) n OBSTRUCT(REPEAT_INDIRECT)()(n)
EXPAND(REPEAT(1))       /* GCC 12.2, clang and now cpp: 1 REPEAT_INDIRECT ()()()(1). Round 1 and 2: 1 REPEAT()(1) */
```

So now: the token that is met inside its own hide set is marked (`noexp`), and the mark is what lasts; when an argument
has been replaced on its own, that scan is over and its tokens' hide sets are dropped. `##` and the mark, the two
corrections the second review found my first sketch lacked: a real paste makes a new name, which carries no mark
(`#define foo foo`, then a two-level paste of `foo` and `_impl`, must find `foo_impl`), and a paste with an empty left
side leaves the right side as it was, mark and all (`SELF + 1`, not `SELF + 1 + 1`). It is one flag on a token and four
places in macro.c. What holds it to GCC and clang: the idioms in test_cpp (a counted loop and a while loop of my own
writing, one turn a scan, with clang's text as the expectation); `tests/host/cpp/puzzles.py`, 772 generated programs
of macros that name themselves and each other, with deferred calls, `#` and `##`, against clang's kept text (25,796
tokens; the code of the first review's round, 84ba854d, differs on 39 of them, and this change without its two paste
lines on 6); the second reviewer's own 559 kept puzzles, run once by hand (all the same as
clang); and everything that held before (the 430 files, the kept GCC texts).

**A call that begins inside a replacement and ends after it** (the third round). `#define A ID( B` leaves a call open,
and the text behind supplies its `)`. By then A's replacement is over, and GCC and clang replace A again inside that
argument; hide sets kept as Prosser has them do not, since B still carries A. So when a call's arguments have been
collected, each of their tokens keeps of its hide set only what the closing parenthesis has too (the replacements that
are still being read are exactly those the `)` came out of or lies behind), and before that a macro's name found in its
own set is marked, which is what the scan would have done on its way through. Twelve lines in `arguments()`. The
reviewer's three programs give clang's and GCC's text, and puzzles.py has a kind of program for it (below).

**Lines are the file's own.** A token is written on the line the file has it on, also after a line splice or a comment of
several lines (GCC keeps a spliced line together and pads below it; cc1's messages are better off with the real line). A
call's whole replacement stands on the line of the macro's name, with the arguments, so the lines written never go back.
`__LINE__` is GCC 12's: in a replacement list the line of the macro's name, in an argument the line it is written on
(measured, not read). Each file that is opened gets a name record of its own, so a header read twice is two texts whose
line 1 is not the same line. Near lines are reached with newlines (up to 8), others with a marker; `-P` writes neither
markers nor empty lines. The markers are `# 12 "file.c"` without GCC's flags, as the brief gives them; reading, `# 12
"file.c" 1 3` is taken too, so the output goes through `cpp` again with every token on the same line of the same file. The bytes
are the same but for the first marker and for empty lines straight after a marker, which the second pass writes as
the marker's number (`# 1 "f.c"`, an empty line and `x` come out as `# 2 "f.c"` and `x`; a third pass changes
nothing more). A `#line`
always writes a marker, also when it names the line the text stands at; a `_Pragma` in the middle of a line cuts the
line in two, each half under a marker that says it is that line (both as GCC writes them; the third round).

That is C. **In assembly a line is a statement**, and the assembler ends it at the newline, so there the lines written
are the lines the preprocessor reads: a line with its splices, its comments of several lines and the arguments of its
calls is written as one, at the line it began on, and the count is put right before the next (empty lines, or a
marker), as GCC and clang do for every language. (When what began the line came to nothing and the first token
written stood lines below, `#define E(a,b)` and `E(1,` / `2) movl $1, %eax`, it is still the line it began on, which
is GCC's line; clang writes that statement at its first token's line. Since the fourth round; before, cpp did as
clang.) `cpp_read_token()` notes each line's end that it reads on a plain read
(not those inside a call's arguments, nor those looked past for a `(` that is not there: that look puts the text back
as it found it), and `emit()` starts a line of assembly only after one. Whether the same split of lines could change
what a C program means was asked: it cannot. After the preprocessor a newline is white space to C (5.1.1.2, phase 7);
the lines that are not, those that begin with `#`, are written whole by `emit_line()` and never come out of tokens (a
`#` token that would stand first on a line gets a space); and no token is ever cut, a string with a splice inside it
included, which is one token on the line it begins on.

**No `#` first on a line of the output but the preprocessor's own.** Whoever reads the text (cc1, as) takes a line that
begins with `#` for a marker or a directive. A token `#` that is no directive can come to stand first on a line (after
a splice, since lines are the file's own; out of a macro), and so can `%:`, which is the same token: it is written
with a space before it. The only lines that begin with `#` are the markers, `#pragma` lines and, in assembly, comments
that went through whole.

**White space stays where what stood in it came to nothing** (6.10.3.2p2 keeps one space where an argument's tokens
were separated): after an empty macro, and since the second round after an empty argument too, the next token carries
the space. `#` of `a p+b` with `p` empty is `"a +b"`, as clang has it; the cases in test_cpp are clang's text. Since the
third round also when the empty thing was the last of its replacement (`#define F(q) a q`, and `F()+` made a string of:
`"a +"`), or a `##` of two empty arguments: `substitute()` says that its replacement ended so, and the token after the
call carries the space, be it waiting in the stream or still in the file (`struct stream`'s `space`). clang and GCC
agree on all of those. They differ where the empty thing comes first in its replacement or the space would end an
argument (`-F()` with `#define F(q) q b` is `"-b"` for clang and `"- b"` for GCC; `F(F())c` is `"a ac"` and `"a a c"`):
there cpp is clang's, as it was.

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
backslash that ends the file, with or without its newline, has no line to join: it goes, with a warning (one warning,
also when blanks follow it, and none when it lies in a comment that never closes).

**Assembly** (`cpp_opts.assembler`, the integrator's field of 11/25/26; `-x assembler-with-cpp` in the program, GCC's
spelling, so that what calls GCC's cpp can call this one). A line that begins with `#` and is followed by none of the
thirteen directives' names is the assembler's comment: it goes through from its `#` on, as it is, nothing in it looked
at, replaced or said, and in a group that is left out it is left out. A quote need not close on its line (no message;
it still takes the rest of its line, so nothing after it opens a comment). `__ASSEMBLER__` is 1. All else is as for C.
Three things to know, all in the page. A comment that would read as a marker of this file's own to the assembler
(`# 5 "x"`: its first word is a number) is written `## 5 "x"`: still a comment, never a marker, and the only byte
ever added to such a line. A comment whose first word is a directive's name is the directive, as in GCC (`# error
handling` is an `#error`). And only a `#` that begins its line is a comment to cpp: after one further along a line
the text is read as tokens (GCC's way too), where an unclosed quote is harmless but a `/*` opens a comment. `//` is cut
out in this mode as in C: GCC's mode and clang's do (both measured), people write it in `.S` files for that reason,
and i386 assembly has no use for `//`. **Where this is not GCC's mode** (GCC 12.2, measured): GCC writes a comment
whose first word is a number through as it stands, `# 5 "x.s"` and all, so its assembler reads the line as a marker,
and it keeps a comment's indentation; here such a comment gets its second `#` and every comment starts at its `#`.
GNU `as --32` takes the `##` lines (asm.py in Docker). `tests/host/cpp/asm.py` puts libsurf's `.S` files and a mixed file through the mode and
assembles what comes out; where the host's compiler has such a mode, the object must be the same bytes as through it.
Since the third round: a statement is one line (above, under lines). A `/*` on a comment's line opens nothing, since
the line is not looked into: `# /* c */ if 0` is a comment and no `#if`, which the page now says in those words. In a
macro with parameters a `#` that no parameter follows is no error but the assembler's own (`#define LOAD(x) movl x,
%eax # load it`); before a parameter it makes a string, in GCC and in clang (measured: `.ascii #x` gives `.ascii
"hello"`), and here. A `##` whose sides make no token of C's is no error either and writes them side by side, whatever
the rule for spaces between tokens would say (a flag on the right-hand token; a string made of them has no space
either): `%eax`, `$1`, `.L1`, `-1`, `foo:`. A comment's line between the arguments of a call is an error and is left
out: it can be neither an argument nor a line in the middle of a statement. (GCC takes its words for arguments, "macro
F passed 3 arguments, but takes just 2"; clang says the call does not end. Both measured.) After the `#`, `\r`, `\f`
and `\v` are blanks as space and tab are, for the directive's name and for the number that gets a second `#`.
Since the fourth round: every `#pragma` and `_Pragma` is dropped in assembly, as GCC's mode drops them (`#pragma once`
is obeyed first). One written between the arguments of a call was put out there and then and cut the statement. GCC
itself still ends the line at a `_Pragma` (`movl $1, _Pragma("x") %eax` is two lines there); cpp keeps the statement
whole. clang keeps pragmas in this mode and refuses one between arguments. And the flag that lets the right side of a
failed `##` stand close to its left side goes when the left side comes to nothing in the next scan (`P(E,%)eax` with
`E` empty was `movl%eax`: the `%` was glued to whatever stood before), and never applies where the two would open a
comment: `/ ## *` is written `/ *` and `/ ## /` `/ /`, as GCC and clang write them.

**The whole run is bounded, not only a line** (the third round). A line's budget (a million) is given back when the
line is done, so a text of many lines, each inside it, could run as long as it liked, and so could files that include
one another: three texts in the review ran for minutes or without end. Now there are two limits more, each with its
message and status 1. `CPP_FILES_MAX`, 100,000: the files a run opens, counting each opening (`__has_include`'s too).
`CPP_RUN_BUDGET`, 100 million: everything the lines spent, never given back, and one for every 32 bytes of a file
opened. Measured in the third round over the 435 sources the oracle reads (430 under `user/` and the 5 kept ones):
the most a run cost was 127,208 (`user/undertow/transport.c`, which also opens the most files, 109), so the files'
limit is 917 times the largest. What the texts cost in time, on the Mac at -O2: the doubling macros end at their
118th line after 2.7 s (before: 19.5 ms a line, for as many lines as there are), the files that include one another
thirty times each at the 100,000th opening after 1.1 s (before: 30 to the 7th).

**What the run's budget counts** (the fourth round: the review showed text that cost little and took a minute, and
text that cost little and took a GB). The budget is to mean two things: a run that ends at it took seconds, and it
held some hundreds of MB at most. So everything read costs what a token costs, and everything kept costs by its
size:

| What | Costs the run |
|---|---|
| a token made (as before); a token passed over in a group `#if` leaves out; a line's end; a directive | 1 |
| a lookup's steps along its chain past the first 8 (the third round) | 1 each |
| a new name, kept to the run's end; a new record of a file's name (`#line "x"`, a file opened) | 32, and 1 for every 2 bytes of it |
| the text written | 1 for every 2 bytes |
| a file opened | 1 for every 32 bytes, times the files open when it is opened (its text is held under all of them) |
| a place where `\` joined two lines, kept while the file is open | 4 |

An unknown character (`@`, `$`, a byte over 127) no longer asks every punctuator whether it begins there. The limits
themselves are as they were, by the integrator's decision. What SurfOS's own sources cost now: the largest is
`user/undertow/transport.c` at 674,480 (it was 127,208: names 32 each, 106,000 for the 212 KB it writes, its headers'
bytes counted by their depth, its lines), so the budget is 148 times the largest; the 435 together cost 17,361,257.

What a run takes at most, measured on texts made to be the worst of each kind, all ending at the budget with its
message and status 1 (the Mac, -O2; the time is the guard's, which looks twice a second; the memory is the most
bytes allocated at once, counted in `tc_malloc`'s callers by a build made for it):

| Text | Before (fdf7bf13) | Now |
|---|---|---|
| 16 MB of `@` in a skipped group, included 400 times (the review's, and its time) | 60.7 s | 1.1 s, 16 MB |
| names made by `##`, 4680 a line (the review's) | 4.8 s, 796 MB resident | 1.1 s, 180 MB |
| `#line` with two names in turn (the review's) | 6.4 s, 443 MB resident | 0.6 s, 44 MB |
| a string of 1 MB written 1200 times (the review's) | status 2 at the buffer's 1 GB | 0.6 s, 259 MB (200 MB written) |
| 16 MB files inside one another | 1.6 s, 1138 MB resident, ended by the 64 | 1.1 s, 320 MB |
| 16 MB of empty lines; of `#` lines; of `\` and newline; of `f` lines, `f` a macro with arguments | 19.5 s; 52 s; 8.5 s; 3.7 s | 1.1 s; 3.7 s; 0.6 s; 1.1 s (16 to 80 MB) |
| 16 MB of `/**/` | 4.8 s | 4.8 s, 16 MB |
| the third round's three: doubling macros, files thirty times each, names on one chain | 2.7 s, 1.1 s, 0.6 s | the same; 48, 4 and 9 MB |

So: seconds, and 320 MB at most, of which the largest are the text of files open inside one another, the text
written and its buffer, and names. Resident memory on the Mac runs higher than what is allocated at once (381 MB for
the doubling macros, whose allocations never pass 48 MB): the system's allocator keeps what was freed. Not counted,
because it only grows with the text given and not from a few lines: a macro's replacement list (40 bytes a token) and
the names a text itself writes beyond their 32.

Looking a name up was called "a step or two" in this account; it is, unless the names are chosen. FNV-1a is public
and has no key, and 20,000 seven-letter names whose low 15 bits are zero fall on one chain however the table grows:
15 s for 800,000 lookups. Of the two ways offered I took the charge, not a balanced tree: a lookup's steps along its
chain past the first eight (`CPP_CHAIN_FREE`) are charged to the run's budget, one each. Why: a tree in every chain is
some eighty lines on the path every identifier takes, to make fast an input that no honest text is; the charge is six
lines, costs an honest run nothing (at two names a chain, a chain of nine is one in thousands, and such a lookup costs
one), and ends the hostile text with a message after 0.6 s. The 20,000 names now stop at the 14,111th line of a file
that writes each once (the 14,151st before a new name cost 32), after 100 million steps (in test_cpp, with the names made there; 2000 such names are a program
still). What the charge does not give is speed for such a text short of the limit: at most 100 million steps, under a
second.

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
spaces. **A value is the value as given**: each option is read as a text of its own (line n of `<command-line>` for the
n-th), and nothing is put after it. The first round's fix closed a value off with `/**/`, which made `//` of a value
ending in `/` and lost it (`-DP=/usr/lib/`); with a text of its own nothing needs closing off: a value that opens a
comment or a quote is said (`unterminated comment`, at its own option) and ends with its text, and one that ends in a
backslash keeps it, as clang does (in an option's text the last backslash is not a splice).

**The program.** `-o` goes through `user/bin/saveutil.h` (the file is replaced only when the run had no error, and never
half-written); standard output gets the text also when there were errors, as GCC's does. `<x>` is looked for in
`/initrd/include`, or in the folder `SURFCC_INCLUDE` names (the brief has `SURFCC_LIB` for the libraries; this is its
twin, and lets the host tool use a sysroot). `__DATE__` and `__TIME__` come from the kernel's clock through `time()`.

**`#line 2147483647`** is taken, as C99 asks, and the count stays there: an `int` never overflows.

**A `#line` that names a file gets a record of its own** unless it names the current one (so that no name is looked for
among the others). What that changed in the first review's round, and the second review noticed: a `#line` that returns
to an earlier name with no token written in between is now followed by a marker where the first round wrote newlines
(`a` / `#line 2 "b.c"` / `#line 3 "m1.c"` / `c` writes `# 3 "m1.c"` before `c`). Both are right.

## What is not there

- **Trigraphs.** `??=` is three characters (the page says so; GCC's default too).
- **GNU's forms:** `#include_next`, `#ident`, `#assert`, named variable arguments (`args...`), `, ## __VA_ARGS__`,
  `__COUNTER__`, `__INCLUDE_LEVEL__`, `__BASE_FILE__`, `__TIMESTAMP__`, `__has_attribute`, `__has_builtin`, `__VA_OPT__`,
  binary constants in `#if`, `$` in names, `\e`. Nothing under `user/` uses one. Each is an error with its line (an unknown
  directive, a parameter list that does not end as it must) or simply a name that is not defined; none is passed over
  in a way that changes what a program means, but for the feature tests, which answer "not there", truthfully.
- **Universal character names** in identifiers, and bytes over 127 as letters: such a byte is a token of its own and goes
  through unchanged (strings and comments hold any bytes).
- **A comment after a `#` further along a line of assembly** is not known as one: see "Assembly" above.
- **Macro libraries that count by repeating themselves can pass the limits**, which stay as they are by the
  integrator's decision in the fourth round (a line a million, a run 100 million). The review measured it with
  Boost.Preprocessor on fdf7bf13: one line `BOOST_PP_REPEAT(92, DECL, x)` with `BOOST_PP_ADD` in `DECL` is refused
  by the line's limit, and 185 lines of `BOOST_PP_REPEAT(50, ...)` by the run's, where clang and GCC take both in 2 s.
  (Boost is not on this machine: the two measures are the review's. With a new name at 32 the second comes
  sooner now, if those lines make names.) The page says so.
- **Known in assembly and left**, as decided: a line of `#` alone goes through; `%:` at a line's start is always a
  directive, never a comment. And in C the lines after line 2147483647 are written as one line.
- **A call that both compilers call unterminated** and cpp replaces: the third review saw such programs and asked for
  no change, and none was made. None of the 1900 programs puzzles.py makes is one (clang takes every program cpp
  takes).
- **`-M`, `-include`, `-nostdinc`, `-dM`:** not in the brief.
- **`cpp_opts` needed no new field from this track**; `assembler` is the integrator's.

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
| `test_cpp`: tables of sources against the bytes written, the standard's examples 3 to 7, `#if`'s arithmetic, every message and limit, include search, guards, markers, assembly, each finding of the three reviews | `make unittest`, and on the Mac under ASan and UBSan | 15,114 checks |
| in it, as one check each: every pair of tokens side by side read back with the preprocessor's own lexer (4356 pairs); the hide sets' four operations against a model (200 runs of 300, and that equal sets are one pointer) | | |
| in it: steps through hide sets are charged (walks that make nothing lower the budget by the steps, and end at it) | | fails with the charge taken out (tried) |
| in it: bounds on counted steps for chains of macros, arguments handed down, 300,000 names, 200,000 `#line` names, 3000 headers | | 284,219; 484,720; 5,345,653; 1,166,891; 138,744 steps, under bounds of 1, 2, 10, 2.5 and 0.5 million. The first round took 94,864,861 for a tenth of the first and 1,111,980,500 for the second (measured), and by its lists' lengths 5 thousand million, 11 million and 135 million for the others |
| in it: every allocation of a run refused in turn, on four sources (145, 145, 99 and 104 allocations) | | status 2, the message, nothing left, each time |
| in it: text damaged at random, and text made of the preprocessor's pieces in no order, a quarter of the runs as assembly since the third round | | 4000 + 4000 runs, each a check; `test_cpp long` 40000 + 40000 (89,364 checks), on the Mac under the sanitizers |
| in it: the run's limits, each on the third review's text: 300 lines of macros that double, eight files that include the next thirty times, 20,000 names on one chain | | ends at line 137, at the 100,000th opening, at line 14,111 after 99,538,996 steps; the same on every host |
| in it, the fourth round: what the run is charged for text passed over, empty lines, `#` lines, splices, a name made by `##`, a `#line` name, a long string written, files inside one another | | each a bound on `cpp_total` from both sides; names made by `##` end the run at line 506 |
| `tool.py`: the program's options, `-x`, standard input, `-o`, a write that fails and one that writes nothing, the statuses | `make unittest` | 28 checks |
| `puzzles.py`: 1582 generated programs against clang's text kept in `kept/puzzles.clang`; with a clang, the kept text against it too. 772 of macros that name themselves and each other (the second round's, their kept text byte for byte as it was); 530 whose replacement lists have parentheses that do not match, so that calls begin in a replacement and end after it; 280 that make strings of calls with empty arguments (the third round's two kinds) | `make unittest`, with or without clang | 46,638 tokens, none differ. The second round's cpp (5ed0b810) differs on 374 (227 of the first new kind, 147 of the second) of them. On the Mac every run of cpp and of clang in it goes through the team's guard (`06-gates/tools/capped.py`: fifty programs to a run of it, 4 GB and 300 s, 20 s a program), and no program reaches clang before cpp, which has a budget, has made a short text of it; the guard ended none |
| `asm.py`: libsurf's `.S` files and `kept/*.S` through `-x assembler-with-cpp`, assembled (GNU `as --32`, or clang's for the i386), with markers and with `-P`; the object against the one through the host's own preprocessor. `kept/stmt_*.S` are the third round's: a statement over a splice, over a call's arguments, over a comment, data continued, and macros with the assembler's `#` and with `##` making `%eax`, `$7`, `.L1` | `make unittest` | 8 files with the fourth round's `kept/stmt_pragma.S` (a `#pragma` between a call's arguments): with GNU `as --32` and GCC's preprocessor in Docker 40 checks, 8 objects the same; on the Mac 39 checks and 7 objects, since clang's own mode refuses that file (rt's `setjmp.S`, taken from `tc/rt` by hand in the second round: assembles) |
| `oracle.py`: every `.c` and `.h` under `user/` against `gcc -E -P` (GCC 12.2), token for token | `make unittest` in Docker | 430 files, 2,076,921 tokens, 0 refused, 0 differ, with the fourth round's changes in; against clang on the Mac the same 430 files and tokens, none differ |
| `oracle.py`: `tests/host/cpp/kept/`, five sources made to be hard, against GCC's text kept beside them; with a GCC, the kept text against it too | `make unittest`, with or without GCC | 665 tokens, none differ |
| the same over `kernel fs mm net driver shell lib boot arch include tests/host` and Mbed TLS, by hand, in the first round | Docker, once | 765 files: 642 the same (5,186,788 tokens), 100 refused by both (they need other folders), 23 differ, all through `__has_attribute` or `__has_builtin`, which GCC answers and SurfOS's cpp does not have |
| every file of the tree, whatever it is, through the sanitized cpp as C and as assembly, by hand | the Mac, once a round | no crash, status 0 or 1 (the fourth round: 4546 runs) |
| the smoke block `echo tc-cpp`: a macro and `#ifdef` from standard input, `-D`, `-I`, a guarded header on FAT under its markers, errors with file and line, `-o` kept on error with no `.tmp` left, `-U`, a wrong option, `__DATE__` | `make test`, SurfOS in QEMU | 9 commands, 17 things expected |

The first round's account gave 27,123 checks for `test_cpp`. That number counted the 4356 pairs as 4356 checks behind one
comparison judged by the preprocessor's own lexer, and every damaged run twice; both are counted once now, which is why
the number is smaller with more in it.

`make unittest` in Docker, and `make test-all` through the suite lock, passed on the tree of the first round and again on
the tree of the review's round, both on 2026-11-22 (the account's own last lines were written after each): 559 smoke
checks and 51 of the Files test, at -O0 and at -O2. The second round's tree passed both on 2026-11-26 (it was written
on 11-25 with Docker off, at the integrator's word): `make unittest` whole, and `test-all` with 559 smoke checks and 51
of the Files test at -O0 and at -O2; this sentence and the rows above that name 11-26 were written after.
The third round's tree (written on 11-26, the gates run on 11-30 after a stop) passed both on 2026-11-30: `make
unittest` whole, and `test-all` with 559 smoke checks and 51 of the Files test at -O0 and at -O2. That was
`test-all`'s second run on the same tree: in the first, one smoke check at -O2 failed, telnet's "a client that stops
reading holds back only its own session" (one line of the session's output missing; `tools/qemu-run.py` says beside
that check that such a gap was seen twice on 10/25, cause unknown), while another track's `test-all` ran beside it.
Nothing of this track's is in that check. These sentences were written after the gates.
The fourth round's tip with its page and this account (24c99b2c) passed both on 2026-11-30, each at its first run:
`make unittest` whole (asm.py there: 8 files, 40 checks, 8 objects the same), and `test-all` with 559 smoke checks and
51 of the Files test at -O0 and at -O2. This paragraph alone was written after, and is the only change since.

Line coverage of the library under `test_cpp` was 98% in the review's round (llvm-cov on the Mac), all of the hide sets' code; what is not reached is a few branches for an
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
The rule for when a name is marked is from the standard's sentence and from what GCC and clang write for programs made
to tell the readings apart; the loop idioms in the tests are written here, after the well-known shape of such macros.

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

## The second round

A second review (of c19d1639..84ba854d) found the first round's fixes right but for one new fault, and three more things;
it judged the change described under hide sets right in principle and wrong as written, and the integrator decided to
apply it corrected. On 11-25 the integrator added the assembler's mode (tc.h, 73df74c4, merged here as a4fe2170).

| | Found or asked | Now |
|---|---|---|
| 1 | A `-D` value ending in `/` lost it: the `/**/` put after it made `//` | Nothing is put after a value: each option is a text of its own. `/`, `*`, `?`, a backslash and a quote as last characters are in test_cpp, with clang's results; `-DX="abc` shows nothing appended |
| 2 | A `#` after a splice was written first on an output line | A space before it, and before `%:`; test_cpp has the splice, the macro and the marker-like cases |
| 3 | `#` lost the space where an empty argument stood | The next token carries it; the cases are clang's text |
| patch | Mark a name where it is met; drop an argument's hide sets after its own replacement; and `##` must clear or carry the mark | Applied with both paste corrections. The two inputs, the idioms and 772 generated programs against clang are in the suite; the pinned line, the page and this account say what is true now |
| low | A `#line` back to an earlier name now writes a marker | Said above |
| low | Nothing pinned that hide-set steps are charged | `test_charge`: fails with the charge removed (tried) |
| low | "The file ends in a `\`" was said inside an unterminated comment, and twice with blanks | Said by the lexer when it comes by, once, and not in a comment |
| low | The page did not say a last `\` is dropped | It does |
| low | `write()` returning 0 was fixed but not tested | `cpp_write0`, the program built so that a write to a file writes nothing, and `CLI_FAIL=write:1` for one that fails: tool.py sees the message, status 2, the old file kept and no `.tmp` |
| asm | A mode for assembly | Above, under "Assembly"; test_cpp, tool.py and asm.py |
| 11-26 | The machine's rule after the Mac was restarted by its watchdog: no compiler on generated input without the guard | puzzles.py runs cpp and clang under `capped.py` where it is there, gives clang only what cpp made a short text of, and counts a run the guard ends as no answer; test_cpp's own loops are run under the guard on the Mac |
| 11-26 | rt's `float.h` writes its limits as hexadecimal floating constants | A preprocessing number took `p+` and `p-` already; test_cpp now has float.h's shapes, alone and out of macros, and rt's file itself gives clang's tokens (by hand) |

Not done, and why: `setjmp.S` is not on this branch, so asm.py takes it up at integration (by hand it assembles). The
smoke block's wrong option is `-z` now (`-x` is an option).

## The third round

A third review (of 84ba854d..5ed0b810) found the second round's fixes right, one fault in the assembler's mode that
had to go, and five things besides; the integrator decided each. Every row has its kept test.

| | Found | Now |
|---|---|---|
| M1 | In assembly a statement written on several lines came out on several, as C does: `.long 1 + \` and `2` were two statements to the assembler. A splice, a call's arguments, a comment of two lines, data continued | A line of assembly ends only where a line of the source ends outside a call's arguments and outside a comment; the count is put right after it. GCC and clang measured on the reviewer's four texts: the same lines, but for a space GCC puts in `$1 +2`. The four are `kept/stmt_*.S` for asm.py (GNU as, objects the same as through GCC's preprocessor) and in test_cpp, with markers and without, and as C, which is as it was. A `#` comment line between a call's arguments: an error, and left out (GCC and clang each refuse it their own way) |
| S1 | In a macro with parameters `#` before anything but a parameter was an error in assembly too: `#define LOAD(x) movl x, %eax # load it` | No error in assembly; the `#` stays a token. Before a parameter it makes a string, as both compilers do there (measured) |
| S2 | `P(%,eax)` with `a ## b` was an error and wrote `% eax` | In assembly: no error, `%eax`. `%eax $1 .L1 -1 foo:`, status 0, the reviewer's line; C keeps its error |
| S3 | `#` lost the space of an empty argument that was the last thing of its replacement | The token after the call carries it: the reviewer's seven give `"a b" "a +" "(a )" "[a ]" "-a -" "< >" "x +"`, with fourteen more shapes measured against clang (all the same) and GCC (the same but where the empty thing is first, or last in an argument). test_cpp, and puzzles.py's third kind |
| S4 | A call begun in a replacement and ended after it kept the hide set of the replacement that was over | Done as the reviewer described, twelve lines: the three programs give `B ) ) )`, `G (1)` and `z CAT(, z G (1) )`; the 772 older puzzles and the 430 files are as they were; 530 programs of the new kind agree with clang. It disturbed nothing |
| S5 | No bound on a whole run: files including one another, lines that each stay under a line's budget, names made to share a chain | 100,000 files; a run's budget of 100 million; a chain's steps past eight charged to it. The measurements and the choice are above, under "The whole run is bounded" |
| N1 | A `_Pragma` in the middle of a line: its `#pragma` line was counted a line late; a `#line` naming the line being written wrote nothing | A marker before and after the `#pragma` line, a marker after every `#line`: GCC's lines for the reviewer's text, but that GCC writes a space before `T2` |
| N2 | In assembly `#\r5 "zz.s"` went out with one `#` | `\r`, `\f` and `\v` are blanks after the `#`, where a directive's name is looked for and where a number is |
| N3 | The page did not say that a `/*` on a comment's line opens no comment | It does, with `# /* c */ if 0` |

Chosen and not asked for. puzzles.py gives the guard fifty programs at a time: one program to a run of it took half a
second each way (the guard looks twice a second), a quarter of an hour for the 772, and more than the guard's own 300
seconds allow a loop; a fifty that the guard ends is run again one program at a time, so a run that is ended is still
one input without an answer; `--keep` now only keeps, and the run without it is the test, so that each fits in the
guard's time. asm.py starts its programs under the guard too where it is there (oracle.py runs no compiler on the Mac
unless told to, and is then run under the guard as a whole, by hand). `-D`/`-U` order and `-DP='/*'` stay as they
were, as decided.

Left: nothing of the round. Not asked and not done: the calls that cpp replaces and both compilers call unterminated
(under "What is not there"). One thing is now refused that was taken: a text whose lines cost 100 million in all, or
that opens 100,000 files; nothing real comes near (above).

## The fourth round

A narrow review of 5ed0b810..fdf7bf13 found no wrong output in C, no crash, no leak and no hang, and what follows.
Each fix is a commit with its test, and each test fails on fdf7bf13 (tried: the fourth round's test file against
the third round's library). No further review is planned; the integrator reads the diff.

| | Found | Now |
|---|---|---|
| S1 | Assembly: a `#pragma` between a call's arguments was written at once, in the middle of the statement, status 0 | Every `#pragma` and `_Pragma` is dropped in assembly, as GCC drops them; `#pragma once` is obeyed. `movl $F(1,` / `#pragma weak foo` / `2), %eax` is ` movl $1+2, %eax` (GCC: ` movl $1 +2, %eax`). It was the one line in `cpp_emit_pragma()`. `kept/stmt_pragma.S` is in asm.py |
| S2 | Assembly: the right side of a `##` that made no token was glued to whatever stood before it when its left side came to nothing | The glue goes with the left side: `movl P(E,%)eax, P(E,$)1` is ` movl %eax, $1`, as in GCC and clang |
| N1 | `P(/,*)` wrote `/*` and `P(/,/)` `//` | Never a comment's opener: `/ *` and `/ /`, as both compilers write them |
| S3 | Text that is only passed over cost 1 for 32 bytes whatever it took to read: 60.7 s before the run's limit | A token passed over costs what a token costs, and so do a line's end, a directive and a splice; an unknown character is cheap. The review's text: 1.1 s. The table under "What the run's budget counts" |
| S4 | Memory inside the bound: names made by `##` (815 MB), a record for every `#line` name (668 MB), a long token written (1.9 GB, status 2) | A new name and a new record cost 32 and their bytes; what is written costs by its bytes. 180, 44 and 259 MB, each ending at the budget with status 1. Found on the way and mended the same way: files of 16 MB inside one another held 1.1 GB (now 320 MB) |
| N4 | A statement whose first tokens came to nothing over several lines was written at the line of its first written token; the page and this account said "the line it began on, as GCC and clang do" | It is written at the line it began on, GCC's line (it was a line's work); the page and the account say that clang differs there |
| N5 | The page's "`#pragma` lines go through as they are" | "written again from their tokens" |
| N6 | "goes through cpp again unchanged (but for the first marker)" | Said as it is, under lines: an empty line after a marker becomes the marker's number |
| decided | The limits can refuse Boost.Preprocessor's loops | They stay; the page and "What is not there" say so with the two measures |
| known | A lone `#` in assembly; `%:` at a line's start; C at line 2147483647 | Left, and listed in the page and under "What is not there" |

What the charges changed for an honest text: nothing but its cost, which for SurfOS's largest source went from
127,208 to 674,480 of the 100 million. One number of the third round's tests moved with it (the names on one chain
stop at line 14,111, not 14,151).

## On the laptop

Nothing of this has run there. In QEMU: the smoke block above, at -O0 and -O2.
