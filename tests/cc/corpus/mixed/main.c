/* mixed: the toolchain's code and GCC's in one program, calling each other across the i386's calling convention
   with every kind of argument and result: each integer size, float, double and long double, long long,
   pointers, structures from one byte to a hundred (as arguments, and as results in the room the caller gives),
   bit-fields in structures passed and returned, variable argument lists written on one side and read on the
   other (a va_list handed across too), pointers to functions.

   This file is compiled by the tools under test and other.gcc.c always by GCC (the harness sees to that:
   tests/cc/README). Both hold the same functions (side.h), under the names tc_... here and gcc_... there, and
   each calls all of the other's. So every call crosses the line, in both directions, and the two halves of the
   output must say the same. A compiler that agrees with itself and not with GCC, on where a double comes back
   say, passes every other test and fails this one. */
#define MINE(name) tc_##name
#define OTHER(name) gcc_##name
#define CHECK_NAME tc_checks_gcc
#define WHO "to gcc"
#include "side.h"

int main(void) {
    tc_checks_gcc();
    gcc_checks_tc();
    return 0;
}
