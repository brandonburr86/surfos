/* tests/host/ld fixture "gap": data, and more data of another name aligned to four pages. Whole pages lie
   between the two, so they are two program headers and the file does not carry the hole; the second header's
   alignment is the section's, and its place in the file is its address modulo that. */
    .text
    .globl _start
_start:
    movl $near, %eax
    movl $far, %eax
    ret
    .data
near:
    .long 1
    .section .datafar,"aw",@progbits
    .balign 16384
far:
    .long 2
