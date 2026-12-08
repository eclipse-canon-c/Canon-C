/*
 * start.S -- start-up code for the tests on SPARC (tools/leon/leon.py):
 * LEON3 under QEMU's leon3_generic (VERIFY-207), and ERC32 under GDB's
 * simulator of it, SIS, built with -DCANON_ERC32 (VERIFY-208).
 *
 * QEMU loads the program where it is linked, in RAM at 0x40000000, and
 * its own boot code at 0 enables the UART and jumps to the entry,
 * canon_leon_start, in supervisor mode with traps off. SIS loads it where
 * it is linked, in RAM at 0x02000000, and sis.sh starts it there, at the
 * trap table's reset entry, which jumps to canon_leon_start, as a boot
 * PROM would; built for ERC32, canon_leon_start first sets the MEC up as
 * a boot PROM would: the watchdog off, 4 MB of RAM. This file gives the
 * trap table: the window overflow and underflow traps, which SPARC's
 * register windows need; the trap that flushes them, `ta 3`, which
 * newlib's setjmp uses; and every other trap, which ends the run with
 * exit status 70, its type and PC on the UART. Then it sets the processor
 * up, traps off while it does: interrupts masked (PIL 15), the FPU on,
 * the register windows counted, CWP 0 with window 1 invalid, the trap
 * table's base, the stack below the top of RAM; and calls
 * canon_leon_main (sys.c).
 *
 * canon_leon_halt ends the run: with traps off, `ta 0` puts a SPARC in
 * error mode, which QEMU's LEON3 takes as a request to shut down, and
 * at which SIS stops.
 */

#define NWINDOWS  8             /* LEON3 as QEMU models it, ERC32; checked at start */
#define PSR_ET    0x20
#define PSR_PS    0x40
#define PSR_S     0x80
#define PSR_PIL   0xf00
#define PSR_EF    0x1000
#if defined(CANON_ERC32)
#define UART_DATA 0x01f800e0    /* the MEC's UART A */
#define MEC       0x01f80000
#else
#define UART_DATA 0x80000100    /* the first APBUART */
#endif

#define TRAP(h)   sethi %hi(h), %l4; jmp %l4 + %lo(h); nop; nop
#define BAD       TRAP(canon_leon_bad_trap)

	.section .canon_traps, "ax"
	.align	4096
	.global	canon_leon_trap_table
canon_leon_trap_table:
	TRAP(canon_leon_start)			/* 0x00, reset */
	.rept	4
	BAD					/* 0x01 to 0x04 */
	.endr
	TRAP(canon_leon_window_overflow)	/* 0x05 */
	TRAP(canon_leon_window_underflow)	/* 0x06 */
	.rept	0x83 - 0x07
	BAD					/* 0x07 to 0x82 */
	.endr
	TRAP(canon_leon_flush_windows)		/* 0x83, ta 3 */
	.rept	0x100 - 0x84
	BAD					/* 0x84 to 0xff */
	.endr

	.text
	.align	4
	.global	canon_leon_start
	.type	canon_leon_start, #function
canon_leon_start:
	set	PSR_S | PSR_PS | PSR_PIL | PSR_EF, %g1
	wr	%g1, %psr			/* traps off, CWP 0 */
	nop; nop; nop
#if defined(CANON_ERC32)
	/* The MEC as a boot PROM leaves it: the watchdog off (its trap door,
	 * before it first expires), 4 MB of RAM and 1 MB of ROM, no wait
	 * states. */
	set	MEC, %g1
	st	%g0, [%g1 + 0x64]
	set	(3 << 18) | (4 << 10), %g2
	st	%g2, [%g1 + 0x10]
	st	%g0, [%g1 + 0x18]
#endif
	mov	-1, %g1				/* WIM keeps a bit a window */
	wr	%g1, %wim
	nop; nop; nop
	rd	%wim, %g1
	cmp	%g1, (1 << NWINDOWS) - 1
	bne	canon_leon_bad_windows
	nop
	mov	2, %g1				/* window 1 invalid */
	wr	%g1, %wim
	nop; nop; nop
	set	canon_leon_trap_table, %g1
	wr	%g1, %tbr
	nop; nop; nop
	set	__stack_top, %g1
	sub	%g1, 96, %sp
	mov	%g0, %fp
	set	canon_leon_fsr, %g1		/* round to nearest, no FP trap */
	ld	[%g1], %fsr
	nop
	rd	%psr, %g1			/* traps on */
	or	%g1, PSR_ET, %g1
	wr	%g1, %psr
	nop; nop; nop
	call	canon_leon_main
	nop
	call	_exit
	mov	71, %o0
	.size	canon_leon_start, . - canon_leon_start

/* Window overflow: a save found the next window invalid. The window
 * beyond it, the oldest in use, goes to its frame on the stack, and WIM
 * moves one window on. %l1 and %l2: the save's PC and nPC. */
canon_leon_window_overflow:
	rd	%wim, %l3
	mov	%g1, %l7
	srl	%l3, 1, %g1
	sll	%l3, NWINDOWS - 1, %l4
	or	%l4, %g1, %g1			/* WIM rotated right by one */
	save					/* into the window to keep */
	wr	%g1, %wim
	nop; nop; nop
	std	%l0, [%sp + 0]
	std	%l2, [%sp + 8]
	std	%l4, [%sp + 16]
	std	%l6, [%sp + 24]
	std	%i0, [%sp + 32]
	std	%i2, [%sp + 40]
	std	%i4, [%sp + 48]
	std	%i6, [%sp + 56]
	restore					/* back to the trap window */
	mov	%l7, %g1
	jmp	%l1				/* the save again */
	rett	%l2

/* Window underflow: a restore found the next window invalid. It is
 * loaded from its frame on the stack, and WIM moves one window back. */
canon_leon_window_underflow:
	rd	%wim, %l3
	sll	%l3, 1, %l4
	srl	%l3, NWINDOWS - 1, %l5
	or	%l5, %l4, %l5			/* WIM rotated left by one */
	wr	%l5, %wim
	nop; nop; nop
	restore					/* two windows up, to the one */
	restore					/* to load */
	ldd	[%sp + 0], %l0
	ldd	[%sp + 8], %l2
	ldd	[%sp + 16], %l4
	ldd	[%sp + 24], %l6
	ldd	[%sp + 32], %i0
	ldd	[%sp + 40], %i2
	ldd	[%sp + 48], %i4
	ldd	[%sp + 56], %i6
	save					/* back to the trap window */
	save
	jmp	%l1				/* the restore again */
	rett	%l2

/* ta 3: each window of the callers in registers, above the trapping
 * code's, to its frame on the stack; then WIM marks the window above the
 * trapping code's invalid, so that a restore loads it from the stack.
 * WIM is 0 while the windows are walked, so that nothing traps; only
 * globals hold the walk, the other windows' locals being in use. */
canon_leon_flush_windows:
	mov	%g1, %l3
	mov	%g2, %l5
	mov	%g3, %l6
	mov	%g4, %l7
	rd	%psr, %l0
	rd	%wim, %g1			/* g1: WIM as it was */
	wr	%g0, %wim
	nop; nop; nop
	and	%l0, 0x1f, %g2			/* g2: the window we are in */
	restore					/* the trapping code's */
	add	%g2, 1, %g2
	and	%g2, NWINDOWS - 1, %g2
	mov	1, %g3				/* g3: restores made */
1:	add	%g2, 1, %g4			/* the window above */
	and	%g4, NWINDOWS - 1, %g4
	srl	%g1, %g4, %g4
	andcc	%g4, 1, %g0
	bne	2f				/* the invalid one: no more */
	nop
	restore
	add	%g2, 1, %g2
	and	%g2, NWINDOWS - 1, %g2
	add	%g3, 1, %g3
	std	%l0, [%sp + 0]
	std	%l2, [%sp + 8]
	std	%l4, [%sp + 16]
	std	%l6, [%sp + 24]
	std	%i0, [%sp + 32]
	std	%i2, [%sp + 40]
	std	%i4, [%sp + 48]
	std	%i6, [%sp + 56]
	ba	1b
	nop
2:	save					/* back down to the trap window */
	subcc	%g3, 1, %g3
	bne	2b
	nop
	and	%l0, 0x1f, %g2			/* invalid: the trap window + 2 */
	add	%g2, 2, %g2
	and	%g2, NWINDOWS - 1, %g2
	mov	1, %g4
	sll	%g4, %g2, %g4
	wr	%g4, %wim
	nop; nop; nop
	mov	%l3, %g1
	mov	%l5, %g2
	mov	%l6, %g3
	mov	%l7, %g4
	jmp	%l2				/* after the ta */
	rett	%l2 + 4

/* Any other trap: its type and PC on the UART, and exit status 70.
 * Traps are off in a trap handler; it uses the trap window alone. */
canon_leon_bad_trap:
	set	UART_DATA, %l5
	set	canon_leon_msg_trap, %l6
	call	canon_leon_puts_l6		/* a leaf: no save */
	rd	%tbr, %l3
	srl	%l3, 4, %l3
	and	%l3, 0xff, %l3
	sll	%l3, 24, %l3
	mov	2, %l0
	call	canon_leon_puthex_l3
	nop
	set	canon_leon_msg_at, %l6
	call	canon_leon_puts_l6
	nop
	mov	%l1, %l3
	mov	8, %l0
	call	canon_leon_puthex_l3
	nop
	set	canon_leon_msg_exit70, %l6
	call	canon_leon_puts_l6
	nop
	ta	0				/* traps off: the run stops */
	ba	.
	nop

canon_leon_bad_windows:
	set	UART_DATA, %l5
	set	canon_leon_msg_windows, %l6
	call	canon_leon_puts_l6
	nop
	set	canon_leon_msg_exit70, %l6
	call	canon_leon_puts_l6
	nop
	ta	0
	ba	.
	nop

/* Leaves for the two above, in the caller's window: the string at %l6,
 * or the top %l0 hex digits of %l3, to the UART at %l5. %o7 is the
 * return address; %l7 is scratch. */
canon_leon_puts_l6:
	ldub	[%l6], %l7
	tst	%l7
	be	1f
	nop
	st	%l7, [%l5]
	ba	canon_leon_puts_l6
	add	%l6, 1, %l6
1:	retl
	nop

canon_leon_puthex_l3:
	srl	%l3, 28, %l7
	add	%l7, 48, %l7			/* '0' */
	cmp	%l7, 57				/* '9' */
	ble	1f
	nop
	add	%l7, 39, %l7			/* to 'a' */
1:	st	%l7, [%l5]
	sll	%l3, 4, %l3
	subcc	%l0, 1, %l0
	bne	canon_leon_puthex_l3
	nop
	retl
	nop

/* The end of a run, from _exit (sys.c): traps off, then ta 0, which QEMU
 * takes as a shutdown and SIS as the end of the program. */
	.global	canon_leon_halt
	.type	canon_leon_halt, #function
canon_leon_halt:
	rd	%psr, %g1
	andn	%g1, PSR_ET, %g1
	wr	%g1, %psr
	nop; nop; nop
	ta	0
	ba	.
	nop
	.size	canon_leon_halt, . - canon_leon_halt

	.section .rodata
canon_leon_msg_trap:
	.asciz	"\ncanon-leon: trap 0x"
canon_leon_msg_at:
	.asciz	" at 0x"
canon_leon_msg_exit70:
	.asciz	"\ncanon-leon exit 70\n"
canon_leon_msg_windows:
	.asciz	"\ncanon-leon: not 8 register windows"

	.data
	.align	4
canon_leon_fsr:
	.word	0
