/* tests/host/ld fixture: the entry of the fixture programs, in .text.startup as crt0's is */
    .section .text.startup,"ax",@progbits
    .globl _start
_start:
    call main
    call asm_tail@PLT           /* R_386_PLT32, which ld takes as R_386_PC32 */
1:  jmp 1b
    .globl other_entry
other_entry:
    ret
    .section .note.GNU-stack,"",@progbits
