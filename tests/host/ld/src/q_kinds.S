/* tests/host/ld fixture "com-kinds": four tentative definitions, each defined by a member of libkinds.lib in
   another way: GNU's ld takes the member for c_tn (a label in code, no type), c_do (an object in .data) and c_ab
   (an absolute value), and leaves c_df (in .data, but called a function) a common symbol */
    .text
    .globl _start
_start:
    movl c_tn, %eax
    movl c_do, %eax
    movl c_df, %eax
    movl $c_ab, %eax
    ret
    .comm c_tn,4,4
    .comm c_do,4,4
    .comm c_df,4,4
    .comm c_ab,4,4
