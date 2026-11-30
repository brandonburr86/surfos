/* tests/host/ld fixture "com-ifunc": "int c;" in a program, and a library whose member defines c as an indirect
   function (r_ifn.S). That is no data: GNU's ld does not take the member, and c stays a common symbol. */
    .text
    .globl _start
_start:
    movl c,%ebx
    movl $1,%eax
    int $0x80
    .comm c,4,4
