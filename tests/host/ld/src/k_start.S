/* tests/host/ld fixture: libstart's member, the start file: nothing refers to _start but the linker */
    .text
    .globl _start
_start:
    call user
    ret
