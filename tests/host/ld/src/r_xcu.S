/* r_xc.S, asking for u besides: a name new to the link and undefined, for which GNU's ld walks a library again */
    .comm c,4,4
    .text
    .globl x
x:
    movl c,%ebx
    call u
    ret
