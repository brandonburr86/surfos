/* initialisers: for objects that live as long as the program (laid down in the data by the
   compiler, addresses and all) and for automatic ones (made when the block is entered): braces
   left out and put in, designators, strings, the rest zero, sizes taken from the initialiser,
   compound literals. */
#include <stdio.h>
#include <string.h>

struct pt { int x, y; };
struct rec { char name[8]; struct pt at; int tags[3]; double weight; const char *note; };
union val { int i; double d; char text[8]; };
enum { ONE = 1, FIVE = 5, SIZE = FIVE * 2 + ONE };

static int twice(int v) { return v * 2; }
static int thrice(int v) { return v * 3; }

/* static storage: constant expressions only */
static int counted[] = { 1, 2, 3, 4, 5 };
static int partial[8] = { 1, 2 };
static int sparse[SIZE] = { [2] = 20, [7] = 70, 71, [0] = 5 };
static char word[] = "word";
static char exact[4] = "abcd";                  /* no room for the 0, and none is stored */
static char roomy[8] = "ab";
static char braced[] = { "braced" };
static const char *names[] = { "zero", "one", "two" };
static struct pt origin;
static struct pt corner = { 3, 4 };
static struct pt named = { .y = 9, .x = 8 };
static struct rec recs[] = {
    { "first", { 1, 2 }, { 7, 8, 9 }, 1.5, "braces everywhere" },
    { "second", 3, 4, 10, 11, 12, 2.5, "braces left out" },
    { .at.y = 6, .name = "third", .tags[1] = 5, .note = "designators" },
    { "fourth" }
};
static union val v1 = { 77 };
static union val v2 = { .d = 2.5 };
static union val v3 = { .text = "seven" };
static int grid[3][4] = { { 1, 2, 3, 4 }, { 5 }, 9, 10 };
static int grid2[][2] = { 1, 2, 3, 4, 5 };
static int *into = &counted[3];
static int *end = counted + sizeof(counted) / sizeof(counted[0]);
static const char *tail = "a longer string" + 9;
static char *aim = &word[1];
static struct pt *where = &recs[1].at;
static int (*ops[])(int) = { twice, thrice, 0 };
static long long big = 0x123456789ABCDEFll;
static unsigned long long ubig = -1;
static double halves[] = { 0.5, -0.25, 1e3, 3 };
static float single = 0.1f;
static short negative = -32768;
static unsigned char bytes[] = { 'a', '\n', '\\', '\'', '\x7f', '\101', 255, 0 };
static int folded = (FIVE << 3 | 1) + sizeof(struct pt) * 2 - (3 > 2) + (0 ? 100 : 7) + ('b' - 'a');
static struct pt *literal = &(struct pt){ 11, 22 };
static int zeros[5];
static struct { int a; char b; struct pt c[2]; } anonymous = { 1, 'b', { { 2, 3 }, { 4, 5 } } };

static int next_id(void) {
    static int id = 100;                        /* once, before the program starts */
    return id++;
}

int main(void) {
    int i, j, sum;

    printf("%d %d %d\n", (int)(sizeof(counted) / sizeof(counted[0])), partial[1], partial[7]);
    for(i = 0; i < SIZE; i++) printf("%d ", sparse[i]);
    printf("\n%s %d %d %.4s %d %s %d %s %d\n", word, (int)sizeof(word), (int)sizeof(exact), exact, (int)sizeof(roomy), roomy,
           roomy[7], braced, (int)sizeof(braced));
    printf("%s %s %s\n", names[0], names[1], names[2]);
    printf("%d %d %d %d %d %d\n", origin.x, origin.y, corner.x, corner.y, named.x, named.y);
    for(i = 0; i < 4; i++)
        printf("%s (%d,%d) %d %d %d %g %s\n", recs[i].name, recs[i].at.x, recs[i].at.y, recs[i].tags[0], recs[i].tags[1],
               recs[i].tags[2], recs[i].weight, recs[i].note ? recs[i].note : "(none)");
    printf("%d %g %s\n", v1.i, v2.d, v3.text);
    for(i = 0; i < 3; i++) {
        for(j = 0; j < 4; j++) printf("%d ", grid[i][j]);
        printf("| ");
    }
    printf("%d %d\n", (int)(sizeof(grid2) / sizeof(grid2[0])), grid2[2][1]);
    printf("%d %d %s %c %d\n", *into, (int)(end - counted), tail, *aim, where->y);
    printf("%d %d %d\n", ops[0](21), ops[1](21), ops[2] == 0);
    printf("%llx %llu %g %g %g %g %g %d\n", big, ubig, halves[0], halves[1], halves[2], halves[3], (double)single, negative);
    for(i = 0; i < (int)sizeof(bytes); i++) printf("%d ", bytes[i]);
    printf("\n%d %d %d %d\n", folded, literal->x, literal->y, zeros[4]);
    printf("%d %c %d %d\n", anonymous.a, anonymous.b, anonymous.c[0].y, anonymous.c[1].x);
    i = next_id();
    j = next_id();
    printf("%d %d %d\n", i, j, next_id());

    /* automatic storage: any expression, worked out each time the block is entered */
    for(i = 1; i <= 2; i++) {
        int a[5] = { i, i * 2 };
        int b[] = { twice(i), thrice(i), a[1] + 1 };
        char text[16] = "auto";
        char filled[4] = "";
        struct pt p = { i, -i };
        struct pt q = p;
        struct pt d = { .y = twice(i) };
        struct rec r = { "local", { i, i }, { [1] = i }, i * 0.5 };
        union val u = { .d = i };
        int m[2][2] = { { i }, { 0, i } };
        struct pt *lit = &(struct pt){ i * 100, i * 200 };
        int *nums = (int[]){ i, i + 1, i + 2 };

        sum = 0;
        for(j = 0; j < 5; j++) sum += a[j];
        printf("%d %d %d %d %d %s %d %d\n", sum, (int)(sizeof(b) / sizeof(b[0])), b[0], b[1], b[2], text, text[15], filled[3]);
        printf("%d %d %d %d %d %d\n", p.x, p.y, q.y, d.x, d.y, (int)strlen(r.name));
        printf("%d %d %d %d %g %s %g\n", r.at.x, r.tags[0], r.tags[1], r.tags[2], r.weight, r.note ? "note" : "no note", u.d);
        printf("%d %d %d %d %d %d %d\n", m[0][0], m[0][1], m[1][0], m[1][1], lit->x + lit->y, nums[2],
               ((struct pt){ .x = i, .y = 5 }).y);
        lit->x = 0;
        text[0] = 'A';
    }
    {
        /* a string that holds a 0, strings joined, a wider element */
        char holds[] = "ab\0cd";
        char joined[] = "one" " " "two";
        short wide[] = { 'a', 'b' };
        int scalar = { 5 };
        printf("%d %d %s %d %d %d\n", (int)sizeof(holds), (int)strlen(holds), joined, (int)sizeof(joined), (int)sizeof(wide), scalar);
    }
    return 0;
}
