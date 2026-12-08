/*
 * start.S -- the start of the tests on MIPS (tools/mips/mips.py,
 * VERIFY-209): the M4K's code and the R3000's, on QEMU's malta.
 *
 * QEMU loads the program where it is linked (mips.ld) and its own boot
 * code jumps to the entry, canon_mips_start, in kernel mode, in the
 * error level of a reset, with the boot vectors. This file sets Status:
 * kernel mode, interrupts off, the error and exception levels cleared, the
 * vectors in RAM, and, at a hard-float core, the FPU on (CU1) with its
 * control register cleared, round to nearest and no trap enabled. It copies
 * the vector of the general exception to 0x80000180, where a MIPS32 CPU
 * takes one; any exception goes to canon_mips_fault (sys.c), which
 * writes its cause and EPC and ends the run with exit status 70. Then
 * $gp, for the small data; the stack, below the top of RAM; and
 * canon_mips_main (sys.c).
 *
 * The file is built with the core's flags, MIPS I's at the R3000, whose
 * code has no MIPS32 instruction; QEMU has no model of a cache, and
 * nothing here writes back or invalidates one.
 */
#define STATUS_CU1 0x20000000          /* coprocessor 1, the FPU, usable */
#define VECTOR     0x80000180          /* the general exception's, BEV 0 */

	.section .text.canon_start, "ax"
	.globl	canon_mips_start
	.ent	canon_mips_start
canon_mips_start:
#if defined(__mips_hard_float)
	li	$8, STATUS_CU1
#else
	move	$8, $0
#endif
	mtc0	$8, $12
	nop
	nop

	/* The vector: four words, copied. */
	la	$8, canon_mips_vector
	la	$9, canon_mips_vector_end
	li	$10, VECTOR
1:	lw	$11, 0($8)
	sw	$11, 0($10)
	addiu	$8, $8, 4
	addiu	$10, $10, 4
	bne	$8, $9, 1b

	la	$28, _gp
	la	$29, __stack_top
	addiu	$29, $29, -32           /* o32's argument area, aligned */
	move	$30, $0
#if defined(__mips_hard_float)
	ctc1	$0, $31
#endif
	jal	canon_mips_main
	li	$4, 71                  /* canon_mips_main does not return */
	jal	_exit
	.end	canon_mips_start

	.set	push
	.set	noreorder
	.set	noat
canon_mips_vector:
	lui	$26, %hi(canon_mips_exception)
	addiu	$26, $26, %lo(canon_mips_exception)
	jr	$26
	nop
canon_mips_vector_end:
	.set	pop

/* Any exception: its Cause, EPC and BadVAddr to canon_mips_fault, on a
 * stack of its own. */
	.ent	canon_mips_exception
canon_mips_exception:
	la	$29, canon_mips_fault_stack + 4096 - 32
	mfc0	$4, $13
	mfc0	$5, $14
	mfc0	$6, $8
	jal	canon_mips_fault
	.end	canon_mips_exception

	.bss
	.align	3
canon_mips_fault_stack:
	.space	4096
