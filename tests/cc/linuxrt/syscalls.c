/*
The C toolchain's tests: libsurf's system calls on Linux
----------------------
File: syscalls.c  Date: 11/22/26
----------------------
user/libsurf/syscalls.c with Linux's calls for the i386 in place of SurfOS's, so that a program
linked with libsurf (its stdio, its malloc, its printf, all as they are) runs as an i386 Linux
program in the build's Docker container: the corpus of tests/cc/ in a second each instead of a
boot of QEMU, and one day the toolchain compiling itself. The Makefile builds libsurf.a again with
this file's object in the place of syscalls.o (build/O<level>/host/tc/linuxrt/), and checks that
every name the real one defines is defined here, so that the two never drift apart unseen.

What works is what a program that reads and writes files needs, and so what cc needs: read, write,
open, close, lseek, stat, fstat, unlink, rename, mkdir, rmdir, chdir, getcwd, dup2, pipe, fsync,
ftruncate, sbrk, time, the sleeps, isatty, _exit. Everything that is SurfOS's alone (programs,
terminals, connections, windows, the kernel's commands) fails with ENOSYS.

Where the two systems differ, this file makes Linux look like SurfOS, its limits too, so that a program which
passes here is not one that SurfOS would stop:

  - 16 descriptors (the kernel's NR_OPEN): open() and pipe() answer EMFILE for a 17th, as SurfOS does, and dup2()
    EBADF for a number past them.
  - Memory: sbrk() gives 128 MB and no more. The smoke test's machine has 256 MB, of which a program can have
    about 145 with the -O0 initrd and some 12 less with the -O2 one (memhog there says 148,416 KB); 128 MB is
    under both, so what fits here fits there. The stack's 4 MB are crt0.S's.

  - struct stat is SurfOS's 40 bytes, filled from Linux's stat64. Its fs is "fat" for a file or a
    directory, "pipefs" for a pipe, "sockfs" for a socket and "devfs" for a device, which is how
    libsurf's stdio tells what it may read twice (stdio.c's reads_again()).
  - open() gives a new file the mode 0666 (SurfOS has no permissions and passes none).
  - sbrk() moves a break of its own inside one large anonymous mapping (see there). LINUXRT_HEAP in the
    environment makes the program say on standard error, as it ends, the most it had from sbrk().
  - The error numbers and open()'s flags are Linux's on SurfOS too (errno.h, fcntl.h).

No GCC extension here: the call itself is linux_syscall() in crt0.S.
*/

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <dirent.h>
#include <surf.h>

long linux_syscall(long number, long a, long b, long c, long d, long e, long f);

/* Linux's numbers for the i386 (arch/x86/entry/syscalls/syscall_32.tbl) */
enum {
    LX_read = 3, LX_write = 4, LX_open = 5, LX_close = 6, LX_unlink = 10, LX_chdir = 12, LX_time = 13,
    LX_lseek = 19, LX_getpid = 20, LX_sync = 36, LX_rename = 38, LX_mkdir = 39, LX_rmdir = 40, LX_pipe = 42,
    LX_ioctl = 54, LX_dup2 = 63, LX_ftruncate = 93, LX_fsync = 118, LX_sched_yield = 158,
    LX_nanosleep = 162, LX_getcwd = 183, LX_mmap2 = 192, LX_stat64 = 195, LX_fstat64 = 197, LX_exit_group = 252,
    LX_clock_gettime = 265
};

/* Linux's struct stat64 for the i386: 96 bytes, a long long aligned to 4 */
struct lx_stat64 {
    unsigned long long dev;
    unsigned char pad0[4];
    unsigned long ino32;
    unsigned int mode;
    unsigned int nlink;
    unsigned long uid, gid;
    unsigned long long rdev;
    unsigned char pad3[4];
    long long size;
    unsigned long blksize;
    unsigned long long blocks;
    unsigned long atime, atime_nsec, mtime, mtime_nsec, ctime, ctime_nsec;
    unsigned long long ino;
};
typedef char lx_stat64_layout_is_fixed[sizeof(struct lx_stat64) == 96 ? 1 : -1];

struct lx_timespec { long sec, nsec; };

#define LX_S_IFMT   0170000
#define LX_S_IFDIR  0040000
#define LX_S_IFCHR  0020000
#define LX_S_IFBLK  0060000
#define LX_S_IFIFO  0010000
#define LX_S_IFSOCK 0140000
#define LX_TCGETS   0x5401

int errno;

#define sc(n, a, b, c) linux_syscall((long)(n), (long)(a), (long)(b), (long)(c), 0, 0, 0)

/* -errno from the kernel becomes -1 with errno set */
static long ret(long r) {
    if(r < 0 && r >= -4095) {
        errno = (int)-r;
        return -1;
    }
    return r;
}

static int nosys(void) {
    errno = ENOSYS;
    return -1;
}

/* 11/30/26: libsurf's own gate (sysgate.S, int 0x80 with SurfOS's numbers) is not in this library: a program that
   makes a call of SurfOS's by its number gets the kernel's answer for a call it does not have */
long surf_syscall(long number, long a, long b, long c) {
    (void)number; (void)a; (void)b; (void)c;
    return -ENOSYS;
}

/**** what works ****/

/* 11/30/26: with LINUXRT_HEAP in the environment, the most the program had from sbrk() is said on the way out
   (standard error, one line): how much memory a compile needs, without the emulator's own in the number. */
static unsigned long heap_most;
void _exit(int code) {
    if(getenv("LINUXRT_HEAP")) {
        char line[40] = "linuxrt: heap ";
        char digits[12];
        unsigned long kb = (heap_most + 1023) >> 10;
        int n = 14, d = 0;

        do { digits[d++] = (char)('0' + kb % 10); kb /= 10; } while(kb);
        while(d) line[n++] = digits[--d];
        line[n++] = ' '; line[n++] = 'K'; line[n++] = 'B'; line[n++] = '\n';
        sc(LX_write, 2, line, n);
    }
    for(;;) sc(LX_exit_group, code, 0, 0);
}
ssize_t read(int fd, void *buf, size_t n) { return (ssize_t)ret(sc(LX_read, fd, buf, n)); }
/* a pipe nobody reads: Linux ends the program itself (SIGPIPE), with the status libsurf's write() gives it */
ssize_t write(int fd, const void *buf, size_t n) { return (ssize_t)ret(sc(LX_write, fd, buf, n)); }
void broken_pipe_exit(int on) { (void)on; }

/* SurfOS's table of descriptors has NR_OPEN places */
#define NR_OPEN 16

int pipe(int fds[2]) {
    if(ret(sc(LX_pipe, fds, 0, 0)) < 0) return -1;
    if(fds[0] >= NR_OPEN || fds[1] >= NR_OPEN) {
        sc(LX_close, fds[0], 0, 0);
        sc(LX_close, fds[1], 0, 0);
        errno = EMFILE;
        return -1;
    }
    return 0;
}
int close(int fd) { return (int)ret(sc(LX_close, fd, 0, 0)); }
off_t lseek(int fd, off_t off, int whence) { return (off_t)ret(sc(LX_lseek, fd, off, whence)); }
int unlink(const char *path) { return (int)ret(sc(LX_unlink, path, 0, 0)); }
int rmdir(const char *path) { return (int)ret(sc(LX_rmdir, path, 0, 0)); }
int chdir(const char *path) { return (int)ret(sc(LX_chdir, path, 0, 0)); }
int dup2(int oldfd, int newfd) {
    if(newfd < 0 || newfd >= NR_OPEN) { errno = EBADF; return -1; }
    return (int)ret(sc(LX_dup2, oldfd, newfd, 0));
}
int fsync(int fd) { return (int)ret(sc(LX_fsync, fd, 0, 0)); }
void sync(void) { sc(LX_sync, 0, 0, 0); }
pid_t getpid(void) { return (pid_t)sc(LX_getpid, 0, 0, 0); }
int mkdir(const char *path, mode_t mode) { (void)mode; return (int)ret(sc(LX_mkdir, path, 0777, 0)); }
int rename(const char *from, const char *to) { return (int)ret(sc(LX_rename, from, to, 0)); }
int yield(void) { return (int)sc(LX_sched_yield, 0, 0, 0); }

int open(const char *path, int flags, ...) {
    long fd = ret(sc(LX_open, path, flags, 0666));
    if(fd >= NR_OPEN) {
        sc(LX_close, fd, 0, 0);
        errno = EMFILE;
        return -1;
    }
    return (int)fd;
}

int creat(const char *path, mode_t mode) {
    (void)mode;
    return open(path, O_WRONLY | O_CREAT | O_TRUNC);
}

int ftruncate(int fd, off_t size) {
    if(size < 0) { errno = EINVAL; return -1; }
    return (int)ret(sc(LX_ftruncate, fd, size, 0));
}

static void surf_stat(struct stat *st, const struct lx_stat64 *lx) {
    unsigned int kind = lx->mode & LX_S_IFMT;

    memset(st, 0, sizeof(*st));
    st->type = kind == LX_S_IFDIR ? S_IFDIR : S_IFREG;
    st->size = lx->size > 0xFFFFFFFFll ? 0xFFFFFFFFu : (unsigned int)lx->size;
    st->mtime = (unsigned int)lx->mtime;
    st->ino = (unsigned int)lx->ino;
    strcpy(st->fs, kind == LX_S_IFIFO ? "pipefs" : kind == LX_S_IFSOCK ? "sockfs" :
                   kind == LX_S_IFCHR || kind == LX_S_IFBLK ? "devfs" : "fat");
}

int stat(const char *path, struct stat *st) {
    struct lx_stat64 lx;

    if(ret(sc(LX_stat64, path, &lx, 0)) < 0) return -1;
    surf_stat(st, &lx);
    return 0;
}

int fstat(int fd, struct stat *st) {
    struct lx_stat64 lx;

    if(ret(sc(LX_fstat64, fd, &lx, 0)) < 0) return -1;
    surf_stat(st, &lx);
    return 0;
}

/* Linux answers the length with its 0; SurfOS's wrapper gives the buffer back */
char *getcwd(char *buf, size_t size) {
    char *mine = NULL;

    if(!buf) {
        if(!size) size = PATH_MAX;
        buf = mine = malloc(size);
        if(!buf) { errno = ENOMEM; return NULL; }
    }
    if(ret(sc(LX_getcwd, buf, size, 0)) < 0) {
        free(mine);
        return NULL;
    }
    return buf;
}

/* The memory malloc() grows into. Linux's own break cannot be counted on for a program at 0x40000000 (the build's
   container gives it none at all), so the first call sets aside one stretch of addresses, which costs nothing
   until it is written to, and the break moves inside it: 128 MB, which is what a program can count on where
   SurfOS is tested (the header says how that was found), or less if Linux has less. */
#define HEAP_MOST  (128ul << 20)
#define HEAP_LEAST (16ul << 20)

void *sbrk(intptr_t incr) {
    static char *base, *now, *end;
    char *old;

    if(!base) {
        unsigned long size;
        long r = -ENOMEM;
        for(size = HEAP_MOST; size >= HEAP_LEAST; size >>= 1) {
            /* PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE */
            r = linux_syscall(LX_mmap2, 0, (long)size, 1 | 2, 0x02 | 0x20 | 0x4000, -1, 0);
            if(r > 0 || r < -4095) break;
        }
        if(r <= 0 && r >= -4095) { errno = ENOMEM; return (void *)-1; }
        base = now = (char *)r;
        end = base + size;
    }
    old = now;
    if(incr > 0 ? (uintptr_t)incr > (uintptr_t)(end - now) : (uintptr_t)-incr > (uintptr_t)(now - base)) {
        errno = ENOMEM;
        return (void *)-1;
    }
    now += incr;
    if((unsigned long)(now - base) > heap_most) heap_most = (unsigned long)(now - base);
    return old;
}

time_t time(time_t *t) {
    time_t now = (time_t)sc(LX_time, 0, 0, 0);

    if(t) *t = now;
    return now;
}

static void nap(unsigned long ms) {
    struct lx_timespec ts;

    ts.sec = (long)(ms / 1000);
    ts.nsec = (long)(ms % 1000) * 1000000l;
    sc(LX_nanosleep, &ts, 0, 0);
}

unsigned int sleep(unsigned int seconds) { nap((unsigned long)seconds * 1000); return 0; }
int usleep(useconds_t usec) { nap((usec + 999) / 1000); return 0; }
int msleep(unsigned int ms) { nap(ms); return 0; }

/* milliseconds on a clock that only goes forward (Linux's CLOCK_MONOTONIC, 1) */
unsigned int uptime(void) {
    struct lx_timespec ts;

    if(sc(LX_clock_gettime, 1, &ts, 0) < 0) return 0;
    return (unsigned int)ts.sec * 1000u + (unsigned int)(ts.nsec / 1000000l);
}

/* a terminal answers the request for its settings */
int isatty(int fd) {
    char termios[64];

    if(sc(LX_ioctl, fd, LX_TCGETS, termios) == 0) return 1;
    errno = ENOTTY;
    return 0;
}

/**** what is SurfOS's alone ****/

int statfs(const char *path, struct statfs *st) { (void)path; (void)st; return nosys(); }
int spawnx(const char *path, char *const argv[], const struct spawnx *o) { (void)path; (void)argv; (void)o; return nosys(); }
int spawnfd(const char *path, char *const argv[], const int fds[3]) { (void)path; (void)argv; (void)fds; return nosys(); }
int spawn(const char *path, char *const argv[]) { (void)path; (void)argv; return nosys(); }
int kill(int pid) { (void)pid; return nosys(); }
int ttyctl(int op, unsigned int arg) { (void)op; (void)arg; return nosys(); }
int kcmd(char *const argv[]) { (void)argv; return nosys(); }
int kcmdinfo(int index, struct kcmd_info *out) { (void)index; (void)out; return nosys(); }
int tcp_listen(unsigned short port) { (void)port; return nosys(); }
int tcp_listen_backlog(unsigned short port, int backlog) { (void)port; (void)backlog; return nosys(); }
int tcp_accept(int fd, struct netaddr *peer) { (void)fd; (void)peer; return nosys(); }
int tcp_connect(unsigned int ip, unsigned short port) { (void)ip; (void)port; return nosys(); }
int tcp_connect_start(unsigned int ip, unsigned short port) { (void)ip; (void)port; return nosys(); }
int tcp_addrs(int fd, struct netaddr *local, struct netaddr *peer) { (void)fd; (void)local; (void)peer; return nosys(); }
int getentropy(void *buf, size_t len) { (void)buf; (void)len; return nosys(); }
int net_resolve(const char *host, unsigned int *ip) { (void)host; (void)ip; return nosys(); }
int netinfo(struct netinfo *ni) { (void)ni; return nosys(); }
int shutdown(int fd, int how) { (void)fd; (void)how; return nosys(); }
int poll(struct pollfd *fds, nfds_t nfds, int timeout_ms) { (void)fds; (void)nfds; (void)timeout_ms; return nosys(); }
int openpty(void) { return nosys(); }
int spawnpty(const char *path, char *const argv[], int masterfd) { (void)path; (void)argv; (void)masterfd; return nosys(); }
int ptyctl(int masterfd, int op, unsigned int arg) { (void)masterfd; (void)op; (void)arg; return nosys(); }
int procinfo(int index, struct procinfo *pi) { (void)index; (void)pi; return nosys(); }
int sysinfo(struct sysinfo *si) { (void)si; return nosys(); }
int detach(void) { return nosys(); }
int winopen(const struct win_open *o) { (void)o; return nosys(); }
int winctl(int fd, int op, void *arg) { (void)fd; (void)op; (void)arg; return nosys(); }
int getdent(int fd, struct dirent *de) { (void)fd; (void)de; return nosys(); }
int wait(int pid, int *status) { (void)pid; (void)status; errno = ECHILD; return -1; }
int waitpid(int pid, int *status, int options) { (void)pid; (void)status; (void)options; errno = ECHILD; return -1; }
int waitx(int pid, struct waitx *w, int options) { (void)pid; (void)w; (void)options; errno = ECHILD; return -1; }
int jobctl(int op, int arg) { (void)op; (void)arg; return nosys(); }
