	.data
	.globl	one
	.balign	4
	.type	one,@object
	.size	one,4
one:
	.byte	1
	.zero	3
	.data
	.balign	4
	.type	hidden,@object
	.size	hidden,4
hidden:
	.long	4294967294
	.section	.rodata
	.globl	fixed
	.balign	4
	.type	fixed,@object
	.size	fixed,4
fixed:
	.byte	42
	.zero	3
	.data
	.globl	text
	.type	text,@object
	.size	text,5
text:
	.ascii	"text"
	.zero	1
	.data
	.globl	padded
	.type	padded,@object
	.size	padded,10
padded:
	.ascii	"pad"
	.zero	7
	.data
	.globl	names
	.balign	4
	.type	names,@object
	.size	names,12
names:
	.long	.LC1
	.long	.LC2
	.zero	4
	.section	.rodata
.LC1:
	.ascii	"a\000"
	.section	.rodata
.LC2:
	.ascii	"bc\000"
	.data
	.globl	bytes
	.type	bytes,@object
	.size	bytes,13
bytes:
	.ascii	"\001\002\377"
	.zero	9
	.ascii	"\011"
	.data
	.globl	shorts
	.balign	2
	.type	shorts,@object
	.size	shorts,8
shorts:
	.byte	255
	.byte	255
	.byte	2
	.zero	5
	.data
	.globl	wide
	.balign	4
	.type	wide,@object
	.size	wide,8
wide:
	.long	1432778632
	.long	287454020
	.data
	.globl	f
	.balign	4
	.type	f,@object
	.size	f,4
f:
	.long	1069547520
	.data
	.globl	d
	.balign	4
	.type	d,@object
	.size	d,8
d:
	.long	2576980378
	.long	3216611737
	.data
	.globl	ld
	.balign	4
	.type	ld,@object
	.size	ld,12
ld:
	.long	0
	.long	2684354560
	.byte	0
	.byte	64
	.zero	2
	.data
	.globl	sparse
	.balign	4
	.type	sparse,@object
	.size	sparse,80
sparse:
	.zero	12
	.long	3
	.zero	52
	.byte	17
	.zero	11
	.data
	.globl	items
	.balign	4
	.type	items,@object
	.size	items,40
items:
	.long	65633
	.long	2
	.long	.LC3
	.long	0
	.long	1071644672
	.long	0
	.long	7
	.long	.LC4
	.zero	8
	.section	.rodata
.LC3:
	.ascii	"first\000"
	.section	.rodata
.LC4:
	.ascii	"second\000"
	.data
	.globl	ptr
	.balign	4
	.type	ptr,@object
	.size	ptr,4
ptr:
	.long	sparse+12
	.data
	.globl	mid
	.balign	4
	.type	mid,@object
	.size	mid,4
mid:
	.long	text+2
	.data
	.globl	far
	.balign	4
	.type	far,@object
	.size	far,4
far:
	.long	outside
	.data
	.balign	4
	.type	last,@object
	.size	last,4
last:
	.long	items+20
	.local	calls.1
	.comm	calls.1,4,4
	.data
	.balign	4
	.type	start.2,@object
	.size	start.2,4
start.2:
	.byte	5
	.zero	3
	.text
	.globl	get
	.type	get,@function
get:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	calls.1,%eax
	movl	start.2,%ecx
	addl	%ecx,%eax
	movl	%eax,calls.1
	movl	calls.1,%eax
	testl	%eax,%eax
	je	.L7
	movl	last,%eax
	jmp	.L8
.L7:
	movl	$0,%eax
.L8:
.L6:
	leave
	ret
.L5:
	.size	get,.L5-get
	.text
	.globl	use
	.type	use,@function
use:
	pushl	%ebp
	movl	%esp,%ebp
	subl	$8,%esp
	movl	hidden,%eax
	movl	quiet,%ecx
	addl	%ecx,%eax
	movl	zero,%ecx
	addl	%ecx,%eax
.L10:
	leave
	ret
.L9:
	.size	use,.L9-use
	.comm	zero,4,4
	.local	quiet
	.comm	quiet,4,4
	.comm	fn,4,4
	.section	.note.GNU-stack,"",@progbits
