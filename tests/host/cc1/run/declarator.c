/* declarator: declarators in parentheses that are directly inside parentheses, the second review's S1.
   ((x)) is x; the type that follows the outer pair is the type of both. Sizes say what type each got. */
int printf(const char *fmt, ...);
int ((x)); char ((c)); double ((d)) = 1.5; int ((f))(void) { return 7; } int (*((p)))(void) = f; int g(int ((a))) { return a; }
char (((c3))); double ((*dp)); char ((ca))[3]; char (((cb))[5]); char ((*(pa))[7]); double ((fn))(void) { return 2.5; } short (((*(fp2))))(int);
int ((*x2)); char (*((*pp))); char ((((c4)))) = 'q'; double (((da)[2]))[3]; char *((((sp)))) = "str"; long long (((((q5))))) = 5;
struct s { char ((m)); double ((n))[2]; char ((*(q))); int (((b))) : 3; } sv;
typedef char ((T2))[9]; T2 t2;
int k(char ((a))[], double ((*((h))))(void)) { return (int)sizeof(a) + (int)h(); }
int main(void) {
    char ((lc)) = 1; double (((ld))) = 2; char ((la))[4];
    printf("%d %d %d %d %d %d\n", (int)sizeof(x), (int)sizeof(c), (int)sizeof(d), f(), p(), g(5));
    printf("%d %d %d %d %d %g %d\n", (int)sizeof(c3), (int)sizeof(*dp), (int)sizeof(ca), (int)sizeof(cb), (int)sizeof(*pa), fn(), (int)sizeof(fp2(0)));
    printf("%d %d %c %d %s %d\n", (int)sizeof(*x2), (int)sizeof(**pp), c4, (int)sizeof(da), sp, (int)sizeof(q5));
    printf("%d %d %d %d %d %d\n", (int)sizeof(sv.m), (int)sizeof(sv.n), (int)sizeof(*sv.q), (int)sizeof(struct s), (int)sizeof(t2), k(0, fn));
    printf("%d %d %d %d\n", (int)sizeof(lc), (int)sizeof(ld), (int)sizeof(la), (int)sizeof(char ((*))[6]));
    return 0;
}
