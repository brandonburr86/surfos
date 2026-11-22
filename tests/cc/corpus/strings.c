/* strings: string and character constants as the compiler stores them, and libsurf's string.h and
   ctype.h called from this compiler's code. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static const char pangram[] = "The quick brown fox jumps over the lazy dog";

static void bytes(const char *what, const char *s, int n) {
    int i;
    printf("%s:", what);
    for(i = 0; i < n; i++) printf(" %d", (unsigned char)s[i]);
    printf("\n");
}

int main(void) {
    char buf[64], other[64];
    char *p, *save;
    int i, classes[8];
    unsigned sum;

    /* escapes, in strings and alone */
    bytes("escapes", "\a\b\f\n\r\t\v\\\'\"\?", 11);
    bytes("numbers", "\0\1\12\123\x1\x7f\xff\x41" "1", 9);
    bytes("octal ends", "\1234\08", 5);
    printf("%d %d %d %d %d %d %d\n", 'a', '\n', '\'', '"', '\\', '\377', '\x80');
    printf("%d %d %d\n", (int)sizeof("abc"), (int)sizeof(""), (int)sizeof("a\0b"));
    /* neighbours are one string; a line may be split */
    printf("%s\n", "one, " "two, "
           "three" ", four");
    printf("split \
line\n");
    printf("%d %d\n", "same"[1] == 'a', *"x" == 'x');

    /* lengths and copies */
    printf("%d %d %d\n", (int)strlen(pangram), (int)strlen(""), (int)strnlen(pangram, 10));
    strcpy(buf, "hello");
    strcat(buf, ", ");
    strncat(buf, "world!!!", 5);
    printf("%s %d\n", buf, (int)strlen(buf));
    memset(other, '#', sizeof(other));
    strncpy(other, "abc", 6);
    bytes("strncpy", other, 8);
    strncpy(other, "abcdefgh", 4);
    bytes("strncpy", other, 6);

    /* comparisons: the sign is what counts */
    printf("%d %d %d %d %d\n", strcmp("abc", "abc"), strcmp("abc", "abd") < 0, strcmp("b", "abc") > 0, strcmp("ab", "abc") < 0,
           strcmp("\xff", "a") > 0);
    printf("%d %d %d %d\n", strncmp("abcX", "abcY", 3), strncmp("abcX", "abcY", 4) < 0, memcmp("a\0b", "a\0c", 3) < 0,
           strcasecmp("HeLLo", "hello"));

    /* searching */
    printf("%s|%s|%s|%d\n", strchr(pangram, 'q'), strrchr(pangram, 'o'), strstr(pangram, "lazy"), strstr(pangram, "cat") == NULL);
    printf("%d %d %d %d\n", (int)(strchr(pangram, '\0') - pangram), (int)strspn("aabbcc", "ab"), (int)strcspn(pangram, "xyz"),
           (int)((char *)memchr(pangram, 'f', sizeof(pangram)) - pangram));
    p = strpbrk(pangram, "zjx");
    printf("%c %d\n", *p, strchr(pangram, 'Z') == NULL);

    /* memory: overlapping moves in both directions */
    strcpy(buf, "0123456789");
    memmove(buf + 2, buf, 6);
    printf("%s ", buf);
    strcpy(buf, "0123456789");
    memmove(buf, buf + 3, 6);
    printf("%s ", buf);
    memcpy(other, pangram, sizeof(pangram));
    memset(other + 4, '-', 5);
    printf("%s\n", other);

    /* pieces */
    strcpy(buf, "alpha, beta;;gamma , delta");
    for(p = strtok_r(buf, ",;", &save), i = 0; p; p = strtok_r(NULL, ",;", &save), i++) printf("[%s]", p);
    printf(" %d\n", i);
    p = strdup("a copy");
    p[0] = 'A';
    printf("%s %d\n", p, (int)strlen(p));
    free(p);

    /* numbers out of text */
    printf("%d %d %ld %ld %lu\n", atoi("123"), atoi("-99 bottles"), strtol("777", NULL, 8), strtol("-zz", NULL, 36), strtoul("ff", NULL, 16));
    printf("%ld %ld %ld", strtol("2147483647", NULL, 10), strtol("99999999999", NULL, 10), strtol("-99999999999", NULL, 10));
    i = (int)strtol("12abc", &p, 10);
    printf(" %d %s\n", i, p);

    /* ctype over ASCII: how many of each kind, and a checksum of every answer */
    memset(classes, 0, sizeof(classes));
    sum = 0;
    for(i = 0; i < 128; i++) {
        int bits = !!isalpha(i) | !!isdigit(i) << 1 | !!isspace(i) << 2 | !!isupper(i) << 3 | !!islower(i) << 4 |
                   !!ispunct(i) << 5 | !!isprint(i) << 6 | !!isxdigit(i) << 7 | !!iscntrl(i) << 8 | !!isalnum(i) << 9 |
                   !!isgraph(i) << 10;
        classes[0] += !!isalpha(i);
        classes[1] += !!isdigit(i);
        classes[2] += !!isspace(i);
        classes[3] += !!ispunct(i);
        classes[4] += !!isprint(i);
        classes[5] += !!iscntrl(i);
        classes[6] += !!isxdigit(i);
        classes[7] += toupper(i) != i;
        sum = sum * 31 + (unsigned)bits + (unsigned)tolower(i);
    }
    printf("%d %d %d %d %d %d %d %d %08x\n", classes[0], classes[1], classes[2], classes[3], classes[4], classes[5], classes[6],
           classes[7], sum);
    for(i = 0; pangram[i]; i++) buf[i] = (char)(i % 2 ? toupper(pangram[i]) : tolower(pangram[i]));
    buf[i] = 0;
    printf("%s\n", buf);
    return 0;
}
