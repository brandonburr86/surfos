/* tests/host/ld fixtures "weak-d1" to "weak-d3": the same start with a weak definition of c (the review's wd.S) */
    .text
    .globl _start
_start:
    call x
    movl $1,%eax
    int $0x80
    .data
    .weak c
    .type c,@object
    .size c,4
c:
    .long 9
