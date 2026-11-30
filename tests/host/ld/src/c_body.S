/* tests/host/ld fixture "commons": common symbols, which a linker gives room in .bss */
    .section .text.f,"ax",@progbits
    .globl f
f:
    movl $com1, %eax
    movl $com2, %eax
    movl $com3, %eax
    call g
    ret
    .comm com1,3,1
    .comm com2,64,32
    .comm com3,8,4
