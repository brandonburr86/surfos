	.text
	.globl	loops
	.type	loops,@function
loops:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$24,%esp
	movl	$0,%eax
	movl	%eax,-8(%ebp)
	movl	$0,%eax
	movl	%eax,-4(%ebp)
.L3:
	movl	-4(%ebp),%eax
	movl	8(%ebp),%ecx
	cmpl	%ecx,%eax
	jge	.L5
	movl	-8(%ebp),%eax
	movl	-4(%ebp),%ecx
	addl	%ecx,%eax
	movl	%eax,-8(%ebp)
.L4:
	movl	-4(%ebp),%eax
	addl	$1,%eax
	movl	%eax,-4(%ebp)
	jmp	.L3
.L5:
.L6:
	movl	-8(%ebp),%eax
	cmpl	$100,%eax
	jle	.L8
	movl	-8(%ebp),%eax
	subl	$7,%eax
	movl	%eax,-8(%ebp)
.L7:
	jmp	.L6
.L8:
.L9:
	movl	-8(%ebp),%eax
	addl	$1,%eax
	movl	%eax,-8(%ebp)
.L10:
	movl	-8(%ebp),%eax
	cmpl	$10,%eax
	jl	.L9
.L11:
.L12:
	movl	-8(%ebp),%eax
	andl	$1,%eax
	testl	%eax,%eax
	je	.L16
	jmp	.L14
.L16:
.L15:
	movl	-8(%ebp),%eax
	sarl	$1,%eax
	movl	%eax,-8(%ebp)
	jmp	.L13
.L13:
	jmp	.L12
.L14:
	movl	-8(%ebp),%eax
.L2:
	leave
	ret
.L1:
	.size	loops,.L1-loops
	.text
	.globl	branches
	.type	branches,@function
branches:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	cmpl	%ecx,%eax
	jge	.L20
	movl	$1,%eax
	jmp	.L18
	jmp	.L19
.L20:
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	cmpl	%ecx,%eax
	jne	.L21
	movl	$2,%eax
	jmp	.L18
	jmp	.L19
.L21:
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	cmpl	%ecx,%eax
	jle	.L22
	movl	12(%ebp),%eax
	testl	%eax,%eax
	je	.L22
	movl	$3,%eax
	jmp	.L18
.L22:
.L19:
	movl	8(%ebp),%eax
	testl	%eax,%eax
	je	.L25
	movl	12(%ebp),%eax
	cmpl	$5,%eax
	jle	.L24
.L25:
	movl	12(%ebp),%eax
	movl	%eax,8(%ebp)
.L24:
.L23:
	movl	8(%ebp),%eax
	testl	%eax,%eax
	je	.L26
	movl	12(%ebp),%eax
	jmp	.L27
.L26:
	movl	12(%ebp),%eax
	negl	%eax
.L27:
.L18:
	leave
	ret
.L17:
	.size	branches,.L17-branches
	.text
	.globl	jumps
	.type	jumps,@function
jumps:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
.L28:
	movl	8(%ebp),%eax
	cmpl	$10,%eax
	jle	.L33
	movl	8(%ebp),%eax
	subl	$3,%eax
	movl	%eax,8(%ebp)
	jmp	.L28
.L33:
.L32:
	movl	8(%ebp),%eax
	cmpl	$0,%eax
	jge	.L35
	jmp	.L29
.L35:
.L34:
	subl	$12,%esp
	pushl	8(%ebp)
	call	g
	addl	$16,%esp
	movl	%eax,8(%ebp)
.L29:
	movl	8(%ebp),%eax
	jmp	.L31
.L31:
	leave
	ret
.L30:
	.size	jumps,.L30-jumps
	.text
	.globl	main
	.type	main,@function
main:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$24,%esp
	movl	$3,%eax
	movl	%eax,-4(%ebp)
	movl	-4(%ebp),%eax
	addl	$1,%eax
	movl	%eax,-8(%ebp)
	movl	-8(%ebp),%eax
	imull	$2,%eax,%eax
	movl	%eax,-4(%ebp)
	movl	-4(%ebp),%eax
	movl	%eax,-8(%ebp)
	movl	-4(%ebp),%eax
	movl	-8(%ebp),%ecx
	addl	%ecx,%eax
	movl	%eax,-4(%ebp)
	movl	$0,%eax
.L37:
	leave
	ret
.L36:
	.size	main,.L36-main
	.section	.note.GNU-stack,"",@progbits
