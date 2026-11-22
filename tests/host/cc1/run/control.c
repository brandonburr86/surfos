/* cc1 oracle: control flow */
int printf(const char *fmt, ...);
int puts(const char *s);

static int calls;
static int side(int v) { calls++; return v; }

static const char *name(int n) {
    switch(n) {
    case 0: return "zero";
    case 1: return "one";
    case 2: return "two";
    case 3: return "three";
    case 5: return "five";
    case 6: return "six";
    case 7: return "seven";
    default: return "many";
    }
}

static int sparse(int n) {
    switch(n) {
    case -100: return 1;
    case 0: return 2;
    case 1000: return 3;
    case 2147483647: return 4;
    case -2147483647 - 1: return 5;
    }
    return 0;
}

static int wide(long long n) {
    switch(n) {
    case 1: return 1;
    case 0x100000001LL: return 2;
    case -1: return 3;
    case 0x7fffffffffffffffLL: return 4;
    default: return 0;
    }
}

static int fall(int n) {
    int r = 0;

    switch(n) {
    case 1: r += 1;
    case 2: r += 2;
    case 3: r += 4; break;
    case 4: r += 8;
    default: r += 16;
    case 5: r += 32;
    }
    return r;
}

static int duff(int count) {
    int n = (count + 3) / 4, r = 0;

    switch(count % 4) {
    case 0: do { r++;
    case 3:      r++;
    case 2:      r++;
    case 1:      r++;
            } while(--n > 0);
    }
    return r;
}

static int collatz(unsigned n) {
    int steps = 0;

    while(n != 1) {
        if(n & 1) n = 3 * n + 1;
        else n /= 2;
        steps++;
    }
    return steps;
}

int main(void) {
    int i, j, n = 0;
    unsigned char uc;

    for(i = -1; i < 9; i++) printf("%s ", name(i));
    printf("\n%d %d %d %d %d %d\n", sparse(-100), sparse(0), sparse(1000), sparse(2147483647), sparse(-2147483647 - 1), sparse(7));
    printf("%d %d %d %d %d\n", wide(1), wide(0x100000001LL), wide(-1), wide(0x7fffffffffffffffLL), wide(0x100000000LL));
    for(i = 0; i < 7; i++) printf("%d ", fall(i));
    printf("\n%d %d %d %d\n", duff(1), duff(4), duff(7), duff(10));
    printf("%d %d\n", collatz(27), collatz(97));

    for(i = 0; i < 5; i++) {
        for(j = 0; j < 5; j++) {
            if(j == 3) break;
            if((i + j) & 1) continue;
            n += i * 10 + j;
        }
        if(i == 3) goto out;
    }
out:
    printf("%d %d\n", n, i);

    i = 0;
    do { i += 3; } while(i < 10);
    printf("%d\n", i);
    i = 10;
    while(i--) if(i == 4) break;
    printf("%d\n", i);
    for(i = 0, j = 10; i < j; i++, j--) continue;
    printf("%d %d\n", i, j);
    for(;;) { if(++i > 20) break; }
    printf("%d\n", i);

    /* && and || only run what they need */
    calls = 0;
    if(side(0) && side(1)) puts("no");
    if(side(1) || side(1)) puts("yes");
    if(side(1) && side(0)) puts("no");
    if(side(0) || side(0)) puts("no");
    printf("%d\n", calls);
    printf("%d %d %d %d\n", side(2) && side(3), side(0) || side(0), !side(5), !!side(5));
    printf("%d %d\n", (side(0), side(7)), side(1) ? side(2) : side(3));
    i = 5;
    printf("%d\n", i > 3 ? i < 10 ? 1 : 2 : 3);
    printf("%d %d\n", i == 5 && i != 6 || i == 100, (i < 3) + (i > 3) * 2);
    /* a condition of each kind */
    {
        long long ll = 0x100000000LL;
        double d = 0.0, e = 0.5;
        char *p = 0, *q = "x";

        if(ll) puts("ll true"); else puts("ll false");
        if(!ll) puts("ll false"); else puts("ll true");
        if(d) puts("d true"); else puts("d false");
        if(e) puts("e true"); else puts("e false");
        if(p) puts("p true"); else puts("p false");
        if(q && !p) puts("q true");
        printf("%d %d %d %d\n", !ll, !d, !e, !p);
        while(e) { e = 0; puts("once"); }
    }
    /* a loop counter that wraps */
    n = 0;
    for(uc = 250; uc != 4; uc++) n++;
    printf("%d\n", n);
    /* labels and gotos, forwards and backwards */
    i = 0;
again:
    if(i < 3) { i++; goto again; }
    goto skip;
    puts("not reached");
skip:
    printf("%d\n", i);
    return 0;
}
