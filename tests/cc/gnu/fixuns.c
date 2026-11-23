/* tests/cc/gnu/fixuns.c: what GCC's code for the i386 calls to turn a floating point number into an unsigned
   long long (libgcc has them; SurfOS's cc1 needs none, it does the work inline). The stand-in for cc1 compiles
   this at the end of every file. Written from the arithmetic: below 2^63 the signed conversion, which the x87
   has, is the answer; from 2^63 up it is the answer for the number less 2^63, with the top bit put back. The
   subtraction is exact, since such a number has no bits below 1. Only GCC ever reads this file. */
__attribute__((weak)) unsigned long long __fixunsdfdi(double x) {
    if(x >= 9223372036854775808.0) return (unsigned long long)(long long)(x - 9223372036854775808.0) + 0x8000000000000000ull;
    return (unsigned long long)(long long)x;
}

__attribute__((weak)) unsigned long long __fixunssfdi(float x) {
    if(x >= 9223372036854775808.0f) return (unsigned long long)(long long)(x - 9223372036854775808.0f) + 0x8000000000000000ull;
    return (unsigned long long)(long long)x;
}

__attribute__((weak)) unsigned long long __fixunsxfdi(long double x) {
    if(x >= 9223372036854775808.0L) return (unsigned long long)(long long)(x - 9223372036854775808.0L) + 0x8000000000000000ull;
    return (unsigned long long)(long long)x;
}
