	.text
	.globl	len
	.type	len,@function
len:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$24,%esp
	movl	$0,%eax
	movl	%eax,-4(%ebp)
.L3:
	movl	8(%ebp),%eax
	pushl	%eax
	movl	-4(%ebp),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	movsbl	(%eax),%eax
	testl	%eax,%eax
	je	.L5
	movl	-4(%ebp),%eax
	addl	$1,%eax
	movl	%eax,-4(%ebp)
.L4:
	jmp	.L3
.L5:
	movl	-4(%ebp),%eax
.L2:
	leave
	ret
.L1:
	.size	len,.L1-len
	.text
	.globl	pick
	.type	pick,@function
pick:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	testl	%eax,%eax
	je	.L8
	movl	$.LC10,%eax
	jmp	.L9
.L8:
	movl	$.LC11,%eax
.L9:
.L7:
	leave
	ret
.L6:
	.size	pick,.L6-pick
	.section	.rodata
.LC10:
	.ascii	"one\012\000"
	.section	.rodata
.LC11:
	.ascii	"zero\011\"quoted\"\\\000"
	.text
	.globl	locals
	.type	locals,@function
locals:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$88,%esp
	movl	$.LC14,%eax
	leal	-4(%ebp),%ecx
	movl	(%eax),%edx
	movl	%edx,(%ecx)
	movl	%ecx,%eax
	movl	$0,-12(%ebp)
	movl	$0,-8(%ebp)
	movl	$.LC15,%eax
	leal	-12(%ebp),%ecx
	movw	(%eax),%dx
	movw	%dx,(%ecx)
	movb	2(%eax),%dl
	movb	%dl,2(%ecx)
	movl	%ecx,%eax
	movw	$0,-16(%ebp)
	movl	$120,%eax
	movb	%al,-16(%ebp)
	pushl	%edi
	leal	-36(%ebp),%edi
	xorl	%eax,%eax
	movl	$5,%ecx
	rep stosl
	popl	%edi
	movl	$1,%eax
	movl	%eax,-36(%ebp)
	movl	8(%ebp),%eax
	movl	%eax,-32(%ebp)
	movl	$9,%eax
	movl	%eax,-20(%ebp)
	movl	$0,-44(%ebp)
	movl	$0,-40(%ebp)
	movl	8(%ebp),%eax
	movl	%eax,-44(%ebp)
	movl	8(%ebp),%eax
	addl	$1,%eax
	movl	%eax,-40(%ebp)
	movl	$0,-52(%ebp)
	movl	$0,-48(%ebp)
	movl	$7,%eax
	movl	%eax,-52(%ebp)
	movl	$8,%eax
	movl	%eax,-48(%ebp)
	leal	-52(%ebp),%eax
	movl	%eax,-56(%ebp)
	movl	$0,-68(%ebp)
	movl	$0,-64(%ebp)
	movl	$0,-60(%ebp)
	movl	$1,%eax
	movl	%eax,-68(%ebp)
	movl	$2,%eax
	movl	%eax,-64(%ebp)
	movl	$3,%eax
	movl	%eax,-60(%ebp)
	leal	-68(%ebp),%eax
	movl	%eax,-72(%ebp)
	leal	-4(%ebp),%eax
	addl	$1,%eax
	movsbl	(%eax),%eax
	pushl	%eax
	leal	-12(%ebp),%eax
	addl	$7,%eax
	movsbl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	leal	-16(%ebp),%eax
	addl	$1,%eax
	movsbl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	leal	-36(%ebp),%eax
	addl	$12,%eax
	movl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	movl	-40(%ebp),%ecx
	addl	%ecx,%eax
	pushl	%eax
	movl	-56(%ebp),%eax
	movl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	-72(%ebp),%eax
	addl	$8,%eax
	movl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	subl	$8,%esp
	leal	-4(%ebp),%eax
	pushl	%eax
	call	len
	addl	$12,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	addl	$6,%eax
.L13:
	leave
	ret
.L12:
	.size	locals,.L12-locals
	.section	.rodata
.LC14:
	.ascii	"abc\000"
	.section	.rodata
.LC15:
	.ascii	"de\000"
	.text
	.globl	name
	.type	name,@function
name:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	$.LC18,%eax
.L17:
	leave
	ret
.L16:
	.size	name,.L16-name
	.section	.rodata
.LC18:
	.ascii	"name\000"
	.text
	.globl	hello
	.type	hello,@function
hello:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	pushl	$120
	pushl	$42
	movl	$.LC21,%eax
	pushl	%eax
	movl	$.LC22,%eax
	pushl	%eax
	call	printf
	addl	$16,%esp
	subl	$12,%esp
	movl	$.LC23,%eax
	pushl	%eax
	call	printf
	addl	$16,%esp
.L20:
	leave
	ret
.L19:
	.size	hello,.L19-hello
	.section	.rodata
.LC21:
	.ascii	"hello\000"
	.section	.rodata
.LC22:
	.ascii	"%s %d %c\012\000"
	.section	.rodata
.LC23:
	.ascii	"\377\001 high and low\012\000"
	.data
	.globl	escapes
	.type	escapes,@object
	.size	escapes,16
escapes:
	.ascii	"\007\010\014\012\015\011\013\\'\"?\000end"
	.zero	1
	.section	.note.GNU-stack,"",@progbits
