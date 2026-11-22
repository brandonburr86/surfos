/* tests/host/ld fixture: liba1.a's first member */
extern int lib_b(int);

int lib_a(int x) {
    return lib_b(x) + 1;
}
