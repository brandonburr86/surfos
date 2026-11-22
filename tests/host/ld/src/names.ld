/* tests/host/ld fixture: user/user.ld, and the names SurfOS's ld gives a program that asks for them */
OUTPUT_FORMAT(elf32-i386)
OUTPUT_ARCH(i386)
ENTRY(_start)

SECTIONS
{
    . = 0x40000000;
    .text ALIGN(4096) : { *(.text.startup) *(.text .text.*) }
    PROVIDE(etext = .); PROVIDE(_etext = .); PROVIDE(__etext = .);
    .rodata ALIGN(4096) : { *(.rodata .rodata.*) }
    .data ALIGN(4096) : { *(.data .data.*) }
    PROVIDE(edata = .); PROVIDE(_edata = .); PROVIDE(__edata = .);
    .bss ALIGN(4) : { PROVIDE(__bss_start = .); *(COMMON) *(.bss .bss.*) }
    PROVIDE(end = .); PROVIDE(_end = .); PROVIDE(__end = .);
    /DISCARD/ : { *(.note.*) *(.comment) *(.eh_frame) *(.rel.eh_frame) }
}
