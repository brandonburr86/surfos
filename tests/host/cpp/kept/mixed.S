/* Assembly with the preprocessor's lines among the assembler's own comments (11/25/26, the C toolchain, track
   cpp): tests/host/cpp/asm.py puts it through cpp -x assembler-with-cpp and assembles what comes out. */
# A comment of the assembler's. It doesn't close its quote, and "this one neither.
#define COUNT 3
#define REG %eax
#define ADD(n) addl $n, REG
   # 5 "a comment whose first word is a number, which is no marker"
#ifdef __ASSEMBLER__
    .text
    .globl mixed
mixed:
    movl $COUNT, REG            # it's COUNT that goes in
#else
    this is C, and is left out
#endif
#if COUNT > 2
    ADD(1)                      /* a C comment goes as ever */
#endif
#
    ADD(COUNT)                  // and this kind too
1:  jmp 1b
    ret
#! and a last comment
