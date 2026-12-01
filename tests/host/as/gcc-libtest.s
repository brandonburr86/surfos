	.file	"libtest.c"
	.text
	.type	grid_add, @function
grid_add:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$36, %esp
	movl	8(%ebp), %eax
	movl	%eax, -32(%ebp)
	movl	12(%ebp), %eax
	movl	%eax, -28(%ebp)
	movl	16(%ebp), %eax
	movl	%eax, -40(%ebp)
	movl	20(%ebp), %eax
	movl	%eax, -36(%ebp)
	fldl	-40(%ebp)
	fstpl	-16(%ebp)
	movl	-16(%ebp), %eax
	movl	-12(%ebp), %edx
	addl	%eax, %eax
	adcl	%edx, %edx
	movl	$0, %ebx
	movl	$-2097152, %ecx
	cmpl	%eax, %ebx
	sbbl	%edx, %ecx
	jnc	.L2
	movl	$0, -16(%ebp)
	movl	$2146959360, -12(%ebp)
.L2:
	movl	-16(%ebp), %eax
	movl	-12(%ebp), %edx
	xorl	-32(%ebp), %eax
	xorl	-28(%ebp), %edx
	imull	$435, %edx, %ebx
	imull	$256, %eax, %ecx
	addl	%ebx, %ecx
	movl	$435, %ebx
	mull	%ebx
	addl	%edx, %ecx
	movl	%ecx, %edx
	addl	$36, %esp
	popl	%ebx
	popl	%ebp
	ret
	.size	grid_add, .-grid_add
	.type	libm_grid, @function
libm_grid:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$52, %esp
	movl	$-2078137563, -16(%ebp)
	movl	$-873292572, -12(%ebp)
	movl	$0, -20(%ebp)
	jmp	.L5
.L8:
	movl	-20(%ebp), %eax
	movl	seeds.2+4(,%eax,8), %edx
	movl	seeds.2(,%eax,8), %eax
	movl	%eax, -32(%ebp)
	movl	%edx, -28(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	sin
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	cos
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	tan
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	asin
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	acos
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	atan
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	sinh
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	cosh
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	tanh
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	exp
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	log
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	log2
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	log10
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	sqrt
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	cbrt
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	floor
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	ceil
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	round
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	trunc
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	fabs
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$4, %esp
	leal	-56(%ebp), %eax
	pushl	%eax
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	modf
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-56(%ebp)
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	subl	$4, %esp
	leal	-44(%ebp), %eax
	pushl	%eax
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	frexp
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	movl	-20(%ebp), %eax
	subl	$10, %eax
	fldl	-32(%ebp)
	subl	$4, %esp
	pushl	%eax
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	ldexp
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	movl	-44(%ebp), %eax
	movl	$0, %edx
	xorl	-16(%ebp), %eax
	xorl	-12(%ebp), %edx
	imull	$435, %edx, %ebx
	imull	$256, %eax, %ecx
	addl	%ebx, %ecx
	movl	$435, %ebx
	mull	%ebx
	addl	%edx, %ecx
	movl	%ecx, %edx
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	movl	$0, -24(%ebp)
	jmp	.L6
.L7:
	movl	-24(%ebp), %eax
	movl	seeds.2+4(,%eax,8), %edx
	movl	seeds.2(,%eax,8), %eax
	movl	%eax, -40(%ebp)
	movl	%edx, -36(%ebp)
	fldl	-32(%ebp)
	fldl	-40(%ebp)
	leal	-8(%esp), %esp
	fstpl	(%esp)
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	pow
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	fldl	-40(%ebp)
	leal	-8(%esp), %esp
	fstpl	(%esp)
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	atan2
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	fldl	-40(%ebp)
	leal	-8(%esp), %esp
	fstpl	(%esp)
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	hypot
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	fldl	-32(%ebp)
	fldl	-40(%ebp)
	leal	-8(%esp), %esp
	fstpl	(%esp)
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	fmod
	addl	$16, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	call	grid_add
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	incl	-24(%ebp)
.L6:
	cmpl	$19, -24(%ebp)
	jbe	.L7
	incl	-20(%ebp)
.L5:
	cmpl	$19, -20(%ebp)
	jbe	.L8
	movl	-16(%ebp), %eax
	movl	-12(%ebp), %edx
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	libm_grid, .-libm_grid
	.local	bad
	.comm	bad,4,4
	.section	.rodata
.LC14:
	.string	"libtest: failed: %s\n"
	.text
	.type	check, @function
check:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	cmpl	$0, 8(%ebp)
	jne	.L13
	movl	$1, bad
	subl	$8, %esp
	pushl	12(%ebp)
	pushl	$.LC14
	call	printf
	addl	$16, %esp
	jmp	.L10
.L13:
	nop
.L10:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	check, .-check
	.section	.rodata
.LC15:
	.string	"LIBTEST %s FAIL\n"
.LC16:
	.string	"LIBTEST %s PASS\n"
	.text
	.type	finish, @function
finish:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	movl	bad, %eax
	testl	%eax, %eax
	je	.L15
	subl	$8, %esp
	pushl	8(%ebp)
	pushl	$.LC15
	call	printf
	addl	$16, %esp
	movl	$1, %eax
	jmp	.L16
.L15:
	subl	$8, %esp
	pushl	8(%ebp)
	pushl	$.LC16
	call	printf
	addl	$16, %esp
	movl	$0, %eax
.L16:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	finish, .-finish
	.type	finds, @function
finds:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$104, %esp
	subl	$4, %esp
	pushl	12(%ebp)
	pushl	8(%ebp)
	leal	-24(%ebp), %eax
	pushl	%eax
	call	regcomp
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	cmpl	$0, -16(%ebp)
	je	.L18
	movl	$0, %eax
	jmp	.L25
.L18:
	subl	$12, %esp
	pushl	$0
	leal	-104(%ebp), %eax
	pushl	%eax
	pushl	$10
	pushl	16(%ebp)
	leal	-24(%ebp), %eax
	pushl	%eax
	call	regexec
	addl	$32, %esp
	movl	%eax, -16(%ebp)
	cmpl	$0, 20(%ebp)
	jns	.L20
	cmpl	$1, -16(%ebp)
	sete	%al
	andl	$255, %eax
	movl	%eax, -12(%ebp)
	jmp	.L21
.L20:
	cmpl	$0, -16(%ebp)
	jne	.L22
	movl	-104(%ebp), %eax
	cmpl	%eax, 20(%ebp)
	jne	.L22
	movl	-100(%ebp), %eax
	cmpl	%eax, 24(%ebp)
	jne	.L22
	cmpl	$0, 28(%ebp)
	je	.L23
	movl	28(%ebp), %eax
	movl	-104(%ebp,%eax,8), %eax
	cmpl	%eax, 32(%ebp)
	jne	.L22
	movl	28(%ebp), %eax
	movl	-100(%ebp,%eax,8), %eax
	cmpl	%eax, 36(%ebp)
	jne	.L22
.L23:
	movl	$1, %eax
	jmp	.L24
.L22:
	movl	$0, %eax
.L24:
	movl	%eax, -12(%ebp)
.L21:
	subl	$12, %esp
	leal	-24(%ebp), %eax
	pushl	%eax
	call	regfree
	addl	$16, %esp
	movl	-12(%ebp), %eax
.L25:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	finds, .-finds
	.section	.rodata
.LC17:
	.string	"say hello"
.LC18:
	.string	"hello"
.LC19:
	.string	"a plain word"
.LC20:
	.string	"xabcd"
.LC21:
	.string	"a|ab|abc"
	.align 4
.LC22:
	.string	"the longest of the alternatives"
.LC23:
	.string	"abcd"
.LC24:
	.string	"(a|ab)(c|bcd)(d*)"
	.align 4
.LC25:
	.string	"a subexpression takes the longest it can"
.LC26:
	.string	"x foo y bar"
.LC27:
	.string	"\\(foo\\).*\\(bar\\)"
.LC28:
	.string	"basic syntax"
.LC29:
	.string	"ab123c"
.LC30:
	.string	"[[:digit:]]+"
.LC31:
	.string	"a class"
.LC32:
	.string	"caaaa"
.LC33:
	.string	"a{2,3}"
.LC34:
	.string	"an interval"
.LC35:
	.string	"\342\202\254"
.LC36:
	.string	"^.$"
.LC37:
	.string	"a UTF-8 character is one"
.LC38:
	.string	"abccd"
.LC39:
	.string	"\\(.\\)\\1"
.LC40:
	.string	"a back-reference"
.LC41:
	.string	"HELLO"
.LC42:
	.string	"case"
.LC43:
	.string	"abc"
.LC44:
	.string	"x"
.LC45:
	.string	"no match"
.LC46:
	.string	"a("
.LC47:
	.string	"an error"
	.align 4
.LC48:
	.string	"( without its ) or ) without its ("
.LC49:
	.string	"its message"
.LC50:
	.string	"(x+x+)+y"
.LC51:
	.string	"no catastrophe"
.LC52:
	.string	"regex"
	.text
	.type	mode_regex, @function
mode_regex:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$88, %esp
	pushl	$0
	pushl	$0
	pushl	$0
	pushl	$9
	pushl	$4
	pushl	$.LC17
	pushl	$0
	pushl	$.LC18
	call	finds
	addl	$32, %esp
	subl	$8, %esp
	pushl	$.LC19
	pushl	%eax
	call	check
	addl	$16, %esp
	pushl	$0
	pushl	$0
	pushl	$0
	pushl	$4
	pushl	$1
	pushl	$.LC20
	pushl	$1
	pushl	$.LC21
	call	finds
	addl	$32, %esp
	subl	$8, %esp
	pushl	$.LC22
	pushl	%eax
	call	check
	addl	$16, %esp
	pushl	$2
	pushl	$0
	pushl	$1
	pushl	$4
	pushl	$0
	pushl	$.LC23
	pushl	$1
	pushl	$.LC24
	call	finds
	addl	$32, %esp
	subl	$8, %esp
	pushl	$.LC25
	pushl	%eax
	call	check
	addl	$16, %esp
	pushl	$11
	pushl	$8
	pushl	$2
	pushl	$11
	pushl	$2
	pushl	$.LC26
	pushl	$0
	pushl	$.LC27
	call	finds
	addl	$32, %esp
	subl	$8, %esp
	pushl	$.LC28
	pushl	%eax
	call	check
	addl	$16, %esp
	pushl	$0
	pushl	$0
	pushl	$0
	pushl	$5
	pushl	$2
	pushl	$.LC29
	pushl	$1
	pushl	$.LC30
	call	finds
	addl	$32, %esp
	subl	$8, %esp
	pushl	$.LC31
	pushl	%eax
	call	check
	addl	$16, %esp
	pushl	$0
	pushl	$0
	pushl	$0
	pushl	$4
	pushl	$1
	pushl	$.LC32
	pushl	$1
	pushl	$.LC33
	call	finds
	addl	$32, %esp
	subl	$8, %esp
	pushl	$.LC34
	pushl	%eax
	call	check
	addl	$16, %esp
	pushl	$0
	pushl	$0
	pushl	$0
	pushl	$3
	pushl	$0
	pushl	$.LC35
	pushl	$1
	pushl	$.LC36
	call	finds
	addl	$32, %esp
	subl	$8, %esp
	pushl	$.LC37
	pushl	%eax
	call	check
	addl	$16, %esp
	pushl	$3
	pushl	$2
	pushl	$1
	pushl	$4
	pushl	$2
	pushl	$.LC38
	pushl	$0
	pushl	$.LC39
	call	finds
	addl	$32, %esp
	subl	$8, %esp
	pushl	$.LC40
	pushl	%eax
	call	check
	addl	$16, %esp
	pushl	$0
	pushl	$0
	pushl	$0
	pushl	$5
	pushl	$0
	pushl	$.LC18
	pushl	$2
	pushl	$.LC41
	call	finds
	addl	$32, %esp
	subl	$8, %esp
	pushl	$.LC42
	pushl	%eax
	call	check
	addl	$16, %esp
	pushl	$0
	pushl	$0
	pushl	$0
	pushl	$0
	pushl	$-1
	pushl	$.LC43
	pushl	$0
	pushl	$.LC44
	call	finds
	addl	$32, %esp
	subl	$8, %esp
	pushl	$.LC45
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$4, %esp
	pushl	$1
	pushl	$.LC46
	leal	-20(%ebp), %eax
	pushl	%eax
	call	regcomp
	addl	$16, %esp
	movl	%eax, -12(%ebp)
	cmpl	$8, -12(%ebp)
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC47
	pushl	%eax
	call	check
	addl	$16, %esp
	pushl	$64
	leal	-84(%ebp), %eax
	pushl	%eax
	leal	-20(%ebp), %eax
	pushl	%eax
	pushl	-12(%ebp)
	call	regerror
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC48
	leal	-84(%ebp), %eax
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC49
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$4, %esp
	pushl	$4000
	pushl	$120
	pushl	$text.1
	call	memset
	addl	$16, %esp
	pushl	$0
	pushl	$0
	pushl	$0
	pushl	$0
	pushl	$-1
	pushl	$text.1
	pushl	$1
	pushl	$.LC50
	call	finds
	addl	$32, %esp
	subl	$8, %esp
	pushl	$.LC51
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC52
	call	finish
	addl	$16, %esp
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	mode_regex, .-mode_regex
	.type	same_bits, @function
same_bits:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$32, %esp
	movl	8(%ebp), %eax
	movl	%eax, -24(%ebp)
	movl	12(%ebp), %eax
	movl	%eax, -20(%ebp)
	movl	16(%ebp), %eax
	movl	%eax, -32(%ebp)
	movl	20(%ebp), %eax
	movl	%eax, -28(%ebp)
	fldl	-24(%ebp)
	fstpl	-8(%ebp)
	movl	-8(%ebp), %eax
	movl	-4(%ebp), %edx
	xorl	-32(%ebp), %eax
	xorl	-28(%ebp), %edx
	orl	%edx, %eax
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	same_bits, .-same_bits
	.section	.rodata
.LC55:
	.string	"0.1"
.LC56:
	.string	"1e23"
.LC57:
	.string	"2.2250738585072011e-308"
.LC58:
	.string	"a subnormal"
.LC59:
	.string	"5e-324"
.LC60:
	.string	"the smallest number"
.LC61:
	.string	"1.7976931348623157e308"
.LC62:
	.string	"the largest"
.LC63:
	.string	"0x1.8p1"
.LC64:
	.string	"hexadecimal"
.LC65:
	.string	"-inf"
.LC66:
	.string	"inf"
.LC67:
	.string	"nan"
.LC68:
	.string	"2.5 and more"
.LC69:
	.string	"atof"
.LC70:
	.string	"1e999"
.LC71:
	.string	"overflow"
.LC72:
	.string	"12abc"
.LC74:
	.string	"where it stops"
.LC75:
	.string	"%f %lf %7s"
.LC76:
	.string	"1.5 2.25 x"
.LC79:
	.string	"sscanf"
.LC80:
	.string	"%lg"
.LC81:
	.string	"1e2"
.LC83:
	.string	"sscanf's %lg"
.LC84:
	.string	"numbers"
	.text
	.type	mode_numbers, @function
mode_numbers:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$56, %esp
	fldz
	fstpl	-24(%ebp)
	fldz
	fstpl	-32(%ebp)
	fldz
	fstps	-36(%ebp)
	subl	$8, %esp
	pushl	$0
	pushl	$.LC55
	call	strtod
	addl	$16, %esp
	pushl	$1069128089
	pushl	$-1717986918
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	same_bits
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC55
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	$0
	pushl	$.LC56
	call	strtod
	addl	$16, %esp
	pushl	$1152724226
	pushl	$-941536522
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	same_bits
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC56
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	$0
	pushl	$.LC57
	call	strtod
	addl	$16, %esp
	pushl	$1048575
	pushl	$-1
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	same_bits
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC58
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	$0
	pushl	$.LC59
	call	strtod
	addl	$16, %esp
	pushl	$0
	pushl	$1
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	same_bits
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC60
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	$0
	pushl	$.LC61
	call	strtod
	addl	$16, %esp
	pushl	$2146435071
	pushl	$-1
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	same_bits
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC62
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	$0
	pushl	$.LC63
	call	strtod
	addl	$16, %esp
	pushl	$1074266112
	pushl	$0
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	same_bits
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC64
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	$0
	pushl	$.LC65
	call	strtod
	addl	$16, %esp
	pushl	$-1048576
	pushl	$0
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	same_bits
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC66
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	$0
	pushl	$.LC67
	call	strtod
	addl	$16, %esp
	fucomp	%st(0)
	fnstsw	%ax
	testb	$4, %ah
	setne	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC67
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC68
	call	atof
	addl	$16, %esp
	pushl	$1074003968
	pushl	$0
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	same_bits
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC69
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	$0, errno
	subl	$8, %esp
	pushl	$0
	pushl	$.LC70
	call	strtod
	addl	$16, %esp
	pushl	$2146435072
	pushl	$0
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	same_bits
	addl	$16, %esp
	testl	%eax, %eax
	je	.L31
	movl	errno, %eax
	cmpl	$34, %eax
	jne	.L31
	movl	$1, %eax
	jmp	.L32
.L31:
	movl	$0, %eax
.L32:
	subl	$8, %esp
	pushl	$.LC71
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	leal	-12(%ebp), %eax
	pushl	%eax
	pushl	$.LC72
	call	strtod
	addl	$16, %esp
	fldl	.LC73
	fxch	%st(1)
	fucompp
	fnstsw	%ax
	andb	$69, %ah
	xorb	$64, %ah
	jne	.L33
	movl	-12(%ebp), %eax
	subl	$8, %esp
	pushl	$.LC43
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L33
	movl	$1, %eax
	jmp	.L34
.L33:
	movl	$0, %eax
.L34:
	subl	$8, %esp
	pushl	$.LC74
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	leal	-44(%ebp), %eax
	pushl	%eax
	leal	-24(%ebp), %eax
	pushl	%eax
	leal	-36(%ebp), %eax
	pushl	%eax
	pushl	$.LC75
	pushl	$.LC76
	call	sscanf
	addl	$32, %esp
	cmpl	$3, %eax
	jne	.L35
	flds	.LC77
	flds	-36(%ebp)
	fucompp
	fnstsw	%ax
	andb	$69, %ah
	xorb	$64, %ah
	jne	.L35
	fldl	.LC78
	fldl	-24(%ebp)
	fucompp
	fnstsw	%ax
	andb	$69, %ah
	xorb	$64, %ah
	jne	.L35
	subl	$8, %esp
	pushl	$.LC44
	leal	-44(%ebp), %eax
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L35
	movl	$1, %eax
	jmp	.L36
.L35:
	movl	$0, %eax
.L36:
	subl	$8, %esp
	pushl	$.LC79
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$4, %esp
	leal	-32(%ebp), %eax
	pushl	%eax
	pushl	$.LC80
	pushl	$.LC81
	call	sscanf
	addl	$16, %esp
	cmpl	$1, %eax
	jne	.L37
	fldl	.LC82
	fldl	-32(%ebp)
	fucompp
	fnstsw	%ax
	andb	$69, %ah
	xorb	$64, %ah
	jne	.L37
	movl	$1, %eax
	jmp	.L38
.L37:
	movl	$0, %eax
.L38:
	subl	$8, %esp
	pushl	$.LC83
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC84
	call	finish
	addl	$16, %esp
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	mode_numbers, .-mode_numbers
	.section	.rodata
	.align 4
.LC85:
	.string	"libtest: the fingerprint is 0x%llX, the host's 0x%llX\n"
.LC86:
	.string	"the fingerprint"
.LC87:
	.string	"the macros"
.LC88:
	.string	"the constants"
.LC98:
	.string	"a few values"
.LC99:
	.string	"math"
	.text
	.type	mode_math, @function
mode_math:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$40, %esp
	call	libm_grid
	movl	%eax, -16(%ebp)
	movl	%edx, -12(%ebp)
	movl	-16(%ebp), %eax
	movl	-12(%ebp), %edx
	xorl	$1418169329, %eax
	xorl	$-1040734367, %edx
	orl	%edx, %eax
	testl	%eax, %eax
	je	.L41
	subl	$12, %esp
	pushl	$-1040734367
	pushl	$1418169329
	pushl	-12(%ebp)
	pushl	-16(%ebp)
	pushl	$.LC85
	call	printf
	addl	$32, %esp
.L41:
	movl	-16(%ebp), %eax
	movl	-12(%ebp), %edx
	xorl	$1418169329, %eax
	xorl	$-1040734367, %edx
	orl	%edx, %eax
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC86
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC87
	pushl	$1
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC88
	pushl	$1
	call	check
	addl	$16, %esp
	subl	$8, %esp
	fldl	.LC89
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	sin
	addl	$16, %esp
	fldl	.LC90
	fsubrp	%st, %st(1)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	fabs
	addl	$16, %esp
	fldl	.LC91
	fcompp
	fnstsw	%ax
	testb	$69, %ah
	jne	.L42
	fldl	.LC92
	leal	-8(%esp), %esp
	fstpl	(%esp)
	fldl	.LC93
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	pow
	addl	$16, %esp
	fldl	.LC94
	fxch	%st(1)
	fucompp
	fnstsw	%ax
	andb	$69, %ah
	xorb	$64, %ah
	jne	.L42
	subl	$8, %esp
	fldl	.LC93
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	sqrt
	addl	$16, %esp
	fstpl	-32(%ebp)
	subl	$8, %esp
	fldl	.LC93
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	sqrt
	addl	$16, %esp
	fmull	-32(%ebp)
	fcompl	.LC95
	fnstsw	%ax
	testb	$69, %ah
	jne	.L42
	subl	$8, %esp
	fldl	.LC96
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	floor
	addl	$16, %esp
	fldl	.LC97
	fxch	%st(1)
	fucompp
	fnstsw	%ax
	andb	$69, %ah
	xorb	$64, %ah
	jne	.L42
	movl	$1, %eax
	jmp	.L45
.L42:
	movl	$0, %eax
.L45:
	subl	$8, %esp
	pushl	$.LC98
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC99
	call	finish
	addl	$16, %esp
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	mode_math, .-mode_math
	.section	.rodata
.LC101:
	.string	"abc:"
.LC102:
	.string	"abc?"
.LC103:
	.string	"the letters"
.LC3:
	.string	"value"
.LC104:
	.string	"the argument"
.LC105:
	.string	"the unknown one"
.LC106:
	.string	"where it stopped"
.LC107:
	.string	"getopt"
.LC0:
	.string	"prog"
.LC1:
	.string	"-ab"
.LC2:
	.string	"-c"
.LC4:
	.string	"-x"
.LC5:
	.string	"--"
.LC6:
	.string	"-a"
.LC7:
	.string	"file"
	.align 32
.LC100:
	.long	.LC0
	.long	.LC1
	.long	.LC2
	.long	.LC3
	.long	.LC4
	.long	.LC5
	.long	.LC6
	.long	.LC7
	.long	0
	.text
	.type	mode_getopt, @function
mode_getopt:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%edi
	pushl	%esi
	pushl	%ebx
	subl	$76, %esp
	leal	-72(%ebp), %eax
	movl	$.LC100, %ebx
	movl	$9, %edx
	movl	%eax, %edi
	movl	%ebx, %esi
	movl	%edx, %ecx
	rep movsl
	movl	$0, -28(%ebp)
	movl	$0, -32(%ebp)
	movl	$0, opterr
	movl	$1, optind
	jmp	.L50
.L51:
	movl	-28(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -28(%ebp)
	movl	-36(%ebp), %edx
	movb	%dl, -80(%ebp,%eax)
	cmpl	$99, -36(%ebp)
	jne	.L50
	movl	optarg, %eax
	movl	%eax, -32(%ebp)
.L50:
	subl	$4, %esp
	pushl	$.LC101
	leal	-72(%ebp), %eax
	pushl	%eax
	pushl	$8
	call	getopt
	addl	$16, %esp
	movl	%eax, -36(%ebp)
	cmpl	$-1, -36(%ebp)
	jne	.L51
	leal	-80(%ebp), %edx
	movl	-28(%ebp), %eax
	addl	%edx, %eax
	movb	$0, (%eax)
	subl	$8, %esp
	pushl	$.LC102
	leal	-80(%ebp), %eax
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC103
	pushl	%eax
	call	check
	addl	$16, %esp
	cmpl	$0, -32(%ebp)
	je	.L52
	subl	$8, %esp
	pushl	$.LC3
	pushl	-32(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L52
	movl	$1, %eax
	jmp	.L53
.L52:
	movl	$0, %eax
.L53:
	subl	$8, %esp
	pushl	$.LC104
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	optopt, %eax
	cmpl	$120, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC105
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	optind, %eax
	cmpl	$6, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC106
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC107
	call	finish
	addl	$16, %esp
	leal	-12(%ebp), %esp
	popl	%ebx
	popl	%esi
	popl	%edi
	popl	%ebp
	ret
	.size	mode_getopt, .-mode_getopt
	.section	.rodata
.LC108:
	.string	"there is a shell"
.LC109:
	.string	"exit 7"
.LC110:
	.string	"an exit status"
.LC111:
	.string	"true"
.LC112:
	.string	"success"
.LC113:
	.string	"nosuchcommand 2> /dev/null"
.LC114:
	.string	"a command that is nowhere"
.LC115:
	.string	"seq 3 | grep -c 2 > /dev/null"
.LC116:
	.string	"a pipeline"
.LC117:
	.string	"uptime > /dev/null"
.LC118:
	.string	"a kernel command"
.LC119:
	.string	"seen by a child"
.LC120:
	.string	"LIBTEST_WORD"
.LC121:
	.string	"echo $LIBTEST_WORD"
.LC122:
	.string	"the environment"
.LC123:
	.string	"; exit 9"
.LC124:
	.string	"a long command"
.LC125:
	.string	"exit 5"
.LC126:
	.string	"a command too long"
.LC127:
	.string	"system"
	.text
	.type	mode_system, @function
mode_system:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	subl	$12, %esp
	pushl	$10000
	call	malloc
	addl	$16, %esp
	movl	%eax, -12(%ebp)
	subl	$12, %esp
	pushl	$0
	call	system
	addl	$16, %esp
	cmpl	$1, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC108
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC109
	call	system
	addl	$16, %esp
	cmpl	$7, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC110
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC111
	call	system
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC112
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC113
	call	system
	addl	$16, %esp
	cmpl	$127, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC114
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC115
	call	system
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC116
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC117
	call	system
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC118
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$4, %esp
	pushl	$1
	pushl	$.LC119
	pushl	$.LC120
	call	setenv
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC121
	call	system
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC122
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC111
	pushl	-12(%ebp)
	call	strcpy
	addl	$16, %esp
	movl	-12(%ebp), %eax
	addl	$4, %eax
	subl	$4, %esp
	pushl	$400
	pushl	$32
	pushl	%eax
	call	memset
	addl	$16, %esp
	movl	-12(%ebp), %eax
	addl	$404, %eax
	subl	$8, %esp
	pushl	$.LC123
	pushl	%eax
	call	strcpy
	addl	$16, %esp
	subl	$12, %esp
	pushl	-12(%ebp)
	call	system
	addl	$16, %esp
	cmpl	$9, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC124
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$4, %esp
	pushl	$9000
	pushl	$32
	pushl	-12(%ebp)
	call	memset
	addl	$16, %esp
	movl	-12(%ebp), %eax
	addl	$9000, %eax
	subl	$8, %esp
	pushl	$.LC125
	pushl	%eax
	call	strcpy
	addl	$16, %esp
	movl	$0, errno
	subl	$12, %esp
	pushl	-12(%ebp)
	call	system
	addl	$16, %esp
	cmpl	$-1, %eax
	jne	.L56
	movl	errno, %eax
	cmpl	$7, %eax
	jne	.L56
	movl	$1, %eax
	jmp	.L57
.L56:
	movl	$0, %eax
.L57:
	subl	$8, %esp
	pushl	$.LC126
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	-12(%ebp)
	call	free
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC127
	call	finish
	addl	$16, %esp
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	mode_system, .-mode_system
	.section	.rodata
.LC128:
	.string	"r"
.LC129:
	.string	"seq 1 1000"
.LC130:
	.string	"popen"
.LC131:
	.string	"what it read"
.LC132:
	.string	"pclose"
.LC133:
	.string	"exit 3"
.LC134:
	.string	"nothing to read"
.LC135:
	.string	"pclose's status"
.LC136:
	.string	"w"
	.align 4
.LC137:
	.string	"tr a-z A-Z > /hda1/LIBTEST.TXT"
.LC138:
	.string	"popen for writing"
.LC139:
	.string	"hello\n"
.LC140:
	.string	"its pclose"
.LC141:
	.string	"/hda1/LIBTEST.TXT"
.LC142:
	.string	"HELLO\n"
.LC143:
	.string	"what the command wrote"
.LC144:
	.string	"seq 1 100"
.LC145:
	.string	"seq 101 200"
.LC146:
	.string	"two at once"
.LC147:
	.string	"the first's line"
.LC148:
	.string	"the second's line"
.LC149:
	.string	"both whole"
.LC150:
	.string	"both ends"
.LC152:
	.string	"/initrd/bin/seq"
.LC153:
	.string	"a command on a pty"
.LC154:
	.string	"a stream on the pty"
.LC155:
	.string	"the pty's first line"
.LC156:
	.string	"the pty's next line"
.LC157:
	.string	"seq 1 100000"
.LC158:
	.string	"a first line"
	.align 4
.LC159:
	.string	"the end of a command nobody reads"
.LC160:
	.string	"a stream popen did not make"
.LC161:
	.string	"no stream at all"
.LC162:
	.string	"1\n"
.LC163:
	.string	"the first line"
	.align 4
.LC164:
	.string	"setvbuf refused with input in the buffer"
.LC165:
	.string	"2\n"
.LC166:
	.string	"the next line"
.LC167:
	.string	"the end of it"
.LC168:
	.string	"a bad mode"
.LC169:
	.string	"a pipe"
.LC170:
	.string	"a stream on it"
.LC171:
	.string	"ab"
.LC172:
	.string	"the pipe's two bytes"
	.align 4
.LC173:
	.string	"setvbuf with the buffer drained"
.LC174:
	.string	"cd"
.LC175:
	.string	"the bytes after setvbuf"
	.align 4
.LC176:
	.string	"setvbuf refused with a byte pushed back"
.LC177:
	.string	"the byte pushed back"
.LC178:
	.string	"e"
.LC179:
	.string	"and the pipe again"
.LC180:
	.string	"fflush and setvbuf, drained"
.LC181:
	.string	"f"
.LC182:
	.string	"and with a buffer once more"
	.align 4
.LC183:
	.string	"setvbuf to 4 bytes after 200 read"
.LC184:
	.string	"ungetc then"
	.align 4
.LC185:
	.string	"nothing written past the 4 bytes"
.LC186:
	.string	"yz"
	.align 4
.LC187:
	.string	"the byte pushed back, then the pipe"
.LC188:
	.string	"again and again"
.LC9:
	.string	"seq"
.LC10:
	.string	"1"
.LC11:
	.string	"50"
	.align 4
.LC151:
	.long	.LC9
	.long	.LC10
	.long	.LC11
	.long	0
	.text
	.type	mode_popen, @function
mode_popen:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%edi
	pushl	%esi
	pushl	%ebx
	subl	$348, %esp
	movl	$0, -28(%ebp)
	subl	$8, %esp
	pushl	$.LC128
	pushl	$.LC129
	call	popen
	addl	$16, %esp
	movl	%eax, -44(%ebp)
	cmpl	$0, -44(%ebp)
	setne	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC130
	pushl	%eax
	call	check
	addl	$16, %esp
	cmpl	$0, -44(%ebp)
	je	.L60
	jmp	.L61
.L62:
	subl	$12, %esp
	leal	-120(%ebp), %eax
	pushl	%eax
	call	atol
	addl	$16, %esp
	addl	%eax, -28(%ebp)
.L61:
	subl	$4, %esp
	pushl	-44(%ebp)
	pushl	$64
	leal	-120(%ebp), %eax
	pushl	%eax
	call	fgets
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L62
	cmpl	$500500, -28(%ebp)
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC131
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	-44(%ebp)
	call	pclose
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC132
	pushl	%eax
	call	check
	addl	$16, %esp
.L60:
	subl	$8, %esp
	pushl	$.LC128
	pushl	$.LC133
	call	popen
	addl	$16, %esp
	movl	%eax, -44(%ebp)
	cmpl	$0, -44(%ebp)
	je	.L63
	subl	$4, %esp
	pushl	-44(%ebp)
	pushl	$64
	leal	-120(%ebp), %eax
	pushl	%eax
	call	fgets
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L63
	movl	$1, %eax
	jmp	.L64
.L63:
	movl	$0, %eax
.L64:
	subl	$8, %esp
	pushl	$.LC134
	pushl	%eax
	call	check
	addl	$16, %esp
	cmpl	$0, -44(%ebp)
	je	.L65
	subl	$12, %esp
	pushl	-44(%ebp)
	call	pclose
	addl	$16, %esp
	cmpl	$3, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC135
	pushl	%eax
	call	check
	addl	$16, %esp
.L65:
	subl	$8, %esp
	pushl	$.LC136
	pushl	$.LC137
	call	popen
	addl	$16, %esp
	movl	%eax, -44(%ebp)
	cmpl	$0, -44(%ebp)
	setne	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC138
	pushl	%eax
	call	check
	addl	$16, %esp
	cmpl	$0, -44(%ebp)
	je	.L66
	subl	$8, %esp
	pushl	-44(%ebp)
	pushl	$.LC139
	call	fputs
	addl	$16, %esp
	subl	$12, %esp
	pushl	-44(%ebp)
	call	pclose
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC140
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC128
	pushl	$.LC141
	call	fopen
	addl	$16, %esp
	movl	%eax, -48(%ebp)
	cmpl	$0, -48(%ebp)
	je	.L67
	subl	$4, %esp
	pushl	-48(%ebp)
	pushl	$64
	leal	-120(%ebp), %eax
	pushl	%eax
	call	fgets
	addl	$16, %esp
	testl	%eax, %eax
	je	.L67
	subl	$8, %esp
	pushl	$.LC142
	leal	-120(%ebp), %eax
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L67
	movl	$1, %eax
	jmp	.L68
.L67:
	movl	$0, %eax
.L68:
	subl	$8, %esp
	pushl	$.LC143
	pushl	%eax
	call	check
	addl	$16, %esp
	cmpl	$0, -48(%ebp)
	je	.L69
	subl	$12, %esp
	pushl	-48(%ebp)
	call	fclose
	addl	$16, %esp
.L69:
	subl	$12, %esp
	pushl	$.LC141
	call	remove
	addl	$16, %esp
.L66:
	subl	$8, %esp
	pushl	$.LC128
	pushl	$.LC144
	call	popen
	addl	$16, %esp
	movl	%eax, -44(%ebp)
	subl	$8, %esp
	pushl	$.LC128
	pushl	$.LC145
	call	popen
	addl	$16, %esp
	movl	%eax, -48(%ebp)
	cmpl	$0, -44(%ebp)
	je	.L70
	cmpl	$0, -48(%ebp)
	je	.L70
	movl	$1, %eax
	jmp	.L71
.L70:
	movl	$0, %eax
.L71:
	subl	$8, %esp
	pushl	$.LC146
	pushl	%eax
	call	check
	addl	$16, %esp
	cmpl	$0, -44(%ebp)
	je	.L72
	cmpl	$0, -48(%ebp)
	je	.L72
	movl	$0, -28(%ebp)
	movl	$0, -32(%ebp)
	jmp	.L73
.L74:
	subl	$4, %esp
	pushl	-44(%ebp)
	pushl	$64
	leal	-120(%ebp), %eax
	pushl	%eax
	call	fgets
	addl	$16, %esp
	testl	%eax, %eax
	setne	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC147
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	leal	-120(%ebp), %eax
	pushl	%eax
	call	atol
	addl	$16, %esp
	addl	%eax, -28(%ebp)
	subl	$12, %esp
	pushl	$0
	call	fflush
	addl	$16, %esp
	subl	$4, %esp
	pushl	-48(%ebp)
	pushl	$64
	leal	-120(%ebp), %eax
	pushl	%eax
	call	fgets
	addl	$16, %esp
	testl	%eax, %eax
	setne	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC148
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	leal	-120(%ebp), %eax
	pushl	%eax
	call	atol
	addl	$16, %esp
	addl	%eax, -28(%ebp)
	incl	-32(%ebp)
.L73:
	cmpl	$99, -32(%ebp)
	jle	.L74
	cmpl	$20100, -28(%ebp)
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC149
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	-48(%ebp)
	call	pclose
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L75
	subl	$12, %esp
	pushl	-44(%ebp)
	call	pclose
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L75
	movl	$1, %eax
	jmp	.L76
.L75:
	movl	$0, %eax
.L76:
	subl	$8, %esp
	pushl	$.LC150
	pushl	%eax
	call	check
	addl	$16, %esp
.L72:
	leal	-136(%ebp), %eax
	movl	$.LC151, %ebx
	movl	$4, %edx
	movl	%eax, %edi
	movl	%ebx, %esi
	movl	%edx, %ecx
	rep movsl
	call	openpty
	movl	%eax, -52(%ebp)
	cmpl	$0, -52(%ebp)
	js	.L77
	subl	$4, %esp
	pushl	-52(%ebp)
	leal	-136(%ebp), %eax
	pushl	%eax
	pushl	$.LC152
	call	spawnpty
	addl	$16, %esp
	jmp	.L78
.L77:
	movl	$-1, %eax
.L78:
	movl	%eax, -56(%ebp)
	movl	-56(%ebp), %eax
	notl	%eax
	shrl	$31, %eax
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC153
	pushl	%eax
	call	check
	addl	$16, %esp
	cmpl	$0, -56(%ebp)
	js	.L79
	subl	$12, %esp
	pushl	$300
	call	msleep
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC128
	pushl	-52(%ebp)
	call	fdopen
	addl	$16, %esp
	movl	%eax, -44(%ebp)
	cmpl	$0, -44(%ebp)
	setne	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC154
	pushl	%eax
	call	check
	addl	$16, %esp
	cmpl	$0, -44(%ebp)
	je	.L80
	subl	$4, %esp
	pushl	-44(%ebp)
	pushl	$64
	leal	-120(%ebp), %eax
	pushl	%eax
	call	fgets
	addl	$16, %esp
	testl	%eax, %eax
	je	.L81
	subl	$12, %esp
	leal	-120(%ebp), %eax
	pushl	%eax
	call	atol
	addl	$16, %esp
	cmpl	$1, %eax
	jne	.L81
	movl	$1, %eax
	jmp	.L82
.L81:
	movl	$0, %eax
.L82:
	subl	$8, %esp
	pushl	$.LC155
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$0
	call	fflush
	addl	$16, %esp
	subl	$4, %esp
	pushl	-44(%ebp)
	pushl	$64
	leal	-120(%ebp), %eax
	pushl	%eax
	call	fgets
	addl	$16, %esp
	testl	%eax, %eax
	je	.L83
	subl	$12, %esp
	leal	-120(%ebp), %eax
	pushl	%eax
	call	atol
	addl	$16, %esp
	cmpl	$2, %eax
	jne	.L83
	movl	$1, %eax
	jmp	.L84
.L83:
	movl	$0, %eax
.L84:
	subl	$8, %esp
	pushl	$.LC156
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fclose
	addl	$16, %esp
.L80:
	subl	$8, %esp
	pushl	$0
	pushl	-56(%ebp)
	call	wait
	addl	$16, %esp
.L79:
	subl	$8, %esp
	pushl	$.LC128
	pushl	$.LC157
	call	popen
	addl	$16, %esp
	movl	%eax, -44(%ebp)
	cmpl	$0, -44(%ebp)
	je	.L85
	subl	$4, %esp
	pushl	-44(%ebp)
	pushl	$64
	leal	-120(%ebp), %eax
	pushl	%eax
	call	fgets
	addl	$16, %esp
	testl	%eax, %eax
	setne	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC158
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	-44(%ebp)
	call	pclose
	addl	$16, %esp
	notl	%eax
	shrl	$31, %eax
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC159
	pushl	%eax
	call	check
	addl	$16, %esp
.L85:
	movl	stdout, %eax
	subl	$12, %esp
	pushl	%eax
	call	pclose
	addl	$16, %esp
	cmpl	$-1, %eax
	jne	.L86
	movl	errno, %eax
	cmpl	$22, %eax
	jne	.L86
	movl	$1, %eax
	jmp	.L87
.L86:
	movl	$0, %eax
.L87:
	subl	$8, %esp
	pushl	$.LC160
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$0
	call	pclose
	addl	$16, %esp
	cmpl	$-1, %eax
	jne	.L88
	movl	errno, %eax
	cmpl	$22, %eax
	jne	.L88
	movl	$1, %eax
	jmp	.L89
.L88:
	movl	$0, %eax
.L89:
	subl	$8, %esp
	pushl	$.LC161
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC128
	pushl	$.LC144
	call	popen
	addl	$16, %esp
	movl	%eax, -44(%ebp)
	cmpl	$0, -44(%ebp)
	je	.L90
	subl	$4, %esp
	pushl	-44(%ebp)
	pushl	$64
	leal	-120(%ebp), %eax
	pushl	%eax
	call	fgets
	addl	$16, %esp
	testl	%eax, %eax
	je	.L91
	subl	$8, %esp
	pushl	$.LC162
	leal	-120(%ebp), %eax
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L91
	movl	$1, %eax
	jmp	.L92
.L91:
	movl	$0, %eax
.L92:
	subl	$8, %esp
	pushl	$.LC163
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$0
	call	fflush
	addl	$16, %esp
	pushl	$0
	pushl	$2
	pushl	$0
	pushl	-44(%ebp)
	call	setvbuf
	addl	$16, %esp
	testl	%eax, %eax
	setne	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC164
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$4, %esp
	pushl	-44(%ebp)
	pushl	$64
	leal	-120(%ebp), %eax
	pushl	%eax
	call	fgets
	addl	$16, %esp
	testl	%eax, %eax
	je	.L93
	subl	$8, %esp
	pushl	$.LC165
	leal	-120(%ebp), %eax
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L93
	movl	$1, %eax
	jmp	.L94
.L93:
	movl	$0, %eax
.L94:
	subl	$8, %esp
	pushl	$.LC166
	pushl	%eax
	call	check
	addl	$16, %esp
	nop
.L95:
	subl	$4, %esp
	pushl	-44(%ebp)
	pushl	$64
	leal	-120(%ebp), %eax
	pushl	%eax
	call	fgets
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L95
	subl	$12, %esp
	pushl	-44(%ebp)
	call	pclose
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC167
	pushl	%eax
	call	check
	addl	$16, %esp
.L90:
	subl	$8, %esp
	pushl	$.LC44
	pushl	$.LC111
	call	popen
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L96
	movl	errno, %eax
	cmpl	$22, %eax
	jne	.L96
	movl	$1, %eax
	jmp	.L97
.L96:
	movl	$0, %eax
.L97:
	subl	$8, %esp
	pushl	$.LC168
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	leal	-144(%ebp), %eax
	pushl	%eax
	call	pipe
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC169
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	-144(%ebp), %eax
	subl	$8, %esp
	pushl	$.LC128
	pushl	%eax
	call	fdopen
	addl	$16, %esp
	movl	%eax, -44(%ebp)
	cmpl	$0, -44(%ebp)
	setne	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC170
	pushl	%eax
	call	check
	addl	$16, %esp
	cmpl	$0, -44(%ebp)
	je	.L98
	movl	-140(%ebp), %eax
	subl	$4, %esp
	pushl	$2
	pushl	$.LC171
	pushl	%eax
	call	write
	addl	$16, %esp
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fgetc
	addl	$16, %esp
	cmpl	$97, %eax
	jne	.L99
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fgetc
	addl	$16, %esp
	cmpl	$98, %eax
	jne	.L99
	movl	$1, %eax
	jmp	.L100
.L99:
	movl	$0, %eax
.L100:
	subl	$8, %esp
	pushl	$.LC172
	pushl	%eax
	call	check
	addl	$16, %esp
	pushl	$0
	pushl	$2
	pushl	$0
	pushl	-44(%ebp)
	call	setvbuf
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC173
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	-140(%ebp), %eax
	subl	$4, %esp
	pushl	$2
	pushl	$.LC174
	pushl	%eax
	call	write
	addl	$16, %esp
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fgetc
	addl	$16, %esp
	cmpl	$99, %eax
	jne	.L101
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fgetc
	addl	$16, %esp
	cmpl	$100, %eax
	jne	.L101
	movl	$1, %eax
	jmp	.L102
.L101:
	movl	$0, %eax
.L102:
	subl	$8, %esp
	pushl	$.LC175
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	-44(%ebp)
	pushl	$120
	call	ungetc
	addl	$16, %esp
	cmpl	$120, %eax
	jne	.L103
	pushl	$0
	pushl	$0
	pushl	$0
	pushl	-44(%ebp)
	call	setvbuf
	addl	$16, %esp
	testl	%eax, %eax
	je	.L103
	movl	$1, %eax
	jmp	.L104
.L103:
	movl	$0, %eax
.L104:
	subl	$8, %esp
	pushl	$.LC176
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fgetc
	addl	$16, %esp
	cmpl	$120, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC177
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	-140(%ebp), %eax
	subl	$4, %esp
	pushl	$1
	pushl	$.LC178
	pushl	%eax
	call	write
	addl	$16, %esp
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fgetc
	addl	$16, %esp
	cmpl	$101, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC179
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fflush
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L105
	pushl	$0
	pushl	$0
	pushl	$0
	pushl	-44(%ebp)
	call	setvbuf
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L105
	movl	$1, %eax
	jmp	.L106
.L105:
	movl	$0, %eax
.L106:
	subl	$8, %esp
	pushl	$.LC180
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	-140(%ebp), %eax
	subl	$4, %esp
	pushl	$1
	pushl	$.LC181
	pushl	%eax
	call	write
	addl	$16, %esp
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fgetc
	addl	$16, %esp
	cmpl	$102, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC182
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fclose
	addl	$16, %esp
.L98:
	movl	-140(%ebp), %eax
	subl	$12, %esp
	pushl	%eax
	call	close
	addl	$16, %esp
	movl	$1, -40(%ebp)
	subl	$12, %esp
	leal	-152(%ebp), %eax
	pushl	%eax
	call	pipe
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC169
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	-152(%ebp), %eax
	subl	$8, %esp
	pushl	$.LC128
	pushl	%eax
	call	fdopen
	addl	$16, %esp
	movl	%eax, -44(%ebp)
	cmpl	$0, -44(%ebp)
	je	.L107
	subl	$4, %esp
	pushl	$200
	pushl	$97
	leal	-352(%ebp), %eax
	pushl	%eax
	call	memset
	addl	$16, %esp
	movl	-148(%ebp), %eax
	subl	$4, %esp
	pushl	$200
	leal	-352(%ebp), %edx
	pushl	%edx
	pushl	%eax
	call	write
	addl	$16, %esp
	movl	$0, -36(%ebp)
	jmp	.L108
.L109:
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fgetc
	addl	$16, %esp
	incl	-36(%ebp)
.L108:
	cmpl	$199, -36(%ebp)
	jle	.L109
	subl	$4, %esp
	pushl	$256
	pushl	$46
	pushl	$area.0
	call	memset
	addl	$16, %esp
	pushl	$4
	pushl	$0
	pushl	$area.0
	pushl	-44(%ebp)
	call	setvbuf
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC183
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$8, %esp
	pushl	-44(%ebp)
	pushl	$120
	call	ungetc
	addl	$16, %esp
	cmpl	$120, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC184
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	$4, -36(%ebp)
	jmp	.L110
.L112:
	movl	-36(%ebp), %eax
	addl	$area.0, %eax
	movb	(%eax), %al
	cmpb	$46, %al
	je	.L111
	movl	$0, -40(%ebp)
.L111:
	incl	-36(%ebp)
.L110:
	cmpl	$255, -36(%ebp)
	jle	.L112
	subl	$8, %esp
	pushl	$.LC185
	pushl	-40(%ebp)
	call	check
	addl	$16, %esp
	movl	-148(%ebp), %eax
	subl	$4, %esp
	pushl	$2
	pushl	$.LC186
	pushl	%eax
	call	write
	addl	$16, %esp
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fgetc
	addl	$16, %esp
	cmpl	$120, %eax
	jne	.L113
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fgetc
	addl	$16, %esp
	cmpl	$121, %eax
	jne	.L113
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fgetc
	addl	$16, %esp
	cmpl	$122, %eax
	jne	.L113
	movl	$1, %eax
	jmp	.L114
.L113:
	movl	$0, %eax
.L114:
	subl	$8, %esp
	pushl	$.LC187
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	-44(%ebp)
	call	fclose
	addl	$16, %esp
.L107:
	movl	-148(%ebp), %eax
	subl	$12, %esp
	pushl	%eax
	call	close
	addl	$16, %esp
	movl	$0, -32(%ebp)
	jmp	.L115
.L118:
	subl	$8, %esp
	pushl	$.LC128
	pushl	$.LC111
	call	popen
	addl	$16, %esp
	movl	%eax, -44(%ebp)
	cmpl	$0, -44(%ebp)
	je	.L116
	subl	$12, %esp
	pushl	-44(%ebp)
	call	pclose
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L116
	movl	$1, %eax
	jmp	.L117
.L116:
	movl	$0, %eax
.L117:
	subl	$8, %esp
	pushl	$.LC188
	pushl	%eax
	call	check
	addl	$16, %esp
	incl	-32(%ebp)
.L115:
	cmpl	$39, -32(%ebp)
	jle	.L118
	subl	$12, %esp
	pushl	$.LC130
	call	finish
	addl	$16, %esp
	leal	-12(%ebp), %esp
	popl	%ebx
	popl	%esi
	popl	%edi
	popl	%ebp
	ret
	.size	mode_popen, .-mode_popen
	.section	.rodata
.LC189:
	.string	"cat; echo done"
.LC190:
	.string	"popen with 0 closed"
.LC191:
	.string	"done\n"
	.align 4
.LC192:
	.string	"the command ends, with no input"
.LC193:
	.string	"system with 0 closed"
.LC194:
	.string	"cat > /hda1/LIBTEST.TXT"
	.align 4
.LC195:
	.string	"libtest: popen with 1 closed failed\n"
	.align 4
.LC196:
	.string	"libtest: pclose with 1 closed failed\n"
.LC197:
	.string	"FAIL"
.LC198:
	.string	"PASS"
.LC199:
	.string	"LIBTEST closed %s\n"
	.text
	.type	mode_closed, @function
mode_closed:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$88, %esp
	subl	$12, %esp
	pushl	$0
	call	close
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC128
	pushl	$.LC189
	call	popen
	addl	$16, %esp
	movl	%eax, -12(%ebp)
	cmpl	$0, -12(%ebp)
	setne	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC190
	pushl	%eax
	call	check
	addl	$16, %esp
	cmpl	$0, -12(%ebp)
	je	.L121
	subl	$4, %esp
	pushl	-12(%ebp)
	pushl	$64
	leal	-76(%ebp), %eax
	pushl	%eax
	call	fgets
	addl	$16, %esp
	testl	%eax, %eax
	je	.L122
	subl	$8, %esp
	pushl	$.LC191
	leal	-76(%ebp), %eax
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L122
	movl	$1, %eax
	jmp	.L123
.L122:
	movl	$0, %eax
.L123:
	subl	$8, %esp
	pushl	$.LC192
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	-12(%ebp)
	call	pclose
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC140
	pushl	%eax
	call	check
	addl	$16, %esp
.L121:
	subl	$12, %esp
	pushl	$.LC111
	call	system
	addl	$16, %esp
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC193
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	stdout, %eax
	subl	$12, %esp
	pushl	%eax
	call	fflush
	addl	$16, %esp
	subl	$12, %esp
	pushl	$1
	call	close
	addl	$16, %esp
	subl	$8, %esp
	pushl	$.LC136
	pushl	$.LC194
	call	popen
	addl	$16, %esp
	movl	%eax, -12(%ebp)
	cmpl	$0, -12(%ebp)
	jne	.L124
	subl	$8, %esp
	pushl	$.LC195
	pushl	$2
	call	dprintf
	addl	$16, %esp
.L124:
	cmpl	$0, -12(%ebp)
	je	.L125
	subl	$8, %esp
	pushl	-12(%ebp)
	pushl	$.LC139
	call	fputs
	addl	$16, %esp
	subl	$12, %esp
	pushl	-12(%ebp)
	call	pclose
	addl	$16, %esp
	testl	%eax, %eax
	je	.L125
	subl	$8, %esp
	pushl	$.LC196
	pushl	$2
	call	dprintf
	addl	$16, %esp
.L125:
	subl	$8, %esp
	pushl	$.LC128
	pushl	$.LC141
	call	fopen
	addl	$16, %esp
	movl	%eax, -12(%ebp)
	cmpl	$0, -12(%ebp)
	je	.L126
	subl	$4, %esp
	pushl	-12(%ebp)
	pushl	$64
	leal	-76(%ebp), %eax
	pushl	%eax
	call	fgets
	addl	$16, %esp
	testl	%eax, %eax
	je	.L126
	subl	$8, %esp
	pushl	$.LC139
	leal	-76(%ebp), %eax
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	je	.L127
.L126:
	movl	$1, %edx
	jmp	.L128
.L127:
	movl	$0, %edx
.L128:
	movl	bad, %eax
	orl	%edx, %eax
	movl	%eax, bad
	cmpl	$0, -12(%ebp)
	je	.L129
	subl	$12, %esp
	pushl	-12(%ebp)
	call	fclose
	addl	$16, %esp
.L129:
	subl	$12, %esp
	pushl	$.LC141
	call	remove
	addl	$16, %esp
	movl	bad, %eax
	testl	%eax, %eax
	je	.L130
	movl	$.LC197, %eax
	jmp	.L131
.L130:
	movl	$.LC198, %eax
.L131:
	subl	$4, %esp
	pushl	%eax
	pushl	$.LC199
	pushl	$2
	call	dprintf
	addl	$16, %esp
	movl	bad, %eax
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	mode_closed, .-mode_closed
	.section	.rodata
.LC200:
	.string	"first\n"
.LC201:
	.string	"echo second"
.LC202:
	.string	"third\n"
	.text
	.type	mode_order, @function
mode_order:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$8, %esp
	subl	$12, %esp
	pushl	$.LC200
	call	printf
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC201
	call	system
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC202
	call	printf
	addl	$16, %esp
	movl	$0, %eax
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	mode_order, .-mode_order
	.local	sj_outer
	.comm	sj_outer,24,4
	.local	sj_inner
	.comm	sj_inner,24,4
	.type	sj_dive, @function
sj_dive:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$88, %esp
	movl	12(%ebp), %eax
	movl	%eax, %edx
	addl	%edx, %edx
	addl	%edx, %eax
	incl	%eax
	movl	%eax, -12(%ebp)
	movl	12(%ebp), %edx
	movl	%edx, %eax
	sall	$2, %eax
	addl	%edx, %eax
	addl	$2, %eax
	movl	%eax, -16(%ebp)
	movl	12(%ebp), %eax
	movl	%eax, %edx
	addl	%edx, %edx
	addl	%eax, %edx
	addl	%edx, %edx
	addl	%edx, %eax
	addl	$3, %eax
	movl	%eax, -20(%ebp)
	movl	12(%ebp), %eax
	movb	%al, -84(%ebp)
	cmpl	$0, 12(%ebp)
	jns	.L136
	movl	$0, %eax
	jmp	.L137
.L136:
	cmpl	$0, 12(%ebp)
	jne	.L138
	subl	$8, %esp
	pushl	16(%ebp)
	pushl	8(%ebp)
	call	longjmp
.L138:
	movl	12(%ebp), %eax
	decl	%eax
	subl	$4, %esp
	pushl	16(%ebp)
	pushl	%eax
	pushl	8(%ebp)
	call	sj_dive
	addl	$16, %esp
	movl	-12(%ebp), %edx
	addl	%eax, %edx
	movl	-16(%ebp), %eax
	addl	%eax, %edx
	movl	-20(%ebp), %eax
	addl	%eax, %edx
	movb	-84(%ebp), %al
	movsbl	%al, %eax
	addl	%edx, %eax
.L137:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	sj_dive, .-sj_dive
	.type	sj_stack, @function
sj_stack:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$16, %esp
	movl	$0, -4(%ebp)
	leal	-4(%ebp), %eax
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	sj_stack, .-sj_stack
	.data
	.align 4
	.type	sj_probe, @object
	.size	sj_probe, 4
sj_probe:
	.long	sj_stack
	.section	.rodata
.LC203:
	.string	"1111"
.LC204:
	.string	"2222"
.LC205:
	.string	"3333"
.LC206:
	.string	"4444"
.LC207:
	.string	"the first return is 0, once"
	.align 4
.LC208:
	.string	"the second return has longjmp()'s value"
	.align 4
.LC209:
	.string	"the caller's variables after a jump"
.LC210:
	.string	"a value of 0 comes back as 1"
.LC211:
	.string	"a jump from 60 calls down"
	.align 4
.LC212:
	.string	"the caller's variables after the deep jump"
.LC213:
	.string	"the inner note"
.LC214:
	.string	"the outer note"
	.align 4
.LC215:
	.string	"the stack pointer after 20000 jumps"
.LC216:
	.string	"setjmp"
	.text
	.type	mode_setjmp, @function
mode_setjmp:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$52, %esp
	movl	$0, -28(%ebp)
	movl	$0, -36(%ebp)
	movl	$0, -40(%ebp)
	movl	$0, -44(%ebp)
	subl	$12, %esp
	pushl	$.LC203
	call	atoi
	addl	$16, %esp
	movl	%eax, -12(%ebp)
	subl	$12, %esp
	pushl	$.LC204
	call	atoi
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	subl	$12, %esp
	pushl	$.LC205
	call	atoi
	addl	$16, %esp
	movl	%eax, -20(%ebp)
	subl	$12, %esp
	pushl	$.LC206
	call	atoi
	addl	$16, %esp
	movl	%eax, -24(%ebp)
	subl	$12, %esp
	pushl	$sj_outer
	call	setjmp
	addl	$16, %esp
	testl	%eax, %eax
	je	.L143
	cmpl	$7, %eax
	je	.L144
	jmp	.L178
.L143:
	movl	-28(%ebp), %eax
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC207
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	$1, -28(%ebp)
	subl	$8, %esp
	pushl	$7
	pushl	$sj_outer
	call	longjmp
.L144:
	movl	$7, -36(%ebp)
	jmp	.L146
.L178:
	movl	$-1, -36(%ebp)
.L146:
	movl	-36(%ebp), %eax
	cmpl	$7, %eax
	jne	.L147
	movl	-28(%ebp), %eax
	cmpl	$1, %eax
	jne	.L147
	movl	$1, %eax
	jmp	.L148
.L147:
	movl	$0, %eax
.L148:
	subl	$8, %esp
	pushl	$.LC208
	pushl	%eax
	call	check
	addl	$16, %esp
	cmpl	$1111, -12(%ebp)
	jne	.L149
	cmpl	$2222, -16(%ebp)
	jne	.L149
	cmpl	$3333, -20(%ebp)
	jne	.L149
	cmpl	$4444, -24(%ebp)
	jne	.L149
	movl	$1, %eax
	jmp	.L150
.L149:
	movl	$0, %eax
.L150:
	subl	$8, %esp
	pushl	$.LC209
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	$0, -36(%ebp)
	subl	$12, %esp
	pushl	$sj_outer
	call	setjmp
	addl	$16, %esp
	testl	%eax, %eax
	je	.L151
	cmpl	$1, %eax
	je	.L152
	jmp	.L179
.L151:
	subl	$8, %esp
	pushl	$0
	pushl	$sj_outer
	call	longjmp
.L152:
	movl	$1, -36(%ebp)
	jmp	.L154
.L179:
	movl	$-1, -36(%ebp)
.L154:
	movl	-36(%ebp), %eax
	cmpl	$1, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC210
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	$0, -36(%ebp)
	subl	$12, %esp
	pushl	$sj_outer
	call	setjmp
	addl	$16, %esp
	cmpl	$-5, %eax
	je	.L155
	testl	%eax, %eax
	jne	.L156
	subl	$4, %esp
	pushl	$-5
	pushl	$60
	pushl	$sj_outer
	call	sj_dive
	addl	$16, %esp
	jmp	.L157
.L155:
	movl	$-5, -36(%ebp)
	jmp	.L157
.L156:
	movl	$-1, -36(%ebp)
.L157:
	movl	-36(%ebp), %eax
	cmpl	$-5, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC211
	pushl	%eax
	call	check
	addl	$16, %esp
	cmpl	$1111, -12(%ebp)
	jne	.L158
	cmpl	$2222, -16(%ebp)
	jne	.L158
	cmpl	$3333, -20(%ebp)
	jne	.L158
	cmpl	$4444, -24(%ebp)
	jne	.L158
	movl	$1, %eax
	jmp	.L159
.L158:
	movl	$0, %eax
.L159:
	subl	$8, %esp
	pushl	$.LC212
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	$0, -28(%ebp)
	movl	$0, -36(%ebp)
	subl	$12, %esp
	pushl	$sj_outer
	call	setjmp
	addl	$16, %esp
	testl	%eax, %eax
	je	.L177
	cmpl	$22, %eax
	je	.L161
	jmp	.L180
.L177:
	subl	$12, %esp
	pushl	$sj_inner
	call	setjmp
	addl	$16, %esp
	testl	%eax, %eax
	je	.L163
	cmpl	$21, %eax
	je	.L164
	jmp	.L181
.L163:
	subl	$4, %esp
	pushl	$21
	pushl	$5
	pushl	$sj_inner
	call	sj_dive
	addl	$16, %esp
	jmp	.L166
.L164:
	movl	$21, -40(%ebp)
	jmp	.L166
.L181:
	movl	$-1, -40(%ebp)
.L166:
	movl	-40(%ebp), %eax
	cmpl	$21, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC213
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	-28(%ebp), %eax
	incl	%eax
	movl	%eax, -28(%ebp)
	subl	$4, %esp
	pushl	$22
	pushl	$5
	pushl	$sj_outer
	call	sj_dive
	addl	$16, %esp
	jmp	.L167
.L161:
	movl	$22, -36(%ebp)
	jmp	.L167
.L180:
	movl	$-1, -36(%ebp)
.L167:
	movl	-36(%ebp), %eax
	cmpl	$22, %eax
	jne	.L168
	movl	-28(%ebp), %eax
	cmpl	$1, %eax
	jne	.L168
	movl	$1, %eax
	jmp	.L169
.L168:
	movl	$0, %eax
.L169:
	subl	$8, %esp
	pushl	$.LC214
	pushl	%eax
	call	check
	addl	$16, %esp
	movl	$0, -32(%ebp)
	jmp	.L170
.L175:
	movl	-32(%ebp), %eax
	testl	%eax, %eax
	jle	.L171
	subl	$12, %esp
	pushl	$sj_outer
	call	setjmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L171
	movl	-32(%ebp), %ebx
	movl	-32(%ebp), %ecx
	movl	$-1840700269, %edx
	movl	%ecx, %eax
	imull	%edx
	leal	(%edx,%ecx), %eax
	sarl	$2, %eax
	movl	%eax, %edx
	movl	%ecx, %eax
	sarl	$31, %eax
	subl	%eax, %edx
	movl	%edx, %eax
	addl	%eax, %eax
	addl	%edx, %eax
	addl	%eax, %eax
	addl	%edx, %eax
	subl	%eax, %ecx
	movl	%ecx, %edx
	subl	$4, %esp
	pushl	%ebx
	pushl	%edx
	pushl	$sj_outer
	call	sj_dive
	addl	$16, %esp
.L171:
	movl	sj_probe, %eax
	call	*%eax
	movl	%eax, -48(%ebp)
	movl	-32(%ebp), %eax
	testl	%eax, %eax
	jne	.L172
	movl	-48(%ebp), %eax
	movl	%eax, -44(%ebp)
	jmp	.L173
.L172:
	movl	-48(%ebp), %edx
	movl	-44(%ebp), %eax
	cmpl	%eax, %edx
	jne	.L182
.L173:
	movl	-32(%ebp), %eax
	incl	%eax
	movl	%eax, -32(%ebp)
.L170:
	movl	-32(%ebp), %eax
	cmpl	$20000, %eax
	jle	.L175
	jmp	.L174
.L182:
	nop
.L174:
	movl	-32(%ebp), %eax
	cmpl	$20001, %eax
	sete	%al
	andl	$255, %eax
	subl	$8, %esp
	pushl	$.LC215
	pushl	%eax
	call	check
	addl	$16, %esp
	subl	$12, %esp
	pushl	$.LC216
	call	finish
	addl	$16, %esp
	movl	-4(%ebp), %ebx
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	mode_setjmp, .-mode_setjmp
	.section	.rodata
.LC217:
	.string	""
.LC218:
	.string	"closed"
.LC219:
	.string	"order"
.LC220:
	.string	"all"
	.align 4
.LC221:
	.string	"usage: libtest regex | numbers | math | getopt | system | popen | closed | order | setjmp | all\n"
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
	movl	%ecx, %eax
	cmpl	$1, (%eax)
	jle	.L184
	movl	4(%eax), %eax
	movl	4(%eax), %eax
	jmp	.L185
.L184:
	movl	$.LC217, %eax
.L185:
	movl	%eax, -12(%ebp)
	subl	$8, %esp
	pushl	$.LC52
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L186
	call	mode_regex
	jmp	.L187
.L186:
	subl	$8, %esp
	pushl	$.LC84
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L188
	call	mode_numbers
	jmp	.L187
.L188:
	subl	$8, %esp
	pushl	$.LC99
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L189
	call	mode_math
	jmp	.L187
.L189:
	subl	$8, %esp
	pushl	$.LC107
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L190
	call	mode_getopt
	jmp	.L187
.L190:
	subl	$8, %esp
	pushl	$.LC127
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L191
	call	mode_system
	jmp	.L187
.L191:
	subl	$8, %esp
	pushl	$.LC130
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L192
	call	mode_popen
	jmp	.L187
.L192:
	subl	$8, %esp
	pushl	$.LC218
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L193
	call	mode_closed
	jmp	.L187
.L193:
	subl	$8, %esp
	pushl	$.LC219
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L194
	call	mode_order
	jmp	.L187
.L194:
	subl	$8, %esp
	pushl	$.LC216
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L195
	call	mode_setjmp
	jmp	.L187
.L195:
	subl	$8, %esp
	pushl	$.LC220
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L196
	call	mode_regex
	movl	%eax, %ebx
	call	mode_numbers
	orl	%eax, %ebx
	call	mode_math
	orl	%eax, %ebx
	call	mode_getopt
	orl	%eax, %ebx
	call	mode_system
	orl	%eax, %ebx
	call	mode_popen
	orl	%eax, %ebx
	call	mode_setjmp
	orl	%ebx, %eax
	movl	%eax, -16(%ebp)
	movl	-16(%ebp), %eax
	jmp	.L187
.L196:
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC221
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
.L187:
	leal	-8(%ebp), %esp
	popl	%ecx
	popl	%ebx
	popl	%ebp
	leal	-4(%ecx), %esp
	ret
	.size	main, .-main
	.section	.rodata
	.align 32
	.type	seeds.2, @object
	.size	seeds.2, 160
seeds.2:
	.long	0
	.long	1072693248
	.long	0
	.long	1071644672
	.long	0
	.long	1073741824
	.long	0
	.long	1073217536
	.long	0
	.long	1079574528
	.long	1413754136
	.long	1074340347
	.long	1413754136
	.long	1073291771
	.long	-1961601175
	.long	1074118410
	.long	-1717986918
	.long	1069128089
	.long	0
	.long	1100470148
	.long	-2013235812
	.long	2117592124
	.long	1
	.long	0
	.long	-1
	.long	1048575
	.long	-500134854
	.long	1044740494
	.long	-1
	.long	2146435071
	.long	-1
	.long	1072693247
	.long	1
	.long	1072693248
	.long	-17155601
	.long	1082535490
	.long	0
	.long	1077346304
	.long	0
	.long	-1060671488
	.local	text.1
	.comm	text.1,4001,32
	.local	area.0
	.comm	area.0,256,32
	.align 8
.LC73:
	.long	0
	.long	1076363264
	.align 4
.LC77:
	.long	1069547520
	.align 8
.LC78:
	.long	0
	.long	1073872896
	.align 8
.LC82:
	.long	0
	.long	1079574528
	.align 8
.LC89:
	.long	942502757
	.long	1071694162
	.align 8
.LC90:
	.long	0
	.long	1071644672
	.align 8
.LC91:
	.long	-1629006314
	.long	1020396463
	.align 8
.LC92:
	.long	0
	.long	1076101120
	.align 8
.LC93:
	.long	0
	.long	1073741824
	.align 8
.LC94:
	.long	0
	.long	1083179008
	.align 8
.LC95:
	.long	1030792151
	.long	1073731338
	.align 8
.LC96:
	.long	0
	.long	-1074266112
	.align 8
.LC97:
	.long	0
	.long	-1073741824
	.ident	"GCC: (Debian 12.2.0-14+deb12u1) 12.2.0"
	.section	.note.GNU-stack,"",@progbits
