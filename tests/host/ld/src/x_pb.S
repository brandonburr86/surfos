/* tests/host/ld fixture "pad-b": with x_z8.S again. Here read-only data comes first and .datafoo is aligned, and
   GNU's ld leaves .bss out without padding: z is at its unaligned start (ld_layout()'s two passes) */
    .text
    .globl _start
_start:
    movl $z, %eax
    ret
    .section .rodata,"a",@progbits
    .long 9
    .section .datafoo,"aw",@progbits
    .balign 4
    .globl d
d:
    .byte 1, 2, 3, 4, 5, 6, 7
