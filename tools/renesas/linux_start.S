/* tools/renesas/linux_start.S -- the start of a ColdFire test under QEMU's
 * Linux user mode (VERIFY-448). GCC's m68k-elf links no start file of its
 * own, leaving that to a board's linker script. Linux, and so QEMU, enters a
 * program with its stack pointer set; this ends the chain of frames and calls
 * canon_linux_main (linux_sys.c), which does not return. PowerPC's tests
 * start with psim_start.S, which does as much for them.
 */
	.section ".text"
	.globl	_start
	.type	_start, @function
_start:
	suba.l	%a6, %a6
	jsr	canon_linux_main
	illegal
	.size	_start, . - _start
