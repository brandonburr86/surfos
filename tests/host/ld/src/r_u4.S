/* tests/host/ld fixture "gc-commons": the start, with r_u2.S and r_u3.S */
    .text
    .globl _start
_start:
    call live
    movl $v,%ebx
    movl $1,%eax
    int $0x80
    .comm unused,4096,4096
    .bss
    .globl v
v:
    .space 4
