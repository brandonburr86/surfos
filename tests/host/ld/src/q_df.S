/* libkinds.lib: c_df, in .data and called a function: not taken for a common symbol */
    .data
    .balign 4
    .globl c_df
    .type c_df,@function
c_df:
    .long 7
    .globl took_df
took_df:
    .long 1
