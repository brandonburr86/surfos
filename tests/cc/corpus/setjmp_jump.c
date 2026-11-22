/* setjmp_jump: setjmp() and longjmp() (libsurf's setjmp.S under this compiler's code): both
   returns, the value, a jump from deep calls, two notes at once, an error path, and what is kept
   of the variables. */
#include <stdio.h>
#include <setjmp.h>
#include <string.h>

static jmp_buf top, inner;
static int depth_reached;

static void dive(int n, int value) {
    char pad[100];
    memset(pad, n, sizeof(pad));
    depth_reached = n;
    if(n == 0) longjmp(top, value);
    dive(n - 1, value);
    printf("never: %d\n", pad[0]);
}

/* a parser that gives up from wherever it is */
static jmp_buf failed;
static const char *text;

static int number(void) {
    int v = 0;
    if(*text < '0' || *text > '9') longjmp(failed, *text ? *text : -1);
    while(*text >= '0' && *text <= '9') v = v * 10 + (*text++ - '0');
    return v;
}

static int sum(void) {
    int v = number();
    while(*text == '+') {
        text++;
        v += number();
    }
    if(*text) longjmp(failed, *text);
    return v;
}

static void parse(const char *s) {
    int why;
    text = s;
    why = setjmp(failed);
    if(why == 0) printf("%s = %d\n", s, sum());
    else if(why == -1) printf("%s: it ends too soon\n", s);
    else printf("%s: '%c' is no number\n", s, why);
}

int main(void) {
    volatile int count = 0;
    int kept = 12345;
    int r;

    r = setjmp(top);
    printf("setjmp says %d, count %d\n", r, (int)count);
    if(r == 0) {
        count = count + 1;
        longjmp(top, 7);
    }
    if(r == 7) {
        count = count + 1;
        longjmp(top, 0);                        /* 0 would be the first return: it comes back as 1 */
    }
    printf("after: %d %d %d\n", r, (int)count, kept);

    r = setjmp(top);
    if(r == 0) dive(40, -3);
    printf("from %d calls down: %d\n", 40 - depth_reached, r);

    count = 0;
    r = setjmp(top);
    if(r == 0) {
        int in = setjmp(inner);
        if(in == 0) longjmp(inner, 11);
        count = count + in;
        dive(3, 22);
    }
    printf("two notes: %d %d\n", r, (int)count);

    for(count = 0; count < 1000; count = count + 1)
        if(setjmp(top) == 0) dive(count % 5, 1);
    printf("%d round trips\n", (int)count);

    parse("1+2+3");
    parse("10+x");
    parse("4+");
    parse("7*7");
    return 0;
}
