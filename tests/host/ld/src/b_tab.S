/* tests/host/ld fixture "biased": symbols that lie outside their section, as an assembler writes a biased base
   and "table - 4". The format sets no bound on a symbol's value */
    .text
    .globl _start
_start:
    movl $biased, %eax
    movl $before, %ecx
    ret
    .data
    .globl table, biased, tend, before
table:
    .long 1, 2, 3, 4
tend:
    .set biased, table + 400
    .set before, table - 4
