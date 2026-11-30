/* tests/host/ld fixture: a section group (COMDAT), which ld refuses */
    .section .text.grouped,"axG",@progbits,grouped,comdat
    .globl grouped
grouped:
    ret
