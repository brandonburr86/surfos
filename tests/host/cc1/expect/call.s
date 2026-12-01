	.text
	.globl	direct
	.type	direct,@function
direct:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	call	f0
	pushl	%eax
	subl	$8,%esp
	pushl	8(%ebp)
	call	f1
	addl	$12,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	subl	$8,%esp
	pushl	$5
	pushl	$4
	pushl	$3
	pushl	$2
	pushl	8(%ebp)
	call	f5
	addl	$28,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L2:
	leave
	ret
.L1:
	.size	direct,.L1-direct
	.text
	.globl	nested
	.type	nested,@function
nested:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	subl	$12,%esp
	pushl	8(%ebp)
	call	f1
	addl	$4,%esp
	pushl	%eax
	subl	$12,%esp
	subl	$4,%esp
	call	f0
	addl	$4,%esp
	pushl	%eax
	pushl	$3
	subl	$8,%esp
	pushl	$2
	call	f1
	addl	$12,%esp
	pushl	%eax
	pushl	8(%ebp)
	subl	$4,%esp
	call	f0
	addl	$4,%esp
	pushl	%eax
	call	f5
	addl	$32,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	call	f1
	addl	$16,%esp
.L4:
	leave
	ret
.L3:
	.size	nested,.L3-nested
	.text
	.globl	floats
	.type	floats,@function
floats:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	subl	$8,%esp
	fldl	8(%ebp)
	flds	16(%ebp)
	fmulp	%st,%st(1)
	subl	$12,%esp
	fstpt	(%esp)
	flds	16(%ebp)
	subl	$4,%esp
	fstps	(%esp)
	fldl	8(%ebp)
	subl	$8,%esp
	fstpl	(%esp)
	call	fd
	addl	$32,%esp
	subl	$12,%esp
	fstpt	(%esp)
	subl	$12,%esp
	flds	.LC7
	subl	$12,%esp
	fstpt	(%esp)
	flds	.LC8
	subl	$4,%esp
	fstps	(%esp)
	fld1
	subl	$8,%esp
	fstpl	(%esp)
	call	fd
	addl	$36,%esp
	fldt	(%esp)
	addl	$12,%esp
	faddp	%st,%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
.L6:
	leave
	ret
.L5:
	.size	floats,.L5-floats
	.section	.rodata
	.balign	4
.LC7:
	.long	1077936128
	.section	.rodata
	.balign	4
.LC8:
	.long	1073741824
	.text
	.globl	longs
	.type	longs,@function
longs:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	subl	$4,%esp
	pushl	$120
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	pushl	%edx
	pushl	%eax
	call	fl
	addl	$16,%esp
	pushl	%edx
	pushl	%eax
	subl	$12,%esp
	pushl	$2
	movl	$1,%eax
	movl	$0,%edx
	pushl	%edx
	pushl	%eax
	call	fl
	addl	$24,%esp
	addl	(%esp),%eax
	adcl	4(%esp),%edx
	addl	$8,%esp
.L10:
	leave
	ret
.L9:
	.size	longs,.L9-longs
	.text
	.globl	structs
	.type	structs,@function
structs:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$72,%esp
	movl	16(%ebp),%eax
	pushl	%eax
	subl	$12,%esp
	movl	16(%ebp),%eax
	subl	$28,%esp
	movl	%esp,%ecx
	pushl	%esi
	pushl	%edi
	movl	%eax,%esi
	movl	%ecx,%edi
	movl	$7,%ecx
	rep movsl
	leal	-28(%edi),%eax
	popl	%edi
	popl	%esi
	leal	-28(%ebp),%eax
	pushl	%eax
	call	fw
	addl	$40,%esp
	leal	-28(%ebp),%eax
	popl	%ecx
	pushl	%esi
	pushl	%edi
	movl	%eax,%esi
	movl	%ecx,%edi
	movl	$7,%ecx
	rep movsl
	leal	-28(%edi),%eax
	popl	%edi
	popl	%esi
	pushl	$3
	leal	8(%ebp),%eax
	subl	$8,%esp
	movl	%esp,%ecx
	movl	(%eax),%edx
	movl	%edx,(%ecx)
	movl	4(%eax),%edx
	movl	%edx,4(%ecx)
	movl	%ecx,%eax
	leal	-36(%ebp),%eax
	pushl	%eax
	call	fp
	addl	$12,%esp
	leal	-36(%ebp),%eax
	movl	(%eax),%eax
	pushl	%eax
	subl	$12,%esp
	pushl	$2
	subl	$12,%esp
	pushl	$1
	leal	8(%ebp),%eax
	subl	$8,%esp
	movl	%esp,%ecx
	movl	(%eax),%edx
	movl	%edx,(%ecx)
	movl	4(%eax),%edx
	movl	%edx,4(%ecx)
	movl	%ecx,%eax
	leal	-44(%ebp),%eax
	pushl	%eax
	call	fp
	addl	$24,%esp
	leal	-44(%ebp),%eax
	subl	$8,%esp
	movl	%esp,%ecx
	movl	(%eax),%edx
	movl	%edx,(%ecx)
	movl	4(%eax),%edx
	movl	%edx,4(%ecx)
	movl	%ecx,%eax
	leal	-52(%ebp),%eax
	pushl	%eax
	call	fp
	addl	$24,%esp
	leal	-52(%ebp),%eax
	addl	$4,%eax
	movl	(%eax),%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L12:
	leave
	ret
.L11:
	.size	structs,.L11-structs
	.text
	.globl	variadic
	.type	variadic,@function
variadic:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$24,%esp
	movl	$0,-8(%ebp)
	movl	$0,-4(%ebp)
	movl	$1,%eax
	movl	%eax,-8(%ebp)
	movl	$2,%eax
	movl	%eax,-4(%ebp)
	leal	-8(%ebp),%eax
	subl	$8,%esp
	movl	%esp,%ecx
	movl	(%eax),%edx
	movl	%edx,(%ecx)
	movl	4(%eax),%edx
	movl	%edx,4(%ecx)
	movl	%ecx,%eax
	flds	.LC15
	subl	$8,%esp
	fstpl	(%esp)
	movl	$.LC16,%eax
	pushl	%eax
	movl	24(%ebp),%edx
	movl	20(%ebp),%eax
	pushl	%edx
	pushl	%eax
	flds	16(%ebp)
	subl	$8,%esp
	fstpl	(%esp)
	movswl	12(%ebp),%eax
	pushl	%eax
	movsbl	8(%ebp),%eax
	pushl	%eax
	movl	$.LC17,%eax
	pushl	%eax
	call	fv
	addl	$48,%esp
.L14:
	leave
	ret
.L13:
	.size	variadic,.L13-variadic
	.section	.rodata
	.balign	4
.LC15:
	.long	1069547520
	.section	.rodata
.LC16:
	.ascii	"str\000"
	.section	.rodata
.LC17:
	.ascii	"x\000"
	.text
	.globl	indirect
	.type	indirect,@function
indirect:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	subl	$12,%esp
	pushl	12(%ebp)
	movl	8(%ebp),%eax
	call	*%eax
	addl	$16,%esp
	pushl	%eax
	subl	$8,%esp
	pushl	12(%ebp)
	movl	8(%ebp),%eax
	call	*%eax
	addl	$12,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	subl	$8,%esp
	pushl	12(%ebp)
	subl	$12,%esp
	pushl	12(%ebp)
	call	pick
	addl	$16,%esp
	call	*%eax
	addl	$12,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L19:
	leave
	ret
.L18:
	.size	indirect,.L18-indirect
	.text
	.globl	result
	.type	result,@function
result:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$24,%esp
	movl	12(%ebp),%eax
	movl	%eax,-8(%ebp)
	movl	12(%ebp),%eax
	negl	%eax
	movl	%eax,-4(%ebp)
	leal	-8(%ebp),%eax
	movl	8(%ebp),%ecx
	movl	(%eax),%edx
	movl	%edx,(%ecx)
	movl	4(%eax),%edx
	movl	%edx,4(%ecx)
	movl	%ecx,%eax
.L21:
	movl	8(%ebp),%eax
	leave
	ret	$4
.L20:
	.size	result,.L20-result
	.text
	.type	local,@function
local:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	addl	$1,%eax
.L23:
	leave
	ret
.L22:
	.size	local,.L22-local
	.text
	.globl	uses
	.type	uses,@function
uses:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	subl	$12,%esp
	pushl	8(%ebp)
	call	local
	addl	$16,%esp
	pushl	%eax
	subl	$8,%esp
	pushl	8(%ebp)
	call	local
	addl	$4,%esp
	pushl	%eax
	call	local
	addl	$12,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L25:
	leave
	ret
.L24:
	.size	uses,.L24-uses
	.text
	.type	only_here,@function
only_here:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	addl	$1,%eax
.L27:
	leave
	ret
.L26:
	.size	only_here,.L26-only_here
	.text
	.type	external,@function
external:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	addl	$2,%eax
.L29:
	leave
	ret
.L28:
	.size	external,.L28-external
	.globl	external
	.text
	.globl	inlines
	.type	inlines,@function
inlines:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	subl	$12,%esp
	pushl	8(%ebp)
	call	only_here
	addl	$16,%esp
	pushl	%eax
	subl	$8,%esp
	pushl	8(%ebp)
	call	external
	addl	$12,%esp
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L31:
	leave
	ret
.L30:
	.size	inlines,.L30-inlines
	.section	.note.GNU-stack,"",@progbits
