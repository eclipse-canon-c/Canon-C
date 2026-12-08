/*
 * start.S -- the start of the tests on ESP8266's core, Xtensa's LX106,
 * under QEMU's sim machine (tools/xtensa/xtensa.py, VERIFY-210).
 *
 * QEMU loads the program where it is linked (xtensa.ld), then resets the
 * processor, which starts at the LX106's reset vector, 0x50000000, in the
 * machine's system ROM: canon_xtensa_reset, there, jumps to
 * canon_xtensa_start. picolibc's own start file, _start, which it then
 * jumps to, copies .data, zeroes .bss, runs the constructors, main and
 * exit, but sets no stack, which a boot ROM would have; this file sets
 * it, at the top of RAM, and VECBASE, at its vector table, and PS: user
 * mode for exceptions, which then go to the user vector, interrupts off.
 * Any exception, at the kernel, user or double exception vector, goes to
 * canon_xtensa_fault (sys.c), with its cause, EPC1 and EXCVADDR, which
 * ends the run with exit status 70.
 *
 * Built with --text-section-literals: each L32R's literal is in the same
 * section, before it, as L32R needs.
 */
#define PS_SETUP 0x2f                   /* UM, EXCM 0, INTLEVEL 15 */

	.section .canon_reset, "ax"
	.global	canon_xtensa_reset
canon_xtensa_reset:
	j	1f
	.align	4
.Lstart_addr:
	.word	canon_xtensa_start
1:	l32r	a0, .Lstart_addr
	jx	a0

	.section .text.canon_start, "ax"
	.literal_position
	.literal	.Lstack, __stack
	.literal	.Lvectors, canon_xtensa_vectors
	.literal	.Lstart, _start
	.align	4
	.global	canon_xtensa_start
canon_xtensa_start:
	l32r	a1, .Lstack
	l32r	a2, .Lvectors
	wsr.vecbase	a2
	movi	a2, PS_SETUP
	wsr.ps	a2
	rsync
	l32r	a0, .Lstart
	jx	a0

/* The vectors at VECBASE's offsets in the LX106: kernel 0x30, user 0x50,
 * double exception 0x70. */
	.section .text.canon_vectors, "ax"
	.align	1024
	.global	canon_xtensa_vectors
canon_xtensa_vectors:
	.org	canon_xtensa_vectors + 0x30
	j	canon_xtensa_exception
	.org	canon_xtensa_vectors + 0x50
	j	canon_xtensa_exception
	.org	canon_xtensa_vectors + 0x70
	j	canon_xtensa_exception
	.org	canon_xtensa_vectors + 0x100
	.literal_position
	.literal	.Lfault_stack, canon_xtensa_fault_stack + 4096 - 16
	.literal	.Lfault, canon_xtensa_fault
	.align	4
canon_xtensa_exception:
	l32r	a1, .Lfault_stack
	rsr.exccause	a2
	rsr.epc1	a3
	rsr.excvaddr	a4
	l32r	a0, .Lfault
	callx0	a0
1:	j	1b

	.bss
	.align	16
canon_xtensa_fault_stack:
	.space	4096
