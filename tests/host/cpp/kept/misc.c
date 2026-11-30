/* Odds: a # that is no directive, digraphs, tokens that meet, numbers, literals, #pragma and _Pragma, # of odd tokens.
   misc.gcc is GCC 12.2's. */
#define EMPTY
EMPTY # define X 1
X
#define str(x) #x
%:define DG <::> <%%> %: x
DG str(<:) str(%:%:)
a = b+++++c; d = e---f; g = h<<=i>>=j; k = l...m; n = o->*p; q = r.*s; t = u##v;
x = 1e+5 + 0x1p-3 + .5e-2f + 1.e+2L + 0xe+1 + 12abc + 1..2 + 1.2.3 + 0b1 + 1e + 1E+ + 1p-2;
"a\"b" 'c\'d' L"wide" L'w' "/* not a comment */" '//' "multi\
line" "tab	inside" "" ''
/* comment */ // line comment \
continues here
after_comment
#pragma weak sym
#pragma STDC FP_CONTRACT OFF
_Pragma("pack(push, 1)") between _Pragma("pack(pop)")
#define DO_PRAGMA(x) _Pragma(#x)
DO_PRAGMA(message("hi"))
#
# /* null */
#define OBJ(x) (x)
#define OBJ2 (x)
OBJ(1) OBJ2(1) OBJ (1)
#undef OBJ
OBJ(1)
#define f(x) x
#define g f(
#define h g 1)
h
#define i(x) f x
i((2))
#define j(x, y) x y
j((1,2), [3 4])
#define k(x) #x
k(@) k(`) k($) k(\) k("\n") k('\n') k(a\nb)
