/* tests/host/ld fixture "pull": "int limit;" as the toolchain's compiler writes it, a common symbol. The library
   libk has "int limit = 100;": its member is taken for the common symbol, and the program sees 100 */
    .text
    .globl _start
_start:
    movl limit, %eax
    movl other, %ecx
    ret
    .comm limit,4,4
    .comm other,8,4
