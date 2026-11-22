/* tests/host/ld fixture: the second object of "multi" */
int util_counter;
int util_unused_array[32];

static const char *const names[] = { "zero", "one", "two", "three", "one" };

static int helper(int x) {              /* m_main.c has a static helper too */
    return x + 7;
}

int __attribute__((weak)) weak_default(void) {
    return 1;
}

int util_sum(const int *v, int n) {
    int i, t = 0;

    for(i = 0; i < n; i++) t += v[i];
    return t + helper(n);
}

const char *util_name(int k) {
    return names[k % 5];
}

const char *util_unused(void) {
    return "a string only a function nothing calls has";
}
