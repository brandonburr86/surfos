int printf(const char *fmt, ...);
struct p { int x, y; char name[8]; };
static int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
double half(double d) { return d / 2; }
int main(int argc, char **argv) {
    struct p q = { 3, 4, "hi" };
    long long big = 1234567890123LL;
    int i, sum = 0;
    for(i = 0; i < 10; i++) sum += fib(i);
    printf("%d %d %s %lld %f\n", sum, q.x * q.y, q.name, big * 3, half(5.0));
    switch(argc) { case 1: printf("one\n"); break; default: printf("many\n"); }
    return 0;
}
