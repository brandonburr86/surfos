/*
SurfOS C toolchain run time (libcc.a): signed 64-bit quotient
----------------------
File: divdi3.c      Date: 11/22/26
----------------------
What cc1 and GCC call for long long / long long (libcc.h).
*/

#include "libcc.h"

long long __divdi3(long long n, long long d) {
    return __divmoddi4(n, d, 0);
}
