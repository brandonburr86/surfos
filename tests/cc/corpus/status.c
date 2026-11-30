/* status: how a program ends: exit() from inside a call runs the functions atexit() was given, the
   last first, writes out what stdout still holds, and its argument is the program's status. */
#include <stdio.h>
#include <stdlib.h>

static void first(void) { printf("first registered, last run\n"); }
static void second(void) { printf("second registered"); printf(", run before it\n"); }

static void leave(int depth) {
    if(depth == 0) {
        printf("leaving with 3: this line has no newline of its own, ");
        exit(3);
    }
    leave(depth - 1);
    printf("never\n");
}

int main(void) {
    atexit(first);
    atexit(second);
    printf("main runs\n");
    leave(5);
    return 1;
}
