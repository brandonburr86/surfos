	.text
	.globl	arith
	.type	arith,@function
arith:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	fldl	16(%ebp)
	faddp	%st,%st(1)
	fldl	8(%ebp)
	fldl	16(%ebp)
	fsubr	%st(1),%st
	fstp	%st(1)
	fmulp	%st,%st(1)
	fldl	8(%ebp)
	fldl	16(%ebp)
	fmulp	%st,%st(1)
	fdivr	%st(1),%st
	fstp	%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
.L2:
	leave
	ret
.L1:
	.size	arith,.L1-arith
	.text
	.globl	single
	.type	single,@function
single:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	flds	8(%ebp)
	flds	12(%ebp)
	fmulp	%st,%st(1)
	flds	.LC5
	faddp	%st,%st(1)
	subl	$8,%esp
	fstps	(%esp)
	flds	(%esp)
	addl	$8,%esp
.L4:
	leave
	ret
.L3:
	.size	single,.L3-single
	.section	.rodata
	.balign	4
.LC5:
	.long	1056964608
	.text
	.globl	extended
	.type	extended,@function
extended:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldt	8(%ebp)
	flds	.LC8
	fmulp	%st,%st(1)
	fld1
	fsubr	%st(1),%st
	fstp	%st(1)
.L7:
	leave
	ret
.L6:
	.size	extended,.L6-extended
	.section	.rodata
	.balign	4
.LC8:
	.long	1073741824
	.text
	.globl	compare
	.type	compare,@function
compare:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	fldl	16(%ebp)
	fucompp
	fnstsw	%ax
	sahf
	seta	%al
	movzbl	%al,%eax
	pushl	%eax
	fldl	8(%ebp)
	fldl	16(%ebp)
	fucompp
	fnstsw	%ax
	sahf
	setae	%al
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	fldl	8(%ebp)
	fldl	16(%ebp)
	fxch	%st(1)
	fucompp
	fnstsw	%ax
	sahf
	seta	%al
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	fldl	8(%ebp)
	fldl	16(%ebp)
	fxch	%st(1)
	fucompp
	fnstsw	%ax
	sahf
	setae	%al
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	fldl	8(%ebp)
	fldl	16(%ebp)
	fucompp
	fnstsw	%ax
	sahf
	sete	%al
	setnp	%cl
	andb	%cl,%al
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	fldl	8(%ebp)
	fldl	16(%ebp)
	fucompp
	fnstsw	%ax
	sahf
	setne	%al
	setp	%cl
	orb	%cl,%al
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L10:
	leave
	ret
.L9:
	.size	compare,.L9-compare
	.text
	.globl	truth
	.type	truth,@function
truth:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	fldz
	fucompp
	fnstsw	%ax
	sahf
	jp	.L15
	je	.L14
.L15:
	flds	16(%ebp)
	fldz
	fucompp
	fnstsw	%ax
	sahf
	jp	.L14
	jne	.L14
	movl	$1,%eax
	jmp	.L12
.L14:
.L13:
	fldl	8(%ebp)
	fldz
	fucompp
	fnstsw	%ax
	sahf
	jp	.L18
	je	.L16
.L18:
	movl	$2,%eax
	jmp	.L17
.L16:
	movl	$3,%eax
.L17:
.L12:
	leave
	ret
.L11:
	.size	truth,.L11-truth
	.text
	.globl	with_call
	.type	with_call,@function
with_call:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	subl	$12,%esp
	fstpt	(%esp)
	subl	$12,%esp
	fldl	16(%ebp)
	subl	$8,%esp
	fstpl	(%esp)
	call	g
	addl	$20,%esp
	fldl	8(%ebp)
	fmulp	%st,%st(1)
	fldt	(%esp)
	addl	$12,%esp
	faddp	%st,%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
.L20:
	leave
	ret
.L19:
	.size	with_call,.L19-with_call
	.text
	.globl	to_int
	.type	to_int,@function
to_int:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	subl	$12,%esp
	fnstcw	(%esp)
	movzwl	(%esp),%eax
	orl	$3072,%eax
	movw	%ax,2(%esp)
	fldcw	2(%esp)
	fistpl	4(%esp)
	fldcw	(%esp)
	movl	4(%esp),%eax
	addl	$12,%esp
	pushl	%eax
	flds	16(%ebp)
	subl	$12,%esp
	fnstcw	(%esp)
	movzwl	(%esp),%eax
	orl	$3072,%eax
	movw	%ax,2(%esp)
	fldcw	2(%esp)
	fistpl	4(%esp)
	fldcw	(%esp)
	movl	4(%esp),%eax
	addl	$12,%esp
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L22:
	leave
	ret
.L21:
	.size	to_int,.L21-to_int
	.text
	.globl	to_unsigned
	.type	to_unsigned,@function
to_unsigned:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	subl	$12,%esp
	fnstcw	(%esp)
	movzwl	(%esp),%eax
	orl	$3072,%eax
	movw	%ax,2(%esp)
	fldcw	2(%esp)
	fistpll	4(%esp)
	fldcw	(%esp)
	movl	4(%esp),%eax
	movl	8(%esp),%edx
	addl	$12,%esp
.L24:
	leave
	ret
.L23:
	.size	to_unsigned,.L23-to_unsigned
	.text
	.globl	to_long
	.type	to_long,@function
to_long:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	subl	$12,%esp
	fnstcw	(%esp)
	movzwl	(%esp),%eax
	orl	$3072,%eax
	movw	%ax,2(%esp)
	fldcw	2(%esp)
	fistpll	4(%esp)
	fldcw	(%esp)
	movl	4(%esp),%eax
	movl	8(%esp),%edx
	addl	$12,%esp
.L26:
	leave
	ret
.L25:
	.size	to_long,.L25-to_long
	.text
	.globl	to_ulong
	.type	to_ulong,@function
to_ulong:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldt	8(%ebp)
	flds	.LC29
	fucomp	%st(1)
	fnstsw	%ax
	sahf
	ja	.L30
	fsubs	.LC29
	subl	$12,%esp
	fnstcw	(%esp)
	movzwl	(%esp),%eax
	orl	$3072,%eax
	movw	%ax,2(%esp)
	fldcw	2(%esp)
	fistpll	4(%esp)
	fldcw	(%esp)
	movl	4(%esp),%eax
	movl	8(%esp),%edx
	addl	$12,%esp
	addl	$-2147483648,%edx
	jmp	.L31
.L30:
	subl	$12,%esp
	fnstcw	(%esp)
	movzwl	(%esp),%eax
	orl	$3072,%eax
	movw	%ax,2(%esp)
	fldcw	2(%esp)
	fistpll	4(%esp)
	fldcw	(%esp)
	movl	4(%esp),%eax
	movl	8(%esp),%edx
	addl	$12,%esp
.L31:
.L28:
	leave
	ret
.L27:
	.size	to_ulong,.L27-to_ulong
	.section	.rodata
	.balign	4
.LC29:
	.long	1593835520
	.text
	.globl	from_int
	.type	from_int,@function
from_int:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	pushl	%eax
	fildl	(%esp)
	addl	$4,%esp
	movl	12(%ebp),%eax
	pushl	$0
	pushl	%eax
	fildll	(%esp)
	addl	$8,%esp
	faddp	%st,%st(1)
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
	faddp	%st,%st(1)
	movl	28(%ebp),%edx
	movl	24(%ebp),%eax
	pushl	%edx
	pushl	%eax
	fildll	(%esp)
	addl	$8,%esp
	testl	%edx,%edx
	jns	.L35
	fadds	.LC34
.L35:
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
	faddp	%st,%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
.L33:
	leave
	ret
.L32:
	.size	from_int,.L32-from_int
	.section	.rodata
	.balign	4
.LC34:
	.long	1602224128
	.text
	.globl	round_to_float
	.type	round_to_float,@function
round_to_float:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	subl	$8,%esp
	fstps	(%esp)
	flds	(%esp)
	addl	$8,%esp
.L37:
	leave
	ret
.L36:
	.size	round_to_float,.L36-round_to_float
	.text
	.globl	compound
	.type	compound,@function
compound:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	pushl	%eax
	fldl	(%eax)
	subl	$12,%esp
	fstpt	(%esp)
	flds	.LC40
	fldt	(%esp)
	addl	$12,%esp
	faddp	%st,%st(1)
	popl	%ecx
	fstpl	(%ecx)
	movl	12(%ebp),%eax
	pushl	%eax
	flds	(%eax)
	subl	$12,%esp
	fstpt	(%esp)
	movl	8(%ebp),%eax
	fldl	(%eax)
	fldt	(%esp)
	addl	$12,%esp
	fmulp	%st,%st(1)
	subl	$8,%esp
	fstps	(%esp)
	flds	(%esp)
	addl	$8,%esp
	popl	%ecx
	fstps	(%ecx)
	movl	16(%ebp),%eax
	pushl	%eax
	movl	(%eax),%eax
	pushl	%eax
	fildl	(%esp)
	addl	$4,%esp
	subl	$8,%esp
	fstps	(%esp)
	flds	(%esp)
	addl	$8,%esp
	subl	$12,%esp
	fstpt	(%esp)
	movl	12(%ebp),%eax
	flds	(%eax)
	fldt	(%esp)
	addl	$12,%esp
	faddp	%st,%st(1)
	subl	$12,%esp
	fnstcw	(%esp)
	movzwl	(%esp),%eax
	orl	$3072,%eax
	movw	%ax,2(%esp)
	fldcw	2(%esp)
	fistpl	4(%esp)
	fldcw	(%esp)
	movl	4(%esp),%eax
	addl	$12,%esp
	popl	%ecx
	movl	%eax,(%ecx)
	movl	8(%ebp),%eax
	movl	%eax,%ecx
	fldl	(%ecx)
	fld1
	faddp	%st,%st(1)
	fstpl	(%ecx)
	movl	12(%ebp),%eax
	pushl	%eax
	flds	(%eax)
	subl	$12,%esp
	fstpt	(%esp)
	fld1
	fldt	(%esp)
	addl	$12,%esp
	fsub	%st(1),%st
	fstp	%st(1)
	popl	%ecx
	fstps	(%ecx)
.L39:
	leave
	ret
.L38:
	.size	compound,.L38-compound
	.section	.rodata
	.balign	4
.LC40:
	.long	1069547520
	.text
	.globl	constants
	.type	constants,@function
constants:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	.LC43
.L42:
	leave
	ret
.L41:
	.size	constants,.L41-constants
	.section	.rodata
	.balign	4
.LC43:
	.long	2281731484
	.long	2117592124
	.text
	.globl	classes
	.type	classes,@function
classes:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	fucomp	%st(0)
	fnstsw	%ax
	sahf
	setp	%al
	movzbl	%al,%eax
	pushl	%eax
	fldl	8(%ebp)
	fabs
	flds	.LC46
	fucompp
	fnstsw	%ax
	sahf
	sete	%al
	setnp	%cl
	andb	%cl,%al
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
	pushl	%eax
	fldl	8(%ebp)
	fabs
	flds	.LC46
	fucompp
	fnstsw	%ax
	sahf
	seta	%al
	movzbl	%al,%eax
	movl	%eax,%ecx
	popl	%eax
	addl	%ecx,%eax
.L45:
	leave
	ret
.L44:
	.size	classes,.L44-classes
	.section	.rodata
	.balign	4
.LC46:
	.long	2139095040
	.text
	.globl	negate
	.type	negate,@function
negate:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	fchs
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
.L48:
	leave
	ret
.L47:
	.size	negate,.L47-negate
	.text
	.globl	result
	.type	result,@function
result:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	fldl	16(%ebp)
	fmulp	%st,%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
.L50:
	leave
	ret
.L49:
	.size	result,.L49-result
	.text
	.globl	fresult
	.type	fresult,@function
fresult:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	flds	8(%ebp)
	flds	12(%ebp)
	faddp	%st,%st(1)
	subl	$8,%esp
	fstps	(%esp)
	flds	(%esp)
	addl	$8,%esp
.L52:
	leave
	ret
.L51:
	.size	fresult,.L51-fresult
	.text
	.globl	lresult
	.type	lresult,@function
lresult:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	fldl	16(%ebp)
	fmulp	%st,%st(1)
.L54:
	leave
	ret
.L53:
	.size	lresult,.L53-lresult
	.text
	.globl	written
	.type	written,@function
written:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	fldl	16(%ebp)
	faddp	%st,%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
	fldl	8(%ebp)
	fsubr	%st(1),%st
	fstp	%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
.L56:
	leave
	ret
.L55:
	.size	written,.L55-written
	.text
	.globl	kept
	.type	kept,@function
kept:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	fldl	16(%ebp)
	faddp	%st,%st(1)
	subl	$12,%esp
	fstpt	(%esp)
	subl	$12,%esp
	fldl	8(%ebp)
	subl	$8,%esp
	fstpl	(%esp)
	call	g
	addl	$20,%esp
	fldt	(%esp)
	addl	$12,%esp
	faddp	%st,%st(1)
	fldl	8(%ebp)
	fsubr	%st(1),%st
	fstp	%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
.L58:
	leave
	ret
.L57:
	.size	kept,.L57-kept
	.text
	.globl	wide_const
	.type	wide_const,@function
wide_const:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	fldl	8(%ebp)
	fldt	.LC61
	fmulp	%st,%st(1)
	flds	.LC62
	faddp	%st,%st(1)
	subl	$8,%esp
	fstpl	(%esp)
	fldl	(%esp)
	addl	$8,%esp
.L60:
	leave
	ret
.L59:
	.size	wide_const,.L59-wide_const
	.section	.rodata
	.balign	4
.LC61:
	.long	3435973837
	.long	3435973836
	.long	16379
	.section	.rodata
	.balign	4
.LC62:
	.long	1056964608
	.text
	.globl	rounded_int
	.type	rounded_int,@function
rounded_int:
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
	movl	16(%ebp),%edx
	movl	12(%ebp),%eax
	pushl	%edx
	pushl	%eax
	fildll	(%esp)
	addl	$8,%esp
	subl	$8,%esp
	fstps	(%esp)
	flds	(%esp)
	addl	$8,%esp
	faddp	%st,%st(1)
	subl	$8,%esp
	fstps	(%esp)
	flds	(%esp)
	addl	$8,%esp
.L64:
	leave
	ret
.L63:
	.size	rounded_int,.L63-rounded_int
	.section	.note.GNU-stack,"",@progbits
