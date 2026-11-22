/* tests/host/ld fixture "edge-c": data in a section of another name, with .rodata and .data empty */
    .section .text.startup,"ax",@progbits
    .globl _start
_start:
    movl $bssvar, %eax
    movl $x, %eax
    ret
    .section .mydata,"aw",@progbits
x:
    .long 5
    .section .bss.x,"aw",@nobits
    .p2align 2
bssvar:
    .skip 40
