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
| `tests/test_make.py`, `tests/host/make/*.mkt` | the comparison with GNU make, and its corpus of 152 cases |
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
.SILENT .IGNORE .DELETE_ON_ERROR .PRECIOUS .EXPORT_ALL_VARIABLES` (and `.SECONDARY .INTERMEDIATE .NOTPARALLEL .POSIX`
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
can set a file's time). Taken without effect, because they do not change what is built here: `.SECONDARY`,
`.INTERMEDIATE` (nothing is ever deleted), `.NOTPARALLEL`, `.POSIX`, `-j` (one command at a time is always a correct
build). Not known at all, and said in the page: `VPATH` (a macro like any other: the build then stops with "No rule to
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

**The search for an implicit rule** is the algorithm of GNU's manual ("Implicit Rule Search Algorithm"): rules whose
target matches; `%`-alone rules not tried for a name with a known suffix or one another pattern matches; first a rule
whose prerequisites all exist or are named in a makefile, then one whose missing prerequisites another rule can make.
Among those that apply the one whose `%` matched least, then the first (GNU 4's order; 3.81 takes the first). Chains are
at most 6 rules, no rule twice in a chain, at most 100,000 rules and names tried for one target (giving up is said). Files in the middle of a chain are
**not** deleted afterwards (GNU prints `rm x.c`): nothing `make` did not write is removed, and with FAT's times a deleted
file in the middle would be rebuilt every time.

**`makefile` and `Makefile`** (and since the fix round `GNUmakefile` before them). On FAT the two are one file. `main.c` reads the folder and takes the spelling that is
there (`makefile` first, as POSIX orders them), so `MAKEFILE_LIST` and the messages name the file as it is called; any
other spelling (`MAKEFILE`) is found by `stat` and read as `makefile`.

**Memory.** Names, rules and recipes come from chunks freed all at once (`mk_alloc()`); a macro's value is a block of its
own, since it is replaced as often as it is set. Every allocation is checked: a failed one says `make: *** out of
memory.  Stop.` once and ends the run with status 2. `test_make` refuses every allocation of four runs in turn (275 of
them in the largest) and checks that nothing is left after any run.

**Limits** (`mk.h`), each with a message and the line: a makefile 4 MB, a line or a value or one line's expansion 1 MB, a
name 1024 bytes, references 64 deep, 5,000,000 steps to expand one line (so a `foreach` in a `foreach` that makes no text
ends), includes 16 deep, conditionals 64 deep, prerequisites 200 deep, a wildcard 4096 names, `call` 32 arguments.

**Recursion that the input drives** is in four places, each under one of those limits: `mk_expand()` (64 levels of about
2 KB), `update()` (200 levels of about 100 bytes), `search()` (6), `mk_read()` for includes (16, the reader's state on the
heap). A makefile with a 0 byte in it is refused: everything after reading is C strings.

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
- **Several pattern targets in one rule, `::`, `vpath`/`VPATH`, archive members, secondary expansion.** Not in the brief.
- **Remaking makefiles.** GNU remakes an included makefile that has a rule and starts again. SurfOS has no `exec`; an
  `include` of a file that is not there is an error, `-include` passes it over (dependency files work: the corpus's
  `dependency-files` and `project`).
- **`-t`.** No program can set a file's time.
- **`-j`.** Taken, and ignored.

## The tests

**`tests/host/test_make.c`** (17,843 checks; `make unittest`): the files but `main.c` against files, a clock and
commands of the test's own. The time rule at older, equal and newer; `$?`; the wait (4 waits for a two-level build of
fresh sources, none when commands take their time, 3 for a clock that stands still, none under `-n` and `-q`), and that
the second make then does nothing; the bare rule's repeat under `--no-wait`; a prerequisite ahead of the clock, said
once; failures with and without `-k` and `-i`, a command that cannot start, no rule, no targets, no makefile; a circle;
`.DELETE_ON_ERROR`; the commands' environment; `-p`; 34 makefiles that are refused or mistaken, each with its file and
line; every limit; four runs with every allocation refused in turn; the review's findings, each one (`test_review()`);
the command line and `MAKEFLAGS` there and back; the matchers and the sort; 14,800 makefiles of the corpus damaged at
random and 2,000 made of pieces of the language in any order. Under the Mac's sanitizers (address and undefined) by hand,
as its header says: clean, also with `long` (20 times the damaged makefiles: 337,043 checks, 9 seconds).

**`tests/test_make.py`** (`make unittest`): the host tool against GNU make, process against process, on the corpus: the
same files with the same times and the same command line, then the same standard output, status and files afterwards.
**152 cases; 286 runs against GNU make 4.3 in the devenv, 264 against 3.81 on the Mac (12 cases need 4): none differ.**
The test drives the times so that neither the rule nor the wait shows: files start 10 seconds apart; after every run the
files that run wrote are set 10 seconds apart again in the order the oracle wrote them, in both folders alike; this make
runs with `--no-wait`. Standard error is not compared (the wording is each make's own), only that this make says
something whenever its status is 2. Then 9 checks of the program alone, which no other make can be asked: `$(MAKE)` when
make was started by a relative path (after `-C`, after a command's `cd`), and `MAKEFLAGS` as GNU make leaves it.

**The smoke block** (`echo tc-make`, 12 steps, one check): on `/hda1`, a makefile with a macro, a pattern rule and phony
targets, written with `printf`; `-n`; the build (`cp`, `cat` and a redirection); **a second make with nothing to do**;
one changed source rebuilding one object; `-q` at 0 and at 1; a failing command with `make: *** [bad] Error 1` and
status 2; `$(shell)` through surfsh, `$(wildcard)` over a FAT folder, `$(SHELL)`, and a command continued over two
lines; a mistake with its file and line. It adds about 12 seconds to a smoke run, 5 of them the waits.

**The gates** of the first round, on the tree of commit bd5c280b: `make unittest` in the devenv passed whole; `make
test-all` through the lock passed, 559 smoke checks and 51 of the Files test at -O0 and again at -O2. The smoke block
alone passed 4 times of 4 at -O2 and 2 of 2 at -O0 with the machine loaded (five other tracks building).

## The fix round

An independent review of 9f54d1b9..31626a5d found no memory corruption, crash, hang or leak (11 million random makefiles
under the sanitizers), and the faults below. Each "must fix" has a test that fails on the code as it was (checked by
building the new tests against the old `user/make/`: 24 checks of `test_make` and 22 of `test_make.py` failed there).

1. **`.PRECIOUS` was taken and ignored, and `.DELETE_ON_ERROR` deleted what it named** (data loss). It is obeyed: a
   target `.PRECIOUS` names is never deleted. The forms are GNU's, asked of both GNUs by the corpus (`precious`,
   `precious-forms`): a pattern there (`%.o`) is about the files in the middle of a chain, which this make never deletes;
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
up to date"). The heap sort and FNV-1a are textbook. `user/libsurf/system.c` and surfsh were read for what a recipe line
can say.
