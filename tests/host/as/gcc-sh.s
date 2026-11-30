	.file	"sh.c"
	.text
	.section	.rodata
	.align 4
.LC0:
	.string	"sh: a file name must follow %c\n"
.LC1:
	.string	"sh: unterminated %c\n"
.LC2:
	.string	"sh: line too long\n"
.LC3:
	.string	"sh: too many arguments\n"
	.align 4
.LC4:
	.string	"sh: a file name must follow < or >\n"
.LC5:
	.string	"&"
	.align 4
.LC6:
	.string	"sh: a redirection needs a command\n"
	.text
	.type	parse, @function
parse:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$40, %esp
	movl	12(%ebp), %eax
	addl	$152, %eax
	movl	%eax, -12(%ebp)
	movl	12(%ebp), %eax
	addl	$152, %eax
	addl	$511, %eax
	movl	%eax, -20(%ebp)
	movl	$0, -16(%ebp)
	movl	12(%ebp), %eax
	movl	$0, 132(%eax)
	movl	12(%ebp), %eax
	movl	$0, 140(%eax)
	movl	12(%ebp), %eax
	movl	140(%eax), %edx
	movl	12(%ebp), %eax
	movl	%edx, 136(%eax)
	movl	12(%ebp), %eax
	movl	$0, 148(%eax)
	movl	12(%ebp), %eax
	movl	148(%eax), %edx
	movl	12(%ebp), %eax
	movl	%edx, 144(%eax)
.L29:
	jmp	.L2
.L3:
	incl	8(%ebp)
.L2:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$32, %al
	je	.L3
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$9, %al
	je	.L3
	movl	8(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	je	.L35
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$60, %al
	je	.L6
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$62, %al
	jne	.L7
.L6:
	cmpl	$0, -16(%ebp)
	je	.L8
	movl	8(%ebp), %eax
	movb	(%eax), %al
	movsbl	%al, %edx
	movl	stderr, %eax
	subl	$4, %esp
	pushl	%edx
	pushl	$.LC0
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$-1, %eax
	jmp	.L9
.L8:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$60, %al
	jne	.L10
	movl	12(%ebp), %eax
	addl	$136, %eax
	movl	%eax, -16(%ebp)
	jmp	.L11
.L10:
	movl	12(%ebp), %eax
	addl	$140, %eax
	movl	%eax, -16(%ebp)
	movl	8(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	cmpb	$62, %al
	sete	%al
	xorl	%edx, %edx
	movb	%al, %dl
	movl	12(%ebp), %eax
	movl	%edx, 144(%eax)
.L11:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$62, %al
	jne	.L12
	movl	8(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	cmpb	$62, %al
	jne	.L12
	movl	$2, %eax
	jmp	.L13
.L12:
	movl	$1, %eax
.L13:
	addl	%eax, 8(%ebp)
	jmp	.L14
.L7:
	movl	-12(%ebp), %eax
	movl	%eax, -24(%ebp)
	jmp	.L15
.L25:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$34, %al
	je	.L16
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$39, %al
	jne	.L17
.L16:
	movl	8(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, 8(%ebp)
	movb	(%eax), %al
	movb	%al, -25(%ebp)
	jmp	.L18
.L21:
	movl	-12(%ebp), %eax
	cmpl	-20(%ebp), %eax
	jnb	.L19
	movl	-12(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -12(%ebp)
	movl	8(%ebp), %edx
	movb	(%edx), %dl
	movb	%dl, (%eax)
.L19:
	incl	8(%ebp)
.L18:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	je	.L20
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	%al, -25(%ebp)
	jne	.L21
.L20:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L22
	movsbl	-25(%ebp), %edx
	movl	stderr, %eax
	subl	$4, %esp
	pushl	%edx
	pushl	$.LC1
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$-1, %eax
	jmp	.L9
.L22:
	incl	8(%ebp)
	jmp	.L15
.L17:
	movl	-12(%ebp), %eax
	cmpl	-20(%ebp), %eax
	jnb	.L23
	movl	-12(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -12(%ebp)
	movl	8(%ebp), %edx
	movb	(%edx), %dl
	movb	%dl, (%eax)
.L23:
	incl	8(%ebp)
.L15:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	je	.L24
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$32, %al
	je	.L24
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$9, %al
	je	.L24
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$60, %al
	je	.L24
	movl	8(%ebp), %eax
	movb	(%eax), %al
	cmpb	$62, %al
	jne	.L25
.L24:
	movl	-12(%ebp), %eax
	cmpl	-20(%ebp), %eax
	jb	.L26
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC2
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$-1, %eax
	jmp	.L9
.L26:
	movl	-12(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -12(%ebp)
	movb	$0, (%eax)
	cmpl	$0, -16(%ebp)
	je	.L27
	movl	-16(%ebp), %eax
	movl	-24(%ebp), %edx
	movl	%edx, (%eax)
	movl	$0, -16(%ebp)
	jmp	.L29
.L27:
	movl	12(%ebp), %eax
	movl	132(%eax), %eax
	cmpl	$31, %eax
	jg	.L28
	movl	12(%ebp), %eax
	movl	132(%eax), %eax
	leal	1(%eax), %ecx
	movl	12(%ebp), %edx
	movl	%ecx, 132(%edx)
	movl	12(%ebp), %edx
	movl	-24(%ebp), %ecx
	movl	%ecx, (%edx,%eax,4)
	jmp	.L29
.L28:
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC3
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$-1, %eax
	jmp	.L9
.L14:
	jmp	.L29
.L35:
	nop
	cmpl	$0, -16(%ebp)
	je	.L30
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC4
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$-1, %eax
	jmp	.L9
.L30:
	movl	12(%ebp), %eax
	movl	132(%eax), %eax
	cmpl	$1, %eax
	jle	.L31
	movl	12(%ebp), %eax
	movl	132(%eax), %eax
	leal	-1(%eax), %edx
	movl	12(%ebp), %eax
	movl	(%eax,%edx,4), %eax
	subl	$8, %esp
	pushl	$.LC5
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L31
	movl	12(%ebp), %eax
	movl	$1, 148(%eax)
	movl	12(%ebp), %eax
	movl	132(%eax), %eax
	leal	-1(%eax), %edx
	movl	12(%ebp), %eax
	movl	%edx, 132(%eax)
.L31:
	movl	12(%ebp), %eax
	movl	132(%eax), %edx
	movl	12(%ebp), %eax
	movl	$0, (%eax,%edx,4)
	movl	12(%ebp), %eax
	movl	132(%eax), %eax
	testl	%eax, %eax
	jne	.L32
	movl	12(%ebp), %eax
	movl	136(%eax), %eax
	testl	%eax, %eax
	jne	.L33
	movl	12(%ebp), %eax
	movl	140(%eax), %eax
	testl	%eax, %eax
	je	.L32
.L33:
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC6
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$-1, %eax
	jmp	.L9
.L32:
	movl	12(%ebp), %eax
	movl	132(%eax), %eax
.L9:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	parse, .-parse
	.section	.rodata
.LC7:
	.string	"sh: %s: %s\n"
	.text
	.type	open_files, @function
open_files:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$4, %esp
	movl	12(%ebp), %eax
	leal	8(%eax), %edx
	movl	$-1, (%edx)
	movl	12(%ebp), %eax
	addl	$4, %eax
	movl	(%edx), %edx
	movl	%edx, (%eax)
	movl	(%eax), %edx
	movl	12(%ebp), %eax
	movl	%edx, (%eax)
	movl	8(%ebp), %eax
	movl	136(%eax), %eax
	testl	%eax, %eax
	je	.L37
	movl	8(%ebp), %eax
	movl	136(%eax), %eax
	subl	$8, %esp
	pushl	$0
	pushl	%eax
	call	open
	addl	$16, %esp
	movl	12(%ebp), %edx
	movl	%eax, (%edx)
	movl	12(%ebp), %eax
	movl	(%eax), %eax
	testl	%eax, %eax
	jns	.L37
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	8(%ebp), %edx
	movl	136(%edx), %ecx
	movl	stderr, %edx
	pushl	%eax
	pushl	%ecx
	pushl	$.LC7
	pushl	%edx
	call	fprintf
	addl	$16, %esp
	movl	$-1, %eax
	jmp	.L38
.L37:
	movl	8(%ebp), %eax
	movl	140(%eax), %eax
	testl	%eax, %eax
	je	.L39
	movl	8(%ebp), %eax
	movl	144(%eax), %eax
	testl	%eax, %eax
	je	.L40
	movl	$1089, %edx
	jmp	.L41
.L40:
	movl	$577, %edx
.L41:
	movl	8(%ebp), %eax
	movl	140(%eax), %eax
	movl	12(%ebp), %ecx
	leal	4(%ecx), %ebx
	subl	$8, %esp
	pushl	%edx
	pushl	%eax
	call	open
	addl	$16, %esp
	movl	%eax, (%ebx)
	movl	(%ebx), %eax
	testl	%eax, %eax
	jns	.L39
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	8(%ebp), %edx
	movl	140(%edx), %ecx
	movl	stderr, %edx
	pushl	%eax
	pushl	%ecx
	pushl	$.LC7
	pushl	%edx
	call	fprintf
	addl	$16, %esp
	movl	12(%ebp), %eax
	movl	(%eax), %eax
	testl	%eax, %eax
	js	.L42
	movl	12(%ebp), %eax
	movl	(%eax), %eax
	subl	$12, %esp
	pushl	%eax
	call	close
	addl	$16, %esp
.L42:
	movl	$-1, %eax
	jmp	.L38
.L39:
	movl	$0, %eax
.L38:
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	open_files, .-open_files
	.type	close_files, @function
close_files:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	movl	$0, -12(%ebp)
	jmp	.L44
.L46:
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	8(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	testl	%eax, %eax
	js	.L45
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	8(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$12, %esp
	pushl	%eax
	call	close
	addl	$16, %esp
.L45:
	incl	-12(%ebp)
.L44:
	cmpl	$2, -12(%ebp)
	jle	.L46
	nop
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	close_files, .-close_files
	.section	.rodata
.LC8:
	.string	"-n"
.LC9:
	.string	"-e"
	.text
	.type	echo, @function
echo:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$552, %esp
	movl	$1, -12(%ebp)
	movl	$0, -16(%ebp)
	movl	$1, -20(%ebp)
	movl	$0, -24(%ebp)
	jmp	.L48
.L52:
	movl	8(%ebp), %eax
	movl	-12(%ebp), %edx
	movl	(%eax,%edx,4), %eax
	incl	%eax
	movb	(%eax), %al
	cmpb	$110, %al
	jne	.L49
	movl	$0, -20(%ebp)
	jmp	.L50
.L49:
	movl	$1, -24(%ebp)
.L50:
	incl	-12(%ebp)
.L48:
	movl	8(%ebp), %eax
	movl	132(%eax), %eax
	cmpl	%eax, -12(%ebp)
	jge	.L53
	movl	8(%ebp), %eax
	movl	-12(%ebp), %edx
	movl	(%eax,%edx,4), %eax
	subl	$8, %esp
	pushl	$.LC8
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	je	.L52
	movl	8(%ebp), %eax
	movl	-12(%ebp), %edx
	movl	(%eax,%edx,4), %eax
	subl	$8, %esp
	pushl	$.LC9
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	je	.L52
	jmp	.L53
.L65:
	movl	8(%ebp), %eax
	movl	-12(%ebp), %edx
	movl	(%eax,%edx,4), %eax
	movl	%eax, -28(%ebp)
	jmp	.L54
.L63:
	movl	-28(%ebp), %eax
	movb	(%eax), %al
	movb	%al, -29(%ebp)
	cmpl	$0, -24(%ebp)
	je	.L55
	cmpb	$92, -29(%ebp)
	jne	.L55
	movl	-28(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	testb	%al, %al
	je	.L55
	incl	-28(%ebp)
	movl	-28(%ebp), %eax
	movb	(%eax), %al
	movb	%al, -29(%ebp)
	cmpb	$110, -29(%ebp)
	je	.L56
	cmpb	$114, -29(%ebp)
	je	.L57
	cmpb	$116, -29(%ebp)
	je	.L58
	movb	-29(%ebp), %al
	jmp	.L61
.L58:
	movb	$9, %al
	jmp	.L61
.L57:
	movb	$13, %al
	jmp	.L61
.L56:
	movb	$10, %al
.L61:
	movb	%al, -29(%ebp)
	movl	-28(%ebp), %eax
	movb	(%eax), %al
	cmpb	%al, -29(%ebp)
	jne	.L55
	cmpb	$92, -29(%ebp)
	je	.L55
	movl	-16(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -16(%ebp)
	movb	$92, -541(%ebp,%eax)
.L55:
	movl	-16(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -16(%ebp)
	movb	-29(%ebp), %dl
	movb	%dl, -541(%ebp,%eax)
	incl	-28(%ebp)
.L54:
	movl	-28(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	je	.L62
	cmpl	$508, -16(%ebp)
	jle	.L63
.L62:
	movl	8(%ebp), %eax
	movl	132(%eax), %eax
	decl	%eax
	cmpl	%eax, -12(%ebp)
	jge	.L64
	cmpl	$509, -16(%ebp)
	jg	.L64
	movl	-16(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -16(%ebp)
	movb	$32, -541(%ebp,%eax)
.L64:
	incl	-12(%ebp)
.L53:
	movl	8(%ebp), %eax
	movl	132(%eax), %eax
	cmpl	%eax, -12(%ebp)
	jl	.L65
	cmpl	$0, -20(%ebp)
	je	.L66
	movl	-16(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -16(%ebp)
	movb	$10, -541(%ebp,%eax)
.L66:
	movl	-16(%ebp), %eax
	subl	$4, %esp
	pushl	%eax
	leal	-541(%ebp), %eax
	pushl	%eax
	pushl	12(%ebp)
	call	write
	addl	$16, %esp
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	echo, .-echo
	.section	.rodata
.LC10:
	.string	"cd"
.LC11:
	.string	"/"
.LC12:
	.string	"cd: %s: %s\n"
.LC13:
	.string	"pwd"
.LC14:
	.string	"echo"
.LC15:
	.string	"%s\n"
.LC16:
	.string	"pwd: %s\n"
	.text
	.type	builtin, @function
builtin:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$280, %esp
	movl	8(%ebp), %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	$.LC10
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L68
	movl	8(%ebp), %eax
	movl	132(%eax), %eax
	cmpl	$1, %eax
	jle	.L69
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	jmp	.L70
.L69:
	movl	$.LC11, %eax
.L70:
	subl	$12, %esp
	pushl	%eax
	call	chdir
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L71
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	%eax, %edx
	movl	8(%ebp), %eax
	movl	132(%eax), %eax
	cmpl	$1, %eax
	jle	.L72
	movl	8(%ebp), %eax
	movl	4(%eax), %eax
	jmp	.L73
.L72:
	movl	$.LC11, %eax
.L73:
	movl	stderr, %ecx
	pushl	%edx
	pushl	%eax
	pushl	$.LC12
	pushl	%ecx
	call	fprintf
	addl	$16, %esp
.L71:
	movl	$1, %eax
	jmp	.L82
.L68:
	movl	8(%ebp), %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	$.LC13
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	je	.L75
	movl	8(%ebp), %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	$.LC14
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	je	.L75
	movl	$0, %eax
	jmp	.L82
.L75:
	subl	$8, %esp
	leal	-24(%ebp), %eax
	pushl	%eax
	pushl	8(%ebp)
	call	open_files
	addl	$16, %esp
	testl	%eax, %eax
	je	.L76
	movl	$1, %eax
	jmp	.L82
.L76:
	movl	-20(%ebp), %eax
	testl	%eax, %eax
	js	.L77
	movl	-20(%ebp), %eax
	jmp	.L78
.L77:
	movl	$1, %eax
.L78:
	movl	%eax, -12(%ebp)
	movl	stdout, %eax
	subl	$12, %esp
	pushl	%eax
	call	fflush
	addl	$16, %esp
	movl	8(%ebp), %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	$.LC13
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L79
	subl	$8, %esp
	pushl	$256
	leal	-280(%ebp), %eax
	pushl	%eax
	call	getcwd
	addl	$16, %esp
	testl	%eax, %eax
	je	.L80
	subl	$4, %esp
	leal	-280(%ebp), %eax
	pushl	%eax
	pushl	$.LC15
	pushl	-12(%ebp)
	call	dprintf
	addl	$16, %esp
	jmp	.L81
.L80:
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
	jmp	.L81
.L79:
	subl	$8, %esp
	pushl	-12(%ebp)
	pushl	8(%ebp)
	call	echo
	addl	$16, %esp
.L81:
	subl	$12, %esp
	leal	-24(%ebp), %eax
	pushl	%eax
	call	close_files
	addl	$16, %esp
	movl	$1, %eax
.L82:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	builtin, .-builtin
	.section	.rodata
.LC17:
	.string	"%s"
.LC18:
	.string	"/initrd/bin/%s"
.LC19:
	.string	"sh: %s: command not found\n"
.LC20:
	.string	"[%d] started\n"
.LC21:
	.string	"[exit status %d]\n"
	.text
	.type	run, @function
run:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$328, %esp
	movl	$0, -312(%ebp)
	movl	8(%ebp), %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	$47
	pushl	%eax
	call	strchr
	addl	$16, %esp
	testl	%eax, %eax
	je	.L84
	movl	8(%ebp), %eax
	movl	(%eax), %eax
	pushl	%eax
	pushl	$.LC17
	pushl	$256
	leal	-268(%ebp), %eax
	pushl	%eax
	call	snprintf
	addl	$16, %esp
	jmp	.L85
.L84:
	movl	8(%ebp), %eax
	movl	(%eax), %eax
	pushl	%eax
	pushl	$.LC18
	pushl	$256
	leal	-268(%ebp), %eax
	pushl	%eax
	call	snprintf
	addl	$16, %esp
.L85:
	subl	$8, %esp
	leal	-308(%ebp), %eax
	pushl	%eax
	leal	-268(%ebp), %eax
	pushl	%eax
	call	stat
	addl	$16, %esp
	testl	%eax, %eax
	js	.L86
	movl	-308(%ebp), %eax
	cmpl	$1, %eax
	je	.L87
.L86:
	movl	8(%ebp), %eax
	movl	(%eax), %edx
	movl	stderr, %eax
	subl	$4, %esp
	pushl	%edx
	pushl	$.LC19
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	jmp	.L83
.L87:
	subl	$8, %esp
	leal	-324(%ebp), %eax
	pushl	%eax
	pushl	8(%ebp)
	call	open_files
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L98
	movl	stdout, %eax
	subl	$12, %esp
	pushl	%eax
	call	fflush
	addl	$16, %esp
	movl	8(%ebp), %eax
	movl	136(%eax), %eax
	testl	%eax, %eax
	jne	.L90
	movl	8(%ebp), %eax
	movl	140(%eax), %eax
	testl	%eax, %eax
	je	.L91
.L90:
	movl	8(%ebp), %eax
	subl	$4, %esp
	leal	-324(%ebp), %edx
	pushl	%edx
	pushl	%eax
	leal	-268(%ebp), %eax
	pushl	%eax
	call	spawnfd
	addl	$16, %esp
	jmp	.L92
.L91:
	movl	8(%ebp), %eax
	subl	$8, %esp
	pushl	%eax
	leal	-268(%ebp), %eax
	pushl	%eax
	call	spawn
	addl	$16, %esp
.L92:
	movl	%eax, -12(%ebp)
	cmpl	$0, -12(%ebp)
	jns	.L93
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	8(%ebp), %edx
	movl	(%edx), %ecx
	movl	stderr, %edx
	pushl	%eax
	pushl	%ecx
	pushl	$.LC7
	pushl	%edx
	call	fprintf
	addl	$16, %esp
.L93:
	subl	$12, %esp
	leal	-324(%ebp), %eax
	pushl	%eax
	call	close_files
	addl	$16, %esp
	cmpl	$0, -12(%ebp)
	js	.L99
	movl	8(%ebp), %eax
	movl	148(%eax), %eax
	testl	%eax, %eax
	je	.L95
	subl	$8, %esp
	pushl	-12(%ebp)
	pushl	$.LC20
	call	printf
	addl	$16, %esp
	jmp	.L83
.L95:
	subl	$8, %esp
	leal	-312(%ebp), %eax
	pushl	%eax
	pushl	-12(%ebp)
	call	wait
	addl	$16, %esp
	cmpl	%eax, -12(%ebp)
	jne	.L83
	movl	-312(%ebp), %eax
	testl	%eax, %eax
	je	.L83
	movl	-312(%ebp), %eax
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC21
	call	printf
	addl	$16, %esp
	jmp	.L83
.L98:
	nop
	jmp	.L83
.L99:
	nop
.L83:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	run, .-run
	.section	.rodata
	.align 4
.LC22:
	.string	"SurfOS user shell (pid %d). Programs live in /initrd/bin; 'exit' leaves.\n"
.LC23:
	.string	"?"
.LC24:
	.string	"%s $ "
.LC25:
	.string	"exit"
	.text
	.globl	main
	.type	main, @function
main:
	leal	4(%esp), %ecx
	andl	$-16, %esp
	pushl	-4(%ecx)
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ecx
	subl	$516, %esp
	call	getpid
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC22
	call	printf
	addl	$16, %esp
.L110:
	subl	$8, %esp
	pushl	$256
	leal	-520(%ebp), %eax
	pushl	%eax
	call	getcwd
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L101
	subl	$8, %esp
	pushl	$.LC23
	leal	-520(%ebp), %eax
	pushl	%eax
	call	strcpy
	addl	$16, %esp
.L101:
	subl	$8, %esp
	leal	-520(%ebp), %eax
	pushl	%eax
	pushl	$.LC24
	call	printf
	addl	$16, %esp
	subl	$8, %esp
	pushl	$256
	leal	-264(%ebp), %eax
	pushl	%eax
	call	readline
	addl	$16, %esp
	testl	%eax, %eax
	js	.L113
	subl	$8, %esp
	pushl	$c.0
	leal	-264(%ebp), %eax
	pushl	%eax
	call	parse
	addl	$16, %esp
	testl	%eax, %eax
	jle	.L114
	movl	c.0, %eax
	subl	$8, %esp
	pushl	$.LC25
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L106
	movl	c.0+132, %eax
	cmpl	$1, %eax
	jle	.L107
	movl	c.0+4, %eax
	subl	$12, %esp
	pushl	%eax
	call	atoi
	addl	$16, %esp
	jmp	.L111
.L107:
	movl	$0, %eax
	jmp	.L111
.L106:
	subl	$12, %esp
	pushl	$c.0
	call	builtin
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L110
	subl	$12, %esp
	pushl	$c.0
	call	run
	addl	$16, %esp
	jmp	.L110
.L114:
	nop
	jmp	.L110
.L113:
	nop
	movl	$0, %eax
.L111:
	movl	-4(%ebp), %ecx
	movl	%ebp, %esp
	popl	%ebp
	leal	-4(%ecx), %esp
	ret
	.size	main, .-main
	.local	c.0
	.comm	c.0,664,32
	.ident	"GCC: (Debian 12.2.0-14+deb12u1) 12.2.0"
	.section	.note.GNU-stack,"",@progbits
