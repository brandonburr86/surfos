/* tests/host/ld fixture "edge-d": zeroed data in a section of another name, with .data and .bss empty */
    .section .text.startup,"ax",@progbits
    .globl _start
_start:
    movl $bssvar, %eax
    movl $x, %eax
    ret
    .section .rodata,"a",@progbits
x:
    .long 5
    .section .mybss,"aw",@nobits
    .p2align 2
bssvar:
    .skip 40
