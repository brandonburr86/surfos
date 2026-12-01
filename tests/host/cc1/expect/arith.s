	.text
	.globl	add
	.type	add,@function
add:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	addl	%ecx,%eax
.L2:
	leave
	ret
.L1:
	.size	add,.L1-add
	.text
	.globl	udiv
	.type	udiv,@function
udiv:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	xorl	%edx,%edx
	divl	%ecx
	pushl	%eax
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	xorl	%edx,%edx
	divl	%ecx
	movl	%edx,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L4:
	leave
	ret
.L3:
	.size	udiv,.L3-udiv
	.text
	.globl	sdiv
	.type	sdiv,@function
sdiv:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	cltd
	idivl	%ecx
	pushl	%eax
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	cltd
	idivl	%ecx
	movl	%edx,%eax
	movl	%eax,%ecx
	popl	%eax
	subl	%ecx,%eax
.L6:
	leave
	ret
.L5:
	.size	sdiv,.L5-sdiv
	.text
	.globl	shifts
	.type	shifts,@function
shifts:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	movl	16(%ebp),%ecx
	shll	%cl,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	movl	16(%ebp),%ecx
	sarl	%cl,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	12(%ebp),%eax
	movl	16(%ebp),%ecx
	shrl	%cl,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	shll	$3,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	12(%ebp),%eax
	shrl	$5,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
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
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	andl	%ecx,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	xorl	%ecx,%eax
	movl	%eax,%ecx
	popl	%eax
	orl	%ecx,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	notl	%eax
	movl	%eax,%ecx
	popl	%eax
	orl	%ecx,%eax
	pushl	%eax
	movl	12(%ebp),%eax
	negl	%eax
	movl	%eax,%ecx
	popl	%eax
	orl	%ecx,%eax
.L10:
	leave
	ret
.L9:
	.size	bits,.L9-bits
	.text
	.globl	compare
	.type	compare,@function
compare:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	cmpl	%ecx,%eax
	setl	%al
	movzbl	%al,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	cmpl	%ecx,%eax
	setge	%al
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	16(%ebp),%eax
	movl	20(%ebp),%ecx
	cmpl	%ecx,%eax
	setb	%al
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	16(%ebp),%eax
	movl	20(%ebp),%ecx
	cmpl	%ecx,%eax
	setae	%al
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	cmpl	%ecx,%eax
	sete	%al
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	16(%ebp),%eax
	movl	20(%ebp),%ecx
	cmpl	%ecx,%eax
	setne	%al
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L12:
	leave
	ret
.L11:
	.size	compare,.L11-compare
	.text
	.globl	narrow
	.type	narrow,@function
narrow:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	movsbl	%al,%eax
.L14:
	leave
	ret
.L13:
	.size	narrow,.L13-narrow
	.text
	.globl	widen
	.type	widen,@function
widen:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movsbl	8(%ebp),%eax
	movzwl	%ax,%eax
.L16:
	leave
	ret
.L15:
	.size	widen,.L15-widen
	.text
	.globl	small
	.type	small,@function
small:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movsbl	8(%ebp),%eax
	pushl	%eax
	movzbl	12(%ebp),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movswl	16(%ebp),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movzwl	20(%ebp),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L18:
	leave
	ret
.L17:
	.size	small,.L17-small
	.text
	.globl	constant
	.type	constant,@function
constant:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	imull	$8,%eax,%eax
	addl	$14,%eax
	subl	$48,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	movl	$16,%ecx
	cltd
	idivl	%ecx
	movl	%edx,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L20:
	leave
	ret
.L19:
	.size	constant,.L19-constant
	.text
	.globl	compound
	.type	compound,@function
compound:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	pushl	%eax
	movl	(%eax),%eax
	addl	$3,%eax
	popl	%ecx
	movl	%eax,(%ecx)
	movl	8(%ebp),%eax
	pushl	%eax
	movl	(%eax),%eax
	shll	$2,%eax
	popl	%ecx
	movl	%eax,(%ecx)
	movl	12(%ebp),%eax
	pushl	%eax
	movsbl	(%eax),%eax
	subl	$1,%eax
	movsbl	%al,%eax
	popl	%ecx
	movb	%al,(%ecx)
	movl	16(%ebp),%eax
	pushl	%eax
	movswl	(%eax),%eax
	pushl	%eax
	movl	12(%ebp),%eax
	movsbl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	imull	%ecx,%eax
	movswl	%ax,%eax
	popl	%ecx
	movw	%ax,(%ecx)
	movl	8(%ebp),%eax
	movl	%eax,%ecx
	movl	(%ecx),%eax
	addl	$1,%eax
	movl	%eax,(%ecx)
	movl	12(%ebp),%eax
	pushl	%eax
	movsbl	(%eax),%eax
	subl	$1,%eax
	movsbl	%al,%eax
	popl	%ecx
	movb	%al,(%ecx)
.L22:
	leave
	ret
.L21:
	.size	compound,.L21-compound
	.text
	.globl	logic
	.type	logic,@function
logic:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	testl	%eax,%eax
	je	.L27
	movl	12(%ebp),%eax
	testl	%eax,%eax
	jne	.L25
.L27:
	movl	$0,%eax
	jmp	.L26
.L25:
	movl	$1,%eax
.L26:
	pushl	%eax
	movl	8(%ebp),%eax
	testl	%eax,%eax
	jne	.L28
	movl	12(%ebp),%eax
	testl	%eax,%eax
	jne	.L28
	movl	$0,%eax
	jmp	.L29
.L28:
	movl	$1,%eax
.L29:
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	testl	%eax,%eax
	sete	%al
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L24:
	leave
	ret
.L23:
	.size	logic,.L23-logic
	.text
	.globl	choose
	.type	choose,@function
choose:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	movl	12(%ebp),%ecx
	cmpl	%ecx,%eax
	jle	.L32
	movl	8(%ebp),%eax
	jmp	.L33
.L32:
	movl	12(%ebp),%eax
.L33:
.L31:
	leave
	ret
.L30:
	.size	choose,.L30-choose
	.text
	.globl	pointer
	.type	pointer,@function
pointer:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	pushl	%eax
	movl	12(%ebp),%eax
	imull	$4,%eax,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	movl	(%eax),%eax
	pushl	%eax
	movl	8(%ebp),%eax
	addl	$4,%eax
	movl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	pushl	%eax
	movl	12(%ebp),%eax
	imull	$4,%eax,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	movl	%eax,%ecx
	popl	%eax
	subl	%ecx,%eax
	movl	$4,%ecx
	cltd
	idivl	%ecx
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L35:
	leave
	ret
.L34:
	.size	pointer,.L34-pointer
	.text
	.globl	mixed
	.type	mixed,@function
mixed:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	pushl	%eax
	movl	12(%ebp),%eax
	movl	%eax,%ecx
	popl	%eax
	cmpl	%ecx,%eax
	setb	%al
	movzbl	%al,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	pushl	%eax
	movl	12(%ebp),%eax
	movl	%eax,%ecx
	popl	%eax
	xorl	%edx,%edx
	divl	%ecx
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	pushl	%eax
	movl	12(%ebp),%eax
	movl	%eax,%ecx
	popl	%eax
	sarl	%cl,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L37:
	leave
	ret
.L36:
	.size	mixed,.L36-mixed
	.text
	.globl	reads
	.type	reads,@function
reads:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$24,%esp
	movl	$1,%eax
	movl	%eax,-4(%ebp)
	movl	-4(%ebp),%eax
	movl	-4(%ebp),%eax
.L39:
	leave
	ret
.L38:
	.size	reads,.L38-reads
	.text
	.globl	widened
	.type	widened,@function
widened:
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
.L41:
	leave
	ret
.L40:
	.size	widened,.L40-widened
	.section	.note.GNU-stack,"",@progbits
