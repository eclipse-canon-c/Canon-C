/***************************************************************************
 * Copyright (C) 2026 Eclipse Canon-C contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * AI Disclosure: This file was largely AI-generated.
 * The AI-generated portions may be considered public domain (CC0-1.0)
 * and not subject to the project's licence. The human contributor has
 * reviewed and verified that the code is correct.
 *
 * SPDX-License-Identifier: MIT AND CC0-1.0
 **************************************************************************/

/*
 * riscv_trap.S -- the trap entry a ThreadX application gives ThreadX's
 * RISC-V ports, 32-bit and 64-bit (riscv_virt.c, which puts it in mtvec;
 * tools/threadx/adapter.py, VERIFY-326).
 *
 * An interrupt, the machine timer's, the only one riscv_virt.c turns on,
 * is taken as the ports' tx_initialize_low_level.S asks: a frame of
 * TX_RISCV_TRAP_FRAME_SIZE bytes on the stack it stopped, ra in the
 * frame's slot 28, _tx_thread_context_save, which goes over to the stack
 * interrupts run on, the tick, and _tx_thread_context_restore, which
 * returns to the thread it stopped or goes to one the tick made ready.
 *
 * Any other trap is a fault of the program, and the handler the C
 * library's start file set is the one to report it: picolibc's prints the
 * registers and ends the program with exit status 1. fault puts that
 * handler back in mtvec, turns the timer's interrupt off, and returns to
 * the instruction, which faults again, into it, every register as the
 * program left it.
 */
#include "tx_port.h"

#if __riscv_xlen == 64
#define STORE sd
#define LOAD  ld
#define SLOT  8
#else
#define STORE sw
#define LOAD  lw
#define SLOT  4
#endif

    .text
    .balign 4                       /* mtvec's low two bits are its mode */
    .globl  trap_entry
    .type   trap_entry, @function
trap_entry:
    csrw    mscratch, t0
    csrr    t0, mcause
    bgez    t0, fault               /* its top bit says an interrupt */
    csrr    t0, mscratch
    addi    sp, sp, -TX_RISCV_TRAP_FRAME_SIZE
    STORE   ra, 28 * SLOT(sp)
    call    _tx_thread_context_save
    call    timer_interrupt
    tail    _tx_thread_context_restore

fault:
    la      t0, start_mtvec
    LOAD    t0, 0(t0)
    csrw    mtvec, t0
    csrw    mie, zero
    csrr    t0, mscratch
    mret
    .size   trap_entry, . - trap_entry
