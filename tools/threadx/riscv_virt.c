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
 * riscv_virt.c -- what a ThreadX application gives ThreadX's RISC-V ports,
 * 32-bit and 64-bit, here on QEMU's virt machine: _tx_initialize_low_level,
 * and the machine timer's interrupt, ThreadX's tick, which riscv_trap.S
 * takes (tools/threadx/adapter.py, VERIFY-326).
 *
 * The programs start as Canon-C's tests on the virt machine do
 * (tools/riscv/), in machine mode, from picolibc's semihosting start file,
 * linked by its picolibc.ld. main's tx_kernel_enter() calls
 * _tx_initialize_low_level before anything else of ThreadX. As ThreadX's
 * examples for the ports do (each port's
 * gnu/example_build/qemu_virt/tx_initialize_low_level.S and hwtimer.c),
 * but in C, and without the serial port and the interrupt controller they
 * set up, which nothing here uses, it turns interrupts off; gives the port
 * the stack interrupts run on, main's, below the frames in use; gives
 * tx_application_define() the first byte after .bss, picolibc.ld's _end;
 * has riscv_trap.S take every trap, and keeps the handler the start file
 * set, which riscv_trap.S gives the program's faults; and starts the
 * machine timer at TX_TIMER_TICKS_PER_SECOND, its interrupt the only one
 * turned on. ThreadX's scheduler turns interrupts on as it starts the first
 * thread.
 *
 * picolibc's heap starts at _end too: the programs here keep their ThreadX
 * objects, pools and stacks in static arrays, and leave the memory
 * tx_application_define() is given unused. A program that gives it to
 * ThreadX must keep picolibc's heap from it.
 */
#include <stdint.h>

#include "tx_api.h"

/* The virt machine's core-local interruptor (QEMU's hw/riscv/virt.c):
 * mtime, which counts at 10 MHz, and hart 0's mtimecmp, 64 bits each, here
 * two words each at both widths, the low one first. */
#define MTIME    ((volatile uint32_t*) 0x0200BFF8UL)
#define MTIMECMP ((volatile uint32_t*) 0x02004000UL)
#define MTIME_HZ 10000000u
#define TICK     ((uint32_t) (MTIME_HZ / TX_TIMER_TICKS_PER_SECOND))

/* ThreadX's own: the first two as tx_thread.h and tx_initialize.h declare
 * them, headers an application does not include; the last defined in the
 * port's tx_timer_interrupt.S, and declared nowhere in C. */
extern VOID* _tx_thread_system_stack_ptr;
extern VOID* _tx_initialize_unused_memory;
VOID _tx_initialize_low_level(VOID);
VOID _tx_timer_interrupt(VOID);

extern char _end[];             /* picolibc.ld */

void trap_entry(void);          /* riscv_trap.S; the two below are for it */
void timer_interrupt(void);
extern uintptr_t start_mtvec;

uintptr_t start_mtvec;          /* mtvec as the start file set it */

static uint64_t next_tick;      /* what mtimecmp holds */

static uint64_t now(void)
{
    uint32_t high;
    uint32_t low;

    do {
        high = MTIME[1];
        low = MTIME[0];
    } while (MTIME[1] != high);
    return ((uint64_t) high << 32) | low;
}

/* mtimecmp in two words, in the order the privileged specification gives:
 * of the two values on the way, the first is no earlier than the old one,
 * the second no earlier than the new. */
static void interrupt_at(uint64_t time)
{
    MTIMECMP[0] = UINT32_MAX;
    MTIMECMP[1] = (uint32_t) (time >> 32);
    MTIMECMP[0] = (uint32_t) time;
}

VOID _tx_initialize_low_level(VOID)
{
    VOID* sp;

    __asm__ volatile ("csrci mstatus, 8");                      /* MIE */
    __asm__ volatile ("mv %0, sp" : "=r" (sp));
    _tx_thread_system_stack_ptr = sp;
    _tx_initialize_unused_memory = (VOID*) _end;
    __asm__ volatile ("csrr %0, mtvec" : "=r" (start_mtvec));
    __asm__ volatile ("csrw mtvec, %0" : : "r" (trap_entry));
    next_tick = now() + TICK;
    interrupt_at(next_tick);
    __asm__ volatile ("csrw mie, %0" : : "r" (1UL << 7));       /* MTIE alone */
}

/* The next tick is due a period after this one was, or, if that has passed
 * too, a period from now: a tick missed is lost, as SysTick's are. */
void timer_interrupt(void)
{
    const uint64_t time = now();

    next_tick += TICK;
    if (next_tick <= time) {
        next_tick = time + TICK;
    }
    interrupt_at(next_tick);
    _tx_timer_interrupt();
}
