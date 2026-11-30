/* preprocessor: what cpp does, seen from the program it leaves: macros with and without arguments,
   # and ##, variable arguments, a macro that names itself, the conditionals and their arithmetic,
   included files found beside this one, once and twice, __LINE__ and #line. */
#include <stdio.h>
#include <string.h>
#include "shapes.h"
#include "shapes.h"                             /* its guard lets it in once */
#include "sub/counter.h"
#include "sub/counter.h"                        /* no guard: twice on purpose */

static int f(int v) { return v * 100; }         /* before the macro of the same name, below */

#define EMPTY
#define TEN 10
#define TWENTY (TEN + TEN)
#define SQUARE(x) ((x) * (x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define STR(x) #x
#define XSTR(x) STR(x)
#define CAT(a, b) a##b
#define XCAT(a, b) CAT(a, b)
#define APPLY(macro, arg) macro(arg)
#define LIST(...) { __VA_ARGS__ }
#define COUNT(...) ((int)(sizeof((int[]){ __VA_ARGS__ }) / sizeof(int)))
#define SHOW(fmt, ...) printf("show: " fmt "\n", __VA_ARGS__)
#define FIRST(a, ...) a
#define NOTHING()
#define PAIR(a, b) a + b
#define MULTI(a) do { total += (a); \
                      total *= 2; } while(0)
#define ping pong
#define pong ping                               /* a name is not expanded again inside itself, nor around a circle */
#define f(x) (x + f(x))                         /* the f that is left is the function */
#define OBJECT_LIKE (1 + 2)
#define FUNCTION_NAME value                     /* a name that is a function-like macro only when a ( follows */
#define value(x) ((x) * 1000)

#if TEN * 2 == 20 && !defined(NOT_DEFINED) && defined TEN
#define ARITH 1
#else
#define ARITH 0
#endif

#if 0
this is never looked at, whatever it says: #define CHAIN 0
#elif TEN > 100
#define CHAIN 1
#elif (TEN << 2) == 40 && -1 < 0 && (2 ? 3 : 4) == 3
#define CHAIN 2
#else
#define CHAIN 3
#endif

#ifdef TWENTY
#ifndef TWENTY
#define NESTED 1
#else
#define NESTED 2
#endif
#endif

#if -1 > 0u                                     /* -1 becomes the largest number there is */
#define UNSIGNED_COMPARE 1
#else
#define UNSIGNED_COMPARE 0
#endif

#if UNKNOWN_NAME == 0 && 'a' == 97 && 0x10 == 16 && 010 == 8
#define NAMES_ARE_ZERO 1
#endif

#undef TEN
#define TEN 11

static int CAT(var, 1) = 5, XCAT(var, TWO_NUM) = 7;
static int counter_twice = COUNTER_VALUE;

int main(void) {
    int total = 3, self = 10, ping = 1, pong = 2, x = 4, value = 6;
    int list[] = LIST(1, 2, 3);
    const char *name = __func__;
#define self (self + 1)

    printf("%d %d %d %d\n", TEN, TWENTY, SQUARE(1 + 2), MAX(3, x++));
    printf("%s|%s|%s|%s\n", STR(a + b), STR(TEN), XSTR(TEN), STR("quoted \\ text" 'c'));
    printf("%s|%s|%s\n", STR(  spaces   are   squeezed  ), XSTR(TWENTY), XSTR(CAT(x, y)));
    printf("%d %d %d %d\n", var1, var2, CAT(1, 2) + CAT(0x, 1F), XCAT(TEN, 0));
    printf("%d %d %d\n", APPLY(SQUARE, 5), (int)(sizeof(list) / sizeof(list[0])), COUNT(9, 8, 7, 6));
    SHOW("%d and %s", 5, "text");
    SHOW("%d", FIRST(1, 2, 3));
    printf("%d %d\n", PAIR(1, 2) * 3, MAX(PAIR(1, 2), PAIR(0, 1)));
    MULTI(4);
    if(total > 0) MULTI(1); else total = 0;
    printf("%d %d %d %d %d\n", total, self, ping + pong, f(x), OBJECT_LIKE * 2);
    printf("%d %d %d\n", FUNCTION_NAME, FUNCTION_NAME(2), value EMPTY NOTHING());
    printf("%d %d %d %d %d\n", ARITH, CHAIN, NESTED, UNSIGNED_COMPARE, NAMES_ARE_ZERO);
    printf("%d %d %d %s\n", SHAPE_SIDES, shape_area(3, 4), counter_twice, SHAPE_NAME);
    printf("%s %d %d\n", name, (int)strlen(__FILE__) > 0, __LINE__);
#line 1000
    printf("%d\n", __LINE__);
#line 2000 "another-name.c"
    printf("%d %s\n", __LINE__, __FILE__);
    printf("%d %d %d\n", __STDC__, __STDC_VERSION__ >= 199901L, (int)sizeof(__DATE__ __TIME__) > 10);
    /* a comment is one space, even between tokens that would join */
    printf("%d\n", x/**/+/**/x);
    // a line comment may end in a backslash, which takes the next line with it \
    printf("this line is part of the comment\n");
    return 0;
}
