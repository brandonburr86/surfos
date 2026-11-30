/* A statement continued with a backslash is one line to the assembler, which ends a statement at every
   newline: ".long 1 +" and "2" are two, and wrong (11/26/26, the C toolchain, track cpp, the third review).
   tests/host/cpp/asm.py assembles what cpp -x assembler-with-cpp makes of this. */
	.text
	.globl stmt_splice
stmt_splice:
	.long 1 + \
	2
	nop
	ret
