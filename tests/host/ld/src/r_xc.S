/* the libraries' member that has x and makes c a common symbol: "int c;" */
    .comm c,4,4
    .text
    .globl x
x:
    movl c,%ebx
    ret
