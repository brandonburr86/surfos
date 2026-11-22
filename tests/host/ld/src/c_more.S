/* tests/host/ld fixture "commons", second object: com3 is larger and more aligned here */
    .comm com3,16,8
    .comm com0,4,4
    .globl g
    .text
g:
    movl $com0, %eax
    movl $com3, %eax
    ret
