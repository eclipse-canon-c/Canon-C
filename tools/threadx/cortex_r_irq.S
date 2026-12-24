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
 * cortex_r_irq.S -- the interrupt entry a ThreadX application gives
 * ThreadX's Cortex-R5 and Cortex-R52 ports, and the modes it needs
 * (cortex_r.c, which calls interrupt_modes; tools/threadx/adapter.py,
 * VERIFY-341).
 *
 * arm_irq_vector is where picolibc's vector table goes at an interrupt: the
 * start file has a weak one that ignores it. The table is Thumb code, and
 * the start file sets SCTLR.TE, which takes exceptions in Thumb state; the
 * ports are Arm code. An interrupt, the board timer's, the only one
 * cortex_r.c turns on, is then taken as the ports' examples take one:
 * _tx_thread_context_save, which returns to __tx_irq_processing_return, the
 * tick, and _tx_thread_context_restore, which returns to the thread it
 * stopped or goes to one the tick made ready. A fault stays with picolibc's
 * handlers, which print the registers and end the program with exit
 * status 1.
 */
    .syntax unified
    .text

    .balign 4
    .thumb
    .thumb_func
    .globl  arm_irq_vector
    .type   arm_irq_vector, %function
arm_irq_vector:
    bx      pc                          /* the next word, in Arm state */
    nop
    .arm
    b       _tx_thread_context_save
    .globl  __tx_irq_processing_return
__tx_irq_processing_return:
    bl      timer_interrupt
    b       _tx_thread_context_restore
    .size   arm_irq_vector, . - arm_irq_vector

/* Called with interrupts off. A Cortex-R52 starts at EL2, in Hyp mode, and
 * goes on here at EL1, in Supervisor mode, with the same stack and return
 * address, exceptions in Thumb state from the same table, at 0, and the
 * floating point the start file turned on; IRQ mode, of either core, gets
 * its stack. r0 to r3 and r12 are the caller's to lose. */
    .balign 4
    .thumb
    .thumb_func
    .globl  interrupt_modes
    .type   interrupt_modes, %function
interrupt_modes:
    bx      pc
    nop
    .arm
#if __ARM_ARCH == 8
    mrs     r0, cpsr
    and     r1, r0, #0x1F
    cmp     r1, #0x1A                   /* Hyp mode */
    bne     1f
    .arch_extension virt
    mov     r1, sp
    mov     r2, lr
    msr     sp_svc, r1
    msr     lr_svc, r2
    mov     r0, #0
    mcr     p15, 0, r0, c12, c0, 0      /* VBAR: the table */
    mrc     p15, 0, r0, c1, c0, 0       /* SCTLR, EL1's */
    orr     r0, r0, #1 << 30            /* TE */
    mcr     p15, 0, r0, c1, c0, 0
    mrc     p15, 0, r0, c1, c0, 2       /* CPACR: the FPU, for EL1 and EL0 */
    orr     r0, r0, #0xF << 20
    mcr     p15, 0, r0, c1, c0, 2
    mov     r0, #0xD3                   /* Supervisor mode, IRQ and FIQ off */
    msr     spsr_cxsf, r0
    adr     r0, 1f
    msr     elr_hyp, r0
    eret
1:
#endif
    cps     #0x12                       /* IRQ mode */
    ldr     sp, =irq_stack_top
    cps     #0x13                       /* Supervisor mode */
    bx      lr
    .size   interrupt_modes, . - interrupt_modes
    .ltorg

/* As much as a program may use in an interrupt: outside_test.c prints there. */
    .bss
    .balign 8
    .space  4096
irq_stack_top:
