/*
SurfOS C toolchain run time (libcc.a): unsigned 64-bit division
----------------------
File: udivmoddi4.c  Date: 11/22/26
----------------------
The one division of libcc.a: the other five functions are this one with a sign put on or a half of
the answer dropped.

Written from the arithmetic, in three steps:

  1. Both numbers fit 32 bits: the machine divides them.
  2. Only the divisor fits 32 bits: the upper half of the quotient is n's upper half divided by it,
     which the machine does too, and what is left of n is under d * 2^32, so the rest of the
     quotient fits 32 bits.
  3. What is left is long division in base 2: the divisor is moved left until its top bit is under
     the dividend's, and taken away wherever it fits, a quotient bit a step. After step 2 that is
     32 steps at most for a 32-bit divisor, and for a larger one as many as the dividend has bits
     above the divisor's.

A divisor of 0 has an upper half of 0, so it always reaches a division by its lower half in step 1
or 2: the machine's divide error, with no test for it here.

unsigned long holds the halves: 32 bits on the i486, where the division is one divl, and at least
that on a host that tests this file.
*/

#include "libcc.h"

/* the number of the highest bit set in v, which is not 0 */
static int top_bit(unsigned long long v) {
    int n = 0;

    if(v >> 32) { n += 32; v >>= 32; }
    if(v >> 16) { n += 16; v >>= 16; }
    if(v >> 8) { n += 8; v >>= 8; }
    if(v >> 4) { n += 4; v >>= 4; }
    if(v >> 2) { n += 2; v >>= 2; }
    if(v >> 1) n += 1;
    return n;
}

/* n / d, and n % d in *rem when rem is not a null pointer */
unsigned long long __udivmoddi4(unsigned long long n, unsigned long long d, unsigned long long *rem) {
    unsigned long nh = (unsigned long)(n >> 32) & 0xFFFFFFFFul, nl = (unsigned long)n & 0xFFFFFFFFul;
    unsigned long dh = (unsigned long)(d >> 32) & 0xFFFFFFFFul, dl = (unsigned long)d & 0xFFFFFFFFul;
    unsigned long long q = 0, bit;
    int shift;

    if(dh == 0) {
        if(nh == 0) {
            if(rem) *rem = nl % dl;
            return nl / dl;
        }
        q = (unsigned long long)(nh / dl) << 32;
        n = ((unsigned long long)(nh % dl) << 32) | nl;
    }
    if(d <= n) {
        shift = top_bit(n) - top_bit(d);
        d <<= shift;
        for(bit = 1ull << shift; bit; bit >>= 1) {
            if(n >= d) {
                n -= d;
                q |= bit;
            }
            d >>= 1;
        }
    }
    if(rem) *rem = n;
    return q;
}
