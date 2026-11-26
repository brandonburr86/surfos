/* tests/host/ld fixture "com-fn": a library's function called index, as a C library has (libfn.lib) */
    .text
    .globl index
    .type index,@function
index:
    ret
    .size index, .-index
