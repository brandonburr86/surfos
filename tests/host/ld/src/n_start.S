/* tests/host/ld fixture "names": a program that asks for the names GNU's own script defines for a program's
   parts. user.ld does not define them; names.ld is user.ld with them added, for GNU's ld to link this. */
    .section .text.startup,"ax",@progbits
    .globl _start
_start:
    movl $etext, %eax
    movl $_etext, %eax
    movl $__etext, %eax
    movl $edata, %eax
    movl $_edata, %eax
    movl $__bss_start, %eax
    movl $end, %eax
    movl $_end, %eax
    movl $n_data, %eax
    movl $n_zero, %eax
    ret
    .section .rodata,"a",@progbits
    .ascii "read-only"
    .data
n_data:
    .long 1, 2, 3
    .byte 4
    .bss
    .p2align 3
n_zero:
    .skip 21
