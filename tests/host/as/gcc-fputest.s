	.file	"fputest.c"
	.text
	.type	has_cpuid, @function
has_cpuid:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$16, %esp
#APP
# 42 "user/bin/fputest.c" 1
	pushfl
	popl %edx
	movl %edx, %eax
	xorl $0x200000, %edx
	pushl %edx
	popfl
	pushfl
	popl %edx
	pushl %eax
	popfl
# 0 "" 2
#NO_APP
	movl	%edx, -4(%ebp)
	movl	%eax, -8(%ebp)
	movl	-4(%ebp), %eax
	xorl	-8(%ebp), %eax
	andl	$2097152, %eax
	testl	%eax, %eax
	setne	%al
	andl	$255, %eax
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	has_cpuid, .-has_cpuid
	.type	cpu_features, @function
cpu_features:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	subl	$16, %esp
	call	has_cpuid
	testl	%eax, %eax
	jne	.L4
	movl	$0, %eax
	jmp	.L5
.L4:
	movl	$0, %eax
#APP
# 51 "user/bin/fputest.c" 1
	cpuid
# 0 "" 2
#NO_APP
	movl	%eax, -8(%ebp)
	movl	%ebx, -12(%ebp)
	movl	%ecx, -16(%ebp)
	movl	%edx, -20(%ebp)
	cmpl	$0, -8(%ebp)
	jne	.L6
	movl	$0, %eax
	jmp	.L5
.L6:
	movl	$1, %eax
	movl	$0, %edx
	movl	%edx, %ecx
#APP
# 53 "user/bin/fputest.c" 1
	cpuid
# 0 "" 2
#NO_APP
	movl	%eax, -8(%ebp)
	movl	%ebx, -12(%ebp)
	movl	%ecx, -16(%ebp)
	movl	%edx, -20(%ebp)
	movl	-20(%ebp), %eax
.L5:
	addl	$16, %esp
	popl	%ebx
	popl	%ebp
	ret
	.size	cpu_features, .-cpu_features
	.section	.rodata
.LC1:
	.string	"%d"
	.text
	.type	dec, @function
dec:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$72, %esp
	movl	8(%ebp), %eax
	movl	%eax, -48(%ebp)
	movl	12(%ebp), %eax
	movl	%eax, -44(%ebp)
	movl	16(%ebp), %eax
	movl	%eax, -12(%ebp)
	movl	$0, -16(%ebp)
	fldz
	fcompl	-48(%ebp)
	fnstsw	%ax
	testb	$69, %ah
	jne	.L8
	movl	-12(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -12(%ebp)
	movb	$45, (%eax)
	fldl	-48(%ebp)
	fchs
	fstpl	-64(%ebp)
	movl	-64(%ebp), %eax
	movl	-60(%ebp), %edx
	movl	%eax, -48(%ebp)
	movl	%edx, -44(%ebp)
.L8:
	fldl	-48(%ebp)
	fnstcw	-50(%ebp)
	movw	-50(%ebp), %ax
	orb	$12, %ah
	movw	%ax, -52(%ebp)
	fldcw	-52(%ebp)
	fistpl	-28(%ebp)
	fldcw	-50(%ebp)
	fildl	-28(%ebp)
	fldl	-48(%ebp)
	fsubp	%st, %st(1)
	fstpl	-24(%ebp)
	subl	$4, %esp
	pushl	-28(%ebp)
	pushl	$.LC1
	pushl	-12(%ebp)
	call	sprintf
	addl	$16, %esp
	addl	%eax, -12(%ebp)
	fldz
	fldl	-24(%ebp)
	fucompp
	fnstsw	%ax
	andb	$69, %ah
	cmpb	$64, %ah
	je	.L11
	movl	-12(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -12(%ebp)
	movb	$46, (%eax)
	jmp	.L11
.L13:
	fldl	-24(%ebp)
	fldl	.LC2
	fmulp	%st, %st(1)
	fstpl	-24(%ebp)
	fldl	-24(%ebp)
	fnstcw	-50(%ebp)
	movw	-50(%ebp), %ax
	orb	$12, %ah
	movw	%ax, -52(%ebp)
	fldcw	-52(%ebp)
	fistpl	-64(%ebp)
	fldcw	-50(%ebp)
	movl	-64(%ebp), %eax
	leal	48(%eax), %ecx
	movl	-12(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -12(%ebp)
	movb	%cl, %dl
	movb	%dl, (%eax)
	fldl	-24(%ebp)
	fldcw	-52(%ebp)
	fistpl	-64(%ebp)
	fldcw	-50(%ebp)
	fildl	-64(%ebp)
	fldl	-24(%ebp)
	fsubp	%st, %st(1)
	fstpl	-24(%ebp)
.L11:
	fldz
	fldl	-24(%ebp)
	fucompp
	fnstsw	%ax
	andb	$69, %ah
	cmpb	$64, %ah
	je	.L12
	movl	-16(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -16(%ebp)
	cmpl	$8, %eax
	jle	.L13
.L12:
	movl	-12(%ebp), %eax
	movb	$0, (%eax)
	movl	16(%ebp), %eax
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	dec, .-dec
	.type	x87_sqrt, @function
x87_sqrt:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	movl	8(%ebp), %eax
	movl	%eax, -24(%ebp)
	movl	12(%ebp), %eax
	movl	%eax, -20(%ebp)
	fldl	-24(%ebp)
#APP
# 81 "user/bin/fputest.c" 1
	fsqrt
# 0 "" 2
#NO_APP
	fstpl	-8(%ebp)
	fldl	-8(%ebp)
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	x87_sqrt, .-x87_sqrt
	.type	sse2_math, @function
sse2_math:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$16, %esp
	movl	8(%ebp), %eax
	movl	12(%ebp), %edx
#APP
# 88 "user/bin/fputest.c" 1
	movsd 0(%eax), %xmm0
	movsd 8(%eax), %xmm1
	addsd %xmm1, %xmm0
	movsd %xmm0, 0(%edx)
	mulsd 16(%eax), %xmm0
	movsd %xmm0, 8(%edx)
	divsd 24(%eax), %xmm0
	movsd %xmm0, 16(%edx)
	sqrtsd %xmm1, %xmm2
	movsd %xmm2, 24(%edx)
	cvttsd2si 32(%eax), %eax
# 0 "" 2
#NO_APP
	movl	%eax, -4(%ebp)
	movl	16(%ebp), %eax
	movl	-4(%ebp), %edx
	movl	%edx, (%eax)
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	sse2_math, .-sse2_math
	.section	.rodata
.LC8:
	.string	""
.LC9:
	.string	"   WRONG"
	.align 4
.LC10:
	.string	"fputest: %s: 1.5 + 2.25 = %s, * 4 = %s, / 8 = %s, sqrt(2.25) = %s, (int)-2.5 = %d%s\n"
	.text
	.type	check, @function
check:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%edi
	pushl	%esi
	pushl	%ebx
	subl	$156, %esp
	movl	12(%ebp), %eax
	fldl	.LC4
	fldl	(%eax)
	fucompp
	fnstsw	%ax
	andb	$69, %ah
	xorb	$64, %ah
	jne	.L20
	movl	12(%ebp), %eax
	addl	$8, %eax
	fldl	.LC5
	fldl	(%eax)
	fucompp
	fnstsw	%ax
	andb	$69, %ah
	xorb	$64, %ah
	jne	.L20
	movl	12(%ebp), %eax
	addl	$16, %eax
	fldl	.LC6
	fldl	(%eax)
	fucompp
	fnstsw	%ax
	andb	$69, %ah
	xorb	$64, %ah
	jne	.L20
	movl	12(%ebp), %eax
	addl	$24, %eax
	fldl	.LC7
	fldl	(%eax)
	fucompp
	fnstsw	%ax
	andb	$69, %ah
	xorb	$64, %ah
	jne	.L20
	cmpl	$-2, 16(%ebp)
	jne	.L20
	movl	$1, %eax
	jmp	.L21
.L20:
	movl	$0, %eax
.L21:
	movl	%eax, -28(%ebp)
	cmpl	$0, -28(%ebp)
	je	.L22
	movl	$.LC8, -156(%ebp)
	jmp	.L23
.L22:
	movl	$.LC9, -156(%ebp)
.L23:
	movl	12(%ebp), %eax
	addl	$24, %eax
	fldl	(%eax)
	subl	$4, %esp
	leal	-148(%ebp), %eax
	addl	$72, %eax
	pushl	%eax
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	dec
	addl	$16, %esp
	movl	%eax, %edi
	movl	12(%ebp), %eax
	addl	$16, %eax
	fldl	(%eax)
	subl	$4, %esp
	leal	-148(%ebp), %eax
	addl	$48, %eax
	pushl	%eax
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	dec
	addl	$16, %esp
	movl	%eax, %esi
	movl	12(%ebp), %eax
	addl	$8, %eax
	fldl	(%eax)
	subl	$4, %esp
	leal	-148(%ebp), %eax
	addl	$24, %eax
	pushl	%eax
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	dec
	addl	$16, %esp
	movl	%eax, %ebx
	movl	12(%ebp), %eax
	fldl	(%eax)
	subl	$4, %esp
	leal	-148(%ebp), %eax
	pushl	%eax
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	dec
	addl	$16, %esp
	pushl	-156(%ebp)
	pushl	16(%ebp)
	pushl	%edi
	pushl	%esi
	pushl	%ebx
	pushl	%eax
	pushl	8(%ebp)
	pushl	$.LC10
	call	printf
	addl	$32, %esp
	movl	-28(%ebp), %eax
	leal	-12(%ebp), %esp
	popl	%ebx
	popl	%esi
	popl	%edi
	popl	%ebp
	ret
	.size	check, .-check
	.section	.rodata
	.align 4
.LC11:
	.string	"fputest: control words at the start: x87 0x%04x, MXCSR 0x%04x\n"
	.align 4
.LC12:
	.string	"fputest: control words at the start: x87 0x%04x (no SSE)\n"
	.align 4
.LC13:
	.string	"fputest: the stack is 16-aligned at main\n"
	.align 4
.LC14:
	.string	"fputest: the stack is not 16-aligned at main   WRONG\n"
.LC15:
	.string	"x87"
.LC16:
	.string	"SSE2"
	.align 4
.LC17:
	.string	"fputest: SSE2: not on this CPU\n"
.LC18:
	.string	"PASS"
.LC19:
	.string	"FAIL"
.LC20:
	.string	"FPUTEST %s\n"
	.text
	.type	results, @function
results:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$120, %esp
	fldl	in.3
	fstpl	-24(%ebp)
	fldl	in.3+8
	fstpl	-32(%ebp)
	fldl	in.3+16
	fstpl	-40(%ebp)
	fldl	in.3+24
	fstpl	-48(%ebp)
	fldl	in.3+32
	fstpl	-56(%ebp)
	call	cpu_features
	movl	%eax, -16(%ebp)
	movw	$0, -58(%ebp)
	movl	$0, -64(%ebp)
	movl	$1, -12(%ebp)
#APP
# 121 "user/bin/fputest.c" 1
	fnstcw -58(%ebp)
# 0 "" 2
#NO_APP
	movl	-16(%ebp), %eax
	andl	$33554432, %eax
	testl	%eax, %eax
	je	.L26
#APP
# 122 "user/bin/fputest.c" 1
	stmxcsr -64(%ebp)
# 0 "" 2
#NO_APP
.L26:
	movl	-16(%ebp), %eax
	andl	$33554432, %eax
	testl	%eax, %eax
	je	.L27
	movl	-64(%ebp), %edx
	movw	-58(%ebp), %ax
	andl	$65535, %eax
	subl	$4, %esp
	pushl	%edx
	pushl	%eax
	pushl	$.LC11
	call	printf
	addl	$16, %esp
	jmp	.L28
.L27:
	movw	-58(%ebp), %ax
	andl	$65535, %eax
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC12
	call	printf
	addl	$16, %esp
.L28:
	movw	-58(%ebp), %ax
	cmpw	$895, %ax
	jne	.L29
	movl	-16(%ebp), %eax
	andl	$33554432, %eax
	testl	%eax, %eax
	je	.L30
	movl	-64(%ebp), %eax
	cmpl	$8064, %eax
	jne	.L29
.L30:
	movl	$1, %eax
	jmp	.L31
.L29:
	movl	$0, %eax
.L31:
	movl	%eax, -12(%ebp)
	cmpl	$0, 8(%ebp)
	je	.L32
	subl	$12, %esp
	pushl	$.LC13
	call	printf
	addl	$16, %esp
	jmp	.L33
.L32:
	subl	$12, %esp
	pushl	$.LC14
	call	printf
	addl	$16, %esp
	movl	$0, -12(%ebp)
.L33:
	fldl	-24(%ebp)
	fldl	-32(%ebp)
	faddp	%st, %st(1)
	fstpl	-96(%ebp)
	fldl	-96(%ebp)
	fldl	-40(%ebp)
	fmulp	%st, %st(1)
	fstpl	-88(%ebp)
	fldl	-88(%ebp)
	fldl	-48(%ebp)
	fdivrp	%st, %st(1)
	fstpl	-80(%ebp)
	fldl	-32(%ebp)
	subl	$8, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	call	x87_sqrt
	addl	$16, %esp
	fstpl	-72(%ebp)
	fldl	-56(%ebp)
	fnstcw	-106(%ebp)
	movw	-106(%ebp), %ax
	orb	$12, %ah
	movw	%ax, -108(%ebp)
	fldcw	-108(%ebp)
	fistpl	-112(%ebp)
	fldcw	-106(%ebp)
	movl	-112(%ebp), %eax
	movl	%eax, -100(%ebp)
	movl	-100(%ebp), %eax
	subl	$4, %esp
	pushl	%eax
	leal	-96(%ebp), %eax
	pushl	%eax
	pushl	$.LC15
	call	check
	addl	$16, %esp
	testl	%eax, %eax
	je	.L34
	cmpl	$0, -12(%ebp)
	je	.L34
	movl	$1, %eax
	jmp	.L35
.L34:
	movl	$0, %eax
.L35:
	movl	%eax, -12(%ebp)
	movl	-16(%ebp), %eax
	andl	$67108864, %eax
	testl	%eax, %eax
	je	.L36
	subl	$4, %esp
	pushl	$32
	pushl	$0
	leal	-96(%ebp), %eax
	pushl	%eax
	call	memset
	addl	$16, %esp
	subl	$4, %esp
	leal	-100(%ebp), %eax
	pushl	%eax
	leal	-96(%ebp), %eax
	pushl	%eax
	pushl	$in.3
	call	sse2_math
	addl	$16, %esp
	movl	-100(%ebp), %eax
	subl	$4, %esp
	pushl	%eax
	leal	-96(%ebp), %eax
	pushl	%eax
	pushl	$.LC16
	call	check
	addl	$16, %esp
	testl	%eax, %eax
	je	.L37
	cmpl	$0, -12(%ebp)
	je	.L37
	movl	$1, %eax
	jmp	.L38
.L37:
	movl	$0, %eax
.L38:
	movl	%eax, -12(%ebp)
	jmp	.L39
.L36:
	subl	$12, %esp
	pushl	$.LC17
	call	printf
	addl	$16, %esp
.L39:
	cmpl	$0, -12(%ebp)
	je	.L40
	movl	$.LC18, %eax
	jmp	.L41
.L40:
	movl	$.LC19, %eax
.L41:
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC20
	call	printf
	addl	$16, %esp
	cmpl	$0, -12(%ebp)
	sete	%al
	andl	$255, %eax
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	results, .-results
	.section	.rodata
.LC23:
	.string	"the same bits"
.LC24:
	.string	"CHANGED"
.LC25:
	.string	" and 8 XMM registers"
.LC26:
	.string	" (no SSE)"
	.align 4
.LC27:
	.string	"fputest race: pid %d held 8 x87 registers%s across 300 ms of sleep: %s\n"
	.align 4
.LC28:
	.string	"fputest race: sleep %d, x87 control word 0x%04x (0x%04x), MXCSR 0x%04x (0x%04x)\n"
.LC29:
	.string	"FPUTEST race %s\n"
	.text
	.type	race, @function
race:
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%edi
	pushl	%esi
	pushl	%ebx
	subl	$60, %esp
	call	cpu_features
	movl	%eax, -36(%ebp)
	movl	-36(%ebp), %eax
	andl	$33554432, %eax
	testl	%eax, %eax
	setne	%al
	andl	$255, %eax
	movl	%eax, -40(%ebp)
	call	getpid
	movl	%eax, -44(%ebp)
	movl	$0, -28(%ebp)
	jmp	.L44
.L45:
	fildl	-44(%ebp)
	fldl	.LC21
	fmulp	%st, %st(1)
	fildl	-28(%ebp)
	faddp	%st, %st(1)
	fldl	.LC22
	faddp	%st, %st(1)
	movl	-28(%ebp), %eax
	addl	$16, %eax
	fstpl	in.2(,%eax,8)
	incl	-28(%ebp)
.L44:
	cmpl	$7, -28(%ebp)
	jle	.L45
	movl	$0, -28(%ebp)
	jmp	.L46
.L49:
	movl	-44(%ebp), %eax
	movb	%al, %dl
	movb	%dl, %al
	sall	$5, %eax
	subl	%edx, %eax
	movb	%al, -57(%ebp)
	movl	-28(%ebp), %eax
	movb	%al, %dl
	movb	%dl, %al
	sall	$3, %eax
	subl	%edx, %eax
	movb	%al, %bl
	movl	-28(%ebp), %eax
	testl	%eax, %eax
	jns	.L47
	addl	$15, %eax
.L47:
	sarl	$4, %eax
	movl	%eax, %ecx
	movl	-28(%ebp), %eax
	andl	$-2147483633, %eax
	testl	%eax, %eax
	jns	.L48
	decl	%eax
	orl	$-16, %eax
	incl	%eax
.L48:
	movb	-57(%ebp), %dl
	addl	%ebx, %edx
	sall	$4, %ecx
	addl	%ecx, %eax
	addl	$in.2, %eax
	movb	%dl, (%eax)
	incl	-28(%ebp)
.L46:
	cmpl	$127, -28(%ebp)
	jle	.L49
	movw	$3967, in.2+196
	movl	$32640, in.2+192
	subl	$4, %esp
	pushl	$208
	pushl	$0
	pushl	$out.1
	call	memset
	addl	$16, %esp
	cmpl	$0, -40(%ebp)
	je	.L50
	movl	$in.2, %edx
	movl	$out.1, %ecx
	movl	$15, %eax
	movl	$300, %ebx
	movl	%edx, %esi
	movl	%ecx, %edi
#APP
# 171 "user/bin/fputest.c" 1
	fldcw 196(%esi)
	fldl 184(%esi)
	fldl 176(%esi)
	fldl 168(%esi)
	fldl 160(%esi)
	fldl 152(%esi)
	fldl 144(%esi)
	fldl 136(%esi)
	fldl 128(%esi)
	ldmxcsr 192(%esi)
	movups 0(%esi), %xmm0
	movups 16(%esi), %xmm1
	movups 32(%esi), %xmm2
	movups 48(%esi), %xmm3
	movups 64(%esi), %xmm4
	movups 80(%esi), %xmm5
	movups 96(%esi), %xmm6
	movups 112(%esi), %xmm7
	int $0x80
	fstpl 128(%edi)
	fstpl 136(%edi)
	fstpl 144(%edi)
	fstpl 152(%edi)
	fstpl 160(%edi)
	fstpl 168(%edi)
	fstpl 176(%edi)
	fstpl 184(%edi)
	fnstcw 196(%edi)
	stmxcsr 192(%edi)
	movups %xmm0, 0(%edi)
	movups %xmm1, 16(%edi)
	movups %xmm2, 32(%edi)
	movups %xmm3, 48(%edi)
	movups %xmm4, 64(%edi)
	movups %xmm5, 80(%edi)
	movups %xmm6, 96(%edi)
	movups %xmm7, 112(%edi)
	
# 0 "" 2
#NO_APP
	movl	%eax, -32(%ebp)
	jmp	.L51
.L50:
	movl	$in.2, %edx
	movl	$out.1, %ecx
	movl	$15, %eax
	movl	$300, %ebx
	movl	%edx, %esi
	movl	%ecx, %edi
#APP
# 174 "user/bin/fputest.c" 1
	fldcw 196(%esi)
	fldl 184(%esi)
	fldl 176(%esi)
	fldl 168(%esi)
	fldl 160(%esi)
	fldl 152(%esi)
	fldl 144(%esi)
	fldl 136(%esi)
	fldl 128(%esi)
	int $0x80
	fstpl 128(%edi)
	fstpl 136(%edi)
	fstpl 144(%edi)
	fstpl 152(%edi)
	fstpl 160(%edi)
	fstpl 168(%edi)
	fstpl 176(%edi)
	fstpl 184(%edi)
	fnstcw 196(%edi)
	
# 0 "" 2
#NO_APP
	movl	%eax, -32(%ebp)
.L51:
#APP
# 176 "user/bin/fputest.c" 1
	fninit
# 0 "" 2
#NO_APP
	cmpl	$0, -32(%ebp)
	jne	.L52
	subl	$4, %esp
	pushl	$64
	pushl	$out.1+128
	pushl	$in.2+128
	call	memcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L52
	movl	out.1+196, %edx
	movl	in.2+196, %eax
	cmpw	%ax, %dx
	jne	.L52
	cmpl	$0, -40(%ebp)
	je	.L53
	subl	$4, %esp
	pushl	$128
	pushl	$out.1
	pushl	$in.2
	call	memcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L52
	movl	out.1+192, %edx
	movl	in.2+192, %eax
	cmpl	%eax, %edx
	jne	.L52
.L53:
	movl	$1, %eax
	jmp	.L54
.L52:
	movl	$0, %eax
.L54:
	movl	%eax, -48(%ebp)
	cmpl	$0, -48(%ebp)
	je	.L55
	movl	$.LC23, %edx
	jmp	.L56
.L55:
	movl	$.LC24, %edx
.L56:
	cmpl	$0, -40(%ebp)
	je	.L57
	movl	$.LC25, %eax
	jmp	.L58
.L57:
	movl	$.LC26, %eax
.L58:
	pushl	%edx
	pushl	%eax
	pushl	-44(%ebp)
	pushl	$.LC27
	call	printf
	addl	$16, %esp
	cmpl	$0, -48(%ebp)
	jne	.L59
	movl	in.2+192, %ebx
	movl	out.1+192, %ecx
	movl	in.2+196, %eax
	xorl	%edx, %edx
	movw	%ax, %dx
	movl	out.1+196, %eax
	andl	$65535, %eax
	subl	$8, %esp
	pushl	%ebx
	pushl	%ecx
	pushl	%edx
	pushl	%eax
	pushl	-32(%ebp)
	pushl	$.LC28
	call	printf
	addl	$32, %esp
.L59:
	cmpl	$0, -48(%ebp)
	je	.L60
	movl	$.LC18, %eax
	jmp	.L61
.L60:
	movl	$.LC19, %eax
.L61:
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC29
	call	printf
	addl	$16, %esp
	cmpl	$0, -48(%ebp)
	sete	%al
	andl	$255, %eax
	leal	-12(%ebp), %esp
	popl	%ebx
	popl	%esi
	popl	%edi
	popl	%ebp
	ret
	.size	race, .-race
	.section	.rodata
	.align 4
.LC30:
	.string	"fputest printf: \"%s\" gave [%s], not [%s]\n"
	.align 4
.LC32:
	.string	"fputest printf: %d formats, %d wrong; 1/3 as %%.6f is %.6f, as %%g %g, as %%e %e\n"
.LC33:
	.string	"FPUTEST printf %s\n"
	.text
	.type	formats, @function
formats:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$88, %esp
	movl	$0, -16(%ebp)
	movl	$0, -12(%ebp)
	jmp	.L64
.L66:
	movl	-12(%ebp), %eax
	sall	$4, %eax
	addl	$cases.0, %eax
	fldl	4(%eax)
	movl	-12(%ebp), %eax
	sall	$4, %eax
	addl	$cases.0, %eax
	movl	(%eax), %eax
	subl	$12, %esp
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	%eax
	pushl	$64
	leal	-80(%ebp), %eax
	pushl	%eax
	call	snprintf
	addl	$32, %esp
	movl	-12(%ebp), %eax
	sall	$4, %eax
	addl	$cases.0+12, %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	%eax
	leal	-80(%ebp), %eax
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	je	.L65
	movl	-12(%ebp), %eax
	sall	$4, %eax
	addl	$cases.0+12, %eax
	movl	(%eax), %edx
	movl	-12(%ebp), %eax
	sall	$4, %eax
	addl	$cases.0, %eax
	movl	(%eax), %eax
	pushl	%edx
	leal	-80(%ebp), %edx
	pushl	%edx
	pushl	%eax
	pushl	$.LC30
	call	printf
	addl	$16, %esp
	incl	-16(%ebp)
.L65:
	incl	-12(%ebp)
.L64:
	cmpl	$21, -12(%ebp)
	jle	.L66
	subl	$12, %esp
	fldl	.LC31
	leal	-8(%esp), %esp
	fstpl	(%esp)
	fldl	.LC31
	leal	-8(%esp), %esp
	fstpl	(%esp)
	fldl	.LC31
	leal	-8(%esp), %esp
	fstpl	(%esp)
	pushl	-16(%ebp)
	pushl	-12(%ebp)
	pushl	$.LC32
	call	printf
	addl	$48, %esp
	cmpl	$0, -16(%ebp)
	je	.L67
	movl	$.LC19, %eax
	jmp	.L68
.L67:
	movl	$.LC18, %eax
.L68:
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC33
	call	printf
	addl	$16, %esp
	cmpl	$0, -16(%ebp)
	setne	%al
	andl	$255, %eax
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	formats, .-formats
	.section	.rodata
.LC34:
	.string	"race"
.LC35:
	.string	"printf"
.LC36:
	.string	"usage: fputest [race|printf]\n"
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
	movl	%ecx, %ebx
	movl	(%ebx), %eax
	cmpl	$1, %eax
	jne	.L71
	movl	%ebx, %eax
	andl	$15, %eax
	testl	%eax, %eax
	sete	%al
	andl	$255, %eax
	subl	$12, %esp
	pushl	%eax
	call	results
	addl	$16, %esp
	jmp	.L72
.L71:
	movl	(%ebx), %eax
	cmpl	$2, %eax
	jne	.L73
	movl	4(%ebx), %eax
	addl	$4, %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	$.LC34
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L73
	call	race
	jmp	.L72
.L73:
	movl	(%ebx), %eax
	cmpl	$2, %eax
	jne	.L74
	movl	4(%ebx), %eax
	addl	$4, %eax
	movl	(%eax), %eax
	subl	$8, %esp
	pushl	$.LC35
	pushl	%eax
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L74
	call	formats
	jmp	.L72
.L74:
	movl	stderr, %eax
	subl	$8, %esp
	pushl	$.LC36
	pushl	%eax
	call	fprintf
	addl	$16, %esp
	movl	$2, %eax
.L72:
	leal	-8(%ebp), %esp
	popl	%ecx
	popl	%ebx
	popl	%ebp
	leal	-4(%ecx), %esp
	ret
	.size	main, .-main
	.section	.rodata
	.align 32
	.type	in.3, @object
	.size	in.3, 40
in.3:
	.long	0
	.long	1073217536
	.long	0
	.long	1073872896
	.long	0
	.long	1074790400
	.long	0
	.long	1075838976
	.long	0
	.long	-1073479680
	.local	in.2
	.comm	in.2,208,32
	.local	out.1
	.comm	out.1,208,32
.LC37:
	.string	"%f"
.LC38:
	.string	"1.500000"
.LC39:
	.string	"%.2f"
.LC40:
	.string	"3.14"
.LC41:
	.string	"%.0f"
.LC42:
	.string	"2"
.LC43:
	.string	"4"
.LC44:
	.string	"%8.3f|"
.LC45:
	.string	"  -2.500|"
.LC46:
	.string	"%-8.1f|"
.LC47:
	.string	"0.2     |"
.LC48:
	.string	"%+.1f"
.LC49:
	.string	"+10.0"
.LC50:
	.string	"%010.3f"
.LC51:
	.string	"-00002.500"
.LC52:
	.string	"-0.000000"
.LC53:
	.string	"%.3f"
.LC54:
	.string	"0.001"
.LC55:
	.string	"100000000000000000000.000000"
.LC56:
	.string	"%e"
.LC57:
	.string	"1.234568e+04"
.LC58:
	.string	"%.3E"
.LC59:
	.string	"1.000E+01"
.LC60:
	.string	"0.000000e+00"
.LC61:
	.string	"%g"
.LC62:
	.string	"0.0001234"
.LC63:
	.string	"1e+06"
.LC64:
	.string	"100000"
.LC65:
	.string	"1e-05"
.LC66:
	.string	"%#g"
.LC67:
	.string	"1.00000"
.LC68:
	.string	"%.17g"
.LC69:
	.string	"0.10000000000000001"
.LC70:
	.string	"%G"
.LC71:
	.string	"1.5E-10"
.LC72:
	.string	"0"
	.align 32
	.type	cases.0, @object
	.size	cases.0, 352
cases.0:
	.long	.LC37
	.long	0
	.long	1073217536
	.long	.LC38
	.long	.LC39
	.long	-266631570
	.long	1074340345
	.long	.LC40
	.long	.LC41
	.long	0
	.long	1074003968
	.long	.LC42
	.long	.LC41
	.long	0
	.long	1074528256
	.long	.LC43
	.long	.LC44
	.long	0
	.long	-1073479680
	.long	.LC45
	.long	.LC46
	.long	0
	.long	1070596096
	.long	.LC47
	.long	.LC48
	.long	515396076
	.long	1076095877
	.long	.LC49
	.long	.LC50
	.long	0
	.long	-1073479680
	.long	.LC51
	.long	.LC37
	.long	0
	.long	-2147483648
	.long	.LC52
	.long	.LC53
	.long	810889825
	.long	1061398826
	.long	.LC54
	.long	.LC37
	.long	2025163840
	.long	1142271773
	.long	.LC55
	.long	.LC56
	.long	-927712936
	.long	1086856406
	.long	.LC57
	.long	.LC58
	.long	-1841681977
	.long	1076101067
	.long	.LC59
	.long	.LC56
	.long	0
	.long	0
	.long	.LC60
	.long	.LC61
	.long	-306433891
	.long	1059073181
	.long	.LC62
	.long	.LC61
	.long	0
	.long	1093567616
	.long	.LC63
	.long	.LC61
	.long	0
	.long	1090021888
	.long	.LC64
	.long	.LC61
	.long	-1998362383
	.long	1055193269
	.long	.LC65
	.long	.LC66
	.long	0
	.long	1072693248
	.long	.LC67
	.long	.LC68
	.long	-1717986918
	.long	1069128089
	.long	.LC69
	.long	.LC70
	.long	-480129460
	.long	1038392743
	.long	.LC71
	.long	.LC61
	.long	0
	.long	0
	.long	.LC72
	.align 8
.LC2:
	.long	0
	.long	1076101120
	.align 8
.LC4:
	.long	0
	.long	1074659328
	.align 8
.LC5:
	.long	0
	.long	1076756480
	.align 8
.LC6:
	.long	0
	.long	1073610752
	.align 8
.LC7:
	.long	0
	.long	1073217536
	.align 8
.LC21:
	.long	0
	.long	1083129856
	.align 8
.LC22:
	.long	0
	.long	1070596096
	.align 8
.LC31:
	.long	1431655765
	.long	1070945621
	.ident	"GCC: (Debian 12.2.0-14+deb12u1) 12.2.0"
	.section	.note.GNU-stack,"",@progbits
