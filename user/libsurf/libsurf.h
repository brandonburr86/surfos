/*
SurfOS user library: what the library's own files share
----------------------
File: libsurf.h Date: 10/5/26
----------------------
Not a public header: the formatter behind every printf (printf.c) writes into
a sink, which stdio.c points at a stream and printf.c at a string.
*/

#ifndef _SURF_LIBSURF_H
#define _SURF_LIBSURF_H

#include <stddef.h>
#include <stdarg.h>

struct sink {
    void (*put)(struct sink *s, const char *p, size_t n);
    size_t total;               /* characters produced so far */
    char *buf;                  /* string sinks: where the next character goes */
    size_t left;                /* and the room left there, terminator included */
    void *ctx;                  /* stream sinks: the FILE or descriptor */
    int fail;                   /* set by a sink that could not write */
};

int __format(struct sink *s, const char *fmt, va_list ap);

/* 11/30/26 (divl.S): hi:lo / d where hi < d, the remainder in *rem; for a compiler without inline assembly */
unsigned int __surf_divl(unsigned int hi, unsigned int lo, unsigned int d, unsigned int *rem);

/* 11/01/26: floating point without the FPU (strtod.c). __strtoflt() reads a number as strtod() does, in at most max
   bytes, and gives a double's bits, or with single a float's. __flt_pack() rounds to the nearest, a tie to even:
   m * 2^(e - 63), m's top bit set and sticky when anything was lost below it, into mant bits of mantissa with
   exponents up to emax, in a number width bits wide; ERANGE when it overflows or underflows inexactly. */
unsigned long long __strtoflt(const char *s, size_t max, char **end, int single);
unsigned long long __flt_pack(int neg, unsigned long long m, int sticky, int e, int mant, int emax, int width);

#endif
