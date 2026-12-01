/* crash: misbehave in the named way; the kernel must survive and only this process die. */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

static void bad_pointer(void) { *(volatile int *)0 = 1; }
static void kernel_write(void) { *(volatile int *)0x100000 = 1; }       /* the kernel's text */
/* 11/30/26 (the C toolchain): the four instructions are crashasm.S's, where they were lines of GCC's inline assembly
   here, so that SurfOS's own compiler builds this file */
void crash_cli(void);
void crash_hlt(void);
void crash_io(void);
void crash_int40(void);
static void cli(void) { crash_cli(); }
static void hlt(void) { crash_hlt(); }
static void io(void) { crash_io(); }
static void yield_gate(void) { crash_int40(); }
static void bad_syscall(void) {
    int r = (int)write(1, (void *)0x100000, 16);
    printf("write(1, 0x100000, 16) = %d (errno %d: %s)\n", r, errno, strerror(errno));
}
static int recurse(int n) { volatile char pad[512]; pad[0] = (char)n; return n ? recurse(n - 1) + pad[0] : 0; }
static void divide(void) { volatile int z = 0; printf("%d\n", 1 / z); }

int main(int argc, char **argv) {
    const char *what = argc > 1 ? argv[1] : "help";
    if(!strcmp(what, "null")) bad_pointer();
    else if(!strcmp(what, "kernel")) kernel_write();
    else if(!strcmp(what, "cli")) cli();
    else if(!strcmp(what, "hlt")) hlt();
    else if(!strcmp(what, "io")) io();
    else if(!strcmp(what, "int40")) yield_gate();
    else if(!strcmp(what, "efault")) { bad_syscall(); return 0; }
    else if(!strcmp(what, "stack")) { printf("deep recursion survived (stack grew), sum %d\n", recurse(2000)); return 0; }
    else if(!strcmp(what, "div")) divide();
    else if(!strcmp(what, "loop")) for(;;);
    else { printf("usage: crash null|kernel|cli|hlt|io|int40|efault|stack|div|loop\n"); return 1; }
    printf("crash: still alive after %s?!\n", what);
    return 2;
}
