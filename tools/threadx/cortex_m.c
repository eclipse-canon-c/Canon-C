/*
 * cortex_m.c -- what a ThreadX application gives ThreadX's Cortex-M ports,
 * here on each core Canon-C's tests run under QEMU and on the
 * NUCLEO-F446RE: _tx_initialize_low_level, and the tick's SysTick_Handler
 * (tools/threadx/adapter.py; VERIFY-323, VERIFY-324, VERIFY-325).
 *
 * The programs start as Canon-C's tests under QEMU do, from
 * tools/cortexm/startup.c, linked by tools/cortexm/cortexm.ld, whose
 * vector table takes a program's own PendSV_Handler and SysTick_Handler:
 * ThreadX's port gives the first (its tx_thread_schedule.S), this file the
 * second. main's tx_kernel_enter() calls _tx_initialize_low_level before
 * anything else of ThreadX. As ThreadX's examples for the ports do (each
 * port's gnu/example_build/tx_initialize_low_level.S), but in C,
 * and without the DWT's cycle counter, which QEMU does not model and a
 * Cortex-M0 has not, it turns interrupts off; gives
 * tx_application_define() the first byte after .bss, cortexm.ld's end;
 * starts SysTick at TX_TIMER_TICKS_PER_SECOND from the processor's clock,
 * CANON_THREADX_CLOCK_HZ, which the build gives for its board; and gives
 * SysTick priority 0x40 and PendSV the lowest, 0xFF, as the ports require
 * (a Cortex-M0 keeps their top two bits: 0x40 and 0xC0). ThreadX's
 * scheduler turns interrupts on as it starts the first thread.
 *
 * newlib's heap starts at end too: the programs here keep their ThreadX
 * objects, pools and stacks in static arrays, and leave the memory
 * tx_application_define() is given unused. A program that gives it to
 * ThreadX must keep newlib's heap from it.
 */
#include "tx_api.h"

#ifndef CANON_THREADX_CLOCK_HZ
#error "CANON_THREADX_CLOCK_HZ: the processor's clock in Hz, which SysTick counts"
#endif

#define SHPR3    (*(volatile ULONG*) 0xE000ED20UL)
#define SYST_CSR (*(volatile ULONG*) 0xE000E010UL)
#define SYST_RVR (*(volatile ULONG*) 0xE000E014UL)
#define SYST_CVR (*(volatile ULONG*) 0xE000E018UL)

/* ThreadX's own: the first two as tx_initialize.h declares them, a header
 * an application does not include; the third defined in the port's
 * tx_timer_interrupt.S, and declared nowhere in C. */
extern VOID* _tx_initialize_unused_memory;
VOID _tx_initialize_low_level(VOID);
VOID _tx_timer_interrupt(VOID);

extern char end[];                      /* cortexm.ld */

void SysTick_Handler(void);

VOID _tx_initialize_low_level(VOID)
{
    __asm volatile ("cpsid i" ::: "memory");
    _tx_initialize_unused_memory = (VOID*) end;
    SYST_CSR = 0u;
    SYST_CVR = 0u;
    SYST_RVR = (ULONG) ((CANON_THREADX_CLOCK_HZ / TX_TIMER_TICKS_PER_SECOND) - 1u);
    SYST_CSR = 7u;          /* the processor's clock, its interrupt, enabled */
    SHPR3 = 0x40FF0000u;    /* SysTick 0x40, PendSV 0xFF */
}

void SysTick_Handler(void)
{
    _tx_timer_interrupt();
}
