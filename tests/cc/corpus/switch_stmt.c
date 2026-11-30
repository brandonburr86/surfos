/* switch_stmt: cases close together (a table) and far apart (a chain of comparisons), negative,
   beyond 2^31, in the middle of a block, falling through, with default first, last or missing,
   on a char, an enum and a 64-bit number, around loops and inside them. */
#include <stdio.h>

enum fruit { APPLE, PEAR, PLUM = 10, FIG = -3 };

static const char *dense(int v) {
    switch(v) {
    case 0: return "zero";
    case 1: return "one";
    case 2: return "two";
    case 3: return "three";
    case 4: return "four";
    case 5: return "five";
    case 7: return "seven";
    case 8: return "eight";
    default: return "other";
    }
}

static int sparse(int v) {
    switch(v) {
    case -2147483647 - 1: return 1;
    case -1000000: return 2;
    case -1: return 3;
    case 0: return 4;
    case 1: return 5;
    case 999: return 6;
    case 1000000: return 7;
    case 2147483647: return 8;
    }
    return 0;
}

static int unsigned_cases(unsigned v) {
    switch(v) {
    case 0x80000000u: return 1;
    case 0xFFFFFFFFu: return 2;
    case 0x7FFFFFFFu: return 3;
    case 0: return 4;
    }
    return 0;
}

static int wide(long long v) {
    switch(v) {
    case 1: return 1;
    case 0x100000001ll: return 2;
    case -1: return 3;
    case 0x7FFFFFFFFFFFFFFFll: return 4;
    case 0x200000001ll: return 5;
    default: return 0;
    }
}

static int falls(int v) {
    int n = 0;
    switch(v) {
    default: n += 1000;
    case 3: n += 100;
    case 2: n += 10;
    case 1: n += 1;
        break;
    case 0: n = -1;
    }
    return n;
}

static int letters(char c) {
    switch(c) {
    case 'a': case 'e': case 'i': case 'o': case 'u': return 1;
    case ' ': case '\n': case '\t': return 2;
    case '\0': return 3;
    case -1: return 4;
    }
    return 0;
}

static const char *fruit_name(enum fruit f) {
    switch(f) {
    case APPLE: return "apple";
    case PEAR: return "pear";
    case PLUM: return "plum";
    case FIG: return "fig";
    }
    return "?";
}

/* Duff's device: the cases are inside the loop */
static int copy(char *to, const char *from, int count) {
    int n = (count + 3) / 4, moved = 0;
    if(count <= 0) return 0;
    switch(count % 4) {
    case 0: do { *to++ = *from++; moved++;
    case 3:      *to++ = *from++; moved++;
    case 2:      *to++ = *from++; moved++;
    case 1:      *to++ = *from++; moved++;
            } while(--n > 0);
    }
    return moved;
}

int main(void) {
    static const int probes[] = { -2147483647 - 1, -1000000, -2, -1, 0, 1, 2, 999, 1000, 1000000, 2147483647 };
    static const long long wides[] = { 1, 0x100000001ll, -1, 0x7FFFFFFFFFFFFFFFll, 0x200000001ll, 0x300000001ll, 0x100000000ll };
    char buf[32];
    int i, j, count;

    for(i = -1; i <= 9; i++) printf("%s ", dense(i));
    printf("\n");
    for(i = 0; i < (int)(sizeof(probes) / sizeof(probes[0])); i++) printf("%d ", sparse(probes[i]));
    printf("\n%d %d %d %d %d\n", unsigned_cases(0x80000000u), unsigned_cases(0xFFFFFFFFu), unsigned_cases(0x7FFFFFFFu),
           unsigned_cases(0), unsigned_cases(5));
    for(i = 0; i < (int)(sizeof(wides) / sizeof(wides[0])); i++) printf("%d ", wide(wides[i]));
    printf("\n");
    for(i = -1; i <= 4; i++) printf("%d ", falls(i));
    printf("\n%d %d %d %d %d %d\n", letters('e'), letters('\t'), letters(0), letters((char)255), letters('x'), letters('A'));
    printf("%s %s %s %s %s\n", fruit_name(APPLE), fruit_name(PEAR), fruit_name(PLUM), fruit_name(FIG), fruit_name((enum fruit)5));
    for(count = 0; count <= 9; count++) {
        for(i = 0; i < 32; i++) buf[i] = '.';
        j = copy(buf, "abcdefghijkl", count);
        buf[12] = 0;
        printf("%d:%s ", j, buf);
    }
    printf("\n");

    /* break leaves the switch, continue the loop around it */
    count = 0;
    for(i = 0; i < 10; i++) {
        switch(i % 4) {
        case 0: continue;
        case 1: break;
        case 2:
            for(j = 0; j < 5; j++) {
                if(j == 2) break;
                count += 100;
            }
            break;
        default:
            count += 1000;
        }
        count++;
    }
    printf("%d\n", count);

    /* one inside another, a declaration in a case's block, a switch with nothing to choose */
    for(i = 0; i < 3; i++) {
        switch(i) {
        case 0:
            switch(i + 5) {
            case 5: printf("inner five "); break;
            default: printf("inner other ");
            }
            break;
        case 1: {
            int local = i * 50;
            printf("block %d ", local);
            break;
        }
        default:
            printf("default ");
        }
    }
    switch(i) { }
    switch(i) { default: printf("only default\n"); }
    switch(i * 2 + 1) case 7: printf("no braces\n");
    return 0;
}
