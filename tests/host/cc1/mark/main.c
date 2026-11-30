/* cc1 oracle: messages must name the file and line the markers say, not the preprocessed text's */
#include "inc.h"
#define BAD(x) ((x) +)
int printf(const char *fmt, ...);

int main(void) {
    struct pair p = { 1, 2 };
    int *q = p.a;

    return BAD(p.b) + twice(*q);
}
