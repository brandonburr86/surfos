/* tests/host/ld fixture "gc-unused": a common symbol nothing refers to, a page large. Under --gc-sections it has
   no room in the program: .bss is v's four bytes (the review's u.S). */
    .text
    .globl _start
_start:
    movl $v,%ebx
    movl $1,%eax
    int $0x80
    .comm unused,4096,4096
    .bss
    .globl v
v:
    .space 4
