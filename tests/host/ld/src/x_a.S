/* tests/host/ld fixture "edge-a": code and zeroed data only; .rodata and .data are empty */
    .section .text.startup,"ax",@progbits
    .globl _start
_start:
    movl $bssvar, %eax
    ret
    .section .bss.x,"aw",@nobits
    .p2align 2
bssvar:
    .skip 40
