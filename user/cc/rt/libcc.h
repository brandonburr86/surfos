/*
SurfOS C toolchain: the compiler's run-time library (libcc.a)
----------------------
File: libcc.h   Date: 11/22/26
----------------------
What the compiler's code calls and no instruction of the i486 does: the division of two 64-bit
numbers. cc1 writes every other 64-bit operation inline; for / and % on long long it calls the four
functions below that end in 3, by the names and with the arguments GCC's own run-time library gives
them, so that an object GCC compiled finds them here too, and one cc compiled finds them in libgcc
when a program is linked with that instead. The two that end in 4 are the ones GCC calls when it
wants the quotient and the remainder of one division at once (-O2); cc1 never does.

Arguments are on the stack and the result is in %edx:%eax, as for any function (the System V ABI for
the i386): these are plain C functions. Each is in a file of its own, as libgcc has them, so a link
that takes one of them from here and another from libgcc never meets one name twice.

This library is in the language the toolchain's own compiler takes, and needs no 64-bit division
itself: the 32-bit division the machine has, shifts, comparisons and subtraction.

A division by zero ends in the machine's own divide error, as a 32-bit one does: the program is
ended with the kernel's message. The quotient of the smallest long long and -1, which no long long
holds, is the smallest long long again and its remainder 0 (the machine's idiv would trap; libgcc's
functions answer the same as these).
*/

#ifndef _LIBCC_H
#define _LIBCC_H

unsigned long long __udivmoddi4(unsigned long long n, unsigned long long d, unsigned long long *rem);
long long __divmoddi4(long long n, long long d, long long *rem);

unsigned long long __udivdi3(unsigned long long n, unsigned long long d);
unsigned long long __umoddi3(unsigned long long n, unsigned long long d);
long long __divdi3(long long n, long long d);
long long __moddi3(long long n, long long d);

#endif
