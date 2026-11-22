/* memory: libsurf's malloc(), calloc(), realloc() and free() under this compiler's code, and
   objects of each lifetime: static ones that keep their values, automatic ones made new each
   time, large ones on the stack. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct item { int key; char name[12]; struct item *next; };

static unsigned seed = 12345;
static unsigned draw(void) { seed = seed * 1103515245u + 12345u; return seed >> 16 & 0x7FFF; }

static int counter(void) { static int n; return ++n; }
static int *remembered(int v) { static int kept[4]; static int at; kept[at++ & 3] = v; return kept; }

static int big_frame(int n) {
    int table[20000];                           /* 80 KB of stack */
    int i;
    for(i = 0; i < 20000; i++) table[i] = i ^ n;
    return table[n] + table[19999 - n] + (n > 0 ? big_frame(n - 1) : 0);
}

static int fresh(int set) {
    int local[4] = { 1, 2, 3, 4 };              /* made again at every call */
    int sum = local[0] + local[1] + local[2] + local[3];
    local[set & 3] = 100;
    return sum;
}

static int by_key(const void *a, const void *b) {
    const struct item *x = *(const struct item *const *)a, *y = *(const struct item *const *)b;
    return x->key < y->key ? -1 : x->key > y->key;
}

int main(void) {
    char *blocks[64];
    struct item *head = NULL, *it, **index;
    char *text;
    int *numbers;
    int i, j, n, bad;
    unsigned sum;

    /* many blocks of many sizes, freed out of order: each keeps what was put in it */
    memset(blocks, 0, sizeof(blocks));
    bad = 0;
    for(i = 0; i < 2000; i++) {
        j = (int)(draw() % 64);
        if(blocks[j]) {
            n = (unsigned char)blocks[j][0];
            for(sum = 1; sum < (unsigned)n + 1; sum++) if((unsigned char)blocks[j][sum] != (unsigned char)(n + sum)) bad++;
            free(blocks[j]);
            blocks[j] = NULL;
        }
        else {
            n = (int)(draw() % 200) + 1;
            blocks[j] = malloc((size_t)n + 1);
            if(!blocks[j]) { printf("out of memory\n"); return 1; }
            blocks[j][0] = (char)n;
            for(sum = 1; sum < (unsigned)n + 1; sum++) blocks[j][sum] = (char)(n + sum);
        }
    }
    for(j = 0; j < 64; j++) free(blocks[j]);
    printf("blocks: %d wrong\n", bad);

    /* calloc is zeroed; realloc keeps the old part, growing and shrinking */
    numbers = calloc(1000, sizeof(int));
    for(n = 0, i = 0; i < 1000; i++) n += numbers[i] != 0;
    for(i = 0; i < 1000; i++) numbers[i] = i * 3;
    numbers = realloc(numbers, 5000 * sizeof(int));
    for(i = 1000; i < 5000; i++) numbers[i] = i * 3;
    numbers = realloc(numbers, 2500 * sizeof(int));
    for(sum = 0, i = 0; i < 2500; i++) sum += (unsigned)numbers[i];
    printf("calloc and realloc: %d %u\n", n, sum);
    free(numbers);
    text = realloc(NULL, 8);
    strcpy(text, "grows");
    for(i = 0; i < 6; i++) {
        n = (int)strlen(text);
        text = realloc(text, (size_t)n * 2 + 1);
        memcpy(text + n, text, (size_t)n);
        text[n * 2] = 0;
    }
    printf("a string doubled 6 times: %d %.10s\n", (int)strlen(text), text + 315);
    free(text);
    free(NULL);

    /* a megabyte, every page touched */
    text = malloc(1 << 20);
    for(i = 0; i < 1 << 20; i += 1024) text[i] = (char)(i >> 10);
    for(sum = 0, i = 0; i < 1 << 20; i += 1024) sum += (unsigned char)text[i];
    printf("a megabyte: %u\n", sum);
    free(text);

    /* a list, then an index over it, sorted */
    for(i = 0; i < 50; i++) {
        it = malloc(sizeof(*it));
        it->key = (int)(draw() % 1000) * 64 + i;
        sprintf(it->name, "item%d", i);
        it->next = head;
        head = it;
    }
    index = malloc(50 * sizeof(*index));
    for(n = 0, it = head; it; it = it->next) index[n++] = it;
    qsort(index, (size_t)n, sizeof(*index), by_key);
    for(bad = 0, i = 1; i < n; i++) bad += index[i - 1]->key > index[i]->key;
    printf("list: %d items, %d out of order, first %s, last %s\n", n, bad, index[0]->name, index[n - 1]->name);
    while(head) {
        it = head->next;
        free(head);
        head = it;
    }
    free(index);

    /* lifetimes */
    counter();
    counter();
    numbers = remembered(10);
    remembered(20);
    remembered(30);
    printf("static: %d %d %d %d %d\n", counter(), numbers[0], numbers[1], numbers[2], numbers[3]);
    i = fresh(0);
    j = fresh(1);
    printf("automatic: %d %d %d\n", i, j, fresh(2));
    printf("a deep stack: %d\n", big_frame(20));
    return 0;
}
