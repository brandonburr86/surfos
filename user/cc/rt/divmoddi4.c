/*
SurfOS C toolchain run time (libcc.a): signed 64-bit division
----------------------
File: divmoddi4.c   Date: 11/22/26
----------------------
The quotient rounds toward zero and the remainder has the dividend's sign, as C99 has them. The
sizes are divided as unsigned numbers; 0 - x on an unsigned long long is the size of a negative x
for every x, the smallest long long too, where -x itself would overflow. The way back, from an
unsigned number above the largest long long to the negative one with the same bits, is what both
compilers do on this machine.
*/

#include "libcc.h"

/* n / d, and n % d in *rem when rem is not a null pointer */
long long __divmoddi4(long long n, long long d, long long *rem) {
    unsigned long long un = n < 0 ? 0 - (unsigned long long)n : (unsigned long long)n;
    unsigned long long ud = d < 0 ? 0 - (unsigned long long)d : (unsigned long long)d;
    unsigned long long q, r;

    q = __udivmoddi4(un, ud, &r);
    if((n < 0) != (d < 0)) q = 0 - q;
    if(n < 0) r = 0 - r;
    if(rem) *rem = (long long)r;
    return (long long)q;
}
