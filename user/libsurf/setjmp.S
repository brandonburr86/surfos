/* SurfOS user library: setjmp() and longjmp() (setjmp.h), 11/22/26 (the C toolchain).

   Written from the calling convention (the System V ABI for the i386): a function must give
   %ebx, %esi, %edi and %ebp back as it got them, so those four are what a caller may still
   hold when setjmp() returns for the second time; with the stack pointer as it will be after
   setjmp()'s own return and the address it returns to, they are all a jump back needs. The
   other registers are the caller's to lose across any call, and the floating point unit's
   stack is empty at a call.

   env:  0 %ebx   4 %esi   8 %edi   12 %ebp   16 %esp after the return   20 the return address

   Only instructions and directives SurfOS's own assembler takes (the toolchain's brief lists
   them), so libsurf can be built on SurfOS one day. */
    .text
    .globl setjmp
    .type setjmp, @function
setjmp:
    movl 4(%esp), %eax          /* env */
    movl %ebx, 0(%eax)
    movl %esi, 4(%eax)
    movl %edi, 8(%eax)
    movl %ebp, 12(%eax)
    leal 4(%esp), %ecx          /* the stack pointer once this call has returned */
    movl %ecx, 16(%eax)
    movl (%esp), %ecx           /* where it returns to */
    movl %ecx, 20(%eax)
    xorl %eax, %eax
    ret
.Lsetjmp_end:
    .size setjmp, .Lsetjmp_end - setjmp

    .globl longjmp
    .type longjmp, @function
longjmp:
    movl 4(%esp), %edx          /* env */
    movl 8(%esp), %eax          /* val: what setjmp() returns this time */
    testl %eax, %eax
    jne 1f
    movl $1, %eax               /* never 0: that is the first return's */
1:  movl 0(%edx), %ebx
    movl 4(%edx), %esi
    movl 8(%edx), %edi
    movl 12(%edx), %ebp
    movl 16(%edx), %esp
    jmp *20(%edx)
.Llongjmp_end:
    .size longjmp, .Llongjmp_end - longjmp
    .section .note.GNU-stack,"",@progbits
