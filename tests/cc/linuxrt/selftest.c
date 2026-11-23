/*
The C toolchain's tests: the Linux shim checks itself
----------------------
File: selftest.c  Date: 11/22/26
----------------------
A libsurf program run as an i386 Linux program (tests/cc/linuxrt/syscalls.c and crt0.S), which
make unittest builds with GCC and runs in a folder of its own with the arguments "one" and "two
words": what main() is given, files through libsurf's stdio and through the calls themselves,
errno, memory, the clock; SurfOS's limits, which the shim keeps (16 descriptors, 128 MB, 4 MB of
stack); and two things only an i386 program can show: that GCC's code for a 64-bit division
links against libcc.a alone (no libgcc is on its link line; all six functions are called), and
that setjmp() and longjmp() give back the registers (regs.S). It ends with "LINUXRT PASS", or
says what failed and exits with status 1. "selftest stack" uses 6 MB of stack and must not live
to say so.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <setjmp.h>
#include <sys/stat.h>
#include <surf.h>

int setjmp_regs(void);
unsigned long long __udivmoddi4(unsigned long long n, unsigned long long d, unsigned long long *rem);
long long __divmoddi4(long long n, long long d, long long *rem);

static int bad;

static void check(int ok, const char *what) {
    if(ok) return;
    bad = 1;
    printf("linuxrt: failed: %s\n", what);
}

static void files(void) {
    char buf[64], *cwd;
    struct stat st;
    FILE *f;
    int fd;
    long i, sum = 0;

    remove("shim.txt");                 /* what a run that was cut short left behind */
    remove("shim2.txt");
    remove("shimdir");
    f = fopen("shim.txt", "w");
    check(f != NULL, "fopen for writing");
    if(!f) return;
    for(i = 0; i < 5000; i++) fprintf(f, "line %ld\n", i);         /* more than stdio's buffer */
    check(fclose(f) == 0, "fclose");
    check(stat("shim.txt", &st) == 0 && S_ISREG(st.st_mode) && st.st_size == 48890 && !strcmp(st.fs, "fat"), "stat");
    check(st.st_mtime > 1700000000u, "the file's time");

    f = fopen("shim.txt", "r");
    check(f != NULL, "fopen for reading");
    if(f) {
        while(fgets(buf, sizeof(buf), f)) sum += atol(buf + 5);
        check(sum == 12497500, "what was read back");
        check(fseek(f, -10, SEEK_END) == 0 && ftell(f) == 48880 && fgets(buf, sizeof(buf), f) && !strcmp(buf, "line 4999\n"),
              "fseek, ftell");
        check(fstat(fileno(f), &st) == 0 && st.st_size == 48890, "fstat");
        fclose(f);
    }
    f = fopen("shim.txt", "a");
    if(f) {
        fputs("more\n", f);
        fclose(f);
    }
    check(stat("shim.txt", &st) == 0 && st.st_size == 48895, "appending");

    errno = 0;
    check(open("shim.txt", O_WRONLY | O_CREAT | O_EXCL) == -1 && errno == EEXIST, "O_EXCL on a file that is there");
    errno = 0;
    check(open("nothing.txt", O_RDONLY) == -1 && errno == ENOENT, "a file that is not there");
    check(rename("shim.txt", "shim2.txt") == 0 && stat("shim.txt", &st) == -1 && stat("shim2.txt", &st) == 0, "rename");
    fd = open("shim2.txt", O_RDWR);
    check(fd >= 0 && lseek(fd, 5, SEEK_SET) == 5 && read(fd, buf, 4) == 4 && !memcmp(buf, "0\nli", 4), "open, lseek, read");
    check(fd >= 0 && ftruncate(fd, 7) == 0 && fstat(fd, &st) == 0 && st.st_size == 7, "ftruncate");
    check(fd >= 0 && fsync(fd) == 0 && close(fd) == 0, "fsync, close");
    errno = 0;
    check(close(fd) == -1 && errno == EBADF, "a descriptor closed twice");
    check(mkdir("shimdir", 0777) == 0 && stat("shimdir", &st) == 0 && S_ISDIR(st.st_mode), "mkdir");
    errno = 0;
    check(unlink("shimdir") == -1 && errno == EISDIR, "unlink of a folder says EISDIR, as remove() counts on");
    check(remove("shimdir") == 0 && remove("shim2.txt") == 0 && stat("shim2.txt", &st) == -1, "remove");
    cwd = getcwd(NULL, 0);
    check(cwd && cwd[0] == '/', "getcwd");
    free(cwd);
}

static void memory(void) {
    char *a = malloc(3u << 20), *b;
    size_t i;

    check(a != NULL, "3 MB");
    if(a) {
        for(i = 0; i < 3u << 20; i += 4096) a[i] = (char)i;
        b = realloc(a, 5u << 20);
        check(b != NULL, "5 MB");
        free(b ? b : a);
    }
    errno = 0;
    check(sbrk(0x7FF00000) == (void *)-1 && errno == ENOMEM && malloc(0x7FF00000) == NULL, "more memory than there is");
    a = malloc(1000);
    check(a != NULL, "memory after a refusal");
    free(a);
}

/* volatile: the divisions are made when the program runs, by libcc.a */
static void division(void) {
    volatile unsigned long long un = 10000000000000000000ull, ud = 1000000007ull;
    volatile long long sn = -9000000000000000000ll, sd = 123456789ll;

    unsigned long long ur = 0;
    long long sr = 0;

    check(un / ud == 9999999930ull && un % ud == 490ull, "unsigned 64-bit division");
    check(sn / sd == -72900000663ll && sn % sd == -48148893ll, "signed 64-bit division");
    /* the two GCC calls only when it optimises, by name */
    check(__udivmoddi4(un, ud, &ur) == 9999999930ull && ur == 490ull, "__udivmoddi4");
    check(__divmoddi4(sn, sd, &sr) == -72900000663ll && sr == -48148893ll, "__divmoddi4");
}

/* about a kilobyte of stack a call */
static int deep(int n) {
    volatile char frame[1000];

    frame[0] = (char)n;
    frame[999] = 1;
    return n ? deep(n - 1) + frame[999] : frame[0];
}

/* what SurfOS allows a program, and no more */
static void limits(void) {
    int fds[40], n = 0, i, p[2];
    char *a, *b;

    errno = 0;
    while(n < 40 && (fds[n] = open("shimfd.txt", O_WRONLY | O_CREAT)) >= 0) n++;
    check(n > 0 && n < 40 && fds[n - 1] == 15 && errno == EMFILE, "the 16th descriptor is the last, then EMFILE");
    errno = 0;
    check(pipe(p) == -1 && errno == EMFILE, "no pipe without two free descriptors");
    errno = 0;
    check(dup2(1, 16) == -1 && errno == EBADF, "dup2 past the table");
    for(i = 0; i < n; i++) close(fds[i]);
    check(pipe(p) == 0 && close(p[0]) == 0 && close(p[1]) == 0, "a pipe once there is room again");
    remove("shimfd.txt");

    a = malloc(100u << 20);
    check(a != NULL, "100 MB");
    if(a) {
        a[0] = 1;
        a[(100u << 20) - 1] = 2;
    }
    b = malloc(100u << 20);
    check(b == NULL, "not 100 MB more: 128 MB is all there is");
    free(a);
    free(b);

    check(deep(3000) == 3000, "3 MB of stack");
}

int main(int argc, char **argv, char **envp) {
    if(argc == 2 && !strcmp(argv[1], "stack")) {
        printf("stack: %d calls deep and alive, which SurfOS would not allow\n", deep(6000));
        return 0;
    }
    check(argc == 3 && !strcmp(argv[1], "one") && !strcmp(argv[2], "two words") && argv[3] == NULL, "main's arguments");
    check(envp == environ && getenv("LINUXRT_WORD") && !strcmp(getenv("LINUXRT_WORD"), "seen"), "the environment");
    files();
    memory();
    division();
    limits();
    check(time(NULL) > 1700000000l, "the clock");
    check(!isatty(1), "standard output is not a terminal here");
    check(getpid() > 0, "getpid");
    errno = 0;
    check(spawn("/bin/true", NULL) == -1 && errno == ENOSYS, "what SurfOS alone has says ENOSYS");
    check(setjmp_regs() == 0, "setjmp() and longjmp() give the registers back");
    fprintf(stderr, "to standard error\n");
    printf("LINUXRT %s\n", bad ? "FAIL" : "PASS");
    return bad;
}
