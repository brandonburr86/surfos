/* blockobj: an object declared extern again inside a block, the third review's second and third items.

   "extern int a[];" in a block, with "extern int a[4];" in sight (in an enclosing block, in the same block or
   at file scope), declares a with the composite type: its size stays known. An extern declaration may be
   repeated in one block; only what has no linkage is declared once there (C99 6.7p3). A file's static object
   is the one an extern declaration in a block names. */
int printf(const char *fmt, ...);
int f(void) { extern int a[4]; { extern int a[]; return (int)sizeof a; } }
int a[4] = { 1, 2, 3, 4 };
int g(void) { extern int a[]; { extern int a[]; { extern int a[4]; } } return a[2]; }
int h(void) { extern int b[]; extern int b[3]; extern int b[]; return (int)sizeof b + b[1]; }
int b[3] = { 5, 6, 7 };
int twice(void) { extern int x; extern int x; return x; }
int x = 9;
static int s = 11;
int stat(void) { extern int s; { extern int s; return s; } }
int deep(void) { extern char c[2][3]; { extern char c[][3]; { extern char c[][3]; return (int)sizeof c + (int)sizeof c[0]; } } }
char c[2][3];
int main(void) { printf("%d %d %d %d %d %d\n", f(), g(), h(), twice(), stat(), deep()); return 0; }
