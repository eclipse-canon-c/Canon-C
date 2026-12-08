/*
 * erc32.ld -- the memory of the tests on ERC32 under GDB's simulator of
 * it, SIS (tools/leon/leon.py, VERIFY-208): 4 MB of RAM at 0x02000000,
 * which start.S's set-up of the MEC gives; the trap table (start.S)
 * first, at its 4 KB boundary, where sis.sh starts the program. SIS
 * loads every section where it is linked, so .data is not copied at
 * start. The stack starts at the top of RAM.
 */
MEMORY
{
    RAM (rwx) : ORIGIN = 0x02000000, LENGTH = 4M
}
ENTRY(canon_leon_start)
SECTIONS
{
    .text : {
        KEEP(*(.canon_traps))
        *(.text*) *(.rodata*)
        KEEP(*(.init)) KEEP(*(.fini))
        . = ALIGN(4);
        __preinit_array_start = .; KEEP(*(.preinit_array)) __preinit_array_end = .;
        __init_array_start = .; KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array)) __init_array_end = .;
        __fini_array_start = .; KEEP(*(SORT(.fini_array.*))) KEEP(*(.fini_array)) __fini_array_end = .;
    } > RAM
    .data : { *(.data*) *(.sdata*) } > RAM
    .bss (NOLOAD) : {
        . = ALIGN(8);
        __bss_start = .;
        *(.bss*) *(.sbss*) *(COMMON)
        . = ALIGN(8);
        __bss_end = .;
    } > RAM
    . = ALIGN(8);
    end = .;
    PROVIDE(_end = .);
    __stack_top = ORIGIN(RAM) + LENGTH(RAM);
}
