// c99: what C99 added to C89 that SurfOS's programs use. This comment is one of them.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct packet { int length; char data[]; };     // a flexible array member
struct opts { int width, height; const char *title; _Bool border; };

static inline int clamp(int v, int low, int high) { return v < low ? low : v > high ? high : v; }
static const char *who(void) { return __func__; }
static int area(struct opts o) { return o.width * o.height + (o.border ? 1 : 0); }
static int sum(const int *v, int n) { int s = 0; for(int i = 0; i < n; i++) s += v[i]; return s; }
static void copy(char *restrict to, const char *restrict from, int n) { while(n-- > 0) *to++ = *from++; }

#define LOG(...) printf(__VA_ARGS__)
#define CALL(fn, ...) fn(__VA_ARGS__)

enum kinds { FIRST, SECOND, LAST, };            // a comma after the last

int main(void) {
    printf("%s %s\n", __func__, who());

    int late = 5;                               // a declaration after a statement
    late++;
    long long wide = 1LL << 40;
    unsigned long long uwide = 18446744073709551615ULL;
    _Bool flag = late;
    _Bool none = 0.0;
    printf("%d %lld %llu %d %d %d\n", late, wide, uwide, flag, none, flag + flag);

    int i = 100;
    for(int i = 0; i < 3; i++) late += i;       // its own i, gone after the loop
    for(int j = 0, k = 10; j < k; j += 4, k--) late += 1000;
    printf("%d %d\n", i, late);

    // compound literals: unnamed objects, as arguments and as places to point at
    printf("%d %d\n", area((struct opts){ 3, 4, "box", 1 }), area((struct opts){ .height = 5, .width = 2 }));
    printf("%d %d\n", sum((int[]){ 1, 2, 3, 4 }, 4), sum((const int[3]){ 7 }, 3));
    int *cell = &(int){ 41 };
    ++*cell;
    struct opts *o = &(struct opts){ .title = "pointed at" };
    printf("%d %s %d\n", *cell, o->title, o->width);

    // designators
    int marks[6] = { [1] = 10, [4] = 40, 50 };
    struct opts named = { .title = "named", .width = 7 };
    printf("%d %d %d %d %s %d %d\n", marks[0], marks[1], marks[4], marks[5], named.title, named.width, named.border);

    // a flexible array member: the structure's size leaves it out
    struct packet *p = malloc(sizeof(*p) + 12);
    p->length = 12;
    copy(p->data, "flexible ok", 12);
    printf("%d %s %d\n", (int)sizeof(struct packet), p->data, p->length);
    free(p);

    LOG("%d %s\n", 1, "variadic macro");
    LOG("no arguments but the format\n");
    printf("%d %d\n", CALL(clamp, 50, 0, 10), CALL(clamp, -5, 0, 10));

    // constants: hexadecimal floating point, long long suffixes
    double hex = 0x1.8p3, tiny = 0x1p-2;
    printf("%g %g %d %d\n", hex, tiny, (int)sizeof(1LL), (int)sizeof(0xFFFFFFFFFF));
    printf("%d %d %d\n", FIRST, LAST, (int)sizeof(_Bool));

    char buf[8];
    int would = snprintf(buf, sizeof(buf), "%s", "snprintf cuts");
    printf("%s %d\n", buf, would);

    if(late > 0) {
        int inner = late;
        late = 0;
        int after = inner + 1;                  // and again inside a block
        printf("%d %d\n", inner, after);
    }
    // main may end without a return: its status is 0
}
