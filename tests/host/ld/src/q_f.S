/* f, which brings a tentative definition of limit with it. In libdf.lib (q_def, then q_f: "lib-same") the
   member that defines limit stands before this one and is taken on the library's second walk; in "lib-before"
   (libdef.lib, then libf.lib) the library that defines limit was read before limit was a common symbol, and
   is not gone back to. */
    .text
    .globl f
f:
    movl limit, %eax
    ret
    .comm limit,4,4
