/* tests/host/ld fixture: liba1.a's second member, taken only once liba2.a has been read */
static int memo[16];

int lib_c(int x) {
    memo[x & 15]++;
    return memo[x & 15] + x;
}
