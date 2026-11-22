/*
SurfOS C toolchain run time (libcc.a): unsigned 64-bit remainder
----------------------
File: umoddi3.c     Date: 11/22/26
----------------------
What cc1 and GCC call for unsigned long long % unsigned long long (libcc.h).
*/

#include "libcc.h"

unsigned long long __umoddi3(unsigned long long n, unsigned long long d) {
    unsigned long long r;

    __udivmoddi4(n, d, &r);
    return r;
}
