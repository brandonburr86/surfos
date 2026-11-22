/* stdio_file: libsurf's stdio under a program this toolchain built: what printf makes of each
   conversion, sprintf and snprintf, sscanf, and a file written, read back, moved about in, renamed
   and removed (in the folder the test runs in, under a name FAT takes). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define NAME "CCTEST.TMP"
#define NAME2 "CCTEST2.TMP"

int main(void) {
    char buf[128], line[64];
    FILE *f;
    long pos;
    int n, a, b, c;
    unsigned u;
    size_t got;

    /* integers */
    printf("[%d] [%5d] [%-5d] [%05d] [%+d] [% d] [%.3d] [%5.3d]\n", 42, 42, 42, 42, 42, 42, 7, 7);
    printf("[%d] [%5d] [%-5d] [%05d] [%+d] [%.0d]\n", -42, -42, -42, -42, -42, 0);
    printf("[%u] [%x] [%X] [%o] [%#x] [%#o] [%08x] [%#010x]\n", 3000000000u, 255u, 255u, 8u, 255u, 8u, 0xBEEFu, 0xBEEFu);
    printf("[%hd] [%hu] [%hhd] [%hhu] [%ld] [%lu] [%zu]\n", (short)-2, (unsigned short)65535, (signed char)-1, (unsigned char)255,
           -2000000000l, 4000000000ul, sizeof(int));
    printf("[%lld] [%llu] [%llx] [%20lld] [%-20llu]\n", -9223372036854775807ll - 1, 18446744073709551615ull, 0xFEDCBA9876543210ull,
           1234567890123ll, 1234567890123ull);
    printf("[%*d] [%-*d] [%.*d] [%*.*d]\n", 6, 12, 6, 12, 4, 12, 8, 4, 12);
    /* characters and strings */
    printf("[%c] [%3c] [%-3c] [%s] [%8s] [%-8s] [%.2s] [%8.2s] [%%]\n", 'x', 'y', 'z', "str", "str", "str", "str", "str");
    printf("[%s] [%.0s] [%.10s]\n", "", "gone", "short");
    /* floating point */
    printf("[%f] [%.0f] [%.1f] [%8.2f] [%-8.2f] [%+.2f] [%08.2f]\n", 1.5, 2.5, 0.05, 3.14159, 3.14159, 3.14159, -3.14159);
    printf("[%e] [%.2e] [%E] [%g] [%g] [%g] [%G]\n", 12345.678, 12345.678, 0.00012, 12345.678, 1234567.0, 0.0000123, 1e-10);
    printf("[%g] [%g] [%.3g] [%#g] [%g]\n", 0.0, -0.0, 3.14159, 1.0, 100.0);

    /* into a buffer: how much was written, how much would have been */
    n = sprintf(buf, "%d and %s", 12, "text");
    printf("%s (%d)\n", buf, n);
    n = snprintf(buf, 10, "%s", "0123456789ABCDEF");
    printf("%s (%d) (%d)\n", buf, n, (int)strlen(buf));
    n = snprintf(buf, sizeof(buf), "%5.1f|%x|%c", 2.25, 255, 'c');
    printf("%s (%d) (%d)\n", buf, n, snprintf(NULL, 0, "%d", 123456));

    /* out of text */
    n = sscanf("12 -7 0x1f rest", "%d %d %x %63s", &a, &b, &u, line);
    printf("%d: %d %d %u %s\n", n, a, b, u, line);
    n = sscanf("7,8;9", "%d,%d;%d", &a, &b, &c);
    printf("%d: %d %d %d\n", n, a, b, c);
    n = sscanf("x", "%d", &a);
    printf("%d %d %ld %lu\n", n, atoi("  -15abc"), strtol("0x7fffffff", NULL, 0), strtoul("4294967295", NULL, 10));

    /* a file */
    remove(NAME);
    remove(NAME2);
    f = fopen(NAME, "r");
    printf("not there: %d %d\n", f == NULL, errno == ENOENT);
    f = fopen(NAME, "w");
    if(!f) { printf("fopen for writing failed\n"); return 1; }
    for(n = 0; n < 300; n++) fprintf(f, "line %03d of the file\n", n);
    fputs("the end", f);
    fputc('\n', f);
    pos = ftell(f);
    printf("written: %ld %d\n", pos, fclose(f));

    f = fopen(NAME, "r");
    if(!f) { printf("fopen for reading failed\n"); return 1; }
    n = 0;
    while(fgets(line, sizeof(line), f)) n++;
    printf("lines: %d, the last: %s", n, line);
    c = fgetc(f);
    printf("at the end: %d %d %d\n", feof(f) != 0, ferror(f), c == EOF);
    rewind(f);
    a = feof(f);
    got = fread(buf, 1, 3, f);
    c = getc(f);
    printf("rewound: %d %.3s%c (%d)\n", a, buf, c, (int)got);
    fseek(f, 21 * 150, SEEK_SET);
    fgets(line, sizeof(line), f);
    printf("line 150: %s", line);
    pos = ftell(f);
    fseek(f, -8, SEEK_END);
    got = fread(buf, 1, sizeof(buf), f);
    buf[got] = 0;
    printf("the tail: %d bytes, %s", (int)got, buf);
    fseek(f, pos, SEEK_SET);
    fseek(f, 21, SEEK_CUR);
    fgets(line, sizeof(line), f);
    c = fgetc(f);
    ungetc(c, f);
    a = fgetc(f);
    printf("line 152: %sthen %c, then %c\n", line, c, a);
    fclose(f);

    /* binary: whole objects in and out, and adding at the end */
    f = fopen(NAME, "wb");
    {
        int numbers[100], back[100];
        for(n = 0; n < 100; n++) numbers[n] = n * n - 500;
        got = fwrite(numbers, sizeof(numbers[0]), 100, f);
        fclose(f);
        f = fopen(NAME, "ab");
        fwrite("tail", 1, 4, f);
        fclose(f);
        f = fopen(NAME, "rb");
        memset(back, 0, sizeof(back));
        printf("binary: %d %d", (int)got, (int)fread(back, sizeof(back[0]), 100, f));
        printf(" %d %d", memcmp(numbers, back, sizeof(numbers)), (int)fread(buf, 1, 10, f));
        printf(" %.4s %d\n", buf, back[99]);
        fclose(f);
    }
    /* read and write on one stream */
    f = fopen(NAME, "r+");
    fseek(f, 400, SEEK_SET);
    fputs("TAIL", f);
    fseek(f, 400, SEEK_SET);
    got = fread(buf, 1, 4, f);
    buf[got] = 0;
    printf("updated: %s\n", buf);
    fclose(f);

    printf("rename: %d", rename(NAME, NAME2));
    f = fopen(NAME, "r");
    printf(" %d", f == NULL);
    f = fopen(NAME2, "r");
    printf(" %d", f != NULL);
    if(f) fclose(f);
    a = remove(NAME2);
    b = remove(NAME2);
    printf(" %d %d\n", a, b != 0);

    fprintf(stdout, "to stdout by name\n");
    fprintf(stderr, "to stderr: not part of what is compared\n");
    putchar('p');
    putc('q', stdout);
    fputc('\n', stdout);
    fflush(stdout);
    return 0;
}
