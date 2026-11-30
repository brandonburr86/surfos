/* kept expectation: bit-fields */
struct flags { unsigned a : 3; int b : 5; unsigned c : 12; unsigned d : 1; char e; short f : 9; };
struct flags init = { 5, -3, 3000, 1, 'e', -100 };
int read(struct flags *p) { return p->a + p->b + p->c + p->d + p->f; }
void write(struct flags *p, int v) { p->a = v; p->b = v; p->c = v; p->d = v; p->f = v; }
void change(struct flags *p) { p->a++; p->b -= 3; p->c <<= 1; --p->f; p->d ^= 1; }
int value(struct flags *p, int v) { return (p->b = v) + (p->c += v) + p->a++; }
int local(void) { struct flags f = { 1, 2, 3, 0, 'x', 4 }; f.c = f.a + f.b; return f.c; }
int promoted(struct flags *p) { return ((p->c = 3) - 10 < 0) + ((p->c++) - 10 < 0) + ((0, p->c) - 10 < 0); }
