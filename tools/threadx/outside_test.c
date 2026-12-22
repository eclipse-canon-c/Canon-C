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
 * outside_test.c -- what integrations/threadx/canon_threadx.h's contract
 * handler does where a check fails in a thread, and where one fails outside
 * any, and what runs on after it (VERIFY-327).
 *
 * tools/threadx/adapter.py builds it five times on each port, WHERE the
 * place the check fails:
 *
 *   IN_THREAD      a thread, "victim";
 *   BEFORE_KERNEL  main, before tx_kernel_enter();
 *   AT_START_UP    tx_application_define();
 *   IN_INTERRUPT   the tick's interrupt, which has stopped a thread that did
 *                  nothing wrong;
 *   IN_TIMER       a timer's expiration function, which ThreadX's own timer
 *                  thread runs.
 *
 * Three witnesses, a thread, a timer's function and the tick's interrupt,
 * are seen to run before the failure, where there is a before. IN_THREAD is
 * the control: the victim is suspended, the three run on, and the program
 * says so and exits 0. In the other four everything stops: each witness
 * would say it runs on the first time it does, once the handler has made
 * the call below, and adapter.py, which waits 2 seconds, 200 ticks, after
 * the handler's last line and then stops the program, takes one more line,
 * or an exit, as a failure.
 *
 * In the last three the check that fails is ThreadX's own, on the usual
 * mistake there: a call that waits, which only a thread may make
 * (TX_WAIT_ERROR). In the first two it is the program's.
 *
 * What the handler calls after the hook is said too: this file puts its own
 * tx_thread_suspend and tx_interrupt_control before the header's, each of
 * which calls ThreadX's and says what it was given, the first time.
 *
 * The tick's interrupt runs its witness by the linker: under
 * --wrap=_tx_timer_interrupt the call that every port's tick makes, the
 * Linux port's, cortex_m.c's and riscv_virt.c's, comes to
 * __wrap__tx_timer_interrupt here, which calls ThreadX's first.
 *
 * Before tx_kernel_enter() the Linux port has not made the lock that stands
 * for its interrupts: the handler's first call to ThreadX after the hook
 * waits for it for good. The program stops there, the hook called, and says
 * nothing of its interrupts.
 */
#define CANON_CONTRACT_IMPL
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "tx_api.h"

#define IN_THREAD     0
#define BEFORE_KERNEL 1
#define AT_START_UP   2
#define IN_INTERRUPT  3
#define IN_TIMER      4

#ifndef WHERE
#error "WHERE: the place the check fails, one of the five above"
#endif

static const char* const places[] = {
    "in a thread", "before tx_kernel_enter()", "in tx_application_define()", "in an interrupt",
    "in a timer's function"
};

/* To the output at once, from a thread or an interrupt alike: no buffer, no
 * lock of the C library's. */
static void say(const char* text)
{
    size_t left = strlen(text);
    while (left > 0u) {
        const ssize_t written = write(1, text, left);
        if (written > 0) {
            text += written;
            left -= (size_t) written;
        } else if ((written == 0) || (errno != EINTR)) {
            break;
        }
    }
}

/* ---- what the handler calls after the hook ---- */

static volatile int done;                   /* it has: what runs now runs on */

static UINT thread_suspend(TX_THREAD* thread)
{
    return tx_thread_suspend(thread);
}

static UINT interrupt_control(UINT posture)
{
    return tx_interrupt_control(posture);
}

static UINT said_thread_suspend(TX_THREAD* thread)
{
    static volatile int said;
    if (!said) {
        said = 1;
        say("handler: suspends the thread ");
        say(thread->tx_thread_name);
        say("\n");
#if WHERE != IN_THREAD                       /* there, witness_entry says when */
        done = 1;
#endif
    }
    return thread_suspend(thread);
}

/* ThreadX's interrupts off, as its own services turn them off. */
#if defined(TX_PORT_USE_BASEPRI)
#define OFF TX_PORT_BASEPRI
#else
#define OFF TX_INT_DISABLE
#endif

static UINT said_interrupt_control(UINT posture)
{
    const UINT before = interrupt_control(posture);
    done = 1;
    say(posture == (UINT) OFF ? "handler: interrupts off\n" : "handler: another posture\n");
    return before;
}

#undef tx_thread_suspend
#undef tx_interrupt_control
#define tx_thread_suspend    said_thread_suspend
#define tx_interrupt_control said_interrupt_control
#include "canon_threadx.h"

/* ---- the failure ---- */

static TX_QUEUE queue;
static ULONG queue_area[1];

static volatile int due;                    /* the check is to fail */
static volatile int failed;                 /* it has: the hook was called */

void canon_threadx_contract_failed(const char* file, int line, const char* func,
                                   const char* expr, const char* msg)
{
    (void) file;
    (void) line;
    (void) expr;
    say("hook: ");
    say(func);
    say(": ");
    say(msg);
    say("\n");
    failed = 1;
}

static void fail(void)
{
#if (WHERE == IN_THREAD) || (WHERE == BEFORE_KERNEL)
    require_msg(!due, "outside_test: a check that fails");
#else
    ULONG message = 0;
    (void) canon_threadx_queue_receive(&queue, &message, 2);
#endif
    say("the check that failed came back\n");
}

/* ---- the witnesses ---- */

enum { THREAD, TIMER, INTERRUPT, WITNESSES };

static volatile unsigned ran[WITNESSES];    /* how often, before that */
static volatile int ran_on[WITNESSES];      /* whether, after it */

static void witness(int who)
{
    if (!done) {
        ran[who]++;
    } else if (!ran_on[who]) {
#if WHERE != IN_THREAD
        static const char* const says[WITNESSES] = {
            "after: a thread runs on\n", "after: a timer's function runs on\n",
            "after: an interrupt runs on\n"
        };
        say(says[who]);
#endif
        ran_on[who] = 1;
    }
}

VOID __real__tx_timer_interrupt(VOID);      /* ThreadX's, by --wrap */
VOID __wrap__tx_timer_interrupt(VOID);

VOID __wrap__tx_timer_interrupt(VOID)
{
    __real__tx_timer_interrupt();
    witness(INTERRUPT);
#if WHERE == IN_INTERRUPT
    if (due && !failed) {
        fail();
    }
#endif
}

static void timer_function(ULONG input)
{
    (void) input;
    witness(TIMER);
#if WHERE == IN_TIMER
    if (due && !failed) {
        fail();
    }
#endif
}

#define STACK_BYTES 8192u

static TX_TIMER timer;
static TX_THREAD witness_thread;
static ALIGN_TYPE witness_stack[STACK_BYTES / sizeof(ALIGN_TYPE)];

#if WHERE == IN_THREAD
static TX_THREAD victim;
static ALIGN_TYPE victim_stack[STACK_BYTES / sizeof(ALIGN_TYPE)];

static void victim_entry(ULONG input)
{
    (void) input;
    fail();
}
#endif

/* It waits by running: a thread that sleeps needs ThreadX's timer to wake
 * it, and so would not show that threads run on. */
static void witness_entry(ULONG input)
{
    (void) input;
    do {
        witness(THREAD);
    } while ((ran[TIMER] < 3u) || (ran[INTERRUPT] < 3u));
    say("before: a thread, a timer's function and an interrupt run\n");
    due = 1;
#if WHERE == IN_THREAD
    (void) canon_threadx_success(tx_thread_create(&victim, "victim", victim_entry, 0, victim_stack,
                                                  sizeof victim_stack, 5, 5, TX_NO_TIME_SLICE,
                                                  TX_AUTO_START));
    done = 1;                               /* the victim, more urgent, is suspended */
    do {
        witness(THREAD);
    } while (!ran_on[THREAD] || !ran_on[TIMER] || !ran_on[INTERRUPT]);
    say("after: a thread, a timer's function and an interrupt run on\n");
    exit(0);
#else
    for (;;) {
        witness(THREAD);
    }
#endif
}

void tx_application_define(void* first_unused_memory)
{
    (void) first_unused_memory;
    canon_threadx_init();
    (void) canon_threadx_success(tx_queue_create(&queue, "queue", TX_1_ULONG, queue_area,
                                                 sizeof queue_area));
#if WHERE == AT_START_UP
    due = 1;
    fail();
#endif
    (void) canon_threadx_success(tx_timer_create(&timer, "timer", timer_function, 0, 1, 1,
                                                 TX_AUTO_ACTIVATE));
    (void) canon_threadx_success(tx_thread_create(&witness_thread, "witness", witness_entry, 0,
                                                  witness_stack, sizeof witness_stack, 10, 10,
                                                  TX_NO_TIME_SLICE, TX_AUTO_START));
}

int main(void)
{
    say("outside_test: a check that fails ");
    say(places[WHERE]);
    say("\n");
#if WHERE == BEFORE_KERNEL
    canon_threadx_init();
    due = 1;
    fail();
#endif
    tx_kernel_enter();
    return 0;
}
