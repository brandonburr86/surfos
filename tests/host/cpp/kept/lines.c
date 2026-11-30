/* __LINE__ and __FILE__ in calls over several lines, after #line, after splices and comments. lines.gcc is GCC 12.2's. */
#define L __LINE__
#define ID(x) x
#define TWO(a, b) a b
L ID(L) ID(
L
) TWO(L,
L) TWO(
 __LINE__
 ,
 __LINE__ L
 )
#define M(x) x __LINE__
M(
a
) __LINE__
#line 50
__LINE__ M(
b)
#line 70 "other.h"
__FILE__ __LINE__ ID(__FILE__)
# 90 "marker.c"
__FILE__ __LINE__
#define LN 120
#line LN
__LINE__ \
__LINE__ \
\
__LINE__
__LINE__ /* a
 b */ __LINE__
__LINE__
