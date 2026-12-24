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
 * cortex_a9_cores.S -- the start of the four cores and the interrupt entry
 * a ThreadX application gives ThreadX's Cortex-A9 port for several cores
 * (cortex_a9.c; tools/threadx/adapter.py, VERIFY-343).
 *
 * QEMU starts every core at cores_start, the program's entry point. Core 0
 * goes to picolibc's start file, which clears .bss and calls main; the
 * others wait for cores_go, which _tx_initialize_low_level sets, then make
 * their stacks ready and go to _tx_thread_smp_initialize_wait, the port's.
 *
 * arm_irq_vector is where picolibc's vector table goes at an interrupt: the
 * start file has a weak one that ignores it. The table is Thumb code, and
 * the start file sets SCTLR.TE, which takes exceptions in Thumb state, on
 * core 0; core_modes sets it on each. The port is Arm code. An interrupt is
 * then taken as the port's readme_threadx.txt has it:
 * _tx_thread_context_save, which returns to __tx_irq_processing_return, the
 * interrupt's work, and _tx_thread_context_restore, which returns to the
 * thread it stopped or goes to another. A fault stays with picolibc's
 * handlers, which print the registers and end the program with exit
 * status 1.
 */
    .syntax unified
    .text

    .balign 4
    .arm
    .globl  cores_start
    .type   cores_start, %function
cores_start:
    mrc     p15, 0, r4, c0, c0, 5       /* MPIDR: which core this is */
    ands    r4, r4, #3
    ldreq   r0, =_start
    bxeq    r0
    ldr     r0, =cores_go
1:  ldr     r1, [r0]
    cmp     r1, #0
    beq     1b
    dmb
    cpsid   if
    bl      core_modes
    ldr     sp, =core_stacks_top        /* 1024 bytes for each of the three: */
    sub     r4, r4, #1                  /* the port's scheduler uses none */
    sub     sp, sp, r4, lsl #10
    bl      core_interrupts
    b       _tx_thread_smp_initialize_wait
    .size   cores_start, . - cores_start
    .ltorg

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
    bl      interrupt
    b       _tx_thread_context_restore
    .size   arm_irq_vector, . - arm_irq_vector

/* Called with interrupts off, in Supervisor mode, on each core for itself:
 * its stack in IRQ mode, 4096 bytes, and the vector table, picolibc's, with
 * exceptions in Thumb state. r0 to r3 are the caller's to lose. */
    .balign 4
    .thumb
    .thumb_func
    .globl  core_modes
    .type   core_modes, %function
core_modes:
    bx      pc
    nop
    .arm
    mrc     p15, 0, r0, c0, c0, 5
    and     r0, r0, #3
    ldr     r1, =irq_stacks_top
    sub     r1, r1, r0, lsl #12
    cps     #0x12                       /* IRQ mode */
    mov     sp, r1
    cps     #0x13                       /* Supervisor mode */
    ldr     r1, =__vector_table
    mcr     p15, 0, r1, c12, c0, 0      /* VBAR */
    mrc     p15, 0, r1, c1, c0, 0       /* SCTLR */
    orr     r1, r1, #1 << 30            /* TE */
    mcr     p15, 0, r1, c1, c0, 0
    isb
    bx      lr
    .size   core_modes, . - core_modes
    .ltorg

/* As much as a program may use in an interrupt: outside_test.c prints there. */
    .bss
    .balign 8
    .space  4 * 4096
irq_stacks_top:
    .space  3 * 1024
core_stacks_top:
