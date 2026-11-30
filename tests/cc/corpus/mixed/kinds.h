/* kinds.h: what the two halves of the mixing test pass each other. See main.c. */
#ifndef KINDS_H
#define KINDS_H

#include <stdarg.h>

struct s1 { char c; };
struct s2 { char a, b; };
struct s3 { char a, b, c; };
struct s4 { int i; };
struct s5 { char c[5]; };
struct s8 { int a, b; };
struct sf { float f; };
struct sd { double d; };
struct sld { long double ld; };
struct sll { long long ll; };
struct mix { char c; double d; short s; long long ll; float f; };
struct large { int head; char text[60]; double mid; long long tail; };
struct bits { unsigned a : 3; int b : 5; unsigned c : 12; unsigned d : 1; int e : 11; };
struct bits_wide { char tag; unsigned x : 20; unsigned y : 20; signed char z : 4; };

typedef int (*callback)(int, double);
typedef struct large (*maker)(int);

/* every function exists twice: tc_... in the file the toolchain compiles, gcc_... in the one GCC compiles */
#define BOTH(result, name, arguments) result tc_##name arguments; result gcc_##name arguments

BOTH(char, ret_char, (int v));
BOTH(signed char, ret_schar, (int v));
BOTH(unsigned char, ret_uchar, (int v));
BOTH(short, ret_short, (int v));
BOTH(unsigned short, ret_ushort, (int v));
BOTH(int, ret_int, (int v));
BOTH(unsigned, ret_unsigned, (int v));
BOTH(long, ret_long, (int v));
BOTH(_Bool, ret_bool, (int v));
BOTH(long long, ret_llong, (int v));
BOTH(unsigned long long, ret_ullong, (int v));
BOTH(float, ret_float, (int v));
BOTH(double, ret_double, (int v));
BOTH(long double, ret_ldouble, (int v));
BOTH(const char *, ret_pointer, (int v));
BOTH(struct s1, ret_s1, (int v));
BOTH(struct s2, ret_s2, (int v));
BOTH(struct s3, ret_s3, (int v));
BOTH(struct s4, ret_s4, (int v));
BOTH(struct s5, ret_s5, (int v));
BOTH(struct s8, ret_s8, (int v));
BOTH(struct sf, ret_sf, (int v));
BOTH(struct sd, ret_sd, (int v));
BOTH(struct sld, ret_sld, (int v));
BOTH(struct sll, ret_sll, (int v));
BOTH(struct mix, ret_mix, (int v));
BOTH(struct large, ret_large, (int v));
BOTH(struct bits, ret_bits, (int v));
BOTH(struct bits_wide, ret_bits_wide, (int v));

/* arguments: each is weighed by its place, so one that arrives in another's stands out */
BOTH(long long, take_ints, (char a, signed char b, unsigned char c, short d, unsigned short e, int f, unsigned g, long h, _Bool i));
BOTH(double, take_wide, (char a, long long b, short c, unsigned long long d, char e, double f, char g, long double h, float i));
BOTH(double, take_structs, (struct s1 a, int b, struct s3 c, struct s5 d, double e, struct mix f, struct large g, struct sld h, int last));
BOTH(int, take_bits, (struct bits a, int between, struct bits_wide b));
BOTH(struct bits, change_bits, (struct bits b));
BOTH(struct large, change_large, (struct large l, int add));
BOTH(int, take_pointers, (int *out, const struct mix *m, char **words, void *nothing));
BOTH(int, sum_list, (int count, ...));
BOTH(double, weigh_list, (const char *kinds, ...));
BOTH(double, weigh_va, (const char *kinds, va_list ap));
BOTH(int, call_back, (callback f, int a, double b));
BOTH(callback, give_callback, (int which));
BOTH(struct large, through, (maker f, int v));

/* each side's own test of the other side's functions: what it prints is the same from either */
void tc_checks_gcc(void);
void gcc_checks_tc(void);

#endif
