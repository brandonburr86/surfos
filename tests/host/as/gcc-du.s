	.file	"du.c"
	.text
	.local	summary
	.comm	summary,4,4
	.local	all
	.comm	all,4,4
	.local	human
	.comm	human,4,4
	.local	status
	.comm	status,4,4
	.section	.rodata
.LC0:
	.string	"%lu"
.LC1:
	.string	"%lu.%lu%c"
.LC2:
	.string	"%lu%c"
.LC3:
	.string	"%s\t%s\n"
	.text
	.type	show, @function
show:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%edi
	pushl	%esi
	pushl	%ebx
	subl	$76, %esp
	movl	human, %eax
	testl	%eax, %eax
	jne	.L2
	movl	8(%ebp), %eax
	incl	%eax
	shrl	$1, %eax
	pushl	%eax
	pushl	$.LC0
	pushl	$24
	leal	-72(%ebp), %eax
	pushl	%eax
	call	snprintf
	addl	$16, %esp
	jmp	.L3
.L2:
	cmpl	$1, 8(%ebp)
	ja	.L4
	movl	8(%ebp), %eax
	sall	$9, %eax
	pushl	%eax
	pushl	$.LC0
	pushl	$24
	leal	-72(%ebp), %eax
	pushl	%eax
	call	snprintf
	addl	$16, %esp
	jmp	.L3
.L4:
	movl	$0, -28(%ebp)
	movl	$1, -32(%ebp)
.L6:
	movl	-32(%ebp), %eax
	movl	8(%ebp), %edx
	movb	%al, %cl
	shrl	%cl, %edx
	movl	%edx, %eax
	movl	%eax, -36(%ebp)
	movl	-32(%ebp), %eax
	movl	$-1, %edx
	movb	%al, %cl
	sall	%cl, %edx
	movl	%edx, %eax
	notl	%eax
	andl	8(%ebp), %eax
	movl	%eax, -40(%ebp)
	movl	-36(%ebp), %edx
	movl	%edx, %eax
	sall	$2, %eax
	addl	%edx, %eax
	addl	%eax, %eax
	movl	%eax, -76(%ebp)
	movl	-40(%ebp), %ecx
	movl	$0, %ebx
	movl	%ecx, %eax
	movl	%ebx, %edx
	shldl	$2, %eax, %edx
	addl	%eax, %eax
	addl	%eax, %eax
	addl	%ecx, %eax
	adcl	%ebx, %edx
	addl	%eax, %eax
	adcl	%edx, %edx
	movl	%eax, %esi
	movl	%edx, %edi
	movl	-32(%ebp), %ecx
	movl	$1, %eax
	movl	$0, %edx
	shldl	%eax, %edx
	sall	%cl, %eax
	testb	$32, %cl
	je	.L8
	movl	%eax, %edx
	xorl	%eax, %eax
.L8:
	addl	%esi, %eax
	adcl	%edi, %edx
	addl	$-1, %eax
	adcl	$-1, %edx
	movl	-32(%ebp), %ecx
	shrdl	%edx, %eax
	shrl	%cl, %edx
	testb	$32, %cl
	je	.L9
	movl	%edx, %eax
	xorl	%edx, %edx
.L9:
	movl	-76(%ebp), %edi
	addl	%eax, %edi
	movl	%edi, %eax
	movl	%eax, -44(%ebp)
	cmpl	$0, -40(%ebp)
	setne	%al
	xorl	%edx, %edx
	movb	%al, %dl
	movl	-36(%ebp), %eax
	addl	%edx, %eax
	movl	%eax, -48(%ebp)
	cmpl	$1023, -48(%ebp)
	jbe	.L5
	cmpl	$3, -28(%ebp)
	je	.L5
	incl	-28(%ebp)
	addl	$10, -32(%ebp)
	jmp	.L6
.L5:
	cmpl	$99, -44(%ebp)
	ja	.L7
	movl	-28(%ebp), %eax
	addl	$units.0, %eax
	movb	(%eax), %al
	movsbl	%al, %ebx
	movl	-44(%ebp), %esi
	movl	$-858993459, %edx
	movl	%esi, %eax
	mull	%edx
	movl	%edx, %ecx
	shrl	$3, %ecx
	movl	%ecx, %eax
	sall	$2, %eax
	addl	%ecx, %eax
	addl	%eax, %eax
	subl	%eax, %esi
	movl	%esi, %ecx
	movl	-44(%ebp), %eax
	movl	$-858993459, %edx
	mull	%edx
	movl	%edx, %eax
	shrl	$3, %eax
	subl	$8, %esp
	pushl	%ebx
	pushl	%ecx
	pushl	%eax
	pushl	$.LC1
	pushl	$24
	leal	-72(%ebp), %eax
	pushl	%eax
	call	snprintf
	addl	$32, %esp
	jmp	.L3
.L7:
	movl	-28(%ebp), %eax
	addl	$units.0, %eax
	movb	(%eax), %al
	movsbl	%al, %eax
	subl	$12, %esp
	pushl	%eax
	pushl	-48(%ebp)
	pushl	$.LC2
	pushl	$24
	leal	-72(%ebp), %eax
	pushl	%eax
	call	snprintf
	addl	$32, %esp
.L3:
	subl	$4, %esp
	pushl	12(%ebp)
	leal	-72(%ebp), %eax
	pushl	%eax
	pushl	$.LC3
	call	printf
	addl	$16, %esp
	nop
	leal	-12(%ebp), %esp
	popl	%ebx
	popl	%esi
	popl	%edi
	popl	%ebp
	ret
	.size	show, .-show
	.type	on_disk, @function
on_disk:
	pushl	%ebp
	movl	%esp, %ebp
	cmpl	$511, 12(%ebp)
	jbe	.L11
	movl	12(%ebp), %eax
	andl	$511, %eax
	testl	%eax, %eax
	je	.L12
.L11:
	movl	$512, 12(%ebp)
.L12:
	movl	8(%ebp), %eax
	movl	$0, %edx
	divl	12(%ebp)
	movl	%eax, %ecx
	movl	8(%ebp), %eax
	movl	$0, %edx
	divl	12(%ebp)
	movl	%edx, %eax
	testl	%eax, %eax
	setne	%al
	andl	$255, %eax
	leal	(%ecx,%eax), %edx
	movl	12(%ebp), %eax
	shrl	$9, %eax
	imull	%edx, %eax
	popl	%ebp
	ret
	.size	on_disk, .-on_disk
	.section	.rodata
.LC4:
	.string	"du: %s: %s\n"
.LC5:
	.string	"du: %s: out of memory\n"
.LC6:
	.string	"%s%s"
.LC7:
	.string	"%s/%s"
	.text
	.type	walk, @function
walk:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$180, %esp
	movl	$0, -12(%ebp)
	movl	$0, -16(%ebp)
	movl	$0, -20(%ebp)
	movl	$0, -24(%ebp)
	subl	$12, %esp
	pushl	8(%ebp)
	call	strlen
	addl	$16, %esp
	movl	%eax, -32(%ebp)
	subl	$8, %esp
	leal	-176(%ebp), %eax
	pushl	%eax
	pushl	8(%ebp)
	call	statfs
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L15
	movl	-176(%ebp), %eax
	jmp	.L16
.L15:
	movl	$0, %eax
.L16:
	movl	%eax, -36(%ebp)
	subl	$12, %esp
	pushl	8(%ebp)
	call	opendir
	addl	$16, %esp
	movl	%eax, -40(%ebp)
	cmpl	$0, -40(%ebp)
	jne	.L19
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	stderr, %edx
	pushl	%eax
	pushl	8(%ebp)
	pushl	$.LC4
	pushl	%edx
	call	fprintf
	addl	$16, %esp
	movl	$1, status
	movl	$0, %eax
	jmp	.L37
.L26:
	movl	-20(%ebp), %eax
	cmpl	-24(%ebp), %eax
	jne	.L20
	cmpl	$0, -24(%ebp)
	je	.L21
	movl	-24(%ebp), %eax
	addl	%eax, %eax
	jmp	.L22
.L21:
	movl	$32, %eax
.L22:
	movl	%eax, -48(%ebp)
	movl	-48(%ebp), %edx
	movl	%edx, %eax
	addl	%eax, %eax
	addl	%edx, %eax
	sall	$2, %eax
	subl	$8, %esp
	pushl	%eax
	pushl	-12(%ebp)
	call	realloc
	addl	$16, %esp
	movl	%eax, -52(%ebp)
	cmpl	$0, -52(%ebp)
	je	.L38
	movl	-52(%ebp), %eax
	movl	%eax, -12(%ebp)
	movl	-48(%ebp), %eax
	movl	%eax, -24(%ebp)
.L20:
	movl	-44(%ebp), %edx
	movl	-20(%ebp), %ecx
	movl	%ecx, %eax
	addl	%eax, %eax
	addl	%ecx, %eax
	sall	$2, %eax
	movl	%eax, %ecx
	movl	-12(%ebp), %eax
	leal	(%ecx,%eax), %ebx
	subl	$12, %esp
	pushl	%edx
	call	strdup
	addl	$16, %esp
	movl	%eax, (%ebx)
	movl	(%ebx), %eax
	testl	%eax, %eax
	je	.L39
	movl	-44(%ebp), %eax
	movl	256(%eax), %eax
	cmpl	$2, %eax
	sete	%dl
	movl	-20(%ebp), %ecx
	movl	%ecx, %eax
	addl	%eax, %eax
	addl	%ecx, %eax
	sall	$2, %eax
	movl	%eax, %ecx
	movl	-12(%ebp), %eax
	addl	%eax, %ecx
	xorl	%eax, %eax
	movb	%dl, %al
	movl	%eax, 4(%ecx)
	movl	-20(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -20(%ebp)
	movl	%eax, %edx
	movl	%edx, %eax
	addl	%eax, %eax
	addl	%edx, %eax
	sall	$2, %eax
	movl	%eax, %edx
	movl	-12(%ebp), %eax
	addl	%eax, %edx
	movl	-44(%ebp), %eax
	movl	260(%eax), %eax
	movl	%eax, 8(%edx)
.L19:
	subl	$12, %esp
	pushl	-40(%ebp)
	call	readdir
	addl	$16, %esp
	movl	%eax, -44(%ebp)
	cmpl	$0, -44(%ebp)
	jne	.L26
	jmp	.L24
.L38:
	nop
	jmp	.L24
.L39:
	nop
.L24:
	cmpl	$0, -44(%ebp)
	je	.L27
	movl	stderr, %eax
	subl	$4, %esp
	pushl	8(%ebp)
	pushl	$.LC5
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$1, status
.L27:
	subl	$12, %esp
	pushl	-40(%ebp)
	call	closedir
	addl	$16, %esp
	movl	$0, -28(%ebp)
	jmp	.L28
.L34:
	movl	-28(%ebp), %edx
	movl	%edx, %eax
	addl	%eax, %eax
	addl	%edx, %eax
	sall	$2, %eax
	movl	%eax, %edx
	movl	-12(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$12, %esp
	pushl	%eax
	call	strlen
	addl	$16, %esp
	movl	-32(%ebp), %edx
	addl	%edx, %eax
	addl	$2, %eax
	subl	$12, %esp
	pushl	%eax
	call	malloc
	addl	$16, %esp
	movl	%eax, -56(%ebp)
	cmpl	$0, -56(%ebp)
	je	.L29
	movl	-28(%ebp), %edx
	movl	%edx, %eax
	addl	%eax, %eax
	addl	%edx, %eax
	sall	$2, %eax
	movl	%eax, %edx
	movl	-12(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %edx
	cmpl	$0, -32(%ebp)
	je	.L30
	movl	-32(%ebp), %eax
	leal	-1(%eax), %ecx
	movl	8(%ebp), %eax
	addl	%ecx, %eax
	movb	(%eax), %al
	cmpb	$47, %al
	jne	.L30
	movl	$.LC6, %eax
	jmp	.L31
.L30:
	movl	$.LC7, %eax
.L31:
	pushl	%edx
	pushl	8(%ebp)
	pushl	%eax
	pushl	-56(%ebp)
	call	sprintf
	addl	$16, %esp
	movl	-28(%ebp), %edx
	movl	%edx, %eax
	addl	%eax, %eax
	addl	%edx, %eax
	sall	$2, %eax
	movl	%eax, %edx
	movl	-12(%ebp), %eax
	addl	%edx, %eax
	movl	4(%eax), %eax
	testl	%eax, %eax
	je	.L32
	subl	$8, %esp
	pushl	$0
	pushl	-56(%ebp)
	call	walk
	addl	$16, %esp
	addl	%eax, -16(%ebp)
	jmp	.L33
.L32:
	movl	-28(%ebp), %edx
	movl	%edx, %eax
	addl	%eax, %eax
	addl	%edx, %eax
	sall	$2, %eax
	movl	%eax, %edx
	movl	-12(%ebp), %eax
	addl	%edx, %eax
	movl	8(%eax), %eax
	subl	$8, %esp
	pushl	-36(%ebp)
	pushl	%eax
	call	on_disk
	addl	$16, %esp
	movl	%eax, -60(%ebp)
	movl	-60(%ebp), %eax
	addl	%eax, -16(%ebp)
	movl	all, %eax
	testl	%eax, %eax
	je	.L33
	movl	summary, %eax
	testl	%eax, %eax
	jne	.L33
	subl	$8, %esp
	pushl	-56(%ebp)
	pushl	-60(%ebp)
	call	show
	addl	$16, %esp
.L33:
	subl	$12, %esp
	pushl	-56(%ebp)
	call	free
	addl	$16, %esp
.L29:
	movl	-28(%ebp), %edx
	movl	%edx, %eax
	addl	%eax, %eax
	addl	%edx, %eax
	sall	$2, %eax
	movl	%eax, %edx
	movl	-12(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$12, %esp
	pushl	%eax
	call	free
	addl	$16, %esp
	incl	-28(%ebp)
.L28:
	movl	-28(%ebp), %eax
	cmpl	-20(%ebp), %eax
	jl	.L34
	subl	$12, %esp
	pushl	-12(%ebp)
	call	free
	addl	$16, %esp
	cmpl	$0, 12(%ebp)
	jne	.L35
	movl	summary, %eax
	testl	%eax, %eax
	jne	.L36
.L35:
	subl	$8, %esp
	pushl	8(%ebp)
	pushl	-16(%ebp)
	call	show
	addl	$16, %esp
.L36:
	movl	-16(%ebp), %eax
.L37:
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	walk, .-walk
	.type	du, @function
du:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$168, %esp
	subl	$8, %esp
	leal	-48(%ebp), %eax
	pushl	%eax
	pushl	8(%ebp)
	call	stat
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L41
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	stderr, %edx
	pushl	%eax
	pushl	8(%ebp)
	pushl	$.LC4
	pushl	%edx
	call	fprintf
	addl	$16, %esp
	movl	$1, status
	jmp	.L40
.L41:
	movl	-48(%ebp), %eax
	cmpl	$2, %eax
	jne	.L43
	subl	$8, %esp
	pushl	$1
	pushl	8(%ebp)
	call	walk
	addl	$16, %esp
	jmp	.L40
.L43:
	subl	$8, %esp
	leal	-164(%ebp), %eax
	pushl	%eax
	pushl	8(%ebp)
	call	statfs
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L45
	movl	-164(%ebp), %eax
	jmp	.L46
.L45:
	movl	$0, %eax
.L46:
	movl	-44(%ebp), %edx
	subl	$8, %esp
	pushl	%eax
	pushl	%edx
	call	on_disk
	addl	$16, %esp
	subl	$8, %esp
	pushl	8(%ebp)
	pushl	%eax
	call	show
	addl	$16, %esp
.L40:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	du, .-du
	.section	.rodata
.LC8:
	.string	"--"
	.align 4
.LC9:
	.string	"usage: du [-s] [-a] [-h] [path...]\n"
.LC10:
	.string	"."
	.text
	.globl	main
	.type	main, @function
main:
	leal	4(%esp), %ecx
	andl	$-16, %esp
	pushl	-4(%ecx)
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	pushl	%ecx
	subl	$16, %esp
	movl	%ecx, %ebx
	movl	$1, -12(%ebp)
	jmp	.L48
.L58:
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	incl	%eax
	movl	%eax, -16(%ebp)
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	$.LC8
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L51
	incl	-12(%ebp)
	jmp	.L50
.L57:
	movl	-16(%ebp), %eax
	movb	(%eax), %al
	cmpb	$115, %al
	jne	.L52
	movl	$1, summary
	jmp	.L53
.L52:
	movl	-16(%ebp), %eax
	movb	(%eax), %al
	cmpb	$97, %al
	jne	.L54
	movl	$1, all
	jmp	.L53
.L54:
	movl	-16(%ebp), %eax
	movb	(%eax), %al
	cmpb	$104, %al
	jne	.L55
	movl	$1, human
	jmp	.L53
.L55:
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC9
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	jmp	.L56
.L53:
	incl	-16(%ebp)
.L51:
	movl	-16(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L57
	incl	-12(%ebp)
.L48:
	movl	-12(%ebp), %eax
	cmpl	(%ebx), %eax
	jge	.L50
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	movb	(%eax), %al
	cmpb	$45, %al
	jne	.L50
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	incl	%eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L58
.L50:
	movl	-12(%ebp), %eax
	cmpl	(%ebx), %eax
	jne	.L60
	subl	$12, %esp
	pushl	$.LC10
	call	du
	addl	$16, %esp
	jmp	.L60
.L61:
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$12, %esp
	pushl	%eax
	call	du
	addl	$16, %esp
	incl	-12(%ebp)
.L60:
	movl	-12(%ebp), %eax
	cmpl	(%ebx), %eax
	jl	.L61
	movl	stdout, %eax
	subl	$12, %esp
	pushl	%eax
	call	fflush
	addl	$16, %esp
	movl	status, %eax
.L56:
	leal	-8(%ebp), %esp
	popl	%ecx
	popl	%ebx
	popl	%ebp
	leal	-4(%ecx), %esp
	ret
	.size	main, .-main
	.section	.rodata
	.align 4
	.type	units.0, @object
	.size	units.0, 5
units.0:
	.string	"KMGT"
	.ident	"GCC: (Debian 12.2.0-14+deb12u1) 12.2.0"
	.section	.note.GNU-stack,"",@progbits
