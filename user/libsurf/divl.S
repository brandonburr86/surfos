/* SurfOS user library: 64 bits divided by 32, 11/30/26 (the C toolchain, track rt, stage 2).

   unsigned int __surf_divl(unsigned int hi, unsigned int lo, unsigned int d, unsigned int *rem)   (libsurf.h)

   hi:lo / d in one divl, the quotient returned and the remainder left in *rem. The caller sees to
   hi < d, so the quotient fits 32 bits (anything else is a divide error, as it is in the inline
   assembly this stands in for). printf.c's digits and the renderer's slopes (fbcore.c) divide this
   way so that libsurf needs no compiler's library for a u64 / u32; with GCC they still do it in a
   line of inline assembly, and with SurfOS's own compiler, which takes none, through this.

   Only instructions and directives SurfOS's own assembler takes, as setjmp.S. */
    .text
    .globl __surf_divl
    .type __surf_divl, @function
__surf_divl:
    movl 4(%esp), %edx          /* hi */
    movl 8(%esp), %eax          /* lo */
    divl 12(%esp)
    movl 16(%esp), %ecx
    movl %edx, (%ecx)
    ret
.L__surf_divl_end:
    .size __surf_divl, .L__surf_divl_end - __surf_divl
