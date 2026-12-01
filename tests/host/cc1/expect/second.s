	.text
	.globl	cmp_sum
	.type	cmp_sum,@function
cmp_sum:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	flds	8(%ebp)
	fld1
	faddp	%st,%st(1)
	movl	12(%ebp),%eax
	pushl	%eax
	fildl	(%esp)
	addl	$4,%esp
	fucompp
	fnstsw	%ax
	sahf
	sete	%al
	setnp	%cl
	andb	%cl,%al
	movzbl	%al,%eax
.L2:
	leave
	ret
.L1:
	.size	cmp_sum,.L1-cmp_sum
	.text
	.globl	cmp_object
	.type	cmp_object,@function
cmp_object:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	flds	8(%ebp)
	movl	12(%ebp),%eax
	pushl	%eax
	fildl	(%esp)
	addl	$4,%esp
	subl	$8,%esp
	fstps	(%esp)
	flds	(%esp)
	addl	$8,%esp
	fucompp
	fnstsw	%ax
	sahf
	sete	%al
	setnp	%cl
	andb	%cl,%al
	movzbl	%al,%eax
.L4:
	leave
	ret
.L3:
	.size	cmp_object,.L3-cmp_object
	.text
	.globl	cmp_constant
	.type	cmp_constant,@function
cmp_constant:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	pushl	%eax
	fildl	(%esp)
	addl	$4,%esp
	fldl	.LC7
	fucompp
	fnstsw	%ax
	sahf
	seta	%al
	movzbl	%al,%eax
.L6:
	leave
	ret
.L5:
	.size	cmp_constant,.L5-cmp_constant
	.section	.rodata
	.balign	4
.LC7:
	.long	268435456
	.long	1097859072
	.text
	.globl	cmp_ull
	.type	cmp_ull,@function
cmp_ull:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	flds	.LC10
	fmulp	%st,%st(1)
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	pushl	%edx
	pushl	%eax
	fildll	(%esp)
	addl	$8,%esp
	testl	%edx,%edx
	jns	.L12
	fadds	.LC11
.L12:
	fucompp
	fnstsw	%ax
	sahf
	seta	%al
	movzbl	%al,%eax
.L9:
	leave
	ret
.L8:
	.size	cmp_ull,.L8-cmp_ull
	.section	.rodata
	.balign	4
.LC10:
	.long	1073741824
	.section	.rodata
	.balign	4
.LC11:
	.long	1602224128
	.text
	.globl	cmp_cast
	.type	cmp_cast,@function
cmp_cast:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	flds	.LC15
	fmulp	%st,%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
	movl	20(%ebp),%edx
	movl	16(%ebp),%eax
	pushl	%edx
	pushl	%eax
	fildll	(%esp)
	addl	$8,%esp
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
	fucompp
	fnstsw	%ax
	sahf
	seta	%al
	movzbl	%al,%eax
.L14:
	leave
	ret
.L13:
	.size	cmp_cast,.L13-cmp_cast
	.section	.rodata
	.balign	4
.LC15:
	.long	1073741824
	.text
	.globl	cmp_chosen
	.type	cmp_chosen,@function
cmp_chosen:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	flds	8(%ebp)
	movl	12(%ebp),%eax
	pushl	%eax
	fildl	(%esp)
	addl	$4,%esp
	fucompp
	fnstsw	%ax
	sahf
	sete	%al
	setnp	%cl
	andb	%cl,%al
	movzbl	%al,%eax
.L17:
	leave
	ret
.L16:
	.size	cmp_chosen,.L16-cmp_chosen
	.text
	.globl	call_before
	.type	call_before,@function
call_before:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	subl	$4,%esp
	pushl	$100
	flds	.LC20
	subl	$4,%esp
	fstps	(%esp)
	pushl	$1
	call	proto_first
	addl	$16,%esp
.L19:
	leave
	ret
.L18:
	.size	call_before,.L18-call_before
	.section	.rodata
	.balign	4
.LC20:
	.long	1048576000
	.text
	.globl	proto_first
	.type	proto_first,@function
proto_first:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	pushl	%eax
	fildl	(%esp)
	addl	$4,%esp
	subl	$8,%esp
	fstps	(%esp)
	flds	(%esp)
	addl	$8,%esp
	flds	12(%ebp)
	faddp	%st,%st(1)
	movl	16(%ebp),%eax
	pushl	%eax
	fildl	(%esp)
	addl	$4,%esp
	subl	$8,%esp
	fstps	(%esp)
	flds	(%esp)
	addl	$8,%esp
	faddp	%st,%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
.L22:
	leave
	ret
.L21:
	.size	proto_first,.L21-proto_first
	.text
	.globl	no_proto
	.type	no_proto,@function
no_proto:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	12(%ebp)
	fstps	12(%ebp)
	movl	8(%ebp),%eax
	pushl	%eax
	fildl	(%esp)
	addl	$4,%esp
	subl	$8,%esp
	fstps	(%esp)
	flds	(%esp)
	addl	$8,%esp
	flds	12(%ebp)
	faddp	%st,%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
.L24:
	leave
	ret
.L23:
	.size	no_proto,.L23-no_proto
	.text
	.globl	call_after
	.type	call_after,@function
call_after:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	subl	$4,%esp
	pushl	$100
	flds	.LC27
	subl	$4,%esp
	fstps	(%esp)
	pushl	$1
	call	proto_first
	addl	$16,%esp
	subl	$12,%esp
	fstpt	(%esp)
	subl	$8,%esp
	flds	.LC28
	subl	$8,%esp
	fstpl	(%esp)
	pushl	$1
	call	no_proto
	addl	$20,%esp
	fldt	(%esp)
	addl	$12,%esp
	faddp	%st,%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
.L26:
	leave
	ret
.L25:
	.size	call_after,.L25-call_after
	.section	.rodata
	.balign	4
.LC27:
	.long	1048576000
	.section	.rodata
	.balign	4
.LC28:
	.long	1048576000
	.text
	.globl	promoted
	.type	promoted,@function
promoted:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	fstps	8(%ebp)
	flds	8(%ebp)
	movsbl	16(%ebp),%eax
	pushl	%eax
	fildl	(%esp)
	addl	$4,%esp
	subl	$8,%esp
	fstps	(%esp)
	flds	(%esp)
	addl	$8,%esp
	faddp	%st,%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
.L30:
	leave
	ret
.L29:
	.size	promoted,.L29-promoted
	.text
	.globl	then_proto
	.type	then_proto,@function
then_proto:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	fstps	8(%ebp)
	flds	8(%ebp)
.L32:
	leave
	ret
.L31:
	.size	then_proto,.L31-then_proto
	.text
	.globl	call_then
	.type	call_then,@function
call_then:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	subl	$8,%esp
	flds	.LC35
	subl	$8,%esp
	fstpl	(%esp)
	call	then_proto
	addl	$16,%esp
.L34:
	leave
	ret
.L33:
	.size	call_then,.L33-call_then
	.section	.rodata
	.balign	4
.LC35:
	.long	1056964608
	.text
	.globl	nan_here
	.type	nan_here,@function
nan_here:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	flds	.LC38
.L37:
	leave
	ret
.L36:
	.size	nan_here,.L36-nan_here
	.section	.rodata
	.balign	4
.LC38:
	.long	4290772992
	.data
	.globl	nan_static
	.balign	4
	.type	nan_static,@object
	.size	nan_static,8
nan_static:
	.long	0
	.long	2146959360
	.data
	.globl	nan_minus
	.balign	4
	.type	nan_minus,@object
	.size	nan_minus,8
nan_minus:
	.long	0
	.long	4294443008
	.data
	.globl	doubled
	.balign	4
	.type	doubled,@object
	.size	doubled,4
doubled:
	.byte	5
	.zero	3
	.data
	.globl	own
	.balign	8
	.type	own,@object
	.size	own,16
own:
	.byte	1
	.zero	15
	.comm	pointer_in,4,4
	.section	.note.GNU-stack,"",@progbits
