/* attrs: packed and aligned where a declarator may carry them, the second review's S2 (and what was measured
   beside it). Among a pointer's qualifiers packed is ignored, as GCC ignores it there, and aligned belongs to
   the member; before the type or after the whole declarator both belong to the member. A bit-field whose
   type is a typedef with its own alignment is laid out as any other of that type. Each line: a structure's
   size, where its member p is, and the structure's own alignment. */
int printf(const char *fmt, ...);
#define SHOW(S, M) { struct { char c; struct S x; } w; printf(#S ": size %d, " #M " at %d, aligned %d\n", (int)sizeof(struct S), (int)__builtin_offsetof(struct S, M), (int)((char *)&w.x - (char *)&w)); }
struct n1 { char c; int *p; };
struct n2 { char c; int * __attribute__((packed)) p; };
struct n3 { char c; int * const __attribute__((packed)) p; };
struct n4 { char c; char * __attribute__((packed)) p[2]; };
struct n5 { char c; int * __attribute__((packed)) * __attribute__((packed)) p; };
struct n6 { char c; int * __attribute__((aligned(8))) p; };
struct n7 { char c; int * __attribute__((packed)) p __attribute__((packed)); };
struct n9 { char c; int * __attribute__((packed, aligned(8))) p; };
struct na { char c; char * volatile __attribute__((aligned(4))) * __attribute__((packed)) const p; };
struct n8 { char c; int * __attribute__((packed)) p; } __attribute__((packed));
struct m2 { char c; int (*p)(void) __attribute__((packed)); };
struct m3 { char c; int (* __attribute__((packed)) p)(void); };
struct m4 { char c; __attribute__((packed)) int (*p)(void); };
struct m5 { char c; int *p __attribute__((packed)); };
struct ma { char c; int __attribute__((packed)) p; };
struct mb { char c; int i __attribute__((packed)), p; };
struct mc { char c; __attribute__((packed)) int i, p; };
struct md { char c; int *i __attribute__((aligned(8))), p; };
struct me { char c; int (* __attribute__((aligned(8))) p)(void); };
struct mf { char c; int (*p)(void) __attribute__((aligned(8))); };
struct mi { char c; int __attribute__((packed)) *p; };
typedef int T4 __attribute__((aligned(4)));
typedef int T8 __attribute__((aligned(8)));
typedef short S2 __attribute__((aligned(2)));
typedef char C1 __attribute__((aligned(1)));
struct t2 { char c; int x:3; char p; };
struct t6 { char c; T4 x; char p; };
int main(void) {
    SHOW(t2, p) SHOW(t6, p) 
    SHOW(n1, p) SHOW(n2, p) SHOW(n3, p) SHOW(n4, p) SHOW(n5, p) SHOW(n6, p) SHOW(n7, p) SHOW(n8, p) SHOW(n9, p) SHOW(na, p)
    SHOW(m2, p) SHOW(m3, p) SHOW(m4, p) SHOW(m5, p) 
    SHOW(ma, p) SHOW(mb, p) SHOW(mc, p) SHOW(md, p) SHOW(me, p) SHOW(mf, p) SHOW(mi, p)  
    return 0;
}
