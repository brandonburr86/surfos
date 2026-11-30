/* r, with a weak reference to c */
    .text
    .globl r
    .weak c
r:
    movl $c,%eax
    ret
