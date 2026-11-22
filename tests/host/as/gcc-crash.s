	.file	"crash.c"
	.text
	.type	bad_pointer, @function
bad_pointer:
	pushl	%ebp
	movl	%esp, %ebp
	movl	$0, %eax
	movl	$1, (%eax)
	nop
	popl	%ebp
	ret
	.size	bad_pointer, .-bad_pointer
	.type	kernel_write, @function
kernel_write:
	pushl	%ebp
	movl	%esp, %ebp
	movl	$1048576, %eax
	movl	$1, (%eax)
	nop
	popl	%ebp
	ret
	.size	kernel_write, .-kernel_write
	.type	cli, @function
cli:
	pushl	%ebp
	movl	%esp, %ebp
#APP
# 9 "user/bin/crash.c" 1
	cli
# 0 "" 2
#NO_APP
	nop
	popl	%ebp
	ret
	.size	cli, .-cli
	.type	hlt, @function
hlt:
	pushl	%ebp
	movl	%esp, %ebp
#APP
# 10 "user/bin/crash.c" 1
	hlt
# 0 "" 2
#NO_APP
	nop
	popl	%ebp
	ret
	.size	hlt, .-hlt
	.type	io, @function
io:
	pushl	%ebp
	movl	%esp, %ebp
#APP
# 11 "user/bin/crash.c" 1
	inb $0x60, %al
# 0 "" 2
#NO_APP
	nop
	popl	%ebp
	ret
	.size	io, .-io
	.type	yield_gate, @function
yield_gate:
	pushl	%ebp
	movl	%esp, %ebp
#APP
# 12 "user/bin/crash.c" 1
	int $0x40
# 0 "" 2
#NO_APP
	nop
	popl	%ebp
	ret
	.size	yield_gate, .-yield_gate
	.section	.rodata
	.align 4
.LC0:
	.string	"write(1, 0x100000, 16) = %d (errno %d: %s)\n"
	.text
	.type	bad_syscall, @function
bad_syscall:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	subl	$4, %esp
	pushl	$16
	pushl	$1048576
	pushl	$1
	call	write
	addl	$16, %esp
	movl	%eax, -12(%ebp)
	movl	errno, %eax
	subl	$12, %esp
	pushl	%eax
	call	strerror
	addl	$16, %esp
	movl	errno, %edx
	pushl	%eax
	pushl	%edx
	pushl	-12(%ebp)
	pushl	$.LC0
	call	printf
	addl	$16, %esp
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	bad_syscall, .-bad_syscall
	.type	recurse, @function
recurse:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$520, %esp
	movl	8(%ebp), %eax
	movb	%al, -520(%ebp)
	cmpl	$0, 8(%ebp)
	je	.L9
	movl	8(%ebp), %eax
	decl	%eax
	subl	$12, %esp
	pushl	%eax
	call	recurse
	addl	$16, %esp
	movb	-520(%ebp), %dl
	movsbl	%dl, %edx
	addl	%edx, %eax
	jmp	.L11
.L9:
	movl	$0, %eax
.L11:
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	recurse, .-recurse
	.section	.rodata
.LC1:
	.string	"%d\n"
	.text
	.type	divide, @function
divide:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$24, %esp
	movl	$0, -12(%ebp)
	movl	-12(%ebp), %eax
	movl	%eax, %edx
	incl	%edx
	cmpl	$2, %edx
	setbe	%dl
	testb	%dl, %dl
	je	.L13
	jmp	.L14
.L13:
	movl	$0, %eax
.L14:
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC1
	call	printf
	addl	$16, %esp
	nop
	movl	%ebp, %esp
	popl	%ebp
	ret
	.size	divide, .-divide
	.section	.rodata
.LC2:
	.string	"help"
.LC3:
	.string	"null"
.LC4:
	.string	"kernel"
.LC5:
	.string	"cli"
.LC6:
	.string	"hlt"
.LC7:
	.string	"io"
.LC8:
	.string	"int40"
.LC9:
	.string	"efault"
.LC10:
	.string	"stack"
	.align 4
.LC11:
	.string	"deep recursion survived (stack grew), sum %d\n"
.LC12:
	.string	"div"
.LC13:
	.string	"loop"
	.align 4
.LC14:
	.string	"usage: crash null|kernel|cli|hlt|io|int40|efault|stack|div|loop\n"
	.align 4
.LC15:
	.string	"crash: still alive after %s?!\n"
	.text
	.globl	main
	.type	main, @function
main:
	leal	4(%esp), %ecx
	andl	$-16, %esp
	pushl	-4(%ecx)
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ecx
	subl	$20, %esp
	movl	%ecx, %eax
	cmpl	$1, (%eax)
	jle	.L16
	movl	4(%eax), %eax
	movl	4(%eax), %eax
	jmp	.L17
.L16:
	movl	$.LC2, %eax
.L17:
	movl	%eax, -12(%ebp)
	subl	$8, %esp
	pushl	$.LC3
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L18
	call	bad_pointer
	jmp	.L19
.L18:
	subl	$8, %esp
	pushl	$.LC4
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L20
	call	kernel_write
	jmp	.L19
.L20:
	subl	$8, %esp
	pushl	$.LC5
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L21
	call	cli
	jmp	.L19
.L21:
	subl	$8, %esp
	pushl	$.LC6
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L22
	call	hlt
	jmp	.L19
.L22:
	subl	$8, %esp
	pushl	$.LC7
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L23
	call	io
	jmp	.L19
.L23:
	subl	$8, %esp
	pushl	$.LC8
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L24
	call	yield_gate
	jmp	.L19
.L24:
	subl	$8, %esp
	pushl	$.LC9
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L25
	call	bad_syscall
	movl	$0, %eax
	jmp	.L26
.L25:
	subl	$8, %esp
	pushl	$.LC10
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L27
	subl	$12, %esp
	pushl	$2000
	call	recurse
	addl	$16, %esp
	subl	$8, %esp
	pushl	%eax
	pushl	$.LC11
	call	printf
	addl	$16, %esp
	movl	$0, %eax
	jmp	.L26
.L27:
	subl	$8, %esp
	pushl	$.LC12
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L28
	call	divide
	jmp	.L19
.L28:
	subl	$8, %esp
	pushl	$.LC13
	pushl	-12(%ebp)
	call	strcmp
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L29
.L30:
	jmp	.L30
.L29:
	subl	$12, %esp
	pushl	$.LC14
	call	printf
	addl	$16, %esp
	movl	$1, %eax
	jmp	.L26
.L19:
	subl	$8, %esp
	pushl	-12(%ebp)
	pushl	$.LC15
	call	printf
	addl	$16, %esp
	movl	$2, %eax
.L26:
	movl	-4(%ebp), %ecx
	movl	%ebp, %esp
	popl	%ebp
	leal	-4(%ecx), %esp
	ret
	.size	main, .-main
	.ident	"GCC: (Debian 12.2.0-14+deb12u1) 12.2.0"
	.section	.note.GNU-stack,"",@progbits
