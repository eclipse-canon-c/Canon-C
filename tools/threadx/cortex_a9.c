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
 * cortex_a9.c -- what a ThreadX application gives ThreadX's Cortex-A9 port
 * for several cores, here the four of QEMU's vexpress-a9 board:
 * _tx_initialize_low_level; the interrupts, ThreadX's tick and the one a
 * core sends another; and sendSGI, by which the port sends it
 * (tools/threadx/adapter.py, VERIFY-343). cortex_a9_cores.S starts the
 * cores and takes the interrupts.
 *
 * Core 0 runs the program: picolibc's semihosting start file, linked by its
 * picolibc.ld, then main, whose tx_kernel_enter() calls
 * _tx_initialize_low_level before anything else of ThreadX. It turns
 * interrupts off; gives IRQ mode a stack of its own; turns the interrupt
 * controller on; gives tx_application_define() the first byte after .bss,
 * picolibc.ld's _end, as the port's tx_initialize_low_level.S does; and
 * starts core 0's private timer at TX_TIMER_TICKS_PER_SECOND. It then lets
 * the other cores go on to _tx_thread_smp_initialize_wait, the port's, where
 * they wait until core 0 starts the threads. The scheduler turns interrupts
 * on, on each core.
 *
 * The four cores of QEMU's board run at the same time, but it has no
 * caches: exclusive loads and stores, and with them the port's lock, work
 * there from the start. A real Cortex-A9 needs its MMU, its caches and the
 * SMP bit of its ACTLR set up first, on each core.
 *
 * What the port takes is from its own sources and its readme_threadx.txt.
 * Its example (gnu/example_build) also has files of Arm Limited's, under
 * Arm's own licence: nothing here is from them.
 *
 * picolibc's heap starts at _end too: the programs here keep their ThreadX
 * objects, pools and stacks in static arrays, and leave the memory
 * tx_application_define() is given unused. A program that gives it to
 * ThreadX must keep picolibc's heap from it.
 */
#include <stdint.h>

#include "tx_api.h"

/* The Cortex-A9's own peripherals, where vexpress-a9 has them (QEMU's
 * hw/arm/vexpress.c): a core's part of the interrupt controller, its
 * private timer, and the controller's part for all. A core's writes to
 * ENABLE, interrupts 0 to 31, are for itself. */
#define PERIPHERAL(offset) (*(volatile uint32_t*) (0x1E000000UL + (offset)))
#define GIC_CPU_CONTROL    PERIPHERAL(0x0100u)
#define GIC_CPU_PRIORITY   PERIPHERAL(0x0104u)
#define GIC_CPU_TAKE       PERIPHERAL(0x010Cu)
#define GIC_CPU_DONE       PERIPHERAL(0x0110u)
#define TIMER_LOAD         PERIPHERAL(0x0600u)
#define TIMER_CONTROL      PERIPHERAL(0x0608u)
#define TIMER_STATUS       PERIPHERAL(0x060Cu)
#define GIC_CONTROL        PERIPHERAL(0x1000u)
#define GIC_ENABLE         PERIPHERAL(0x1100u)
#define GIC_SEND           PERIPHERAL(0x1F00u)
#define TIMER_HZ           100000000u   /* in QEMU's a9mpcore, 10 ns a count */
#define TIMER_ON           0x7u         /* enabled, periodic, interrupts */
#define TIMER_ID           29u          /* a private timer's, on its own core */
#define NONE_ID            1023u        /* nothing was pending */

/* ThreadX's own: the first as tx_initialize.h declares it, a header an
 * application does not include; the second defined in the port's
 * tx_timer_interrupt.S, and declared nowhere in C. */
extern VOID* _tx_initialize_unused_memory;
VOID _tx_initialize_low_level(VOID);
VOID _tx_timer_interrupt(VOID);

extern char _end[];             /* picolibc.ld */

void core_modes(void);          /* cortex_a9_cores.S; the rest is for it, */
extern volatile uint32_t cores_go;
void core_interrupts(void);
void interrupt(void);
void sendSGI(ULONG id, ULONG cores, ULONG filter);     /* and for the port */

volatile uint32_t cores_go;     /* set, cores 1 to 3 go on */

/* On each core, for itself: the tick, which core 0's timer alone sends, and
 * what another core sends, interrupt 0, let through. */
void core_interrupts(void)
{
    GIC_ENABLE = (1u << TIMER_ID) | 1u;
    GIC_CPU_PRIORITY = 0xFFu;
    GIC_CPU_CONTROL = 1u;
}

VOID _tx_initialize_low_level(VOID)
{
    __asm__ volatile ("cpsid if" : : : "memory");
    core_modes();
    _tx_initialize_unused_memory = (VOID*) _end;
    GIC_CONTROL = 1u;
    core_interrupts();
    TIMER_LOAD = (TIMER_HZ / TX_TIMER_TICKS_PER_SECOND) - 1u;
    TIMER_CONTROL = TIMER_ON;
    __asm__ volatile ("dmb" : : : "memory");
    cores_go = 1u;
}

/* An interrupt another core sent needs nothing here: the port sends one when
 * it has given this core another thread, to which
 * _tx_thread_context_restore, which follows, goes. */
void interrupt(void)
{
    const uint32_t taken = GIC_CPU_TAKE;
    const uint32_t id = taken & 0x3FFu;

    if (id == TIMER_ID) {
        TIMER_STATUS = 1u;
        _tx_timer_interrupt();
    }
    if (id != NONE_ID) {
        GIC_CPU_DONE = taken;
    }
}

/* The port's _tx_thread_smp_core_preempt calls it, by this name. */
void sendSGI(ULONG id, ULONG cores, ULONG filter)
{
    __asm__ volatile ("dsb" : : : "memory");
    GIC_SEND = (filter << 24) | (cores << 16) | id;
}
