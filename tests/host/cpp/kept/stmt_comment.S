/* A comment that ends on a later line does not end the statement it stands in (11/26/26, the C toolchain,
   track cpp, the third review). */
	.text
	.globl stmt_comment
stmt_comment:
	movl $1, /* a comment
	over two lines */ %eax
	nop
	ret
