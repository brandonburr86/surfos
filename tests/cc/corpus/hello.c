/* hello: the smallest program there is. main's arguments, printf, puts, the exit status. */
#include <stdio.h>

int main(int argc, char **argv) {
    printf("hello, %s\n", "world");
    puts(argc == 1 && argv[0] != NULL && argv[1] == NULL ? "no arguments" : "arguments?");
    return 0;
}
