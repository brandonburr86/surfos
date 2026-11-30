/* #if and its family: defined in every form, the arithmetic's corners, groups inside groups. cond.gcc is GCC 12.2's. */
#define A 1
#define B 0
#define C
#define FN(x) (x)
#if defined A && defined(B) && defined C && !defined D && defined FN
c1
#endif
#if A + B * 2 == 1 && FN(3) == 3 && UNDEF == 0 && FN (4) == 4
c2
#endif
#if (-1 < 0u) || (-1 > 0u ? 0 : 1) || 0x7fffffffffffffff + 1 > 0
no3
#elif 'a' == 97 && '\0' == 0 && 'ab' > 255 && L'a' == 97 && '\xff' < 0
c3
#else
no3b
#endif
#ifdef A
#ifndef B
no4
#elif defined(C)
c4
#else
no4b
#endif
#endif
#if 0
#if 1
no5
#else
no5b
#endif
#elif 1
c5
#elif 1
no5c
#else
no5d
#endif
#if 1 ? 2 : (1/0)
c6
#endif
#if 0 && (1/0) || 1
c7
#endif
#define DEF defined(A)
#define NDEF defined ZZ
#if DEF && !NDEF
c8
#endif
#if true || false || __cplusplus
no9
#else
c9
#endif
#ifdef __has_include
c10
#if __has_include("no/such/file.h") || !__has_include("cond.c")
no10
#endif
#endif
#if 1 == 1L && 2 == 2ul && 3 == 3LLU && 0x10 == 16 && 010 == 8 && 1 << 2 == 4 && (5 & 3) == 1 && (5 | 3) == 7 && (5 ^ 3) == 6 && ~0 == -1 && !0
c11
#endif
#if (2 || 3) == 1 && (2 && 0) == 0 && (1, 2) == 2 && -5 / 2 == -2 && -5 % 2 == -1 && 5 >> 1 == 2 && -5 >> 1 == -3
c12
#endif
