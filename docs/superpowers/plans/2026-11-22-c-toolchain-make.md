# The C toolchain, track make

The account of `make`, for the review and the integrator. Brief: `2026-11-22-c-toolchain.md`, "make". Branch `tc/make`, cut
from the foundation 9f54d1b9. Nothing here has run on the laptop: QEMU and the host only.

## What was built

`make [-f file] [-C dir] [-nskBqpire] [NAME=value...] [target...]`: POSIX `make` with the parts of GNU's that makefiles
count on, in `user/make/`, a program of several files. It is in the initrd (`/initrd/bin/make`), it is the host tool
`$(BUILD)/host/tc/make` (the same source and `main`), and its page is `rootfs/man/make.txt`.

| File | What |
|---|---|
| `mk.h` | what the files share: the limits, `struct mk_host` (the world), the structures |
| `mkutil.c` | memory that goes all at once, the name hash, words, `%` patterns, the wildcard matcher, a heap sort |
| `mkvar.c` | macros: the table, who may set what (the origins), the commands' environment |
| `mkexpand.c` | `$(...)`, `$(NAME:a=b)`, the 32 functions, wildcards over the host's folders |
| `mkread.c` | a makefile's lines: continuations, comments, conditionals, `define`, `include`, macros, rules, recipes |
| `mkrule.c` | targets, pattern rules, suffix rules made pattern rules, the search for an implicit rule |
| `mkbuild.c` | what is out of date and in what order, the wait for the clock, the commands, the messages, `-p`, the built-in macros and rules |
| `mkargs.c` | the command line and `MAKEFLAGS` |
| `main.c` | the program: the only file that makes a system call (310 lines) |
| `tests/host/test_make.c` | the host test: everything but `main.c` against a world of its own |
| `tests/test_make.py`, `tests/host/make/*.mkt` | the comparison with GNU make, and its corpus of 161 cases |
| `tools/qemu-run.py` | a smoke block, marker `echo tc-make` |

3,800 lines of C in `user/make/`. Everything but `main.c` reaches files, the clock and commands only through `struct
mk_host` (ten calls: load, mtime, now, wait, run, shell, list, print, setenv, remove), never prints (standard output goes
through the host's `print`, everything else through the `struct tc_diag` it was given) and never exits. It uses the
foundation's buffer, messages and counted memory (`tc.h`, `tcbuf.c`), and `tcfile.c` in `main.c` only. Nothing of the
foundation was edited.

What it does: macros `= := ::= ?= += !=`, `$(X)`, `${X}`, `$X`, `$(X:a=b)` and `$(X:%.c=%.o)`, names made of names
(`$($(X))`), `define ... endef`, `override`, `export`/`unexport`, `undefine`; the automatic `$@ $< $^ $+ $? $* $|` and
their `D`/`F` forms; rules with several targets, prerequisites after `|`, a command after `;`, wildcards in names; `%`
pattern rules with chains, static pattern rules (`a.o b.o: %.o: %.c`), the old suffix rules; `.PHONY .SUFFIXES .DEFAULT
.SILENT .IGNORE .DELETE_ON_ERROR .PRECIOUS .EXPORT_ALL_VARIABLES .SECONDARY .INTERMEDIATE` (and `.NOTPARALLEL .POSIX`
taken without effect); `include`, `-include`, `sinclude`; `ifeq ifneq ifdef ifndef else endif` with `else ifeq`; the
functions `subst patsubst strip findstring filter filter-out sort word wordlist words firstword lastword dir notdir suffix
basename addsuffix addprefix join wildcard foreach if or and call origin flavor value shell error warning info`; the
prefixes `@ - +`; built-in rules for `.c` to `.o`, `.c` and `.o` to a program, `.s`/`.S` to `.o`, with GNU's macro names
(`CC CFLAGS CPPFLAGS LDFLAGS LDLIBS COMPILE.c LINK.o OUTPUT_OPTION ...`); macros from the command line and the
environment; `MAKE`, `MAKEFLAGS`, `MAKELEVEL`, `MAKECMDGOALS`, `MAKEFILE_LIST`, `CURDIR`, `.DEFAULT_GOAL`; the options `-f
-C -n -s -k -S -B -q -p -i -r -e -w`, GNU's long names for them, `--no-wait`, `--no-print-directory`.

The brief's list is all there. Beyond it, because makefiles in the wild use them and each was a few lines once the rest
stood: static pattern rules, order-only prerequisites, `define`, `call` and the small text functions, `export`, `-i -r -e`.

## Decisions a reviewer would ask about

**The rule for times, and the wait.** The brief's rule: a target is out of date when it is missing or *not newer* than a
prerequisite (`newer()` in `mkbuild.c`: `dep->mtime >= f->mtime`). `$?` goes by the same rule. That rule alone has a cost
the brief names ("a rebuild inside the same two seconds is repeated rather than missed"), and it is worse than it sounds:
a program linked in the same FAT step as its objects is linked again by the next `make`, and with a chain of three rules
it can take three more runs before a `make` does nothing. rt's smoke block asks for "a second `make` that does nothing",
which the rule alone gives only when the compiler happens to take two seconds. So `make` also *waits*: before the first
command of a recipe it lets the clock pass until it is `MK_STEP` (2) seconds beyond the newest prerequisite's time, three
one-second waits at most (`wait_for_clock()`). What a recipe writes is then strictly newer than everything it was made
from, on FAT whichever way it rounds, and the next `make` has nothing to do. The price is up to two seconds for each
level of the graph that was just rebuilt (the smoke block's build of three files takes 3.1 s in QEMU, 0.18 s with
`--no-wait`). Nothing waits under `-n` or `-q`, for a phony target, or when the prerequisite's time is ahead of the clock
(then waiting cannot help, and the warning says so). `--no-wait` switches it off and is carried in `MAKEFLAGS`. **This is
an addition to the brief, not a change of its rule; if the integrator would rather have the rule bare, `o.no_wait = 1` as
the default is the whole change.** The clock that stands still (a dead CMOS battery) costs three seconds a recipe and no
more.

**A prerequisite made in this run.** As in GNU's: one that is no file afterwards (phony, or its recipe did not write it,
or a target with no recipe and no file: the `FORCE` idiom) counts as made this instant, so what depends on it is made;
one whose file is there is taken at its file's time, so a recipe that leaves its target alone (the compare-and-replace
idiom) does not rebuild the rest. Under `-n` everything that would have run counts as made.

**The status is 0, 1 for `-q`, 2 for everything else.** The brief's rule for every stage is 1 for errors in the input and
2 for trouble. `make` cannot keep it: POSIX gives `-q` the status 1 ("not up to date"), and every script and every other
make takes 2 as "it failed". So a mistake in a makefile is 2, as a failed command is.

**Messages.** A mistake in a makefile is `file:line: error: text`, the brief's form, through `tc_say()`. What the build
says has no line, and is GNU's wording, since people and editors know it: `make: *** [target] Error 1` (the brief's
form, which is 3.81's; 4.3 adds the makefile's line inside the brackets), `make: *** No rule to make target 'x', needed
by 'y'.  Stop.`, `make: [x] Error 1 (ignored)`, `make: Circular a <- b dependency dropped.`, `make: Nothing to be done
for 'all'.`, `make: 'x' is up to date.`, `make[1]: Entering directory '...'`. Reading stops at the first mistake: what
follows one in a makefile is too often its echo (a tab line after a rule that was refused).

**What is refused, and what is taken without effect.** The brief's rule for `cc` ("what it does not do is an error with
the line, never something silently ignored that changes what the program means") is kept here. Refused with the line:
rules with `::`, a macro for one target (`target: NAME = value`), several pattern targets in one rule, `vpath`, `override
define`, `.ONESHELL`, `.SECONDEXPANSION`, the functions `eval file realpath abspath let intcmp guile`, and `-t` (nothing
can set a file's time). Taken without effect, because they do not change what is built here: `.NOTPARALLEL`, `.POSIX`,
`-j` (one command at a time is always a correct build). (`.SECONDARY` and `.INTERMEDIATE` were among these until the
chain files of the third fix round: they change what is built, and now do.) Not known at all, and said in the page: `VPATH` (a macro like any other: the build then stops with "No rule to
make target"), archive members `lib(x.o)`. `SHELL` is the shell the commands run through and cannot be changed.

**The commands' environment.** A macro from the environment is a *simple* macro: its value is not expanded (GNU's
expands it, so a `$` in `PATH` is eaten there; here it goes back to the commands as it came). The commands get: what the
environment brought (with the makefile's new value if it set one), the command line's macros, what `export` names, and
`MAKEFLAGS`/`MAKELEVEL`. `unexport` of an environment variable takes it out of the commands' environment. The values go
through the host's `setenv` just before a command or a `$(shell)` runs, and again only if a macro was set since
(`env_stale`): once for a whole build. `$(shell)` sees exported macros, as GNU 4.4's does (4.3's and 3.81's do not: the
one place where this make deliberately follows neither oracle).

**The built-in rules are suffix rules.** `.o:`, `.c:`, `.c.o:`, `.s.o:`, `.S.o:` with `.SUFFIXES: .o .c .s .S`, read from
text in `mkbuild.c` like a makefile, with GNU's macros (`COMPILE.c = $(CC) $(CFLAGS) $(CPPFLAGS) $(TARGET_ARCH) -c`, ...:
the names and values are what GNU's `make -p` prints, so `make -n` says `cc    -c -o a.o a.c` byte for byte as GNU's
does). Being suffix rules they go when a makefile says `.SUFFIXES:` alone, as people expect; a pattern rule `%.o: %.c` of
the makefile's takes the built-in one's place, and one without a recipe cancels it. `-r` leaves them out.

**The search for an implicit rule** is GNU make's (since the third fix round, which has the whole of it): the algorithm
of its manual, "Implicit Rule Search Algorithm", and the two things GNU make does that the manual does not say. Rules
whose target matches, the one whose `%` matched least first, then the first in the makefiles (GNU 4's order; 3.81 takes
the first); `%`-alone rules only for a target searched for itself, with no known suffix, that no other pattern matches;
first a rule whose prerequisites all exist or ought to exist, then one whose missing prerequisites another rule can make,
no rule twice in a chain. Files in the middle of a chain are **not** deleted afterwards (GNU prints `rm x.c`): nothing
`make` did not write is removed. One that is missing is not made for its own sake, as in GNU make ("Chain files", after
the third fix round).

**`makefile` and `Makefile`** (and since the fix round `GNUmakefile` before them). On FAT the two are one file. `main.c` reads the folder and takes the spelling that is
there (`makefile` first, as POSIX orders them), so `MAKEFILE_LIST` and the messages name the file as it is called; any
other spelling (`MAKEFILE`) is found by `stat` and read as `makefile`.

**Memory.** Names, rules and recipes come from chunks freed all at once (`mk_alloc()`); a macro's value is a block of its
own, since it is replaced as often as it is set. Every allocation is checked: a failed one says `make: *** out of
memory.  Stop.` once and ends the run with status 2. `test_make` refuses every allocation of four runs in turn (275 of
them in the largest) and checks that nothing is left after any run.

**Limits** (`mk.h`), each with a message and the line: a makefile 4 MB, a line or a value or one line's expansion 1 MB, a
name 1024 bytes, references 64 deep, 5,000,000 steps to expand one line (so a `foreach` in a `foreach` that makes no text
ends), includes 16 deep, conditionals 64 deep, prerequisites 200 deep, a wildcard 4096 names, `call` 32 arguments. The rule
search's two nets are in "The third fix round".

**Recursion that the input drives** is in four places, each under one of those limits: `mk_expand()` (64 levels of about
2 KB), `update()` (200 levels of about 100 bytes), `search()` (6), `mk_read()` for includes (16, the reader's state on the
heap). (Since the third fix round `search()` has no depth of its own to stop at, and a net for the stack: 2,000 levels of
about 200 bytes, the buffers on the heap.) A makefile with a 0 byte in it is refused: everything after reading is C strings.

**The same bytes on every host.** The name hash is FNV-1a kept to 32 bits and decides only the bucket: nothing is printed
in hash order (`-p` goes by the order of first mention). The sort is a heap sort of make's own, not the host's `qsort`.
Times are `unsigned long` seconds; no count needs more than 31 bits.

**The host tool.** `main.c` is the same file; `-DMK_HOST_POSIX` (from the Makefile) makes it read `system()`'s answer as a
wait status. On SurfOS `system()` answers the command's status itself. Both host programs are built with
`-D_FILE_OFFSET_BITS=64`: at `-m32` in the devenv a folder of the volume cannot be read otherwise (`readdir()` gives up
on file numbers that do not fit 32 bits; this is why a first run there found no wildcards at all). `MAKEFLAGS` may be
another make's when the host tool runs under GNU make: the letters and `--words` this make does not know are passed over
there (on the command line they are mistakes; `-t` is refused in both).

**`tcbuf.c` is compiled into make's own objects** (`$(BUILD)/user/make/tc/`, and by name in the host rules), so the
Makefile block needs no rule of another track and adds none that another track might also add.

**`.PHONY` names are targets.** A name that is only ever declared phony (`.PHONY: FORCE`, no rule) needs no rule; found
by the corpus.

## Where GNU's versions differ

The oracle in the devenv is 4.3 and the Mac's is 3.81. Where they differ this make does as 4.3 does, and the case says
`@needs 4`: `+=` to a macro that is set and empty adds no blank; the tab of a continued command line is dropped; `-C`
and a make started by a make say "Entering directory"; of two pattern rules the shorter stem wins; a macro may be called
`include`; `!=` and `undefine` exist.

## What was left out, and why

- **`eval`.** It reads makefile text in the middle of an expansion, which the reader could do, but what it should do
  inside a rule's context needs care that the brief's list did not ask for. Refused by name.
- **Macros for one target.** They need a second table per target and its inheritance by prerequisites. Refused with the
  line. Of everything left out this is the one real makefiles are most likely to meet (`debug: CFLAGS += -g`).
- **Several pattern targets in one rule, `::`, `&:` (grouped targets), `vpath`/`VPATH`, archive members, secondary
  expansion.** Not in the brief. Since the fourth fix round `VPATH` set in a makefile gets a warning with its line, and `&:` is
  refused like `::`.
- **Remaking makefiles.** GNU remakes an included makefile that has a rule and starts again. SurfOS has no `exec`; an
  `include` of a file that is not there is an error, `-include` passes it over (dependency files work: the corpus's
  `dependency-files` and `project`).
- **`-t`.** No program can set a file's time.
- **`-j`.** Taken, and ignored.

## The tests

**`tests/host/test_make.c`** (25,605 checks; `make unittest`): the files but `main.c` against files, a clock and
commands of the test's own. The time rule at older, equal and newer; `$?`; the wait (4 waits for a two-level build of
fresh sources, none when commands take their time, 3 for a clock that stands still, none under `-n` and `-q`), and that
the second make then does nothing; the bare rule's repeat under `--no-wait`; a prerequisite ahead of the clock, said
once; failures with and without `-k` and `-i`, a command that cannot start, no rule, no targets, no makefile; a circle;
`.DELETE_ON_ERROR`; the commands' environment; `-p`; 34 makefiles that are refused or mistaken, each with its file and
line; every limit; four runs with every allocation refused in turn; the reviews' findings, each one (`test_review()`,
`test_review2()`, `test_review3()`: the rule search's written-out cases with GNU make's answers, the shapes and their
step counts, both nets, a file system that folds case and one that does not; `test_chain()`: files in the middle of a
chain under SurfOS's rule for times; `test_review4()`: what is refused or warned of, `-q`, the table of names growing);
the command line and `MAKEFLAGS` there and back; the matchers and the sort; 22,200 makefiles of the corpus damaged at
random and 2,000 made of pieces of the language in any order. Under the Mac's sanitizers (address and undefined) by hand,
as its header says: clean, also with `long` (20 times the damaged makefiles: 485,405 checks).

**`tests/test_make.py`** (`make unittest`): the host tool against GNU make, process against process, on the corpus: the
same files with the same times and the same command line, then the same standard output, status and files afterwards.
**226 cases; 467 runs against GNU make 4.3 in the devenv, 427 against 3.81 on the Mac (21 cases need 4): none differ.**
The test drives the times so that neither the rule nor the wait shows: files start 10 seconds apart; after every run the
files that run wrote are set 10 seconds apart again in the order the oracle wrote them, in both folders alike; this make
runs with `--no-wait`. Standard error is not compared (the wording is each make's own), only that this make says
something whenever its status is 2. Then 27 checks of the program alone, which no other make can be asked: `$(MAKE)` when
make was started by a relative path (after `-C`, after a command's `cd`) or from a folder with a blank and a quote in its
name, and `MAKEFLAGS` as GNU make, or a hand, leaves it (GNU make itself, with `-n`, over a line that runs this make).
Then the 250 generated makefiles of pattern rules, each twice ("The third fix round"), and 100 makefiles of every shape,
each run eleven ways ("The fourth fix round").

**The smoke block** (`echo tc-make`, 13 steps, one check): on `/hda1`, a makefile with a macro, a pattern rule and phony
targets, written with `printf`; `-n`; the build (`cp`, `cat` and a redirection); **a second make with nothing to do**;
one changed source rebuilding one object; `-q` at 0 and at 1; a failing command with `make: *** [bad] Error 1` and
status 2; `$(shell)` through surfsh, `$(wildcard)` over a FAT folder, `$(SHELL)`, and a command continued over two
lines; a mistake with its file and line; `x.S` and `y.s` each by its own rule on a file system that folds case. It adds
about 12 seconds to a smoke run, 5 of them the waits.

**The gates** of the first round, on the tree of commit bd5c280b: `make unittest` in the devenv passed whole; `make
test-all` through the lock passed, 559 smoke checks and 51 of the Files test at -O0 and again at -O2. The smoke block
alone passed 4 times of 4 at -O2 and 2 of 2 at -O0 with the machine loaded (five other tracks building).

## The fix round

An independent review of 9f54d1b9..31626a5d found no memory corruption, crash, hang or leak (11 million random makefiles
under the sanitizers), and the faults below. Each "must fix" has a test that fails on the code as it was (checked by
building the new tests against the old `user/make/`: 24 checks of `test_make` and 22 of `test_make.py` failed there).

1. **`.PRECIOUS` was taken and ignored, and `.DELETE_ON_ERROR` deleted what it named** (data loss). It is obeyed: a
   target `.PRECIOUS` names is never deleted. The forms are GNU's, asked of both GNUs by the corpus (`precious`,
   `precious-forms`): a pattern there (`%.o`) was first taken to be about chain files only, which was wrong and is
   put right in the second fix round (N2);
   **with no names it says nothing in GNU make** (it is not `.SILENT`: both GNUs delete), so nothing here either. The
   coordinator's note expected "no names: every target, as GNU"; GNU does not, and the oracle decided.
2. **`MAKEFLAGS` of another make**: every character of every `-word` was read as this make's letters, so `-Oline` was
   a dry run. `mk_flags_parse()` now passes an option that takes an argument in GNU make over whole, attached or in the
   next word (`-I -O -l -o -W -j -f -C -E`), reads the letters before it in the same word, and takes only this make's
   own letters; `-t` is still refused when it is really asked for.
3. **A 0 byte from `$(shell)` or `!=`** got into names, and the two lookups that trusted a name's 0 read past the stored
   name. A 0 byte in a command's output is now dropped (the page says so), and `mk_macro_find()` and `mk_file_get()`
   compare lengths. With that no name can hold a 0: a makefile with one is refused, the host's folder names, the
   environment and the command line are C strings. The other lookups already went by length.
4. **`mk_macro_undefine(m, v, mk_trim(&v, n))`** depended on the order a compiler evaluates arguments in. Fixed; a
   search of `user/make/` for a variable both changed through its address and read in one call found no other, and
   nothing else there depends on the order of operands (`||`, `&&` and `?:` sequence the rest).
5. **`$(MAKE)`** is made whole at startup with the folder make was started in, when it has a `/` and does not begin
   with one, before any `-C`.
6. **`-include`** passes over a file that is not there (ENOENT, ENOTDIR) and nothing else.
7. **A `#` in the command after `;`** on a rule's own line is the shell's: the reader keeps the line whole beside the
   one without its comment, and the command is taken from the whole one.
8. **`$(SHELL)`** is `/initrd/bin/surfsh` on SurfOS and `/bin/sh` in the host tool, never the environment's.
9. **`MAKEFLAGS += -k`** in a makefile: the macro is read back once the makefiles are read (`mk_flags_reread()`), as
   GNU does: `-k -s -n -i -q -B -p -r` and `--no-print-directory` are in force from then on. `-e` is not (the
   environment was taken in before the makefiles), nor `-C` and `-f`.

The lows, all fixed but where it says:

- `$(call)` with more than 31 arguments, and `or`/`and` with more than 32: a message with the line.
- `$(shell)` and `!=` whose command could not be started: a warning with the line, and the value is empty.
- `a %.o: x` is refused. GNU 4.3 still takes it with a warning ("mixed implicit and normal rules: deprecated syntax")
  and builds `a`; refusing is this make's rule for what it does not do, so the case is not in the corpus.
- `define` keeps the blank lines it begins with.
- The work `step()` did not count: `subst` and `findstring` count the bytes they compare (64 to a step), and the
  search for an implicit rule counts every rule it looks at, not only the names it tries (the limit went from 20,000
  to 100,000 with that, and reaching it is now said).
- The warning for a prerequisite ahead of the clock is looked for at every prerequisite, whatever else decided.
- The page's "never missed" is gone: an edit between a command's reading and writing is missed, as with any make.
- A name within a few bytes of the limit: a rule that would make a longer name from it does not apply, and that is all.
- `$()` in a command reads nothing.
- `\\#` is a `\` and a comment (backslashes before a `#` are halved); `$(origin @)` is `automatic` inside a recipe
  and, as in GNU, `undefined` outside one (the `D` and `F` forms are automatic everywhere there, and here);
  `$(call subst,...)` is `$(subst ...)`; `GNUmakefile` is looked for first.

Looked at once, as asked: **surfsh and a backslash-newline inside `-c`**: between words it is skipped
(`user/surfsh/parse.c`, `scan()`), inside a word and inside double quotes both characters go
(`user/surfsh/expand.c`, "a \ and a newline both go"), as in sh; a smoke step now runs a command continued over two
lines. **FAT's rounding**: `fs/fat.c` writes `second / 2` and reads it back times two, so a time is rounded *down* to
the even second; a prerequisite stored as S was written before S+2, make waits until the clock is at S+2, and what it
writes is stored as S+2 or later: two seconds are enough.

**The gates of the fix round**, on the tree of commit cede2fd9 (everything but this paragraph): `make unittest` in the
devenv passed whole (`test_make` 17,843 checks; `test_make.py` 295 checks against GNU make 4.3); `make test-all` through
the lock passed, 559 smoke checks and 51 of the Files test at -O0 and again at -O2.

## The second fix round

A review of the fix round's diff (31626a5d..203dc8c1) confirmed six findings fixed and found these. The new tests
fail on the code as it was at 203dc8c1 (39 checks of `test_make`, 10 runs of the corpus and 5 of `test_make.py`'s own),
but not every one, as this said: the corpus cases `any-rules-many` and `direct-before-chain` pass there too (they pin
behaviour the round kept, and fail nothing).

- **N1, a regression: the search count made a working build give up, and a stale target was left with status 0.** Two
  faults, both gone. (a) The search began again at every level, and with the built-in `%: %.o` beside twenty pairs of
  pattern rules it went through names like `a.t3.o` and `a.t3.s7`. Now what is found out about a name as a rule's missing
  prerequisite (it can be made, or cannot) is kept in its entry for the run, and a `%`-alone rule is never tried for a
  file in the middle of a chain: that is GNU's behaviour, which the first version did not have (3.81 and 4.3 both refuse
  `x.b` from `x.a.in` through `%.b: %.a` and `%: %.in`; corpus `any-rule-no-intermediate`). A "cannot" is kept only when
  nothing cut the search short on the way (a rule in use further up, a name being worked out further up, the chain's
  limit). The reviewer's case is 11,695 looks in the whole run (the searches for `all`, `a.o` and `a.s19`) where it was
  more than 100,000 for `a.o` alone; `test_review2()` holds it under 30,000.
  (b) A limit that decides anything is an error with the target's name and status 2: `make: *** the search for a rule
  that makes 'a.o' took more than 1000000 steps.  Stop.`, and for a chain cut at 8 rules with nothing found `make: *** a
  rule for 'x' may need more than 8 implicit rules one after another.  Stop.` Both are tested with the target missing
  and with it stale. A "can be made" kept from one chain is used in another without checking again that no rule would be
  used twice across the two: that can only find a rule where GNU would find none, never the reverse, and the target's
  own search, made afresh when it is built, decides how it is made.
- **N2, the rest of `.PRECIOUS`:** a pattern there keeps every target made by an implicit rule whose target pattern it
  is (a suffix rule's too: `.c.o` is `%.o`), as both GNUs do; `mk_implicit()` marks the target when it applies the rule.
  Corpus `precious-pattern` (`%.o` keeps `a.o`; `b.x` and the explicit `c.o` go) and `precious-suffix-rule` (kept; with
  `%.x` listed instead, deleted).
- **N3, `MAKEFLAGS +=` with a macro on the command line:** the macro's text ended in ` -- V=1`, so the makefile's option
  landed among the macros. A word with a `-` in front is now an option wherever it stands (never a macro: `--x=y` is
  nobody's long name), and after the re-read the macro is written anew in this make's own form, options before the `--`
  and macros after, which is what the makes below get. Corpus `makeflags-with-macro`, `makeflags-sub-make`.
- **N4, a regression: `$(MAKE)` with a blank in the start folder's path.** `$(MAKE)` now gets a `\` before every
  character that is not a letter, a digit or one of `/._-+,:@%=` (bytes from 128 up stay: UTF-8 names), which sh and
  surfsh both take as "the next character is itself" (surfsh: `expand.c`, "outside them a \ keeps the next character").
  A bare name stays bare; a path with a control character in it cannot be put on one command line and stays as typed.
  Tested from a folder called `sp ace'q $x` on the host (`test_make.py`) and by hand on SurfOS in QEMU from `/hda1/S
  P/it's/`: `$(MAKE) -C sub` and `cd sub && $(MAKE)` both run. The page says what `MAKE` is.
- **N5, `-r` from a makefile and from the command line are one:** under either, only the suffixes the makefiles named
  are left (GNU 4.3's behaviour, asked in the devenv: a makefile's own `.c.o:` with no `.SUFFIXES` line gives "No rule"
  both ways, and works with `.SUFFIXES: .c .o`). Corpus `no-builtin-two-ways`.
- **N6:** `-L` takes no argument; a bare first word is letters only when every character is one this make writes there
  (`nskBqirew`, or `t`, which is refused), so `Oline` and GNU's `kRd` are passed over whole; `--touch` is refused as
  `-t` is, in `MAKEFLAGS` and on the command line.
- **N7:** the given-up paths are tested (above); the page has the search's limits and `.PRECIOUS`'s pattern form.
- **The trivia, all four:** a 0 byte in `$(shell)`'s output goes before the line ends are trimmed; `$(call firstword)`
  with too few arguments for the built-in gives nothing; `$(origin @)` in a recipe is `automatic` whatever a makefile
  set under that name; `-include` of a name too long to be a file's is passed over.

**The gates of the second fix round** never finished on its tree (48494035): the Mac restarted twice under them, and the
third review then replaced the round. No commit holds them; this line said one would.

## The third fix round

A review of the second round's diff (203dc8c1..48494035) found the rule search still wrong at the root: limits and
remembered answers decided things. Its instruction: no fixed depth, remember only what is sound, the step count a net
only, and a kept test over thousands of generated makefiles. The integrator added: where GNU make and its manual differ,
do as GNU make 4.3 does and say so. They do differ, twice, and that decided the round.

**How the search works now** (`mkrule.c`: `search()`, 68 lines). `search()` is the manual's algorithm as it stands: the
candidates in order; a first pass that takes the first rule all of whose prerequisites are there (the file exists, was
made in this run, or ought to exist); a second pass that lets each missing prerequisite be found a rule by the same
search one level down, with the rule being tried in use and so out of the question below. No depth is fixed: a chain
ends when no rule is left that is not in use. "Ought to exist" is every name GNU make has entered: a makefile's targets
and prerequisites, every goal of the command line (all of them, before the first is built), and the prerequisites of
every implicit rule found so far. Then the two things the manual does not say, both the same in 3.81 and 4.3:

1. *A search that finds a rule keeps it, whatever becomes of the search above it.* When a missing prerequisite `g` is
   found a rule, the prerequisites of that rule that were themselves found rules ought to exist from that moment, with
   their rules. If the rule that needed `g` then fails on a later prerequisite, `g` is forgotten and what was found below
   it stays. Input (`→` is a tab), with a file `x.src`:

       %.e: %.a common
       →@echo $@ from $^
       %.a: %.d
       →@echo $@ from $^
       %.d: %.src
       →@echo $@ from $^
       %.e: %.k
       →@echo $@ from $^
       %.k: %.src
       →@echo $@ from $^
       %.f: %.a
       →@echo $@ from $^
       %.f: %.src
       →@echo $@ from $^
       %.g: %.d
       →@echo $@ from $^
       %.g: %.src
       →@echo $@ from $^

   `make -r -n x.e x.f x.g` makes `x.g` from `x.d` (left behind by `x.e`'s first rule) and `x.f` from `x.src` (`x.a` was
   forgotten); `make -r -n x.f x.g x.e` makes both from `x.src`. Both GNUs, and this make. With `common` first in that
   rule nothing is left behind: a rule's prerequisites are gone through in order, and the first that fails ends it.
   A rule taken for a name later replaces one left for it (a rule that needs its own target does that).
2. *A name whose search as a missing prerequisite failed is not searched for again in the run*, although it failed with
   rules in use that are free another time. GNU make then says "No rule" where the manual's algorithm finds one: with
   `all: y.e x.e`, an explicit `y.b:`, and the rules `%.d: %.a %.d`, `%.d: %.e`, `%.e: %.a %.b`, `%.c: %.a %.d`,
   `%.c: %.d`, `%.a: %.c`, `%.b: %.c %.a`, `%.b: %`, `%.d: %.e %.d` (no files), both GNUs build `y.e` and end with `No
   rule to make target 'x.e', needed by 'all'`. So does this make now.

So the outcome can depend on the order of the goals, as it does in GNU make; the page says so. What the search
remembers is exactly those two things (`mk_file.mentioned`, `mk_file.impossible`), and they are part of the decision,
not a saving: there is nothing left to switch off, so the reviewer's test "with and without remembering" has no second
side. The first version of this round did have one. It was the manual's algorithm alone with sound remembering on top
(an answer kept only when no rule in use had a part in it, a look ahead that ruled names out), and a test compared it
with itself remembering nothing over 2,000,000 generated makefiles, 8,000,000 runs each way, with no difference at the
end; on the way that test found two faults of mine in the remembering. It was then measured against GNU make 4.3 and
3.81, and differed from both in the two things above (seeds 827 and 124971 of the generators). Since GNU make's own
state does all the remembering that is needed, the remembering of mine went, and the kept test is against GNU make
itself:

**The kept differential** is in `tests/test_make.py` (`make unittest`, against 4.3 in the devenv; 3.81 on the Mac):
250 makefiles of pattern rules made from numbers (chains, circles between rules, several rules for one pattern, rules
for any name, a suffix inside a suffix, prefixes under GNU 4, files there at random, the goals in either order), each run
with `-n` and for real, where earlier commands make files that later searches find. For every run: the same status,
and the same targets made, each by the same rule from the same prerequisites (since "Chain files" below; until then a
target only this make made was counted and let pass). `--generated N --first SEED`
runs more: 1,750 against 4.3 and 1,750 against 3.81 (without prefix rules: 3.81 does not order by the stem), each twice:
no difference. A search changed on purpose is caught: by the generated makefiles when a rule left lower down is kept
over one taken higher up (2 of the 250); by the written-out cases `search-left-behind*` and `search-impossible` when a
found name is not entered or a failed name is tried again (these two are rare in generated makefiles, about one in a
thousand, which is why they are written out).

**The nets** are two and decide nothing: 5,000,000 steps for one target's search (`m->search_max`; the test sets 100 to
reach it) and 2,000 levels of recursion (the stack). Either ends make with the target's name and status 2, with the
target missing or stale. GNU make's own procedure needs no more remembering to be quick: 2,000 pairs `%.o: %.s<i>`,
`%.s<i>: %.t<i>` take 145,434 steps in the whole run (29,783 with `-r`), 56 rules among 8 suffixes with no source 1,189,
1,980 rules among 45 suffixes with no source 183,798. The recursion goes as deep as GNU make's does (a name is searched
for again and again until one of its searches has failed): with a rule from each of 80 suffixes to each other and no
source it passes 2,000 levels, and make says so. GNU make 3.81 answers 45 suffixes and dies of a signal at 80; 4.3 in
the devenv dies at 45.

**The findings.**

1. *`MAKEFLAGS` from GNU make 3.81 lost `-n`* (`Rrn`, `nd`, `pn`, `nL`): the first bare word is a word of flags when
   every character is a letter GNU make writes there for an option without an argument (`bBdehikLmnpqrRsStvw`); each
   that is this make's sets its flag, the others are passed over one by one, `t` is refused. A word with any other
   character is passed over whole. `test_make.c` (the check that asserted the loss with `kRd` is corrected) and
   `test_make.py`: six such words are dry runs, and GNU make itself with `-nR` and `-n -d` over a line `+@surfos-make
   -f sub.mk` builds nothing through it.
2. *A remembered "can be made" picked a circular rule.* Gone with the remembering; both of the review's makefiles are
   corpus cases (`circle-avoided`, `circle-avoided-remembered`) and in `test_review3()`.
3. *The chain limit stopped builds that needed nothing.* No limit: `chain-nine-nothing-to-do`, `chain-twelve`,
   `chain-long-source`.
4. *The choice of rule depended on the goals' order* where GNU's does not: `goal-order` (`y.s1` both ways).
5. *`-n` said "No rule" where the real run works:* under `-n` a target whose commands would have run counts as made
   (`dry-run-made`).
6. *`$(call builtin)` with too few arguments* stops with the function's own message, except a function that takes none
   of necessity (`firstword`, `dir`, `strip`, `origin`, ...), which gives nothing: GNU 3.81 and 4.3 alike
   (`call-too-few`; the test that asserted an empty `$(call subst,a)` is corrected).
7. *A macro of the command line whose name begins with `-`* (`make -- -n=1`) stays a macro on the way down: written
   with a `\` before it, and a word that begins so is a macro when read back (`dash-macro`).
8. *`-p` under `MAKEFLAGS += -r`* no longer lists the built-in suffix rules as in force.
9. *Trivia:* `.PRECIOUS: ./%.o` is `%.o` (`precious-dot-slash`); a refused allocation while `MAKEFLAGS` is read back is
   said; the two untrue lines of this account are corrected where they stood (second fix round).

**Which tests fail on the code as it was** (48494035: the host tool built from it, run through this round's
`tests/test_make.py` against GNU make 3.81): 6 of the 10 new checks of the program itself, 35 runs of 18 of the 20 new
corpus cases, and 98 of the 500 generated runs. Two new cases pass there, and are here to pin what the old search
also did: `search-failed-first` and `search-higher-rule-wins`. `test_make.c`'s new checks cannot be built against the
old library (its structures changed); finding 8 was asked of the old tool by hand (`-p` under `MAKEFLAGS += -r` listed
five built-in suffix rules, now none), and the case folding is new code.

**FAT and the case of a suffix.** FAT finds `x.S` when asked for `x.s`, and `.s` comes before `.S` in `.SUFFIXES`, so a
file to be preprocessed went to `as`. `struct mk_host` says whether the file system folds case (`main.c`: yes on SurfOS,
no on the host tool, where nothing changes). When it does and the file a rule's `%` prerequisite names is there, the
folder is read (`mk_host.list`, as `$(wildcard)` does) and the name taken as the folder has it: letter for letter, it
is the rule's; in another case but ending exactly in the rule's suffix (`X.s`), it is the rule's and the commands get
the folder's spelling; ending in the suffix in another case (`x.S` for `.s`, `x.C` for `.c`), it is not this rule's
file. So `x.S` gets the `.S` rule (`$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<`, which is not GNU's line: SurfOS's cc
preprocesses it itself and there is no `ASFLAGS` for it), `x.s` the `.s` rule, whichever is asked for first; and with
only a rule for `.c`, a file `x.C` is nobody's (there is no built-in rule for `.C`). `test_make.c` has it on a host
that folds and on one that does not; the smoke block asks `/hda1` (`x.S` with a `#define` in it is cc's, `y.s` is
as's: `make -n`, since this branch has no cc).

**Left open, with what was measured.**

- *A missing file in the middle of a chain was made here and left by GNU make.* Put to the integrator, who decided
  for GNU's way: done, "Chain files" below.
- GNU make deletes the middle files and says `rm`; it remakes a makefile and an included file and reads again; its list
  of built-in rules is longer. As before.
- `MK_GRAPH_DEPTH`, 200 levels of prerequisites below one target, is unchanged: a chain of 1,500 pattern rules is found
  and then refused there, with the name.

**The gates of the third fix round** run on the commit that holds this account, the branch's tip; their lines (checks
counted, exit codes) are in the round's report to the integrator. A commit cannot hold the result of its own gate, and
this account no longer promises a later one.

## Chain files (after the third fix round)

The integrator's decision on what the third round left open: do as GNU make and its manual ("Chains of Implicit
Rules"). Done in `mkbuild.c`'s `update()`; the search is untouched but for one flag.

(How `update()` does this changed in the fourth fix round, which has it in two passes; the rule and what GNU make was
asked stand.)

**The rule.** A file that the search found its rule as some rule's missing prerequisite, and that no makefile names
(`mk_file.chain`), is not made for its own sake. When it is missing, `update()` brings up to date what it would be made
from and leaves it *waiting*, with the time of the newest file below it as its own (through any number of waiting files
in a row). What is made from it is then out of date only when it is missing itself or not newer than that time, or for
any other reason; only then are the waiting files among its prerequisites made (`make_waiting()`), the ones below them
first, just before its own commands. With `all: x.c`, `%.c: %.b`, `%.b: %.a` and a file `x.a`: build, remove `x.b`,
run again: nothing to do, and `-n` and `-q` say so (status 0). `x.a` touched: `x.b` and `x.c` again. A file that is there,
whose rule goes through a middle file that was never built, is left alone while it is newer than the chain's sources.
`-B` makes everything. `-t` stays refused, as before.

SurfOS's rule for times goes through the missing file as through any other: a top that is as old as the chain's source
is out of date (`test_chain()` in `test_make.c`, which GNU make cannot be asked).

**What GNU make was asked** (3.81 and 4.3, 22 new corpus cases: `chain-*`, `secondary-*`, `intermediate-named`,
`special-named-*`; none was known from reading). The generated makefiles, 1,750 against each GNU and each twice, make
the same targets by the same rules with the same status: no difference.

- *The order.* The files that waited are made after the prerequisites that do not wait, in their own order, also when
  the top is missing: `%.t: %.b e.out` with `%.b: %.a` and an explicit `e.out:` gives e.out, x.b, x.t. So a waiting file
  is never made at its place in the list; this make does the same.
- *Two tops.* A waiting file under two targets is looked at for each: with `x.t` newer than the source and `x.u` older,
  `make x.t x.u` makes x.b and x.u and leaves x.t; `make x.u x.t` makes all three (x.b is there, and new, when x.t is
  looked at). Both GNUs, and this make.
- *A rule without prerequisites* in the middle (`%.g:`): nothing below is newer, so it is not made while the top is there.
- *A middle file that a makefile names* (`extra: x.b`) is no chain file: missing, it is made, and the top after it.
- *`.SECONDARY` and `.INTERMEDIATE`*, which were taken without effect, do what GNU make does with them as far as this
  rule goes: the files they name wait like chain files, and after `.SECONDARY:` with no names every target does, but a
  phony one and a goal. This was not asked for; the corpus made it necessary: fifteen of its cases say `.SECONDARY:` to
  keep GNU make from deleting, and there GNU make's order (every waiting target after the phony ones, explicit ones
  included) and its errors differed from this make's as soon as chain files waited and explicit targets did not. A
  name with no rule that waits is a mistake only when it is needed: `.SECONDARY:` / `all: a` / `a: b zz` with `a` there
  and newer than `b` is "Nothing to be done" in GNU make, though nothing makes `zz`; and when `a` must be made, `b` is
  made before `zz` is found out. A target that waited under another and is a goal itself later in the run is made then
  (`secondary-goal-later`). Deleting stays as it was: nothing is deleted, `.INTERMEDIATE`'s files neither.
- *A name under a special target ought to exist.* Found on the way: `.INTERMEDIATE: x.b` (or `.SECONDARY`, `.PRECIOUS`,
  `.SILENT`, `.IGNORE`) names x.b in a makefile, so `%.c: %.b` applies before `%.c: %.z` although only x.z is there.
  This make passed such names over in the search; it does not now (`special-named-*`).

**The differential has no excused class left.** `tests/test_make.py` fails on any target that only one of the two
makes. A corpus case can say `@gone NAME...` before a run: files GNU make deletes when the run ends, saying `rm`; the
line is taken out of GNU's output and the files out of this make's folder before the two are compared (so the plain
shapes are compared whole, without `.SECONDARY`).

**What it disturbed.** Two expectations of `test_review3()` changed with the rule, both to what GNU make prints: seed
124971 no longer makes x.d, x.a and x.b (files in the middle that are not there, below an x.b that is), and in the
"impossible" makefile the explicit `y.b` is made before the chain y.d, y.c, y.a. The corpus case `search-impossible`
failed until `.SECONDARY:` alone meant what it means (above). Nothing else moved: the other 180 cases that
were there before pass as they did.

## The fourth fix round

The fourth review (48494035..6724de13) found the search's two unwritten behaviours, the plain chain logic and the FAT
folding right everywhere it looked, and the new chain-file code wrong under `-k`; its generator found what this track's
could not, because that ran plain and `-n` only, once, with recipes that always succeed and write. So the test came
first (commit 9d81974e, the test alone, which fails on the code as it was).

**The extended differential** (`tests/test_make.py`, `--shaped N`, 100 in `make unittest`). A makefile of many shapes
from a number: several rules for a pattern, prefixes, rules for any name, prerequisites without `%`, order-only ones,
rules without prerequisites or without a recipe, suffix rules with `.SUFFIXES`, explicit rules with a recipe and
without, static pattern rules, phony targets, `.SECONDARY` named and alone, `.INTERMEDIATE`, `.PRECIOUS` (a name, a
pattern), `.DEFAULT`, names in a folder, the goals in any order or none, files 10 seconds apart in any order of age.
A recipe says which rule it is and what it was given, and then writes its target, does not, or fails (`touch nodir/$@`
with no folder `nodir`): only `echo` and `touch`, inside the case's own folder. Each case is run plain, `-n`, `-q`,
`-k`, `-B`, `-B -n`, `-k -n`, `-k -B` from the files as given, and plain, `-n`, `-q` again after a first plain run, the
files it wrote set 10 seconds apart in the order written, and some files touched or removed: 11 pairs of runs. Compared:
the status, the recipes run and their order (the makes' own lines are left out: the wording was not asked), the files
afterwards, but for the files GNU make deletes when it ends. A difference is taken to its smallest by removing rules,
files, goals and changes one at a time while it still differs, and printed so. The makefile gets a line `mk: ;`:
GNU make would otherwise look for a way to make the makefile, which this make never does. Not in the generated
recipes: `$?` and `$|` (corpus cases have them).

**On the code of 6724de13**, against GNU make 4.3: 500 cases, 5,482 pairs of runs, 151 differ, in 48 cases (and 47
more runs are in the class excused below). By the way they were run: 42 are `-q`'s status (M8), 36 are under `-B`
(S2, and `.DEFAULT` not run for a file that is there), 17 under `-k` (M1, M2, and two things beside them: a failed
prerequisite that is not there not counting as a reason to make its target, and a failure seen through a missing
file failing the target above it), the rest plain and `-n` (a suffix rule in a pattern rule's place, M5; files that
wait and are there, M6, S3; `-n` against the real run, S1). Not every item was looked for among them one by one;
each has a corpus case with the review's input, and the 22 cases written for the review's items fail on that code (15
against GNU make 3.81 on the Mac, the 7 that need GNU make 4 against 4.3); a 23rd came later (`suffix-rule-taken-away`).

**After the fixes**, against GNU make 4.3 in the devenv: 2,000 cases, 22,000 pairs of runs: none differ, and 13 runs are
in the excused class. (On the way the test found two more faults in the fixes themselves, both in `-q`: M8 below.)
Against GNU make 3.81 on the Mac, without prefix and folder patterns: 540 cases, 5,940 pairs of runs: none differ, none
excused (one fault more was found there on the way: M5 below).

**The excused classes**, each named in the test (`shaped_excused()`), counted and printed at the end of a run:

- *`-B` with `.SECONDARY` or `.INTERMEDIATE`: the order in which files that wait and are there are made* (13 of the 22,000 runs against 4.3). The
  plain S2 is fixed: under `-B` the files that wait are made after the others. What is left is GNU make's order when
  a file that waits is already there: it went three ways in three probes (made in its turn when its rule is the
  makefile's, after the others when the search found its rule, at once when one of its own prerequisites is missing),
  and no rule was found that holds. It changes the order of the recipes, and so which of them run before one fails;
  it never changes what a `-B` run without a failure makes. Inputs: `.SECONDARY:` / `all: x.a x.c` / `%.e: %.d` (fails)
  / `%.a: %.c` / `x.a: x.e`, files x.d x.e, `-B`: GNU make says "No rule to make target 'x.c'" at once, this make runs
  x.e's recipe first. And `.SECONDARY:` / `all: x.c x.a d/y.c` / `%.c: %` / `%: %.b` / `%.b: %.c`, file x, `-B`: the
  same eight recipes, x.b and x before all.c and all.b in GNU make, after them here.
- *GNU make 3.81's `-q`* ends the run at the first target out of date, where 4.3's and this make's end only that goal:
  let pass only when the oracle is 3.81 (the Mac).

**The items.**

- **M1, M2, S2, S3, M6, M7 (the files that wait)**: `update()` is rewritten as what GNU make does, in two passes over a
  target's prerequisites (`mkbuild.c`, the comment before `waits()`). The first updates each prerequisite that does not
  wait and only looks through each that waits and is missing; below a missing file, a waiting file that is there is
  looked through too, by its time and then by what is below it (M6, S3). Only when the target must be made does the
  second pass make the ones that were looked through, for real: so they come after the others also under `-B` (S2)
  and under `-k` after another prerequisite failed (M2), and one whose own prerequisite failed is not made (M1: it is
  an ordinary update now, with its failures). A waiting file is looked through anew for every target, also after its
  recipe ran and did not write it (M7). There is no "waiting" state left to go stale.
- **M3**: the rule whose `%` matches least counts the folder for a rule whose target has no slash, as 4.3 and the manual.
- **M4**: a pattern rule with prerequisites and no recipe is no rule: it makes no name "have a rule", so `%: %.in` still
  applies; it only takes the same rule away.
- **M5**: a suffix rule never takes the place of a pattern rule that says the same, in either order: the pattern rule is
  found first and the suffix rule left out. A pattern rule without a recipe takes the suffix rule away, a built-in one
  and a makefile's own (the test found the second against 3.81, case 384: `.SUFFIXES: .b .a` / `%.a: %.b` with no
  recipe / `.b.a:` with one is "No rule to make target 'x.a'" in both GNUs; `suffix-rule-taken-away`).
- **M8**: under `-q` a target that is out of date is a failure of a kind of its own that only goes up: no more
  prerequisites of the target above it are looked at, the ones that waited still are (a name with no rule among them
  is said), and so on upwards; then the next goal has its turn, and under `-k` everything is looked at. Status 2 only
  when a recipe failed or a target had no rule, else 1 when anything is out of date. A first version ended the goal on
  the spot; the makefiles of every shape found it wrong against 4.3 (`all: d/y.c y.c px.c` / `%.c: %.d` /
  `.SECONDARY: d/y.c`, file y.d, `-q`: GNU make says "No rule to make target 'd/y.c'", status 2) and it was replaced
  (`question-waiting-no-rule`). The test then found the second version short by one thing (`all: y.c x.a x.c` /
  `%.c: %.b` / `.SECONDARY:`, files y.c then y.b, `-q`: x.a, which waits and stands *after* the target out of date, is
  still said): the second pass takes every prerequisite that waits (`question-waiting-after`).
- **S1**: under `-n` and `-q` only a target whose recipe has lines counts as made.
- **S4**: two pattern rules with the same target and the same names after it are one rule also when a name stands after a
  `|` in one of them; the later replaces the earlier, prerequisites and all.
- **S5**: `VPATH = ...` gets `file:line: warning: VPATH is not supported: files are looked for where they are named`;
  `a b &: c` is refused with its line, like `::`.
- **Nits**: the table of names grows (four times the buckets at four names to a bucket: 30,000 targets against 60 rules,
  1.8 million names, take 4 seconds where they took 87); `$|` leaves out a name that is a normal prerequisite too;
  `$?` leaves out a phony prerequisite after `.SECONDARY:` alone (4.3's; a chain file made and not written is out of it
  since M7); `MAKEFLAGS=" -- -n=1"`, as a GNU make 4.3 above writes a macro named `-n`, is the macro (3.81 writes
  `MAKEFLAGS=-n=1`, which is `-n` to itself too).
- **Also found by the test and fixed**: `.DEFAULT`'s recipe runs under `-B` for a file that is there and has no rule; under
  `-k` a prerequisite that failed and is not there is a reason to make the target's waiting files (the target itself
  is still not made); a failure seen only through a missing file is none unless that file is made.

**Not generated**, said here rather than excused: a suffix rule whose two suffixes are the same (`.a.a:`, which GNU make
does not take as a suffix rule), and the things the review named as not asked (the makes' own wording, `%x.o` with an
empty `%` in a folder, 4.3's own fault with `%.a: t3 x.e` / `%.a:`, the empty-recipe `-q` case, which dependency a
cycle drops under `.SECONDARY`): none of them came up in the cases run.

**The gates of the fourth fix round** run on the commit that holds this account; their lines are in the round's report.

## For the integrator

- The `Makefile` and `tools/qemu-run.py` changes are pure insertions at the brief's places.
- rt's stage 2 block ("a second `make` that does nothing") holds because of the wait. A harness that runs the host tool
  many times may want `--no-wait`.
- For `CLAUDE.md`'s list of `make unittest`: `test_make` and `tests/test_make.py` (make against a world of its own and
  against GNU make). For the layout: `user/make/`.
- On the laptop: nothing was tried. What is worth a look there is only the clock: the wait reads `time()` and files'
  times, which on the laptop come from the same CMOS clock as in QEMU.

## Where the code comes from

Written for this track, from descriptions of behaviour, not from any make's source (none was opened): POSIX's `make`
(the utility's page: macros, inference rules, the special targets, `-q`'s status), the GNU make manual (the chapters on
how makefiles are read, rules, recipes, variables, conditionals, the functions' descriptions, "Implicit Rule Search
Algorithm", "Summary of Options", the error messages' list), and GNU make 3.81 and 4.3 run as black boxes: their `-p`
output for the built-in macros' names and values, and the corpus for everything the manual leaves open (the order of
prerequisites when several rules name a target, which blanks `ifeq` keeps, when "Nothing to be done" is said and when "is
up to date"), and, in the third fix round, for what the rule search does beyond the manual: found by makefiles made to
show it, never by reading. The heap sort and FNV-1a are textbook. `user/libsurf/system.c` and surfsh were read for what a recipe line
can say.
