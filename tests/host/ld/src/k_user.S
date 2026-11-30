/* tests/host/ld fixture "entry": a program whose start file is a library's member (libstart) */
    .text
    .globl user
user:
    ret
