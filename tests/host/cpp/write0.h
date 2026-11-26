/* Force-included after tests/host/cli/cli_host.h where tool.py's second cpp is built (11/22/26, the C toolchain,
   track cpp): every write to a file writes nothing and says no error, as a device with no room left may, so
   that the test sees what cpp says then. Standard output and the messages are written as ever. */
#ifndef CPP_WRITE0_H
#define CPP_WRITE0_H
#undef write
static inline long cpp_write0(int fd, const void *p, size_t n) {
    return fd > 2 ? 0 : (long)write(fd, p, n);
}
#define write cpp_write0
#endif
