/* tests/host/ld fixture: libk's member that defines limit outright */
    .data
    .balign 4
    .globl limit, k_taken
limit:
    .long 100
k_taken:
    .long 1
