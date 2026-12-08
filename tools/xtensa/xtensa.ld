/*
 * xtensa.ld -- the memory of the tests on the LX106 under QEMU's sim
 * machine (tools/xtensa/xtensa.py, VERIFY-210): the reset vector at
 * 0x50000000, in the machine's system ROM; the program in its system RAM
 * at 0x60000000, the vector table first, at a 1 KB boundary, and each
 * object's literals before its code, as L32R needs; the heap after the
 * program, to 1 MB below the top of 64 MB, where the stack is. QEMU loads
 * every section where it is linked, so that picolibc's start file copies
 * .data onto itself. The symbols are those picolibc's start file and
 * sbrk read.
 */
MEMORY
{
    rom (rx)  : ORIGIN = 0x50000000, LENGTH = 64K
    ram (rwx) : ORIGIN = 0x60000000, LENGTH = 64M
}
ENTRY(canon_xtensa_start)
SECTIONS
{
    .reset : { KEEP(*(.canon_reset)) } > rom
    .text : {
        KEEP(*(.text.canon_vectors))
        KEEP(*(.text.canon_start))
        *(.literal .text .literal.* .text.*)
        KEEP(*(.init)) KEEP(*(.fini))
    } > ram
    .rodata : {
        *(.rodata .rodata.*)
        . = ALIGN(4);
        __preinit_array_start = .; KEEP(*(.preinit_array)) __preinit_array_end = .;
        __init_array_start = .; KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array)) __init_array_end = .;
        __fini_array_start = .; KEEP(*(SORT(.fini_array.*))) KEEP(*(.fini_array)) __fini_array_end = .;
    } > ram
    .data : {
        __data_start = .;
        *(.data .data.*)
        . = ALIGN(4);
        __data_end = .;
    } > ram
    __data_source = LOADADDR(.data);
    __data_size = __data_end - __data_start;
    .bss (NOLOAD) : {
        . = ALIGN(8);
        __bss_start = .;
        *(.bss .bss.*) *(COMMON)
        . = ALIGN(8);
        __bss_end = .;
    } > ram
    __bss_size = __bss_end - __bss_start;
    __heap_start = ALIGN(16);
    __heap_end = ORIGIN(ram) + LENGTH(ram) - 0x100000;
    __stack = ORIGIN(ram) + LENGTH(ram);
    end = __heap_start;
}
