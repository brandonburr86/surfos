# The C toolchain, track as: the assembler

The account of `as`, for the review and the integrator. Brief: `2026-11-22-c-toolchain.md` ("The assembly both sides agree
on", "as: the assembler"). Branch `tc/as`, cut from the foundation 9f54d1b9.

## What was built

`as [-o out.o] [--32] [file | -]`: AT&T i386 assembly into an ELF32 relocatable object. The stage is a library in
`user/cc/as/` with the one entry point `as_run()` of `user/cc/tc.h`, no system call in it, and a small `main`.

| File | What |
|---|---|
| `as.h` | the design in a page; every structure and limit |
| `as.c` | `as_run()`: the text into statements (comments, strings, `;`, cpp's line markers), labels, messages, memory |
| `expr.c` | expressions: `add - sub + number`, 64-bit numbers with GNU as's three levels |
| `dir.c` | the directives |
| `insn.c` | operands; the row of the table an instruction fits; its bytes, ModRM and SIB |
| `optab.c` | the table: 428 rows for 251 mnemonics, each form once, in the order of the names (found by halving) |
| `sym.c` | symbols, sections, numeric labels, the names' indexes (balanced trees), what goes into a section |
| `out.c` | `.set` settled, the layout (which jumps are short), fixups into bytes or relocations, the ELF object |
| `main.c` | the program: options, the file or standard input, the object saved whole (`saveutil.h` on SurfOS) |
| `rootfs/man/as.txt` | the manual page |
| `tests/host/test_as.c` | the host test; also `--dump`, `--asm`, `--each` for the oracle |
| `tests/host/as/` | the corpus, GNU's dumps of it, `gen.py` (the generated part), `oracle.py` (GNU's tools on all of it) |
| `Makefile` | `USER_PROGS += as` and its block; `$(BUILD)/host/tc/as`, `test_as`, `unittest-tc-as`, `tc-as-fixtures` |
| `tools/qemu-run.py` | a smoke block, marker `echo tc-as` (9 steps) |

It takes everything the brief lists and, because a table makes each a line: `rol ror rcl rcr`, `bt bts btr btc bsf bsr`,
`xadd cmpxchg bswap` (the 486's), `pusha popa pushf popf`, `in out`, `enter`, `loop loope loopne jecxz`, `int3 into iret
ud2 cpuid rdtsc`, `clc stc cmc std cli sti lahf`, `cmps lods scas`, `repe repne lock`, the whole x87 of the 486 (`fcom
ficom fiadd... fsqrt fsin fcos fptan fpatan fprem frndint fscale fxam fldpi... fnstenv fldenv fnsave frstor fninit fbld
fbstp ffree`), and the directives `.pushsection .popsection .previous .hidden .internal .protected .fill .int .value
.2byte .4byte .8byte .hword .equ .balign`. Eleven SSE mnemonics are there only because `user/bin/fputest.c` has them in
inline assembly, and the brief wants all of GCC's output of `user/bin` assembled; the toolchain's own compiler never writes
them.

On SurfOS the program is 372 KB in the initrd as every program is built (`-g`, not stripped).

## Decisions a reviewer would ask about

**One reading of the text, then a layout.** The brief says two passes or as many as the jumps need. Here nothing is parsed
twice: a section is its fixed bytes plus a list of insertions between them (a jump to a label, an alignment, a large
fill), and a place is two numbers, the offset in the fixed bytes and how many insertions come before it. Its address is
the offset plus a running sum, so a layout pass is one walk over a section's insertions, however long the text. Fields that
wait for addresses (a symbol's value, a difference of labels) are fixups, resolved once the layout stands.

**Which jumps are short.** Every jump to a label of its own section starts short and only ever grows. Without an
alignment between a jump and its target more bytes can only push them apart, so one that is out of reach is made long at
once. With one, padding may shrink as what stands before it grows: a jump out of reach by more than all the padding in
between is made long at once too, and of the rest a pass makes long only the first and lays out again. On everything
without such an alignment this gives GNU as's sizes exactly: the whole corpus, GCC's -O0 output of all 68 programs
included, is byte for byte GNU's. On GCC's -O2 output (aligned loops) 66 of 68 objects are byte for byte GNU's and two
(`diff`, `sed`) differ in a jump each, where SurfOS's as found the shorter form that GNU missed: 16 bytes less in one
function of `sed`, the same size in `diff` (a short jump and three bytes more padding). The oracle compares those two by
what they mean (below). Text built to need a pass a jump is bounded: after `AS_WORK_MAX` (20 million) steps every jump out
of reach grows each pass, and after 100 more passes everything still short does; `test_as` builds such a text (4000
jumps) and checks that every jump lands on its own aligned target.

**GNU's choices, found from its objects, never its source.** Where Intel's manual gives several encodings, or ELF leaves
a choice, this does what GNU as 2.40 does, so that the oracle can compare bytes and so that `ld` (GNU's or SurfOS's) sees
what it expects. Each was found by assembling small files and reading `objdump` and `readelf`: the sign-extended byte form
before the full immediate; the accumulator's short opcodes; `mov` to and from a bare address as A0-A3; `xchg` with `%eax`
as 90+r; `int $3` as CC; a displacement of 0 dropped but for `%ebp`; the operand-size prefix before `rep`; the no-op
instructions GNU pads code with (and a jump over them past 20 bytes); `.comm`'s default alignments (the smallest power of
two that holds the size, at most 16; `.lcomm` the largest the size holds, at most 8; a `.local` `.comm` none); a `.set`
alias taking the type and size of what it names; a second `.comm` of a name leaving the first (with a warning); a fill of
0x90 in code padded as code is; a symbol that only `.type`, `.size` or `.hidden` names still entered as undefined;
relocations against a local symbol as its section's symbol with the
address in the field, except that a reference with an addend into a section with flag `M` keeps the symbol (and so a `.L`
name appears in the table); a `call` to a global of the same section relocated, a `jmp` to it settled.

**AT&T's `fsub`/`fdiv` quirk.** `fsub %st, %st(i)`, `fsubr`, `fdiv`, `fdivr` to `%st(i)` and the popping forms have the
opcodes AT&T assemblers have always given them, which Intel's manual lists under the reversed names (DC E0+i is `fsub`
here, `fsubr` there). GNU as and GCC count on it and so does `objdump`; **cc1 must write these as GCC does**, or the
operands come out swapped. `optab.c`'s header says it, and `forms.s` holds every form against GNU's bytes.

**Stricter than GNU where GNU guesses.** No size is guessed: `inc (%eax)` and `fld (%eax)` are errors (GNU assumes a size
and warns). An immediate must fit its operand: `movb $300, %al` is an error (GNU cuts it, mostly with a warning; a data
directive's value is cut with a warning here too, as `.byte 256` is in GNU). `jmp %eax` without its `*` is an error (GNU
warns). An undefined `.L` label is an error (GNU would make it another file's symbol, which no file can define), and
so is a `.local` name that is used and never defined (GNU makes it global and undefined). The brief's rule, "an error
with the line, never something silently ignored", decided each.

**Numbers are 64 bits, with GNU's levels.** `1+2<<3` is 17 here as in GNU as (`* / % << >>` bind tightest, then `| & ^`,
then `+ -`), `>>` is logical, and `.quad` takes a 64-bit number. Addresses and sizes are 32 bits in `unsigned long`, each
bounded before it is added to, so a 64-bit host and SurfOS write the same bytes: `test_as` passes with the same kept
bytes on the Mac (64-bit) and built `-m32` in Docker. 64-bit division is done by shifting and subtracting in `expr.c`:
GCC's `/` on `long long` calls libgcc, which a SurfOS program does not link, and so the first build failed at `__divdi3`.
The toolchain's `libcc.a` will have it, but the assembler does not need to wait for another track.

**Messages.** `file:line: error: text` through the caller's sink; the line is the text's own, or what cpp's markers say
(`# 12 "crt0.S"`), and after GCC's `#NO_APP` the text's again. An instruction the table lacks: "`frobl' is not an
instruction this assembler has". Operands it has no row for: "`movl' does not take these operands; `mov' takes: address,
%eax; %eax, address; reg, reg/mem; mem, reg; $n, reg; $n, mem", the brief's "what it does have". A run stops after 20
errors (tc.h).

**Untrusted text.** The text is at most 16 MB; a section 1 GB (said before any such allocation: a `.skip` of a gigabyte
is an insertion, not bytes); 30000 sections; 1024 different numeric labels; expressions nest 64 deep (parentheses and
signs are the only recursion the text drives); a chain of `.set` 64 long; `.pushsection` 16 deep; an alignment at most
1 MB; a NUL byte, an endless comment, a string cut by its line are errors. Every allocation is checked: `test_as` refuses
each allocation of eight runs in turn (status 2, "out of memory" once, nothing left allocated, nothing written), and
damages text 3000 times (30000 with `test_as long`) under the sanitizers on the Mac.

**Nothing between runs.** No static is written; the tables are `const`. `as_run()` appends the object to the caller's
buffer and takes it back off on any error. The symbols' and sections' order in the object is the order the text named
them (the indexes hold numbers, never pointers), so the bytes do not depend on the host.

**The object.** `.text`, `.data`, `.bss` always, then the text's sections in order, each one's `SHT_REL` right after
it, `.symtab` (`.file`'s symbols, the section symbols that a relocation names, locals, then globals), `.strtab`,
`.shstrtab`. `.ident` makes no `.comment`. Since the fix round `.note.GNU-stack` is a section like any other, and the
object's bytes do not depend on the name the caller gave the text (below).

**`saveutil.h` on SurfOS, plain calls on the host.** `main.c` writes the object beside its name and renames it, through
`user/bin/saveutil.h` as every SurfOS tool does; `saveutil.h` needs SurfOS's `stat`, so the host build (`-DTC_HOST`) does
the same with `open`, `write`, `rename`. It is the one `#ifdef` in the stage.

## What is left out, and why

- **Out of the brief's scope, refused with a message:** macros, `.if`, `.rept`, `.org`, `.incbin`; debug information
  (`.loc`, `.uleb128`: `cc -g` is "accepted, said once" and writes none); position independent code (`foo@PLT`, `foo@GOT`
  are named in the error); 16-bit code and addressing (`(%bx)`, `jmp *%bx`), segment, control, debug and MMX registers;
  instructions newer than the 486 (`cmov`, `fucomi`, as the brief has it); section flags other than `a w x M S` and
  groups; subsections; floating-point directives (`.float`, `.double`: GCC writes floats as `.long`).
- **A symbol's address in one or two bytes** (`.byte sym`, `movw $sym, %ax`, `loop` to another file's label): the brief
  has `R_386_32` and `R_386_PC32` only. GNU writes `R_386_8`/`R_386_16`/`R_386_PC8`.
- **`.set name, other_file's_symbol`** (GNU makes relocations against the other symbol): an error, never met.
- **GNU's single-operand forms** `fnstenvs`, `fsavel` and their like (a suffix on the environment instructions).
- `only-gnu.txt` counts every line of the generated corpus that GNU as takes and this refuses, by reason: 1015 of
  102965 candidates, all of the kinds above (664 an address in one or two bytes, 319 an immediate that does not fit, 24
  suffixed environment instructions, 6 `loop`/`jecxz` to another file's symbol, 2 `jmp`/`call *%bx`). Nothing is taken
  here that GNU refuses (`only-surfos.txt` is empty). 1168 more lines GNU takes with a warning and this refuses (no size,
  an immediate cut).
- **The manual page's SEE ALSO** names only `file` and `od`: `tests/test_man.py` wants every name there to have a page,
  and `cc`, `cpp`, `ld`, `nm` are other tracks'. For the integrator to add.

## Tests

`make unittest` runs block `unittest-tc-as`:

- **`test_as`** (9011 checks; on the Mac under `-fsanitize=address,undefined`, and in Docker built `-m32`): the table's
  shape (the names in rising order, each row sound, each name found); 25 texts' bytes by hand; 91 mistakes, each with its line and words,
  status 1, nothing written; the object's header and tables field by field; directives that are dropped and `.file`'s
  symbols; two runs in a row and an object appended to a buffer that holds something; every allocation refused in turn
  on eight texts (863 refusals, up to 249 in one text); the index's bound on 120000 names of three kinds; every limit
  reached, with the pathological layouts; **the kept corpus, 17 texts, against GNU's bytes**; 3000 damaged texts.
  Every text reaches the assembler in a block of exactly its size, so that a read past its end is seen.
- **`oracle.py`** (Docker, where GNU as is; it says that it skips on the Mac): GNU `as --32`, `objdump -d -r` and
  `readelf -S -s -r` on **145 texts**: the generated corpus (`forms.s`: 5789 instruction forms that both assemblers take,
  out of 102965 candidates of every mnemonic with every suffix against 22 kinds of operand and every pair; `addr.s`: 1560
  memory operands; `imm.s`: 1773 immediates at the edges of 1, 2 and 4 bytes; `regs.s`: 964 lines with every register in
  every place), the hand-written `syntax.s`, `sections.s`, `relax.s`, `assign.s`, `crt0.S` after cpp, and GCC's output of the 68
  programs of `user/bin` that compile alone (all but `sha256sum`, which needs Mbed TLS's headers) at -O0 with the brief's
  flags and again at -O2 with `-ffunction-sections -fdata-sections`. 143 agree instruction for instruction, in sections,
  symbols and relocations, and byte for byte; the two of "Which jumps are short" agree by meaning (the same instructions
  but for padding, every code address as the number of its instruction, data byte for byte), and that comparison is
  itself checked on objects made to differ.
- The bytes kept for the Mac (`tests/host/as/*.expect`, 820 KB with the texts): all of the generated and hand-written
  corpus, `crt0`, and 8 of GCC's -O0 files chosen for holding the most shapes of instruction in the least text. `make
  tc-as-fixtures` in Docker writes them afresh into `$(BUILD)/tc-as-fixtures`.
- **Smoke** (`echo tc-as`, 9 steps): on SurfOS in QEMU, a text from a file and from a pipe into objects on FAT, the
  first instructions' bytes, two mistakes with their lines and status 1 and no object, an object kept when the new text is
  wrong, nothing left beside it, a wrong command line.

## Where the code comes from

All of it is new, written for this track: no third-party source and no new licence. Read: Intel's instruction set
reference for the 80486 and the opcode map and instruction pages of the later Software Developer's Manual (volume 2), for
every opcode, ModRM and SIB; the ELF specification (TIS 1.2) for the object's header, section headers, symbol table and
string tables; the System V ABI's i386 supplement for `R_386_32` and `R_386_PC32` and the addend in the field. GNU as's
manual for the syntax of AT&T operands and directives. GNU's tools were used only as the brief intends, as black boxes:
what `as --32` makes of a small text, read with `objdump` and `readelf`. No assembler's source was opened or reproduced
(GNU as, NASM, tcc or any other). The layout's rule for jumps across alignments is this track's own reasoning (the
argument is at the top of `out.c`), which is why it differs from GNU's in two of 145 texts. The names' index is an AVL
tree, written from the description of the structure (Adelson-Velsky and Landis, 1962; any algorithms text).

## The fix round

The review of 9f54d1b9..ee8ab191 found no wrong encoding, relocation or object on the brief's dialect, and these:

1. **A name set again** (`x = .` twice, `.set y, x` then `.set y, 7`) gave every earlier use the last value. Now a
   setting after the first makes a new symbol for the name and leaves the old one as it is, out of the object's table:
   what used the name keeps the value it had there, text before the first setting uses that first one, `x = x + 1` is
   the old x and one more, and the table has the last. That is GNU as's behaviour, measured on its objects for places,
   numbers, forward uses, a global and a weak name; `assign.s` holds it against GNU's bytes. (One order GNU gets wrong
   is not kept there: `.set g, a+1` before the labels that `a` is the difference of gives 1 in GNU for 0.)
2. **Names made to collide** turned the hash tables' lookups into walks (120000 labels: 24 s). Mixing the hash would
   not have been enough, since any hash with a small state lets a text make as many full collisions as it likes by
   joining colliding pairs end to end. The symbols' and sections' tables are now AVL trees over the names
   themselves: at most 1.45 log2(n) comparisons a lookup, whatever the names. `test_index` holds 50 comparisons a
   name for adding and finding 120000 names that collide in the old hash, and as many in rising and in falling order.
3. **A character's closing quote** (`'a'`) swallowed the next character: `.byte 'a'# c`, `.byte 'a';.byte 2`,
   `movb $'a'/* c */, %al` are taken now, and are in `syntax.s`.
4. **Signed overflow in the layout's sum**: done unsigned, as the rest of `out.c` was; the other arithmetic on the
   text's numbers was read again and is unsigned or bounded before it happens.
5. **The object's bytes depended on the caller's name for the text.** `as_opts.name` is for messages only now;
   `.file "name"` makes an `STT_FILE` symbol, one for each, as in GNU as (`.file 1 "x.c"`, the debug form, none), and
   the oracle compares them. tc.h's comment on `as_opts.name` is corrected on tc/integration (73df74c4).
6. **Messages**: a section or the object passing 1 GB is said at the directive that crossed the limit (the bytes are
   counted as they are written; an alignment or a jump that takes a section over is named by the layout); a data
   field too narrow for the distance to another section's symbol says that, not "this jump"; names set to differences
   are worked out in any order and through each other, and what is left (`a - label`, a circle) says what it is.
7. **Tests**: every text is handed over in a block of its exact size; the allocation sweep covers four corpus texts.
8. **`.note.GNU-stack` is kept** as the ordinary empty section it is: it costs nothing in the oracle (GNU's object has
   it too, and the comparison no longer leaves it out), and GNU ld warns of an object without one.

The second review confirmed the eight and left small things, done as a follow-up:

- **The order of the symbol table.** A name set again had moved to the table's end. It now keeps the place of its
  first naming (the new symbol takes the old one's slot). The dumps and the oracle no longer sort symbols: they are
  compared in the table's order, which is GNU as's on all 145 texts: locals and then globals, each in the order the
  text first named them. Two things were measured on the way and followed: the first `.file`'s symbol stands in front
  and a later one among the locals where the text has it; and the `.L` names GNU keeps for relocations into
  mergeable sections are entered late by GNU, so those few are compared apart from the order.
- **Memory for a name set again.** A new symbol is made only when an expression holds the old one (a forward use,
  or a value that is a place); a number used at once is set in place. `x = N` and `.byte x` 50000 times is one
  symbol and under 100 allocations (`test_dropped`); a counter set a million times costs what one setting does.
- **Measured against GNU as 2.40, followed, and kept in `assign.s`:** an alias made before its target's first
  setting (`.long y` / `.set y, x` / `x = 1` / `.long y` / `x = 2` / `.long y`) is `01 01 01` in GNU, as here; a bare
  `.section .note.GNU-stack` is PROGBITS in GNU (other `.note*` names are NOTE), which `sym.c` now does; an earlier
  value of a name set again, used with an addend into a mergeable section, GNU refuses ("redefined symbol cannot be
  used on reloc"), and so does this now, with the line (without an addend both name the section).
- **`.file "a\qb.c"`**: GNU takes an escape that is none as the character, silently, in `.file` and in `.ascii`
  alike. In `.file`'s name this now does the same and warns; in data (`.ascii`, `.string`) it stays an error, since
  there the bytes are the program's.
- **The mnemonics' table** is no longer built for each run: `optab.c`'s rows stand in the order of their names and
  `as_op_find()` halves. A run of a tiny text had gone from about 5 to about 26 microseconds with the tree built each
  run; it would not have mattered to `cc`, which runs the assembler once a file, but a table that needs no building
  and no memory is the better one, and `test_table` holds its order. The symbols and sections keep their trees.
- **Tests**: `test_dropped` goes through the exact-size path too; the allocation sweep includes `assign.s`.

## For the integrator

- `struct as_opts` needed no new field.
- `$(BUILD)/host/tc/as` is built by `$(HOSTCC)` from the same source and `main` (`-DTC_HOST`).
- tcbuf.c and tcfile.c are compiled into objects of this program's own (`$(BUILD)/user/cc/as/tc_*.o`), so that no two
  tracks' Makefile blocks define the same target; one shared rule would do after the merge.
- For cc1's track: the `fsub`/`fdiv` note above; a memory operand to an x87 instruction always needs its suffix; `q` is
  taken for `ll`; an immediate must fit its operand's size as signed or unsigned.
- For ld's track: this assembler writes plain `R_386_PC32` for calls (never `R_386_PLT32`) and names a section's symbol
  for local references, with the address in the field.
- **On the laptop** none of this has run: QEMU only.
