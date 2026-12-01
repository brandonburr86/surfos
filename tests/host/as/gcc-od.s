	.file	"od.c"
	.text
	.section	.rodata
.LC0:
	.string	"?"
	.data
	.align 4
	.type	lu_prog, @object
	.size	lu_prog, 4
lu_prog:
	.long	.LC0
	.section	.rodata
.LC1:
	.string	"%s: out of memory\n"
	.text
	.type	lu_alloc, @function
lu_alloc:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	subl	$8, %esp
	pushl	12(%ebp)
	pushl	8(%ebp)
	call	realloc
	addl	$16, %esp
	movl	%eax, 8(%ebp)
	cmpl	$0, 8(%ebp)
	jne	.L2
	movl	lu_prog, %edx
	movl	stderr, %eax
	subl	$4, %esp
	pushl	%edx
	pushl	$.LC1
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	subl	$12, %esp
	pushl	$2
	call	exit
.L2:
	movl	8(%ebp), %eax
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	lu_alloc, .-lu_alloc
	.type	lu_getline, @function
lu_getline:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	movl	$0, -12(%ebp)
	movl	20(%ebp), %eax
	movl	$0, (%eax)
	jmp	.L5
.L11:
	movl	-12(%ebp), %eax
	leal	2(%eax), %edx
	movl	16(%ebp), %eax
	movl	(%eax), %eax
	cmpl	%edx, %eax
	jnb	.L6
	movl	16(%ebp), %eax
	movl	(%eax), %eax
	testl	%eax, %eax
	je	.L7
	movl	16(%ebp), %eax
	movl	(%eax), %eax
	addl	%eax, %eax
	movl	%eax, %edx
	jmp	.L8
.L7:
	movl	$128, %edx
.L8:
	movl	16(%ebp), %eax
	movl	%edx, (%eax)
	movl	16(%ebp), %eax
	movl	(%eax), %edx
	movl	12(%ebp), %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	%edx
	pushl	%eax
	call	lu_alloc
	addl	$16, %esp
	movl	12(%ebp), %edx
	movl	%eax, (%edx)
.L6:
	cmpl	$10, -16(%ebp)
	jne	.L9
	movl	20(%ebp), %eax
	movl	$1, (%eax)
	jmp	.L10
.L9:
	movl	12(%ebp), %eax
	movl	(%eax), %ecx
	movl	-12(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -12(%ebp)
	addl	%ecx, %eax
	movl	-16(%ebp), %edx
	movb	%dl, (%eax)
.L5:
	subl	$12, %esp
	pushl	8(%ebp)
	call	getc
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	cmpl	$-1, -16(%ebp)
	jne	.L11
.L10:
	cmpl	$-1, -16(%ebp)
	jne	.L12
	cmpl	$0, -12(%ebp)
	jne	.L12
	movl	$-1, %eax
	jmp	.L13
.L12:
	movl	16(%ebp), %eax
	movl	(%eax), %eax
	testl	%eax, %eax
	jne	.L14
	movl	16(%ebp), %eax
	movl	$128, (%eax)
	movl	16(%ebp), %eax
	movl	(%eax), %edx
	movl	12(%ebp), %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	%edx
	pushl	%eax
	call	lu_alloc
	addl	$16, %esp
	movl	12(%ebp), %edx
	movl	%eax, (%edx)
.L14:
	movl	12(%ebp), %eax
	movl	(%eax), %edx
	movl	-12(%ebp), %eax
	addl	%edx, %eax
	movb	$0, (%eax)
	movl	-12(%ebp), %eax
.L13:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	lu_getline, .-lu_getline
	.section	.rodata
.LC2:
	.string	"-"
.LC3:
	.string	"r"
.LC4:
	.string	"%s: %s: %s\n"
	.text
	.type	lu_open, @function
lu_open:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	subl	$8, %esp
	pushl	$.LC2
	pushl	8(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L16
	movl	stdin, %eax
	jmp	.L17
.L16:
	subl	$8, %esp
	pushl	$.LC3
	pushl	8(%ebp)
	call	fopen
	addl	$16, %esp
	movl	%eax, -12(%ebp)
	cmpl	$0, -12(%ebp)
	jne	.L18
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	lu_prog, %ecx
	movl	stderr, %edx
	subl	$12, %esp
	pushl	%eax
	pushl	8(%ebp)
	pushl	%ecx
	pushl	$.LC4
	pushl	%edx
	call	fprintf
	addl	$32, %esp
.L18:
	movl	-12(%ebp), %eax
.L17:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	lu_open, .-lu_open
	.type	lu_close, @function
lu_close:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	movl	stdin, %eax
	cmpl	%eax, 8(%ebp)
	je	.L21
	subl	$12, %esp
	pushl	8(%ebp)
	call	fclose
	addl	$16, %esp
.L21:
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	lu_close, .-lu_close
	.type	cli_seq, @function
cli_seq:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$32, %esp
	movl	8(%ebp), %eax
	movb	(%eax), %al
	andl	$255, %eax
	movl	%eax, -16(%ebp)
	movl	$128, -4(%ebp)
	movl	$191, -8(%ebp)
	cmpl	$193, -16(%ebp)
	jbe	.L23
	cmpl	$244, -16(%ebp)
	jbe	.L24
.L23:
	movl	$1, %eax
	jmp	.L25
.L24:
	cmpl	$223, -16(%ebp)
	jbe	.L26
	cmpl	$239, -16(%ebp)
	ja	.L27
	movl	$3, %eax
	jmp	.L29
.L27:
	movl	$4, %eax
	jmp	.L29
.L26:
	movl	$2, %eax
.L29:
	movl	%eax, -20(%ebp)
	movl	-20(%ebp), %eax
	cmpl	%eax, 12(%ebp)
	jnb	.L30
	movl	$1, %eax
	jmp	.L25
.L30:
	cmpl	$224, -16(%ebp)
	jne	.L31
	movl	$160, -4(%ebp)
	jmp	.L32
.L31:
	cmpl	$237, -16(%ebp)
	jne	.L33
	movl	$159, -8(%ebp)
	jmp	.L32
.L33:
	cmpl	$240, -16(%ebp)
	jne	.L34
	movl	$144, -4(%ebp)
	jmp	.L32
.L34:
	cmpl	$244, -16(%ebp)
	jne	.L32
	movl	$143, -8(%ebp)
.L32:
	movl	$1, -12(%ebp)
	jmp	.L35
.L38:
	movl	-12(%ebp), %edx
	movl	8(%ebp), %eax
	addl	%edx, %eax
	movb	(%eax), %al
	andl	$255, %eax
	cmpl	-4(%ebp), %eax
	jb	.L36
	movl	-12(%ebp), %edx
	movl	8(%ebp), %eax
	addl	%edx, %eax
	movb	(%eax), %al
	andl	$255, %eax
	cmpl	%eax, -8(%ebp)
	jnb	.L37
.L36:
	movl	$1, %eax
	jmp	.L25
.L37:
	movl	$128, -4(%ebp)
	movl	$191, -8(%ebp)
	incl	-12(%ebp)
.L35:
	movl	-12(%ebp), %eax
	cmpl	-20(%ebp), %eax
	jl	.L38
	movl	-20(%ebp), %eax
.L25:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	cli_seq, .-cli_seq
	.type	cli_in_start, @function
cli_in_start:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	subl	$12, %esp
	pushl	12(%ebp)
	call	fileno
	addl	$16, %esp
	movl	8(%ebp), %edx
	movl	%eax, (%edx)
	movl	8(%ebp), %eax
	movl	$0, 8(%eax)
	movl	8(%ebp), %eax
	movl	8(%eax), %edx
	movl	8(%ebp), %eax
	movl	%edx, 4(%eax)
	movl	8(%ebp), %eax
	movl	$0, 16(%eax)
	movl	8(%ebp), %eax
	movl	16(%eax), %edx
	movl	8(%ebp), %eax
	movl	%edx, 12(%eax)
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	cli_in_start, .-cli_in_start
	.type	cli_in_fill, @function
cli_in_fill:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	movl	8(%ebp), %eax
	movl	16(%eax), %edx
	movl	8(%ebp), %eax
	movl	12(%eax), %eax
	subl	%eax, %edx
	movl	%edx, -12(%ebp)
	movl	8(%ebp), %eax
	leal	20(%eax), %edx
	movl	8(%ebp), %eax
	movl	12(%eax), %eax
	addl	%eax, %edx
	movl	8(%ebp), %eax
	addl	$20, %eax
	subl	$4, %esp
	pushl	-12(%ebp)
	pushl	%edx
	pushl	%eax
	call	memmove
	addl	$16, %esp
	movl	8(%ebp), %eax
	movl	$0, 12(%eax)
	movl	8(%ebp), %eax
	movl	-12(%ebp), %edx
	movl	%edx, 16(%eax)
	movl	$4096, %eax
	subl	-12(%ebp), %eax
	movl	%eax, %edx
	movl	8(%ebp), %eax
	leal	20(%eax), %ecx
	movl	-12(%ebp), %eax
	addl	%eax, %ecx
	movl	8(%ebp), %eax
	movl	(%eax), %eax
	subl	$4, %esp
	pushl	%edx
	pushl	%ecx
	pushl	%eax
	call	read
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	cmpl	$0, -16(%ebp)
	jle	.L41
	movl	8(%ebp), %eax
	movl	16(%eax), %edx
	movl	-16(%ebp), %eax
	addl	%eax, %edx
	movl	8(%ebp), %eax
	movl	%edx, 16(%eax)
	jmp	.L43
.L41:
	movl	8(%ebp), %eax
	movl	$1, 4(%eax)
	cmpl	$0, -16(%ebp)
	jns	.L43
	movl	errno, %edx
	movl	8(%ebp), %eax
	movl	%edx, 8(%eax)
.L43:
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	cli_in_fill, .-cli_in_fill
	.type	cli_in_next, @function
cli_in_next:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	jmp	.L45
.L48:
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	testl	%eax, %eax
	je	.L46
	movl	$0, %eax
	jmp	.L47
.L46:
	subl	$12, %esp
	pushl	8(%ebp)
	call	cli_in_fill
	addl	$16, %esp
.L45:
	movl	8(%ebp), %eax
	movl	12(%eax), %edx
	movl	8(%ebp), %eax
	movl	16(%eax), %eax
	cmpl	%eax, %edx
	je	.L48
	movl	8(%ebp), %eax
	movl	12(%eax), %eax
	movl	8(%ebp), %edx
	movb	20(%edx,%eax), %al
	andl	$255, %eax
	movl	%eax, -12(%ebp)
	cmpl	$193, -12(%ebp)
	jbe	.L49
	cmpl	$244, -12(%ebp)
	ja	.L49
	cmpl	$223, -12(%ebp)
	jbe	.L50
	cmpl	$239, -12(%ebp)
	ja	.L51
	movl	$3, %eax
	jmp	.L54
.L51:
	movl	$4, %eax
	jmp	.L54
.L50:
	movl	$2, %eax
	jmp	.L54
.L49:
	movl	$1, %eax
.L54:
	movl	%eax, -16(%ebp)
	jmp	.L55
.L57:
	subl	$12, %esp
	pushl	8(%ebp)
	call	cli_in_fill
	addl	$16, %esp
.L55:
	movl	8(%ebp), %eax
	movl	16(%eax), %edx
	movl	8(%ebp), %eax
	movl	12(%eax), %eax
	subl	%eax, %edx
	cmpl	-16(%ebp), %edx
	jnb	.L56
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	testl	%eax, %eax
	je	.L57
.L56:
	movl	8(%ebp), %eax
	movl	16(%eax), %edx
	movl	8(%ebp), %eax
	movl	12(%eax), %eax
	subl	%eax, %edx
	movl	8(%ebp), %eax
	leal	20(%eax), %ecx
	movl	8(%ebp), %eax
	movl	12(%eax), %eax
	addl	%ecx, %eax
	subl	$8, %esp
	pushl	%edx
	pushl	%eax
	call	cli_seq
	addl	$16, %esp
	movl	%eax, -20(%ebp)
	movl	8(%ebp), %eax
	leal	20(%eax), %edx
	movl	8(%ebp), %eax
	movl	12(%eax), %eax
	addl	%eax, %edx
	movl	12(%ebp), %eax
	movl	%edx, (%eax)
	movl	8(%ebp), %eax
	movl	12(%eax), %edx
	movl	-20(%ebp), %eax
	addl	%eax, %edx
	movl	8(%ebp), %eax
	movl	%edx, 12(%eax)
	movl	-20(%ebp), %eax
.L47:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	cli_in_next, .-cli_in_next
	.type	cli_clean, @function
cli_clean:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$36, %esp
	movl	8(%ebp), %eax
	movl	%eax, -20(%ebp)
	subl	$12, %esp
	pushl	8(%ebp)
	call	strlen
	addl	$16, %esp
	movl	%eax, -24(%ebp)
	movl	$0, -12(%ebp)
	movl	$0, -16(%ebp)
	jmp	.L59
.L66:
	movl	-24(%ebp), %eax
	subl	-12(%ebp), %eax
	movl	-20(%ebp), %ecx
	movl	-12(%ebp), %edx
	addl	%ecx, %edx
	subl	$8, %esp
	pushl	%eax
	pushl	%edx
	call	cli_seq
	addl	$16, %esp
	movl	%eax, -28(%ebp)
	cmpl	$1, -28(%ebp)
	jne	.L60
	movl	-20(%ebp), %edx
	movl	-12(%ebp), %eax
	addl	%edx, %eax
	movb	(%eax), %al
	cmpb	$31, %al
	jbe	.L61
	movl	-20(%ebp), %edx
	movl	-12(%ebp), %eax
	addl	%edx, %eax
	movb	(%eax), %al
	cmpb	$126, %al
	ja	.L61
	movl	-20(%ebp), %edx
	movl	-12(%ebp), %eax
	addl	%edx, %eax
	movb	(%eax), %al
	movb	%al, %dl
	jmp	.L62
.L61:
	movb	$63, %dl
.L62:
	movl	-16(%ebp), %eax
	leal	1(%eax), %ecx
	movl	%ecx, -16(%ebp)
	movl	12(%ebp), %ecx
	addl	%ecx, %eax
	movb	%dl, (%eax)
	jmp	.L63
.L60:
	movl	-20(%ebp), %edx
	movl	-12(%ebp), %eax
	addl	%edx, %eax
	movb	(%eax), %al
	cmpb	$-62, %al
	jne	.L64
	movl	-12(%ebp), %eax
	leal	1(%eax), %edx
	movl	-20(%ebp), %eax
	addl	%edx, %eax
	movb	(%eax), %al
	cmpb	$-97, %al
	ja	.L64
	movl	-16(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -16(%ebp)
	movl	12(%ebp), %edx
	addl	%edx, %eax
	movb	$63, (%eax)
	jmp	.L63
.L64:
	movl	-28(%ebp), %eax
	movl	-20(%ebp), %ecx
	movl	-12(%ebp), %edx
	addl	%edx, %ecx
	movl	12(%ebp), %ebx
	movl	-16(%ebp), %edx
	addl	%ebx, %edx
	subl	$4, %esp
	pushl	%eax
	pushl	%ecx
	pushl	%edx
	call	memcpy
	addl	$16, %esp
	movl	-28(%ebp), %eax
	addl	%eax, -16(%ebp)
.L63:
	movl	-28(%ebp), %eax
	addl	%eax, -12(%ebp)
.L59:
	movl	-12(%ebp), %eax
	cmpl	-24(%ebp), %eax
	jnb	.L65
	movl	16(%ebp), %eax
	subl	-16(%ebp), %eax
	cmpl	$4, %eax
	ja	.L66
.L65:
	movl	12(%ebp), %edx
	movl	-16(%ebp), %eax
	addl	%edx, %eax
	movb	$0, (%eax)
	movl	12(%ebp), %eax
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	cli_clean, .-cli_clean
	.type	cli_number, @function
cli_number:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$20, %esp
	movl	$0, -16(%ebp)
	movl	$0, -12(%ebp)
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$47, %al
	jle	.L69
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$57, %al
	jle	.L72
.L69:
	movl	$-1, %eax
	jmp	.L71
.L76:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	movsbl	%al, %eax
	subl	$48, %eax
	movl	%eax, -20(%ebp)
	movl	$-1717986919, %edx
	movl	$429496729, %eax
	cmpl	-16(%ebp), %edx
	sbbl	-12(%ebp), %eax
	jc	.L73
	movl	-16(%ebp), %eax
	movl	-12(%ebp), %edx
	xorl	$-1717986919, %eax
	xorl	$429496729, %edx
	orl	%edx, %eax
	testl	%eax, %eax
	jne	.L74
	cmpl	$5, -20(%ebp)
	jbe	.L74
.L73:
	movl	$-1, %eax
	jmp	.L71
.L74:
	movl	-16(%ebp), %ecx
	movl	-12(%ebp), %ebx
	movl	%ecx, %eax
	movl	%ebx, %edx
	shldl	$2, %eax, %edx
	addl	%eax, %eax
	addl	%eax, %eax
	addl	%ecx, %eax
	adcl	%ebx, %edx
	addl	%eax, %eax
	adcl	%edx, %edx
	movl	%eax, %ecx
	movl	%edx, %ebx
	movl	-20(%ebp), %eax
	movl	$0, %edx
	addl	%ecx, %eax
	adcl	%ebx, %edx
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	incl	8(%ebp)
.L72:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$47, %al
	jle	.L75
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$57, %al
	jle	.L76
.L75:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	je	.L77
	movl	$-1, %eax
	jmp	.L71
.L77:
	movl	12(%ebp), %ecx
	movl	-16(%ebp), %eax
	movl	-12(%ebp), %edx
	movl	%eax, (%ecx)
	movl	%edx, 4(%ecx)
	movl	$0, %eax
.L71:
	addl	$20, %esp
	popl	%ebx
	popl	%ebp
	ret
	.size	cli_number, .-cli_number
	.type	cli_int, @function
cli_int:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$20, %esp
	leal	-16(%ebp), %eax
	pushl	%eax
	pushl	8(%ebp)
	call	cli_number
	addl	$8, %esp
	testl	%eax, %eax
	js	.L79
	movl	-16(%ebp), %eax
	movl	-12(%ebp), %edx
	movl	$2147483647, %ebx
	movl	$0, %ecx
	cmpl	%eax, %ebx
	sbbl	%edx, %ecx
	jnc	.L80
.L79:
	movl	$-1, %eax
	jmp	.L82
.L80:
	movl	-16(%ebp), %eax
	movl	-12(%ebp), %edx
	movl	%eax, %edx
	movl	12(%ebp), %eax
	movl	%edx, (%eax)
	movl	$0, %eax
.L82:
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	cli_int, .-cli_int
	.section	.rodata
.LC5:
	.string	"%s: standard output: %s\n"
	.text
	.type	cli_flush, @function
cli_flush:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	movl	stdout, %eax
	subl	$12, %esp
	pushl	%eax
	call	fflush
	addl	$16, %esp
	cmpl	$-1, %eax
	je	.L84
	movl	stdout, %eax
	subl	$12, %esp
	pushl	%eax
	call	ferror
	addl	$16, %esp
	testl	%eax, %eax
	je	.L85
.L84:
	movl	errno, %eax
	testl	%eax, %eax
	je	.L86
	movl	errno, %eax
	jmp	.L87
.L86:
	movl	$5, %eax
.L87:
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	stderr, %edx
	pushl	%eax
	pushl	8(%ebp)
	pushl	$.LC5
	pushl	%edx
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	jmp	.L88
.L85:
	movl	$0, %eax
.L88:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	cli_flush, .-cli_flush
	.local	specs
	.comm	specs,256,32
	.local	nspecs
	.comm	nspecs,4,4
	.data
	.type	base, @object
	.size	base, 1
base:
	.byte	111
	.local	line_width
	.comm	line_width,4,4
	.section	.rodata
.LC6:
	.string	"nul"
.LC7:
	.string	"soh"
.LC8:
	.string	"stx"
.LC9:
	.string	"etx"
.LC10:
	.string	"eot"
.LC11:
	.string	"enq"
.LC12:
	.string	"ack"
.LC13:
	.string	"bel"
.LC14:
	.string	"bs"
.LC15:
	.string	"ht"
.LC16:
	.string	"nl"
.LC17:
	.string	"vt"
.LC18:
	.string	"ff"
.LC19:
	.string	"cr"
.LC20:
	.string	"so"
.LC21:
	.string	"si"
.LC22:
	.string	"dle"
.LC23:
	.string	"dc1"
.LC24:
	.string	"dc2"
.LC25:
	.string	"dc3"
.LC26:
	.string	"dc4"
.LC27:
	.string	"nak"
.LC28:
	.string	"syn"
.LC29:
	.string	"etb"
.LC30:
	.string	"can"
.LC31:
	.string	"em"
.LC32:
	.string	"sub"
.LC33:
	.string	"esc"
.LC34:
	.string	"fs"
.LC35:
	.string	"gs"
.LC36:
	.string	"rs"
.LC37:
	.string	"us"
.LC38:
	.string	"sp"
	.align 32
	.type	ascii_names, @object
	.size	ascii_names, 132
ascii_names:
	.long	.LC6
	.long	.LC7
	.long	.LC8
	.long	.LC9
	.long	.LC10
	.long	.LC11
	.long	.LC12
	.long	.LC13
	.long	.LC14
	.long	.LC15
	.long	.LC16
	.long	.LC17
	.long	.LC18
	.long	.LC19
	.long	.LC20
	.long	.LC21
	.long	.LC22
	.long	.LC23
	.long	.LC24
	.long	.LC25
	.long	.LC26
	.long	.LC27
	.long	.LC28
	.long	.LC29
	.long	.LC30
	.long	.LC31
	.long	.LC32
	.long	.LC33
	.long	.LC34
	.long	.LC35
	.long	.LC36
	.long	.LC37
	.long	.LC38
	.text
	.type	number_digits, @function
number_digits:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$20, %esp
	movl	8(%ebp), %eax
	movb	%al, -20(%ebp)
	cmpl	$1, 12(%ebp)
	je	.L90
	cmpl	$2, 12(%ebp)
	je	.L91
	cmpl	$4, 12(%ebp)
	jne	.L92
	movl	$2, %eax
	jmp	.L95
.L92:
	movl	$3, %eax
	jmp	.L95
.L91:
	movl	$1, %eax
	jmp	.L95
.L90:
	movl	$0, %eax
.L95:
	movl	%eax, -4(%ebp)
	cmpb	$111, -20(%ebp)
	jne	.L96
	movl	-4(%ebp), %eax
	addl	$o.9, %eax
	movb	(%eax), %al
	andl	$255, %eax
	jmp	.L102
.L96:
	cmpb	$100, -20(%ebp)
	jne	.L98
	movl	-4(%ebp), %eax
	addl	$d.8, %eax
	movb	(%eax), %al
	andl	$255, %eax
	jmp	.L102
.L98:
	cmpb	$117, -20(%ebp)
	jne	.L100
	movl	-4(%ebp), %eax
	addl	$u.7, %eax
	movb	(%eax), %al
	andl	$255, %eax
	jmp	.L102
.L100:
	movl	-4(%ebp), %eax
	addl	$x.6, %eax
	movb	(%eax), %al
	andl	$255, %eax
.L102:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	number_digits, .-number_digits
	.section	.rodata
.LC39:
	.string	"od: at most %d types\n"
	.text
	.type	add_spec, @function
add_spec:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$40, %esp
	movl	8(%ebp), %eax
	movb	%al, -28(%ebp)
	movl	nspecs, %eax
	cmpl	$16, %eax
	jne	.L104
	movl	stderr, %eax
	subl	$4, %esp
	pushl	$16
	pushl	$.LC39
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$-1, %eax
	jmp	.L105
.L104:
	movl	nspecs, %eax
	leal	1(%eax), %edx
	movl	%edx, nspecs
	sall	$4, %eax
	addl	$specs, %eax
	movl	%eax, -12(%ebp)
	movl	-12(%ebp), %eax
	movb	-28(%ebp), %dl
	movb	%dl, (%eax)
	movl	-12(%ebp), %eax
	movl	12(%ebp), %edx
	movl	%edx, 4(%eax)
	movl	-12(%ebp), %eax
	movl	16(%ebp), %edx
	movl	%edx, 12(%eax)
	cmpb	$97, -28(%ebp)
	je	.L106
	cmpb	$99, -28(%ebp)
	je	.L106
	movsbl	-28(%ebp), %eax
	subl	$8, %esp
	pushl	12(%ebp)
	pushl	%eax
	call	number_digits
	addl	$16, %esp
	jmp	.L107
.L106:
	movl	$3, %eax
.L107:
	movl	-12(%ebp), %edx
	movl	%eax, 8(%edx)
	movl	$0, %eax
.L105:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	add_spec, .-add_spec
	.section	.rodata
	.align 4
.LC40:
	.string	"od: -t f: floating point is not supported\n"
.LC41:
	.string	"acdoux"
	.text
	.type	parse_types, @function
parse_types:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	movl	8(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L111
	movl	$-1, %eax
	jmp	.L110
.L124:
	movl	8(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, 8(%ebp)
	movb	(%eax), %al
	movb	%al, -17(%ebp)
	movl	$1, -12(%ebp)
	movl	$0, -16(%ebp)
	cmpb	$102, -17(%ebp)
	jne	.L112
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC40
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$-1, %eax
	jmp	.L110
.L112:
	movsbl	-17(%ebp), %eax
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC41
	call	strchr
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L113
	movl	$-1, %eax
	jmp	.L110
.L113:
	cmpb	$97, -17(%ebp)
	je	.L114
	cmpb	$99, -17(%ebp)
	je	.L114
	movl	$4, -12(%ebp)
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$67, %al
	jne	.L115
	movl	$1, -12(%ebp)
	jmp	.L116
.L115:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$83, %al
	jne	.L117
	movl	$2, -12(%ebp)
	jmp	.L116
.L117:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$73, %al
	je	.L118
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$76, %al
	jne	.L119
.L118:
	movl	$4, -12(%ebp)
	jmp	.L116
.L119:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$47, %al
	jle	.L120
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$57, %al
	jg	.L120
	movl	8(%ebp), %eax
	movb	(%eax), %al
	movsbl	%al, %eax
	subl	$48, %eax
	movl	%eax, -12(%ebp)
	cmpl	$1, -12(%ebp)
	je	.L121
	cmpl	$2, -12(%ebp)
	je	.L121
	cmpl	$4, -12(%ebp)
	je	.L121
	cmpl	$8, -12(%ebp)
	je	.L121
	movl	$-1, %eax
	jmp	.L110
.L121:
	movl	8(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	cmpb	$47, %al
	jle	.L125
	movl	8(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	cmpb	$57, %al
	jg	.L125
	movl	$-1, %eax
	jmp	.L110
.L120:
	decl	8(%ebp)
	jmp	.L116
.L125:
	nop
.L116:
	incl	8(%ebp)
.L114:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$122, %al
	jne	.L123
	movl	$1, -16(%ebp)
	incl	8(%ebp)
.L123:
	movsbl	-17(%ebp), %eax
	subl	$4, %esp
	pushl	-16(%ebp)
	pushl	-12(%ebp)
	pushl	%eax
	call	add_spec
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L111
	movl	$-1, %eax
	jmp	.L110
.L111:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L124
	movl	$0, %eax
.L110:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	parse_types, .-parse_types
	.type	set_line_width, @function
set_line_width:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$16, %esp
	movl	$0, -8(%ebp)
	jmp	.L127
.L129:
	movl	-8(%ebp), %eax
	sall	$4, %eax
	addl	$specs+8, %eax
	movl	(%eax), %eax
	leal	1(%eax), %ecx
	movl	-8(%ebp), %eax
	sall	$4, %eax
	addl	$specs+4, %eax
	movl	(%eax), %ebx
	movl	$16, %eax
	cltd
	idivl	%ebx
	imull	%ecx, %eax
	movl	%eax, -12(%ebp)
	movl	line_width, %eax
	cmpl	%eax, -12(%ebp)
	jle	.L128
	movl	-12(%ebp), %eax
	movl	%eax, line_width
.L128:
	incl	-8(%ebp)
.L127:
	movl	nspecs, %eax
	cmpl	%eax, -8(%ebp)
	jl	.L129
	nop
	nop
	addl	$16, %esp
	popl	%ebx
	popl	%ebp
	ret
	.size	set_line_width, .-set_line_width
	.section	.rodata
.LC42:
	.string	"%07llo"
.LC43:
	.string	"%07llu"
.LC44:
	.string	"%06llx"
	.text
	.type	put_address, @function
put_address:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	movl	8(%ebp), %eax
	movl	%eax, -16(%ebp)
	movl	12(%ebp), %eax
	movl	%eax, -12(%ebp)
	movb	base, %al
	cmpb	$111, %al
	jne	.L131
	subl	$4, %esp
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	pushl	$.LC42
	call	printf
	addl	$16, %esp
	jmp	.L134
.L131:
	movb	base, %al
	cmpb	$100, %al
	jne	.L133
	subl	$4, %esp
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	pushl	$.LC43
	call	printf
	addl	$16, %esp
	jmp	.L134
.L133:
	movb	base, %al
	cmpb	$120, %al
	jne	.L134
	subl	$4, %esp
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	pushl	$.LC44
	call	printf
	addl	$16, %esp
.L134:
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	put_address, .-put_address
	.section	.rodata
.LC45:
	.string	"%0*llo"
.LC46:
	.string	"%0*llx"
.LC47:
	.string	"%llu"
.LC48:
	.string	"%lld"
.LC49:
	.string	"del"
.LC50:
	.string	""
.LC51:
	.string	"%s"
.LC52:
	.string	"%c"
.LC53:
	.string	"\\0"
.LC54:
	.string	"\\%c"
.LC55:
	.string	"%03o"
	.text
	.type	format_value, @function
format_value:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$40, %esp
	movl	$0, -16(%ebp)
	movl	$0, -12(%ebp)
	movl	$0, -20(%ebp)
	jmp	.L136
.L137:
	movl	-20(%ebp), %edx
	movl	12(%ebp), %eax
	addl	%edx, %eax
	movb	(%eax), %cl
	xorl	%eax, %eax
	movb	%cl, %al
	movl	$0, %edx
	movl	-20(%ebp), %ecx
	sall	$3, %ecx
	shldl	%eax, %edx
	sall	%cl, %eax
	testb	$32, %cl
	je	.L159
	movl	%eax, %edx
	xorl	%eax, %eax
.L159:
	orl	%eax, -16(%ebp)
	orl	%edx, -12(%ebp)
	incl	-20(%ebp)
.L136:
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	cmpl	%eax, -20(%ebp)
	jl	.L137
	movl	8(%ebp), %eax
	movb	(%eax), %al
	movsbl	%al, %eax
	subl	$97, %eax
	cmpl	$23, %eax
	ja	.L138
	movl	.L140(,%eax,4), %eax
	jmp	*%eax
	.section	.rodata
	.align 4
	.align 4
.L140:
	.long	.L144
	.long	.L138
	.long	.L138
	.long	.L143
	.long	.L138
	.long	.L138
	.long	.L138
	.long	.L138
	.long	.L138
	.long	.L138
	.long	.L138
	.long	.L138
	.long	.L138
	.long	.L138
	.long	.L142
	.long	.L138
	.long	.L138
	.long	.L138
	.long	.L138
	.long	.L138
	.long	.L141
	.long	.L138
	.long	.L138
	.long	.L139
	.text
.L142:
	movl	8(%ebp), %eax
	movl	8(%eax), %eax
	subl	$8, %esp
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	pushl	%eax
	pushl	$.LC45
	pushl	20(%ebp)
	pushl	16(%ebp)
	call	snprintf
	addl	$32, %esp
	jmp	.L145
.L139:
	movl	8(%ebp), %eax
	movl	8(%eax), %eax
	subl	$8, %esp
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	pushl	%eax
	pushl	$.LC46
	pushl	20(%ebp)
	pushl	16(%ebp)
	call	snprintf
	addl	$32, %esp
	jmp	.L145
.L141:
	subl	$12, %esp
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	pushl	$.LC47
	pushl	20(%ebp)
	pushl	16(%ebp)
	call	snprintf
	addl	$32, %esp
	jmp	.L145
.L143:
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	cmpl	$7, %eax
	jg	.L146
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	sall	$3, %eax
	leal	-1(%eax), %ecx
	movl	-16(%ebp), %eax
	movl	-12(%ebp), %edx
	shrdl	%edx, %eax
	shrl	%cl, %edx
	testb	$32, %cl
	je	.L158
	movl	%edx, %eax
	xorl	%edx, %edx
.L158:
	orl	%edx, %eax
	testl	%eax, %eax
	je	.L146
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	leal	0(,%eax,8), %ecx
	movl	$-1, %eax
	movl	$-1, %edx
	shldl	%eax, %edx
	sall	%cl, %eax
	testb	$32, %cl
	je	.L157
	movl	%eax, %edx
	xorl	%eax, %eax
.L157:
	orl	%eax, -16(%ebp)
	orl	%edx, -12(%ebp)
.L146:
	movl	-16(%ebp), %eax
	movl	-12(%ebp), %edx
	subl	$12, %esp
	pushl	%edx
	pushl	%eax
	pushl	$.LC48
	pushl	20(%ebp)
	pushl	16(%ebp)
	call	snprintf
	addl	$32, %esp
	jmp	.L145
.L144:
	movl	-16(%ebp), %eax
	andl	$127, %eax
	movl	%eax, -24(%ebp)
	cmpl	$32, -24(%ebp)
	ja	.L147
	movl	-24(%ebp), %eax
	movl	ascii_names(,%eax,4), %eax
	jmp	.L148
.L147:
	cmpl	$127, -24(%ebp)
	jne	.L149
	movl	$.LC49, %eax
	jmp	.L148
.L149:
	movl	$.LC50, %eax
.L148:
	pushl	%eax
	pushl	$.LC51
	pushl	20(%ebp)
	pushl	16(%ebp)
	call	snprintf
	addl	$16, %esp
	cmpl	$32, -24(%ebp)
	jbe	.L155
	cmpl	$126, -24(%ebp)
	ja	.L155
	pushl	-24(%ebp)
	pushl	$.LC52
	pushl	20(%ebp)
	pushl	16(%ebp)
	call	snprintf
	addl	$16, %esp
	jmp	.L155
.L138:
	movl	-16(%ebp), %eax
	movl	%eax, -28(%ebp)
	cmpl	$0, -28(%ebp)
	jne	.L152
	subl	$4, %esp
	pushl	$.LC53
	pushl	20(%ebp)
	pushl	16(%ebp)
	call	snprintf
	addl	$16, %esp
	jmp	.L156
.L152:
	cmpl	$13, -28(%ebp)
	ja	.L153
	movl	-28(%ebp), %eax
	addl	$escapes.5, %eax
	movb	(%eax), %al
	testb	%al, %al
	je	.L153
	movl	-28(%ebp), %eax
	addl	$escapes.5, %eax
	movb	(%eax), %al
	movsbl	%al, %eax
	pushl	%eax
	pushl	$.LC54
	pushl	20(%ebp)
	pushl	16(%ebp)
	call	snprintf
	addl	$16, %esp
	jmp	.L145
.L153:
	cmpl	$31, -28(%ebp)
	jbe	.L154
	cmpl	$126, -28(%ebp)
	ja	.L154
	pushl	-28(%ebp)
	pushl	$.LC52
	pushl	20(%ebp)
	pushl	16(%ebp)
	call	snprintf
	addl	$16, %esp
	jmp	.L145
.L154:
	pushl	-28(%ebp)
	pushl	$.LC55
	pushl	20(%ebp)
	pushl	16(%ebp)
	call	snprintf
	addl	$16, %esp
	jmp	.L156
.L155:
	nop
.L145:
.L156:
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	format_value, .-format_value
	.section	.rodata
.LC56:
	.string	"%*s"
.LC57:
	.string	"%*s  >"
	.text
	.type	put_row, @function
put_row:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$68, %esp
	movl	8(%ebp), %eax
	movl	4(%eax), %ecx
	movl	$16, %eax
	cltd
	idivl	%ecx
	movl	%eax, -24(%ebp)
	movl	8(%ebp), %eax
	movl	4(%eax), %edx
	movl	16(%ebp), %eax
	addl	%edx, %eax
	leal	-1(%eax), %ecx
	movl	8(%ebp), %eax
	movl	4(%eax), %ebx
	movl	%ecx, %eax
	cltd
	idivl	%ebx
	movl	%eax, -28(%ebp)
	movl	$0, -12(%ebp)
	movl	$1, -16(%ebp)
	jmp	.L161
.L162:
	movl	line_width, %eax
	imull	-16(%ebp), %eax
	movl	%eax, %edx
	movl	-24(%ebp), %eax
	addl	%edx, %eax
	decl	%eax
	cltd
	idivl	-24(%ebp)
	movl	%eax, -32(%ebp)
	movl	-16(%ebp), %eax
	leal	-1(%eax), %edx
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	imull	%edx, %eax
	movl	%eax, %edx
	movl	12(%ebp), %eax
	addl	%eax, %edx
	pushl	$32
	leal	-64(%ebp), %eax
	pushl	%eax
	pushl	%edx
	pushl	8(%ebp)
	call	format_value
	addl	$16, %esp
	movl	-32(%ebp), %eax
	subl	-12(%ebp), %eax
	subl	$4, %esp
	leal	-64(%ebp), %edx
	pushl	%edx
	pushl	%eax
	pushl	$.LC56
	call	printf
	addl	$16, %esp
	movl	-32(%ebp), %eax
	movl	%eax, -12(%ebp)
	incl	-16(%ebp)
.L161:
	movl	-16(%ebp), %eax
	cmpl	-28(%ebp), %eax
	jle	.L162
	movl	8(%ebp), %eax
	movl	12(%eax), %eax
	testl	%eax, %eax
	je	.L163
	movl	line_width, %eax
	subl	-12(%ebp), %eax
	subl	$4, %esp
	pushl	$.LC50
	pushl	%eax
	pushl	$.LC57
	call	printf
	addl	$16, %esp
	movl	$0, -20(%ebp)
	jmp	.L164
.L167:
	movl	-20(%ebp), %edx
	movl	12(%ebp), %eax
	addl	%edx, %eax
	movb	(%eax), %al
	cmpb	$31, %al
	jbe	.L165
	movl	-20(%ebp), %edx
	movl	12(%ebp), %eax
	addl	%edx, %eax
	movb	(%eax), %al
	cmpb	$126, %al
	ja	.L165
	movl	-20(%ebp), %edx
	movl	12(%ebp), %eax
	addl	%edx, %eax
	movb	(%eax), %al
	andl	$255, %eax
	jmp	.L166
.L165:
	movl	$46, %eax
.L166:
	subl	$12, %esp
	pushl	%eax
	call	putchar
	addl	$16, %esp
	incl	-20(%ebp)
.L164:
	movl	-20(%ebp), %eax
	cmpl	16(%ebp), %eax
	jl	.L167
	subl	$12, %esp
	pushl	$60
	call	putchar
	addl	$16, %esp
.L163:
	subl	$12, %esp
	pushl	$10
	call	putchar
	addl	$16, %esp
	nop
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	put_row, .-put_row
	.type	put_line, @function
put_line:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$40, %esp
	movl	8(%ebp), %eax
	movl	%eax, -32(%ebp)
	movl	12(%ebp), %eax
	movl	%eax, -28(%ebp)
	subl	$8, %esp
	pushl	-28(%ebp)
	pushl	-32(%ebp)
	call	put_address
	addl	$16, %esp
	movl	$0, -12(%ebp)
	jmp	.L169
.L173:
	cmpl	$0, -12(%ebp)
	je	.L170
	movb	base, %al
	cmpb	$110, %al
	je	.L170
	movb	base, %al
	cmpb	$120, %al
	jne	.L171
	movl	$6, %eax
	jmp	.L172
.L171:
	movl	$7, %eax
.L172:
	subl	$4, %esp
	pushl	$.LC50
	pushl	%eax
	pushl	$.LC56
	call	printf
	addl	$16, %esp
.L170:
	movl	-12(%ebp), %eax
	sall	$4, %eax
	addl	$specs, %eax
	subl	$4, %esp
	pushl	20(%ebp)
	pushl	16(%ebp)
	pushl	%eax
	call	put_row
	addl	$16, %esp
	incl	-12(%ebp)
.L169:
	movl	nspecs, %eax
	cmpl	%eax, -12(%ebp)
	jl	.L173
	nop
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	put_line, .-put_line
	.local	names
	.comm	names,4,4
	.local	nnames
	.comm	nnames,4,4
	.local	stream_rc
	.comm	stream_rc,4,4
	.local	cur
	.comm	cur,4,4
	.local	cur_name
	.comm	cur_name,4,4
	.section	.rodata
.LC58:
	.string	"od: %s: %s\n"
	.text
	.type	stream_read, @function
stream_read:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$20, %esp
	movl	$0, -12(%ebp)
	jmp	.L175
.L180:
	movl	cur, %eax
	testl	%eax, %eax
	jne	.L176
	movl	nnames, %eax
	testl	%eax, %eax
	je	.L182
	movl	names, %eax
	leal	4(%eax), %edx
	movl	%edx, names
	movl	(%eax), %eax
	movl	%eax, cur_name
	movl	nnames, %eax
	decl	%eax
	movl	%eax, nnames
	movl	cur_name, %eax
	subl	$12, %esp
	pushl	%eax
	call	lu_open
	addl	$16, %esp
	movl	%eax, cur
	movl	cur, %eax
	testl	%eax, %eax
	jne	.L176
	movl	$2, stream_rc
	jmp	.L175
.L176:
	movl	cur, %edx
	movl	12(%ebp), %eax
	subl	-12(%ebp), %eax
	movl	8(%ebp), %ebx
	movl	-12(%ebp), %ecx
	addl	%ebx, %ecx
	pushl	%edx
	pushl	%eax
	pushl	$1
	pushl	%ecx
	call	fread
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	-16(%ebp), %eax
	addl	%eax, -12(%ebp)
	movl	-12(%ebp), %eax
	cmpl	12(%ebp), %eax
	jnb	.L175
	movl	cur, %eax
	subl	$12, %esp
	pushl	%eax
	call	ferror
	addl	$16, %esp
	testl	%eax, %eax
	je	.L179
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	cur_name, %ecx
	movl	stderr, %edx
	pushl	%eax
	pushl	%ecx
	pushl	$.LC58
	pushl	%edx
	call	fprintf
	addl	$16, %esp
	movl	$2, stream_rc
.L179:
	movl	cur, %eax
	subl	$12, %esp
	pushl	%eax
	call	lu_close
	addl	$16, %esp
	movl	$0, cur
.L175:
	movl	-12(%ebp), %eax
	cmpl	12(%ebp), %eax
	jb	.L180
	jmp	.L178
.L182:
	nop
.L178:
	movl	-12(%ebp), %eax
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	stream_read, .-stream_read
	.type	parse_bytes, @function
parse_bytes:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$36, %esp
	movl	$0, -16(%ebp)
	movl	$0, -12(%ebp)
	movl	$10, -20(%ebp)
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$48, %al
	jne	.L184
	movl	8(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	cmpb	$120, %al
	je	.L185
	movl	8(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	cmpb	$88, %al
	jne	.L184
.L185:
	movl	$16, -20(%ebp)
	addl	$2, 8(%ebp)
	jmp	.L186
.L184:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$48, %al
	jne	.L186
	movl	8(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	testb	%al, %al
	je	.L186
	movl	$8, -20(%ebp)
.L186:
	movl	8(%ebp), %eax
	movl	%eax, -28(%ebp)
.L194:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$47, %al
	jle	.L187
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$57, %al
	jg	.L187
	movl	8(%ebp), %eax
	movb	(%eax), %al
	movsbl	%al, %eax
	subl	$48, %eax
	movl	%eax, -24(%ebp)
	jmp	.L188
.L187:
	cmpl	$16, -20(%ebp)
	jne	.L189
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$96, %al
	jle	.L189
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$102, %al
	jg	.L189
	movl	8(%ebp), %eax
	movb	(%eax), %al
	movsbl	%al, %eax
	subl	$87, %eax
	movl	%eax, -24(%ebp)
	jmp	.L188
.L189:
	cmpl	$16, -20(%ebp)
	jne	.L190
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$64, %al
	jle	.L190
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$70, %al
	jg	.L190
	movl	8(%ebp), %eax
	movb	(%eax), %al
	movsbl	%al, %eax
	subl	$55, %eax
	movl	%eax, -24(%ebp)
.L188:
	movl	-24(%ebp), %eax
	cmpl	-20(%ebp), %eax
	jnb	.L191
	movl	$-16, %edx
	movl	$268435455, %eax
	cmpl	-16(%ebp), %edx
	sbbl	-12(%ebp), %eax
	jnc	.L192
.L191:
	movl	$-1, %eax
	jmp	.L193
.L192:
	movl	-20(%ebp), %eax
	movl	$0, %edx
	movl	-16(%ebp), %ecx
	movl	%ecx, %ebx
	imull	%edx, %ebx
	movl	-12(%ebp), %ecx
	imull	%eax, %ecx
	addl	%ebx, %ecx
	mull	-16(%ebp)
	addl	%edx, %ecx
	movl	%ecx, %edx
	movl	-24(%ebp), %ecx
	movl	$0, %ebx
	addl	%ecx, %eax
	adcl	%ebx, %edx
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	incl	8(%ebp)
	jmp	.L194
.L190:
	movl	8(%ebp), %eax
	cmpl	-28(%ebp), %eax
	jne	.L195
	movl	$-1, %eax
	jmp	.L193
.L195:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	je	.L196
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$98, %al
	je	.L197
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$107, %al
	je	.L198
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$109, %al
	jne	.L199
	movl	$20, %eax
	jmp	.L202
.L199:
	movl	$0, %eax
	jmp	.L202
.L198:
	movl	$10, %eax
	jmp	.L202
.L197:
	movl	$9, %eax
.L202:
	movl	%eax, -32(%ebp)
	cmpl	$0, -32(%ebp)
	je	.L203
	movl	8(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L203
	movl	-32(%ebp), %ecx
	movl	$-1, %eax
	movl	$-1, %edx
	shrdl	%edx, %eax
	shrl	%cl, %edx
	testb	$32, %cl
	je	.L206
	movl	%edx, %eax
	xorl	%edx, %edx
.L206:
	cmpl	-16(%ebp), %eax
	movl	%edx, %eax
	sbbl	-12(%ebp), %eax
	jnc	.L204
.L203:
	movl	$-1, %eax
	jmp	.L193
.L204:
	movl	-32(%ebp), %ecx
	movl	-16(%ebp), %eax
	movl	-12(%ebp), %edx
	shldl	%eax, %edx
	sall	%cl, %eax
	testb	$32, %cl
	je	.L205
	movl	%eax, %edx
	xorl	%eax, %eax
.L205:
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
.L196:
	movl	12(%ebp), %ecx
	movl	-16(%ebp), %eax
	movl	-12(%ebp), %edx
	movl	%eax, (%ecx)
	movl	%edx, 4(%ecx)
	movl	$0, %eax
.L193:
	addl	$36, %esp
	popl	%ebx
	popl	%ebp
	ret
	.size	parse_bytes, .-parse_bytes
	.section	.rodata
	.align 4
.LC59:
	.string	"usage: od [-A base] [-t type]... [-c] [-x] [-b] [-N bytes] [-j bytes] [-v] [file...]\n"
	.text
	.type	usage, @function
usage:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC59
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	usage, .-usage
	.section	.rodata
.LC60:
	.string	"od"
.LC61:
	.string	"--"
.LC62:
	.string	"AtNj"
.LC63:
	.string	"odxn"
.LC64:
	.string	"od: %s: not a type\n"
.LC65:
	.string	"od: %s: not a count of bytes\n"
	.align 4
.LC66:
	.string	"od: cannot skip past the end of the input\n"
.LC67:
	.string	"*"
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
	subl	$80, %esp
	movl	%ecx, %ebx
	movl	$0, -72(%ebp)
	movl	$0, -68(%ebp)
	movl	$0, -80(%ebp)
	movl	$0, -76(%ebp)
	movl	$0, -20(%ebp)
	movl	$0, -24(%ebp)
	movl	$0, -28(%ebp)
	movl	$0, -32(%ebp)
	movl	$1, -36(%ebp)
	movl	$.LC60, lu_prog
	jmp	.L210
.L239:
	movl	-36(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	$.LC61
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L211
	incl	-36(%ebp)
	jmp	.L212
.L211:
	movl	-36(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	incl	%eax
	movl	%eax, -40(%ebp)
	jmp	.L213
.L238:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	cmpb	$99, %al
	jne	.L214
	subl	$4, %esp
	pushl	$0
	pushl	$1
	pushl	$99
	call	add_spec
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L265
	movl	$2, %eax
	jmp	.L264
.L214:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	cmpb	$120, %al
	jne	.L218
	subl	$4, %esp
	pushl	$0
	pushl	$2
	pushl	$120
	call	add_spec
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L266
	movl	$2, %eax
	jmp	.L264
.L218:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	cmpb	$98, %al
	jne	.L220
	subl	$4, %esp
	pushl	$0
	pushl	$1
	pushl	$111
	call	add_spec
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L267
	movl	$2, %eax
	jmp	.L264
.L220:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	cmpb	$118, %al
	jne	.L222
	movl	$1, -24(%ebp)
	jmp	.L217
.L222:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	movsbl	%al, %eax
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC62
	call	strchr
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L223
	call	usage
	jmp	.L264
.L223:
	movl	-40(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	testb	%al, %al
	je	.L224
	movl	-40(%ebp), %eax
	incl	%eax
	jmp	.L225
.L224:
	incl	-36(%ebp)
	movl	-36(%ebp), %eax
	cmpl	(%ebx), %eax
	jge	.L226
	movl	-36(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	jmp	.L225
.L226:
	movl	$0, %eax
.L225:
	movl	%eax, -44(%ebp)
	cmpl	$0, -44(%ebp)
	jne	.L228
	call	usage
	jmp	.L264
.L228:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	cmpb	$65, %al
	jne	.L229
	movl	-44(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	je	.L230
	movl	-44(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L230
	movl	-44(%ebp), %eax
	movb	(%eax), %al
	movsbl	%al, %eax
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC63
	call	strchr
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L231
.L230:
	call	usage
	jmp	.L264
.L231:
	movl	-44(%ebp), %eax
	movb	(%eax), %al
	movb	%al, base
	jmp	.L268
.L229:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	cmpb	$116, %al
	jne	.L233
	subl	$12, %esp
	pushl	-44(%ebp)
	call	parse_types
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L268
	movl	stderr, %eax
	subl	$4, %esp
	pushl	-44(%ebp)
	pushl	$.LC64
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	jmp	.L264
.L233:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	cmpb	$78, %al
	jne	.L234
	leal	-80(%ebp), %eax
	jmp	.L235
.L234:
	leal	-72(%ebp), %eax
.L235:
	subl	$8, %esp
	pushl	%eax
	pushl	-44(%ebp)
	call	parse_bytes
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L236
	movl	stderr, %eax
	subl	$4, %esp
	pushl	-44(%ebp)
	pushl	$.LC65
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	jmp	.L264
.L236:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	cmpb	$78, %al
	jne	.L268
	movl	$1, -20(%ebp)
	jmp	.L268
.L265:
	nop
	jmp	.L217
.L266:
	nop
	jmp	.L217
.L267:
	nop
.L217:
	incl	-40(%ebp)
.L213:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L238
	jmp	.L237
.L268:
	nop
.L237:
	incl	-36(%ebp)
.L210:
	movl	-36(%ebp), %eax
	cmpl	(%ebx), %eax
	jge	.L212
	movl	-36(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	movb	(%eax), %al
	cmpb	$45, %al
	jne	.L212
	movl	-36(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	incl	%eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L239
.L212:
	movl	nspecs, %eax
	testl	%eax, %eax
	jne	.L240
	subl	$4, %esp
	pushl	$0
	pushl	$2
	pushl	$111
	call	add_spec
	addl	$16, %esp
.L240:
	call	set_line_width
	movl	-36(%ebp), %eax
	cmpl	(%ebx), %eax
	jge	.L241
	movl	-36(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	%eax, names
	movl	(%ebx), %eax
	subl	-36(%ebp), %eax
	movl	%eax, nnames
	jmp	.L242
.L241:
	movl	$only_stdin.4, names
	movl	$1, nnames
.L242:
	movl	-72(%ebp), %eax
	movl	-68(%ebp), %edx
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	jmp	.L243
.L247:
	movl	-72(%ebp), %eax
	movl	-68(%ebp), %edx
	movl	$4096, %ebx
	movl	$0, %ecx
	cmpl	%eax, %ebx
	sbbl	%edx, %ecx
	jc	.L244
	movl	-72(%ebp), %eax
	movl	-68(%ebp), %edx
	jmp	.L245
.L244:
	movl	$4096, %eax
.L245:
	movl	%eax, -56(%ebp)
	subl	$8, %esp
	pushl	-56(%ebp)
	pushl	$skip_buf.3
	call	stream_read
	addl	$16, %esp
	movl	%eax, -60(%ebp)
	cmpl	$0, -60(%ebp)
	jne	.L246
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC66
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	jmp	.L264
.L246:
	movl	-72(%ebp), %eax
	movl	-68(%ebp), %edx
	movl	-60(%ebp), %ecx
	movl	$0, %ebx
	subl	%ecx, %eax
	sbbl	%ebx, %edx
	movl	%eax, -72(%ebp)
	movl	%edx, -68(%ebp)
.L243:
	movl	-72(%ebp), %eax
	movl	-68(%ebp), %edx
	orl	%edx, %eax
	testl	%eax, %eax
	jne	.L247
.L259:
	cmpl	$0, -20(%ebp)
	je	.L248
	movl	-80(%ebp), %eax
	movl	-76(%ebp), %edx
	movl	$15, %ebx
	movl	$0, %ecx
	cmpl	%eax, %ebx
	sbbl	%edx, %ecx
	jc	.L248
	movl	-80(%ebp), %eax
	movl	-76(%ebp), %edx
	jmp	.L249
.L248:
	movl	$16, %eax
.L249:
	movl	%eax, -48(%ebp)
	cmpl	$0, -48(%ebp)
	je	.L269
	subl	$8, %esp
	pushl	-48(%ebp)
	pushl	$block.2
	call	stream_read
	addl	$16, %esp
	movl	%eax, -52(%ebp)
	cmpl	$0, -52(%ebp)
	je	.L270
	cmpl	$15, -52(%ebp)
	ja	.L253
	movl	$16, %eax
	subl	-52(%ebp), %eax
	movl	-52(%ebp), %edx
	addl	$block.2, %edx
	subl	$4, %esp
	pushl	%eax
	pushl	$0
	pushl	%edx
	call	memset
	addl	$16, %esp
.L253:
	cmpl	$0, -24(%ebp)
	jne	.L254
	cmpl	$16, -52(%ebp)
	jne	.L254
	cmpl	$0, -28(%ebp)
	je	.L254
	subl	$4, %esp
	pushl	$16
	pushl	$prev.1
	pushl	$block.2
	call	memcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L254
	cmpl	$0, -32(%ebp)
	jne	.L255
	subl	$12, %esp
	pushl	$.LC67
	call	puts
	addl	$16, %esp
.L255:
	movl	$1, -32(%ebp)
	jmp	.L256
.L254:
	movl	-52(%ebp), %eax
	pushl	%eax
	pushl	$block.2
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	put_line
	addl	$16, %esp
	movl	$0, -32(%ebp)
.L256:
	subl	$4, %esp
	pushl	$16
	pushl	$block.2
	pushl	$prev.1
	call	memcpy
	addl	$16, %esp
	movl	$1, -28(%ebp)
	movl	-52(%ebp), %eax
	movl	$0, %edx
	addl	%eax, -16(%ebp)
	adcl	%edx, -12(%ebp)
	cmpl	$0, -20(%ebp)
	je	.L257
	movl	-80(%ebp), %eax
	movl	-76(%ebp), %edx
	movl	-52(%ebp), %ecx
	movl	$0, %ebx
	subl	%ecx, %eax
	sbbl	%ebx, %edx
	movl	%eax, -80(%ebp)
	movl	%edx, -76(%ebp)
.L257:
	movl	-52(%ebp), %eax
	cmpl	-48(%ebp), %eax
	jb	.L271
	jmp	.L259
.L269:
	nop
	jmp	.L251
.L270:
	nop
	jmp	.L251
.L271:
	nop
.L251:
	movb	base, %al
	cmpb	$110, %al
	je	.L260
	subl	$8, %esp
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	put_address
	addl	$16, %esp
	subl	$12, %esp
	pushl	$10
	call	putchar
	addl	$16, %esp
.L260:
	movl	cur, %eax
	testl	%eax, %eax
	je	.L261
	movl	cur, %eax
	subl	$12, %esp
	pushl	%eax
	call	lu_close
	addl	$16, %esp
.L261:
	subl	$12, %esp
	pushl	$.LC60
	call	cli_flush
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L262
	movl	stream_rc, %eax
	jmp	.L264
.L262:
	movl	$2, %eax
.L264:
	leal	-8(%ebp), %esp
	popl	%ecx
	popl	%ebx
	popl	%ebp
	leal	-4(%ecx), %esp
	ret
	.size	main, .-main
	.section	.rodata
	.align 4
	.type	o.9, @object
	.size	o.9, 4
o.9:
	.ascii	"\003\006\013\026"
	.align 4
	.type	d.8, @object
	.size	d.8, 4
d.8:
	.ascii	"\004\006\013\024"
	.align 4
	.type	u.7, @object
	.size	u.7, 4
u.7:
	.ascii	"\003\005\n\024"
	.align 4
	.type	x.6, @object
	.size	x.6, 4
x.6:
	.ascii	"\002\004\b\020"
	.align 4
	.type	escapes.5, @object
	.size	escapes.5, 15
escapes.5:
	.string	""
	.string	""
	.string	""
	.string	""
	.string	""
	.string	""
	.string	""
	.string	"abtnvfr"
	.data
	.align 4
	.type	only_stdin.4, @object
	.size	only_stdin.4, 4
only_stdin.4:
	.long	stdin_name.0
	.local	skip_buf.3
	.comm	skip_buf.3,4096,32
	.local	block.2
	.comm	block.2,16,4
	.local	prev.1
	.comm	prev.1,16,4
	.type	stdin_name.0, @object
	.size	stdin_name.0, 2
stdin_name.0:
	.string	"-"
	.ident	"GCC: (Debian 12.2.0-14+deb12u1) 12.2.0"
	.section	.note.GNU-stack,"",@progbits
