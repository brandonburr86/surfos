	.text
	.globl	arith
	.type	arith,@function
arith:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	addl	(%esp),%eax
	adcl	4(%esp),%edx
	addl	$8,%esp
	pushl	%edx
	pushl	%eax
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	movl	%edx,%ecx
	imull	(%esp),%ecx
	movl	4(%esp),%edx
	imull	%eax,%edx
	addl	%edx,%ecx
	mull	(%esp)
	addl	%ecx,%edx
	addl	$8,%esp
	subl	%eax,(%esp)
	sbbl	%edx,4(%esp)
	popl	%eax
	popl	%edx
.L2:
	leave
	ret
.L1:
	.size	arith,.L1-arith
	.text
	.globl	divide
	.type	divide,@function
divide:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	movl	%eax,%ecx
	movl	(%esp),%eax
	movl	%ecx,(%esp)
	movl	%edx,%ecx
	movl	4(%esp),%edx
	movl	%ecx,4(%esp)
	pushl	%edx
	pushl	%eax
	call	__divdi3
	addl	$16,%esp
	pushl	%edx
	pushl	%eax
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	movl	%eax,%ecx
	movl	(%esp),%eax
	movl	%ecx,(%esp)
	movl	%edx,%ecx
	movl	4(%esp),%edx
	movl	%ecx,4(%esp)
	pushl	%edx
	pushl	%eax
	subl	$8,%esp
	pushl	20(%esp)
	pushl	20(%esp)
	pushl	20(%esp)
	pushl	20(%esp)
	call	__moddi3
	addl	$40,%esp
	addl	(%esp),%eax
	adcl	4(%esp),%edx
	addl	$8,%esp
.L4:
	leave
	ret
.L3:
	.size	divide,.L3-divide
	.text
	.globl	udivide
	.type	udivide,@function
udivide:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	movl	%eax,%ecx
	movl	(%esp),%eax
	movl	%ecx,(%esp)
	movl	%edx,%ecx
	movl	4(%esp),%edx
	movl	%ecx,4(%esp)
	pushl	%edx
	pushl	%eax
	call	__udivdi3
	addl	$16,%esp
	pushl	%edx
	pushl	%eax
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	movl	%eax,%ecx
	movl	(%esp),%eax
	movl	%ecx,(%esp)
	movl	%edx,%ecx
	movl	4(%esp),%edx
	movl	%ecx,4(%esp)
	pushl	%edx
	pushl	%eax
	subl	$8,%esp
	pushl	20(%esp)
	pushl	20(%esp)
	pushl	20(%esp)
	pushl	20(%esp)
	call	__umoddi3
	addl	$40,%esp
	addl	(%esp),%eax
	adcl	4(%esp),%edx
	addl	$8,%esp
.L6:
	leave
	ret
.L5:
	.size	udivide,.L5-udivide
	.text
	.globl	shifts
	.type	shifts,@function
shifts:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	24(%ebp),%eax
	movl	%eax,%ecx
	popl	%eax
	popl	%edx
	shldl	%cl,%eax,%edx
	shll	%cl,%eax
	testb	$32,%cl
	je	.L9
	movl	%eax,%edx
	xorl	%eax,%eax
.L9:
	pushl	%edx
	pushl	%eax
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	24(%ebp),%eax
	movl	%eax,%ecx
	popl	%eax
	popl	%edx
	shrdl	%cl,%edx,%eax
	sarl	%cl,%edx
	testb	$32,%cl
	je	.L10
	movl	%edx,%eax
	sarl	$31,%edx
.L10:
	addl	(%esp),%eax
	adcl	4(%esp),%edx
	addl	$8,%esp
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	24(%ebp),%eax
	movl	%eax,%ecx
	popl	%eax
	popl	%edx
	shrdl	%cl,%edx,%eax
	shrl	%cl,%edx
	testb	$32,%cl
	je	.L11
	movl	%edx,%eax
	xorl	%edx,%edx
.L11:
	addl	(%esp),%eax
	adcl	4(%esp),%edx
	addl	$8,%esp
.L8:
	leave
	ret
.L7:
	.size	shifts,.L7-shifts
	.text
	.globl	bits
	.type	bits,@function
bits:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	andl	(%esp),%eax
	andl	4(%esp),%edx
	addl	$8,%esp
	pushl	%edx
	pushl	%eax
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	xorl	(%esp),%eax
	xorl	4(%esp),%edx
	addl	$8,%esp
	orl	(%esp),%eax
	orl	4(%esp),%edx
	addl	$8,%esp
	pushl	%edx
	pushl	%eax
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	notl	%eax
	notl	%edx
	orl	(%esp),%eax
	orl	4(%esp),%edx
	addl	$8,%esp
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	negl	%eax
	adcl	$0,%edx
	negl	%edx
	orl	(%esp),%eax
	orl	4(%esp),%edx
	addl	$8,%esp
.L13:
	leave
	ret
.L12:
	.size	bits,.L12-bits
	.text
	.globl	compare
	.type	compare,@function
compare:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	movl	(%esp),%ecx
	subl	%eax,%ecx
	movl	4(%esp),%ecx
	sbbl	%edx,%ecx
	setl	%al
	movzbl	%al,%eax
	addl	$8,%esp
	pushl	%eax
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	subl	(%esp),%eax
	sbbl	4(%esp),%edx
	setge	%al
	movzbl	%al,%eax
	addl	$8,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	subl	(%esp),%eax
	sbbl	4(%esp),%edx
	setl	%al
	movzbl	%al,%eax
	addl	$8,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	movl	(%esp),%ecx
	subl	%eax,%ecx
	movl	4(%esp),%ecx
	sbbl	%edx,%ecx
	setge	%al
	movzbl	%al,%eax
	addl	$8,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	xorl	(%esp),%eax
	xorl	4(%esp),%edx
	orl	%edx,%eax
	sete	%al
	movzbl	%al,%eax
	addl	$8,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	xorl	(%esp),%eax
	xorl	4(%esp),%edx
	orl	%edx,%eax
	setne	%al
	movzbl	%al,%eax
	addl	$8,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	28(%ebp),%edx
	movl	24(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	36(%ebp),%edx
	movl	32(%ebp),%eax
	movl	(%esp),%ecx
	subl	%eax,%ecx
	movl	4(%esp),%ecx
	sbbl	%edx,%ecx
	setb	%al
	movzbl	%al,%eax
	addl	$8,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	28(%ebp),%edx
	movl	24(%ebp),%eax
	pushl	%edx
	pushl	%eax
	movl	36(%ebp),%edx
	movl	32(%ebp),%eax
	movl	(%esp),%ecx
	subl	%eax,%ecx
	movl	4(%esp),%ecx
	sbbl	%edx,%ecx
	setae	%al
	movzbl	%al,%eax
	addl	$8,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L15:
	leave
	ret
.L14:
	.size	compare,.L14-compare
	.text
	.globl	widen
	.type	widen,@function
widen:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	cltd
	pushl	%edx
	pushl	%eax
	movl	12(%ebp),%eax
	xorl	%edx,%edx
	addl	(%esp),%eax
	adcl	4(%esp),%edx
	addl	$8,%esp
	pushl	%edx
	pushl	%eax
	movsbl	16(%ebp),%eax
	cltd
	addl	(%esp),%eax
	adcl	4(%esp),%edx
	addl	$8,%esp
.L17:
	leave
	ret
.L16:
	.size	widen,.L16-widen
	.text
	.globl	narrow
	.type	narrow,@function
narrow:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%eax
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	movswl	%ax,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	orl	%edx,%eax
	je	.L20
	movl	$0,%eax
	jmp	.L21
.L20:
	movl	$1,%eax
.L21:
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L19:
	leave
	ret
.L18:
	.size	narrow,.L18-narrow
	.text
	.globl	compound
	.type	compound,@function
compound:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	pushl	%eax
	movl	4(%eax),%edx
	movl	(%eax),%eax
	pushl	%edx
	pushl	%eax
	movl	12(%ebp),%eax
	cltd
	addl	(%esp),%eax
	adcl	4(%esp),%edx
	addl	$8,%esp
	popl	%ecx
	movl	%eax,(%ecx)
	movl	%edx,4(%ecx)
	movl	8(%ebp),%eax
	pushl	%eax
	movl	4(%eax),%edx
	movl	(%eax),%eax
	pushl	%edx
	pushl	%eax
	movl	$3,%eax
	movl	%eax,%ecx
	popl	%eax
	popl	%edx
	shldl	%cl,%eax,%edx
	shll	%cl,%eax
	testb	$32,%cl
	je	.L24
	movl	%eax,%edx
	xorl	%eax,%eax
.L24:
	popl	%ecx
	movl	%eax,(%ecx)
	movl	%edx,4(%ecx)
	movl	8(%ebp),%eax
	pushl	%eax
	movl	4(%eax),%edx
	movl	(%eax),%eax
	pushl	%edx
	pushl	%eax
	movl	$3,%eax
	movl	$0,%edx
	movl	%eax,%ecx
	movl	(%esp),%eax
	movl	%ecx,(%esp)
	movl	%edx,%ecx
	movl	4(%esp),%edx
	movl	%ecx,4(%esp)
	pushl	%edx
	pushl	%eax
	subl	$12,%esp
	pushl	24(%esp)
	pushl	24(%esp)
	pushl	24(%esp)
	pushl	24(%esp)
	call	__divdi3
	addl	$44,%esp
	popl	%ecx
	movl	%eax,(%ecx)
	movl	%edx,4(%ecx)
	movl	8(%ebp),%eax
	movl	%eax,%ecx
	movl	4(%ecx),%edx
	movl	(%ecx),%eax
	addl	$1,%eax
	adcl	$0,%edx
	movl	%eax,(%ecx)
	movl	%edx,4(%ecx)
	movl	8(%ebp),%eax
	pushl	%eax
	movl	4(%eax),%edx
	movl	(%eax),%eax
	pushl	%edx
	pushl	%eax
	movl	$1,%eax
	movl	$0,%edx
	subl	%eax,(%esp)
	sbbl	%edx,4(%esp)
	popl	%eax
	popl	%edx
	popl	%ecx
	movl	%eax,(%ecx)
	movl	%edx,4(%ecx)
.L23:
	leave
	ret
.L22:
	.size	compound,.L22-compound
	.text
	.globl	constant
	.type	constant,@function
constant:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	$-1985229329,%eax
	movl	$19088743,%edx
.L26:
	leave
	ret
.L25:
	.size	constant,.L25-constant
	.text
	.globl	truth
	.type	truth,@function
truth:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	orl	%edx,%eax
	je	.L30
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	orl	%edx,%eax
	je	.L30
	movl	$1,%eax
	jmp	.L28
.L30:
.L29:
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	orl	%edx,%eax
	je	.L31
	movl	$2,%eax
	jmp	.L32
.L31:
	movl	$3,%eax
.L32:
.L28:
	leave
	ret
.L27:
	.size	truth,.L27-truth
	.section	.note.GNU-stack,"",@progbits
