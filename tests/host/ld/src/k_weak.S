/* tests/host/ld fixture: libk's member that defines "other" only weakly, and one that has it as a common symbol:
   neither is taken for a common symbol */
    .data
    .weak other
    .globl k_weak_taken
other:
    .long 7, 7
k_weak_taken:
    .long 1
