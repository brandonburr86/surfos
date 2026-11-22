/*
SurfOS C toolchain run time (libcc.a): unsigned 64-bit quotient
----------------------
File: udivdi3.c     Date: 11/22/26
----------------------
What cc1 and GCC call for unsigned long long / unsigned long long (libcc.h).
*/

#include "libcc.h"

unsigned long long __udivdi3(unsigned long long n, unsigned long long d) {
    return __udivmoddi4(n, d, 0);
}
