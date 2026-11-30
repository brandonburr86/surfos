/* tests/host/ld fixtures "weak-u1" to "weak-u3": the same start with a weak reference to c (the review's wu.S) */
    .text
    .globl _start
    .weak c
_start:
    call x
    movl $c,%ecx
    movl $1,%eax
    int $0x80
