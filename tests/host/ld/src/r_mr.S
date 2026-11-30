/* tests/host/ld fixtures "same-1" to "same-4": a start that calls r and x; the weak name c comes from the
   library's own member that has r (r_wref.S, r_wdef.S), before the member that makes c a common symbol */
    .text
    .globl _start
_start:
    call r
    call x
    movl $1,%eax
    int $0x80
