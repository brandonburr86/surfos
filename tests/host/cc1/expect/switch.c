/* kept expectation: a switch as a table, as a chain, and on 64 bits */
int dense(int n) {
    switch(n) {
    case 0: return 10;
    case 1: return 11;
    case 2: return 12;
    case 3: return 13;
    case 5: return 15;
    case 6: return 16;
    default: return -1;
    }
}
int sparse(int n) {
    switch(n) {
    case -100: return 1;
    case 7: return 2;
    case 1000000: return 3;
    }
    return 0;
}
int offset(unsigned n) {
    int r = 0;

    switch(n) {
    case 100: r++;
    case 101: r++;
    case 102: r++;
    case 103: r++; break;
    case 104: r += 10;
    }
    return r;
}
int wide(long long n) {
    switch(n) {
    case 1: return 1;
    case 0x100000000LL: return 2;
    default: return 0;
    }
}
int chars(char c) {
    switch(c) {
    case 'a': case 'e': case 'i': case 'o': case 'u': return 1;
    case ' ': return 2;
    }
    return 0;
}
