/* tdname: a typedef's name declared anew as something else, the third review's fourth item.

   "int (T);" in a block, with T a typedef's name, declares an int called T: only in a parameter declaration
   does a typedef name after "(" stay a typedef name (C99 6.7.5.3p11), and there "int (T)" is a function that
   takes a T. Members, arrays, pointers and several declarators a declaration likewise. */
int printf(const char *fmt, ...);
typedef int T;
typedef char U;
int f(void) { int (T); T = 3; return T + 1; }
int g(void) { int ((T)) = 5; return T; }
int plain(void) { int T = 7; return T; }
int inner(void) { typedef char T; return (int)sizeof(T); }
int uns(void) { unsigned T; T = 9; return (int)T; }
int tt(void) { T T = 2; return T; }
int ptt(void) { T (T) = 6; return T; }
int arr(void) { char (U)[3]; return (int)sizeof U; }
int ptr(void) { int (*T) = 0; int ((*((U)))) = 0; return T == 0 && U == 0; }
int two(void) { int (T), (V) = 2; T = 1; return T + V; }
struct s { int (T); char (U); };
int member(void) { struct s v; v.T = 4; v.U = 5; return v.T + v.U; }
static int id(T x) { return x; }
int w(int (T));                                 /* a parameter: a function taking T, so a pointer to one */
int w(int (*p)(T)) { return p(8); }
int after(void) { int (T) = 1; { T = 2; } return (int)sizeof(T) + T; }
int size(void) { return (int)sizeof(int (*)(T)); }
int main(void) {
    printf("%d %d %d %d %d %d %d %d %d %d %d %d %d %d\n", f(), g(), plain(), inner(), uns(), tt(), ptt(), arr(), ptr(), two(), member(), w(id), after(), size());
    return 0;
}
