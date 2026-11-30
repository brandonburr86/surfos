/* A call whose arguments stand on two lines is one statement of the assembler's (11/26/26, the C toolchain,
   track cpp, the third review). */
#define F(a,b) a+b
	.text
	.globl stmt_call
stmt_call:
	movl $F(1,
	2), %eax
	nop
	ret
