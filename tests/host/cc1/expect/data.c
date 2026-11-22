/* kept expectation: objects with static storage */
struct item { char tag; short n; int v; const char *name; double d; };
int zero;
int one = 1;
static int hidden = -2;
static int quiet;
const int fixed = 42;
char text[] = "text";
char padded[10] = "pad";
const char *names[] = { "a", "bc", 0 };
unsigned char bytes[] = { 1, 2, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9 };
short shorts[4] = { -1, 2 };
long long wide = 0x1122334455667788LL;
float f = 1.5f;
double d = -0.1;
long double ld = 2.5L;
int sparse[20] = { [3] = 3, [17] = 17 };
struct item items[] = { { 'a', 1, 2, "first", 0.5 }, { .name = "second", .v = 7 } };
int *ptr = &sparse[3];
char *mid = text + 2;
int (*fn)(void);
extern int outside;
int *far = &outside;
static struct item *last = &items[1];
struct item *get(void) { static int calls; static int start = 5; calls += start; return calls ? last : 0; }
int use(void) { return hidden + quiet + zero; }
