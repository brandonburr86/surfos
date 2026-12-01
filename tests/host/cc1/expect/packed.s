	.data
	.globl	k5
	.type	k5,@object
	.size	k5,6
k5:
	.byte	224
	.byte	3
	.zero	4
	.data
	.globl	k30
	.type	k30,@object
	.size	k30,9
k30:
	.long	4294967288
	.byte	1
	.zero	4
	.data
	.globl	k20
	.type	k20,@object
	.size	k20,3
k20:
	.byte	254
	.byte	255
	.byte	15
	.data
	.globl	kz
	.type	kz,@object
	.size	kz,7
kz:
	.long	1
	.byte	2
	.byte	0
	.byte	3
	.data
	.globl	sizes
	.balign	4
	.type	sizes,@object
	.size	sizes,16
sizes:
	.long	6
	.long	9
	.long	3
	.byte	7
	.zero	3
	.text
	.globl	read
	.type	read,@function
read:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	movzwl	(%eax),%eax
	shll	$22,%eax
	sarl	$27,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	addl	$1,%eax
	movzbl	(%eax),%eax
	shll	$25,%eax
	sarl	$27,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	12(%ebp),%eax
	movzbl	4(%eax),%edx
	movl	(%eax),%eax
	shrdl	$3,%edx,%eax
	shll	$2,%eax
	sarl	$2,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	16(%ebp),%eax
	movzbl	2(%eax),%edx
	movzwl	(%eax),%eax
	shll	$16,%edx
	orl	%edx,%eax
	shll	$12,%eax
	sarl	$12,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L2:
	leave
	ret
.L1:
	.size	read,.L1-read
	.text
	.globl	write
	.type	write,@function
write:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	pushl	%eax
	movl	20(%ebp),%eax
	movsbl	%al,%eax
	popl	%ecx
	andl	$31,%eax
	shll	$5,%eax
	movzwl	(%ecx),%edx
	andl	$-993,%edx
	orl	%eax,%edx
	movw	%dx,(%ecx)
	shll	$22,%eax
	sarl	$27,%eax
	movl	12(%ebp),%eax
	pushl	%eax
	movl	20(%ebp),%eax
	popl	%ecx
	andl	$1073741823,%eax
	movl	%eax,%edx
	shll	$3,%edx
	andl	$7,(%ecx)
	orl	%edx,(%ecx)
	movl	%eax,%edx
	shrl	$29,%edx
	andb	$254,4(%ecx)
	orb	%dl,4(%ecx)
	shll	$2,%eax
	sarl	$2,%eax
	movl	16(%ebp),%eax
	pushl	%eax
	movl	20(%ebp),%eax
	popl	%ecx
	andl	$1048575,%eax
	movl	%eax,%edx
	andw	$0,(%ecx)
	orw	%dx,(%ecx)
	shrl	$16,%edx
	andb	$240,2(%ecx)
	orb	%dl,2(%ecx)
	shll	$12,%eax
	sarl	$12,%eax
.L4:
	leave
	ret
.L3:
	.size	write,.L3-write
	.text
	.globl	change
	.type	change,@function
change:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	pushl	%eax
	movzbl	4(%eax),%edx
	movl	(%eax),%eax
	shrdl	$3,%edx,%eax
	shll	$2,%eax
	sarl	$2,%eax
	addl	$3,%eax
	popl	%ecx
	andl	$1073741823,%eax
	movl	%eax,%edx
	shll	$3,%edx
	andl	$7,(%ecx)
	orl	%edx,(%ecx)
	movl	%eax,%edx
	shrl	$29,%edx
	andb	$254,4(%ecx)
	orb	%dl,4(%ecx)
	shll	$2,%eax
	sarl	$2,%eax
	movl	12(%ebp),%eax
	movl	%eax,%ecx
	movzbl	2(%ecx),%edx
	movzwl	(%ecx),%eax
	shll	$16,%edx
	orl	%edx,%eax
	shll	$12,%eax
	sarl	$12,%eax
	subl	$1,%eax
	andl	$1048575,%eax
	movl	%eax,%edx
	andw	$0,(%ecx)
	orw	%dx,(%ecx)
	shrl	$16,%edx
	andb	$240,2(%ecx)
	orb	%dl,2(%ecx)
	shll	$12,%eax
	sarl	$12,%eax
	movl	8(%ebp),%eax
	movl	%eax,%ecx
	movzbl	4(%ecx),%edx
	movl	(%ecx),%eax
	shrdl	$3,%edx,%eax
	shll	$2,%eax
	sarl	$2,%eax
	pushl	%eax
	addl	$1,%eax
	andl	$1073741823,%eax
	movl	%eax,%edx
	shll	$3,%edx
	andl	$7,(%ecx)
	orl	%edx,(%ecx)
	movl	%eax,%edx
	shrl	$29,%edx
	andb	$254,4(%ecx)
	orb	%dl,4(%ecx)
	shll	$2,%eax
	sarl	$2,%eax
	popl	%eax
	pushl	%eax
	movl	12(%ebp),%eax
	pushl	%eax
	movl	$7,%eax
	popl	%ecx
	andl	$1048575,%eax
	movl	%eax,%edx
	andw	$0,(%ecx)
	orw	%dx,(%ecx)
	shrl	$16,%edx
	andb	$240,2(%ecx)
	orb	%dl,2(%ecx)
	shll	$12,%eax
	sarl	$12,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L6:
	leave
	ret
.L5:
	.size	change,.L5-change
	.data
	.globl	ma
	.type	ma,@object
	.size	ma,5
ma:
	.byte	1
	.byte	2
	.zero	3
	.data
	.globl	mb
	.balign	8
	.type	mb,@object
	.size	mb,16
mb:
	.long	1
	.long	0
	.byte	2
	.zero	7
	.data
	.globl	mc
	.balign	2
	.type	mc,@object
	.size	mc,8
mc:
	.long	131073
	.byte	0
	.byte	0
	.byte	3
	.zero	1
	.data
	.globl	md
	.balign	8
	.type	md,@object
	.size	md,16
md:
	.long	1
	.long	0
	.long	2
	.long	68157437
	.data
	.globl	t8
	.balign	8
	.type	t8,@object
	.size	t8,4
t8:
	.byte	8
	.zero	3
	.data
	.globl	msizes
	.balign	4
	.type	msizes,@object
	.size	msizes,20
msizes:
	.long	5
	.long	16
	.long	8
	.long	16
	.byte	4
	.zero	3
	.text
	.globl	members
	.type	members,@function
members:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$24,%esp
	movl	8(%ebp),%eax
	addl	$1,%eax
	movl	(%eax),%eax
	movl	%eax,-8(%ebp)
	movl	16(%ebp),%eax
	addl	$12,%eax
	pushl	%eax
	movl	12(%ebp),%eax
	addl	$8,%eax
	movl	(%eax),%eax
	popl	%ecx
	andl	$1048575,%eax
	movl	%eax,%edx
	andw	$0,(%ecx)
	orw	%dx,(%ecx)
	shrl	$16,%edx
	andb	$240,2(%ecx)
	orb	%dl,2(%ecx)
	shll	$12,%eax
	sarl	$12,%eax
	movl	-8(%ebp),%eax
	pushl	%eax
	movl	16(%ebp),%eax
	addl	$8,%eax
	movl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	16(%ebp),%eax
	addl	$12,%eax
	movzbl	2(%eax),%edx
	movzwl	(%eax),%eax
	shll	$16,%edx
	orl	%edx,%eax
	shll	$12,%eax
	sarl	$12,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L8:
	leave
	ret
.L7:
	.size	members,.L7-members
	.section	.note.GNU-stack,"",@progbits
