/* Macros as assembly uses them (11/26/26, the C toolchain, track cpp, the third review): a # in a macro with
   parameters that begins the assembler's comment, and a ## that makes a register's name, an immediate and a
   label, none of them a token of C's. */
#define LOAD(x) movl x, %eax # load it
#define SAY(x) x  # don't
#define P(a,b) a ## b
#define STR(x) .ascii #x
	.text
	.globl stmt_macros
stmt_macros:
	LOAD($1)
	SAY(nop)
	movl P($,7), P(%,ebx)
	jmp P(.,L1)
P(.,L1):
	addl $P(-,1), %eax
P(done,:)
	ret
	STR(hello)
