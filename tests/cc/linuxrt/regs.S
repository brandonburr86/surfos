/* The C toolchain's tests: do setjmp() and longjmp() give the registers back? (tests/cc/linuxrt/), 11/22/26.

   int setjmp_regs(void): 0 when a jump back brings longjmp()'s value, %ebx, %esi, %edi, %ebp and the
   stack pointer as they were at setjmp(); otherwise a bit for each that is wrong (1 the value, 2 %ebx,
   4 %esi, 8 %edi, 16 %ebp, 32 the stack pointer). C cannot ask this: GCC keeps nothing in a register
   across a setjmp(), and SurfOS's own compiler keeps nothing in one at all. */
    .text
    .globl setjmp_regs
    .type setjmp_regs, @function
setjmp_regs:
    pushl %ebp
    pushl %ebx
    pushl %esi
    pushl %edi
    subl $44, %esp              /* two arguments at 0, the jmp_buf at 16, the stack pointer's copy at 40 */
    movl %esp, 40(%esp)
    movl $0x11111111, %ebx
    movl $0x22222222, %esi
    movl $0x33333333, %edi
    movl $0x44444444, %ebp
    leal 16(%esp), %eax
    movl %eax, (%esp)
    call setjmp
    testl %eax, %eax
    jne 2f
    xorl %ebx, %ebx             /* the first return: lose all four, then jump back */
    xorl %esi, %esi
    xorl %edi, %edi
    xorl %ebp, %ebp
    leal 16(%esp), %eax
    movl %eax, (%esp)
    movl $5, 4(%esp)
    call longjmp
2:  xorl %ecx, %ecx             /* the second return */
    cmpl $5, %eax
    je 3f
    orl $1, %ecx
3:  cmpl $0x11111111, %ebx
    je 4f
    orl $2, %ecx
4:  cmpl $0x22222222, %esi
    je 5f
    orl $4, %ecx
5:  cmpl $0x33333333, %edi
    je 6f
    orl $8, %ecx
6:  cmpl $0x44444444, %ebp
    je 7f
    orl $16, %ecx
7:  cmpl %esp, 40(%esp)
    je 8f
    orl $32, %ecx
8:  movl %ecx, %eax
    addl $44, %esp
    popl %edi
    popl %esi
    popl %ebx
    popl %ebp
    ret
    .section .note.GNU-stack,"",@progbits
