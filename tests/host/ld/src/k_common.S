/* tests/host/ld fixture: libk's member that has "other" as a common symbol too */
    .comm other,16,8
    .data
    .globl k_common_taken
k_common_taken:
    .long 1
