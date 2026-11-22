/*
SurfOS C toolchain run time (libcc.a): signed 64-bit remainder
----------------------
File: moddi3.c      Date: 11/22/26
----------------------
What cc1 and GCC call for long long % long long (libcc.h).
*/

#include "libcc.h"

long long __moddi3(long long n, long long d) {
    long long r;

    __divmoddi4(n, d, &r);
    return r;
}
