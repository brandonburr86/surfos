/* cc1's mixing test: what callee.c defines and caller.c calls. The two files are built by GCC and by cc1
   in all four pairings; every pairing must print what GCC's alone prints. No libc header: the oracle
   feeds cc1 gcc -E output, and the tests declare what they use. */
int printf(const char *fmt, ...);
unsigned strlen(const char *s);
void *memset(void *p, int c, unsigned n);

typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type)   __builtin_va_arg(ap, type)
#define va_end(ap)         __builtin_va_end(ap)

struct s1 { char c; };
struct s2 { short a, b; };
struct s3 { char c[3]; };
struct s4 { int i; };
struct s8 { int a, b; };
struct sd { double d; };
struct sf { float f; };
struct s12 { int a; double d; };
struct sll { char c; long long ll; };
struct sld { char c; long double ld; short s; };
struct big { int v[25]; double d; char name[13]; };
struct bits { unsigned a : 3; int b : 7; unsigned c : 13; int d : 9; char e; unsigned f : 4; };
struct bits2 { char a; short b : 5; int c : 20; char d : 3; long long e; unsigned char f : 2; };
union un { int i; double d; char c[9]; };
struct nest { struct s1 a; struct s2 b; struct sd c; char d; struct s3 e; };
typedef int (*cb_t)(int, struct s8, double);

/* each integer size and sign, as argument and result */
signed char f_schar(signed char a, signed char b);
unsigned char f_uchar(unsigned char a, unsigned char b);
char f_char(char a, char b);
short f_short(short a, short b);
unsigned short f_ushort(unsigned short a, unsigned short b);
int f_int(int a, int b);
unsigned f_uint(unsigned a, unsigned b);
long f_long(long a, long b);
unsigned long f_ulong(unsigned long a, unsigned long b);
long long f_llong(long long a, long long b);
unsigned long long f_ullong(unsigned long long a, unsigned long long b);
_Bool f_bool(_Bool a, _Bool b);
void *f_ptr(char *p, int n);
/* floating */
float f_float(float a, float b);
double f_double(double a, double b);
long double f_ldouble(long double a, long double b);
/* many arguments of mixed sizes: where each one is on the stack */
double f_mixed(char a, long long b, float c, short d, double e, long double f, int g, unsigned char h, long long i, float j);
long long f_many(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k, int l, int m);
/* structures by value, in and out */
struct s1 f_s1(struct s1 a);
struct s2 f_s2(struct s2 a);
struct s3 f_s3(struct s3 a);
struct s4 f_s4(struct s4 a);
struct s8 f_s8(struct s8 a, struct s8 b);
struct sd f_sd(struct sd a);
struct sf f_sf(struct sf a);
struct s12 f_s12(struct s12 a, int k);
struct sll f_sll(struct sll a);
struct sld f_sld(struct sld a);
struct big f_big(struct big a, int k);
struct big f_big2(int k, struct big a, double d, struct big b);
union un f_un(union un a);
struct nest f_nest(struct nest a);
struct bits f_bits(struct bits a);
struct bits2 f_bits2(struct bits2 a);
int f_bits_ptr(struct bits *a, struct bits2 *b);
/* variable arguments */
double f_va(const char *kinds, ...);
struct s8 f_va_struct(int n, ...);
/* the callee's sizes and offsets, to compare with the caller's */
void f_layout(int *out);
/* a call back into the caller, and one through a pointer */
int f_callback(cb_t cb, int n);
int the_callback(int a, struct s8 b, double c);
/* the registers a call must keep */
int f_keeps(int a);
/* data defined on one side and used on the other */
extern int shared_int;
extern const char *shared_names[3];
extern struct bits shared_bits;
extern double shared_double;
extern int common_int;
extern char shared_text[];
