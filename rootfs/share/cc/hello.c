/* hello.c: a first program to build on SurfOS itself.

       cc hello.c -o hello
       ./hello

   /initrd cannot be written: copy this folder to a disk first (cp -r /initrd/share/cc /hda1/cc)
   and build in the copy, or name an output file on a disk (cc /initrd/share/cc/hello.c -o
   /hda1/hello). make builds it too, from the Makefile beside this file. */
#include <stdio.h>

int main(int argc, char **argv) {
    int i;

    printf("Hello from a program built on SurfOS.\n");
    for(i = 1; i < argc; i++) printf("  argument %d: %s\n", i, argv[i]);
    return 0;
}
