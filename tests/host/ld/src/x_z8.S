/* tests/host/ld fixture: an object whose only .bss is empty and aligned to 8 (pad-a, pad-b) */
    .bss
    .balign 8
    .globl z
z:
