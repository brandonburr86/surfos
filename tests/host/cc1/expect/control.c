/* kept expectation: statements */
int g(int);
int loops(int n) {
    int i, s = 0;

    for(i = 0; i < n; i++) s += i;
    while(s > 100) s -= 7;
    do s++; while(s < 10);
    for(;;) { if(s & 1) break; s >>= 1; continue; }
    return s;
}
int branches(int a, int b) {
    if(a < b) return 1;
    else if(a == b) return 2;
    else if(a > b && b) return 3;
    if(!a || b > 5) a = b;
    return a ? b : -b;
}
int jumps(int n) {
again:
    if(n > 10) { n -= 3; goto again; }
    if(n < 0) goto out;
    n = g(n);
out:
    return n;
}
int main(void) { int local = 3; { int inner = local + 1; local = inner * 2; } { int other = local; local += other; } }
