/*
SurfOS user library: the floating point types
----------------------
File: float.h   Date: 11/22/26 (the C toolchain)
----------------------
float and double are IEEE 754's 32 and 64 bits; long double is the x87's 80 bits (in 12
bytes of memory): 64 bits of mantissa with the leading one kept, 15 of exponent.

FLT_EVAL_METHOD is 2, as C99 has it for a machine like the x87: every operation is done in
long double's range and precision, whatever its operands' types, and a value is rounded to
its own type when it is assigned, cast, passed as an argument or returned. A constant is
evaluated so too, which is why the largest and smallest numbers below are written in
hexadecimal: exactly the number, where 3.40282347e+38F in 80 bits is not a float's largest
but the decimal's nearest 80-bit neighbour.
*/

#ifndef _FLOAT_H
#define _FLOAT_H

#define FLT_RADIX        2
#define FLT_ROUNDS       1              /* to the nearest */
#define FLT_EVAL_METHOD  2
#define DECIMAL_DIG      21             /* digits that give any long double back */

#define FLT_MANT_DIG     24
#define FLT_DIG          6
#define FLT_MIN_EXP      (-125)
#define FLT_MIN_10_EXP   (-37)
#define FLT_MAX_EXP      128
#define FLT_MAX_10_EXP   38
#define FLT_MAX          0x1.fffffep127F                 /* 3.40282347e+38 */
#define FLT_EPSILON      0x1p-23F                        /* 1.19209290e-07 */
#define FLT_MIN          0x1p-126F                       /* 1.17549435e-38 */

#define DBL_MANT_DIG     53
#define DBL_DIG          15
#define DBL_MIN_EXP      (-1021)
#define DBL_MIN_10_EXP   (-307)
#define DBL_MAX_EXP      1024
#define DBL_MAX_10_EXP   308
#define DBL_MAX          0x1.fffffffffffffp1023          /* 1.7976931348623157e+308 */
#define DBL_EPSILON      0x1p-52                         /* 2.2204460492503131e-16 */
#define DBL_MIN          0x1p-1022                       /* 2.2250738585072014e-308 */

#define LDBL_MANT_DIG    64
#define LDBL_DIG         18
#define LDBL_MIN_EXP     (-16381)
#define LDBL_MIN_10_EXP  (-4931)
#define LDBL_MAX_EXP     16384
#define LDBL_MAX_10_EXP  4932
#define LDBL_MAX         0xf.fffffffffffffffp16380L      /* 1.18973149535723176502e+4932 */
#define LDBL_EPSILON     0x1p-63L                        /* 1.08420217248550443401e-19 */
#define LDBL_MIN         0x1p-16382L                     /* 3.36210314311209350626e-4932 */

#endif
