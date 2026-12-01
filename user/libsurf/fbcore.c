/*
SurfOS user library: the framebuffer renderer
--------------------
File: fbcore.c  Date: 10/25/26
--------------------
The kernel's software renderer (driver/fbcore.c, include/sys/framebuffer.h), built into libsurf
for the drawing kit of programs' windows (guidraw.c, guikit.c; libgui, gui.h): it draws into a
window's image in the program's own memory, never into the framebuffer.
*/

/* 11/30/26 (the C toolchain, track rt): the renderer divides 64 bits by 32 with the kernel's div64_32()
   (include/surfos/math64.h), which is a line of GCC's inline assembly. SurfOS's own compiler takes none, so for it
   that header is kept out and the same division is made here with divl.S's __surf_divl(): the kernel's two steps,
   the second in the helper. With GCC nothing changes, and the kernel's files are not touched. */
#ifdef __SURFCC__
#include <surfos/types.h>
#define _SURFOS_MATH64_H
u32 __surf_divl(u32 hi, u32 lo, u32 d, u32 *rem);   /* libsurf.h's, which the kernel's headers do not go with */
static u64 div64_32(u64 n, u32 d, u32 *rem) {
    u32 hi = (u32)(n >> 32), lo = (u32)n, qhi, qlo, r;
    qhi = hi / d;
    r = hi % d;
    qlo = __surf_divl(r, lo, d, &r);
    if(rem) *rem = r;
    return ((u64)qhi << 32) | qlo;
}
#endif

#include "../../driver/fbcore.c"
