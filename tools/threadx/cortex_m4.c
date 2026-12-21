/*
 * cortex_m4.c -- what a ThreadX application gives ThreadX's Cortex-M4 port:
 * a vector table with the port's PendSV_Handler and the tick's
 * SysTick_Handler, and _tx_initialize_low_level; here for the adapter's
 * test and the guide's examples under QEMU's mps2-an386
 * (tools/threadx/adapter.py, VERIFY-323).
 *
 * The programs start as Canon-C's tests under QEMU do, from
 * tools/cortexm/startup.c, linked by tools/cortexm/cortexm.ld: the stack
 * from the vector table there, the FPU enabled, .bss zeroed, newlib's
 * semihosting handles opened, then main. main's tx_kernel_enter() calls
 * _tx_initialize_low_level, below, before anything else of ThreadX. As
 * ThreadX's example for the port does
 * (ports/cortex_m4/gnu/example_build/tx_initialize_low_level.S), but in C,
 * and without the DWT's cycle counter, which QEMU does not model, it turns
 * interrupts off; gives tx_application_define() the first byte after
 * .bss, cortexm.ld's end; points VTOR at the vector table below; starts
 * SysTick at TX_TIMER_TICKS_PER_SECOND from the processor's clock,
 * CANON_THREADX_CLOCK_HZ, 25 MHz on mps2-an386; and gives SysTick priority
 * 0x40 and PendSV the lowest, 0xFF, as the port requires. ThreadX's
 * scheduler turns interrupts on as it starts the first thread.
 *
 * newlib's heap starts at end too: the programs here keep their ThreadX
 * objects, pools and stacks in static arrays and leave the memory
 * tx_application_define() is given unused. A program that gives it to
 * ThreadX must keep newlib's heap from it.
 */
#include "tx_api.h"

#ifndef CANON_THREADX_CLOCK_HZ
#define CANON_THREADX_CLOCK_HZ 25000000UL
#endif

#define VTOR     (*(volatile ULONG*) 0xE000ED08UL)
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

extern void PendSV_Handler(void);       /* the port's tx_thread_schedule.S */
extern void __stack_top(void);          /* cortexm.ld, as startup.c declares it */
extern void canon_reset_handler(void);  /* tools/cortexm/startup.c */
extern void canon_fault_handler(void);  /* tools/cortexm/startup.c */
extern char end[];                      /* cortexm.ld */

void SysTick_Handler(void);

/* tools/cortexm/startup.c's table, with the port's PendSV_Handler and the
 * tick's SysTick_Handler in place of its fault handler for PendSV and
 * SysTick. VTOR takes a table aligned to its whole size, the exceptions
 * and every interrupt the device has, rounded up to a power of two: 512
 * bytes holds 16 exceptions and up to 112 interrupts. */
__attribute__((aligned(512)))
void (*const canon_threadx_vectors[16])(void) = {
    __stack_top, canon_reset_handler,
    canon_fault_handler, canon_fault_handler, canon_fault_handler,
    canon_fault_handler, canon_fault_handler, 0, 0, 0, 0,
    canon_fault_handler, canon_fault_handler, 0,
    PendSV_Handler, SysTick_Handler,
};

VOID _tx_initialize_low_level(VOID)
{
    __asm volatile ("cpsid i" ::: "memory");
    _tx_initialize_unused_memory = (VOID*) end;
    VTOR = (ULONG) canon_threadx_vectors;
    __asm volatile ("dsb\n\tisb" ::: "memory");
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
