/* tests/host/ld fixture: the first object of the program "multi". Everything a linker has to get right for C:
   calls between objects and into two libraries that need each other, data that points at data, a table of
   jumps, strings, floating constants, zeroed arrays with an alignment, a static name another object has too,
   a weak function a strong one replaces, a function nothing calls. */
extern int lib_a(int);                  /* liba1.a; it needs lib_b of liba2.a, which needs lib_c of liba1.a */
extern int weak_default(void);          /* weak in m_util.c, strong in m_strong.c */
extern int util_sum(const int *v, int n);
extern const char *util_name(int k);
extern int util_counter;

int table[8] = { 1, 2, 3 };
int *table_end = &table[8];
double scale = 2.5;
static int zeroes[100];
static char big[4096] __attribute__((aligned(64)));

static int helper(int x) {
    return x * 3 + 1;
}

int pick(int k) {
    switch(k) {
    case 0: return 10;
    case 1: return 22;
    case 2: return 31;
    case 3: return 47;
    case 4: return 59;
    case 5: return 61;
    case 6: return 73;
    default: return -1;
    }
}

int never_called(int x) {
    return pick(x) + 99;
}

double half(double x) {
    return x * 0.5 + scale;
}

int main(int argc, char **argv) {
    const char *s = util_name(argc);
    int n = util_sum(table, 8) + helper(argc) + pick(argc) + lib_a(argc) + weak_default();

    zeroes[argc & 63] = n;
    big[argc & 4095] = s[0];
    util_counter += (int)half((double)n);
    return zeroes[1] + big[2] + util_counter + (argv != 0) + (table_end - table);
}
