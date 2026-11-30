/* tests/host/ld fixture: liba2.a's only member needed: it sends the linker back into liba1.a */
extern int lib_c(int);
int lib_b_state = 3;

int lib_b(int x) {
    return lib_c(x) * lib_b_state;
}
