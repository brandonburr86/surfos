/* struct_layout: where the members of a structure are, as the System V ABI for the i386 and GCC lay
   them out, so that an object of one compiler reads the other's: sizes, offsets, alignment (a long
   long and a double are aligned to 4 inside a structure), packed and aligned, unions, arrays,
   a flexible array member. */
#include <stdio.h>
#include <stddef.h>

struct c_i { char c; int i; };
struct c_s { char c; short s; };
struct c_d { char c; double d; };
struct c_ll { char c; long long ll; };
struct c_ld { char c; long double ld; };
struct i_c { int i; char c; };
struct s_c_s { short a; char c; short b; };
struct c_c_c { char a, b, c; };
struct ptrs { char c; void *p; char d; void (*f)(void); };
struct inner { char c; double d; };
struct outer { char c; struct inner in; char e; };
struct arr { char c; short a[3]; char d; int m[2][3]; };
struct flex { int n; char tail[]; };
struct flex_d { char c; double tail[]; };
union u1 { char c; int i; double d; };
union u2 { char bytes[5]; short s; };
struct with_union { char c; union u2 u; char d; };
struct packed1 { char c; int i; short s; } __attribute__((packed));
struct packed_member { char c; int i __attribute__((packed)); char d; };
struct aligned8 { char c; int i __attribute__((aligned(8))); };
struct aligned16 { char c; } __attribute__((aligned(16)));
struct holds16 { char c; struct aligned16 a; char d; };
struct empty_tail { int i; char c; };
enum color { RED, GREEN };
struct with_enum { char c; enum color e; _Bool b; float f; };

#define SHOW(type) printf("%-22s size %2d\n", #type, (int)sizeof(type))
#define OFF(type, member) printf("  %-20s at %2d\n", #member, (int)offsetof(type, member))

/* alignment as a structure shows it: where a member of the type lands after one char */
#define AFTER_CHAR(name, type) struct after_##name { char c; type m; }
#define ALIGN(name) ((int)offsetof(struct after_##name, m))
AFTER_CHAR(char, char);
AFTER_CHAR(short, short);
AFTER_CHAR(int, int);
AFTER_CHAR(long, long);
AFTER_CHAR(llong, long long);
AFTER_CHAR(float, float);
AFTER_CHAR(double, double);
AFTER_CHAR(ldouble, long double);
AFTER_CHAR(pointer, void *);

int main(void) {
    struct c_d cd[2];
    union { struct flex f; char room[16]; } with_room;

    SHOW(struct c_i); OFF(struct c_i, i);
    SHOW(struct c_s); OFF(struct c_s, s);
    SHOW(struct c_d); OFF(struct c_d, d);
    SHOW(struct c_ll); OFF(struct c_ll, ll);
    SHOW(struct c_ld); OFF(struct c_ld, ld);
    SHOW(struct i_c);
    SHOW(struct s_c_s); OFF(struct s_c_s, c); OFF(struct s_c_s, b);
    SHOW(struct c_c_c);
    SHOW(struct ptrs); OFF(struct ptrs, p); OFF(struct ptrs, d); OFF(struct ptrs, f);
    SHOW(struct outer); OFF(struct outer, in); OFF(struct outer, in.d); OFF(struct outer, e);
    SHOW(struct arr); OFF(struct arr, a); OFF(struct arr, a[2]); OFF(struct arr, d); OFF(struct arr, m); OFF(struct arr, m[1][2]);
    SHOW(struct flex); OFF(struct flex, tail);
    SHOW(struct flex_d); OFF(struct flex_d, tail);
    SHOW(union u1);
    SHOW(union u2);
    SHOW(struct with_union); OFF(struct with_union, u); OFF(struct with_union, d);
    SHOW(struct packed1); OFF(struct packed1, i); OFF(struct packed1, s);
    SHOW(struct packed_member); OFF(struct packed_member, i); OFF(struct packed_member, d);
    SHOW(struct aligned8); OFF(struct aligned8, i);
    SHOW(struct aligned16);
    SHOW(struct holds16); OFF(struct holds16, a); OFF(struct holds16, d);
    SHOW(struct with_enum); OFF(struct with_enum, e); OFF(struct with_enum, b); OFF(struct with_enum, f);

    printf("alignment: char %d short %d int %d long %d long long %d float %d double %d long double %d pointer %d\n",
           ALIGN(char), ALIGN(short), ALIGN(int), ALIGN(long), ALIGN(llong), ALIGN(float), ALIGN(double),
           ALIGN(ldouble), ALIGN(pointer));
    printf("arrays: %d %d %d %d\n", (int)sizeof(cd), (int)((char *)&cd[1] - (char *)&cd[0]), (int)sizeof(int[3][5]),
           (int)sizeof(struct c_i[4]));
    printf("flexible: %d\n", (int)(&with_room.f.tail[3] - (char *)&with_room.f));
    {
        struct packed1 p;
        unsigned char *raw = (unsigned char *)&p;
        p.c = 1;
        p.i = 0x05040302;
        p.s = 0x0706;
        printf("packed bytes: %d %d %d %d %d %d %d\n", raw[0], raw[1], raw[2], raw[3], raw[4], raw[5], raw[6]);
    }
    return 0;
}
