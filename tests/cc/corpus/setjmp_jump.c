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

/* a parser that gives up from wherever it is: 1 for a character that is no number (kept in bad), 2 at the end */
static jmp_buf failed;
static const char *text;
static int bad;

static int number(void) {
    int v = 0;
    if(*text < '0' || *text > '9') {
        bad = *text;
        longjmp(failed, bad ? 1 : 2);
    }
    while(*text >= '0' && *text <= '9') v = v * 10 + (*text++ - '0');
    return v;
}

static int sum(void) {
    int v = number();
    while(*text == '+') {
        text++;
        v += number();
    }
    if(*text) {
        bad = *text;
        longjmp(failed, 1);
    }
    return v;
}

static void parse(const char *s) {
    text = s;
    switch(setjmp(failed)) {
    case 0: printf("%s = %d\n", s, sum()); break;
    case 1: printf("%s: '%c' is no number\n", s, bad); break;
    case 2: printf("%s: it ends too soon\n", s); break;
    default: printf("%s: setjmp() said something else\n", s);
    }
}

/* setjmp() stands only where the standard lets it (7.13.1.1): as the whole test of an if or a switch, or there
   compared with a constant. Its value is never assigned; the branch it leads to says what it was. */
int main(void) {
    volatile int count = 0, in = 0;
    int kept = 12345;

    switch(setjmp(top)) {
    case 0:
        printf("setjmp says 0, count %d\n", (int)count);
        count = count + 1;
        longjmp(top, 7);
    case 7:
        printf("setjmp says 7, count %d\n", (int)count);
        count = count + 1;
        longjmp(top, 0);                        /* 0 would be the first return: it comes back as 1 */
    case 1:
        printf("setjmp says 1, count %d\n", (int)count);
        break;
    default:
        printf("setjmp says something else\n");
    }
    printf("after: %d %d\n", (int)count, kept);

    switch(setjmp(top)) {
    case 0: dive(40, -3); break;
    case -3: printf("from %d calls down: -3\n", 40 - depth_reached); break;
    default: printf("from %d calls down: something else\n", 40 - depth_reached);
    }

    count = 0;
    switch(setjmp(top)) {
    case 0:
        switch(setjmp(inner)) {
        case 0: longjmp(inner, 11);
        case 11: in = 11; break;
        default: in = -1;
        }
        count = count + in;
        dive(3, 22);
        break;
    case 22: printf("two notes: 22 %d\n", (int)count); break;
    default: printf("two notes: something else\n");
    }

    for(count = 0; count < 1000; count = count + 1)
        if(setjmp(top) == 0) dive(count % 5, 1);
    printf("%d round trips\n", (int)count);

    if(!setjmp(top)) longjmp(top, 5);
    else printf("and as the operand of !\n");

    parse("1+2+3");
    parse("10+x");
    parse("4+");
    parse("7*7");
    return 0;
}
