/* tests/host/ld fixture "gc-commons": code the start calls, and its common symbol: both stay */
    .section .text.live,"ax",@progbits
    .globl live
live:
    movl livec,%eax
    ret
    .comm livec,8,8
