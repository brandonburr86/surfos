/* tests/host/ld fixture: a member of liba1.a and of liba2.a that nothing asks for */
int lib_unused_value = 9;

int lib_unused(void) {
    return lib_unused_value;
}
