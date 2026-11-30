/* tests/host/ld fixture: a relocation ld refuses by name (R_386_GOT32X) */
    .text
    .globl uses_got
uses_got:
    movl table@GOT(%ebx), %eax
    ret
