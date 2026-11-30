/* counter.h: no guard. Each inclusion counts one more. */
#ifndef COUNTER_VALUE
#define COUNTER_VALUE 1
#elif COUNTER_VALUE == 1
#undef COUNTER_VALUE
#define COUNTER_VALUE 2
#endif
