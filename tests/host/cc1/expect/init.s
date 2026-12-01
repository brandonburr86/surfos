	.data
	.globl	m
	.balign	4
	.type	m,@object
	.size	m,16
m:
	.long	1
	.long	2
	.long	3
	.byte	4
	.zero	3
	.data
	.globl	ps
	.balign	4
	.type	ps,@object
	.size	ps,24
ps:
	.long	1
	.long	2
	.long	3
	.long	4
	.long	5
	.byte	6
	.zero	3
	.data
	.globl	pd
	.balign	4
	.type	pd,@object
	.size	pd,24
pd:
	.zero	16
	.byte	1
	.zero	7
	.data
	.globl	cs
	.type	cs,@object
	.size	cs,8
cs:
	.long	0
	.byte	97
	.zero	3
	.data
	.globl	me
	.balign	4
	.type	me,@object
	.size	me,60
me:
	.long	1
	.long	2
	.long	3
	.long	4
	.zero	24
	.long	7
	.long	8
	.byte	9
	.zero	11
	.data
	.globl	over
	.balign	4
	.type	over,@object
	.size	over,12
over:
	.long	0
	.long	6
	.byte	7
	.zero	3
	.data
	.globl	keep
	.balign	4
	.type	keep,@object
	.size	keep,12
keep:
	.long	1
	.byte	9
	.zero	7
	.data
	.globl	u
	.balign	4
	.type	u,@object
	.size	u,4
u:
	.byte	5
	.zero	3
	.data
	.globl	su
	.balign	4
	.type	su,@object
	.size	su,12
su:
	.long	16909060
	.long	2
	.byte	4
	.zero	3
	.data
	.globl	text
	.type	text,@object
	.size	text,12
text:
	.long	120
	.long	0
	.byte	113
	.zero	3
	.data
	.globl	dist
	.balign	4
	.type	dist,@object
	.size	dist,4
dist:
	.byte	2
	.zero	3
	.data
	.globl	notnull
	.balign	4
	.type	notnull,@object
	.size	notnull,4
notnull:
	.byte	1
	.zero	3
	.data
	.globl	pick
	.balign	4
	.type	pick,@object
	.size	pick,4
pick:
	.byte	11
	.zero	3
	.data
	.globl	flag
	.type	flag,@object
	.size	flag,1
flag:
	.byte	1
	.data
	.globl	wide
	.balign	4
	.type	wide,@object
	.size	wide,8
wide:
	.long	2147483648
	.long	4294967295
	.text
	.globl	sizes
	.type	sizes,@function
sizes:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	$132,%eax
.L2:
	leave
	ret
.L1:
	.size	sizes,.L1-sizes
	.text
	.globl	locals
	.type	locals,@function
locals:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$72,%esp
	pushl	%edi
	leal	-24(%ebp),%edi
	xorl	%eax,%eax
	movl	$6,%ecx
	rep stosl
	popl	%edi
	movl	$1,%eax
	movl	%eax,-24(%ebp)
	movl	$2,%eax
	movl	%eax,-20(%ebp)
	movl	$3,%eax
	movl	%eax,-16(%ebp)
	movl	8(%ebp),%eax
	movl	%eax,-12(%ebp)
	movl	$5,%eax
	movl	%eax,-8(%ebp)
	movl	$0,-36(%ebp)
	movl	$0,-32(%ebp)
	movl	$0,-28(%ebp)
	movl	$5,%eax
	movl	%eax,-36(%ebp)
	movl	$0,-36(%ebp)
	movl	$0,-32(%ebp)
	movl	8(%ebp),%eax
	movl	%eax,-32(%ebp)
	movl	$7,%eax
	movl	%eax,-28(%ebp)
	movl	$0,-40(%ebp)
	movl	$287454020,%eax
	movl	%eax,-40(%ebp)
	movl	$0,-40(%ebp)
	movl	8(%ebp),%eax
	movsbl	%al,%eax
	movb	%al,-40(%ebp)
	pushl	%edi
	leal	-64(%ebp),%edi
	xorl	%eax,%eax
	movl	$6,%ecx
	rep stosl
	popl	%edi
	movl	8(%ebp),%eax
	movl	%eax,-52(%ebp)
	movl	$6,%eax
	movl	%eax,-48(%ebp)
	movl	$7,%eax
	movl	%eax,-44(%ebp)
	leal	-24(%ebp),%eax
	addl	$16,%eax
	addl	$0,%eax
	movl	(%eax),%eax
	movl	-36(%ebp),%ecx
	addl	%ecx,%eax
	movl	-40(%ebp),%ecx
	addl	%ecx,%eax
	pushl	%eax
	leal	-64(%ebp),%eax
	addl	$16,%eax
	movl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	addl	$24,%eax
	addl	$24,%eax
.L4:
	leave
	ret
.L3:
	.size	locals,.L3-locals
	.section	.note.GNU-stack,"",@progbits
