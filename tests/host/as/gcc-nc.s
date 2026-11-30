	.file	"nc.c"
	.text
	.local	verbose
	.comm	verbose,4,4
	.local	crlf
	.comm	crlf,4,4
	.local	wait_s
	.comm	wait_s,4,4
	.section	.rodata
	.align 4
.LC0:
	.string	"usage: nc [-vc] [-w seconds] host port\n       nc [-vc] [-w seconds] -l port\n       nc [-v] -z host port|first-last ...\n"
	.text
	.type	usage, @function
usage:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC0
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	usage, .-usage
	.section	.rodata
.LC1:
	.string	"nc: "
	.text
	.type	vsay, @function
vsay:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	movl	stdout, %eax
	subl	$12, %esp
	pushl	%eax
	call	fflush
	addl	$16, %esp
	movl	stderr, %eax
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC1
	call	fputs
	addl	$16, %esp
	movl	stderr, %eax
	subl	$4, %esp
	pushl	12(%ebp)
	pushl	8(%ebp)
	pushl	%eax
	call	vfprintf
	addl	$16, %esp
	movl	stderr, %eax
	subl	$8, %esp
	pushl	%eax
	pushl	$10
	call	fputc
	addl	$16, %esp
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	vsay, .-vsay
	.type	say_always, @function
say_always:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	leal	12(%ebp), %eax
	movl	%eax, -12(%ebp)
	movl	-12(%ebp), %eax
	subl	$8, %esp
	pushl	%eax
	pushl	8(%ebp)
	call	vsay
	addl	$16, %esp
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	say_always, .-say_always
	.type	say, @function
say:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	movl	verbose, %eax
	testl	%eax, %eax
	je	.L8
	leal	12(%ebp), %eax
	movl	%eax, -12(%ebp)
	movl	-12(%ebp), %eax
	subl	$8, %esp
	pushl	%eax
	pushl	8(%ebp)
	call	vsay
	addl	$16, %esp
	jmp	.L5
.L8:
	nop
.L5:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	say, .-say
	.type	fail, @function
fail:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	leal	12(%ebp), %eax
	movl	%eax, -12(%ebp)
	movl	-12(%ebp), %eax
	subl	$8, %esp
	pushl	%eax
	pushl	8(%ebp)
	call	vsay
	addl	$16, %esp
	movl	$1, %eax
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	fail, .-fail
	.type	port_of, @function
port_of:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	movl	$0, -12(%ebp)
	movl	8(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	je	.L12
	subl	$12, %esp
	pushl	8(%ebp)
	call	strlen
	addl	$16, %esp
	cmpl	$5, %eax
	jbe	.L13
.L12:
	movl	$0, %eax
	jmp	.L14
.L13:
	movl	8(%ebp), %eax
	movl	%eax, -16(%ebp)
	jmp	.L15
.L18:
	movl	-16(%ebp), %eax
	movb	(%eax), %al
	cmpb	$47, %al
	jle	.L16
	movl	-16(%ebp), %eax
	movb	(%eax), %al
	cmpb	$57, %al
	jle	.L17
.L16:
	movl	$0, %eax
	jmp	.L14
.L17:
	movl	-12(%ebp), %edx
	movl	%edx, %eax
	sall	$2, %eax
	addl	%edx, %eax
	addl	%eax, %eax
	movl	%eax, %edx
	movl	-16(%ebp), %eax
	movb	(%eax), %al
	movsbl	%al, %eax
	subl	$48, %eax
	addl	%edx, %eax
	movl	%eax, -12(%ebp)
	incl	-16(%ebp)
.L15:
	movl	-16(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L18
	cmpl	$0, -12(%ebp)
	jle	.L19
	cmpl	$65535, -12(%ebp)
	jg	.L19
	movl	-12(%ebp), %eax
	jmp	.L14
.L19:
	movl	$0, %eax
.L14:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	port_of, .-port_of
	.type	resolve, @function
resolve:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	subl	$8, %esp
	pushl	12(%ebp)
	pushl	8(%ebp)
	call	ipparse
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L22
	movl	$0, %eax
	jmp	.L23
.L22:
	subl	$8, %esp
	pushl	12(%ebp)
	pushl	8(%ebp)
	call	net_resolve
	addl	$16, %esp
.L23:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	resolve, .-resolve
	.type	write_all, @function
write_all:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	jmp	.L25
.L29:
	movl	16(%ebp), %eax
	subl	$4, %esp
	pushl	%eax
	pushl	12(%ebp)
	pushl	8(%ebp)
	call	write
	addl	$16, %esp
	movl	%eax, -12(%ebp)
	cmpl	$0, -12(%ebp)
	jns	.L26
	movl	errno, %eax
	cmpl	$4, %eax
	jne	.L26
	jmp	.L25
.L26:
	cmpl	$0, -12(%ebp)
	jg	.L27
	movl	$-1, %eax
	jmp	.L28
.L27:
	movl	-12(%ebp), %eax
	addl	%eax, 12(%ebp)
	movl	-12(%ebp), %eax
	subl	%eax, 16(%ebp)
.L25:
	cmpl	$0, 16(%ebp)
	jg	.L29
	movl	$0, %eax
.L28:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	write_all, .-write_all
	.section	.rodata
	.align 4
.LC2:
	.string	"%s %s port %u (this end: %s port %u)"
	.text
	.type	say_ends, @function
say_ends:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%edi
	pushl	%esi
	pushl	%ebx
	subl	$60, %esp
	movl	verbose, %eax
	testl	%eax, %eax
	je	.L34
	subl	$4, %esp
	leal	-40(%ebp), %eax
	pushl	%eax
	leal	-32(%ebp), %eax
	pushl	%eax
	pushl	8(%ebp)
	call	tcp_addrs
	addl	$16, %esp
	testl	%eax, %eax
	js	.L34
	movl	-28(%ebp), %eax
	xorl	%edi, %edi
	movw	%ax, %di
	movl	-32(%ebp), %eax
	subl	$8, %esp
	leal	-72(%ebp), %edx
	pushl	%edx
	pushl	%eax
	call	ipstr
	addl	$16, %esp
	movl	%eax, %ebx
	movl	-36(%ebp), %eax
	xorl	%esi, %esi
	movw	%ax, %si
	movl	-40(%ebp), %eax
	subl	$8, %esp
	leal	-56(%ebp), %edx
	pushl	%edx
	pushl	%eax
	call	ipstr
	addl	$16, %esp
	subl	$8, %esp
	pushl	%edi
	pushl	%ebx
	pushl	%esi
	pushl	%eax
	pushl	12(%ebp)
	pushl	$.LC2
	call	say
	addl	$32, %esp
	jmp	.L30
.L34:
	nop
.L30:
	leal	-12(%ebp), %esp
	popl	%ebx
	popl	%esi
	popl	%edi
	popl	%ebp
	ret
	.size	say_ends, .-say_ends
	.section	.rodata
.LC3:
	.string	"both ways have ended"
	.align 4
.LC4:
	.string	"nothing came or went for %d s: the connection is closed"
.LC5:
	.string	"poll: %s"
.LC6:
	.string	"the input: %s"
.LC7:
	.string	"shutdown: %s"
	.align 4
.LC8:
	.string	"the input has ended: the other end is told so"
.LC9:
	.string	"the connection: %s"
	.align 4
.LC10:
	.string	"the other end has sent all it will"
.LC11:
	.string	"the output: %s"
.LC12:
	.string	"it failed"
	.text
	.type	session, @function
session:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$100, %esp
	movl	$0, -12(%ebp)
	movl	$0, -16(%ebp)
	movl	$1, -20(%ebp)
	movl	$1, -24(%ebp)
	movl	$0, -28(%ebp)
	movl	$0, -32(%ebp)
	subl	$12, %esp
	pushl	$0
	call	isatty
	addl	$16, %esp
	movl	%eax, -60(%ebp)
	call	uptime
	movl	%eax, -36(%ebp)
.L76:
	movl	$0, -40(%ebp)
	movl	$-1, -44(%ebp)
	movl	$-1, -48(%ebp)
	movl	$-1, -52(%ebp)
	cmpl	$0, -20(%ebp)
	jne	.L36
	cmpl	$0, -24(%ebp)
	jne	.L36
	movl	-16(%ebp), %eax
	cmpl	-12(%ebp), %eax
	jne	.L36
	subl	$12, %esp
	pushl	$.LC3
	call	say
	addl	$16, %esp
	movl	$0, %eax
	jmp	.L75
.L36:
	movl	wait_s, %eax
	testl	%eax, %eax
	je	.L38
	movl	wait_s, %edx
	movl	%edx, %eax
	sall	$2, %eax
	addl	%edx, %eax
	leal	0(,%eax,4), %edx
	addl	%edx, %eax
	leal	0(,%eax,4), %edx
	addl	%edx, %eax
	sall	$3, %eax
	movl	%eax, %ebx
	call	uptime
	subl	-36(%ebp), %eax
	movl	%eax, %edx
	movl	%ebx, %eax
	subl	%edx, %eax
	movl	%eax, -52(%ebp)
	cmpl	$0, -52(%ebp)
	jg	.L38
	movl	wait_s, %eax
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC4
	call	say_always
	addl	$16, %esp
	movl	$1, %eax
	jmp	.L75
.L38:
	cmpl	$0, -20(%ebp)
	je	.L39
	movl	-16(%ebp), %eax
	cmpl	-12(%ebp), %eax
	jne	.L39
	movl	-40(%ebp), %eax
	movl	$0, -92(%ebp,%eax,8)
	movl	-40(%ebp), %eax
	movw	$1, -88(%ebp,%eax,8)
	movl	-40(%ebp), %eax
	movw	$0, -86(%ebp,%eax,8)
	movl	-40(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -40(%ebp)
	movl	%eax, -44(%ebp)
.L39:
	cmpl	$0, -32(%ebp)
	jne	.L40
	cmpl	$0, -24(%ebp)
	jne	.L41
	movl	-16(%ebp), %eax
	cmpl	-12(%ebp), %eax
	jge	.L40
.L41:
	movl	-40(%ebp), %eax
	movl	8(%ebp), %edx
	movl	%edx, -92(%ebp,%eax,8)
	cmpl	$0, -24(%ebp)
	setne	%al
	andl	$255, %eax
	movl	-16(%ebp), %edx
	cmpl	-12(%ebp), %edx
	jge	.L42
	movl	$4, %edx
	jmp	.L43
.L42:
	movl	$0, %edx
.L43:
	orl	%edx, %eax
	movl	-40(%ebp), %edx
	movw	%ax, -88(%ebp,%edx,8)
	movl	-40(%ebp), %eax
	movw	$0, -86(%ebp,%eax,8)
	movl	-40(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -40(%ebp)
	movl	%eax, -48(%ebp)
.L40:
	cmpl	$0, -32(%ebp)
	je	.L44
	cmpl	$0, -52(%ebp)
	js	.L45
	cmpl	$20, -52(%ebp)
	jle	.L44
.L45:
	movl	$20, -52(%ebp)
.L44:
	movl	-40(%ebp), %eax
	subl	$4, %esp
	pushl	-52(%ebp)
	pushl	%eax
	leal	-92(%ebp), %eax
	pushl	%eax
	call	poll
	addl	$16, %esp
	movl	%eax, -64(%ebp)
	cmpl	$0, -64(%ebp)
	jns	.L46
	movl	errno, %eax
	cmpl	$4, %eax
	je	.L77
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC5
	call	fail
	addl	$16, %esp
	jmp	.L75
.L46:
	movl	$0, -32(%ebp)
	cmpl	$0, -44(%ebp)
	js	.L49
	movl	-44(%ebp), %eax
	movw	-86(%ebp,%eax,8), %ax
	testw	%ax, %ax
	je	.L49
	movl	crlf, %eax
	testl	%eax, %eax
	je	.L50
	movl	$4096, %eax
	jmp	.L51
.L50:
	movl	$8192, %eax
.L51:
	subl	$4, %esp
	pushl	%eax
	pushl	$piece.2
	pushl	$0
	call	read
	addl	$16, %esp
	movl	%eax, -68(%ebp)
	cmpl	$0, -68(%ebp)
	jns	.L52
	movl	errno, %eax
	cmpl	$4, %eax
	je	.L49
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC6
	call	fail
	addl	$16, %esp
	jmp	.L75
.L52:
	cmpl	$0, -68(%ebp)
	jne	.L53
	movl	$0, -20(%ebp)
	jmp	.L49
.L53:
	movl	$0, -12(%ebp)
	movl	-12(%ebp), %eax
	movl	%eax, -16(%ebp)
	movl	$0, -56(%ebp)
	jmp	.L54
.L57:
	movl	crlf, %eax
	testl	%eax, %eax
	je	.L55
	movl	-56(%ebp), %eax
	addl	$piece.2, %eax
	movb	(%eax), %al
	cmpb	$10, %al
	jne	.L55
	cmpl	$0, -56(%ebp)
	je	.L56
	movl	-56(%ebp), %eax
	decl	%eax
	movb	piece.2(%eax), %al
	cmpb	$13, %al
	je	.L55
.L56:
	movl	-12(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -12(%ebp)
	movb	$13, in.1(%eax)
.L55:
	movl	-12(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -12(%ebp)
	movl	-56(%ebp), %edx
	addl	$piece.2, %edx
	movb	(%edx), %dl
	movb	%dl, in.1(%eax)
	incl	-56(%ebp)
.L54:
	movl	-56(%ebp), %eax
	cmpl	-68(%ebp), %eax
	jl	.L57
	call	uptime
	movl	%eax, -36(%ebp)
.L49:
	cmpl	$0, -20(%ebp)
	jne	.L58
	cmpl	$0, -28(%ebp)
	jne	.L58
	movl	-16(%ebp), %eax
	cmpl	-12(%ebp), %eax
	jne	.L58
	subl	$8, %esp
	pushl	$1
	pushl	8(%ebp)
	call	shutdown
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L59
	movl	errno, %eax
	cmpl	$107, %eax
	je	.L59
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC7
	call	fail
	addl	$16, %esp
	jmp	.L75
.L59:
	movl	$1, -28(%ebp)
	subl	$12, %esp
	pushl	$.LC8
	call	say
	addl	$16, %esp
.L58:
	cmpl	$0, -48(%ebp)
	js	.L78
	movl	-48(%ebp), %eax
	movw	-86(%ebp,%eax,8), %ax
	cwtl
	andl	$4, %eax
	testl	%eax, %eax
	je	.L61
	movl	-16(%ebp), %eax
	cmpl	-12(%ebp), %eax
	jge	.L61
	movl	-12(%ebp), %eax
	subl	-16(%ebp), %eax
	movl	%eax, %edx
	movl	-16(%ebp), %eax
	addl	$in.1, %eax
	subl	$4, %esp
	pushl	%edx
	pushl	%eax
	pushl	8(%ebp)
	call	write
	addl	$16, %esp
	movl	%eax, -72(%ebp)
	cmpl	$0, -72(%ebp)
	jns	.L62
	movl	errno, %eax
	cmpl	$4, %eax
	je	.L62
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC9
	call	fail
	addl	$16, %esp
	jmp	.L75
.L62:
	cmpl	$0, -72(%ebp)
	jle	.L79
	movl	-72(%ebp), %eax
	addl	%eax, -16(%ebp)
	call	uptime
	movl	%eax, -36(%ebp)
	jmp	.L79
.L61:
	cmpl	$0, -24(%ebp)
	jne	.L64
	movl	-48(%ebp), %eax
	movw	-86(%ebp,%eax,8), %ax
	cwtl
	andl	$16, %eax
	testl	%eax, %eax
	je	.L64
	movl	-48(%ebp), %eax
	movw	-86(%ebp,%eax,8), %ax
	cwtl
	andl	$40, %eax
	testl	%eax, %eax
	jne	.L64
	movl	$1, -32(%ebp)
	jmp	.L64
.L79:
	nop
.L64:
	cmpl	$0, -24(%ebp)
	je	.L65
	movl	-48(%ebp), %eax
	movw	-86(%ebp,%eax,8), %ax
	cwtl
	andl	$25, %eax
	testl	%eax, %eax
	je	.L65
	subl	$4, %esp
	pushl	$8192
	pushl	$got.0
	pushl	8(%ebp)
	call	read
	addl	$16, %esp
	movl	%eax, -76(%ebp)
	cmpl	$0, -76(%ebp)
	jns	.L66
	movl	errno, %eax
	cmpl	$4, %eax
	je	.L80
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC9
	call	fail
	addl	$16, %esp
	jmp	.L75
.L66:
	cmpl	$0, -76(%ebp)
	jne	.L68
	movl	$0, -24(%ebp)
	subl	$12, %esp
	pushl	$.LC10
	call	say
	addl	$16, %esp
	cmpl	$0, -60(%ebp)
	je	.L81
	movl	$0, %eax
	jmp	.L75
.L68:
	subl	$4, %esp
	pushl	-76(%ebp)
	pushl	$got.0
	pushl	$1
	call	write_all
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L70
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC11
	call	fail
	addl	$16, %esp
	jmp	.L75
.L70:
	call	uptime
	movl	%eax, -36(%ebp)
	jmp	.L74
.L65:
	cmpl	$0, -24(%ebp)
	jne	.L76
	movl	-48(%ebp), %eax
	movw	-86(%ebp,%eax,8), %ax
	cwtl
	andl	$40, %eax
	testl	%eax, %eax
	je	.L76
	subl	$4, %esp
	pushl	$1
	leal	-93(%ebp), %eax
	pushl	%eax
	pushl	8(%ebp)
	call	read
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L72
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	jmp	.L73
.L72:
	movl	$.LC12, %eax
.L73:
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC9
	call	fail
	addl	$16, %esp
	jmp	.L75
.L77:
	nop
	jmp	.L76
.L78:
	nop
	jmp	.L76
.L80:
	nop
	jmp	.L76
.L81:
	nop
.L74:
	jmp	.L76
.L75:
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	session, .-session
	.section	.rodata
.LC13:
	.string	"not a host name"
.LC14:
	.string	"no such host"
.LC15:
	.string	"%s: %s"
.LC16:
	.string	"%s port %d: %s"
.LC17:
	.string	"connected to"
	.text
	.type	cmd_connect, @function
cmd_connect:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$36, %esp
	subl	$8, %esp
	leal	-16(%ebp), %eax
	pushl	%eax
	pushl	8(%ebp)
	call	resolve
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L83
	movl	errno, %eax
	cmpl	$2, %eax
	je	.L84
	movl	errno, %eax
	cmpl	$22, %eax
	je	.L85
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	jmp	.L87
.L85:
	movl	$.LC13, %eax
	jmp	.L87
.L84:
	movl	$.LC14, %eax
.L87:
	subl	$4, %esp
	pushl	%eax
	pushl	8(%ebp)
	pushl	$.LC15
	call	fail
	addl	$16, %esp
	jmp	.L90
.L83:
	movl	12(%ebp), %eax
	xorl	%edx, %edx
	movw	%ax, %dx
	movl	-16(%ebp), %eax
	subl	$8, %esp
	pushl	%edx
	pushl	%eax
	call	tcp_connect
	addl	$16, %esp
	movl	%eax, -12(%ebp)
	cmpl	$0, -12(%ebp)
	jns	.L89
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	%eax, %ebx
	movl	-16(%ebp), %eax
	subl	$8, %esp
	leal	-32(%ebp), %edx
	pushl	%edx
	pushl	%eax
	call	ipstr
	addl	$16, %esp
	pushl	%ebx
	pushl	12(%ebp)
	pushl	%eax
	pushl	$.LC16
	call	fail
	addl	$16, %esp
	jmp	.L90
.L89:
	subl	$8, %esp
	pushl	$.LC17
	pushl	-12(%ebp)
	call	say_ends
	addl	$16, %esp
	subl	$12, %esp
	pushl	-12(%ebp)
	call	session
	addl	$16, %esp
.L90:
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	cmd_connect, .-cmd_connect
	.section	.rodata
.LC18:
	.string	"port %d is in use"
.LC19:
	.string	"listen on port %d: %s"
.LC20:
	.string	"listening on %s port %d"
	.align 4
.LC21:
	.string	"listening on port %d (no address yet: run dhcp)"
.LC22:
	.string	"no connection within %d s"
.LC23:
	.string	"accept: %s"
.LC24:
	.string	"connection from %s port %u"
	.text
	.type	cmd_listen, @function
cmd_listen:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$84, %esp
	movl	8(%ebp), %eax
	andl	$65535, %eax
	subl	$12, %esp
	pushl	%eax
	call	tcp_listen
	addl	$16, %esp
	movl	%eax, -12(%ebp)
	cmpl	$0, -12(%ebp)
	jns	.L92
	movl	errno, %eax
	cmpl	$98, %eax
	jne	.L93
	subl	$8, %esp
	pushl	8(%ebp)
	pushl	$.LC18
	call	fail
	addl	$16, %esp
	jmp	.L104
.L93:
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	subl	$4, %esp
	pushl	%eax
	pushl	8(%ebp)
	pushl	$.LC19
	call	fail
	addl	$16, %esp
	jmp	.L104
.L92:
	subl	$12, %esp
	leal	-60(%ebp), %eax
	pushl	%eax
	call	netinfo
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L95
	movl	-44(%ebp), %eax
	testl	%eax, %eax
	je	.L95
	movl	-44(%ebp), %eax
	subl	$8, %esp
	leal	-84(%ebp), %edx
	pushl	%edx
	pushl	%eax
	call	ipstr
	addl	$16, %esp
	subl	$4, %esp
	pushl	8(%ebp)
	pushl	%eax
	pushl	$.LC20
	call	say_always
	addl	$16, %esp
	jmp	.L96
.L95:
	subl	$8, %esp
	pushl	8(%ebp)
	pushl	$.LC21
	call	say_always
	addl	$16, %esp
.L96:
	movl	-12(%ebp), %eax
	movl	%eax, -68(%ebp)
	movw	$1, -64(%ebp)
	movw	$0, -62(%ebp)
	nop
.L100:
	movl	wait_s, %eax
	testl	%eax, %eax
	je	.L97
	movl	wait_s, %edx
	movl	%edx, %eax
	sall	$2, %eax
	addl	%edx, %eax
	leal	0(,%eax,4), %edx
	addl	%edx, %eax
	leal	0(,%eax,4), %edx
	addl	%edx, %eax
	sall	$3, %eax
	jmp	.L98
.L97:
	movl	$-1, %eax
.L98:
	subl	$4, %esp
	pushl	%eax
	pushl	$1
	leal	-68(%ebp), %eax
	pushl	%eax
	call	poll
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	cmpl	$0, -16(%ebp)
	jns	.L99
	movl	errno, %eax
	cmpl	$4, %eax
	je	.L100
.L99:
	cmpl	$0, -16(%ebp)
	jne	.L101
	movl	wait_s, %eax
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC22
	call	fail
	addl	$16, %esp
	jmp	.L104
.L101:
	cmpl	$0, -16(%ebp)
	js	.L102
	subl	$8, %esp
	leal	-28(%ebp), %eax
	pushl	%eax
	pushl	-12(%ebp)
	call	tcp_accept
	addl	$16, %esp
	movl	%eax, -20(%ebp)
	cmpl	$0, -20(%ebp)
	jns	.L103
.L102:
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC23
	call	fail
	addl	$16, %esp
	jmp	.L104
.L103:
	subl	$12, %esp
	pushl	-12(%ebp)
	call	close
	addl	$16, %esp
	movl	-24(%ebp), %eax
	xorl	%ebx, %ebx
	movw	%ax, %bx
	movl	-28(%ebp), %eax
	subl	$8, %esp
	leal	-84(%ebp), %edx
	pushl	%edx
	pushl	%eax
	call	ipstr
	addl	$16, %esp
	subl	$4, %esp
	pushl	%ebx
	pushl	%eax
	pushl	$.LC24
	call	say_always
	addl	$16, %esp
	subl	$12, %esp
	pushl	-20(%ebp)
	call	session
	addl	$16, %esp
.L104:
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	cmd_listen, .-cmd_listen
	.type	ports_of, @function
ports_of:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	subl	$8, %esp
	pushl	$45
	pushl	8(%ebp)
	call	strchr
	addl	$16, %esp
	movl	%eax, -12(%ebp)
	cmpl	$0, -12(%ebp)
	jne	.L106
	subl	$12, %esp
	pushl	8(%ebp)
	call	port_of
	addl	$16, %esp
	movl	16(%ebp), %edx
	movl	%eax, (%edx)
	movl	16(%ebp), %eax
	movl	(%eax), %edx
	movl	12(%ebp), %eax
	movl	%edx, (%eax)
	movl	12(%ebp), %eax
	movl	(%eax), %eax
	testl	%eax, %eax
	je	.L107
	movl	$0, %eax
	jmp	.L113
.L107:
	movl	$-1, %eax
	jmp	.L113
.L106:
	movl	-12(%ebp), %eax
	subl	8(%ebp), %eax
	movl	%eax, -16(%ebp)
	cmpl	$7, -16(%ebp)
	jbe	.L110
	movl	$-1, %eax
	jmp	.L113
.L110:
	subl	$4, %esp
	pushl	-16(%ebp)
	pushl	8(%ebp)
	leal	-24(%ebp), %eax
	pushl	%eax
	call	memcpy
	addl	$16, %esp
	leal	-24(%ebp), %edx
	movl	-16(%ebp), %eax
	addl	%edx, %eax
	movb	$0, (%eax)
	subl	$12, %esp
	leal	-24(%ebp), %eax
	pushl	%eax
	call	port_of
	addl	$16, %esp
	movl	12(%ebp), %edx
	movl	%eax, (%edx)
	movl	-12(%ebp), %eax
	incl	%eax
	subl	$12, %esp
	pushl	%eax
	call	port_of
	addl	$16, %esp
	movl	16(%ebp), %edx
	movl	%eax, (%edx)
	movl	12(%ebp), %eax
	movl	(%eax), %eax
	testl	%eax, %eax
	je	.L111
	movl	16(%ebp), %eax
	movl	(%eax), %eax
	testl	%eax, %eax
	je	.L111
	movl	12(%ebp), %eax
	movl	(%eax), %edx
	movl	16(%ebp), %eax
	movl	(%eax), %eax
	cmpl	%eax, %edx
	jg	.L111
	movl	$0, %eax
	jmp	.L113
.L111:
	movl	$-1, %eax
.L113:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	ports_of, .-ports_of
	.section	.rodata
	.align 4
.LC25:
	.string	"nc: %s is no port (1-65535) or range (first-last)\n"
	.align 4
.LC26:
	.string	"nc: %d ports: at most %d at once\n"
.LC27:
	.string	"%s port %d: open\n"
.LC28:
	.string	"closed"
.LC29:
	.string	"%s port %d: %s\n"
	.text
	.type	cmd_scan, @function
cmd_scan:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$56, %esp
	movl	$0, -20(%ebp)
	movl	$0, -24(%ebp)
	movl	$0, -12(%ebp)
	jmp	.L115
.L118:
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	16(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$4, %esp
	leal	-56(%ebp), %edx
	pushl	%edx
	leal	-52(%ebp), %edx
	pushl	%edx
	pushl	%eax
	call	ports_of
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L116
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	16(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %edx
	movl	stderr, %eax
	subl	$4, %esp
	pushl	%edx
	pushl	$.LC25
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	jmp	.L133
.L116:
	movl	-56(%ebp), %edx
	movl	-52(%ebp), %eax
	subl	%eax, %edx
	leal	1(%edx), %eax
	addl	%eax, -20(%ebp)
	incl	-12(%ebp)
.L115:
	movl	-12(%ebp), %eax
	cmpl	12(%ebp), %eax
	jl	.L118
	cmpl	$1000, -20(%ebp)
	jle	.L119
	movl	stderr, %eax
	pushl	$1000
	pushl	-20(%ebp)
	pushl	$.LC26
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	jmp	.L133
.L119:
	subl	$8, %esp
	leal	-32(%ebp), %eax
	pushl	%eax
	pushl	8(%ebp)
	call	resolve
	addl	$16, %esp
	testl	%eax, %eax
	jns	.L120
	movl	errno, %eax
	cmpl	$2, %eax
	je	.L121
	movl	errno, %eax
	cmpl	$22, %eax
	je	.L122
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	jmp	.L124
.L122:
	movl	$.LC13, %eax
	jmp	.L124
.L121:
	movl	$.LC14, %eax
.L124:
	subl	$4, %esp
	pushl	%eax
	pushl	8(%ebp)
	pushl	$.LC15
	call	fail
	addl	$16, %esp
	jmp	.L133
.L120:
	movl	-32(%ebp), %eax
	subl	$8, %esp
	leal	-48(%ebp), %edx
	pushl	%edx
	pushl	%eax
	call	ipstr
	addl	$16, %esp
	movl	$0, -12(%ebp)
	jmp	.L125
.L132:
	movl	-12(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	16(%ebp), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$4, %esp
	leal	-56(%ebp), %edx
	pushl	%edx
	leal	-52(%ebp), %edx
	pushl	%edx
	pushl	%eax
	call	ports_of
	addl	$16, %esp
	movl	-52(%ebp), %eax
	movl	%eax, -16(%ebp)
	jmp	.L126
.L131:
	movl	-16(%ebp), %eax
	xorl	%edx, %edx
	movw	%ax, %dx
	movl	-32(%ebp), %eax
	subl	$8, %esp
	pushl	%edx
	pushl	%eax
	call	tcp_connect
	addl	$16, %esp
	movl	%eax, -28(%ebp)
	cmpl	$0, -28(%ebp)
	js	.L127
	subl	$4, %esp
	pushl	-16(%ebp)
	leal	-48(%ebp), %eax
	pushl	%eax
	pushl	$.LC27
	call	printf
	addl	$16, %esp
	subl	$12, %esp
	pushl	-28(%ebp)
	call	close
	addl	$16, %esp
	jmp	.L128
.L127:
	movl	errno, %eax
	cmpl	$111, %eax
	je	.L129
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	jmp	.L130
.L129:
	movl	$.LC28, %eax
.L130:
	pushl	%eax
	pushl	-16(%ebp)
	leal	-48(%ebp), %eax
	pushl	%eax
	pushl	$.LC29
	call	printf
	addl	$16, %esp
	incl	-24(%ebp)
.L128:
	movl	stdout, %eax
	subl	$12, %esp
	pushl	%eax
	call	fflush
	addl	$16, %esp
	incl	-16(%ebp)
.L126:
	movl	-56(%ebp), %eax
	cmpl	%eax, -16(%ebp)
	jle	.L131
	incl	-12(%ebp)
.L125:
	movl	-12(%ebp), %eax
	cmpl	12(%ebp), %eax
	jl	.L132
	cmpl	$0, -24(%ebp)
	setne	%al
	andl	$255, %eax
.L133:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	cmd_scan, .-cmd_scan
	.section	.rodata
	.align 4
.LC30:
	.string	"nc: -w %s: a time in seconds, 1-86400\n"
.LC31:
	.string	"nc: no option -%c\n"
.LC32:
	.string	"nc: %s is no port (1-65535)\n"
	.text
	.globl	main
	.type	main, @function
main:
	leal	4(%esp), %ecx
	andl	$-16, %esp
	pushl	-4(%ecx)
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%esi
	pushl	%ebx
	pushl	%ecx
	subl	$44, %esp
	movl	%ecx, %ebx
	movl	$1, -28(%ebp)
	movl	$0, -32(%ebp)
	movl	$0, -36(%ebp)
	jmp	.L135
.L149:
	movl	-28(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	incl	%eax
	movl	%eax, -40(%ebp)
	jmp	.L136
.L147:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	cmpb	$118, %al
	jne	.L137
	movl	$1, verbose
	jmp	.L138
.L137:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	cmpb	$99, %al
	jne	.L139
	movl	$1, crlf
	jmp	.L138
.L139:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	cmpb	$108, %al
	jne	.L140
	movl	$1, -32(%ebp)
	jmp	.L138
.L140:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	cmpb	$122, %al
	jne	.L141
	movl	$1, -36(%ebp)
	jmp	.L138
.L141:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	cmpb	$119, %al
	jne	.L142
	movl	-40(%ebp), %eax
	incl	%eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L142
	movl	-28(%ebp), %eax
	incl	%eax
	cmpl	%eax, (%ebx)
	jle	.L142
	incl	-28(%ebp)
	movl	-28(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$4, %esp
	pushl	$10
	leal	-52(%ebp), %edx
	pushl	%edx
	pushl	%eax
	call	strtol
	addl	$16, %esp
	movl	%eax, -44(%ebp)
	movl	-52(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L143
	cmpl	$0, -44(%ebp)
	jle	.L143
	cmpl	$86400, -44(%ebp)
	jle	.L144
.L143:
	movl	-28(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %edx
	movl	stderr, %eax
	subl	$4, %esp
	pushl	%edx
	pushl	$.LC30
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	jmp	.L145
.L144:
	movl	-44(%ebp), %eax
	movl	%eax, wait_s
	jmp	.L146
.L142:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	movsbl	%al, %edx
	movl	stderr, %eax
	subl	$4, %esp
	pushl	%edx
	pushl	$.LC31
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	call	usage
	jmp	.L145
.L138:
	incl	-40(%ebp)
.L136:
	movl	-40(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L147
.L146:
	incl	-28(%ebp)
.L135:
	movl	-28(%ebp), %eax
	cmpl	(%ebx), %eax
	jge	.L148
	movl	-28(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	movb	(%eax), %al
	cmpb	$45, %al
	jne	.L148
	movl	-28(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	incl	%eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L149
.L148:
	cmpl	$0, -32(%ebp)
	je	.L150
	cmpl	$0, -36(%ebp)
	je	.L150
	call	usage
	jmp	.L145
.L150:
	cmpl	$0, -36(%ebp)
	je	.L151
	movl	(%ebx), %eax
	subl	-28(%ebp), %eax
	cmpl	$1, %eax
	jle	.L152
	movl	-28(%ebp), %eax
	incl	%eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	leal	(%edx,%eax), %ecx
	movl	(%ebx), %eax
	subl	-28(%ebp), %eax
	leal	-1(%eax), %edx
	movl	-28(%ebp), %eax
	leal	0(,%eax,4), %esi
	movl	4(%ebx), %eax
	addl	%esi, %eax
	movl	(%eax), %eax
	subl	$4, %esp
	pushl	%ecx
	pushl	%edx
	pushl	%eax
	call	cmd_scan
	addl	$16, %esp
	jmp	.L145
.L152:
	call	usage
	jmp	.L145
.L151:
	cmpl	$0, -32(%ebp)
	je	.L154
	movl	(%ebx), %eax
	subl	-28(%ebp), %eax
	cmpl	$1, %eax
	je	.L155
	call	usage
	jmp	.L145
.L155:
	movl	-28(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$12, %esp
	pushl	%eax
	call	port_of
	addl	$16, %esp
	movl	%eax, -48(%ebp)
	cmpl	$0, -48(%ebp)
	jne	.L156
	movl	-28(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %edx
	movl	stderr, %eax
	subl	$4, %esp
	pushl	%edx
	pushl	$.LC32
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	jmp	.L145
.L156:
	subl	$12, %esp
	pushl	-48(%ebp)
	call	cmd_listen
	addl	$16, %esp
	jmp	.L145
.L154:
	movl	(%ebx), %eax
	subl	-28(%ebp), %eax
	cmpl	$2, %eax
	je	.L157
	call	usage
	jmp	.L145
.L157:
	movl	-28(%ebp), %eax
	incl	%eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$12, %esp
	pushl	%eax
	call	port_of
	addl	$16, %esp
	movl	%eax, -48(%ebp)
	cmpl	$0, -48(%ebp)
	jne	.L158
	movl	-28(%ebp), %eax
	incl	%eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %edx
	movl	stderr, %eax
	subl	$4, %esp
	pushl	%edx
	pushl	$.LC32
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
	jmp	.L145
.L158:
	movl	-28(%ebp), %eax
	leal	0(,%eax,4), %edx
	movl	4(%ebx), %eax
	addl	%edx, %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	-48(%ebp)
	pushl	%eax
	call	cmd_connect
	addl	$16, %esp
.L145:
	leal	-12(%ebp), %esp
	popl	%ecx
	popl	%ebx
	popl	%esi
	popl	%ebp
	leal	-4(%ecx), %esp
	ret
	.size	main, .-main
	.local	piece.2
	.comm	piece.2,8192,32
	.local	in.1
	.comm	in.1,16384,32
	.local	got.0
	.comm	got.0,8192,32
	.ident	"GCC: (Debian 12.2.0-14+deb12u1) 12.2.0"
	.section	.note.GNU-stack,"",@progbits
