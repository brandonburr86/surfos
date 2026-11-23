/* headers: every header of the sysroot, as it is, through the toolchain: each is included and something it
   declares is used, a size, a constant, a call or a function's address. The brief says the headers in
   user/include are compiled as they are; this is the test that holds the compiler to it, where
   tests/cc/test_sysroot.py only holds a preprocessor.

   oracle: libsurf. Most of these headers exist nowhere else, so GCC's glibc cannot make the expected output:
   it is made by GCC against libsurf on the shim (tests/cc/README). What is printed is the same wherever
   libsurf is: sizes the kernel fixes, constants, and a few results that do not depend on the system. */
#include <assert.h>
#include <crc32.h>
#include <ctype.h>
#include <deflate.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <float.h>
#include <gk.h>
#include <gui.h>
#include <image.h>
#include <inflate.h>
#include <inttypes.h>
#include <iso646.h>
#include <limits.h>
#include <math.h>
#include <poll.h>
#include <regex.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <surf.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <sys/types.h>
#include <surfos/calc.h>
#include <surfos/cp437.h>
#include <surfos/job.h>
#include <surfos/kcmd.h>
#include <surfos/netctl.h>
#include <surfos/pipe.h>
#include <surfos/poll.h>
#include <surfos/proc.h>
#include <surfos/prompt.h>
#include <surfos/pty.h>
#include <surfos/sock.h>
#include <surfos/spawn.h>
#include <surfos/version.h>
#include <surfos/win.h>

typedef void (*any_function)(void);

/* functions that are only named: their declarations are compiled and the linker finds them */
static const any_function named[] = {
    (any_function)gk_open, (any_function)gw_open, (any_function)gw_present, (any_function)wimg_decode,
    (any_function)wimg_free, (any_function)deflate_init, (any_function)deflate_run, (any_function)inflate_init,
    (any_function)inflate_run, (any_function)opendir, (any_function)readdir, (any_function)closedir,
    (any_function)poll, (any_function)spawn, (any_function)spawnx, (any_function)waitx, (any_function)kcmd,
    (any_function)tcp_connect, (any_function)openpty, (any_function)procinfo, (any_function)winopen,
    (any_function)winctl, (any_function)statfs, (any_function)gui_calc_key, (any_function)prompt_render,
    (any_function)longjmp, (any_function)regfree, (any_function)ttyctl, (any_function)pipe
};

static int sum_va(int count, ...) {
    va_list ap;
    int sum = 0;
    va_start(ap, count);
    while(count-- > 0) sum += va_arg(ap, int);
    va_end(ap);
    return sum;
}

int main(void) {
    struct tm tm;
    time_t day = 86400L * 365;
    regex_t re;
    regmatch_t match[2];
    char text[64], utf8[CP437_UTF8_MAX + 1];
    bool yes = true;
    int64_t wide = INT64_MIN;
    size_t i, there = 0;
    int n;

    assert(sizeof(named) / sizeof(named[0]) == 29);
    for(i = 0; i < sizeof(named) / sizeof(named[0]); i++) there += named[i] != NULL;
    printf("named: %d\n", (int)there);

    /* what the kernel and its programs must agree on, byte for byte */
    printf("kernel structures: %d %d %d %d %d %d %d %d %d %d\n", (int)sizeof(struct stat), (int)sizeof(struct statfs),
           (int)sizeof(struct dirent), (int)sizeof(struct kcmd_info), (int)sizeof(struct netaddr), (int)sizeof(struct netinfo),
           (int)sizeof(struct pollfd), (int)sizeof(struct procinfo), (int)sizeof(struct sysinfo), (int)sizeof(struct spawnx));
    printf("windows: %d %d %d %d %d %d %d %d %d\n", (int)sizeof(struct win_open), (int)sizeof(struct win_present),
           (int)sizeof(struct win_info), (int)sizeof(struct win_event), (int)sizeof(struct win_clip), (int)sizeof(struct win_menu_item),
           (int)sizeof(struct win_menu), (int)sizeof(struct win_dialog), (int)sizeof(struct win_theme));
    printf("more: %d %d %d %d %d\n", (int)sizeof(struct netctl_req), (int)sizeof(struct gui_calc), (int)sizeof(struct waitx),
           (int)sizeof(jmp_buf), PROMPT_MAX);

    /* constants */
    printf("fcntl: %x %x %x %x %x\n", O_RDONLY, O_WRONLY | O_CREAT | O_TRUNC, O_APPEND, O_EXCL, O_DIRECTORY);
    printf("errno: %d %d %d %d %d\n", ENOENT, EEXIST, EMFILE, ENOSYS, ERANGE);
    printf("limits: %d %u %d %d %d\n", INT_MAX, UINT_MAX, CHAR_MIN, PATH_MAX, NAME_MAX);
    printf("unistd: %d %d %d %d %d %d\n", STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO, SEEK_SET, SEEK_CUR, SEEK_END);
    printf("stdint: %" PRId64 " %" PRIu64 " %" PRIx32 " %" PRId8 " %d\n", wide, UINT64_MAX, UINT32_MAX, (int8_t)INT8_MIN, (int)sizeof(intmax_t));
    printf("float: %d %d %d %d %d\n", (int)FLT_EVAL_METHOD, FLT_MANT_DIG, DBL_MANT_DIG, LDBL_MANT_DIG, DBL_MAX > FLT_MAX);
    printf("surfos: %s %s %d %d %d %d\n", SURFOS_NAME, SURFOS_VERSION, WNOHANG, TTY_GETSIZE, NETCTL_SSID_MAX, WIMG_SIDE_MAX);
    printf("words: %d %d %d %d\n", yes and not false, 6 bitand 3, 6 bitor 3, 6 xor 3);

    /* calls that answer the same on any system */
    printf("ctype: %d %d %c\n", isdigit('7') != 0, isalpha('7') != 0, toupper('q'));
    printf("crc32: %08x\n", (unsigned)crc32(0, "123456789", 9));
    printf("math: %g %d %d\n", sqrt(81.0), isinf(HUGE_VAL), isnan(NAN));
    printf("stdarg: %d\n", sum_va(4, 1, 20, 300, 4000));
    printf("string: %d %s\n", (int)strlen(SURFOS_AUTHOR), strerror(ENOENT));
    n = regcomp(&re, "b+(c)", REG_EXTENDED);
    if(n == 0) n = regexec(&re, "aabbbcd", 2, match, 0);
    printf("regex: %d %d %d %d\n", n, (int)match[0].rm_so, (int)match[0].rm_eo, (int)match[1].rm_so);
    regfree(&re);
    gmtime_r(&day, &tm);
    strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S %a", &tm);
    printf("time: %s %d\n", text, tm.tm_yday);
    n = cp437_utf8(0x82, utf8);
    printf("cp437: %d %d %d %d\n", n, (unsigned char)utf8[0], (unsigned char)utf8[1], cp437_from_unicode(0xE9));
    printf("stdlib: %d %ld\n", abs(-5), strtol("-123", NULL, 10));
    printf("offsets: %d %d\n", (int)offsetof(struct stat, fs), (int)offsetof(struct dirent, type));
    return getpid() > 0 ? 0 : 1;
}
