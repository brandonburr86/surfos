/* r, with a weak definition of c */
    .text
    .globl r
r:
    ret
    .data
    .weak c
    .type c,@object
    .size c,4
c:
    .long 9
