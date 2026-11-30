# The assembler's corpus: names set and set again, .file. Kept as written (oracle.py).
# What uses a name keeps the value the name had there; text before the first setting uses that first one.
	.file	"assign.c"
	.data
x = .
	.long	x
	.long	0
x = .
	.long	x
	.set	y, x
	.long	y
	.set	y, 7
	.long	y
	.long	fwd				# before any setting: the first one
fwd = .
	.long	fwd
	.long	0
fwd = .
	.long	fwd
	.long	num
num = 1
	.long	num
num = 2
	.long	num
num = .
	.long	num
num = 5
	.long	num
num = num + 1
	.long	num
num = num * 3 - 1
	.byte	num, num + 1
	.globl	gx
gx = .
	.long	gx
	.long	0
gx = .
	.long	gx
	.set	e, b-c				# differences in any order, and through each other
	.set	d, a-e
	.set	a, b-c
	.long	a, d
	.text
b:	nop
c:	nop
	.data
	.set	g, a+1				# (before b and c GNU as makes this 1: not kept here)
	.long	g, g+1
	.set	h, g
	.long	h
	.text
jx = .
	jmp	jx
	nop
jx = . + 1
	jmp	jx
	.weak	jx
	call	jx
	movl	$jx, %eax
lx = .
	movl	$lx, %eax
lx = lx + 2
	movl	$lx, %eax
	addl	$num, %eax
	.file	"second.c"
	.data
	.long	al				# an alias made before its target is first set
	.set	al, tg
tg = 1
	.long	al
tg = 2
	.long	al, tg
ord = 1						# a name set again keeps its place among the symbols
between:
	.long	ord
ord = 2
	.long	ord
	.globl	gord, gbetween
gord = .
gbetween:
	.long	gord
gord = .
	.section	.rodata.str1.1,"aMS",@progbits,1
mm = .						# a section whose strings the linker may merge
	.string	"ab"
mn:	.string	"cd"
	.data
	.long	mm
mm = mn
	.long	mm+1, mm, mn+1
	.file	"a\qb.c"				# an escape that is none: the character
	.file	"t\tab\\back\"q\101.c"
	.section	.note.GNU-stack			# a mark, not a note: PROGBITS
	.section	.note.other
	.long	1
