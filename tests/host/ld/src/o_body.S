/* tests/host/ld fixture "orphans", second object: sections of names user.ld does not have */
    .section .text.f,"ax",@progbits
    .globl f
f:
    movl $orphro, %eax
    movl $orphrw, %eax
    movl $orphbss, %eax
    call orphx
    call g
    ret
    .section .mycode,"ax",@progbits
    .globl orphx
orphx:
    ret
    .section .myro,"a",@progbits
orphro:
    .long 7
    .section .myrw,"aw",@progbits
    .p2align 3
orphrw:
    .long 8
    .section .mybss,"aw",@nobits
orphbss:
    .skip 12
    .section .myro2,"a",@progbits
    .long 9
