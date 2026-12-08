/*
 * mips.ld -- the memory of the tests on MIPS under QEMU's malta
 * (tools/mips/mips.py, VERIFY-209): the program in KSEG0 at 0x80100000,
 * above the page at 0x2000 where QEMU writes its boot environment; the
 * stack at the top of 64 MB of RAM, which QEMU is given with -m 64M, the
 * heap below it (sys.c). QEMU loads every section where it is linked, so
 * .data is not copied at start. $gp, which the small data are reached
 * through, as GCC's own scripts set it.
 */
MEMORY
{
    RAM (rwx) : ORIGIN = 0x80100000, LENGTH = 63M
}
ENTRY(canon_mips_start)
SECTIONS
{
    .text : {
        KEEP(*(.text.canon_start))
        *(.text*) *(.rodata*)
        KEEP(*(.init)) KEEP(*(.fini))
        . = ALIGN(4);
        __preinit_array_start = .; KEEP(*(.preinit_array)) __preinit_array_end = .;
        __init_array_start = .; KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array)) __init_array_end = .;
        __fini_array_start = .; KEEP(*(SORT(.fini_array.*))) KEEP(*(.fini_array)) __fini_array_end = .;
    } > RAM
    .data : { *(.data*) } > RAM
    . = ALIGN(16);
    _gp = . + 0x7ff0;
    .sdata : { *(.sdata*) *(.lit8) *(.lit4) } > RAM
    .bss (NOLOAD) : {
        . = ALIGN(8);
        __bss_start = .;
        *(.sbss*) *(.scommon) *(.bss*) *(COMMON)
        . = ALIGN(8);
        __bss_end = .;
    } > RAM
    . = ALIGN(8);
    end = .;
    PROVIDE(_end = .);
    __stack_top = 0x84000000;
}
