# The assembler's corpus: which jumps are short. Kept as written (oracle.py).
	.text
	.globl	g1
f0:	nop
b1:	.skip	126			# backwards, 128 bytes: the last that a byte reaches
	jmp	b1
b2:	.skip	127
	jmp	b2
b3:	.skip	126
	je	b3
b4:	.skip	127
	jne	b4
	jmp	f1			# forwards, 127 and 128
	.skip	127
f1:	jmp	f2
	.skip	128
f2:	jg	f3
	.skip	127
f3:	jl	f4
	.skip	128
f4:
	jmp	c1			# the second jump grows, and pushes the first one's target out of reach
	.skip	100
	jmp	c2
	.skip	23
c1:	.skip	126
c2:	nop
	jmp	d1			# a chain of three
	.skip	110
	jmp	d2
	.skip	6
	jmp	d3
	.skip	5
d1:	.skip	121
d2:	.skip	125
d3:	nop
	jmp	a1			# an alignment in between
	.skip	100
	.p2align 4
	.skip	20
a1:	nop
	.p2align 5
	jmp	a2
	.balign	64
a2:	nop
	jmp	a3
	.skip	117
	.p2align 3
a3:	nop
	jmp	g1			# a global of this section, a weak one, one from elsewhere, another section
	je	g1
	jmp	w1
	je	w1
	jmp	undef1
	jbe	undef1
	jmp	other
	jc	other
	jmp	f0+1
	jmp	c2-1
	jmp	0x100
	jz	0x100
	call	f0
	call	g1
	call	w1
	call	undef1
	call	other
	call	f0+3
	call	0x100
l1:	loop	l1
	jecxz	l1
	loopne	l2
	loope	l1
	nop
l2:
g1:	ret
	.weak	w1
w1:	ret
	.section	.text.other,"ax",@progbits
other:	jmp	f0
	je	other
	jmp	other2
	.skip	300
other2:	ret
	.text
	nop
	.p2align 4,,7			# as GCC aligns a loop: only when it costs little
	jmp	m1
	.p2align 3
m1:	nop
	.p2align 4,,10
	.p2align 3
m2:	incl	%eax
	jne	m2
	.p2align 4,,2
	nop
	.p2align 4,0x90
	nop
	.balign	4, 0xcc, 2
	ret
	.p2align 8			# long runs of padding
	nop
	.p2align 12
	nop
	.p2align 4
	nop
	.p2align 5
	nop
	.p2align 6
	ret
	.p2align 7
