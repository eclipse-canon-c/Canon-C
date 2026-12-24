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
 * cortex_r.c -- what a ThreadX application gives ThreadX's Cortex-R5 and
 * Cortex-R52 ports, here on QEMU's versatilepb board, which takes either
 * core: _tx_initialize_low_level, and the timer's interrupt, ThreadX's tick,
 * which cortex_r_irq.S takes (tools/threadx/adapter.py, VERIFY-341).
 *
 * The programs start as Canon-C's own tests on the two cores do
 * (tools/cortexr/), from picolibc's semihosting start file, linked by its
 * picolibc.ld with the vectors at address 0. main's tx_kernel_enter() calls
 * _tx_initialize_low_level before anything else of ThreadX. As ThreadX's
 * examples for the ports do (each port's gnu/example_build), it turns
 * interrupts off; has a Cortex-R52, which starts in Hyp mode, go on in
 * Supervisor mode, where the port's threads run; gives IRQ mode a stack of
 * its own; gives the port the stack its scheduler runs on, main's, below the
 * frames in use; gives tx_application_define() the first byte after .bss,
 * picolibc.ld's _end; and starts the board's timer at
 * TX_TIMER_TICKS_PER_SECOND, its interrupt the only one turned on.
 * ThreadX's scheduler turns interrupts on as it starts the first thread.
 *
 * picolibc's heap starts at _end too: the programs here keep their ThreadX
 * objects, pools and stacks in static arrays, and leave the memory
 * tx_application_define() is given unused. A program that gives it to
 * ThreadX must keep picolibc's heap from it.
 */
#include <stdint.h>

#include "tx_api.h"

/* The board's first timer, one of two in an SP804 whose clock is 1 MHz, and
 * its interrupt controller, a PL190 (QEMU's hw/arm/versatilepb.c). */
#define TIMER_LOAD    (*(volatile uint32_t*) 0x101E2000UL)
#define TIMER_CONTROL (*(volatile uint32_t*) 0x101E2008UL)
#define TIMER_CLEAR   (*(volatile uint32_t*) 0x101E200CUL)
#define VIC_ENABLE    (*(volatile uint32_t*) 0x10140010UL)
#define TIMER_HZ      1000000u
#define TIMER_ON      0xE2u         /* enabled, periodic, interrupts, 32 bits */
#define TIMER_IRQ     4u

/* ThreadX's own: the first two as tx_thread.h and tx_initialize.h declare
 * them, headers an application does not include; the last defined in the
 * port's tx_timer_interrupt.S, and declared nowhere in C. */
extern VOID* _tx_thread_system_stack_ptr;
extern VOID* _tx_initialize_unused_memory;
VOID _tx_initialize_low_level(VOID);
VOID _tx_timer_interrupt(VOID);

extern char _end[];             /* picolibc.ld */

void interrupt_modes(void);     /* cortex_r_irq.S; the one below is for it */
void timer_interrupt(void);

VOID _tx_initialize_low_level(VOID)
{
    VOID* sp;

    __asm__ volatile ("cpsid if" : : : "memory");
    interrupt_modes();
    __asm__ volatile ("mov %0, sp" : "=r" (sp));
    _tx_thread_system_stack_ptr = sp;
    _tx_initialize_unused_memory = (VOID*) _end;
    TIMER_CONTROL = 0u;
    TIMER_LOAD = TIMER_HZ / TX_TIMER_TICKS_PER_SECOND;
    TIMER_CONTROL = TIMER_ON;
    VIC_ENABLE = 1u << TIMER_IRQ;
}

void timer_interrupt(void)
{
    TIMER_CLEAR = 1u;
    _tx_timer_interrupt();
}

#ifdef TX_ENABLE_VFP_SUPPORT
/* With an FPU the ports keep the floating-point registers of those threads
 * alone that call tx_thread_vfp_enable(), as a thread must before it uses
 * them, in printf("%f") too. Every thread here does before anything else,
 * by the linker: under --wrap=_tx_thread_shell_entry, the function ThreadX
 * starts each thread at comes here first, in Arm state, as the port starts
 * it. */
VOID __wrap__tx_thread_shell_entry(VOID);
VOID __real__tx_thread_shell_entry(VOID);

__attribute__((target("arm"))) VOID __wrap__tx_thread_shell_entry(VOID)
{
    tx_thread_vfp_enable();
    __real__tx_thread_shell_entry();
}
#endif
