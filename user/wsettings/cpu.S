/* SurfOS user program: wsettings, CPUID for the About page, 11/30/26 (the C toolchain, track rt, stage 2).

   void ws_cpuid(unsigned leaf, unsigned r[4])     %eax, %ebx, %ecx, %edx of the leaf (subleaf 0)
   int ws_have_cpuid(void)                         whether the processor has CPUID at all

   These were two lines of GCC's inline assembly in sys.c; here SurfOS's own compiler and assembler
   build them too. EFLAGS.ID (bit 21) can be changed only where CPUID exists: the test flips it,
   reads the flags back and puts them as they were (Intel's Software Developer's Manual, volume 2A,
   CPUID). */
    .text
    .globl ws_cpuid
    .type ws_cpuid, @function
ws_cpuid:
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
.Lws_cpuid_end:
    .size ws_cpuid, .Lws_cpuid_end - ws_cpuid

    .globl ws_have_cpuid
    .type ws_have_cpuid, @function
ws_have_cpuid:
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
.Lws_have_cpuid_end:
    .size ws_have_cpuid, .Lws_have_cpuid_end - ws_have_cpuid
