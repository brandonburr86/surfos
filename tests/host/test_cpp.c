/*
SurfOS host test: the C preprocessor (user/cc/cpp/)
----------------------
File: test_cpp.c        Date: 11/22/26
----------------------
The preprocessor is a library with no system call in it, so everything here is driven from memory:
the files are an array of strings, the messages are kept, and the memory is counted.

  - what comes out, byte for byte, for tables of small sources: macros of every kind, # and ##, the
    hide set's cases, comments, splices, literals, digraphs, every directive, the line markers;
  - the standard's own examples (C99 6.10.3.5, examples 3 to 7);
  - #if's arithmetic at 64 bits, signed and unsigned, and every message it has;
  - where "x.h" and <x.h> are looked for, guards and #pragma once (the loads are counted);
  - every message, with its file and line, and every limit;
  - two tokens written side by side are never read back as others (every pair of punctuators and
    of the other kinds, read back with the preprocessor's own lexer: one check, 4356 pairs);
  - the hide sets' operations against a model, with numbers close together and far apart;
  - assembly (cpp_opts' assembler): the assembler's # comments among the preprocessor's lines, a
    statement on several lines written as one, # and ## as assembly's macros use them;
  - work that is counted (cpp_steps) stays far under what lists and searches cost: chains of macros,
    arguments handed down, many names, many #line names, many headers;
  - a whole run is bounded (cpp_total): lines that each stay inside a line's budget, files that
    include one another, names made to fall on one chain of the table;
  - every allocation of a run refused in turn: status 2, a message, nothing left allocated;
  - text damaged at random, and text made of the preprocessor's own pieces in no order: no crash,
    status 0 or 1, nothing left allocated, the same again on a second run.

Built and run by make unittest (unittest-tc-cpp). test_cpp long damages ten times as much. The
sanitizers are the Mac's (a -fsanitize build at -m32 hangs under the Docker image's emulation):

    cc -std=c99 -Wall -Wextra -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -Iuser/cc \
        tests/host/test_cpp.c user/cc/cpp/lex.c user/cc/cpp/cpp.c user/cc/cpp/direct.c user/cc/cpp/macro.c \
        user/cc/cpp/expr.c user/cc/tcbuf.c -o /tmp/test_cpp && /tmp/test_cpp long
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "cpp/cpp.h"

static int checks, failures;

#define CHECK(x) do { checks++; if(!(x)) { failures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); } } while(0)

/* --- the files, the messages, a run --------------------------------------------------------- */

struct mfile {
    const char *path, *text;
    long len;                           /* 0: text is a string */
    int err;                            /* load fails with this errno */
};

static const struct mfile *files;
static int nfiles, loads;
static char loaded[4096];               /* the paths read, each with a space after it */

static int mem_load(void *ctx, const char *path, struct tc_buf *out) {
    int i;

    (void)ctx;
    for(i = 0; i < nfiles; i++) {
        if(strcmp(files[i].path, path)) continue;
        if(files[i].err) return -files[i].err;
        loads++;
        if(strlen(loaded) + strlen(path) + 2 < sizeof(loaded)) {
            strcat(loaded, path);
            strcat(loaded, " ");
        }
        return tc_buf_put(out, files[i].text, files[i].len ? (size_t)files[i].len : strlen(files[i].text)) ? -ENOMEM : 0;
    }
    return -ENOENT;
}

static char said[16384];

static void keep(void *ctx, int kind, const char *file, int line, const char *text) {
    static const char *const word[] = { "note", "warning", "error", "fatal" };
    size_t n = strlen(said);

    (void)ctx;
    snprintf(said + n, sizeof(said) - n, "%s:%d: %s: %s\n", file ? file : "-", line, word[kind], text);
}

static const char *opt_inc[4], *opt_sys[4], *opt_def[8], *opt_undef[8];
static int n_inc, n_sys, n_def, n_undef, opt_markers, opt_asm;
static const char *opt_date, *opt_time;

static struct tc_buf out;               /* the last run's text, with a 0 after it */
static int status;

static void reset_opts(void) {
    n_inc = n_sys = n_def = n_undef = opt_markers = opt_asm = 0;
    opt_date = opt_time = NULL;
}

/* One run over the files there are. The text it wrote is the only thing left allocated. */
static void go(const char *path) {
    struct cpp_opts o;
    struct tc_files f;
    struct tc_diag d;

    tc_buf_free(&out);
    said[0] = loaded[0] = 0;
    loads = 0;
    memset(&o, 0, sizeof(o));
    memset(&d, 0, sizeof(d));
    f.load = mem_load;
    f.ctx = NULL;
    o.files = &f;
    o.include_dirs = opt_inc;
    o.n_include_dirs = n_inc;
    o.sys_dirs = opt_sys;
    o.n_sys_dirs = n_sys;
    o.defines = opt_def;
    o.n_defines = n_def;
    o.undefs = opt_undef;
    o.n_undefs = n_undef;
    o.no_markers = !opt_markers;
    o.assembler = opt_asm;
    o.date = opt_date;
    o.time = opt_time;
    d.say = keep;
    status = cpp_run(&o, path, &out, &d);
    checks++;
    if(tc_alloc_live != (out.p ? 1 : 0)) {
        failures++;
        printf("FAIL: %ld blocks left after a run of %s\n", tc_alloc_live - (out.p ? 1 : 0), path);
    }
    if(!out.failed) tc_buf_terminate(&out);
}

static const char *text_out(void) {
    return out.p && !out.failed ? out.p : "";
}

/* t.c with that text, alone, without markers. */
static const char *pp(const char *text) {
    static struct mfile one[1];

    one[0].path = "t.c";
    one[0].text = text;
    one[0].len = 0;
    one[0].err = 0;
    files = one;
    nfiles = 1;
    go("t.c");
    return text_out();
}

static void expect(int line, const char *in, const char *want, int want_status, const char *want_said) {
    const char *got = pp(in);

    checks++;
    if(strcmp(got, want) || status != want_status ||
       (want_said ? !strstr(said, want_said) : said[0] != 0)) {
        failures++;
        printf("FAIL test_cpp.c:%d\n--- source\n%s--- wanted (status %d)\n%s--- got (status %d)\n%s--- said\n%s",
               line, in, want_status, want, status, got, said);
        if(want_said) printf("--- wanted said: %s\n", want_said);
    }
}

/* The run just made gave that status and text, and where they are given read those files and said that. */
static void ran(int line, int want_status, const char *want, const char *want_loaded, const char *want_said) {
    checks++;
    if(status != want_status || strcmp(text_out(), want) || (want_loaded && strcmp(loaded, want_loaded)) ||
       (want_said && strcmp(said, want_said))) {
        failures++;
        printf("FAIL test_cpp.c:%d\n--- wanted (status %d)\n%s--- got (status %d)\n%s--- read: %s\n--- said\n%s",
               line, want_status, want, status, text_out(), loaded, said);
    }
}

#define RAN(st, want, files, msgs)      ran(__LINE__, st, want, files, msgs)
/* As expect(), and the messages are exactly those: none more. */
static void exactly(int line, const char *in, const char *want, int want_status, const char *want_said) {
    const char *got = pp(in);

    checks++;
    if(strcmp(got, want) || status != want_status || strcmp(said, want_said)) {
        failures++;
        printf("FAIL test_cpp.c:%d\n--- source\n%s--- wanted (status %d)\n%s--- got (status %d)\n%s--- said\n%s--- wanted said\n%s",
               line, in, want_status, want, status, got, said, want_said);
    }
}

#define ONLY(in, want, st, msgs)        exactly(__LINE__, in, want, st, msgs)
#define OK(in, want)                    expect(__LINE__, in, want, 0, NULL)
#define SAYS(in, want, st, msg)         expect(__LINE__, in, want, st, msg)

/* --- macros --------------------------------------------------------------------------------- */

static void test_macros(void) {
    OK("", "");
    OK("\n\n", "");
    OK("int x;\n", "int x;\n");
    OK("int x;", "int x;\n");                                                   /* no newline at the end */
    OK("#define A 1\nA A\n", "1 1\n");
    OK("#define A\n[A]\n", "[]\n");
    OK("#define F(x) (x+1)\nF(2) F (3) F\n", "(2+1) (3+1) F\n");
    OK("#define F(x,y) x y\nF(a,b)|F((a,b),c)|F(,)|F( , z)|F(a,)\n", "a b|(a,b) c| |z|a\n");
    OK("#define F() f\nF() F( ) F\n", "f f F\n");
    OK("#define F(x) [x]\nF() F( ) F(()) F((,)) F(a b) F(\"a,b\") F(',')\n", "[] [] [()] [(,)] [a b] [\"a,b\"] [',']\n");
    OK("#define A B\n#define B C\n#define C A\nA B C\n", "A B C\n");            /* each stops at itself */
    OK("#define foo (4 + foo)\nfoo\n", "(4 + foo)\n");
    OK("#define x (4 + y)\n#define y (2 * x)\nx|y\n", "(4 + (2 * x))|(2 * (4 + y))\n");
    OK("#define f(a) a*g\n#define g(a) f(a)\nf(2)(9)\n", "2*9*g\n");
    OK("#define AA BB\n#define BB(x) <x>\nAA(1) AA\n", "<1> BB\n");
    OK("#define F(x) [x]\nF\n\n(1) F\n", "[1]\nF\n");                            /* the ( on a later line */
    OK("#define F(x) [x]\n#define G F\nG(1) G (2)\n", "[1] [2]\n");
    OK("#define F(x) x\nF(F)(3) F(F(F(4)))\n", "F(3) 4\n");
    OK("#define foo(x) bar x\nfoo(foo) (2)\n", "bar foo (2)\n");
    OK("#define q(x) x\n#define u(a) [a]\nq(u)(5)\n", "[5]\n");                 /* u was hidden only from q */
    OK("#define NIL(x) x\n#define G_0(a) NIL(G_1)(a)\n#define G_1(a) NIL(a)\nG_0(42)\n", "42\n");
    OK("#define obj(x) x\n#define obj2 obj\nobj2(obj2)(1)\n", "obj(1)\n");
    OK("#define EMPTY\n#define F(x) (x)\nF(EMPTY) F(EMPTY EMPTY) EMPTY F EMPTY (1)\n", "() () F (1)\n");
    OK("#define LPAREN (\n#define F(x) [x]\nF LPAREN 1)\n", "F ( 1)\n");        /* a ( from a macro comes too late */
    OK("#define F(x) [x]\n#define CALL(f, a) f(a)\nCALL(F, 1)\n", "[1]\n");
    OK("#define F(x, y) x + y\n#define ARGS 1, 2\n#define APPLY(f, a) f(a)\nF((ARGS), 3)\n", "(1, 2) + 3\n");
    /* a # that is no directive is never written first on a line, where the compiler would take it for one */
    OK("#define EMPTY\nEMPTY # define X 1\nX\n", " # define X 1\nX\n");
    OK("a \\\n#define X 1\nX\n", "a\n #define X 1\nX\n");                       /* after a splice: the rest of line 1 */
    ONLY("a \\ \n#define X 1\nb \\\n  %:define Y\nX Y\n", "a\n #define X 1\nb\n %:define Y\nX Y\n", 0,
         "t.c:1: warning: white space between a \\ and the end of its line: the lines are joined all the same\n");
    OK("#define H #\n#define HH %:\n#define E\nH H\nHH x\nE ## E %:%: y\nx /* c\n */ # z\n",
       " # #\n %: x\n ## %:%: y\nx\n # z\n");
    opt_markers = 1;
    OK("#define H #\nint a;\nH 3 \"t.c\"\nH pragma x\n", "# 1 \"t.c\"\n\nint a;\n # 3 \"t.c\"\n # pragma x\n");
    opt_markers = 0;

    /* directives between a call's arguments are obeyed where they stand */
    OK("#define F(x) [x]\nF(a\n#ifdef NOPE\nb\n#else\nc\n#endif\nd)\n", "[a c d]\n");
    OK("#define G(x, y) x|y\nG(1,\n#define LATE 2\nLATE)\n", "1|2\n");
    OK("#define str(x) #x\n#define F(x) [x]\nstr(a\n#undef F\nb) F(1)\n", "\"a b\"\nF(1)\n");
    OK("#define F(x) [x]\nF\n#define NOW 1\n(NOW)\n", "F\n(1)\n");            /* and end the search for a ( */

    /* A name is marked where it is met inside its own macro's replacement, and only there (macro.c says why).
       So the REPEAT that REPEAT_INDIRECT () makes on a later scan is replaced, as GCC and clang have it. The
       expectations of this block are clang's own text. */
    OK("#define EMPTY\n#define DEFER(id) id EMPTY\n#define OBSTRUCT(id) id DEFER(EMPTY)()\n#define EXPAND(x) x\n"
       "#define REPEAT_INDIRECT() REPEAT\n#define REPEAT(n) n OBSTRUCT(REPEAT_INDIRECT)()(n)\n"
       "REPEAT(1)\nEXPAND(REPEAT(1))\nEXPAND(EXPAND(REPEAT(1)))\n",
       "1 REPEAT_INDIRECT ()()(1)\n1 REPEAT_INDIRECT ()()()(1)\n1 REPEAT_INDIRECT ()()()()(1)\n");
#define LOOPS \
    "#define NONE()\n#define LATER(m) m NONE()\n#define LATER2(m) m LATER(NONE)()\n" \
    "#define SCAN(...) SCAN1(SCAN1(SCAN1(__VA_ARGS__)))\n#define SCAN1(...) SCAN2(SCAN2(SCAN2(__VA_ARGS__)))\n" \
    "#define SCAN2(...) __VA_ARGS__\n#define GLUE(a, b) a ## b\n#define GLUE2(a, b) GLUE(a, b)\n" \
    "#define LESS1(n) GLUE(LESS1_, n)\n#define LESS1_1 0\n#define LESS1_2 1\n#define LESS1_3 2\n#define LESS1_4 3\n" \
    "#define PICK2(a, b, ...) b\n#define PICK2X(...) PICK2(__VA_ARGS__)\n#define IS0(n) PICK2X(GLUE(IS0_, n), 0, ~)\n" \
    "#define IS0_0 ~, 1\n#define UNLESS(c) GLUE2(UNLESS_, c)\n#define UNLESS_0(...) __VA_ARGS__\n#define UNLESS_1(...)\n" \
    "#define COUNT(n, m) UNLESS(IS0(n)) (LATER2(COUNT_AGAIN) () (LESS1(n), m) m(LESS1(n)))\n#define COUNT_AGAIN() COUNT\n" \
    "#define SHOW(i) i\n#define WHILE(n, acc) GLUE2(WHILE_, IS0(n)) (n, acc)\n#define WHILE_1(n, acc) acc\n" \
    "#define WHILE_0(n, acc) LATER2(WHILE_AGAIN) () (LESS1(n), acc n)\n#define WHILE_AGAIN() WHILE\n"
    OK(LOOPS "COUNT(4, SHOW)\nSCAN2(COUNT(4, SHOW))\nSCAN(COUNT(4, SHOW))\n",              /* a counted loop: one turn a scan */
       "COUNT_AGAIN () (3, SHOW) 3\nCOUNT_AGAIN () (2, SHOW) 2 3\n0 1 2 3\n");
    OK(LOOPS "SCAN(WHILE(3, x))\nSCAN(COUNT(2, SHOW)) | SCAN(WHILE(4, y)) | COUNT_AGAIN | LATER(SHOW)(7) | SCAN2(LATER(SHOW)(7))\n",
       "x 3 2 1\n0 1 | y 4 3 2 1 | COUNT_AGAIN | SHOW (7) | 7\n");
    /* the mark and ##: a name ## makes is a new name, without it; beside an empty argument the name is itself, with it */
    OK("#define foo foo\n#define foo_impl 1\n#define CAT_(a,b) a##b\n#define CAT(a,b) CAT_(a,b)\nCAT(foo, _impl)\n", "1\n");
    OK("#define SELF SELF + 1\n#define PST(a,b) a##b\n#define PST2(a,b) PST(a,b)\n"
       "PST2(, SELF) | PST2(SELF,) | PST2(SELF, 1) | PST2(SE, LF) | SELF\n"
       "#define SELF1 9\n#define ID(x) x\nID(SELF) ID(PST2(SELF, 1)) ID(ID(SELF)) PST2(ID(SELF),) PST(SELF,)\n",
       "SELF + 1 | SELF + 1 | SELF + 11 | SELF + 1 | SELF + 1\nSELF + 1 SELF + 11 SELF + 1 SELF + 1 SELF + 1\n");

    /* variable arguments */
    OK("#define V(...) <__VA_ARGS__>\nV() V(a) V(a,b , c) V((a,b),)\n", "<> <a> <a,b , c> <(a,b),>\n");
    OK("#define W(f,...) f(__VA_ARGS__)\nW(p) W(p,1) W(p,1,2) W(p,)\n", "p() p(1) p(1,2) p()\n");
    OK("#define S(...) #__VA_ARGS__\nS() S(a) S( a , b ) S(\"x\", 'y')\n", "\"\" \"a\" \"a , b\" \"\\\"x\\\", 'y'\"\n");
    OK("#define C(a, ...) a ## __VA_ARGS__\nC(x) C(x,y) C(x,y,z) C(,y)\n", "x xy xy,z y\n");
    OK("#define e(fmt, ...) printf(fmt, __VA_ARGS__)\ne(\"%d\", 1);\n", "printf(\"%d\", 1);\n");

    /* # */
    OK("#define S(x) #x\nS(a  b) S( \"q\\n\" ) S('\\0') S(  ) S(a /* c */ b) S(@) S(a\n b)\n",
       "\"a b\" \"\\\"q\\\\n\\\"\" \"'\\\\0'\" \"\" \"a b\" \"@\" \"a b\"\n");
    OK("#define S(x) #x\n#define X(x) S(x)\n#define N 5\nS(N) X(N) X(N N)\n", "\"N\" \"5\" \"5 5\"\n");
    OK("#define S(x) # x\nS(1+2) S((a,)) S(L\"w\") S(x ## y) S(-1) S(- 1)\n",
       "\"1+2\" \"(a,)\" \"L\\\"w\\\"\" \"x ## y\" \"-1\" \"- 1\"\n");
    SAYS("#define S(x) #x\nS(\\) S(a \\\\) S(a\\\\\\) S(\\n)\n", "\"\" \"a \\\\\" \"a\\\\\" \"\\n\"\n", 0,
         "t.c:2: warning: # makes a string that ends in \\: the \\ is dropped\nt.c:2: warning: # makes a string that ends in \\: the \\ is dropped\n");
    OK("#define H # x\nH\n", " # x\n");                                          /* no parameters: # is a token */
    OK("#define S(a, b) #a #b\nS(,) S(x,) S(,y)\n", "\"\" \"\" \"x\" \"\" \"\" \"y\"\n");
    /* white space stays where what stood in it came to nothing: an empty argument, a macro that is empty (clang's text) */
    OK("#define p\n#define S(x) #x\n#define T(x) S(x)\n#define S3(a,p,b) T(a p+b)\n"
       "#define S4(a,p,b) T(a p b|p a|a p|p|a  p  p  b|a/**/p/**/b)\n"
       "T(a p+b) S3(a,,b) S4(a,,b) T(p a) T(a p) T( p ) T(a p p b)\n",
       "\"a +b\" \"a +b\" \"a b| a|a ||a b|a b\" \"a\" \"a\" \"\" \"a b\"\n");
    OK("#define S(x) #x\n#define T(x) S(x)\n#define E\n"
       "#define U(x) S(x E)|S(E x)|S(x E x)|T(x E)|T(E x)|T(x E x)|T(x E E x)|T(x E+x)\nU(z)\n",
       "\"z E\"|\"E z\"|\"z E z\"|\"z\"|\"z\"|\"z z\"|\"z z\"|\"z +z\"\n");
    OK("#define S(x) #x\n#define T(x) S(x)\n#define V(x,y) T(x y)|T(x y x)|T(x+y+x)|T(x +y+ x)|T(y x)|T(x y)\nV(a,) V(,) V(,b)\n",
       "\"a\"|\"a a\"|\"a++a\"|\"a ++ a\"|\"a\"|\"a\" \"\"|\"\"|\"++\"|\"++\"|\"\"|\"\" \"b\"|\"b\"|\"+b+\"|\"+b+\"|\"b\"|\"b\"\n");
    OK("#define F(a,p,b) [a p b] [a p] [p b] [p] <a p,p b>\nF(1,,2) F(,,) F(,3,)\n",
       "[1 2] [1 ] [ 2] [] <1 , 2> [ ] [ ] [ ] [] < , > [ 3 ] [ 3] [3 ] [3] < 3,3 >\n");

    /* ## */
    OK("#define C(a,b) a##b\nC(x,y) C(1,2) C(x,) C(,y) C(,) C(<,<) C(<<,=) C(-,>) C(.,5) C(1,e) C(1e,+3)\n",
       "xy 12 x y << <<= -> .5 1e 1e+ 3\n");
    OK("#define C(a,b) a##b\nC(L,'a') C(L,\"s\") C(x, 1) C(0x, 1f) C(%:,%:) C(#,#)\n",
       "L'a' L\"s\" x1 0x1f %:%: ##\n");
    OK("#define C(a,b) a##b\n#define xy 42\nC(x,y) C(x, y) C( x , y )\n", "42 42 42\n");
    OK("#define C(a,b) a##b\n#define x 1\n#define y 2\nC(x,y)\n", "xy\n");     /* beside ## an argument stays as written */
    OK("#define C(a,b) a##b\n#define X(a,b) C(a,b)\n#define x 1\n#define y 2\nX(x,y)\n", "12\n");
    OK("#define T(a,b,c) a##b##c\nT(1,2,3) T(,2,3) T(1,,3) T(1,2,) T(,,3) T(,2,) T(1,,) T(,,)\n", "123 23 13 12 3 2 1\n");
    OK("#define C(a,b) a b##a b\nC(x y, p q)\n", "x y p qx y p q\n");          /* only the tokens that touch are joined */
    OK("#define O a ## b ## c\nO\n", "abc\n");
    OK("#define O a ## 1\n#define a1 [ok]\nO\n", "[ok]\n");
    OK("#define C(a) a ## __LINE__\nC(v)\n", "v__LINE__\n");
    OK("#define C(a,b) a ## #b\nC(L, x)\n", "L\"x\"\n");
    OK("#define C(a,b) a ## b\n#define LINE C(__LI, NE__)\nLINE\n", "3\n");    /* the name ## made is replaced */
    OK("#define hash_hash # ## #\n#define mkstr(a) # a\n#define in_between(a) mkstr(a)\n"
       "#define join(c, d) in_between(c hash_hash d)\nchar p[] = join(x, y);\n", "char p[] = \"x ## y\";\n");

    /* a call that begins in a replacement and ends after it: the replacement is over when the arguments are
       looked at, so its macro is replaced in them again (the third review; clang and GCC give these) */
    ONLY("#define ID(x) x\n#define A ID( B\n#define B A )\nA ) ) ) )\n", "B ) ) )\n", 0, "");
    ONLY("#define ID(x) x\n#define G(x) K )\n#define K ID( G (1)\nK )\n", "G (1)\n", 0, "");
    ONLY("#define CAT(a,b) a ## b\n#define G(x) K )\n#define K CAT(, z G (1)\nK )\n", "z CAT(, z G (1) )\n", 0, "");
    /* and what the ) is still inside of stays hidden: here the ) is A's own, so A is not replaced in f's argument */
    ONLY("#define f(x) x\n#define A f(A)\nA\n#define B f( B\n#define C B ) C\nC\n", "A\nB C\n", 0, "");

    /* redefinition: the same again is nothing, another is said and takes over */
    OK("#define A 1\n#define A 1\n#define A /* c */ 1 // d\nA\n", "1\n");
    OK("#define F(x) ( x )\n#define F( x ) (  x  )\nF(1)\n", "( 1 )\n");
    SAYS("#define A 1\n#define A 2\nA\n", "2\n", 0, "t.c:2: warning: \"A\" redefined\nt.c:1: note: \"A\" was defined here\n");
    SAYS("#define A (1)\n#define A ( 1 )\nA\n", "( 1 )\n", 0, "redefined");
    SAYS("#define F(x) x\n#define F(y) y\nF(1)\n", "1\n", 0, "redefined");
    SAYS("#define F(x) x\n#define F x\nF(1)\n", "x(1)\n", 0, "redefined");
    OK("#define A 1\n#undef A\n#undef A\n#undef NEVER\nA\n#define A 2\nA\n", "A\n2\n");

    /* white space before something that came to nothing (an empty argument, a ## of two) is still white space
       when that was the last thing of its replacement: it stands before what follows the call, and # shows it.
       (The third review; clang 16 and GCC 12.2 give the first line, and clang every line here. GCC puts a
       space more where the empty thing is first: "- y", "- b", and "a a c" in the last.) */
    ONLY("#define S(x) #x\n#define XS(x) S(x)\n#define F(q) a q\n#define G(p,q) p q\n#define C(a,b) x a ## b\n"
         "XS(F()b) XS(F()+) XS((F())) XS([F()]) XS(-G(a,)-) XS(<G(,)>) XS(C(,)+)\n",
         "\"a b\" \"a +\" \"(a )\" \"[a ]\" \"-a -\" \"< >\" \"x +\"\n", 0, "");
    ONLY("#define S(x) #x\n#define XS(x) S(x)\n#define F(q) a q\n#define G(p,q) p q\n#define C(a,b) x a ## b\n"
         "#define C1(a,b) x a ## b y\n#define C2(a,b) x a ## b+\n#define C4(a,b) x a##b\n#define C5(a,b) a ## b y\n"
         "#define C7(a,b,c) x a ## b c+\n#define C8(a) x a+\n#define H(q) q b\n"
         "XS(C1(,)) XS(C2(,)) XS(C4(,)+) XS(-C5(,)) XS(C(,)) XS(C7(,,)) XS(C8())\n"
         "XS(-F()) XS(-H()) XS(-G(,b)) XS(F()F()b) XS(F() b) XS(G(,)G(,)+) XS(F(F())c)\n",
         "\"x y\" \"x +\" \"x +\" \"-y\" \"x\" \"x +\" \"x +\"\n"
         "\"-a\" \"-b\" \"-b\" \"a a b\" \"a b\" \"+\" \"a ac\"\n", 0, "");
    OK("#define F(q) a q\n#define G() F()\n#define S(x) #x\n#define XS(x) S(x)\nXS(G()+) XS(G()G()+)\nF()+ F()\n+\n",
       "\"a +\" \"a a +\"\na + a\n+\n");                /* through a macro, and in the text itself */
}

/* The standard's examples: 6.10.3.5, the ones that show what a replacement is. */
static void test_standard(void) {
    OK("#define x 3\n#define f(a) f(x * (a))\n#undef x\n#define x 2\n#define g f\n#define z z[0]\n#define h g(~\n"
       "#define m(a) a(w)\n#define w 0,1\n#define t(a) a\n#define p() int\n#define q(x) x\n#define r(x,y) x ## y\n"
       "#define str(x) # x\n"
       "f(y+1) + f(f(z)) % t(t(g)(0) + t)(1);\n"
       "g(x+(3,4)-w) | h 5) & m\n"
       "(f)^m(m);\n"
       "p() i[q()] = { q(1), r(2,3), r(4,), r(,5), r(,) };\n"
       "char c[2][6] = { str(hello), str() };\n",
       "f(2 * (y+1)) + f(2 * (f(2 * (z[0])))) % f(2 * (0)) + t(1);\n"
       "f(2 * (2+(3,4)-0,1)) | f(2 * (~ 5)) & f(2 * (0,1))\n"
       "^m(0,1);\n"
       "int i[] = { 1, 23, 4, 5, };\n"
       "char c[2][6] = { \"hello\", \"\" };\n");
    {
        static const struct mfile ex5[] = {
            { "t.c",
              "#define xstr(s) str(s)\n#define str(s) # s\n"
              "#define debug(s, t) printf(\"x\" # s \"= %d, x\" # t \"= %s\", \\\n x ## s, x ## t)\n"
              "#define INCFILE(n) vers ## n\n#define glue(a, b) a ## b\n#define xglue(a, b) glue(a, b)\n"
              "#define HIGHLOW \"hello\"\n#define LOW LOW \", world\"\n"
              "debug(1, 2);\n"
              "fputs(str(strncmp(\"abc\\0d\", \"abc\", '\\4') // this goes away\n == 0) str(: @\\n), s);\n"
              "#include xstr(INCFILE(2).h)\n"
              "glue(HIGH, LOW);\n"
              "xglue(HIGH, LOW)\n", 0, 0 },
            { "vers2.h", "int vers2;\n", 0, 0 }
        };

        files = ex5;
        nfiles = 2;
        go("t.c");
        CHECK(status == 0 && said[0] == 0);
        CHECK(!strcmp(text_out(),
                      "printf(\"x\" \"1\" \"= %d, x\" \"2\" \"= %s\", x1, x2);\n"
                      "fputs(\"strncmp(\\\"abc\\\\0d\\\", \\\"abc\\\", '\\\\4') == 0\"\n"
                      "\": @\\n\", s);\n"
                      "int vers2;\n"
                      "\"hello\";\n"
                      "\"hello\" \", world\"\n"));
    }
    OK("#define t(x,y,z) x ## y ## z\nint j[] = { t(1,2,3), t(,4,5), t(6,,7), t(8,9,),\n t(10,,), t(,11,), t(,,12), t(,,) };\n",
       "int j[] = { 123, 45, 67, 89,\n 10, 11, 12, };\n");
    SAYS("#define OBJ_LIKE (1-1)\n#define OBJ_LIKE /* white space */ (1-1) /* other */\n"
         "#define FUNC_LIKE(a) ( a )\n#define FUNC_LIKE( a )( /* note the white space */ \\\n a /* other stuff on this line\n */ )\n"
         "#define OBJ_LIKE (0)\n#define OBJ_LIKE (1 - 1)\n#define FUNC_LIKE(b) ( a )\n#define FUNC_LIKE(b) ( b )\n",
         "", 0,
         "t.c:7: warning: \"OBJ_LIKE\" redefined\nt.c:1: note: \"OBJ_LIKE\" was defined here\n"
         "t.c:8: warning: \"OBJ_LIKE\" redefined\nt.c:7: note: \"OBJ_LIKE\" was defined here\n"
         "t.c:9: warning: \"FUNC_LIKE\" redefined\nt.c:3: note: \"FUNC_LIKE\" was defined here\n"
         "t.c:10: warning: \"FUNC_LIKE\" redefined\nt.c:9: note: \"FUNC_LIKE\" was defined here\n");
    OK("#define debug(...) fprintf(stderr, __VA_ARGS__)\n#define showlist(...) puts(#__VA_ARGS__)\n"
       "#define report(test, ...) ((test)?puts(#test):\\\n printf(__VA_ARGS__))\n"
       "debug(\"Flag\");\ndebug(\"X = %d\\n\", x);\nshowlist(The first, second, and third items.);\n"
       "report(x>y, \"x is %d but y is %d\", x, y);\n",
       "fprintf(stderr, \"Flag\");\nfprintf(stderr, \"X = %d\\n\", x);\nputs(\"The first, second, and third items.\");\n"
       "((x>y)?puts(\"x>y\"): printf(\"x is %d but y is %d\", x, y));\n");
}

/* --- the text itself: comments, splices, literals, spacing ---------------------------------- */

static void test_text(void) {
    OK("a/* c */b // d\nc/**/d /* e\n f */ g\n", "a b\nc d\ng\n");
    OK("a // one \\\n still the comment\nb\n", "a\nb\n");
    OK("/\\\n* a comment *\\\n/ x /\\\n/ gone\ny\n", "  x\ny\n");
    OK("a\\\nb c\\\n d\n\"str\\\ning\" 'x\\\n'\n#def\\\nine X 1\nX\n", "ab\nc\nd\n\"string\"\n'x'\n1\n");
    OK("a\\\r\nb\r\nc\r\n", "ab\nc\n");                                         /* DOS line ends */
    OK("x \\\n\\\n\\\ny\n__LINE__\n", "x\ny\n5\n");
    OK("\"a  b\" 'c' L\"w\" L'x' \"\\\"\" '\\'' \"/* no */\" '\"' \"//\"\n", "\"a  b\" 'c' L\"w\" L'x' \"\\\"\" '\\'' \"/* no */\" '\"' \"//\"\n");
    OK("1e+5 0x1p-3 .5 1.e-2 12abc 1..2 0xe+1 1_000 .5.e+.\n", "1e+5 0x1p-3 .5 1.e-2 12abc 1..2 0xe+1 1_000 .5.e+.\n");
    /* hexadecimal floating constants, as libsurf's float.h writes its limits: p+ and p- belong to the number */
    OK("0x1.fffffep+127f 0x1p-126f 0x1.fffffffffffffp+1023 0X1.8P+1L 0x.8p-1 0x1p+2+3 0x1P-2-x 0x1e+2\n",
       "0x1.fffffep+127f 0x1p-126f 0x1.fffffffffffffp+1023 0X1.8P+1L 0x.8p-1 0x1p+2+3 0x1P-2-x 0x1e+2\n");
    OK("#define FLT_MAX 0x1.fffffep+127f\n#define FLT_MIN 0x1p-126f\n#define P 0x1p\n#define S(x) #x\n#define T(x) S(x)\n"
       "-FLT_MAX FLT_MAX-1 (FLT_MIN) T(FLT_MAX) FLT_MAX+FLT_MIN P+1 P-FLT_MIN\n",
       "-0x1.fffffep+127f 0x1.fffffep+127f-1 (0x1p-126f) \"0x1.fffffep+127f\" 0x1.fffffep+127f+0x1p-126f 0x1p +1 0x1p -0x1p-126f\n");
    OK("a+++++b a---b a<<=b a>>=b a...b a..b a->*b\n", "a+++++b a---b a<<=b a>>=b a...b a. .b a->*b\n");
    OK("%:define D <: :> <% %>\nD\n%:define DC(a,b) a%:%:b\nDC(x,y)\n%: define S(x) %:x\nS(q)\n", "<: :> <% %>\nxy\n\"q\"\n");
    OK("?\?= ?\?( ?\?/ ?\?) ?\?< ?\?! ?\?> ?\?-\n",
       "?\?= ?\?( ?\?/ ?\?) ?\?< ?\?! ?\?> ?\?-\n");             /* no trigraphs (the \ keeps this compiler from them) */
    OK("a $ b @ c ` d \\ e\n", "a $ b @ c ` d \\ e\n");
    OK("caf\303\251 = \"\303\251\";\n", "caf\303\251 = \"\303\251\";\n");       /* bytes over 127 go through */
    OK("  int   x ;\n\tint\ty;\n        z\n", "  int x ;\n        int y;\n        z\n");
    OK("\f\vx\n", "  x\n");
    OK("#define E\n#define I(x) x\n+E+ -E- -E> <E< <E: .E. /E/ /E* E*E/ &E& |E| =E= #E# %E: I(a)I(b) x E(E)E y\n",
       "+ + - - - > < < < : . . / / / * */ & & | | = = # # % : a b x () y\n");
    OK("#define I(x) x\nI(L)'a' I(L)\"s\" I(a)1 I(1)a I(1)1 I(.)1 I(x)(y) I(\"a\")\"b\" I(1)-1 I(1e)-1\n",
       "L 'a' L \"s\" a 1 1 a 1 1 . 1 x(y) \"a\"\"b\" 1-1 1e -1\n");
    OK("x\n\n\n\n\n\n\n\n\n\n\n\n\ny\n", "x\ny\n");
    OK("#define F(a) a\nF(1\n2\n3) 4\n5\n", "1 2 3\n4\n5\n");
}

/* --- #if ------------------------------------------------------------------------------------ */

static void test_conditionals(void) {
    OK("#if 1\na\n#else\nb\n#endif\n#if 0\nc\n#else\nd\n#endif\n", "a\nd\n");
    OK("#if 0\na\n#elif 1\nb\n#elif 1\nc\n#else\nd\n#endif\n", "b\n");
    OK("#if 0\na\n#elif 0\nb\n#else\nd\n#endif\n", "d\n");
    OK("#if 1\na\n#elif 1/0\nb\n#elif garbage (\nc\n#endif\n", "a\n");        /* an #elif after a taken group is not read */
    OK("#define A\n#ifdef A\n1\n#endif\n#ifndef A\n2\n#endif\n#ifdef B\n3\n#else\n4\n#endif\n#ifndef B\n5\n#endif\n", "1\n4\n5\n");
    OK("#if 0\n#if 1\na\n#else\nb\n#endif\n#elif 1\nc\n#endif\n", "c\n");
    OK("#if 0\n#error not this\n#bogus directive\n#include \"nowhere.h\"\n#define X 1\nit's \"unclosed\n/* a\n#endif\n*/\n#endif\nX\n", "X\n");
    OK("#if 0\n#if 1\n#else junk is said only where it is read\n#endif junk\n#ifdef X junk\n#endif\n#endif\n", "");
    OK("#define A 1\n#if defined A && defined(A) && !defined B && !defined ( B )\nyes\n#endif\n", "yes\n");
    OK("#if defined(__FILE__) && defined __LINE__ && defined __DATE__ && defined __TIME__ && defined __STDC__\nyes\n#endif\n", "yes\n");
    OK("#define D defined\n#define X 1\n#define HAS_X defined(X)\n#define HAS_Y D Y\n#if HAS_X && D X && D(X) && !HAS_Y\nyes\n#endif\n", "yes\n");
    OK("#define F(x) (x + 1)\n#define N 2\n#if F(N) == 3 && UNKNOWN == 0 && true == 0 && N\nyes\n#endif\n", "yes\n");
    OK("#if (2 || 1/0) && !(0 && 1/0) && (1 ? 2 : 1/0) && (0 ? 1/0 : 2)\nyes\n#endif\n", "yes\n");
    OK("#  if 1 /* c */ // d\n   #   define X 1\n#\n# /* nothing */\nX\n  # endif\n", "1\n");
    OK("#ifdef X\n#elif defined(Y)\n#else\nnone\n#endif\n", "none\n");
    SAYS("#if 0\n#else junk\n#endif junk\n#ifdef A junk\n#endif\n#ifndef A junk\n#endif\n#undef A junk\n", "", 0,
         "t.c:2: warning: extra tokens at end of #else directive\nt.c:3: warning: extra tokens at end of #endif directive\n"
         "t.c:4: warning: extra tokens at end of #ifdef directive\nt.c:6: warning: extra tokens at end of #ifndef directive\n"
         "t.c:8: warning: extra tokens at end of #undef directive\n");
    SAYS("#else\n#elif 1\n#endif\nx\n", "x\n", 1,
         "t.c:1: error: #else without #if\nt.c:2: error: #elif without #if\nt.c:3: error: #endif without #if\n");
    SAYS("#if 1\n#else\n#else\na\n#elif 1\nb\n#endif\n", "", 1, "t.c:3: error: #else after #else\nt.c:5: error: #elif after #else\n");
    SAYS("#if 1\na\n#if 0\n#ifdef X\n", "a\n", 1,
         "t.c:4: error: this #if has no #endif\nt.c:3: error: this #if has no #endif\nt.c:1: error: this #if has no #endif\n");
    SAYS("#ifdef\n#endif\n#ifndef 3\n#endif\n#ifdef \"x\"\n#endif\n", "", 1,
         "t.c:1: error: #ifdef needs a name after it\nt.c:3: error: #ifndef needs a name, not \"3\"\n"
         "t.c:5: error: #ifdef needs a name, not \"\"x\"\"\n");
}

/* x is true, and so is the same asked the other way round where that is said */
static void truth(int line, const char *expr, int want) {
    char src[512];
    const char *got;

    snprintf(src, sizeof(src), "#if %s\nyes\n#else\nno\n#endif\n", expr);
    got = pp(src);
    checks++;
    if(strcmp(got, want ? "yes\n" : "no\n") || status != 0) {
        failures++;
        printf("FAIL test_cpp.c:%d: #if %s gave %s(status %d) %s", line, expr, got, status, said);
    }
}

#define T(e) truth(__LINE__, e, 1)
#define F(e) truth(__LINE__, e, 0)

static void test_arithmetic(void) {
    T("1"); F("0"); T("-1"); T("2 - 1"); F("1 - 1"); T("!0"); F("!5"); T("~0"); F("~-1"); T("+3"); T("- -1");
    T("1 + 2 * 3 == 7"); T("(1 + 2) * 3 == 9"); T("10 - 4 - 3 == 3"); T("100 / 10 / 5 == 2"); T("7 % 4 == 3");
    T("1 << 4 == 16"); T("256 >> 4 == 16"); T("1 << 2 + 1 == 8"); T("3 & 5 == 5");    /* == binds tighter than & */
    T("(3 & 5) == 1"); T("(3 | 5) == 7"); T("(3 ^ 5) == 6"); F("1 | 0 && 0"); T("1 || 0 && 0"); F("(1 || 0) && 0"); T("0 && 0 || 1");
    T("1 < 2"); F("2 < 1"); T("2 > 1"); T("1 <= 1"); T("1 >= 1"); F("1 != 1"); T("3 > 2 > 0"); F("3 > 2 > 1");
    T("1 ? 2 : 0"); F("0 ? 2 : 0"); T("0 ? 0 : 1 ? 2 : 0"); T("(1 ? 0 : 1) == 0"); T("1 ? 1 , 0 : 0 , 1"); F("(1, 0)");
    T("0x10 == 16"); T("010 == 8"); T("0XfF == 255"); T("1 == 1L && 1 == 1LL && 1U == 1ul && 1 == 1llu && 1 == 1Ull");
    T("'a' == 97"); T("'\\n' == 10"); T("'\\0' == 0"); T("'\\x41' == 65"); T("'\\101' == 65"); T("'\\\\' == 92");
    T("'\\'' == 39"); T("'\"' == 34"); T("'\\?' == 63"); T("'\\a' == 7 && '\\b' == 8 && '\\f' == 12 && '\\r' == 13");
    T("'\\t' == 9 && '\\v' == 11"); T("'\\377' < 0"); T("'\\377' == -1"); T("'\\xff' == -1"); T("'\\200' == -128");
    T("'ab' == 24930"); T("'abcd' == 1633837924"); T("L'a' == 97"); T("L'\\xff' == 255"); T("'\\1234' == 21300");
    /* 64 bits, and the sign */
    T("9223372036854775807 > 0"); T("9223372036854775807 + 1 < 0"); T("-9223372036854775807 - 1 < 0");
    T("18446744073709551615u == -1"); T("0xffffffffffffffff == -1"); T("0xffffffffffffffff > 0");
    T("4294967296 == 1 << 32"); T("1 << 63 < 0"); T("1u << 63 > 0"); F("1 << 64"); F("1 << 1000"); T("-1 >> 70 == -1");
    T("-1 >> 1 == -1"); T("-8 >> 1 == -4"); T("-1u >> 63 == 1"); T("-8 >> -1 == -16"); T("8 << -1 == 4"); F("8u >> 64");
    F("-1 < 0u"); T("-1 < 0"); T("-1 > 0u"); T("1u - 2 > 0"); F("1 - 2 > 0"); T("(1 ? -1 : 0u) > 0"); T("(0 ? 0u : -1) > 0");
    T("-7 / 2 == -3"); T("-7 % 2 == -1"); T("7 / -2 == -3"); T("7 % -2 == 1"); T("-7 / -2 == 3"); T("-7 % -2 == -1");
    T("(-9223372036854775807 - 1) / -1 < 0"); T("(-9223372036854775807 - 1) % -1 == 0"); T("-1 / 2u == 9223372036854775807");
    T("18446744073709551615u / 3 == 6148914691236517205"); T("18446744073709551615u % 10 == 5");
    T("18446744073709551615u / 18446744073709551615u == 1"); T("9223372036854775808u / 9223372036854775809u == 0");
    T("1000000007 * 1000000009 == 1000000016000000063"); T("0xdeadbeefcafe * 0x10001 == 0xdeae9d9d89edcafe");
    T("!0 == 1 && !!7 == 1 && !-1 == 0"); T("~0u == 18446744073709551615u"); T("-(-9223372036854775807 - 1) < 0");

    SAYS("#if\n#endif\n", "", 1, "t.c:1: error: #if with no expression\n");
    SAYS("#if 1.0\n#endif\n", "", 1, "t.c:1: error: #if: a floating constant cannot be used: \"1.0\"\n");
    SAYS("#if 1e5\n#endif\n#if 0x1p3\n#endif\n", "", 1, "floating constant cannot be used: \"0x1p3\"");
    SAYS("#if 1 +\n#endif\n", "", 1, "t.c:1: error: #if: the expression ends early\n");
    SAYS("#if (1\n#endif\n", "", 1, "t.c:1: error: #if: a ) is missing\n");
    SAYS("#if 1 2\n#endif\n", "", 1, "t.c:1: error: #if: unexpected \"2\"\n");
    SAYS("#if 1 )\n#endif\n", "", 1, "t.c:1: error: #if: unexpected \")\"\n");
    SAYS("#if \"s\"\n#endif\n", "", 1, "t.c:1: error: #if: this cannot be used: \"\"s\"\"\n");
    SAYS("#if 1/0\n#endif\n#if 1 % 0\n#endif\n", "", 1, "t.c:1: error: #if: division by zero\nt.c:3: error: #if: division by zero\n");
    SAYS("#if 08\n#endif\n#if 0x\n#endif\n#if 1uu\n#endif\n#if 1lL\n#endif\n#if 12ab\n#endif\n", "", 1,
         "t.c:1: error: #if: this is not an integer constant: \"08\"\nt.c:3: error: #if: this is not an integer constant: \"0x\"\n"
         "t.c:5: error: #if: this is not an integer constant: \"1uu\"\nt.c:7: error: #if: this is not an integer constant: \"1lL\"\n"
         "t.c:9: error: #if: this is not an integer constant: \"12ab\"\n");
    SAYS("#if 99999999999999999999\n#endif\n#if 0x10000000000000000\n#endif\n", "", 1,
         "t.c:1: error: #if: this number is too large: \"99999999999999999999\"\nt.c:3: error: #if: this number is too large:");
    SAYS("#if 9223372036854775808\nyes\n#endif\n", "yes\n", 0, "t.c:1: warning: #if: 9223372036854775808 is so large that it is unsigned\n");
    SAYS("#if 1 ? 2\n#endif\n", "", 1, "t.c:1: error: #if: a : is missing after ?\n");
    SAYS("#if '\\q'\n#endif\n#if ''\n#endif\n#if '\\x'\n#endif\n", "", 1,
         "t.c:1: error: #if: unknown escape in \"'\\q'\"\nt.c:3: error: #if: an empty character constant\n"
         "t.c:5: error: #if: \\x needs hexadecimal digits after it: \"'\\x'\"\n");
    SAYS("#if defined\n#endif\n#if defined(\n#endif\n#if defined(A\n#endif\n#if defined 1\n#endif\n", "", 1,
         "t.c:1: error: \"defined\" needs a name after it\nt.c:3: error: \"defined\" needs a name after it\n"
         "t.c:5: error: \"defined\" needs a name after it\nt.c:7: error: \"defined\" needs a name after it\n");
    SAYS("#define D defined\n#define X 1\n#define I(x) x\n#if I(D X)\n#endif\n", "", 1, "t.c:4: error: \"defined\" needs a name after it\n");
    SAYS("#if 1 = 1\n#endif\n#if a.b\n#endif\n#if f(1)\n#endif\n", "", 1,
         "t.c:1: error: #if: unexpected \"=\"\nt.c:3: error: #if: unexpected \".\"\nt.c:5: error: #if: unexpected \"(\"\n");
    SAYS("#if 0\n#elif 1 +\na\n#else\nb\n#endif\n", "b\n", 1, "t.c:2: error: #if: the expression ends early\n");
}

/* --- the other directives ------------------------------------------------------------------- */

static void test_directives(void) {
    /* what the preprocessor says of itself */
    OK("__STDC__ __STDC_VERSION__ __STDC_HOSTED__ __i386__ __surfos__ __SURFCC__\n", "1 199901L 1 1 1 1\n");
    OK("__CHAR_BIT__ __SIZEOF_INT__ __SIZEOF_LONG__ __SIZEOF_POINTER__ __SIZE_TYPE__ __PTRDIFF_TYPE__\n", "8 4 4 4 unsigned int int\n");
    OK("#ifdef __GNUC__\ngnu\n#endif\n#if defined(__x86_64__) || defined(__linux__) || defined(__APPLE__)\nhost\n#endif\n", "");
    OK("__LINE__\n\n__LINE__ __FILE__\n", "1\n3 \"t.c\"\n");
    OK("__DATE__ __TIME__\n", "\"??? ?? ????\" \"??:??:??\"\n");
    opt_date = "Nov 22 2026";
    opt_time = "12:34:56";
    OK("__DATE__ __TIME__\n", "\"Nov 22 2026\" \"12:34:56\"\n");
    reset_opts();
    OK("#define L __LINE__\n#define F(x) x L\nL\nF(\n__LINE__\n)\n", "3\n5 4\n");    /* an argument's own line; the call's */
    OK("#define str(x) #x\n#define xstr(x) str(x)\nxstr(__LINE__) xstr(__FILE__)\n", "\"3\" \"\\\"t.c\\\"\"\n");

    /* #line */
    OK("#line 100\n__LINE__\n__LINE__ __FILE__\n", "100\n101 \"t.c\"\n");
    OK("#line 7 \"new.c\"\n__LINE__ __FILE__\n", "7 \"new.c\"\n");
    OK("#define N 50\n#define NAME \"m.c\"\n#line N NAME\n__LINE__ __FILE__\n", "50 \"m.c\"\n");
    OK("# 33 \"gen.c\" 1 3\n__LINE__ __FILE__\n# 5\n__LINE__\n", "33 \"gen.c\"\n5\n");
    OK("#line 10 \"a\\\\b\\\"c\"\n__FILE__\n", "\"a\\\\b\\\"c\"\n");
    OK("#line 2147483647\n__LINE__\n__LINE__\n", "2147483647 2147483647\n");           /* the count stops there */
    SAYS("#line\n#line x\n#line 12 x\n#line 2147483648\n#line 1.5\n#line 0x10\n", "", 1,
         "t.c:1: error: #line needs a line number\nt.c:2: error: #line needs a line number\n"
         "t.c:3: error: #line: \"x\" is not a file name in quotes\n"
         "t.c:4: error: #line: \"2147483648\" is not a line number (1 to 2147483647)\n"
         "t.c:5: error: #line: \"1.5\" is not a line number (1 to 2147483647)\n"
         "t.c:6: error: #line: \"0x10\" is not a line number (1 to 2147483647)\n");
    SAYS("#line 5 \"f\" junk\n#line 0\n", "", 0, "t.c:1: warning: extra tokens at end of #line directive\nf:5: warning: #line 0: lines are counted from 1\n");

    /* #error, #warning */
    SAYS("#error  this   is \"bad\" isn't it\nx\n", "x\n", 1, "t.c:1: error: #error this is \"bad\" isn't it\n");
    SAYS("#warning take care\nx\n", "x\n", 0, "t.c:1: warning: #warning take care\n");
    SAYS("#error\n", "", 1, "t.c:1: error: #error \n");

    /* #pragma and _Pragma */
    OK("a\n#pragma pack(1)\nb\n", "a\n#pragma pack(1)\nb\n");
    OK("#define X 1\n#pragma   omp X  \"q\"\n#pragma\n#pragma STDC FP_CONTRACT ON\n", "#pragma omp X \"q\"\n#pragma\n#pragma STDC FP_CONTRACT ON\n");
    OK("_Pragma(\"pack(1)\") x\n", "#pragma pack(1)\nx\n");
    OK("a _Pragma ( L\"say \\\"hi\\\\\\\"\" ) b\n", "a\n#pragma say \"hi\\\"\nb\n");
    OK("#define P(x) _Pragma(#x)\n#define LIT(x) P(lit x)\nLIT(1) int y;\n", "#pragma lit 1\nint y;\n");
    OK("#if 0\n#pragma no\n#endif\n", "");
    /* a _Pragma without its ("...") is said, and what stood after it is still the program's */
    SAYS("_Pragma x\n", "x\n", 1, "t.c:1: error: _Pragma takes a string literal in parentheses\n");
    SAYS("_Pragma(1) y\n", "(1) y\n", 1, "_Pragma takes a string literal in parentheses");
    SAYS("_Pragma int x;\n_Pragma(\"a\" \"b\") int y;\n_Pragma\n", "int x;\n(\"a\" \"b\") int y;\n", 1,
         "t.c:1: error: _Pragma takes a string literal in parentheses\nt.c:2: error: _Pragma takes a string literal in parentheses\n"
         "t.c:3: error: _Pragma takes a string literal in parentheses\n");
    SAYS("#define N 2\n_Pragma _Pragma(\"x\") N _Pragma (N) z\n", "#pragma x\n2 (2) z\n", 1, "_Pragma takes a string literal in parentheses");

    /* what is not a directive */
    SAYS("#bogus x\n#include_next <a.h>\n#ident \"x\"\n#assert a(b)\n# \"s\"\n#!\ny\n", "y\n", 1,
         "t.c:1: error: unknown directive #bogus\nt.c:2: error: unknown directive #include_next\n"
         "t.c:3: error: unknown directive #ident\nt.c:4: error: unknown directive #assert\n"
         "t.c:5: error: unknown directive #\"s\"\nt.c:6: error: unknown directive #!\n");

    /* #define's mistakes */
    SAYS("#define\n#define 1\n#define \"x\" 1\n#define defined 1\n#define __VA_ARGS__ 1\n#undef defined\n#undef\n#undef 2\n", "", 1,
         "t.c:1: error: #define needs a name after it\n"
         "t.c:2: error: a macro's name must be an identifier, not \"1\"\n"
         "t.c:3: error: a macro's name must be an identifier, not \"\"x\"\"\n"
         "t.c:4: error: \"defined\" cannot be a macro's name\n"
         "t.c:5: error: \"__VA_ARGS__\" cannot be a macro's name\n"
         "t.c:6: error: \"defined\" cannot be a macro's name\n"
         "t.c:7: error: #undef needs a name after it\n"
         "t.c:8: error: a macro's name must be an identifier, not \"2\"\n");
    SAYS("#define F(\n#define F(a\n#define F(a,\n#define F(a b) x\n#define F(a,a) x\n#define F(1) x\n#define F(...,a) x\n"
         "#define F(__VA_ARGS__) x\n#define F(a...) x\nF(1)\n", "F(1)\n", 1,
         "t.c:1: error: a macro's parameters need a ) after them\n"
         "t.c:2: error: a macro's parameters need a , between them and a ) after them\n"
         "t.c:3: error: a macro's parameters need a ) after them\n"
         "t.c:4: error: a macro's parameters need a , between them and a ) after them\n"
         "t.c:5: error: a macro's parameter \"a\" twice\n"
         "t.c:6: error: \"1\" cannot be a macro's parameter\n"
         "t.c:7: error: \"...\" must be the last parameter of a macro\n"
         "t.c:8: error: \"__VA_ARGS__\" cannot be a macro's parameter\n"
         "t.c:9: error: a macro's parameters need a , between them and a ) after them\n");
    SAYS("#define F(a) #b\n#define G(a) a #\n#define H(a) ## a\n#define I a ##\n#define J ##\n#define K __VA_ARGS__\n#define L(a) __VA_ARGS__\n", "", 1,
         "t.c:1: error: # is not followed by a parameter of the macro\n"
         "t.c:2: error: # is not followed by a parameter of the macro\n"
         "t.c:3: error: ## cannot be at either end of a macro's replacement\n"
         "t.c:4: error: ## cannot be at either end of a macro's replacement\n"
         "t.c:5: error: ## cannot be at either end of a macro's replacement\n"
         "t.c:6: error: __VA_ARGS__ is only for a macro whose parameters end in \"...\"\n"
         "t.c:7: error: __VA_ARGS__ is only for a macro whose parameters end in \"...\"\n");
    SAYS("#define A+1\nA\n", "+1\n", 0, "t.c:1: warning: white space is missing after the macro's name\n");
    OK("#define A(x)+x\n#define B (x)\nA(1) B\n", "+1 (x)\n");
    SAYS("#define __FILE__ \"f\"\n#undef __LINE__\n__FILE__ __LINE__\n#define __DATE__ 1\n__DATE__ __TIME__\n", "\"f\" __LINE__\n1 \"??:??:??\"\n", 0,
         "t.c:1: warning: redefining \"__FILE__\"\nt.c:2: warning: undefining \"__LINE__\"\nt.c:4: warning: redefining \"__DATE__\"\n");

    /* a call's mistakes */
    SAYS("#define F(a,b) a b\nF(1) F(1,2,3) F() x\n", "x\n", 1,
         "t.c:2: error: macro \"F\" takes 2 arguments, not 1\nt.c:2: error: macro \"F\" takes 2 arguments, not 3\n"
         "t.c:2: error: macro \"F\" takes 2 arguments, not 1\n");
    SAYS("#define F() f\n#define G(a) a\n#define V(a,b,...) a\nF(1) F(,) G(1,2) V(1) x\n", "x\n", 1,
         "t.c:4: error: macro \"F\" takes 0 arguments, not 1\nt.c:4: error: macro \"F\" takes 0 arguments, not 2\n"
         "t.c:4: error: macro \"G\" takes 1 argument, not 2\nt.c:4: error: macro \"V\" takes at least 2 arguments, not 1\n");
    SAYS("#define F(a) a\nx F(1, (2\ny\n", "x\n", 1, "t.c:2: error: the arguments of macro \"F\" have no closing )\n");
    SAYS("#define C(a,b) a##b\nC(+,-) C(\"a\",\"b\") C(1,+) C(/,/) C(x,-)|\n", "+- \"a\"\"b\" 1+ / / x-|\n", 1,
         "t.c:2: error: ## of \"+\" and \"-\" does not make one token\n"
         "t.c:2: error: ## of \"\"a\"\" and \"\"b\"\" does not make one token\n"
         "t.c:2: error: ## of \"1\" and \"+\" does not make one token\n"
         "t.c:2: error: ## of \"/\" and \"/\" does not make one token\n"
         "t.c:2: error: ## of \"x\" and \"-\" does not make one token\n");

    /* text that does not end */
    SAYS("a /* never\nb\n", "a\n", 1, "t.c:1: error: unterminated comment\n");
    SAYS("x \"abc\ny 'd\nz\n", "x \"abc\ny 'd\nz\n", 1,
         "t.c:1: error: missing terminating \" character\nt.c:2: error: missing terminating ' character\n");
    SAYS("L\"abc\nL'\n", "L\"abc\nL'\n", 1, "t.c:1: error: missing terminating \" character\nt.c:2: error: missing terminating ' character\n");
    SAYS("#if 1\n/* open\n#endif\n", "", 1, "t.c:2: error: unterminated comment\nt.c:1: error: this #if has no #endif\n");

    /* a \ with blanks before its newline joins the lines as every compiler has it, and is said: but in a comment */
#define BLANKS "white space between a \\ and the end of its line: the lines are joined all the same\n"
    SAYS("#define ADD(a,b) a \\  \n  + b\nint x = ADD(1,2);\n// comment \\ \nint y;\nint z;\n", "int x = 1 + 2;\nint z;\n", 0,
         "t.c:1: warning: " BLANKS "t.c:4: warning: " BLANKS);
    SAYS("a \\\t\nb \\ \t \f\v\r\nc\n__LINE__\n", "a\nb\nc\n4\n", 0, "t.c:1: warning: " BLANKS "t.c:2: warning: " BLANKS);
    OK("/* a \\  \n b \\\t\n */ x /* \\ \n */\n__LINE__\n", "  x\n5\n");
    SAYS("#if 0\nx \\ \n#endif\ny\n#endif\nz\n", "z\n", 0, "t.c:2: warning: " BLANKS);
    SAYS("#define F(x) [x]\nF \\ \n;\nF \\ \n(1)\nF\n \\ \n\n(2)\n", "F\n;\n[1]\n[2]\n", 0,
         "t.c:2: warning: " BLANKS "t.c:4: warning: " BLANKS "t.c:7: warning: " BLANKS);    /* each once, though the ( is looked for first */
    SAYS("a \\ b \\\\ \nc\n", "a \\ b \\\nc\n", 0, "t.c:1: warning: " BLANKS);                 /* only the last \ of a line */
    /* and a \ that ends the file has no line to join: it goes, and that is said */
#define ENDS "the file ends in a \\ with no line after it to join: the \\ is dropped\n"
    ONLY("x\\", "x\n", 0, "t.c:1: warning: " ENDS);
    ONLY("x\\\n", "x\n", 0, "t.c:1: warning: " ENDS);
    ONLY("a\nint x; \\ \t", "a\nint x;\n", 0, "t.c:2: warning: " ENDS);
    ONLY("a\\\nb\\\n\\\n", "ab\n", 0, "t.c:3: warning: " ENDS);
    ONLY("a\nb \\ \n", "a\nb\n", 0, "t.c:2: warning: " ENDS);                              /* one thing to say of it, not two */
    ONLY("a /* open \\", "a\n", 1, "t.c:1: error: unterminated comment\n");                 /* and nothing in a comment */
    ONLY("a /* open \\ \n", "a\n", 1, "t.c:1: error: unterminated comment\n");
    ONLY("a /* closed \\\n*/ b // c \\", "a\nb\n", 0, "t.c:2: warning: " ENDS);

    /* a quote that is never closed takes the rest of its line with it: no comment opens there */
    OK("#if 0\ndon't use this /* old way\n#else\nint new_code; /* new */\n#endif\nint after;\n", "int new_code;\nint after;\n");
    OK("#if 0\ndon't do this /* really\n#endif\nint x;   /* comment */\nint y;\n", "int x;\nint y;\n");
    OK("#if 0\nsay \"so /* far\n#elif 1\nb /* c */\n#endif\n", "b\n");
    SAYS("int live1;\n#error can't happen /* note\nint lost; /* end */\nint live2;\n", "int live1;\nint lost;\nint live2;\n", 1,
         "t.c:2: error: #error can't happen /* note\n");
    OK("#pragma weak isn't /* x\nint lost; /* end */\nint live2;\n", "#pragma weak isn't /* x\nint lost;\nint live2;\n");
    SAYS("x = 'a /* b */ // c\ny /* d */ z\n", "x = 'a /* b */ // c\ny z\n", 1, "t.c:1: error: missing terminating ' character\n");
    SAYS("#define C(a,b) a##b\n#define X(a,b) C(a,b)\n#define Q '\nX(Q,x)|\n", "'x|\n", 1,
         "t.c:3: error: missing terminating ' character\nt.c:4: error: ## of \"'\" and \"x\" does not make one token\n");
}

/* --- assembly ------------------------------------------------------------------------------- */

/* cpp_opts' assembler: a line that begins with # and is no directive is the assembler's comment and goes
   through whole; a quote need not close; __ASSEMBLER__ is 1. Everything else as for C. */
static void test_assembly(void) {
    /* as C, the two lines the driver's first .S file met are mistakes */
    SAYS("# a comment\n# don't\nx\n", "x\n", 1, "t.c:1: error: unknown directive #a\nt.c:2: error: unknown directive #don\n");
    OK("__ASSEMBLER__\n", "__ASSEMBLER__\n");
    opt_asm = 1;
    ONLY("# a comment\n# don't\nx\n", "# a comment\n# don't\nx\n", 0, "");
    ONLY("__ASSEMBLER__\n#ifdef __ASSEMBLER__\nyes\n#endif\n", "1\nyes\n", 0, "");
    /* directives, macros and conditionals among the comments; a comment is not looked into: no macro in it is
       replaced, no quote of it is asked for, nothing in it opens a comment */
    ONLY("# the frame: it's REG's\n#define REG %eax\n#define PUSH(r) pushl r\n  #  REG is \"saved\n#ifdef REG\n"
         "    PUSH(REG)   # it's REG\n# see /* here\n    popl REG\n#else\n# not /* this\nnor this\n#endif\n#\n    ret // done\n",
         "# the frame: it's REG's\n#  REG is \"saved\n    pushl %eax # it's REG\n# see /* here\n    popl %eax\n#\n    ret\n", 0, "");
    /* a comment whose first word is a number would read as a line marker to whoever takes the text: one # more */
    ONLY("# 5 \"x\"\n#12\n   #\t7 apples\n# x 5\n#!\n", "## 5 \"x\"\n##12\n##\t7 apples\n# x 5\n#!\n", 0, "");
    /* a comment in a group that is left out is left out, and opens nothing either */
    ONLY("#if 0\n# see /* here\n# don't\nit's \"x\n#else\nkept /* c */\n#endif\n", "kept\n", 0, "");
    /* a quote need not close anywhere on a line, and takes the rest of the line as it is */
    ONLY("    movl $1, %eax # it's /* fine */ here\n    .ascii \"a#b\" /* c */ // d\nnext 'x' \"y\n",
         "    movl $1, %eax # it's /* fine */ here\n    .ascii \"a#b\"\nnext 'x' \"y\n", 0, "");
    /* a comment that begins with a directive's name is the directive, as in GCC's mode */
    ONLY("# define X 1\nX\n# if 0\nno\n# endif\n# error handling comes next\n", "1\n", 1, "t.c:6: error: #error handling comes next\n");
    /* its line is a line of the text: the lines after it keep their numbers, and it is joined by \ as any line */
    opt_markers = 1;
    ONLY("a\n# c1\n\n\n# c2 \\\nmore\n__LINE__\n#define F(x) [x]\nF\n# c3\n(1)\n",
         "# 1 \"t.c\"\na\n# c1\n\n\n# c2 more\n\n7\n\nF\n# c3\n(1)\n", 0, "");
    reset_opts();
    OK("# define X # x\nX\n", " # x\n");                                        /* and C is as it was */

    /* A line of assembly is a statement, and the assembler ends it at the newline: what the preprocessor reads
       as one line is written as one, the next lines' numbers put right after it. (The third review: each of
       these was written on the lines it stood on, as C is, and the assembler read "1 +" and "2".) */
    {
        static const char src[] =
            "#define F(a,b) a+b\n\t.long 1 + \\\n\t2\n\tnop\n\tmovl $F(1,\n\t2), %eax\n\tnop\n"
            "\tmovl $1, /* a comment\n\tover two lines */ %eax\n\tnop\n"
            "\t.byte 1, 2, \\\n\t      3, 4\n\t.ascii \"ab\" \\\n\t       \"cd\"\nF\n(3,4) x\n";

        opt_asm = 1;
        ONLY(src, "        .long 1 + 2\n        nop\n        movl $1+2, %eax\n        nop\n        movl $1, %eax\n        nop\n"
                  "        .byte 1, 2, 3, 4\n        .ascii \"ab\" \"cd\"\n3+4 x\n", 0, "");
        opt_markers = 1;
        ONLY(src, "# 1 \"t.c\"\n\n        .long 1 + 2\n\n        nop\n        movl $1+2, %eax\n\n        nop\n        movl $1, %eax\n\n"
                  "        nop\n        .byte 1, 2, 3, 4\n\n        .ascii \"ab\" \"cd\"\n\n3+4 x\n", 0, "");
        /* a statement written on many lines: a marker puts the count right */
        ONLY("#define G(a) a\n\tG(\n\n\n\n\n\n\n\n\n\n1) z\n\tnop\n", "# 1 \"t.c\"\n\n        1 z\n# 13 \"t.c\"\n        nop\n", 0, "");
        reset_opts();
        OK(src, "        .long 1 +\n2\n        nop\n        movl $1+2\n, %eax\n        nop\n        movl $1,\n%eax\n        nop\n"
                "        .byte 1, 2,\n3, 4\n        .ascii \"ab\"\n\"cd\"\n3+4\nx\n");      /* C: on the lines it was written on */
        opt_asm = 1;
    }
    /* a line ends where a name that takes arguments has none: the lines after it are looked at and put back */
    ONLY("#define F(x) x\n#define E\n\tcall F\n\tnop\n\tcall F\n# c\n\tnop\n\tcall F\nE\tret\nE E\n\thlt F\n",
         "        call F\n        nop\n        call F\n# c\n        nop\n        call F\nret\n        hlt F\n", 0, "");
    /* lines past the last number there is are still lines */
    ONLY("#line 2147483647\na\nb\nc d\n", "a\nb\nc d\n", 0, "");
    /* a comment's line between the arguments of a call can go nowhere: it is said and left out (GCC takes its
       words for arguments, clang says the call has no end) */
    ONLY("#define F(a,b) a+b\n\tmovl F($1\n# note\n,$2), %eax\n\tnop\n", "        movl $1+$2, %eax\n        nop\n", 1,
         "t.c:3: error: a line that begins with # stands between the arguments of a macro: it is left out\n");
    ONLY("#define F(a,b) a+b\n#if 0\nF(1\n# note\n,2)\n#endif\nF(1\n# define X 3\n,X)\n", "1+3\n", 0, "");

    /* in a macro with parameters, a # that no parameter follows is the assembler's: a comment to the line's end,
       or the sign of a number; before a parameter it makes a string, as in C (GCC and clang do both) */
    ONLY("#define STR(x) .ascii #x\n#define LOAD(x) movl x, %eax # load it\n#define SAY(x) x  # don't\n#define N(x) # x\n"
         "#define IMM(x) movl #x, #1\n\tSTR(hello)\n\tLOAD($1)\n\tSAY(nop)\n\tN(7)\n\tIMM(2)\n",
         "        .ascii \"hello\"\n        movl $1, %eax # load it\n        nop # don't\n        \"7\"\n        movl \"2\", #1\n", 0, "");
    /* a ## that makes no token of C's makes what the assembler reads: the two side by side, and nothing said */
    ONLY("#define P(a,b) a ## b\n#define R eax\n#define S(x) #x\n#define XS(x) S(x)\n"
         "P(%,eax) P($,1) P(.,L1) P(-,1) P(foo,:) P(%, R) P( - , - ) XS(P(%,eax)) P(+,-)1\n",
         "%eax $1 .L1 -1 foo: %eax -- \"%eax\" +-1\n", 0, "");
    /* side by side where ## stood, and nowhere else: as a macro's argument the right side goes by the list's spaces */
    ONLY("#define W(x) a x,x\n#define K W( ## eax\nK )\n", "a eax,eax\n", 0, "");
    /* \r, \f and \v are blanks after the # as space and tab are */
    ONLY("#\r5 \"zz.s\"\n#\f7\n#\v9\n#\r \f\vdefine X 1\nX\n#\fnote\n", "##\r5 \"zz.s\"\n##\f7\n##\v9\n1\n#\fnote\n", 0, "");

    /* The fourth round. A #pragma is nothing to the assembler, and one between the arguments of a call was
       written there and then, in the middle of the statement: in assembly every #pragma and _Pragma is
       dropped, as GCC's mode drops them (GCC cuts the line at a _Pragma all the same; cpp keeps it whole).
       #pragma once is still obeyed. */
    ONLY("#define F(a,b) a+b\n\tmovl $F(1,\n#pragma weak foo\n2), %eax\n\tnop\n", "        movl $1+2, %eax\n        nop\n", 0, "");
    ONLY("\tmovl $1, _Pragma(\"x\") %eax\n#pragma weak bar\n\tnop\n#pragma\n", "        movl $1, %eax\n        nop\n", 0, "");
    opt_markers = 1;
    ONLY("a\n#pragma p\nb _Pragma(\"q\") c\nd\n", "# 1 \"t.c\"\na\n\nb c\nd\n", 0, "");
    opt_markers = 0;
    {
        static const struct mfile tree[] = {
            { "po.S", "#include \"po.h\"\n#include \"po.h\"\n\tret\n", 0, 0 },
            { "po.h", "#pragma once\n\tnop\n", 0, 0 }
        };

        files = tree;
        nfiles = 2;
        go("po.S");
        RAN(0, "        nop\n        ret\n", "po.S po.h ", "");
    }
    /* the right side of a ## that made no token stands beside its left side, and beside nothing else: when the
       left side comes to nothing later (a macro that is empty), it is a token like any other, with the white
       space that was there (GCC and clang: movl %eax, $1; cpp wrote movl%eax,$1) */
    ONLY("#define P(a,b) a ## b\n#define E\n#define F(x)\n\tmovl P(E,%)eax, P(E,$)1\n\tmovl P(F,%)(2)eax, P(E, %)ebx\n",
         "        movl %eax, $1\n        movl F%(2)eax, %ebx\n", 0, "");
    /* and the two never make a comment's opener between them (GCC and clang write / * and / / too) */
    ONLY("#define P(a,b) a ## b\n\tpushl P(/,*) 1 */ %ebx ; nop\n\tP(/,/) x ; P(*,/) ; P(/,=)\n",
         "        pushl / * 1 */ %ebx ; nop\n        / / x ; */ ; /=\n", 0, "");
    /* a statement stands at the line it began on, also when what began it came to nothing there and its first
       token written is lines below (GCC's line; clang writes it at the token's own) */
    opt_markers = 1;
    ONLY("#define E(a,b)\n\tE(1,\n2) movl $1, %eax\n\tnop\n#define N\nN\nN\n\thlt\n", "# 1 \"t.c\"\n\nmovl $1, %eax\n\n        nop\n\n\n\n        hlt\n", 0, "");
    reset_opts();
    SAYS("#define P(a,b) a ## b\nP(%,eax)\n", "% eax\n", 1, "t.c:2: error: ## of \"%\" and \"eax\" does not make one token\n");
    SAYS("#define LOAD(x) movl x # load\n", "", 1, "t.c:1: error: # is not followed by a parameter of the macro\n");
}

/* --- options -------------------------------------------------------------------------------- */

static void test_options(void) {
    opt_def[0] = "A";
    opt_def[1] = "B=2";
    opt_def[2] = "F(x)=<x>";
    opt_def[3] = "E=";
    opt_def[4] = "S=a b  c";
    opt_def[5] = "__SURFCC__=7";
    n_def = 6;
    SAYS("A B F(1) [E] S __SURFCC__ __STDC__\n", "1 2 <1> [] a b c 7 1\n", 0, "<command-line>:6: warning: \"__SURFCC__\" redefined\n");
    opt_undef[0] = "B";
    opt_undef[1] = "__STDC__";
    opt_undef[2] = "NEVER";
    n_undef = 3;
    SAYS("A B __STDC__\n", "1 B __STDC__\n", 0, "redefined");
    reset_opts();
    /* what is defined must be a name: nothing else reaches the lines the options are read as */
    opt_def[0] = "1BAD";
    opt_def[1] = "X=1\n#define Y 2";
    opt_def[2] = "";
    opt_def[3] = "=3";
    opt_def[4] = "N\n#define INJECTED 1\n";
    opt_def[5] = "G(a\n#define INJECTED 2\n)=a";
    opt_def[6] = "A B=1";
    opt_def[7] = "F(a, b)=a+b";
    n_def = 8;
    opt_undef[0] = "2";
    opt_undef[1] = "X\n#define INJECTED 3";
    opt_undef[2] = "F(a)";
    n_undef = 3;
    SAYS("X Y N INJECTED G(1) A B F(1, 2)\n", "1 #define Y 2 Y N INJECTED G(1) A B 1+2\n", 1,
         "<command-line>:1: error: -D 1BAD: what is defined must be a name\n"
         "<command-line>:3: error: -D : what is defined must be a name\n"
         "<command-line>:4: error: -D =3: what is defined must be a name\n"
         "<command-line>:5: error: -D N\n#define INJECTED 1\n: what is defined must be a name\n"
         "<command-line>:6: error: -D G(a\n#define INJECTED 2\n)=a: what is defined must be a name\n"
         "<command-line>:7: error: -D A B=1: what is defined must be a name\n"
         "<command-line>:9: error: -U 2: what is undefined must be a name\n"
         "<command-line>:10: error: -U X\n#define INJECTED 3: what is undefined must be a name\n"
         "<command-line>:11: error: -U F(a): what is undefined must be a name\n");
    reset_opts();
    /* a value is the value, whatever it ends in: nothing is put after it that could join its last character,
       and nothing of it reaches the next option (each is read as a text of its own) */
    opt_def[0] = "D=/";
    opt_def[1] = "P=/usr/lib/";
    opt_def[2] = "ST=3*";
    opt_def[3] = "Q=1?";
    opt_def[4] = "E=a\\";
    opt_def[5] = "I=4 \\  ";
    opt_def[6] = "J=5 // k";
    opt_def[7] = "K=6";
    n_def = 8;
    ONLY("#define S(x) #x\n#define T(x) S(x)\nT(P)|8 D 2|ST|Q|E|I|J|K|T(E)\n", "\"/usr/lib/\"|8 / 2|3*|1?|a\\|4 \\|5|6|\"a\"\n", 0,
         "t.c:3: warning: # makes a string that ends in \\: the \\ is dropped\n");
    reset_opts();
    opt_def[0] = "X=\"abc";              /* and what is wrong with a value is said of the value as it was given */
    opt_def[1] = "H=3 /* open";
    opt_def[2] = "C='";
    opt_def[3] = "K=6";
    n_def = 4;
    ONLY("X|H|C|K\n", "\"abc|3|'|6\n", 1,
         "<command-line>:1: error: missing terminating \" character\n<command-line>:2: error: unterminated comment\n"
         "<command-line>:3: error: missing terminating ' character\n");
    reset_opts();
}

/* --- files ---------------------------------------------------------------------------------- */

static void test_files(void) {
    static const struct mfile tree[] = {
        { "src/main.c", "#include \"a.h\"\n#include <a.h>\n#include \"sub/b.h\"\n#include <only_sys.h>\n#include \"only_inc.h\"\nmain\n", 0, 0 },
        { "src/a.h", "src_a\n", 0, 0 },
        { "inc/a.h", "inc_a\n", 0, 0 },
        { "sys/a.h", "sys_a\n", 0, 0 },
        { "src/sub/b.h", "#include \"c.h\"\n#include \"a.h\"\n", 0, 0 },
        { "src/sub/c.h", "sub_c\n", 0, 0 },
        { "inc/c.h", "inc_c\n", 0, 0 },
        { "sys/only_sys.h", "only_sys\n", 0, 0 },
        { "inc/only_inc.h", "only_inc\n", 0, 0 },
        { "inc2/a.h", "inc2_a\n", 0, 0 },
        { "/abs/x.h", "abs_x\n", 0, 0 },
        { "abs.c", "#include \"/abs/x.h\"\n#include </abs/x.h>\n", 0, 0 },
        { "top.c", "#include \"a.h\"\n", 0, 0 },
        { "span.c", "#include \"span.h\"\n(3) after\n#include \"open.h\"\nrest )\nT(4)\n", 0, 0 },
        { "span.h", "#define T(x) <x>\nT", 0, 0 },
        { "open.h", "T(1, (2\n", 0, 0 },
        { "missing.c", "#include \"nope.h\"\n#include <nope.h>\nafter\n#include \"broken.h\"\n#include \"\"\n#include <>\n", 0, 0 },
        { "broken.h", "", 0, EIO },
        { "forms.c", "#define H \"a.h\"\n#define A <a.h>\n#define NAME a\n#include H\n#include A\n#include <NAME.h>\n"
                     "#define LT <\n#define DIR d\n#include LT DIR/a.h>\n#include \"a.h\" // comment\n", 0, 0 },
        { "a.h", "top_a\n", 0, 0 },
        { "inc/NAME.h", "name_h\n", 0, 0 },
        { "inc/d/a.h", "inc_d_a\n", 0, 0 },
        { "bad.c", "#include\n#include a.h\n#include <a.h\n#include \"a.h\n#include \"a.h\" junk\n#include <a.h> junk\n#include 12\nend\n", 0, 0 },
        { "has.c", "#ifdef __has_include\n#if __has_include(\"a.h\") && __has_include(<only_sys.h>) && !__has_include(<nope.h>) && "
                   "!__has_include(\"only_sys.h2\")\nyes\n#endif\n#endif\n#if defined(__has_include) && __has_include ( < sub/b.h > )\nno\n#endif\n", 0, 0 },
        { "hasbad.c", "#if __has_include\n#endif\n#if __has_include(a.h)\n#endif\n#if __has_include(\"a.h\"\n#endif\n#define __has_include 1\n", 0, 0 }
    };

    files = tree;
    nfiles = (int)(sizeof(tree) / sizeof(tree[0]));
    opt_inc[0] = "inc";
    n_inc = 1;
    opt_sys[0] = "sys";
    n_sys = 1;

    go("src/main.c");                   /* "x" beside the file first; <x> never there; then -I, then the system's */
    RAN(0, "src_a\ninc_a\nsub_c\ninc_a\nonly_sys\nonly_inc\nmain\n",      /* b.h's "a.h" is not beside b.h */
        "src/main.c src/a.h inc/a.h src/sub/b.h src/sub/c.h inc/a.h sys/only_sys.h inc/only_inc.h ", "");

    opt_inc[0] = "inc2/";               /* a folder may end in its slash; the folders in their order */
    opt_inc[1] = "inc";
    n_inc = 2;
    go("top.c");
    RAN(0, "top_a\n", "top.c a.h ", "");
    go("src/main.c");
    RAN(0, "src_a\ninc2_a\nsub_c\ninc2_a\nonly_sys\nonly_inc\nmain\n",
        "src/main.c src/a.h inc2/a.h src/sub/b.h src/sub/c.h inc2/a.h sys/only_sys.h inc/only_inc.h ", "");
    opt_inc[0] = "inc";
    n_inc = 1;

    go("span.c");                       /* a call lies in one file: its ( and its ) are not looked for in the next */
    RAN(1, "T\n(3) after\nrest )\n<4>\n", "span.c span.h open.h ", "open.h:1: error: the arguments of macro \"T\" have no closing )\n");

    go("abs.c");
    RAN(0, "abs_x\nabs_x\n", "abs.c /abs/x.h /abs/x.h ", "");

    go("missing.c");                    /* a file that is not there is said, and the rest is still read */
    RAN(1, "after\n", "missing.c ", NULL);
    CHECK(strstr(said, "missing.c:1: error: nope.h: no such file\nmissing.c:2: error: nope.h: no such file\n"
                       "missing.c:4: error: cannot read broken.h: ") == said);
    CHECK(strstr(said, "\nmissing.c:5: error: empty or bad file name in #include\nmissing.c:6: error: empty or bad file name in #include\n"));

    go("forms.c");                      /* a macro may give either form; what is in < > is read as it is */
    RAN(0, "top_a\ninc_a\nname_h\ninc_d_a\ntop_a\n", "forms.c a.h inc/a.h inc/NAME.h inc/d/a.h a.h ", "");

    go("bad.c");
    RAN(1, "top_a\ninc_a\nend\n", NULL,
        "bad.c:1: error: #include expects \"file\" or <file>\nbad.c:2: error: #include expects \"file\" or <file>\n"
        "bad.c:3: error: #include expects \"file\" or <file>\n"
        "bad.c:4: error: missing terminating \" character\nbad.c:4: error: #include expects \"file\" or <file>\n"
        "bad.c:5: warning: extra tokens at end of #include directive\n"
        "bad.c:6: warning: extra tokens at end of #include directive\n"
        "bad.c:7: error: #include expects \"file\" or <file>\n");

    go("has.c");                        /* looked at, never read in */
    RAN(0, "yes\n", "has.c a.h sys/only_sys.h ", "");
    go("hasbad.c");
    RAN(1, "", NULL,
        "hasbad.c:1: error: __has_include needs (\"file\") or (<file>) after it\n"
        "hasbad.c:3: error: __has_include needs (\"file\") or (<file>) after it\n"
        "hasbad.c:5: error: __has_include needs (\"file\") or (<file>) after it\n"
        "hasbad.c:7: error: \"__has_include\" cannot be a macro's name\n");
    go("nowhere.c");
    RAN(2, "", "", "-:0: fatal: cannot read nowhere.c: No such file or directory\n");   /* no source at all is trouble */
    CHECK(out.len == 0);
    reset_opts();
}

/* A guarded header and one that says #pragma once are read once; anything less is read each time. */
static void test_guards(void) {
    static const struct mfile tree[] = {
        { "g.c", "#include \"g.h\"\n#include \"g.h\"\n#include \"g.h\"\ng\n", 0, 0 },
        { "g.h", "/* a comment first */\n\n#ifndef G_H\n#define G_H\n#if 1\nint g;\n#else\n#endif\n#endif /* G_H */\n// and after\n", 0, 0 },
        { "undef.c", "#include \"g.h\"\n#undef G_H\n#include \"g.h\"\n", 0, 0 },
        { "once.c", "#include \"once.h\"\n#include \"once.h\"\n#include \"dir/../once.h\"\n", 0, 0 },
        { "once.h", "#pragma once\nint once;\n", 0, 0 },
        { "dir/../once.h", "#pragma once\nint twice;\n", 0, 0 },
        { "tail.c", "#include \"tail.h\"\n#include \"tail.h\"\n", 0, 0 },
        { "tail.h", "#ifndef T_H\n#define T_H\nint t;\n#endif\nint after;\n", 0, 0 },
        { "else.c", "#include \"else.h\"\n#include \"else.h\"\n", 0, 0 },
        { "else.h", "#ifndef E_H\n#define E_H\nint e;\n#else\nint again;\n#endif\n", 0, 0 },
        { "head.c", "#include \"head.h\"\n#include \"head.h\"\n", 0, 0 },
        { "head.h", "int before;\n#ifndef H_H\n#define H_H\nint h;\n#endif\n", 0, 0 },
        { "two.c", "#include \"two.h\"\n#include \"two.h\"\n", 0, 0 },
        { "two.h", "#ifndef A_H\n#define A_H\n#endif\n#ifndef B_H\n#define B_H\nint b;\n#endif\n", 0, 0 },
        { "nodef.c", "#include \"nodef.h\"\n#include \"nodef.h\"\n", 0, 0 },
        { "nodef.h", "#ifndef NEVER_DEFINED\nint n;\n#endif\n", 0, 0 },
        { "ifdef.c", "#include \"ifdef.h\"\n#define I_H\n#include \"ifdef.h\"\n", 0, 0 },
        { "ifdef.h", "#if !defined(I_H)\nint i;\n#endif\n", 0, 0 }
    };

    files = tree;
    nfiles = (int)(sizeof(tree) / sizeof(tree[0]));
    go("g.c");
    RAN(0, "int g;\ng\n", "g.c g.h ", "");
    go("undef.c");                      /* the guard is what counts, not having read it */
    RAN(0, "int g;\nint g;\n", "undef.c g.h g.h ", "");
    go("once.c");                       /* paths are compared as text: another spelling is another file */
    RAN(0, "int once;\nint twice;\n", "once.c once.h dir/../once.h ", "");
    go("tail.c");
    RAN(0, "int t;\nint after;\nint after;\n", "tail.c tail.h tail.h ", "");
    go("else.c");
    RAN(0, "int e;\nint again;\n", "else.c else.h else.h ", "");
    go("head.c");
    RAN(0, "int before;\nint h;\nint before;\n", "head.c head.h head.h ", "");
    go("two.c");
    RAN(0, "int b;\n", "two.c two.h two.h ", "");
    go("nodef.c");
    RAN(0, "int n;\nint n;\n", "nodef.c nodef.h nodef.h ", "");
    go("ifdef.c");
    RAN(0, "int i;\n", "ifdef.c ifdef.h ifdef.h ", "");
}

/* --- line markers --------------------------------------------------------------------------- */

static void test_markers(void) {
    static const struct mfile tree[] = {
        { "m.c", "int a;\n#include \"m.h\"\nint b;\n\n\n\nint c;\n\n\n\n\n\n\n\n\n\nint d;\n#line 100 \"z.c\"\nint e;\n", 0, 0 },
        { "m.h", "\n\nint h; /* a\ncomment */ int i;\n#include \"empty.h\"\n", 0, 0 },
        { "empty.h", "#define NOTHING\n", 0, 0 },
        { "q\"uo\\te.c", "x\n", 0, 0 },
        { "call.c", "#define F(a, b) a + b\nint x = F(1,\n  2);\nint y;\n#define G(a) a\nG(\n\n\n\n\n\n\n\n\n\n\n1) z\n", 0, 0 },
        { "pragma.c", "a\n#pragma one\n\n\n\n\n\n\n\n\n\n\n\n#pragma two\nb _Pragma(\"three\") c\nd\n", 0, 0 },
        { "nothing.c", "/* only a comment */\n#define X\n", 0, 0 }
    };

    files = tree;
    nfiles = (int)(sizeof(tree) / sizeof(tree[0]));
    opt_markers = 1;
    go("m.c");
    RAN(0, "# 1 \"m.c\"\nint a;\n"
           "# 3 \"m.h\"\nint h;\nint i;\n"
           "# 3 \"m.c\"\nint b;\n\n\n\nint c;\n"
           "# 17 \"m.c\"\nint d;\n"
           "# 100 \"z.c\"\nint e;\n", NULL, "");
    go("q\"uo\\te.c");
    RAN(0, "# 1 \"q\\\"uo\\\\te.c\"\nx\n", NULL, "");
    go("call.c");                       /* a call's replacement stands on the line of its name */
    RAN(0, "# 1 \"call.c\"\n\nint x = 1 + 2\n;\nint y;\n\n1\n# 17 \"call.c\"\nz\n", NULL, "");
    go("pragma.c");
    /* a _Pragma in the middle of a line cuts the line in two, and each half is said to be that line (the third
       review: the #pragma's line was counted as the next one) */
    RAN(0, "# 1 \"pragma.c\"\na\n#pragma one\n# 14 \"pragma.c\"\n#pragma two\nb\n# 15 \"pragma.c\"\n#pragma three\n"
           "# 15 \"pragma.c\"\nc\nd\n", NULL, "");
    go("nothing.c");
    RAN(0, "# 1 \"nothing.c\"\n", NULL, "");
    opt_markers = 0;
    go("nothing.c");
    CHECK(out.len == 0);
    reset_opts();

    opt_markers = 1;                    /* as GCC writes these lines, but for a space before T2 */
    ONLY("T0\nT1 _Pragma(\"Q\") T2\nT3\n#line 3\nT4\n#pragma R\nT5\n",
         "# 1 \"t.c\"\nT0\nT1\n# 2 \"t.c\"\n#pragma Q\n# 2 \"t.c\"\nT2\nT3\n# 3 \"t.c\"\nT4\n#pragma R\nT5\n", 0, "");
    ONLY("a _Pragma(\"Q\")\nb\n", "# 1 \"t.c\"\na\n# 1 \"t.c\"\n#pragma Q\n# 2 \"t.c\"\nb\n", 0, "");
    /* a #line always shows in the text, also when it names the line the text stands at */
    ONLY("a\n#line 1\nb\n#line 2\nc\n", "# 1 \"t.c\"\na\n# 1 \"t.c\"\nb\n# 2 \"t.c\"\nc\n", 0, "");
    opt_markers = 0;
    ONLY("a\n#line 1\nb\nT1 _Pragma(\"Q\") T2\n", "a\nb\nT1\n#pragma Q\nT2\n", 0, "");
    reset_opts();
}

/* --- limits --------------------------------------------------------------------------------- */

static char *big;                       /* a source made here */

static void big_reset(void) {
    big[0] = 0;
}

static void big_add(const char *s, int times) {
    size_t n = strlen(big), k = strlen(s);

    while(times-- > 0) {
        memcpy(big + n, s, k);
        n += k;
    }
    big[n] = 0;
}

static void test_limits(void) {
    static struct mfile tree[4];
    int i;

    big = malloc(TC_FILE_MAX + 4096);
    CHECK(big != NULL);
    if(!big) return;

    /* #include inside #include: 64 deep is fine, a file that includes itself ends with one message */
    tree[0].path = "self.c";
    tree[0].text = "x\n#include \"self.c\"\n#include \"self.c\"\n";
    tree[1].path = "deep.c";
    tree[1].text = "#ifndef N1\n#define N1\n#elif !defined N2\n#define N2\n#elif !defined N4\n#define N4\n#else\n#define STOP\n#endif\n"
                   "#ifndef STOP\n#include \"deep.c\"\n#endif\nd\n";
    files = tree;
    nfiles = 2;
    go("self.c");
    CHECK(status == 1 && !strcmp(said, "self.c:2: error: #include nested too deeply (64 at most)\n") && loads == 65);
    go("deep.c");
    RAN(0, "d\nd\nd\nd\n", NULL, "");

    /* #if inside #if */
    big_reset();
    big_add("#if 1\n", CPP_COND_MAX);
    big_add("x\n", 1);
    big_add("#endif\n", CPP_COND_MAX);
    OK(big, "x\n");
    big_reset();
    big_add("#if 1\n", CPP_COND_MAX + 1);
    SAYS(big, "", 1, "t.c:257: error: #if nested too deeply (256 at most)\n");
    big_reset();
    big_add("#if 0\n", CPP_COND_MAX + 1);
    SAYS(big, "", 1, "#if nested too deeply");

    /* macros that double one another */
    big_reset();
    big_add("#define A0 x x\n", 1);
    for(i = 1; i <= 40; i++) snprintf(big + strlen(big), 64, "#define A%d A%d A%d\n", i, i - 1, i - 1);
    big_add("A9\nA40\nafter\n", 1);
    pp(big);
    CHECK(status == 1 && strstr(said, "t.c:43: error: macro expansion too large (a line and its macros may make 1000000 tokens)"));
    CHECK(strlen(text_out()) > 1024 && !strstr(text_out(), "after"));
    big_reset();                        /* and by text alone: a string that doubles */
    big_add("#define S(x) #x\n#define X(x) S(x x)\n#define D(x) X(x)\n", 1);
    big_add("D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(D(a))))))))))))))))))))))))))))))\n", 1);
    pp(big);
    CHECK(status == 1 && strstr(said, "macro expansion too large"));

    /* The whole run has a budget too (the third review). Lines that each stay inside a line's: 18 macros that
       double one another and come to nothing make a line cost 850,000, and the 118th such line is one too many. */
    big_reset();
    big_add("#define A0\n", 1);
    for(i = 1; i <= 18; i++) snprintf(big + strlen(big), 64, "#define A%d A%d A%d\n", i, i - 1, i - 1);
    big_add("A18\n", 10);
    big_add("after\n", 1);
    pp(big);
    CHECK(status == 0 && said[0] == 0 && !strcmp(text_out(), "after\n") && cpp_total > 8000000ul && cpp_total < 9000000ul);
    big_reset();
    big_add("#define A0\n", 1);
    for(i = 1; i <= 18; i++) snprintf(big + strlen(big), 64, "#define A%d A%d A%d\n", i, i - 1, i - 1);
    big_add("A18\n", 300);
    big_add("after\n", 1);
    pp(big);
    CHECK(status == 1 && !strcmp(said, "t.c:137: error: this run is too large (all its lines together may cost what 100000000 tokens do)\n"));
    CHECK(out.len == 0 && cpp_total == CPP_RUN_BUDGET);

    /* files that each include the next thirty times: 30 to the 7th openings, and the run ends at its 100000th */
    {
        static struct mfile many[8];
        static char names[8][12], texts[8][30 * 24 + 1];
        int k;

        for(i = 0; i < 8; i++) {
            snprintf(names[i], sizeof(names[i]), "b13_%d.h", i);
            texts[i][0] = 0;
            for(k = 0; k < 30 && i < 7; k++) snprintf(texts[i] + strlen(texts[i]), 24, "#include \"b13_%d.h\"\n", i + 1);
            many[i].path = names[i];
            many[i].text = i < 7 ? texts[i] : "\n";
        }
        files = many;
        nfiles = 8;
        go("b13_0.h");
        CHECK(status == 1 && !strcmp(said, "b13_6.h:2: error: too many files (a run opens 100000 at most)\n") && loads == CPP_FILES_MAX);
    }

    /* Names chosen to fall on one chain of the table (FNV-1a's low 15 bits all zero): each is looked for among
       all those before it. A couple of thousand are a program still; 20000 are the run's budget, at the
       14111th, and never the 200 million steps they would take. */
    {
        char *names = malloc(20000 * 8 + 1), *p = names;
        unsigned long h, v, count;
        int made = 0, k;

        CHECK(names != NULL);
        for(count = 0; names && made < 20000 && count < 400000000ul; count++) {
            h = 2166136261ul;
            for(v = count, k = 0; k < 6; k++, v /= 26) {
                p[k] = (char)('a' + v % 26);
                h = ((h ^ (unsigned char)p[k]) * 16777619ul) & 0xfffffffful;
            }
            if((h & 0x7fff) < 'a' || (h & 0x7fff) > 'z') continue;        /* the seventh letter makes them 0 */
            p[6] = (char)(h & 0x7fff);
            p[7] = '\n';
            p += 8;
            made++;
        }
        CHECK(made == 20000);
        if(names && made == 20000) {
            *p = 0;
            names[2000 * 8] = 0;
            cpp_steps = 0;
            pp(names);
            CHECK(status == 0 && said[0] == 0 && out.len == 2000 * 8 && cpp_steps > 1900000ul && cpp_total > 1900000ul);
            names[2000 * 8] = 'a' + 2000 % 26;
            cpp_steps = 0;
            pp(names);
            CHECK(status == 1 && !strcmp(said, "t.c:14111: error: this run is too large (all its lines together may cost what 100000000 tokens do)\n"));
            CHECK(cpp_steps < CPP_RUN_BUDGET + 20000ul * CPP_CHAIN_FREE + 100000ul);
            printf("test_cpp: 20000 names on one chain stop at the run's budget after %lu steps\n", cpp_steps);
        }
        free(names);
    }

    /* The fourth round: what costs time or lasting memory costs the run's budget. Text that is only passed over
       is still read, token by token (16 MB of @ in a group that is left out, included 190 times, was a minute);
       so are empty lines, lines of # alone, and the places where a \\ joined two lines. */
    big_reset();
    big_add("#if 0\n", 1);
    for(i = 0; i < 100; i++) {
        big_add("@", 1022);
        big_add("\n", 1);
    }
    big_add("#endif\nx\n", 1);
    pp(big);
    CHECK(status == 0 && said[0] == 0 && !strcmp(text_out(), "x\n") && cpp_total > 100ul * 1022 && cpp_total < 120000ul);
    big_reset();
    big_add("\n", 20000);
    pp(big);
    CHECK(status == 0 && out.len == 0 && cpp_total > 20000ul && cpp_total < 23000ul);
    big_reset();
    big_add("#\n", 20000);
    pp(big);
    CHECK(status == 0 && out.len == 0 && cpp_total > 20000ul && cpp_total < 23000ul);
    big_reset();
    big_add("\\\n", 20000);
    big_add("x\n", 1);
    pp(big);
    CHECK(status == 0 && !strcmp(text_out(), "x\n") && cpp_total > 80000ul && cpp_total < 84000ul);

    /* a name is kept to the run's end, and ## makes them by the million from a few lines (8 to the 4th a line
       here; 815 MB before the run's budget said stop): a new name costs the run 32 and half its length */
    big_reset();
    big_add("#define C(a,b) a##b\n#define D0(p) C(p,0)C(p,1)C(p,2)C(p,3)C(p,4)C(p,5)C(p,6)C(p,7)\n", 1);
    for(i = 1; i <= 3; i++) {
        int j;

        snprintf(big + strlen(big), 32, "#define D%d(p) ", i);
        for(j = 0; j < 8; j++) snprintf(big + strlen(big), 32, "D%d(C(p,%d))", i - 1, j);
        big_add("\n", 1);
    }
    big_add("#define E_(...)\n#define E(x) E_(x)\n", 1);
    for(i = 0; i < 2000; i++) snprintf(big + strlen(big), 32, "E(D3(v%d))\n", i);
    big_add("after\n", 1);
    pp(big);
    CHECK(status == 1 && !strstr(text_out(), "after") &&         /* each line makes 4680 names; before, it ran to the end */
          !strcmp(said, "t.c:506: error: this run is too large (all its lines together may cost what 100000000 tokens do)\n"));
    /* so is the record of a file's name that #line asks for: two names in turn, 40000 times */
    big_reset();
    big_add("#line 1 \"a\"\n#line 1 \"b\"\n", 20000);
    pp(big);
    CHECK(status == 0 && said[0] == 0 && cpp_total > 40000ul * CPP_NAME_COST && cpp_total < 40000ul * (CPP_NAME_COST + 12));
    /* and what is written: a token costs 1 however long, so a string of 100000 bytes written ten times cost 10 */
    big_reset();
    big_add("#define S \"", 1);
    big_add("x", 100000);
    big_add("\"\n", 1);
    big_add("S\n", 10);
    pp(big);
    CHECK(status == 0 && out.len == 10 * 100003 && cpp_total > 10ul * 100003 / CPP_OUT_BYTES && cpp_total < 10ul * 100003 / CPP_OUT_BYTES + 60000ul);

    /* and the text of a file, held while it is open: its bytes count once for every file open above it, so that
       files of 16 MB inside one another end at the budget (a fifth of a GB) and not at 64 deep (1.1 GB) */
    {
        static struct mfile one[1];

        big_reset();
        big_add("/*", 1);
        big_add("x", 320000);
        big_add("*/\n#include \"in.c\"\n", 1);
        one[0].path = "in.c";
        one[0].text = big;
        files = one;
        nfiles = 1;
        go("in.c");
        CHECK(status == 1 && strstr(said, "#include nested too deeply (64 at most)") && loads == 65);
        CHECK(cpp_total > 10000ul * (64 * 65 / 2) && cpp_total < 10100ul * (64 * 65 / 2));     /* before: 10000 * 65 */
    }

    /* a call inside an argument inside an argument */
    big_reset();
    big_add("#define I(x) x\n", 1);
    big_add("I(", CPP_NEST_MAX - 1);
    big_add("deep", 1);
    big_add(")", CPP_NEST_MAX - 1);
    big_add("\n", 1);
    OK(big, "deep\n");
    big_reset();
    big_add("#define I(x) x\n", 1);
    big_add("I(", CPP_NEST_MAX + 100);
    big_add("deep", 1);
    big_add(")", CPP_NEST_MAX + 100);
    big_add("\n", 1);
    SAYS(big, "", 1, "t.c:2: error: macro calls nested too deeply in arguments (200 at most)\n");

    /* parentheses and operators in an #if */
    big_reset();
    big_add("#if ", 1);
    big_add("(", CPP_NEST_MAX - 2);
    big_add("1", 1);
    big_add(")", CPP_NEST_MAX - 2);
    big_add("\nyes\n#endif\n", 1);
    OK(big, "yes\n");
    big_reset();
    big_add("#if ", 1);
    big_add("(", 5000);
    big_add("1", 1);
    big_add(")", 5000);
    big_add("\nyes\n#endif\n", 1);
    SAYS(big, "", 1, "t.c:1: error: #if: the expression is nested too deeply\n");
    big_reset();
    big_add("#if ", 1);
    big_add("!", 100000);
    big_add("1\nyes\n#endif\n", 1);
    SAYS(big, "", 1, "#if: the expression is nested too deeply");
    big_reset();
    big_add("#if 1", 1);
    big_add(" ? 1 : 1", 100000);
    big_add("\nyes\n#endif\n", 1);
    SAYS(big, "", 1, "#if: the expression is nested too deeply");
    big_reset();
    big_add("#if 1", 1);
    big_add(" + 1", 100000);            /* long, not deep */
    big_add("\nyes\n#endif\n", 1);
    OK(big, "yes\n");

    /* errors: the twentieth is the last */
    big_reset();
    big_add("#bogus\n", 100);
    pp(big);
    CHECK(status == 1 && strstr(said, "t.c:20: error: unknown directive #bogus\nt.c:0: note: too many errors; stopping here\n"));
    CHECK(!strstr(said, "t.c:21:"));

    /* a file of 16 MB is read; a byte more is not */
    memset(big, ' ', TC_FILE_MAX + 1);
    memcpy(big, "first", 5);
    memcpy(big + TC_FILE_MAX - 5, "last\n", 5);
    tree[0].path = "big.c";
    tree[0].text = big;
    tree[0].len = (long)TC_FILE_MAX;
    tree[1].path = "bigger.c";
    tree[1].text = big;
    tree[1].len = (long)TC_FILE_MAX + 1;
    tree[2].path = "inc.c";
    tree[2].text = "a\n#include \"bigger.c\"\nb\n";
    files = tree;
    nfiles = 3;
    go("big.c");
    CHECK(status == 0 && !strcmp(text_out(), "first last\n"));
    go("bigger.c");
    CHECK(status == 1 && !strcmp(said, "bigger.c:0: error: file too large (16 MB at most)\n") && out.len == 0);
    go("inc.c");
    CHECK(status == 1 && !strcmp(text_out(), "a\nb\n") && strstr(said, "bigger.c:0: error: file too large"));

    /* long things that are fine: a name, a string, a line, many splices, many arguments */
    big_reset();
    big_add("x", 1000000);
    big_add(" \"", 1);
    big_add("s", 1000000);
    big_add("\"\n", 1);
    pp(big);
    CHECK(status == 0 && strlen(text_out()) == 2000004 && !memcmp(text_out(), big, 2000004));
    big_reset();
    big_add("a ", 600000);              /* more tokens on one line than one replacement may make */
    big_add("\n", 1);
    pp(big);
    CHECK(status == 0 && strlen(text_out()) == 1200000);
    big_reset();
    big_add("#define E\n", 1);
    big_add("E\n", 600000);             /* and more empty replacements than that */
    big_add("end\n", 1);
    OK(big, "end\n");
    big_reset();
    big_add("x\\\n", 200000);
    big_add("\n__LINE__\n", 1);
    pp(big);
    CHECK(status == 0 && strlen(text_out()) == 200000 + 1 + 7 && strstr(text_out(), "x\n200002\n"));
    big_reset();
    big_add("#define F(...) n\nF(", 1);
    big_add("a,", 100000);
    big_add("a)\n", 1);
    OK(big, "n\n");
    big_reset();
    big_add("#define F(", 1);
    for(i = 0; i < 5000; i++) snprintf(big + strlen(big), 64, "p%d,", i);
    big_add("last) p4999 last p0\nF(", 1);
    for(i = 0; i < 5000; i++) snprintf(big + strlen(big), 64, "%d,", i);
    big_add("z)\n", 1);
    OK(big, "4999 z 0\n");

    /* the limit is a line and its macros: lines without end of a macro's name that is not called are no line */
    big_reset();
    big_add("#define f(x) x\n", 1);
    big_add("f\n", 1200000);
    pp(big);
    CHECK(status == 0 && said[0] == 0 && out.len == 2400000 && !memcmp(text_out(), big + 15, 2400000));
    big_reset();
    big_add("#define f(x) [x]\n", 1);
    big_add("f;\nf\n(1) f\n", 400000);
    pp(big);
    CHECK(status == 0 && said[0] == 0 && out.len == 400000 * 9 && !memcmp(text_out(), "f;\n[1]\nf\nf;\n", 12));

    free(big);
    big = NULL;
}

/* --- hide sets ------------------------------------------------------------------------------ */

static unsigned long rnd(void);         /* further down, with the damaged text */

/* The sets' four operations against sets kept as arrays of flags, on numbers drawn close together and far
   apart: every member asked for, and two sets with the same members must be the same pointer, since a set
   has one shape and a node is made once. */
#define SETS 24
#define RANGE 96

static void test_sets(int rounds) {
    static const unsigned long spread[] = { 1, 3, 64, 1021, 65536ul, 16777259ul };
    static unsigned char model[SETS][RANGE];
    struct hs *set[SETS];
    struct cpp_mark mark;
    struct tc_diag d;
    struct cpp c;
    unsigned long mul;
    int round, op, i, j, k, x, bad = 0, same;

    for(round = 0; round < rounds && bad < 5; round++) {
        memset(&c, 0, sizeof(c));
        memset(&d, 0, sizeof(d));
        c.d = &d;
        if(cpp_setup(&c)) {
            bad++;
            break;
        }
        if(round % 8 == 0) {                            /* the table's ages come round, as after 2^32 lines */
            c.hs_age = ~0ul - 1;
            cpp_mark(&c, &mark);
            for(i = 0; i < 3; i++) cpp_release(&c, &mark);
            if(c.hs_age != 2) bad++;
        }
        memset(model, 0, sizeof(model));
        for(i = 0; i < SETS; i++) set[i] = NULL;
        mul = spread[rnd() % (sizeof(spread) / sizeof(spread[0]))];
        for(op = 0; op < 300; op++) {
            i = (int)(rnd() % SETS);
            j = (int)(rnd() % SETS);
            k = (int)(rnd() % SETS);
            x = (int)(rnd() % RANGE);
            switch(rnd() % 4) {
            case 0:
            case 1:
                set[k] = cpp_hs_add(&c, set[i], (unsigned long)x * mul);
                memcpy(model[k], model[i], RANGE);
                model[k][x] = 1;
                break;
            case 2:
                set[k] = cpp_hs_union(&c, set[i], set[j]);
                for(x = 0; x < RANGE; x++) model[k][x] = (unsigned char)(model[i][x] | model[j][x]);
                break;
            default:
                set[k] = cpp_hs_intersect(&c, set[i], set[j]);
                for(x = 0; x < RANGE; x++) model[k][x] = (unsigned char)(model[i][x] & model[j][x]);
                break;
            }
            for(x = 0; x < RANGE; x++)
                if(cpp_hs_has(&c, set[k], (unsigned long)x * mul) != model[k][x]) bad++;
            if(cpp_hs_has(&c, set[k], (unsigned long)RANGE * mul + 1)) bad++;
            for(i = 0; i < SETS; i++) {
                same = !memcmp(model[i], model[k], RANGE);
                if(same != (set[i] == set[k])) bad++;
            }
        }
        if(c.nomem || c.stop) bad++;
        cpp_teardown(&c);
        if(tc_alloc_live != (out.p ? 1 : 0)) bad++;     /* the last run's text is still held */
    }
    CHECK(bad == 0);
    printf("test_cpp: %d runs of 300 operations on hide sets, each against its model\n", round);
}

/* Steps through hide sets cost the line's budget, CPP_WALK of them 1, whether or not anything is made: two
   sets of 2000 names with no name in common (their numbers interleaved, so that both trees are gone down to
   the bottom to find that out) are cut to what they share over and over, which makes no node. The budget
   goes down by the steps, and the walking ends with the budget's message. Take the charge out of hs_cost()
   and both checks fail. */
static void test_charge(void) {
    struct hs *a = NULL, *b = NULL;
    struct tc_diag d;
    struct cpp c;
    long before;
    int i;

    memset(&c, 0, sizeof(c));
    memset(&d, 0, sizeof(d));
    d.say = keep;
    said[0] = 0;
    c.d = &d;
    CHECK(cpp_setup(&c) == 0);
    for(i = 0; i < 2000; i++) {
        a = cpp_hs_add(&c, a, 2ul * (unsigned long)i);
        b = cpp_hs_add(&c, b, 2ul * (unsigned long)i + 1);
    }
    before = c.spent;
    cpp_steps = 0;
    for(i = 0; i < 100; i++) CHECK(cpp_hs_intersect(&c, a, b) == NULL);
    CHECK(cpp_steps > 100ul * 2000 && !c.stop && said[0] == 0);
    CHECK(c.spent - before >= (long)(cpp_steps / CPP_WALK) && c.spent - before <= (long)(cpp_steps / CPP_WALK) + 1);
    for(i = 0; i < 1000000 && !c.stop; i++) cpp_hs_intersect(&c, a, b);
    CHECK(c.stop && strstr(said, "error: macro expansion too large"));
    CHECK(cpp_steps <= (unsigned long)CPP_BUDGET * CPP_WALK + 16000);
    printf("test_cpp: walks that make nothing stop at the budget after %lu steps\n", cpp_steps);
    cpp_teardown(&c);
    CHECK(tc_alloc_live == (out.p ? 1 : 0));
}

/* --- work that grows no faster than what is counted ----------------------------------------- */

/* The steps through hide sets and along the chains of names are counted (cpp_steps), the same number on every
   host. Each source here cost the first version, whose hide sets were lists, a number of steps that grew with
   the square of what is in it; the bounds are far under what that version took, which is said beside them. */
static void test_steps(void) {
    char *src = malloc(8 << 20), *p;
    int i;

    CHECK(src != NULL);
    if(!src) return;

    /* 1500 macros that each stand for the next, twice, and a call between the two ends, 40 times */
    p = src;
    for(i = 0; i < 1500; i++) p += snprintf(p, 256, "#define A%d A%d\n", i, i + 1);
    p += snprintf(p, 256, "#define A1500 g\n");
    for(i = 0; i < 1500; i++) p += snprintf(p, 256, "#define B%d B%d\n", i, i + 1);
    p += snprintf(p, 256, "#define B1500 )\n#define LP (\n#define g() x\n#define REP(x) x x x x x x x x x x\n");
    p += snprintf(p, 256, "REP(REP(A0 LP B0)) REP(REP(A0 LP B0)) REP(REP(A0 LP B0)) REP(REP(A0 LP B0))\nint after;\n");
    cpp_steps = 0;
    pp(src);
    CHECK(status == 0 && said[0] == 0 && out.len == 400 * 2 + 11 && !memcmp(text_out(), "x x x x", 7));
    printf("test_cpp: chains of 1500 macros, 400 calls: %lu steps\n", cpp_steps);
    CHECK(cpp_steps < 1000000ul);                       /* it was 94,864,861 for a tenth of the calls */

    /* 100 tokens that each went through 300 macros, handed down through 400 macros with a parameter */
    p = src;
    for(i = 0; i < 300; i++) p += snprintf(p, 256, "#define B%d B%d\n", i, i + 1);
    p += snprintf(p, 256, "#define B300 q\n");
    for(i = 0; i < 400; i++) p += snprintf(p, 256, "#define C%d(x) C%d(x)\n", i, i + 1);
    p += snprintf(p, 256, "#define C400(x) x\nC0(");
    for(i = 0; i < 100; i++) p += snprintf(p, 256, "B0 ");
    p += snprintf(p, 256, ")\nint after;\n");
    cpp_steps = 0;
    pp(src);
    CHECK(status == 0 && said[0] == 0 && out.len == 200 + 11 && !memcmp(text_out(), "q q q q", 7));
    printf("test_cpp: 100 tokens through 300 macros and 400 calls: %lu steps\n", cpp_steps);
    CHECK(cpp_steps < 2000000ul);                       /* it was 1,111,980,500 */

    /* a hundred thousand macros that each stand for the next: a step each, not a walk each */
    p = src;
    for(i = 0; i < 100000; i++) p += snprintf(p, 256, "#define B%d B%d\n", i, i + 1);
    p += snprintf(p, 256, "B0\n");
    cpp_steps = 0;
    pp(src);
    CHECK(status == 0 && said[0] == 0 && !strcmp(text_out(), "B100000\n"));
    printf("test_cpp: a chain of 100000 macros: %lu steps\n", cpp_steps);
    CHECK(cpp_steps < 10000000ul);                      /* it was the sum of 1 to 100000: 5,000,050,000 */

    /* 300000 names: finding one is a step or two, however many there are */
    p = src;
    for(i = 0; i < 300000; i++) p += snprintf(p, 256, "int v%d;\n", i);
    cpp_steps = 0;
    pp(src);
    CHECK(status == 0 && out.len > 3000000);
    printf("test_cpp: 300000 names: %lu steps\n", cpp_steps);
    CHECK(cpp_steps < 2500000ul);                       /* in 4096 chains for good: about 11 million, growing with the square */

    /* 200000 #line directives that each give a file's name: none is looked for among the others */
    p = src;
    for(i = 0; i < 200000; i++) p += snprintf(p, 256, "#line 1 \"f%d.c\"\n", i % 2 ? i : 0);
    p += snprintf(p, 256, "__FILE__ __LINE__\n");
    cpp_steps = 0;
    pp(src);
    CHECK(status == 0 && said[0] == 0 && !strcmp(text_out(), "\"f199999.c\" 1\n"));
    CHECK(cpp_steps < 1000000ul);

    /* 3000 headers each included 30 times: a header's record is found through its name, not among the others */
    {
        static struct mfile many[3001];
        static char names[3000][16];

        p = src;
        for(i = 0; i < 3000; i++) {
            snprintf(names[i], sizeof(names[i]), "h%d.h", i);
            many[i + 1].path = names[i];
            many[i + 1].text = "#pragma once\nint x;\n";
        }
        for(i = 0; i < 90000; i++) p += snprintf(p, 256, "#include \"h%d.h\"\n", i % 3000);
        many[0].path = "many.c";
        many[0].text = src;
        files = many;
        nfiles = 3001;
        cpp_steps = 0;
        go("many.c");
        CHECK(status == 0 && said[0] == 0 && loads == 3001 && out.len == 3000 * 7);
        printf("test_cpp: 3000 headers included 30 times each: %lu steps\n", cpp_steps);
        CHECK(cpp_steps < 500000ul);                    /* a list of the records: 90000 searches of 1500 on average */
    }
    free(src);
}

/* --- two tokens side by side ---------------------------------------------------------------- */

/* Every pair of tokens, written with nothing between them in the source's sense (each comes out of a
   macro of its own), must be read back from the output as the same two tokens. */
static void test_adjacent(void) {
    static const char *const extra[] = { "a", "L", "x1", "1", "1e", "0x1p", ".5", "1.", "\"s\"", "'c'", "L\"s\"", "L'c'", "$", "@" };
    const char *tok[P_COUNT + 16];
    char src[256];
    struct lexer lx;
    struct raw r[4];
    int n = 0, i, j, k, wrong = 0;

    for(i = 0; i < P_COUNT; i++)
        if(i != P_HASHHASH && i != P_HASHHASH2) tok[n++] = cpp_punct[i];       /* a list may not end in ## */
    for(i = 0; i < (int)(sizeof(extra) / sizeof(extra[0])); i++) tok[n++] = extra[i];
    for(i = 0; i < n; i++) {
        for(j = 0; j < n; j++) {
            snprintf(src, sizeof(src), "#define I(x) x\n#define X %s\n#define Y %s\nI(X)I(Y)\n", tok[i], tok[j]);
            pp(src);
            cpp_lex_init(&lx, out.p, out.len, NULL, 0);
            for(k = 0; k < 4; k++) cpp_lex(NULL, &lx, &r[k], LEX_NOQUOTE | LEX_NOCOMMENT);
            if(status != 0 || r[0].n != strlen(tok[i]) || memcmp(r[0].s, tok[i], r[0].n) ||
               r[1].n != strlen(tok[j]) || memcmp(r[1].s, tok[j], r[1].n) || r[2].kind != T_NL || r[3].kind != T_EOF) {
                if(wrong++ < 10) printf("FAIL: %s then %s came out as %s", tok[i], tok[j], text_out());
            }
        }
    }
    CHECK(wrong == 0);                  /* one check, whatever the pairs: the judge is the preprocessor's own lexer */
    printf("test_cpp: %d pairs of tokens written side by side and read back\n", n * n);
}

/* --- memory --------------------------------------------------------------------------------- */

#define X10(s) s s s s s s s s s s
#define LONG_300 X10(X10("lll"))
#define LONG_PATH "long/" LONG_300 LONG_300 ".c"

static char long_text[8192];            /* long_init() writes it: a literal may not be that long in C99 */

static struct mfile rich[] = {
    { "rich.c",
      "#include \"rich.h\"\n#include \"rich.h\"\n#include \"once.h\"\n#include \"once.h\"\n"
      "#define STR(x) #x\n#define XSTR(x) STR(x)\n#define CAT(a, b) a ## b\n#define V(f, ...) f(__VA_ARGS__, CAT(x, __LINE__))\n"
      "#if defined(RICH_H) && MAX(2, 3) == 3 && __has_include(\"rich.h\") && 'a' < 'b'\n"
      "int v = MAX(1, MAX(2, 3)) + V(g, STR(a \"b\"), XSTR(__FILE__));\n"
      "#else\n#error not here\n#endif\n"
      "#pragma keep this\n_Pragma(\"and this\")\n"
      "#line 200 \"other.c\"\n"
      "char *s = XSTR(CAT(a, b) /* c */ CAT(, c)) __DATE__ __TIME__;\n"
      "#undef STR\n#define STR(x) x\nSTR(MAX)(4, 5) MAX\n(6,\n7)\n"
      "a\\\nb \"lit\" 'c' 1.5e+3 ... ->\n", 0, 0 },
    { "rich.h", "#ifndef RICH_H\n#define RICH_H\n#define MAX(a, b) ((a) > (b) ? (a) : (b))\nint rich;\n#endif\n", 0, 0 },
    { "once.h", "#pragma once\nint once;\n", 0, 0 },
    { "wrong.c",
      "#include \"nope.h\"\n#define F(a, b) a ## b\nF(1) F(+, -) F(x, y\n#if 1 +\n#elif (\n#endif\n#bogus\n#define D(\n"
      "\"open\n#line x\n#if 1\n#include \"wrong.h\"\n", 0, 0 },
    { "wrong.h", "#else\n#endif\n#if 1\n/* open", 0, 0 },
    /* spellings longer than the buffer they are put together in, each longer than the last, so that it grows in every place */
    { LONG_PATH, long_text, 0, 0 }
};

static void long_add(const char *before, int n, const char *after) {
    size_t at = strlen(long_text);

    strcpy(long_text + at, before);
    at += strlen(before);
    memset(long_text + at, 'l', (size_t)n);
    strcpy(long_text + at + n, after);
}

static void long_init(void) {
    long_text[0] = 0;
    long_add("__FILE__\n#define STR(x) #x\nSTR(", 300, ")\n");
    long_add("#define H <", 300, ".h>\n#include H\n");
    long_add("#pragma ", 600, "\n");
    long_add("_Pragma(\"", 1200, "\")\n");
    long_add("#line 9 \"", 2400, "\"\n__FILE__\n");
    long_add("#error ", 2400, "\n");
}

/* Every allocation of a run fails once. Then the run ends with status 2 and says so, and nothing is left. */
static void sweep(const char *path, int markers) {
    char *base, *base_said;
    long n, last = 0;
    int base_status, refused = 0;

    reset_opts();
    opt_markers = markers;
    files = rich;
    nfiles = (int)(sizeof(rich) / sizeof(rich[0]));
    go(path);
    base = malloc(out.len + 1);
    base_said = malloc(strlen(said) + 1);
    CHECK(base && base_said);
    if(!base || !base_said) return;
    strcpy(base, text_out());
    strcpy(base_said, said);
    base_status = status;
    CHECK(base_status == (strcmp(path, "rich.c") ? 1 : 0));
    CHECK(strcmp(path, LONG_PATH) || (strstr(said, "#include expects") == NULL && strstr(said, "l: no such file\n") && strstr(said, ": error: #error lll")));

    for(n = 1; n < 100000; n++) {
        tc_alloc_fail_at = n;
        go(path);
        last = tc_alloc_fail_at;
        tc_alloc_fail_at = 0;
        if(status == 2) {
            refused++;
            checks++;
            if(!strstr(said, "-:0: fatal: out of memory\n")) {
                failures++;
                printf("FAIL: allocation %ld of %s refused: status 2 without the message\n%s", n, path, said);
            }
        } else {
            checks++;
            if(status != base_status || strcmp(text_out(), base) || strcmp(said, base_said)) {
                failures++;
                printf("FAIL: allocation %ld of %s refused: status %d and another text or other messages\n%s", n, path, status, said);
            }
            if(last > 1) break;         /* the run made fewer allocations than that */
        }
        tc_buf_free(&out);
        checks++;
        if(tc_alloc_live != 0) {
            failures++;
            printf("FAIL: allocation %ld of %s refused: %ld blocks left\n", n, path, tc_alloc_live);
            tc_alloc_live = 0;
        }
    }
    CHECK(refused > 50 && n < 100000);
    printf("test_cpp: %.20s: %ld allocations, each refused in turn\n", path, n - 1);
    free(base);
    free(base_said);
    reset_opts();
}

static void test_memory(void) {
    sweep("rich.c", 1);
    sweep("rich.c", 0);
    sweep("wrong.c", 1);
    sweep(LONG_PATH, 1);
}

/* A run leaves nothing behind for the next: the same text twice, and after another file in between. */
static void test_again(void) {
    char *first;

    files = rich;
    nfiles = (int)(sizeof(rich) / sizeof(rich[0]));
    opt_markers = 1;
    go("rich.c");
    first = malloc(out.len + 1);
    CHECK(first != NULL);
    if(!first) return;
    strcpy(first, text_out());
    RAN(0, first, NULL, "");
    CHECK(strstr(first, "# 1 \"rich.c\"\n# 4 \"rich.h\"\nint rich;\n# 2 \"once.h\"\nint once;\n# 10 \"rich.c\"\n"
                        "int v = ((1) > (((2) > (3) ? (2) : (3))) ? (1) : (((2) > (3) ? (2) : (3)))) + g(\"a \\\"b\\\"\", \"\\\"rich.c\\\"\", x__LINE__);\n"
                        "\n\n\n#pragma keep this\n#pragma and this\n"
                        "# 200 \"other.c\"\nchar *s = \"ab c\" \"??? ?? ????\" \"??:??:??\";\n\n\n((4) > (5) ? (4) : (5)) ((6) > (7) ? (6) : (7))\n\n\n"
                        "ab\n\"lit\" 'c' 1.5e+3 ... ->\n") == first);
    go("wrong.c");
    CHECK(status == 1);
    go("rich.c");
    CHECK(status == 0 && !strcmp(text_out(), first));
    free(first);
    reset_opts();
}

/* --- damaged text --------------------------------------------------------------------------- */

static unsigned long seed = 20261122ul;

static unsigned long rnd(void) {
    seed = (seed * 1103515245ul + 12345ul) & 0x7ffffffful;
    return seed >> 8;
}

/* The rich sources with bytes changed, cut out, doubled and swapped for the characters that matter here.
   Whatever comes of it: no crash (the sanitizers watch on the Mac), status 0 or 1, nothing left. */
static void test_damaged(int rounds) {
    static const char sharp[] = "#()\\\n\"',/*<>%: \t\r?.+-_Ee0x";
    static const char *const word[] = { "#define ", "#include ", "#if ", "#endif\n", "#else\n", "#elif ", "__VA_ARGS__", "defined",
                                        "##", "#", "MAX(", "STR(", "__LINE__", "\\\n", "/*", "*/", "//", "_Pragma(", "#line ", "..." };
    static struct mfile tree[5];
    static char text[2][4096];
    const char *w;
    int round, f, k, bad = 0;
    size_t n, at, cut;

    for(round = 0; round < rounds; round++) {
        memcpy(tree, rich, sizeof(tree));
        for(f = 0; f < 2; f++) {                                /* the file itself and the header it includes */
            const struct mfile *from = &rich[f + (rnd() % 4 == 0 ? 3 : 0)];

            n = strlen(from->text);
            memcpy(text[f], from->text, n + 1);
            for(k = (int)(rnd() % 6) + 1; k > 0 && n > 8; k--) {
                at = rnd() % n;
                switch(rnd() % 6) {
                case 0:
                    text[f][at] = sharp[rnd() % (sizeof(sharp) - 1)];
                    break;
                case 1:
                    text[f][at] = (char)(rnd() % 256);
                    break;
                case 2:                                         /* a piece out */
                    cut = rnd() % 40 + 1;
                    if(at + cut > n) cut = n - at;
                    memmove(text[f] + at, text[f] + at + cut, n - at - cut + 1);
                    n -= cut;
                    break;
                case 3:                                         /* a piece twice */
                    cut = rnd() % 40 + 1;
                    if(at + cut > n) cut = n - at;
                    if(n + cut + 1 < sizeof(text[f])) {
                        memmove(text[f] + at + cut, text[f] + at, n - at + 1);
                        n += cut;
                    }
                    break;
                case 4:                                         /* a word of the preprocessor's in */
                    w = word[rnd() % (sizeof(word) / sizeof(word[0]))];
                    cut = strlen(w);
                    if(n + cut + 1 < sizeof(text[f])) {
                        memmove(text[f] + at + cut, text[f] + at, n - at + 1);
                        memcpy(text[f] + at, w, cut);
                        n += cut;
                    }
                    break;
                default:                                        /* the end off */
                    n = at;
                    break;
                }
            }
            tree[f].path = f ? "rich.h" : "rich.c";
            tree[f].text = text[f];
            tree[f].len = (long)n;
            if(n == 0) {
                tree[f].text = "\n";
                tree[f].len = 1;
            }
        }
        files = tree;
        nfiles = 5;
        opt_markers = round & 1;
        opt_asm = round % 8 >= 6;                               /* a quarter of them as assembly */
        go("rich.c");
        if(status != 0 && status != 1) {
            if(bad++ < 5) printf("FAIL: damaged text, round %d: status %d\n%s", round, status, said);
        }
    }
    CHECK(bad == 0);                    /* each run is counted once, where go() looks at what it left */
    reset_opts();
}

/* Sources made of the preprocessor's own pieces in no order: macros that use each other, calls with too few
   and too many arguments and without their ends, # and ## on whatever comes, conditionals that do not match.
   The same promise: status 0 or 1 and nothing left; and a second run of the same text writes the same. */
static void test_soup(int rounds) {
    static const char *const piece[] = {
        "#define A B\n", "#define B C A\n", "#define C(x) x A\n", "#define D(x, y) x ## y\n", "#define E(x) #x\n",
        "#define F(...) __VA_ARGS__ F\n", "#define G(a, ...) a ## __VA_ARGS__ E(a)\n", "#define H() D(A, B)\n",
        "#define I(x) C(x)(x)\n", "#define J E(D(J, J))\n", "#define K(x, y, z) x D(y, z) #z\n", "#define L\n",
        "#undef A\n", "#undef C\n", "#undef D\n", "#define D(x) x x\n", "#define C C(C)\n", "#define A(x) (\n",
        "#if A\n", "#if defined(B) && C(1) || D(1, 2) == 12\n", "#ifdef A\n", "#ifndef L\n", "#elif B\n", "#elif 1\n",
        "#else\n", "#endif\n", "#include \"soup.h\"\n", "#include A\n", "#include <soup.h>\n", "#line 7 \"s.c\"\n",
        "#line A\n", "#pragma A B\n", "#error A\n", "#\n", "# 5\n", "#if 1 ? A : (\n", "#if 1/0\n",
        "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "(", ")", "(", ")", ",", ",", " ", " ", "\n", "\n",
        "C(", "D(A,", "E(", "F(1,2,3)", "G(x,y,z)", "H()", "I(I)", "K(1,2,3)", "K(,,)", "E(\"s\\n\")", "E('c')", "E(\\)",
        "__LINE__", "__FILE__", "__VA_ARGS__", "defined", "_Pragma(\"x\")", "_Pragma(", "##", "#", "\\\n", "/*", "*/", "//",
        "\"str\"", "'c'", "\"", "'", "1", "0x1p+", ".", "...", "+", "++", "-", "->", "<", ">", "%:", "%:%:", "x", "y"
    };
    static struct mfile tree[2];
    static char text[2][2048];
    char *first;
    int round, f, k, n, bad = 0, differ = 0;
    size_t len, at;

    tree[0].path = "soup.c";
    tree[1].path = "soup.h";
    for(round = 0; round < rounds; round++) {
        for(f = 0; f < 2; f++) {
            n = (int)(rnd() % (f ? 12 : 60)) + 1;
            at = 0;
            for(k = 0; k < n; k++) {
                const char *p = piece[rnd() % (sizeof(piece) / sizeof(piece[0]))];

                len = strlen(p);
                if(at + len + 2 > sizeof(text[f])) break;
                memcpy(text[f] + at, p, len);
                at += len;
                if(rnd() % 3 == 0) text[f][at++] = ' ';
            }
            text[f][at] = 0;
            tree[f].text = at ? text[f] : "\n";
            tree[f].len = 0;
        }
        files = tree;
        nfiles = 2;
        opt_markers = round & 1;
        opt_asm = round % 8 >= 6;                               /* a quarter of them as assembly */
        go("soup.c");
        if(status != 0 && status != 1) {
            if(bad++ < 5) printf("FAIL: soup, round %d: status %d\n%s", round, status, said);
        }
        if(round % 16 == 0) {
            first = malloc(out.len + 1);
            if(first) {
                memcpy(first, text_out(), out.len + 1);
                len = out.len;
                go("soup.c");
                if(out.len != len || memcmp(first, text_out(), len)) differ++;
                free(first);
            }
        }
    }
    CHECK(bad == 0);
    CHECK(differ == 0);
    reset_opts();
}

int main(int argc, char **argv) {
    int rounds = argc > 1 && !strcmp(argv[1], "long") ? 40000 : 4000;

    long_init();
    test_macros();
    test_standard();
    test_text();
    test_conditionals();
    test_arithmetic();
    test_directives();
    test_assembly();
    test_options();
    test_files();
    test_guards();
    test_markers();
    test_limits();
    test_sets(rounds / 20);
    test_charge();
    test_steps();
    test_adjacent();
    test_memory();
    test_again();
    test_damaged(rounds);
    test_soup(rounds);
    tc_buf_free(&out);
    CHECK(tc_alloc_live == 0);
    printf("test_cpp: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
