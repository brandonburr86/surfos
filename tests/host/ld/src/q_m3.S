/* tests/host/ld fixtures "lib-same" and "lib-before": a start that calls f, which a library has */
    .text
    .globl _start
_start:
    call f
    ret
