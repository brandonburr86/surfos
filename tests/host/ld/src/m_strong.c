/* tests/host/ld fixture: the strong definition that replaces m_util.c's weak one. Built as the toolchain's own
   compiler will build: no section per function, so everything is in .text, .data, .bss and .rodata. */
int strong_data = 5;
int strong_zero;
const int strong_table[4] = { 4, 3, 2, 1 };

int weak_default(void) {
    return strong_data + strong_zero + strong_table[2];
}

int strong_unused(void) {
    return 3;
}
