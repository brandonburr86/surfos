/* tests/host/ld fixture: the entry of the programs "orphans" and "commons" */
    .section .text.startup,"ax",@progbits
    .globl _start
_start:
    movl $bssvar, %eax
    call f
    ret
    .section .bss.x,"aw",@nobits
    .p2align 5
bssvar:
    .skip 40
