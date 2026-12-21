/*
 * cortexm.ld -- the memory of the tests under QEMU with newlib
 * (tools/cortexm/cortexm.py, VERIFY-089): 4 MB of code at 0x00000000 and
 * 4 MB of RAM at 0x20000000, which mps2-an386 has and the micro:bit is
 * given (its nRF51's sram-size and flash-size); or, where cortexm.py
 * defines __canon_flash, __canon_flash_size, __canon_ram and
 * __canon_ram_size, the memory they give (VERIFY-303: the Armv8-M boards,
 * their Secure aliases; VERIFY-324: the NUCLEO-F446RE's, for ThreadX's
 * programs, tools/threadx/). .data runs in RAM and is kept in flash, where
 * a board's start finds it: startup.c copies it before main, under QEMU
 * as on a board.
 */
MEMORY
{
    FLASH (rx)  : ORIGIN = DEFINED(__canon_flash) ? __canon_flash : 0x00000000,
                  LENGTH = DEFINED(__canon_flash_size) ? __canon_flash_size : 4M
    RAM   (rwx) : ORIGIN = DEFINED(__canon_ram) ? __canon_ram : 0x20000000,
                  LENGTH = DEFINED(__canon_ram_size) ? __canon_ram_size : 4M
}
ENTRY(canon_reset_handler)
SECTIONS
{
    .vectors : { KEEP(*(.vectors)) } > FLASH
    .text : {
        *(.text*) *(.rodata*)
        KEEP(*(.init)) KEEP(*(.fini))
        . = ALIGN(4);
        __preinit_array_start = .; KEEP(*(.preinit_array)) __preinit_array_end = .;
        __init_array_start = .; KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array)) __init_array_end = .;
        __fini_array_start = .; KEEP(*(SORT(.fini_array.*))) KEEP(*(.fini_array)) __fini_array_end = .;
    } > FLASH
    .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } > FLASH
    .ARM.exidx : {
        __exidx_start = .;
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
        __exidx_end = .;
    } > FLASH
    .data : ALIGN(4) {
        __data_start__ = .;
        *(.data*)
        . = ALIGN(4);
        __data_end__ = .;
    } > RAM AT> FLASH
    __data_load__ = LOADADDR(.data);
    .bss (NOLOAD) : {
        . = ALIGN(4);
        __bss_start__ = .;
        *(.bss*) *(COMMON)
        . = ALIGN(4);
        __bss_end__ = .;
    } > RAM
    . = ALIGN(8);
    end = .;
    PROVIDE(_end = .);
    __stack_top = ORIGIN(RAM) + LENGTH(RAM);
}
