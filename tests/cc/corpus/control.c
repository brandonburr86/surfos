/* control: the statements that decide what runs next: if and else, the three loops, break and
   continue, goto in both directions, && and || and ?: evaluating only what they must, the comma,
   recursion. */
#include <stdio.h>

static int trace_count;
static int trace(int v) { trace_count++; return v; }

static int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
static int ack(int m, int n) { return m == 0 ? n + 1 : n == 0 ? ack(m - 1, 1) : ack(m - 1, ack(m, n - 1)); }
static int is_odd(int n);
static int is_even(int n) { return n == 0 ? 1 : is_odd(n - 1); }
static int is_odd(int n) { return n == 0 ? 0 : is_even(n - 1); }
static unsigned gcd(unsigned a, unsigned b) { while(b) { unsigned t = a % b; a = b; b = t; } return a; }

static int collatz(unsigned n) {
    int steps = 0;
    while(n != 1) {
        if(n % 2) n = 3 * n + 1;
        else n /= 2;
        steps++;
    }
    return steps;
}

static const char *grade(int score) {
    if(score >= 90) return "A";
    else if(score >= 80) return "B";
    else if(score >= 70) {
        if(score == 77) return "C (lucky)";
        return "C";
    }
    else return "F";
}

int main(void) {
    int i, j, n, sum, primes[20];
    unsigned u;

    /* for, with its three parts each left out in turn, and a declaration in it */
    sum = 0;
    for(i = 0; i < 10; i++) sum += i;
    for(; i < 20; i++) sum += i;
    for(i = 0;; i++) { if(i == 5) break; sum += 1000; }
    for(i = 0; i < 3;) { i++; sum += 10000; }
    for(int k = 0, m = 10; k < m; k += 3, m--) sum += 100000;
    for(;;) break;
    printf("for: %d\n", sum);

    /* while and do: the test before and after */
    n = 0;
    i = 10;
    while(i < 10) { n++; i++; }
    do { n += 100; i++; } while(i < 10);
    while(i-- > 5) n++;
    printf("while: %d %d\n", n, i);

    /* break and continue belong to the nearest loop */
    n = 0;
    for(i = 0; i < 10; i++) {
        if(i % 2) continue;
        for(j = 0; j < 10; j++) {
            if(j > i) break;
            if(j == 1) continue;
            n++;
        }
    }
    i = 0;
    do {
        i++;
        if(i < 5) continue;                     /* to the test, not past it */
        break;
    } while(1);
    printf("break and continue: %d %d\n", n, i);

    /* primes by trial division: nested loops left by goto */
    n = 0;
    for(i = 2; n < 20; i++) {
        for(j = 0; j < n; j++)
            if(i % primes[j] == 0) goto not_prime;
        primes[n++] = i;
    not_prime:;
    }
    printf("primes:");
    for(i = 0; i < 20; i++) printf(" %d", primes[i]);
    printf("\n");

    /* goto backwards makes a loop; into a block, past its beginning */
    n = 0;
again:
    n += 3;
    if(n < 20) goto again;
    goto inside;
    {
        n = -1;
    inside:
        n++;
    }
    printf("goto: %d\n", n);

    /* && and || stop as soon as they know; ?: evaluates one side */
    trace_count = 0;
    n = trace(0) && trace(1);
    n += trace(1) || trace(0);
    n += (trace(1) && trace(0)) * 10;
    n += (trace(0) || trace(0) || trace(5)) * 100;
    n += trace(1) ? trace(1000) : trace(2000);
    n += !trace(3) ? trace(10000) : trace(20000);
    printf("short circuit: %d after %d calls\n", n, trace_count);
    i = 5;
    n = (i > 3 && i < 10) + (i < 3 || i > 4) * 2 + (!i || !!i) * 4 + (i && !i) * 8;
    printf("truth: %d %d %d\n", n, 3 > 2 > 1, (i > 3) + (i == 5) + (i != 5));

    /* the comma: left to right, the value of the last */
    i = (n = 3, n * 2);
    j = (i++, i++, i);
    for(i = 0, j = 10; i < j; i++, j--) n += j - i;
    printf("comma: %d %d %d\n", i, j, n);

    /* the nearest if takes the else */
    n = 0;
    for(i = 0; i < 4; i++)
        if(i & 1)
            if(i & 2) n += 1;
            else n += 10;
    printf("else: %d %s %s %s %s %s\n", n, grade(95), grade(85), grade(77), grade(71), grade(10));

    /* recursion */
    printf("recursion: %d %d %d %d %d %u %d\n", fib(20), ack(2, 3), ack(3, 3), is_even(10), is_odd(7), gcd(1071, 462), collatz(27));
    u = 1;
    for(i = 0; u; i++) u <<= 1;
    printf("bits: %d\n", i);
    return 0;
}
