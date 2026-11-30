/* nan: the NaN an operation without a result gives, the second review's N1.

   GCC has two, and cc1 folds both ways as GCC does. In an initialiser of static storage GCC works the
   operation out itself: 0/0, inf/inf and 0*inf take the two operands' signs together, inf - inf is positive.
   Anywhere else the x87 does it when the program runs, and its default NaN is negative. A NaN operand is the
   result, sign and all; a minus sign turns it over. 1e4932L * 10 is infinite. */
int printf(const char *fmt, ...);
static void bytes(const char *name, const void *p, int n) { const unsigned char *b = p; int i; printf(" %s=", name); for(i = n - 1; i >= 0; i--) printf("%02x", b[i]); }
static double s1 = 0.0 / 0.0, s2 = 0.0 / -0.0, s3 = -(0.0 / 0.0), s4 = -0.0 / 0.0, s5 = 0.0 / 0.0 + 1;
static float sf1 = 0.0f / 0.0f, sf2 = -(0.0f / 0.0f);
static long double sl1 = 0.0L / 0.0L, sl2 = (1e4932L * 10) - (1e4932L * 10), sl3 = 0.0L * (1e4932L * 10), sl4 = (1e4932L * 10) / (1e4932L * 10), sl5 = -(1e4932L * 10) + (1e4932L * 10);
static double s6 = (1e4932L * 10) - (1e4932L * 10), s7 = (double)(0.0 / 0.0), s8 = (float)(0.0 / 0.0);
static long double sl6 = -(1e4932L * 10) / (1e4932L * 10), sl7 = -0.0L * (1e4932L * 10), sl8 = 0.0L * -(1e4932L * 10), sl9 = (-(1e4932L * 10)) - (-(1e4932L * 10)), sl10 = (1e4932L * 10) + -(1e4932L * 10);
static double s9 = 1.0 - 0.0 / 0.0, s10 = 0.0 / 0.0 - 1.0, s11 = 2.0 * (0.0 / 0.0), s12 = (0.0 / -0.0) / 2.0, s13 = (0.0 / 0.0) - (0.0 / -0.0), s14 = (0.0 / -0.0) + (0.0 / 0.0);
static int si1 = (0.0 / 0.0) == (0.0 / 0.0), si2 = (0.0 / 0.0) != 1.0, si3 = (0.0 / 0.0) < 1.0;
int main(void) {
    double d1 = 0.0 / 0.0, d2 = 0.0 / -0.0, d3 = -(0.0 / 0.0), d4 = -0.0 / 0.0, d5 = 0.0 / 0.0 + 1;
    float f1 = 0.0f / 0.0f, f2 = -(0.0f / 0.0f);
    long double l1 = 0.0L / 0.0L, l2 = (1e4932L * 10) - (1e4932L * 10), l3 = 0.0L * (1e4932L * 10), l4 = (1e4932L * 10) / (1e4932L * 10), l5 = -(1e4932L * 10) + (1e4932L * 10);
    double d6 = (1e4932L * 10) - (1e4932L * 10), d7 = (double)(0.0 / 0.0), d8 = (float)(0.0 / 0.0);
    long double l6 = -(1e4932L * 10) / (1e4932L * 10), l7 = -0.0L * (1e4932L * 10), l8 = 0.0L * -(1e4932L * 10), l9 = (-(1e4932L * 10)) - (-(1e4932L * 10)), l10 = (1e4932L * 10) + -(1e4932L * 10);
    double d9 = 1.0 - 0.0 / 0.0, d10 = 0.0 / 0.0 - 1.0, d11 = 2.0 * (0.0 / 0.0), d12 = (0.0 / -0.0) / 2.0, d13 = (0.0 / 0.0) - (0.0 / -0.0), d14 = (0.0 / -0.0) + (0.0 / 0.0);
    volatile double z = 0.0, nz = -0.0;
    double r1 = z / z, r2 = z / nz, r3 = -(z / z);
    printf("static double:"); bytes("s1", &s1, 8); bytes("s2", &s2, 8); bytes("s3", &s3, 8); bytes("s4", &s4, 8); bytes("s5", &s5, 8); bytes("s6", &s6, 8); bytes("s7", &s7, 8); bytes("s8", &s8, 8);
    printf("\nstatic float:"); bytes("sf1", &sf1, 4); bytes("sf2", &sf2, 4);
    printf("\nstatic long double:"); bytes("sl1", &sl1, 10); bytes("sl2", &sl2, 10); bytes("sl3", &sl3, 10); bytes("sl4", &sl4, 10); bytes("sl5", &sl5, 10);
    printf("\nauto double:"); bytes("d1", &d1, 8); bytes("d2", &d2, 8); bytes("d3", &d3, 8); bytes("d4", &d4, 8); bytes("d5", &d5, 8); bytes("d6", &d6, 8); bytes("d7", &d7, 8); bytes("d8", &d8, 8);
    printf("\nauto float:"); bytes("f1", &f1, 4); bytes("f2", &f2, 4);
    printf("\nauto long double:"); bytes("l1", &l1, 10); bytes("l2", &l2, 10); bytes("l3", &l3, 10); bytes("l4", &l4, 10); bytes("l5", &l5, 10);
    printf("\nmore static:"); bytes("sl6", &sl6, 10); bytes("sl7", &sl7, 10); bytes("sl8", &sl8, 10); bytes("sl9", &sl9, 10); bytes("sl10", &sl10, 10); bytes("s9", &s9, 8); bytes("s10", &s10, 8); bytes("s11", &s11, 8); bytes("s12", &s12, 8); bytes("s13", &s13, 8); bytes("s14", &s14, 8);
    printf("\nmore auto:"); bytes("l6", &l6, 10); bytes("l7", &l7, 10); bytes("l8", &l8, 10); bytes("l9", &l9, 10); bytes("l10", &l10, 10); bytes("d9", &d9, 8); bytes("d10", &d10, 8); bytes("d11", &d11, 8); bytes("d12", &d12, 8); bytes("d13", &d13, 8); bytes("d14", &d14, 8);
    printf("\nrun time:"); bytes("r1", &r1, 8); bytes("r2", &r2, 8); bytes("r3", &r3, 8);
    printf("\ncompares: %d %d %d %d %d %d\n", si1, si2, si3, (0.0 / 0.0) == (0.0 / 0.0), (0.0 / 0.0) != 1.0, (0.0 / 0.0) < 1.0);
    printf("%g %g %g\n", d1, d2, d3);
    return 0;
}
