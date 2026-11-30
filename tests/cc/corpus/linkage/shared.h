/* shared.h: what main.c and other.c know of each other */
#ifndef SHARED_H
#define SHARED_H

struct vec { int x, y; };
struct record { char tag; long long big; double real; char text[10]; };
enum level { LOW, MID, HIGH };

extern int shared_count;                /* defined in other.c, with a value */
extern int shared_zero;                 /* defined in main.c, without one */
extern const char *const level_names[];
extern int table[];                     /* its size is other.c's to know */
extern struct vec origin;
extern int (*const operations[2])(int, int);

int table_size(void);
int bump(void);
struct vec vec_add(struct vec a, struct vec b);
struct record make_record(int n);
long long record_sum(struct record r, int extra);
double halve(double d);
long long widen(int v);
int call_back(int (*fn)(int), int v);
int total(int count, ...);
const char *name_of(enum level l);
int private_value(void);
int *counter_address(void);

static inline int twice(int v) { return v * 2; }

#endif
