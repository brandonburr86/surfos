/* Puzzles of rescanning: which names are replaced again and which are not (C99 6.10.3.4), #, ## and __VA_ARGS__
   at their edges. rec.gcc is what GCC 12.2 made of this file; oracle.py holds cpp to it token for token. */
#define f(a) a*g
#define g(a) f(a)
f(2)(9)
#define AA(x) BB x
#define BB(x) AA(x)
AA(BB)(1) BB(AA)(2)(3)
#define h() h
h()()()
#define e(x) x e
e(1)(2)(3)
#define obj fn
#define fn(x) obj x
obj(obj)(1) fn(fn)(2)
#define NIL(xxx) xxx
#define G_0(arg) NIL(G_1)(arg)
#define G_1(arg) NIL(arg)
G_0(42)
#define foo() bar
foo
()
foo ( )
#define EMPTY
#define DEFER(id) id EMPTY
#define EXPAND(x) x
#define A() 123
A EMPTY ()
DEFER(A)()
EXPAND(DEFER(A)())
#define A1(x) x B1
#define B1(x) x A1
A1(1)(2)(3)(4)
#define q(x) x
#define u(a) [a]
q(u)(5) q(q)(q)(6) q(q(u))(7)
#define CAT(a, b) a ## b
#define XCAT(a, b) CAT(a, b)
#define P1 XCAT(P, 1)
P1 CAT(P, 1) XCAT(P1, x) XCAT(XCAT(a, b), c)
#define STR(x) #x
#define XSTR(x) STR(x)
STR(CAT(a,b)) XSTR(CAT(a,b)) XSTR(STR(a "b" 'c' \n)) STR(  a  +   b  ) STR(/* c */ a /* d */) XSTR(__LINE__) STR(__LINE__)
STR("\\" '\'' "\"") STR(a\
b) XSTR(EMPTY) XSTR(EMPTY a EMPTY b EMPTY) STR((,)) STR((a , b))
#define V(...) [__VA_ARGS__]
#define W(a, ...) <a|__VA_ARGS__>
V() V(,) V(a,,b) V((a,b),c) W(1) W(1,) W(1,2,3) W(,) W((,),)
#define VS(...) #__VA_ARGS__
VS() VS(a,b) VS( a , b ) VS(,)
#define T(a,b,c) a ## b ## c
T(1,2,3) T(,2,3) T(1,,3) T(1,2,) T(,,3) T(,2,) T(1,,) T(,,) T(+,+,) T(<,<,=) T(x,__LINE__,y)
#define LPAREN (
#define RPAREN )
#define F(x, y) x + y
#define ELLIP_FUNC(...) __VA_ARGS__
ELLIP_FUNC(F, LPAREN, 'a', 'b', RPAREN);
#define SDEF(sname, ...) S sname __VA_ARGS__
SDEF(foo); SDEF(bar, 1, 2);
#define hash_hash # ## #
#define mkstr(a) # a
#define in_between(a) mkstr(a)
#define join(c, d) in_between(c hash_hash d)
join(x, y)
#define t2(x) x
#define g2 f2
#define f2(a) f2(x2 * (a))
#define z2 z2[0]
t2(t2(g2)(0) + t2)(1); f2(f2(z2))
#define m1(a) a(w1)
#define w1 0,1
m1(f2)^m1(m1);
#define ONE 1
#define TWO ONE + ONE
#define SELF SELF + TWO
SELF
#define IND(x) IND2(x)
#define IND2(x) x ## _ ## x
IND(ONE) IND(SELF)
#define APPLY(m, a) m a
#define PAIR(a, b) a:b
APPLY(PAIR, (1, 2)) APPLY(STR, (x y))
#define COMMA ,
#define TWOARGS(a, b) a-b
#define CALL2(m, x) m(x)
TWOARGS(1 COMMA 2, 3)
#define LP (
#define NOARG() noarg
NOARG LP )
#define fnlike(x) x
fnlike
#define later 1
(later) fnlike
