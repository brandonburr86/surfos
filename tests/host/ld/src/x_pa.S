/* tests/host/ld fixture "pad-a": with x_z8.S, whose only .bss is empty and aligned to 8. Here GNU's ld keeps a .bss
   of four bytes of padding, and z is at the aligned place */
    .text
    .globl _start
_start:
    movl $z, %eax
    ret
    .section .datafoo,"aw",@progbits
    .globl d
d:
    .byte 1, 2, 3
