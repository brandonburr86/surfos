/* tests/host/ld fixture "balign": .bss starts where user.ld puts it (ALIGN(4): here 0x40001010) and holds
   something aligned to 64. Its header's sh_addralign is what the start satisfies, 16, not 64. */
    .text
    .globl _start
_start:
    ret
    .data
d:
    .space 16
    .bss
    .balign 64
b:
    .space 4
