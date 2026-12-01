/* SurfOS user library: the system call itself, 11/30/26 (the C toolchain, track rt, stage 2).

   long surf_syscall(long number, long a, long b, long c)   (surf.h)

   int 0x80 with the number in %eax and the arguments in %ebx, %ecx and %edx; the kernel's answer
   comes back in %eax as it is, -errno when the call failed. Until today this was a line of GCC's
   inline assembly in syscalls.c, which SurfOS's own compiler does not take; as a function in a
   file of its own it is the same for both compilers, and a program that makes a call the library
   has no wrapper for (wsettings: SYS_netctl) or makes one as an older library did (ptytest) calls
   it too. %ebx is the caller's to keep (the System V ABI for the i386), so it is saved here; the
   kernel gives every register but %eax back as it got it.

   Only instructions and directives SurfOS's own assembler takes, as setjmp.S. */
    .text
    .globl surf_syscall
    .type surf_syscall, @function
surf_syscall:
    pushl %ebx
    movl 8(%esp), %eax          /* the number */
    movl 12(%esp), %ebx
    movl 16(%esp), %ecx
    movl 20(%esp), %edx
    int $0x80
    popl %ebx
    ret
.Lsurf_syscall_end:
    .size surf_syscall, .Lsurf_syscall_end - surf_syscall
