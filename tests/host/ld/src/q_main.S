/* tests/host/ld fixtures "com-fn" and "com-kinds": a program with tentative definitions (.comm, as a compiler
   writes "int index;") of names that a library defines too. A library's member is taken for such a symbol only
   when it defines the name as data; a function of that name in a library is another thing, and is left there. */
    .text
    .globl _start
_start:
    movl $1, index
    ret
    .comm index,4,4
