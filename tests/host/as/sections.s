# The assembler's corpus: sections, symbols, relocations, data and space. Kept as written (oracle.py).
	.file	"sections.c"
	.text
	.globl	main
	.type	main, @function
main:
	movl	$.LC0, %eax
	movl	$.LC1+2, %eax
	movl	$sfunc, %eax
	movl	$sfunc+3, %eax
	movl	$gdata, %eax
	movl	$gdata+1, %ecx
	movl	$ldata, %eax
	movl	ldata+4, %eax
	movl	$lbss, %eax
	movl	$lc1, %eax
	movl	cm1, %eax
	movl	$ms1, %eax
	movl	$ms1+1, %ecx
	movl	$.LM0, %eax
	movl	$.LM1+1, %eax
	movl	$und, %eax
	movl	und+8, %eax
	movl	$wk, %eax
	movl	$absval, %eax
	movl	$absval+1, %eax
	movl	absval, %eax
	movl	$alias1, %eax
	movl	$alias2, %eax
	movl	$galias, %eax
	movl	$aa2, %eax
	leal	und(%eax,%ebx,4), %ecx
	movl	$und - ., %eax
	movl	$sfunc - main, %eax
	addl	$sfunc - main, %eax
	cmpl	$.LC1 - .LC0, %eax
	call	sfunc
	call	main
	call	und
	call	wk
	call	hid
	call	alias1
	.size	main, .-main
	.type	sfunc, @function
sfunc:	ret
	.size	sfunc, .-sfunc
	.weak	wk
	.type	wk, %function
wk:	ret
	.globl	hid
	.hidden	hid
hid:	ret
	.global	prot ; .protected prot
prot:	ret
	.globl	intr ; .internal intr
intr:	ret
	.globl	two, three
two: three:	ret
	.section	.rodata
.LC0:	.string	"abc"
.LC1:	.string	"defg"
	.align	4
tab:	.long	.LC0, .LC1, main, sfunc, und, .LC1 - .LC0, . - tab, und - ., tab + 4, main - ., sfunc - .
	.type	tab, @object
	.size	tab, .-tab
	.section	.rodata.str1.1,"aMS",@progbits,1
ms1:
.LM0:	.string	"merge"
.LM1:	.string	"more"
	.data
ldata:	.long	1, 2
	.globl	gdata
	.type	gdata, "object"
	.size	gdata, 8
gdata:	.long	.LM0, .LM1+1
	.long	ms1, ms1+2, aa2
	.p2align 2
	.byte	1
	.balign	8, 0x55
	.byte	2
	.p2align 4,,2
	.byte	3
	.p2align 4,0xaa,14
	.byte	4
	.align	16
	.zero	3
	.skip	2, 0xff
	.space	2
	.space	70, 0x11
	.fill	3, 2, 0x1234
	.fill	2
	.fill	2, 4
	.fill	100, 1, 9
	.fill	2, 8, 0x12345678
	.fill	0, 4, 1
	.bss
	.byte	0
lbss:	.skip	10
	.align	8
lbss2:	.zero	4
	.long	0
	.local	lc1
	.comm	lc1, 10
	.local	lc2
	.comm	lc2, 100, 32
	.comm	cm1, 8
	.comm	cm2, 7, 4
	.comm	cm3, 1
	.comm	cm4, 3
	.comm	cm5, 300
	.lcomm	lcm1, 5
	.lcomm	lcm2, 16
	.lcomm	lcm3, 1
	.lcomm	lcm4, 3
	.globl	nouse
	.set	absval, 0x1234
	.set	alias1, sfunc
	.set	alias2, sfunc + 1
	.set	galias, main + 2
	.globl	galias
	.set	aa2, alias2 + 1
	.section	.text.startup,"ax",@progbits
	.globl	_start
_start:	call	main
	jmp	main
	jmp	sfunc
	.section	.mydata,"aw"
	.long	_start
	.section	.myro,"a",@progbits
	.long	1
	.section	.nonalloc
	.long	2
	.section	.note.test,"",@note
	.long	3
	.section	.bss.mine,"aw",@nobits
	.skip	16
	.section	.data.rel.x
	.long	main
	.section	.text.unlikely
	nop
	.pushsection	.rodata
	.byte	9
	.popsection
	nop
	.data
	.previous
	nop
	.text	0
	.data	0
	.section	"quoted",	"a"
	.byte	1
	.section	.bss.plain
	.skip	4
	.section	.rodata.cst4
	.long	1
	.section	.init
	call	main
	.section	.fini
	ret
	.text
	.weak	wundef
	.hidden	hundef
	.type	tundef, @function
	call	wundef
	call	hundef
	call	tundef
	.long	wundef, hundef
late_g:	ret
	.globl	late_g
late_l:	ret
	.local	late_l
	.comm	cm1, 16
	.comm	cm1, 4
	.globl	lglob
	.lcomm	lglob, 4
	.size	late_g, 1
	.type	late_g, @function
	.type	onlytype, @object
	.size	onlysize, 4
	.hidden	onlyhidden
	.section	.note.GNU-stack,"",@progbits
