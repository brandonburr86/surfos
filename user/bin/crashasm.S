/* SurfOS user program: crash, the instructions a program may not use, 11/30/26 (the C toolchain, track rt,
   stage 2). Each was a line of GCC's inline assembly in crash.c; as functions in a file of their own
   SurfOS's own compiler and assembler build the program too. In ring 3 every one of them is a general
   protection fault, which ends the program and nothing else: none returns unless the kernel is wrong. */
    .text
    .globl crash_cli
    .type crash_cli, @function
crash_cli:
    cli
    ret
.Lcrash_cli_end:
    .size crash_cli, .Lcrash_cli_end - crash_cli

    .globl crash_hlt
    .type crash_hlt, @function
crash_hlt:
    hlt
    ret
.Lcrash_hlt_end:
    .size crash_hlt, .Lcrash_hlt_end - crash_hlt

    .globl crash_io
    .type crash_io, @function
crash_io:
    inb $0x60, %al              /* the keyboard controller's port */
    ret
.Lcrash_io_end:
    .size crash_io, .Lcrash_io_end - crash_io

    .globl crash_int40
    .type crash_int40, @function
crash_int40:
    int $0x40                   /* the kernel's own yield gate, which is not a program's */
    ret
.Lcrash_int40_end:
    .size crash_int40, .Lcrash_int40_end - crash_int40
