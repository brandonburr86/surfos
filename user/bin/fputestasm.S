/* SurfOS user program: fputest, the instructions it chooses for itself, 11/30/26 (the C toolchain, track rt,
   stage 2). They were blocks of GCC's inline assembly in fputest.c; as functions in a file of their own
   SurfOS's own compiler and assembler build the program too. What each is for is fputest.c's to say.

   int fpu_has_cpuid(void)                          EFLAGS.ID can be changed: the processor has CPUID
   void fpu_cpuid(unsigned leaf, unsigned r[4])     %eax, %ebx, %ecx, %edx of the leaf (subleaf 0)
   double fpu_sqrt(double x)                        fsqrt
   void fpu_sse2_math(const double in[5], double out[4], int *trunc)
                                                    a + b, then * c, then / d, sqrt(b), (int)e: with SSE2
   unsigned fpu_fcw(void), unsigned fpu_mxcsr(void) the two control words as they are
   int fpu_race(const struct regs *in, struct regs *out, int sse, int number, int ms)
                                                    the race: see there

   struct regs (fputest.c): 0 xmm[8][16], 128 x87[8], 192 mxcsr, 196 fcw.

   The SSE instructions run only when the caller has seen the processor's SSE bits, so the program still
   runs on a processor without them. A function may lose %xmm0 to %xmm7 (the program's own code is the
   i486's and uses none), and leaves the x87's stack as it found it, empty. */
    .text
    .globl fpu_has_cpuid
    .type fpu_has_cpuid, @function
fpu_has_cpuid:
    pushfl
    popl %eax                   /* the flags as they are */
    movl %eax, %ecx
    xorl $0x200000, %ecx
    pushl %ecx
    popfl                       /* with ID the other way, if the processor lets it */
    pushfl
    popl %ecx
    pushl %eax
    popfl                       /* and as they were */
    xorl %ecx, %eax
    shrl $21, %eax
    andl $1, %eax
    ret
.Lfpu_has_cpuid_end:
    .size fpu_has_cpuid, .Lfpu_has_cpuid_end - fpu_has_cpuid

    .globl fpu_cpuid
    .type fpu_cpuid, @function
fpu_cpuid:
    pushl %ebx
    pushl %edi
    movl 12(%esp), %eax         /* the leaf */
    movl 16(%esp), %edi         /* r */
    xorl %ecx, %ecx
    cpuid
    movl %eax, 0(%edi)
    movl %ebx, 4(%edi)
    movl %ecx, 8(%edi)
    movl %edx, 12(%edi)
    popl %edi
    popl %ebx
    ret
.Lfpu_cpuid_end:
    .size fpu_cpuid, .Lfpu_cpuid_end - fpu_cpuid

    .globl fpu_sqrt
    .type fpu_sqrt, @function
fpu_sqrt:
    fldl 4(%esp)
    fsqrt                       /* the result is the function's, in %st */
    ret
.Lfpu_sqrt_end:
    .size fpu_sqrt, .Lfpu_sqrt_end - fpu_sqrt

    .globl fpu_sse2_math
    .type fpu_sse2_math, @function
fpu_sse2_math:
    movl 4(%esp), %eax          /* in */
    movl 8(%esp), %ecx          /* out */
    movsd 0(%eax), %xmm0
    movsd 8(%eax), %xmm1
    addsd %xmm1, %xmm0
    movsd %xmm0, 0(%ecx)
    mulsd 16(%eax), %xmm0
    movsd %xmm0, 8(%ecx)
    divsd 24(%eax), %xmm0
    movsd %xmm0, 16(%ecx)
    sqrtsd %xmm1, %xmm2
    movsd %xmm2, 24(%ecx)
    cvttsd2si 32(%eax), %edx
    movl 12(%esp), %eax         /* trunc */
    movl %edx, (%eax)
    ret
.Lfpu_sse2_math_end:
    .size fpu_sse2_math, .Lfpu_sse2_math_end - fpu_sse2_math

    .globl fpu_fcw
    .type fpu_fcw, @function
fpu_fcw:
    pushl $0
    fnstcw (%esp)
    popl %eax
    ret
.Lfpu_fcw_end:
    .size fpu_fcw, .Lfpu_fcw_end - fpu_fcw

    .globl fpu_mxcsr
    .type fpu_mxcsr, @function
fpu_mxcsr:
    pushl $0
    stmxcsr (%esp)
    popl %eax
    ret
.Lfpu_mxcsr_end:
    .size fpu_mxcsr, .Lfpu_mxcsr_end - fpu_mxcsr

/* The race. in's control word and eight x87 registers are loaded, with sse its MXCSR and eight XMM
   registers too; then the system call number(ms, ...) is made right here (the kernel's sleep: other
   programs run meanwhile, another race among them, and the kernel must give these registers back);
   then everything is stored in out, and fninit gives the program its own rounding again. Nothing
   between the loads and the stores but the call and one compare of an argument, which touches no
   register of the two sets. The call's answer is the function's. */
    .globl fpu_race
    .type fpu_race, @function
fpu_race:
    pushl %ebx
    pushl %esi
    pushl %edi
    movl 16(%esp), %esi         /* in */
    movl 20(%esp), %edi         /* out */
    fldcw 196(%esi)
    fldl 184(%esi)
    fldl 176(%esi)
    fldl 168(%esi)
    fldl 160(%esi)
    fldl 152(%esi)
    fldl 144(%esi)
    fldl 136(%esi)
    fldl 128(%esi)
    cmpl $0, 24(%esp)           /* sse */
    je .Lrace_call
    ldmxcsr 192(%esi)
    movups 0(%esi), %xmm0
    movups 16(%esi), %xmm1
    movups 32(%esi), %xmm2
    movups 48(%esi), %xmm3
    movups 64(%esi), %xmm4
    movups 80(%esi), %xmm5
    movups 96(%esi), %xmm6
    movups 112(%esi), %xmm7
.Lrace_call:
    movl 28(%esp), %eax         /* the call's number */
    movl 32(%esp), %ebx         /* its argument: the milliseconds */
    int $0x80
    fstpl 128(%edi)
    fstpl 136(%edi)
    fstpl 144(%edi)
    fstpl 152(%edi)
    fstpl 160(%edi)
    fstpl 168(%edi)
    fstpl 176(%edi)
    fstpl 184(%edi)
    fnstcw 196(%edi)
    cmpl $0, 24(%esp)
    je .Lrace_done
    stmxcsr 192(%edi)
    movups %xmm0, 0(%edi)
    movups %xmm1, 16(%edi)
    movups %xmm2, 32(%edi)
    movups %xmm3, 48(%edi)
    movups %xmm4, 64(%edi)
    movups %xmm5, 80(%edi)
    movups %xmm6, 96(%edi)
    movups %xmm7, 112(%edi)
.Lrace_done:
    fninit
    popl %edi
    popl %esi
    popl %ebx
    ret
.Lfpu_race_end:
    .size fpu_race, .Lfpu_race_end - fpu_race
