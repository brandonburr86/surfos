/* tests/host/ld fixture "edge-f": code and data only, and data whose alignment is a whole page and more */
    .section .text.startup,"ax",@progbits
    .globl _start
_start:
    movl $d, %eax
    movl $big, %eax
    ret
    .data
d:
    .long 5
    .section .data.big,"aw",@progbits
    .p2align 13
big:
    .long 6
