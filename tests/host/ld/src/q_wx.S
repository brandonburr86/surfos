/* tests/host/ld fixture "wcode": a section of another name that may be written and is code goes with the data */
    .text
    .globl _start
_start:
    movl $d, %eax
    call w
    ret
    .data
d:
    .long 1
    .section wcode,"awx",@progbits
w:
    ret
