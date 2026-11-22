/*
SurfOS user library: jumps out of functions
----------------------
File: setjmp.h  Date: 11/22/26 (the C toolchain)
----------------------
setjmp() notes where it was called and returns 0; longjmp() with that note makes the same
setjmp() return once more, with val (or 1 when val is 0), from any function the first one
has called since. The function that called setjmp() must not have returned in between. Of
its own variables, one changed between the two is only sure to keep its new value if it is
volatile.

A jmp_buf is the six words user/libsurf/setjmp.S fills: %ebx, %esi, %edi, %ebp, the stack
pointer and the address setjmp() returns to. Nothing of the floating point unit is kept: it
holds nothing across a call.
*/

#ifndef _SETJMP_H
#define _SETJMP_H

typedef unsigned long jmp_buf[6];

/* GCC has to know that setjmp() may return twice; SurfOS's cc keeps every variable in memory */
#ifdef __GNUC__
int setjmp(jmp_buf env) __attribute__((returns_twice));
#else
int setjmp(jmp_buf env);
#endif
void longjmp(jmp_buf env, int val) __attribute__((noreturn));

#endif
