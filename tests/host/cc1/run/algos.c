/* cc1 oracle: small programs of the usual kinds, each printing a checksum of what it worked out */
int printf(const char *fmt, ...);
void *malloc(unsigned n);
void free(void *p);
void qsort(void *base, unsigned n, unsigned size, int (*cmp)(const void *, const void *));
void *memcpy(void *d, const void *s, unsigned n);
int strcmp(const char *a, const char *b);
unsigned strlen(const char *s);
double sin(double x);

typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long long u64;

static u32 crc_table[256];

static void crc_init(void) {
    u32 i, j, c;

    for(i = 0; i < 256; i++) {
        c = i;
        for(j = 0; j < 8; j++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1;
        crc_table[i] = c;
    }
}

static u32 crc32(const u8 *p, unsigned n) {
    u32 c = 0xffffffffu;

    while(n--) c = crc_table[(c ^ *p++) & 0xff] ^ (c >> 8);
    return ~c;
}

static u64 xorshift(u64 *s) {
    u64 x = *s;

    x ^= x << 13; x ^= x >> 7; x ^= x << 17;
    return *s = x;
}

static u64 fnv(const char *s) {
    u64 h = 14695981039346656037ULL;

    for(; *s; s++) h = (h ^ (u8)*s) * 1099511628211ULL;
    return h;
}

struct rec { char name[12]; int key; double weight; };

static int by_key(const void *a, const void *b) {
    const struct rec *x = a, *y = b;

    return x->key < y->key ? -1 : x->key > y->key;
}

static int by_name(const void *a, const void *b) { return strcmp(((const struct rec *)a)->name, ((const struct rec *)b)->name); }

static void quick(int *a, int lo, int hi) {
    int i = lo, j = hi, pivot = a[(lo + hi) / 2], t;

    while(i <= j) {
        while(a[i] < pivot) i++;
        while(a[j] > pivot) j--;
        if(i <= j) { t = a[i]; a[i] = a[j]; a[j] = t; i++; j--; }
    }
    if(lo < j) quick(a, lo, j);
    if(i < hi) quick(a, i, hi);
}

static int search(const int *a, int n, int key) {
    int lo = 0, hi = n - 1, mid;

    while(lo <= hi) {
        mid = lo + (hi - lo) / 2;
        if(a[mid] == key) return mid;
        if(a[mid] < key) lo = mid + 1; else hi = mid - 1;
    }
    return -1;
}

struct node { int v; struct node *left, *right; };

static struct node *insert(struct node *t, int v) {
    if(!t) {
        t = malloc(sizeof(*t));
        t->v = v;
        t->left = t->right = 0;
    }
    else if(v < t->v) t->left = insert(t->left, v);
    else t->right = insert(t->right, v);
    return t;
}

static int depth(const struct node *t) {
    int l, r;

    if(!t) return 0;
    l = depth(t->left);
    r = depth(t->right);
    return 1 + (l > r ? l : r);
}

static long long walk(struct node *t, int level) {
    long long s;

    if(!t) return 0;
    s = walk(t->left, level + 1) + (long long)t->v * level + walk(t->right, level + 1);
    free(t);
    return s;
}

static void matmul(double a[4][4], double b[4][4], double out[4][4]) {
    int i, j, k;

    for(i = 0; i < 4; i++)
        for(j = 0; j < 4; j++) {
            out[i][j] = 0;
            for(k = 0; k < 4; k++) out[i][j] += a[i][k] * b[k][j];
        }
}

/* a number of many digits: n! in base 10000 */
static int factorial(int n, char *out) {
    static unsigned short d[400];
    int len = 1, i, j, carry, pos = 0;

    d[0] = 1;
    for(i = 2; i <= n; i++) {
        carry = 0;
        for(j = 0; j < len; j++) {
            carry += d[j] * i;
            d[j] = carry % 10000;
            carry /= 10000;
        }
        while(carry) { d[len++] = carry % 10000; carry /= 10000; }
    }
    for(j = len - 1; j >= 0; j--) {
        int v = d[j], k, div = 1000;

        for(k = 0; k < 4; k++, div /= 10) {
            if(j == len - 1 && !pos && v / div == 0 && k < 3) continue;
            out[pos++] = '0' + v / div % 10;
        }
    }
    out[pos] = 0;
    return pos;
}

/* a state machine over text: words, numbers and the rest */
static void count(const char *s, int *words, int *numbers, int *other) {
    enum { OUT, WORD, NUM } state = OUT;

    *words = *numbers = *other = 0;
    for(; *s; s++) {
        int c = *s;

        switch(state) {
        case OUT:
            if((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) { state = WORD; ++*words; }
            else if(c >= '0' && c <= '9') { state = NUM; ++*numbers; }
            else if(c != ' ') ++*other;
            break;
        case WORD:
            if(c == ' ') state = OUT;
            else if(!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) { state = OUT; ++*other; }
            break;
        case NUM:
            if(c < '0' || c > '9') { state = OUT; if(c != ' ') ++*other; }
            break;
        }
    }
}

static double integrate(double (*f)(double), double a, double b, int n) {
    double h = (b - a) / n, s = (f(a) + f(b)) / 2;
    int i;

    for(i = 1; i < n; i++) s += f(a + i * h);
    return s * h;
}

int main(void) {
    static const char text[] = "The quick brown fox jumps over 13 lazy dogs, 7 times; 42!";
    static u8 sieve[2000];
    int a[200], i, j, n, words, numbers, other;
    struct rec recs[8];
    struct node *tree = 0;
    double ma[4][4], mb[4][4], mc[4][4], tr = 0;
    u64 seed = 88172645463325252ULL, sum = 0;
    char digits[1700];

    crc_init();
    printf("%08x %08x\n", crc32((const u8 *)text, sizeof(text) - 1), crc32((const u8 *)"", 0));
    printf("%016llx %016llx\n", fnv(text), fnv(""));
    for(i = 0; i < 1000; i++) sum += xorshift(&seed) >> (i % 40);
    printf("%016llx %016llx\n", seed, sum);

    for(i = 0; i < 200; i++) a[i] = (int)(xorshift(&seed) % 2001) - 1000;
    quick(a, 0, 199);
    for(i = 1, n = 0; i < 200; i++) n += a[i - 1] <= a[i];
    printf("%d %d %d %d %d\n", n, a[0], a[199], search(a, 200, a[77]) >= 0, search(a, 200, 5000));

    for(i = 0; i < 8; i++) {
        for(j = 0; j < 5; j++) recs[i].name[j] = 'a' + (char)(xorshift(&seed) % 26);
        recs[i].name[5] = 0;
        recs[i].key = (int)(xorshift(&seed) % 100);
        recs[i].weight = recs[i].key / 8.0;
    }
    qsort(recs, 8, sizeof(recs[0]), by_key);
    for(i = 0; i < 8; i++) printf("%d:%s:%g ", recs[i].key, recs[i].name, recs[i].weight);
    qsort(recs, 8, sizeof(recs[0]), by_name);
    printf("\n%s %s\n", recs[0].name, recs[7].name);

    for(i = 0; i < 500; i++) tree = insert(tree, (int)(xorshift(&seed) % 100000));
    printf("%d ", depth(tree));
    printf("%lld\n", walk(tree, 1));

    for(i = 2, n = 0; i < 2000; i++) {
        if(sieve[i]) continue;
        n++;
        for(j = i * 2; j < 2000; j += i) sieve[j] = 1;
    }
    printf("%d\n", n);

    for(i = 0; i < 4; i++)
        for(j = 0; j < 4; j++) { ma[i][j] = i + j * 0.5; mb[i][j] = (i == j) * 2.0 + 0.25 * (i - j); }
    matmul(ma, mb, mc);
    for(i = 0; i < 4; i++) tr += mc[i][i];
    printf("%g %g %g\n", tr, mc[3][0], mc[0][3]);

    n = factorial(120, digits);
    printf("%d %.20s...%s\n", n, digits, digits + n - 10);
    count(text, &words, &numbers, &other);
    printf("%d %d %d\n", words, numbers, other);
    printf("%.10f\n", integrate(sin, 0, 3.14159265358979323846, 1000));
    return 0;
}
