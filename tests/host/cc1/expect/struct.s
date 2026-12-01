	.text
	.globl	get
	.type	get,@function
get:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	movl	(%eax),%eax
	pushl	%eax
	movl	8(%ebp),%eax
	addl	$8,%eax
	addl	$4,%eax
	movl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	addl	$16,%eax
	addl	$3,%eax
	movsbl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L2:
	leave
	ret
.L1:
	.size	get,.L1-get
	.text
	.globl	set
	.type	set,@function
set:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	pushl	%eax
	leal	12(%ebp),%eax
	popl	%ecx
	movl	(%eax),%edx
	movl	%edx,(%ecx)
	movl	4(%eax),%edx
	movl	%edx,4(%ecx)
	movl	%ecx,%eax
	movl	8(%ebp),%eax
	addl	$8,%eax
	pushl	%eax
	movl	8(%ebp),%eax
	popl	%ecx
	movl	(%eax),%edx
	movl	%edx,(%ecx)
	movl	4(%eax),%edx
	movl	%edx,4(%ecx)
	movl	%ecx,%eax
	movl	8(%ebp),%eax
	addl	$28,%eax
	pushl	%eax
	movl	12(%ebp),%eax
	pushl	%eax
	fildl	(%esp)
	addl	$4,%esp
	popl	%ecx
	fstpl	(%ecx)
.L4:
	leave
	ret
.L3:
	.size	set,.L3-set
	.text
	.globl	make
	.type	make,@function
make:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$24,%esp
	movl	$0,-8(%ebp)
	movl	$0,-4(%ebp)
	movl	12(%ebp),%eax
	movl	%eax,-8(%ebp)
	movl	16(%ebp),%eax
	movl	%eax,-4(%ebp)
	leal	-8(%ebp),%eax
	movl	8(%ebp),%ecx
	movl	(%eax),%edx
	movl	%edx,(%ecx)
	movl	4(%eax),%edx
	movl	%edx,4(%ecx)
	movl	%ecx,%eax
.L6:
	movl	8(%ebp),%eax
	leave
	ret	$4
.L5:
	.size	make,.L5-make
	.text
	.globl	copy
	.type	copy,@function
copy:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$56,%esp
	movl	12(%ebp),%eax
	leal	-36(%ebp),%ecx
	pushl	%esi
	pushl	%edi
	movl	%eax,%esi
	movl	%ecx,%edi
	movl	$9,%ecx
	rep movsl
	leal	-36(%edi),%eax
	popl	%edi
	popl	%esi
	leal	-20(%ebp),%eax
	addl	$0,%eax
	pushl	%eax
	movl	$0,%eax
	popl	%ecx
	movb	%al,(%ecx)
	leal	-36(%ebp),%eax
	movl	8(%ebp),%ecx
	pushl	%esi
	pushl	%edi
	movl	%eax,%esi
	movl	%ecx,%edi
	movl	$9,%ecx
	rep movsl
	leal	-36(%edi),%eax
	popl	%edi
	popl	%esi
.L8:
	movl	8(%ebp),%eax
	leave
	ret	$4
.L7:
	.size	copy,.L7-copy
	.text
	.globl	sum
	.type	sum,@function
sum:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	movl	20(%ebp),%ecx
	addl	%ecx,%eax
.L10:
	leave
	ret
.L9:
	.size	sum,.L9-sum
	.text
	.globl	through
	.type	through,@function
through:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$40,%esp
	subl	$4,%esp
	pushl	$2
	pushl	$1
	leal	-8(%ebp),%eax
	pushl	%eax
	call	make
	addl	$12,%esp
	leal	-8(%ebp),%eax
	leal	-16(%ebp),%ecx
	movl	(%eax),%edx
	movl	%edx,(%ecx)
	movl	4(%eax),%edx
	movl	%edx,4(%ecx)
	movl	%ecx,%eax
	subl	$4,%esp
	pushl	$4
	pushl	$3
	leal	-24(%ebp),%eax
	pushl	%eax
	call	make
	addl	$12,%esp
	leal	-24(%ebp),%eax
	subl	$8,%esp
	movl	%esp,%ecx
	movl	(%eax),%edx
	movl	%edx,(%ecx)
	movl	4(%eax),%edx
	movl	%edx,4(%ecx)
	movl	%ecx,%eax
	leal	-16(%ebp),%eax
	subl	$8,%esp
	movl	%esp,%ecx
	movl	(%eax),%edx
	movl	%edx,(%ecx)
	movl	4(%eax),%edx
	movl	%edx,4(%ecx)
	movl	%ecx,%eax
	call	sum
	addl	$16,%esp
	pushl	%eax
	pushl	$6
	pushl	$5
	leal	-32(%ebp),%eax
	pushl	%eax
	call	make
	addl	$8,%esp
	leal	-32(%ebp),%eax
	addl	$4,%eax
	movl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L12:
	leave
	ret
.L11:
	.size	through,.L11-through
	.text
	.globl	cell
	.type	cell,@function
cell:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	pushl	%eax
	flds	.LC15
	popl	%ecx
	fstps	(%ecx)
	movl	8(%ebp),%eax
	movl	(%eax),%eax
	pushl	%eax
	movl	8(%ebp),%eax
	addl	$5,%eax
	movsbl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L14:
	leave
	ret
.L13:
	.size	cell,.L13-cell
	.section	.rodata
	.balign	4
.LC15:
	.long	1069547520
	.text
	.globl	walk
	.type	walk,@function
walk:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$24,%esp
	movl	$0,%eax
	movl	%eax,-4(%ebp)
.L18:
	movl	8(%ebp),%eax
	testl	%eax,%eax
	je	.L20
	movl	-4(%ebp),%eax
	pushl	%eax
	movl	8(%ebp),%eax
	movl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	movl	%eax,-4(%ebp)
	movl	8(%ebp),%eax
	addl	$4,%eax
	movl	(%eax),%eax
	movl	%eax,8(%ebp)
.L19:
	jmp	.L18
.L20:
	movl	-4(%ebp),%eax
.L17:
	leave
	ret
.L16:
	.size	walk,.L16-walk
	.text
	.globl	local
	.type	local,@function
local:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$88,%esp
	pushl	%edi
	leal	-36(%ebp),%edi
	xorl	%eax,%eax
	movl	$9,%ecx
	rep stosl
	popl	%edi
	movl	$1,%eax
	movl	%eax,-36(%ebp)
	movl	$2,%eax
	movl	%eax,-32(%ebp)
	movl	$3,%eax
	movl	%eax,-28(%ebp)
	movl	$4,%eax
	movl	%eax,-24(%ebp)
	movl	$.LC23,%eax
	leal	-20(%ebp),%ecx
	movl	(%eax),%edx
	movl	%edx,(%ecx)
	movb	4(%eax),%dl
	movb	%dl,4(%ecx)
	movl	%ecx,%eax
	flds	.LC24
	fstpl	-8(%ebp)
	pushl	%edi
	leal	-60(%ebp),%edi
	xorl	%eax,%eax
	movl	$6,%ecx
	rep stosl
	popl	%edi
	movl	$1,%eax
	movl	%eax,-60(%ebp)
	movl	$2,%eax
	movl	%eax,-56(%ebp)
	movl	$5,%eax
	movl	%eax,-44(%ebp)
	movl	$6,%eax
	movl	%eax,-40(%ebp)
	movl	$0,-68(%ebp)
	movl	$0,-64(%ebp)
	flds	.LC25
	fstps	-68(%ebp)
	subl	$12,%esp
	leal	-36(%ebp),%eax
	pushl	%eax
	call	get
	addl	$16,%esp
	pushl	%eax
	leal	-60(%ebp),%eax
	addl	$16,%eax
	addl	$4,%eax
	movl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	movl	-68(%ebp),%ecx
	addl	%ecx,%eax
.L22:
	leave
	ret
.L21:
	.size	local,.L21-local
	.section	.rodata
.LC23:
	.ascii	"name\000"
	.section	.rodata
	.balign	4
.LC24:
	.long	1056964608
	.section	.rodata
	.balign	4
.LC25:
	.long	1073741824
	.section	.note.GNU-stack,"",@progbits
