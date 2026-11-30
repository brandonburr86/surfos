	.file	"wdemo.c"
	.text
	.section	.rodata
	.align 32
	.type	bars, @object
	.size	bars, 32
bars:
	.long	15634541
	.long	13676630
	.long	8311948
	.long	1670531
	.long	6659787
	.long	10182567
	.long	16052710
	.long	1391945
.LC0:
	.string	"last: key %u"
	.align 4
.LC1:
	.string	"last: pointer %d,%d buttons %u"
.LC2:
	.string	"last: wheel %d"
.LC3:
	.string	"last: focus %u"
.LC4:
	.string	"last: size %dx%d"
.LC5:
	.string	"last: close"
.LC6:
	.string	"last: event %u"
	.text
	.type	describe, @function
describe:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	movl	8(%ebp), %eax
	movl	(%eax), %eax
	andl	$65535, %eax
	cmpl	$6, %eax
	ja	.L2
	movl	.L4(,%eax,4), %eax
	jmp	*%eax
	.section	.rodata
	.align 4
	.align 4
.L4:
	.long	.L2
	.long	.L9
	.long	.L8
	.long	.L7
	.long	.L6
	.long	.L5
	.long	.L3
	.text
.L9:
	movl	8(%ebp), %eax
	movl	12(%eax), %eax
	pushl	%eax
	pushl	$.LC0
	pushl	16(%ebp)
	pushl	12(%ebp)
	call	snprintf
	addl	$16, %esp
	jmp	.L10
.L8:
	movl	8(%ebp), %eax
	movl	12(%eax), %ecx
	movl	8(%ebp), %eax
	movl	8(%eax), %edx
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	subl	$8, %esp
	pushl	%ecx
	pushl	%edx
	pushl	%eax
	pushl	$.LC1
	pushl	16(%ebp)
	pushl	12(%ebp)
	call	snprintf
	addl	$32, %esp
	jmp	.L10
.L7:
	movl	8(%ebp), %eax
	movl	12(%eax), %eax
	pushl	%eax
	pushl	$.LC2
	pushl	16(%ebp)
	pushl	12(%ebp)
	call	snprintf
	addl	$16, %esp
	jmp	.L10
.L6:
	movl	8(%ebp), %eax
	movl	12(%eax), %eax
	pushl	%eax
	pushl	$.LC3
	pushl	16(%ebp)
	pushl	12(%ebp)
	call	snprintf
	addl	$16, %esp
	jmp	.L10
.L5:
	movl	8(%ebp), %eax
	movl	8(%eax), %edx
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	subl	$12, %esp
	pushl	%edx
	pushl	%eax
	pushl	$.LC4
	pushl	16(%ebp)
	pushl	12(%ebp)
	call	snprintf
	addl	$32, %esp
	jmp	.L10
.L3:
	subl	$4, %esp
	pushl	$.LC5
	pushl	16(%ebp)
	pushl	12(%ebp)
	call	snprintf
	addl	$16, %esp
	jmp	.L10
.L2:
	movl	8(%ebp), %eax
	movl	(%eax), %eax
	andl	$65535, %eax
	pushl	%eax
	pushl	$.LC6
	pushl	16(%ebp)
	pushl	12(%ebp)
	call	snprintf
	addl	$16, %esp
	nop
.L10:
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	describe, .-describe
	.section	.rodata
.LC7:
	.string	"wdemo %dx%d"
	.text
	.type	draw, @function
draw:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$52, %esp
	movl	8(%ebp), %eax
	movl	8(%eax), %eax
	addl	%eax, %eax
	movl	%eax, %ebx
	movl	$1431655766, %edx
	movl	%ebx, %eax
	imull	%edx
	movl	%edx, %ecx
	sarl	$31, %ebx
	movl	%ebx, %edx
	movl	%ecx, %eax
	subl	%edx, %eax
	movl	%eax, -16(%ebp)
	subl	$8, %esp
	pushl	$1060411
	pushl	8(%ebp)
	call	gw_fill
	addl	$16, %esp
	movl	$0, -12(%ebp)
	jmp	.L12
.L16:
	movl	-12(%ebp), %eax
	movl	bars(,%eax,4), %edx
	movl	-12(%ebp), %eax
	leal	1(%eax), %ecx
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	imull	%ecx, %eax
	testl	%eax, %eax
	jns	.L13
	addl	$7, %eax
.L13:
	sarl	$3, %eax
	movl	%eax, %ecx
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	imull	-12(%ebp), %eax
	testl	%eax, %eax
	jns	.L14
	addl	$7, %eax
.L14:
	sarl	$3, %eax
	negl	%eax
	addl	%eax, %ecx
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	imull	-12(%ebp), %eax
	testl	%eax, %eax
	jns	.L15
	addl	$7, %eax
.L15:
	sarl	$3, %eax
	subl	$8, %esp
	pushl	%edx
	pushl	-16(%ebp)
	pushl	%ecx
	pushl	$0
	pushl	%eax
	pushl	8(%ebp)
	call	gw_rect
	addl	$32, %esp
	incl	-12(%ebp)
.L12:
	cmpl	$7, -12(%ebp)
	jle	.L16
	movl	8(%ebp), %eax
	movl	8(%eax), %edx
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	subl	$12, %esp
	pushl	%edx
	pushl	%eax
	pushl	$.LC7
	pushl	$32
	leal	-48(%ebp), %eax
	pushl	%eax
	call	snprintf
	addl	$32, %esp
	movl	-16(%ebp), %eax
	leal	8(%eax), %edx
	subl	$12, %esp
	pushl	$12118489
	leal	-48(%ebp), %eax
	pushl	%eax
	pushl	%edx
	pushl	$8
	pushl	8(%ebp)
	call	gw_text
	addl	$32, %esp
	movl	-16(%ebp), %eax
	addl	$28, %eax
	subl	$12, %esp
	pushl	$16052710
	pushl	12(%ebp)
	pushl	%eax
	pushl	$8
	pushl	8(%ebp)
	call	gw_text
	addl	$32, %esp
	nop
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	draw, .-draw
	.section	.rodata
.LC8:
	.string	""
.LC10:
	.string	"hang"
.LC11:
	.string	"crash"
.LC12:
	.string	"usage: wdemo [hang | crash]\n"
.LC13:
	.string	"wdemo crash"
.LC14:
	.string	"wdemo"
.LC15:
	.string	"wdemo hang"
.LC16:
	.string	"wdemo: no window: %s\n"
.LC9:
	.string	"last: nothing yet"
	.text
	.globl	main
	.type	main, @function
main:
	leal	4(%esp), %ecx
	andl	$-16, %esp
	pushl	-4(%ecx)
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%edi
	pushl	%esi
	pushl	%ebx
	pushl	%ecx
	subl	$120, %esp
	movl	%ecx, %ebx
	cmpl	$1, (%ebx)
	jle	.L18
	movl	4(%ebx), %eax
	movl	4(%eax), %eax
	jmp	.L19
.L18:
	movl	$.LC8, %eax
.L19:
	movl	%eax, -28(%ebp)
	leal	-136(%ebp), %eax
	movl	$.LC9, %edx
	movl	$4, %ecx
	movl	%eax, %edi
	movl	%edx, %esi
	rep movsl
	movl	%esi, %edx
	movl	%edi, %eax
	movw	(%edx), %cx
	movw	%cx, (%eax)
	leal	-118(%ebp), %edx
	movl	$0, %eax
	movw	%ax, (%edx)
	addl	$2, %edx
	movl	$15, %ecx
	movl	%edx, %edi
	rep stosl
	subl	$8, %esp
	pushl	$.LC10
	pushl	-28(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	movl	%eax, -32(%ebp)
	subl	$8, %esp
	pushl	$.LC11
	pushl	-28(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	movl	%eax, -36(%ebp)
	cmpl	$1, (%ebx)
	jle	.L20
	cmpl	$0, -32(%ebp)
	jne	.L20
	cmpl	$0, -36(%ebp)
	jne	.L20
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC12
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	jmp	.L32
.L20:
	cmpl	$0, -32(%ebp)
	jne	.L22
	cmpl	$0, -36(%ebp)
	je	.L23
	movl	$.LC13, %eax
	jmp	.L25
.L23:
	movl	$.LC14, %eax
	jmp	.L25
.L22:
	movl	$.LC15, %eax
.L25:
	subl	$12, %esp
	pushl	$1060411
	pushl	$1
	pushl	$240
	pushl	$360
	pushl	%eax
	call	gw_open
	addl	$32, %esp
	movl	%eax, -40(%ebp)
	cmpl	$0, -40(%ebp)
	jne	.L26
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	stderr, %edx
	subl	$4, %esp
	pushl	%eax
	pushl	$.LC16
	pushl	%edx
	call	fprintf
	addl	$16, %esp
	movl	$1, %eax
	jmp	.L32
.L26:
	subl	$8, %esp
	leal	-136(%ebp), %eax
	pushl	%eax
	pushl	-40(%ebp)
	call	draw
	addl	$16, %esp
	subl	$12, %esp
	pushl	-40(%ebp)
	call	gw_present_all
	addl	$16, %esp
	cmpl	$0, -36(%ebp)
	je	.L28
	movl	$0, %eax
	movl	$1, (%eax)
	jmp	.L28
.L31:
	subl	$4, %esp
	pushl	$80
	leal	-136(%ebp), %eax
	pushl	%eax
	leal	-56(%ebp), %eax
	pushl	%eax
	call	describe
	addl	$16, %esp
	movl	-56(%ebp), %eax
	cmpw	$6, %ax
	jne	.L29
	cmpl	$0, -32(%ebp)
	je	.L33
.L29:
	subl	$8, %esp
	leal	-136(%ebp), %eax
	pushl	%eax
	pushl	-40(%ebp)
	call	draw
	addl	$16, %esp
	subl	$12, %esp
	pushl	-40(%ebp)
	call	gw_present_all
	addl	$16, %esp
.L28:
	subl	$4, %esp
	pushl	$-1
	leal	-56(%ebp), %eax
	pushl	%eax
	pushl	-40(%ebp)
	call	gw_next
	addl	$16, %esp
	testl	%eax, %eax
	jg	.L31
	jmp	.L30
.L33:
	nop
.L30:
	subl	$12, %esp
	pushl	-40(%ebp)
	call	gw_close
	addl	$16, %esp
	movl	$0, %eax
.L32:
	leal	-16(%ebp), %esp
	popl	%ecx
	popl	%ebx
	popl	%esi
	popl	%edi
	popl	%ebp
	leal	-4(%ecx), %esp
	ret
	.size	main, .-main
	.ident	"GCC: (Debian 12.2.0-14+deb12u1) 12.2.0"
	.section	.note.GNU-stack,"",@progbits
