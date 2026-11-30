/* mixed's other half: GCC's, whatever compiles main.c. See there. */
#define MINE(name) gcc_##name
#define OTHER(name) tc_##name
#define CHECK_NAME gcc_checks_tc
#define WHO "from gcc"
#include "side.h"
