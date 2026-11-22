/* tests/host/ld fixture, and rootfs/share/ld/start.obj: the entry of the program the smoke test links on SurfOS.
   It needs no libsurf: main's value is the status (system call 1, exit, by int 0x80). */
    .section .text.startup,"ax",@progbits
    .globl _start
_start:
    call main
    movl %eax, %ebx
    movl $1, %eax
    int $0x80
1:  jmp 1b
    .section .note.GNU-stack,"",@progbits
