/* tests/host/ld fixture: hand-written sections: plain .text, .data and .bss, a weak reference to nothing,
   an absolute symbol */
    .text
    .globl asm_tail
    .type asm_tail, @function
asm_tail:
    movl $nowhere, %eax
    movl $magic, %eax
    movl asm_word, %eax
    ret
    .size asm_tail, .-asm_tail
    .weak nowhere
    .globl magic
    .set magic, 0x1234
    .data
    .globl asm_word
asm_word:
    .long asm_tail
    .long asm_room + 8
    .bss
    .p2align 4
    .globl asm_room
asm_room:
    .skip 48
    .section .note.GNU-stack,"",@progbits
