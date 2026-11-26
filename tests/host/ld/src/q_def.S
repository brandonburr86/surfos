/* libdef.lib: "int limit = 100;". Read before the common symbol exists ("lib-early": q_start libdef q_tent) it
   gives nothing, since nothing asks; read after it ("lib-late") its member is taken. */
    .data
    .balign 4
    .globl limit
    .type limit,@object
    .size limit,4
limit:
    .long 100
