/* tests/host/ld fixture "edge-e": code and read-only data in sections of other names, and nothing else */
    .section .text.startup,"ax",@progbits
    .globl _start
_start:
    movl $x, %eax
    movl $y, %eax
    ret
    .section .mycode,"ax",@progbits
y:
    ret
    .section .myro,"a",@progbits
x:
    .long 5
