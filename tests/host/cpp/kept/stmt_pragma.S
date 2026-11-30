/* A #pragma is nothing to the assembler: in assembly every one is dropped, and one that stands between the
   arguments of a call does not cut the statement in two (11/30/26, the C toolchain, track cpp, the fourth
   round). GCC's mode drops them too; clang's refuses a #pragma between arguments. */
#define F(a,b) a+b
	.text
	.globl stmt_pragma
stmt_pragma:
	movl $F(1,
#pragma weak stmt_pragma
	2), %eax
#pragma weak other
	nop
	ret
