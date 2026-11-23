/* The C toolchain's tests: a libsurf program's entry on Linux (tests/cc/linuxrt/), 11/22/26.

   user/libsurf/crt0.S with Linux's start of a program in place of SurfOS's: Linux leaves argc on
   the stack and argv's pointers themselves after it, then a null pointer and the environment's,
   where SurfOS leaves three words (argc, argv, envp). From there on it is the same: environ, a
   16-aligned stack at main's call, exit with what main returned.

   The stack is SurfOS's size: a program's stack there stops 4 MB below its top (mm/uvm.h's
   USER_STACK_MAX), and Linux gives 8. So the 4 MB under the first 4 are mapped away, with no
   access, before anything runs: a program that would end on SurfOS for want of stack ends
   here too (signal 11), and a frame of any size below 4 MB cannot step over the gap.

   linux_syscall() is the one place the shim meets Linux: int $0x80 with the number in %eax and
   the arguments in %ebx, %ecx, %edx, %esi, %edi and %ebp, the answer or -errno back in %eax. */
    .section .text.startup
    .globl _start
_start:
    movl %esp, %ebx
    addl $4095, %ebx
    andl $-4096, %ebx           /* the stack's top, to a page */
    subl $0x800000, %ebx        /* from 8 MB below it */
    movl $0x400000, %ecx        /* 4 MB */
    xorl %edx, %edx             /* PROT_NONE */
    movl $0x32, %esi            /* MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED */
    movl $-1, %edi
    xorl %ebp, %ebp
    movl $192, %eax             /* mmap2 */
    int $0x80
    movl (%esp), %eax           /* argc */
    leal 4(%esp), %ecx          /* argv */
    leal 8(%esp,%eax,4), %edx   /* envp: after argv's argc pointers and their null */
    movl %edx, environ
    andl $-16, %esp
    subl $4, %esp               /* 4 bytes and the three arguments: 16 at the call */
    pushl %edx
    pushl %ecx
    pushl %eax
    call main
    movl %eax, (%esp)           /* exit's argument, the stack still aligned */
    call exit
1:  jmp 1b

    .text
    .globl linux_syscall
    .type linux_syscall, @function
linux_syscall:                  /* long linux_syscall(long number, long a, long b, long c, long d, long e, long f) */
    pushl %ebx
    pushl %esi
    pushl %edi
    pushl %ebp
    movl 20(%esp), %eax
    movl 24(%esp), %ebx
    movl 28(%esp), %ecx
    movl 32(%esp), %edx
    movl 36(%esp), %esi
    movl 40(%esp), %edi
    movl 44(%esp), %ebp
    int $0x80
    popl %ebp
    popl %edi
    popl %esi
    popl %ebx
    ret
    .section .note.GNU-stack,"",@progbits
