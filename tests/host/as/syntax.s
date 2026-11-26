# The assembler's corpus: how the text is read. Kept as written (oracle.py compares what GNU as
# and SurfOS's as make of it; syntax.expect holds GNU's).
/* C's comments too,
   over lines */
	.file	"syntax.c"
	.text
start:	nop ; nop				# two statements
	NOP
	MovL	%EAX, %ebx /* inside */ ; ret
lab1: lab2:	incl %eax
1:	jmp 1b
	jmp 1f
1:	jmp 1b
2:	jmp 2f
	jmp 1b
2:
10:	jmp 10b
	jmp 11f
11:
	movl	$'a, %eax
	movl	$'a', %eax
	movl	$'\n, %eax
	movl	$'#, %eax
	movl	$';, %eax ; nop
	movl	$'\\, %eax
	.byte	'a'# a closing quote, and a comment right after it
	.byte	'a';.byte 2
	movb	$'a'/* c */, %al
	.byte	''', 1, '', 2, '\'', 3, '"', 4, ' ', 5, ';, 6, '#, 7
	.ascii	"semi; hash# quote\" slash/* not a comment */"
	.ascii	"\101\x41\n\t\r\b\f\0\\\7\17\177"
	.asciz	"z", "y"
	.string	""
	.string "a" , "b"
	.long	1+2<<3, (1+2)<<3, 7/2, -7/2, 7%3, -7%3, 1|2&3, 6^3, ~0, -(-3), +5
	.long	0x10, 0X1f, 010, 0b101, 0B11, 0, 1 << 31, 3*4-2, 2-3*4, 100/7/2, 1<<2<<3
	.long	0xffffffff, -1, 0x80000000, 4294967295, 2 | 4 ^ 6 & 3, ~5 & 0xff, - 3 + 5
	.long	-8 >> 1, 0x80000000 >> 4, 1 << 40 >> 38, 1 << 32 >> 32
	.quad	0x123456789abcdef0, -1, 5-7, 1 << 63, 0xffffffffffffffff, 18446744073709551615
	.quad	-8 >> 1, -1 >> 60, 0x7fffffffffffffff / 3, -0x7fffffffffffffff % 1000, 1 << 62 >> 2
	.short	1, -1, 0xffff, 'A
	.word 2 ; .value 3 ; .hword 4 ; .2byte 5
	.int 5 ; .4byte 6
	.8byte 7
	.byte	1, 2 , 3,4
	.byte
	.long
_under: a.b: c$d: e1: .Llocal:
	.long	_under, a.b, c$d, e1, .Llocal
	.long	start + 4, 4 + start, start - 4, start+4-2, (start), start-(-4), -4 + start
	.long	lab2 - lab1, lab1 - lab2 + 100, . - start, start - ., e1 - start + 1
k = 5
	.set	m, k * 2 + 1
	.equ	n, m - 1
	.long	k, m, n
k = 6
	.long	k
	movl	$k, %eax
	addl	$k, %eax
	movl	k, %eax
	addl	$m, %ebx
	.long	later
	addl	$later, %eax
later = 77
	movl	$1,%eax
	movl $1 , %eax
	movl	( %ebx ) , %eax
	movl	4 ( %ebx , %ecx , 2 ), %eax
	movl	(%ebx,%ecx,), %eax
	movl	%eax,4(%ebx)
	jmp	* %eax
	jmp	*( %eax )
	fadd	%st ( 1 ) , %st
	fld	%st( 2 )
	rep	movsb
	rep ; stosl
	REP
	MOVSL
	lock	incl (%eax)
	.code32
	.att_syntax prefix
	.att_syntax
