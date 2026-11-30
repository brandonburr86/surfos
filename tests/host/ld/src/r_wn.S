/* tests/host/ld fixtures "weak-n1" to "weak-n3": a start that calls x and never names c. With r_wu.S and r_wd.S
   the three rows of a table: what c is before a library is read whose member (r_xc.S) makes it a common symbol
   and whose other member (r_def.S) defines it as data. GNU's ld takes r_def's member or not by the row and by
   where the members stand; tests/host/test_ld.c (test_weak_then_common) has the whole table. */
    .text
    .globl _start
_start:
    call x
    movl $1,%eax
    int $0x80
