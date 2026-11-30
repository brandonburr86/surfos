/* tests/host/ld fixture "gc-commons": code nothing reaches, and the common symbol only it refers to: both go */
    .section .text.dead,"ax",@progbits
    .globl dead
dead:
    movl deadc,%eax
    ret
    .comm deadc,64,64
