/*
 * rv32.ld -- the memory of the tests on bare-metal RISC-V at rv32 with
 * newlib (tools/riscv/riscv.py --toolchain ncc-1.0.11, VERIFY-276): the
 * program from 0x80000000, where QEMU's virt machine has its RAM and its
 * reset code jumps, start.S's code first; the stack at the top of the
 * 64 MB qemu.sh gives QEMU, the heap below it (sys.c). QEMU loads every
 * section where it is linked, so .data is not copied at start. gp, from
 * which GNU ld reaches the data near it, 2 KB into the small data.
 */
MEMORY
{
    RAM (rwx) : ORIGIN = 0x80000000, LENGTH = 64M
}
ENTRY(canon_riscv_start)
SECTIONS
{
    .text : {
        KEEP(*(.text.canon_start))
        *(.text .text.*)
    } > RAM
    .rodata : {
        *(.rodata .rodata.*) *(.srodata .srodata.*)
        . = ALIGN(8);
        __preinit_array_start = .; KEEP(*(.preinit_array)) __preinit_array_end = .;
        __init_array_start = .; KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array)) __init_array_end = .;
        __fini_array_start = .; KEEP(*(SORT(.fini_array.*))) KEEP(*(.fini_array)) __fini_array_end = .;
    } > RAM
    .data : { *(.data .data.*) } > RAM
    .sdata : {
        __global_pointer$ = . + 0x800;
        *(.sdata .sdata.*)
    } > RAM
    .bss (NOLOAD) : {
        . = ALIGN(8);
        __bss_start = .;
        *(.sbss .sbss.* .scommon) *(.bss .bss.*) *(COMMON)
        . = ALIGN(8);
        __bss_end = .;
    } > RAM
    . = ALIGN(16);
    end = .;
    PROVIDE(_end = .);
    __stack_top = ORIGIN(RAM) + LENGTH(RAM);
}
