/* kept expectation: bit-fields in packed structures, where GCC puts them: through one to five bytes */
struct K5 { char a : 5; char b : 5; char c : 5; int t; } __attribute__((packed));
struct K30 { char a : 3; int b : 30; int t; } __attribute__((packed));
struct K20 { int a : 20; } __attribute__((packed));
struct KZ { char a : 3; int : 0; unsigned b : 3; short : 0; char c; } __attribute__((packed));
struct K5 k5 = { 0, -1, 0, 0 };
struct K30 k30 = { 0, -1, 0 };
struct K20 k20 = { -2 };
struct KZ kz = { 1, 2, 3 };
int sizes[] = { sizeof(struct K5), sizeof(struct K30), sizeof(struct K20), sizeof(struct KZ) };
int read(struct K5 *p, struct K30 *q, struct K20 *r) { return p->b + p->c + q->b + r->a; }
void write(struct K5 *p, struct K30 *q, struct K20 *r, int v) { p->b = v; q->b = v; r->a = v; }
int change(struct K30 *q, struct K20 *r) { q->b += 3; r->a--; return q->b++ + (r->a = 7); }
/* packed and aligned on one member, aligned on a typedef: obeyed as GCC obeys them */
typedef int T8 __attribute__((aligned(8)));
struct MA { char c; int x __attribute__((packed)); };
struct MB { char c; int y __attribute__((aligned(8))); };
struct MC { char c; __attribute__((packed, aligned(2))) int z; char d; };
struct MD { char c; T8 t; int f : 20 __attribute__((packed)); char e; };
struct MA ma = { 1, 2 };
struct MB mb = { 1, 2 };
struct MC mc = { 1, 2, 3 };
struct MD md = { 1, 2, -3, 4 };
T8 t8 = 8;
int msizes[] = { sizeof(struct MA), sizeof(struct MB), sizeof(struct MC), sizeof(struct MD), sizeof(T8) };
int members(struct MA *a, struct MB *b, struct MD *d) { T8 local = a->x; d->f = b->y; return local + d->t + d->f; }
