/* tests/host/ld fixture "rozero": zeroes of another name that may not be written come after .bss */
    .text
    .globl _start
_start:
    movl $d, %eax
    movl $b, %eax
    movl $z, %eax
    ret
    .data
d:
    .long 1
    .bss
    .balign 4
b:
    .space 8
    .section rozero,"a",@nobits
z:
    .space 8
