	.text
	.globl	dense
	.type	dense,@function
dense:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	cmpl	$6,%eax
	ja	.L7
	jmp	*.LC11(,%eax,4)
	jmp	.L7
.L1:
	movl	$10,%eax
	jmp	.L9
.L2:
	movl	$11,%eax
	jmp	.L9
.L3:
	movl	$12,%eax
	jmp	.L9
.L4:
	movl	$13,%eax
	jmp	.L9
.L5:
	movl	$15,%eax
	jmp	.L9
.L6:
	movl	$16,%eax
	jmp	.L9
.L7:
	movl	$-1,%eax
	jmp	.L9
.L10:
.L9:
	leave
	ret
.L8:
	.size	dense,.L8-dense
	.section	.rodata
	.balign	4
.LC11:
	.long	.L1
	.long	.L2
	.long	.L3
	.long	.L4
	.long	.L7
	.long	.L5
	.long	.L6
	.text
	.globl	sparse
	.type	sparse,@function
sparse:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	8(%ebp),%eax
	cmpl	$-100,%eax
	je	.L12
	cmpl	$7,%eax
	je	.L13
	cmpl	$1000000,%eax
	je	.L14
	jmp	.L17
.L12:
	movl	$1,%eax
	jmp	.L16
.L13:
	movl	$2,%eax
	jmp	.L16
.L14:
	movl	$3,%eax
	jmp	.L16
.L17:
	movl	$0,%eax
.L16:
	leave
	ret
.L15:
	.size	sparse,.L15-sparse
	.text
	.globl	offset
	.type	offset,@function
offset:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$24,%esp
	movl	$0,%eax
	movl	%eax,-4(%ebp)
	movl	8(%ebp),%eax
	subl	$100,%eax
	cmpl	$4,%eax
	ja	.L25
	jmp	*.LC26(,%eax,4)
	jmp	.L25
.L18:
	movl	-4(%ebp),%eax
	addl	$1,%eax
	movl	%eax,-4(%ebp)
.L19:
	movl	-4(%ebp),%eax
	addl	$1,%eax
	movl	%eax,-4(%ebp)
.L20:
	movl	-4(%ebp),%eax
	addl	$1,%eax
	movl	%eax,-4(%ebp)
.L21:
	movl	-4(%ebp),%eax
	addl	$1,%eax
	movl	%eax,-4(%ebp)
	jmp	.L25
.L22:
	movl	-4(%ebp),%eax
	addl	$10,%eax
	movl	%eax,-4(%ebp)
.L25:
	movl	-4(%ebp),%eax
.L24:
	leave
	ret
.L23:
	.size	offset,.L23-offset
	.section	.rodata
	.balign	4
.LC26:
	.long	.L18
	.long	.L19
	.long	.L20
	.long	.L21
	.long	.L22
	.text
	.globl	wide
	.type	wide,@function
wide:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	12(%ebp),%edx
	movl	8(%ebp),%eax
	cmpl	$1,%eax
	jne	.L33
	cmpl	$0,%edx
	je	.L27
.L33:
	cmpl	$0,%eax
	jne	.L34
	cmpl	$1,%edx
	je	.L28
.L34:
	jmp	.L29
.L27:
	movl	$1,%eax
	jmp	.L31
.L28:
	movl	$2,%eax
	jmp	.L31
.L29:
	movl	$0,%eax
	jmp	.L31
.L32:
.L31:
	leave
	ret
.L30:
	.size	wide,.L30-wide
	.text
	.globl	chars
	.type	chars,@function
chars:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movsbl	8(%ebp),%eax
	cmpl	$32,%eax
	je	.L40
	cmpl	$97,%eax
	je	.L35
	cmpl	$101,%eax
	je	.L36
	cmpl	$105,%eax
	je	.L37
	cmpl	$111,%eax
	je	.L38
	cmpl	$117,%eax
	je	.L39
	jmp	.L43
.L35:
.L36:
.L37:
.L38:
.L39:
	movl	$1,%eax
	jmp	.L42
.L40:
	movl	$2,%eax
	jmp	.L42
.L43:
	movl	$0,%eax
.L42:
	leave
	ret
.L41:
	.size	chars,.L41-chars
	.section	.note.GNU-stack,"",@progbits
