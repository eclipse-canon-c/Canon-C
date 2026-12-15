/*
 * start.S -- the start of the tests on bare-metal RISC-V with newlib
 * (tools/riscv/riscv.py --toolchain ncc-1.0.11, VERIFY-276): NCC's GCC and
 * newlib, Gaisler's toolchain for NOEL-V, on QEMU's virt machine.
 *
 * QEMU, given no firmware (-bios none, qemu.sh), loads the program at its
 * load addresses, in RAM from 0x80000000, and its reset code jumps to
 * 0x80000000, canon_riscv_start, in machine mode. This file reads misa,
 * for the probe; points every trap at canon_riscv_trap, which hands its
 * cause, address and value to canon_riscv_fault (sys.c), on a stack of
 * its own, in machine mode; and runs the program:
 *
 *   rv32  in machine mode, where it is linked (rv32.ld): RAM from
 *         0x80000000;
 *   rv64  in supervisor mode, at addresses from 0x40000000, which one
 *         1 GB page of Sv39 maps onto RAM from 0x80000000 (rv64.ld): a
 *         library compiled for addresses below 2 GB, GCC's medlow code
 *         model, which makes the address of its data with lui,
 *         sign-extended at 64 bits, reaches the program there, and QEMU's
 *         virt machine has no RAM below 0x80000000. NCC 1.0.4's 64-bit
 *         libraries were so compiled, NCC 1.0.11's libc.a is not
 *         (VERIFY-276's run); the run is kept as it ran (VERIFY-277). One
 *         PMP entry opens all of memory to supervisor mode, and every
 *         trap stays with machine mode.
 *
 * Then gp, from which GNU ld reaches the data near it; the stack, at the
 * top of RAM; and canon_riscv_main (sys.c), given misa. Nothing here is
 * relaxed, for gp is not set until then; and at rv64 this code runs at
 * its physical addresses until supervisor mode, which lla, relative to
 * the PC, gives. canon_riscv_semihost is RISC-V's semihosting call: the
 * operation in a0, its arguments' block in a1, the result in a0.
 */
/* The CSR instructions, as .insn: binutils from 2.38 takes csrr and
 * csrw only for an architecture that names Zicsr, which an older -march
 * does not; .insn, the instruction's fields, both take. */
#define CSRR(rd, csr)   .insn i 0x73, 2, rd, x0, csr    /* csrrs rd, csr, x0 */
#define CSRW(csr, rs)   .insn i 0x73, 1, x0, rs, csr    /* csrrw x0, csr, rs */
#define CSRS(csr, rs)   .insn i 0x73, 2, x0, rs, csr    /* csrrs x0, csr, rs */
#define CSRC(csr, rs)   .insn i 0x73, 3, x0, rs, csr    /* csrrc x0, csr, rs */
#define MSTATUS         0x300
#define MISA            0x301
#define MEDELEG         0x302
#define MIDELEG         0x303
#define MIE             0x304
#define MTVEC           0x305
#define MEPC            0x341
#define MCAUSE          0x342
#define MTVAL           0x343
#define PMPCFG0         0x3a0
#define PMPADDR0        0x3b0
#define SATP            0x180

#define MSTATUS_MPP     (3 << 11)
#define MSTATUS_MPP_S   (1 << 11)
#define MSTATUS_FS      (1 << 13)       /* the FPU on, its state Initial */
#define SATP_SV39       8
#define VIRT_OFFSET     0x40000000      /* at rv64, physical less virtual */

	.option	norelax

	.section .text.canon_start, "ax"
	.globl	canon_riscv_start
	.type	canon_riscv_start, @function
canon_riscv_start:
	CSRW(MIE, zero)
	lla	t0, canon_riscv_trap
	CSRW(MTVEC, t0)
	CSRR(s0, MISA)
#if defined(__riscv_flen)
	li	t0, MSTATUS_FS
	CSRS(MSTATUS, t0)
	fscsr	zero
#endif
#if __riscv_xlen == 32
	lla	gp, __global_pointer$
	lla	sp, __stack_top
	mv	a0, s0
	call	canon_riscv_main
#else
	/* PMP entry 0: a naturally aligned region of the whole address
	   space, readable, writable and executable. */
	li	t0, -1
	CSRW(PMPADDR0, t0)
	li	t0, 0x1f
	CSRW(PMPCFG0, t0)
	/* Sv39, from the page table's physical address. */
	lla	t0, canon_riscv_page_table
	srli	t0, t0, 12
	li	t1, SATP_SV39
	slli	t1, t1, 60
	or	t0, t0, t1
	CSRW(SATP, t0)
	sfence.vma
	CSRW(MEDELEG, zero)
	CSRW(MIDELEG, zero)
	li	t0, MSTATUS_MPP
	CSRC(MSTATUS, t0)
	li	t0, MSTATUS_MPP_S
	CSRS(MSTATUS, t0)
	/* mret to supervisor mode, at the virtual address of 1f. */
	lla	t0, 1f
	li	t1, VIRT_OFFSET
	sub	t0, t0, t1
	CSRW(MEPC, t0)
	mv	a0, s0
	mret
1:	lla	gp, __global_pointer$
	lla	sp, __stack_top
	call	canon_riscv_main
#endif
2:	j	2b				/* canon_riscv_main does not return */
	.size	canon_riscv_start, . - canon_riscv_start

/* Any trap, from either mode, in machine mode: at rv64 at its physical
 * address, where lla gives the stack's. */
	.text
	.balign	4
	.globl	canon_riscv_trap
	.type	canon_riscv_trap, @function
canon_riscv_trap:
	lla	sp, canon_riscv_trap_stack + 2048
	CSRR(a0, MCAUSE)
	CSRR(a1, MEPC)
	CSRR(a2, MTVAL)
	call	canon_riscv_fault
3:	j	3b
	.size	canon_riscv_trap, . - canon_riscv_trap

/* The three instructions QEMU takes for a semihosting call, uncompressed
 * and in one page: aligned to 16 bytes. */
	.balign	16
	.globl	canon_riscv_semihost
	.type	canon_riscv_semihost, @function
	.option	push
	.option	norvc
canon_riscv_semihost:
	slli	zero, zero, 0x1f
	ebreak
	srai	zero, zero, 0x7
	ret
	.option	pop
	.size	canon_riscv_semihost, . - canon_riscv_semihost

#if __riscv_xlen == 64
/* Sv39's root table: virtual 0x40000000 to 0x7fffffff, a 1 GB leaf onto
 * physical 0x80000000; valid, readable, writable, executable, accessed
 * and dirty. Nothing else is mapped. */
	.section .rodata.canon_page_table, "a"
	.balign	4096
canon_riscv_page_table:
	.dword	0
	.dword	((0x80000000 >> 12) << 10) | 0xcf
	.zero	510 * 8
#endif

	.section .bss.canon_trap_stack, "aw", @nobits
	.balign	16
canon_riscv_trap_stack:
	.zero	2048
