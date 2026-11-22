/* tests/host/ld fixture "edge-b": code, read-only data and zeroed data; .data is empty */
    .section .text.startup,"ax",@progbits
    .globl _start
_start:
    movl $bssvar, %eax
    movl $ro, %eax
    ret
    .section .rodata,"a",@progbits
ro:
    .long 5
    .section .bss.x,"aw",@nobits
    .p2align 2
bssvar:
    .skip 40
