	.file	"paste.c"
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
	.local	seps
	.comm	seps,4,4
	.local	nseps
	.comm	nseps,4,4
	.section	.rodata
	.align 4
.LC6:
	.string	"paste: the list ends in a backslash\n"
	.text
	.type	parse_list, @function
parse_list:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	subl	$12, %esp
	pushl	8(%ebp)
	call	strlen
	addl	$16, %esp
	movl	%eax, -12(%ebp)
	cmpl	$0, -12(%ebp)
	je	.L90
	movl	-12(%ebp), %eax
	sall	$3, %eax
	jmp	.L91
.L90:
	movl	$8, %eax
.L91:
	subl	$8, %esp
	pushl	%eax
	pushl	$0
	call	lu_alloc
	addl	$16, %esp
	movl	%eax, seps
	cmpl	$0, -12(%ebp)
	jne	.L94
	movl	seps, %eax
	movl	$0, 4(%eax)
	movl	$1, nseps
	movl	$0, %eax
	jmp	.L93
.L101:
	movl	seps, %ecx
	movl	nseps, %eax
	leal	1(%eax), %edx
	movl	%edx, nseps
	sall	$3, %eax
	addl	%ecx, %eax
	movl	%eax, -16(%ebp)
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$92, %al
	jne	.L95
	movl	8(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	movb	%al, -17(%ebp)
	cmpb	$0, -17(%ebp)
	jne	.L96
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC6
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$-1, %eax
	jmp	.L93
.L96:
	cmpb	$48, -17(%ebp)
	setne	%al
	xorl	%edx, %edx
	movb	%al, %dl
	movl	-16(%ebp), %eax
	movl	%edx, 4(%eax)
	cmpb	$110, -17(%ebp)
	je	.L97
	cmpb	$116, -17(%ebp)
	je	.L98
	movb	-17(%ebp), %al
	jmp	.L100
.L98:
	movb	$9, %al
	jmp	.L100
.L97:
	movb	$10, %al
.L100:
	movl	-16(%ebp), %edx
	movb	%al, (%edx)
	addl	$2, 8(%ebp)
	jmp	.L94
.L95:
	subl	$12, %esp
	pushl	8(%ebp)
	call	strlen
	addl	$16, %esp
	subl	$8, %esp
	pushl	%eax
	pushl	8(%ebp)
	call	cli_seq
	addl	$16, %esp
	movl	-16(%ebp), %edx
	movl	%eax, 4(%edx)
	movl	-16(%ebp), %eax
	movl	4(%eax), %eax
	movl	%eax, %edx
	movl	-16(%ebp), %eax
	subl	$4, %esp
	pushl	%edx
	pushl	8(%ebp)
	pushl	%eax
	call	memcpy
	addl	$16, %esp
	movl	-16(%ebp), %eax
	movl	4(%eax), %eax
	addl	%eax, 8(%ebp)
.L94:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L101
	movl	$0, %eax
.L93:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	parse_list, .-parse_list
	.type	put_sep, @function
put_sep:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$20, %esp
	movl	seps, %ecx
	movl	nseps, %ebx
	movl	8(%ebp), %eax
	cltd
	idivl	%ebx
	movl	%edx, %eax
	sall	$3, %eax
	addl	%ecx, %eax
	movl	%eax, -12(%ebp)
	movl	stdout, %edx
	movl	-12(%ebp), %eax
	movl	4(%eax), %eax
	movl	%eax, %ecx
	movl	-12(%ebp), %eax
	pushl	%edx
	pushl	%ecx
	pushl	$1
	pushl	%eax
	call	fwrite
	addl	$16, %esp
	nop
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	put_sep, .-put_sep
	.section	.rodata
.LC7:
	.string	"paste: %s: %s\n"
	.text
	.type	serial, @function
serial:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	subl	$12, %esp
	pushl	8(%ebp)
	call	lu_open
	addl	$16, %esp
	movl	%eax, -20(%ebp)
	movl	$0, -12(%ebp)
	movl	$0, -16(%ebp)
	cmpl	$0, -20(%ebp)
	jne	.L106
	movl	$2, %eax
	jmp	.L105
.L110:
	cmpl	$10, -24(%ebp)
	je	.L107
	subl	$12, %esp
	pushl	-24(%ebp)
	call	putchar
	addl	$16, %esp
	jmp	.L106
.L107:
	subl	$12, %esp
	pushl	-20(%ebp)
	call	getc
	addl	$16, %esp
	movl	%eax, -24(%ebp)
	cmpl	$-1, -24(%ebp)
	je	.L112
	subl	$12, %esp
	pushl	-12(%ebp)
	call	put_sep
	addl	$16, %esp
	movl	-12(%ebp), %eax
	incl	%eax
	movl	nseps, %ecx
	cltd
	idivl	%ecx
	movl	%edx, -12(%ebp)
	subl	$8, %esp
	pushl	-20(%ebp)
	pushl	-24(%ebp)
	call	ungetc
	addl	$16, %esp
.L106:
	subl	$12, %esp
	pushl	-20(%ebp)
	call	getc
	addl	$16, %esp
	movl	%eax, -24(%ebp)
	cmpl	$-1, -24(%ebp)
	jne	.L110
	jmp	.L109
.L112:
	nop
.L109:
	subl	$12, %esp
	pushl	$10
	call	putchar
	addl	$16, %esp
	subl	$12, %esp
	pushl	-20(%ebp)
	call	ferror
	addl	$16, %esp
	testl	%eax, %eax
	je	.L111
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	stderr, %edx
	pushl	%eax
	pushl	8(%ebp)
	pushl	$.LC7
	pushl	%edx
	call	fprintf
	addl	$16, %esp
	movl	$2, -16(%ebp)
.L111:
	subl	$12, %esp
	pushl	-20(%ebp)
	call	lu_close
	addl	$16, %esp
	movl	-16(%ebp), %eax
.L105:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	serial, .-serial
	.type	parallel, @function
parallel:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$52, %esp
	movl	$0, -16(%ebp)
	movl	$0, -20(%ebp)
	movl	8(%ebp), %eax
	sall	$2, %eax
	subl	$8, %esp
	pushl	%eax
	pushl	$0
	call	lu_alloc
	addl	$16, %esp
	movl	%eax, -44(%ebp)
	movl	$0, -12(%ebp)
	jmp	.L114
.L117:
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	12(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	movl	-12(%ebp), %edx
	leal	0(,%edx,4), %ecx
	movl	-44(%ebp), %edx
	leal	(%ecx,%edx), %ebx
	subl	$12, %esp
	pushl	%eax
	call	lu_open
	addl	$16, %esp
	movl	%eax, (%ebx)
	movl	(%ebx), %eax
	testl	%eax, %eax
	jne	.L115
	movl	$2, %eax
	jmp	.L116
.L115:
	incl	-20(%ebp)
	incl	-12(%ebp)
.L114:
	movl	-12(%ebp), %eax
	cmpl	8(%ebp), %eax
	jl	.L117
	jmp	.L118
.L135:
	movl	$0, -24(%ebp)
	movl	$0, -28(%ebp)
	movl	$0, -12(%ebp)
	jmp	.L119
.L134:
	movl	$-1, -32(%ebp)
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	-44(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	testl	%eax, %eax
	je	.L120
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	-44(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$12, %esp
	pushl	%eax
	call	getc
	addl	$16, %esp
	movl	%eax, -32(%ebp)
	cmpl	$-1, -32(%ebp)
	jne	.L120
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	-44(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$12, %esp
	pushl	%eax
	call	ferror
	addl	$16, %esp
	testl	%eax, %eax
	je	.L121
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	-12(%ebp), %edx
	leal	0(,%edx,4), %ecx
	movl	12(%ebp), %edx
	addl	%ecx, %edx
	movl	(%edx), %ecx
	movl	stderr, %edx
	pushl	%eax
	pushl	%ecx
	pushl	$.LC7
	pushl	%edx
	call	fprintf
	addl	$16, %esp
	movl	$2, -16(%ebp)
.L121:
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	-44(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$12, %esp
	pushl	%eax
	call	lu_close
	addl	$16, %esp
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	-44(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %edx
	movl	stdin, %eax
	cmpl	%eax, %edx
	jne	.L122
	movl	-12(%ebp), %eax
	incl	%eax
	movl	%eax, -36(%ebp)
	jmp	.L123
.L125:
	movl	-36(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	-44(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %edx
	movl	stdin, %eax
	cmpl	%eax, %edx
	jne	.L124
	movl	-36(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	-44(%ebp), %eax
	addl	%edx, %eax
	movl	$0, (%eax)
	decl	-20(%ebp)
.L124:
	incl	-36(%ebp)
.L123:
	movl	-36(%ebp), %eax
	cmpl	8(%ebp), %eax
	jl	.L125
.L122:
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	-44(%ebp), %eax
	addl	%edx, %eax
	movl	$0, (%eax)
	decl	-20(%ebp)
.L120:
	cmpl	$-1, -32(%ebp)
	je	.L126
	cmpl	$0, -24(%ebp)
	jne	.L130
	movl	$0, -40(%ebp)
	jmp	.L128
.L129:
	subl	$12, %esp
	pushl	-40(%ebp)
	call	put_sep
	addl	$16, %esp
	incl	-40(%ebp)
.L128:
	movl	-40(%ebp), %eax
	cmpl	-28(%ebp), %eax
	jl	.L129
	movl	$1, -24(%ebp)
	jmp	.L130
.L131:
	subl	$12, %esp
	pushl	-32(%ebp)
	call	putchar
	addl	$16, %esp
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	-44(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$12, %esp
	pushl	%eax
	call	getc
	addl	$16, %esp
	movl	%eax, -32(%ebp)
.L130:
	cmpl	$-1, -32(%ebp)
	je	.L126
	cmpl	$10, -32(%ebp)
	jne	.L131
.L126:
	movl	8(%ebp), %eax
	decl	%eax
	cmpl	%eax, -12(%ebp)
	jge	.L132
	cmpl	$0, -24(%ebp)
	je	.L133
	subl	$12, %esp
	pushl	-12(%ebp)
	call	put_sep
	addl	$16, %esp
	jmp	.L132
.L133:
	incl	-28(%ebp)
.L132:
	incl	-12(%ebp)
.L119:
	movl	-12(%ebp), %eax
	cmpl	8(%ebp), %eax
	jl	.L134
	cmpl	$0, -24(%ebp)
	je	.L118
	subl	$12, %esp
	pushl	$10
	call	putchar
	addl	$16, %esp
.L118:
	cmpl	$0, -20(%ebp)
	jne	.L135
	subl	$12, %esp
	pushl	-44(%ebp)
	call	free
	addl	$16, %esp
	movl	-16(%ebp), %eax
.L116:
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	parallel, .-parallel
	.section	.rodata
.LC8:
	.string	"\\t"
.LC9:
	.string	"paste"
.LC10:
	.string	"--"
	.align 4
.LC11:
	.string	"usage: paste [-d list] [-s] [file...]\n"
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
	subl	$32, %esp
	movl	%ecx, %ebx
	movl	$.LC8, -12(%ebp)
	movl	$1, -16(%ebp)
	movl	$0, -20(%ebp)
	movl	$0, -24(%ebp)
	movl	$.LC9, lu_prog
	jmp	.L137
.L150:
	movl	-16(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	$.LC10
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L138
	incl	-16(%ebp)
	jmp	.L139
.L138:
	movl	-16(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	incl	%eax
	movl	%eax, -28(%ebp)
	jmp	.L140
.L149:
	movl	-28(%ebp), %eax
	movb	(%eax), %al
	cmpb	$115, %al
	jne	.L141
	movl	$1, -20(%ebp)
	jmp	.L163
.L141:
	movl	-28(%ebp), %eax
	movb	(%eax), %al
	cmpb	$100, %al
	jne	.L143
	movl	-28(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L144
	movl	-16(%ebp), %eax
	incl	%eax
	cmpl	%eax, (%ebx)
	jle	.L143
.L144:
	movl	-28(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	testb	%al, %al
	je	.L145
	movl	-28(%ebp), %eax
	incl	%eax
	jmp	.L146
.L145:
	incl	-16(%ebp)
	movl	-16(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
.L146:
	movl	%eax, -12(%ebp)
	jmp	.L147
.L143:
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC11
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	jmp	.L148
.L163:
	incl	-28(%ebp)
.L140:
	movl	-28(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L149
.L147:
	incl	-16(%ebp)
.L137:
	movl	-16(%ebp), %eax
	cmpl	(%ebx), %eax
	jge	.L139
	movl	-16(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	movb	(%eax), %al
	cmpb	$45, %al
	jne	.L139
	movl	-16(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	incl	%eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L150
.L139:
	subl	$12, %esp
	pushl	-12(%ebp)
	call	parse_list
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L151
	movl	$2, %eax
	jmp	.L148
.L151:
	cmpl	$0, -20(%ebp)
	je	.L152
	movl	-16(%ebp), %eax
	movl	%eax, -32(%ebp)
.L155:
	movl	-32(%ebp), %eax
	cmpl	(%ebx), %eax
	jge	.L153
	movl	-32(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	jmp	.L154
.L153:
	movl	$.LC2, %eax
.L154:
	subl	$12, %esp
	pushl	%eax
	call	serial
	addl	$16, %esp
	orl	%eax, -24(%ebp)
	incl	-32(%ebp)
	movl	-32(%ebp), %eax
	cmpl	(%ebx), %eax
	jl	.L155
	jmp	.L156
.L152:
	movl	-16(%ebp), %eax
	cmpl	(%ebx), %eax
	jge	.L157
	movl	-16(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%eax, %edx
	movl	(%ebx), %eax
	subl	-16(%ebp), %eax
	subl	$8, %esp
	pushl	%edx
	pushl	%eax
	call	parallel
	addl	$16, %esp
	jmp	.L158
.L157:
	subl	$8, %esp
	pushl	$only_stdin.1
	pushl	$1
	call	parallel
	addl	$16, %esp
.L158:
	movl	%eax, -24(%ebp)
.L156:
	movl	seps, %eax
	subl	$12, %esp
	pushl	%eax
	call	free
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC9
	call	cli_flush
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L159
	cmpl	$0, -24(%ebp)
	je	.L160
	movl	$2, %eax
	jmp	.L148
.L160:
	movl	$0, %eax
	jmp	.L148
.L159:
	movl	$2, %eax
.L148:
	leal	-8(%ebp), %esp
	popl	%ecx
	popl	%ebx
	popl	%ebp
	leal	-4(%ecx), %esp
	ret
	.size	main, .-main
	.data
	.align 4
	.type	only_stdin.1, @object
	.size	only_stdin.1, 4
only_stdin.1:
	.long	stdin_name.0
	.type	stdin_name.0, @object
	.size	stdin_name.0, 2
stdin_name.0:
	.string	"-"
	.ident	"GCC: (Debian 12.2.0-14+deb12u1) 12.2.0"
	.section	.note.GNU-stack,"",@progbits
