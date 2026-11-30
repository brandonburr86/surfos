/* pointers: arithmetic in units of what is pointed at, differences, comparisons, arrays and
   pointers to them, pointers to pointers, the increment forms, void *, strings as arrays,
   a linked list in malloc()'s memory. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

struct node { int value; struct node *next; };
struct rec { char tag; double d; short s; };

static void swap(int *a, int *b) { int t = *a; *a = *b; *b = t; }
static int sum(const int *v, int n) { int s = 0; while(n-- > 0) s += *v++; return s; }
static int sum2(int v[][3], int rows) { int s = 0, i, j; for(i = 0; i < rows; i++) for(j = 0; j < 3; j++) s += v[i][j]; return s; }
static void set(int **where, int *to) { *where = to; }
static size_t length(const char *s) { const char *p = s; while(*p) p++; return (size_t)(p - s); }
static void reverse(char *s) { char *e = s + length(s); while(s < --e) { char t = *s; *s++ = *e; *e = t; } }

static struct node *push(struct node *head, int value) {
    struct node *n = malloc(sizeof(*n));
    n->value = value;
    n->next = head;
    return n;
}

static struct node *reversed(struct node *head) {
    struct node *out = NULL;
    while(head) {
        struct node *next = head->next;
        head->next = out;
        out = head;
        head = next;
    }
    return out;
}

int main(void) {
    int a[10], *p, *q, **pp, i, x = 1, y = 2;
    int grid[4][3], (*row)[3];
    struct rec recs[5], *r;
    char text[] = "pointers";
    char *words[] = { "alpha", "beta", "gamma", NULL }, **w;
    void *v;
    long long wide[4];
    struct node *list = NULL, *n;
    ptrdiff_t diff;

    for(i = 0; i < 10; i++) a[i] = i * i;
    p = a;
    q = &a[7];
    diff = q - p;
    printf("%d %d %d %d %d\n", (int)diff, (int)(p - q), *(p + 3), *(q - 2), p[9]);
    printf("%d %d %d %d\n", 3[a], *(a + 4), (int)(&a[10] - &a[0]), (int)((char *)q - (char *)p));
    printf("%d %d %d %d %d %d\n", p < q, p > q, p == a, q != a + 7, p <= p, &a[9] >= q);

    /* the four ways to step */
    p = a + 2;
    i = *p++;
    printf("%d %d", i, *p);
    i = *++p;
    printf(" %d %d", i, *p);
    i = (*p)++;
    printf(" %d %d", i, *p);
    i = ++*p;
    printf(" %d %d", i, *p);
    i = *p--;
    printf(" %d %d", i, *p);
    i = *--p;
    printf(" %d %d\n", i, *p);
    p += 5;
    p -= 2;
    printf("%d %d\n", *p, (int)(p - a));
    q = p - 1;
    q[1] = -1;
    q[-1] = -2;
    printf("%d %d %d\n", a[4], a[5], a[6]);

    swap(&x, &y);
    swap(&a[0], &a[9]);
    printf("%d %d %d %d %d\n", x, y, a[0], a[9], sum(a + 1, 3));

    /* arrays of arrays: a row is three ints */
    for(i = 0; i < 12; i++) grid[i / 3][i % 3] = i + 1;
    row = grid;
    row++;
    printf("%d %d %d %d %d\n", (*row)[0], row[1][2], *(*(grid + 3) + 1), (int)(row - grid), (int)sizeof(*row));
    printf("%d %d %d\n", sum2(grid, 4), sum2(grid + 2, 2), (int)((char *)(grid + 1) - (char *)grid));
    p = &grid[1][0];
    printf("%d %d\n", p[2], *(p + 1));

    /* structures: the step is the structure's size */
    for(i = 0; i < 5; i++) { recs[i].tag = (char)('a' + i); recs[i].d = i * 1.5; recs[i].s = (short)(i * 100); }
    r = recs + 1;
    r++;
    printf("%c %g %d %c %d %d\n", r->tag, r->d, (r + 2)->s, r[-2].tag, (int)(r - recs), (int)((char *)(r + 1) - (char *)r));
    printf("%c %g\n", (*r).tag, (&recs[4])->d);

    /* pointers to pointers */
    pp = &p;
    set(pp, &a[3]);
    **pp = 333;
    set(&q, *pp);
    printf("%d %d %d\n", a[3], p == q, *pp == &a[3]);
    for(w = words; *w; w++) printf("%s:%c:%d ", *w, **w, (int)length(*w));
    w = words;
    printf("%c %c", *(*(w + 1) + 1), w[2][4]);
    printf(" %s\n", *++w + 2);

    /* void *: any object's address, no arithmetic, back by conversion */
    v = &a[5];
    q = v;
    v = text;
    printf("%d %c %d\n", *q, *(char *)v, v == (void *)text);
    wide[0] = 1;
    wide[1] = 0x1122334455667788ll;
    v = wide;
    printf("%x %x %d\n", ((unsigned char *)v)[8], ((unsigned char *)v)[15], (int)((char *)&wide[1] - (char *)v));
    memset(wide, 0, sizeof(wide));

    /* a string is an array of char */
    reverse(text);
    printf("%s %d %c %c\n", text, (int)length(text), "literal"[2], *("abc" + 1));
    printf("%d %d\n", (int)sizeof(text), (int)sizeof("12345"));
    {
        const char *s = "one,two,,three";
        const char *comma;
        int fields = 0;
        while((comma = strchr(s, ',')) != NULL) {
            printf("[%.*s]", (int)(comma - s), s);
            s = comma + 1;
            fields++;
        }
        printf("[%s] %d\n", s, fields + 1);
    }

    /* a null pointer is false and equals 0 */
    p = NULL;
    printf("%d %d %d %d\n", p == 0, !p, p ? 1 : 0, (void *)0 == NULL);

    for(i = 1; i <= 5; i++) list = push(list, i * 11);
    for(n = list; n; n = n->next) printf("%d ", n->value);
    list = reversed(list);
    for(n = list; n; n = n->next) printf("%d ", n->value);
    printf("%d\n", list->next->next->value);
    while(list) {
        n = list->next;
        free(list);
        list = n;
    }
    return 0;
}
