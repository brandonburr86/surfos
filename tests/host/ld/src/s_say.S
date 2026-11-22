/* tests/host/ld fixture, and the member say.o of rootfs/share/ld/libsay.a: say(text) writes text to standard
   output (system call 2, write, by int 0x80: the number in eax, the arguments in ebx, ecx, edx) */
    .text
    .globl say
    .type say, @function
say:
    pushl %ebx
    movl 8(%esp), %ecx
    xorl %edx, %edx
1:  cmpb $0, (%ecx,%edx)
    je 2f
    incl %edx
    jmp 1b
2:  movl $2, %eax
    movl $1, %ebx
    int $0x80
    popl %ebx
    ret
    .size say, .-say
    .data
    .globl answer
    .type answer, @object
answer:
    .long 42
    .size answer, 4
    .section .note.GNU-stack,"",@progbits
