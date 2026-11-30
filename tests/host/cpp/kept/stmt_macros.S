/* Macros as assembly uses them (11/26/26, the C toolchain, track cpp, the third review): a # in a macro with
   parameters that begins the assembler's comment, and a ## that makes a register's name, an immediate and a
   label, none of them a token of C's; and, since the fourth round, the right side of such a ## when its left
   side comes to nothing: a token like any other, with a space before it. */
#define LOAD(x) movl x, %eax # load it
#define SAY(x) x  # don't
#define P(a,b) a ## b
#define STR(x) .ascii #x
#define NONE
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
	movl P(NONE,$)1, P(NONE,%)eax
	ret
	STR(hello)
