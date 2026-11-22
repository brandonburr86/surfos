/* scope: which declaration a name means: blocks inside blocks, the separate name spaces of tags,
   members, labels and everything else, static and extern, a tentative definition, a function
   declared before it is defined, and declared inside another. */
#include <stdio.h>

int global = 1;
static int file_static = 2;
int tentative;                                  /* no value yet */
int tentative = 30;                             /* now it has one */
extern int global;                              /* again, the same object */

static int later(int v);                        /* defined at the end */
static int uses_later(void) { return later(10); }

struct name { int name; };                      /* a tag and a member with one spelling */
typedef struct name name_t;

static int shadows(int global) {                /* the argument hides the object */
    global++;
    {
        int global = 100;
        global++;
        {
            extern int global;                  /* the one outside the function again */
            global += 1000;
        }
        return global;
    }
}

static int counter(void) {
    static int count = 10;                      /* this function's own, kept between calls */
    return count++;
}

static int other_counter(void) {
    static int count = 500;                     /* another object with the same name */
    count += 2;
    return count;
}

static int labels(int n) {
    int out = 0, again = 0;                     /* a variable and a label may share a name */
again:
    out += n;
    if(++again < 3) goto again;
    return out;
}

static int enumerators(void) {
    enum { RED = 1, GREEN, BLUE };
    int total = RED + GREEN + BLUE;
    {
        enum { RED = 10 };                      /* hides the outer RED, not GREEN */
        total += RED + GREEN;
    }
    return total + RED;
}

int main(void) {
    struct name name;                           /* and an object: three name spaces */
    name_t other = { 7 };
    int i = 1, sum = 0;
    int later_result;
    int declared_inside(int);                   /* a function declared in a block */

    name.name = 5;
    printf("%d %d %d %d %d\n", global, file_static, tentative, name.name, other.name);
    i = shadows(50);
    printf("%d %d\n", i, global);
    i = 1;

    {
        int i = 2;
        sum += i;
        {
            int i = 3;
            sum += i;
        }
        sum += i;
        for(i = 10; i < 12; i++) sum += i;
        sum += i;
    }
    sum += i;
    printf("%d %d\n", sum, i);

    i = counter();
    i += counter();
    i += other_counter();
    printf("%d %d %d\n", i, counter(), other_counter());

    later_result = uses_later();
    printf("%d %d %d %d\n", labels(4), enumerators(), later_result, declared_inside(20));
    {
        int file_static = 77;                   /* hides the file's until the block ends */
        file_static++;
        printf("%d ", file_static);
    }
    printf("%d\n", file_static);
    return 0;
}

static int later(int v) { return v * 3 + file_static; }
int declared_inside(int v) { return v + tentative; }
