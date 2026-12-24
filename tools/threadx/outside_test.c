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
 * On ThreadX built for several cores each witness has a core of its own, and
 * there is a fourth, a second thread, which calls ThreadX all the time
 * (VERIFY-343). Where the check fails outside a thread, on the interrupt's
 * core or the timer's, the handler takes ThreadX's lock too, and says so:
 * the second thread stops, and so do the tick and the timer's function,
 * each at its next call; the first, which calls nothing of ThreadX and runs
 * on another core, runs on, and must say so. With -DWITHOUT_LOCK the lock is
 * left out, and the others must be seen to run on: adapter.py's control.
 *
 * In the last three the check that fails is ThreadX's own, on the usual
 * mistake there: a call that waits, which only a thread may make
 * (TX_WAIT_ERROR). In the first two it is the program's.
 *
 * What the handler calls after the hook is said too: this file puts its own
 * tx_thread_suspend and tx_interrupt_control before the header's, and on
 * several cores its own _tx_thread_smp_protect, each of which calls
 * ThreadX's and says what it was given, the first time.
 *
 * The tick's interrupt runs its witness by the linker: under
 * --wrap=_tx_timer_interrupt the call that every port's tick makes, the
 * Linux port's, cortex_m.c's and riscv_virt.c's, comes to
 * __wrap__tx_timer_interrupt here, which calls ThreadX's first. Microsoft's
 * linker has no such option: on Windows the function here has ThreadX's
 * name, _tx_timer_interrupt, in the library's place, and adapter.py compiles
 * ThreadX's own once more as __real__tx_timer_interrupt (VERIFY-346).
 *
 * Before tx_kernel_enter() the Linux ports have not made the lock that
 * stands for their interrupts: the handler's first call to ThreadX after the
 * hook never comes back. The program stops there, the hook called, and says
 * nothing of its interrupts. ThreadX's Windows ports for one core have not
 * made theirs either, a critical section of Windows', and entering it can
 * end the program, by an access violation, in place of waiting for good; the
 * one for several cores has a lock that needs no making, and goes on.
 */
#define CANON_CONTRACT_IMPL
#ifndef _WIN32
#include <errno.h>
#include <unistd.h>
#else
#include <stdio.h>
#endif
#include <stdlib.h>
#include <string.h>

#include "tx_api.h"                         /* and, on Windows, windows.h */
#if defined(_WIN32) && !defined(TX_THREAD_SMP_MAX_CORES)
#include "tx_thread.h"                      /* where ThreadX stands, for hung() */
#endif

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
#ifdef _WIN32
static void say(const char* text)
{
    DWORD written = 0;
    (void) WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, (DWORD) strlen(text), &written, NULL);
}
#else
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
#endif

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
#ifndef TX_THREAD_SMP_MAX_CORES              /* there, the lock is still to come */
    done = 1;
#endif
    say(posture == (UINT) OFF ? "handler: interrupts off\n" : "handler: another posture\n");
    return before;
}

#ifdef TX_THREAD_SMP_MAX_CORES
static UINT said_smp_protect(void)
{
#ifdef WITHOUT_LOCK
    const UINT before = 0;
    say("handler: ThreadX's lock left out\n");
#else
    const UINT before = _tx_thread_smp_protect();
    say("handler: ThreadX's lock held\n");
#endif
    done = 1;
    return before;
}
#define _tx_thread_smp_protect said_smp_protect
#endif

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

enum { THREAD, TIMER, INTERRUPT, CALLER, WITNESSES };

#ifdef TX_THREAD_SMP_MAX_CORES
#define SEEN WITNESSES
#else
#define SEEN CALLER                         /* one thread, which calls nothing */
#endif

static volatile unsigned ran[WITNESSES];    /* how often, before that */
static volatile int ran_on[WITNESSES];      /* whether, after it */

/* A witness that began before it, and ends after, has not run on: the call
 * to ThreadX between is where another core stops. (tx_time_get() is no call
 * there: it reads a variable.) The first thread calls nothing of ThreadX's;
 * on Windows it calls Windows, to give up its processor: ThreadX's ports for
 * one core have every thread of theirs on the same one, and do that in each
 * loop they wait in. */
static void witness(int who)
{
    const int after = done;
    if (who != THREAD) {
        (void) tx_thread_identify();
    }
#ifdef _WIN32
    else {
        (void) SwitchToThread();
    }
#endif
    if (!after) {
        ran[who]++;
    } else if (!ran_on[who]) {
#if WHERE != IN_THREAD
        static const char* const says[WITNESSES] = {
            "after: a thread runs on\n", "after: a timer's function runs on\n",
            "after: an interrupt runs on\n", "after: a thread that calls ThreadX runs on\n"
        };
        say(says[who]);
#endif
        ran_on[who] = 1;
    }
}

/* Whether each of the others has run, three times. */
static int all_ran(void)
{
    int who = 0;
    while ((who < SEEN) && ((ran[who] >= 3u) || (who == THREAD))) {
        who++;
    }
    return who == SEEN;
}

#if WHERE == IN_THREAD
static int all_ran_on(void)
{
    int who = 0;
    while ((who < SEEN) && ran_on[who]) {
        who++;
    }
    return who == SEEN;
}
#endif

static void in_interrupt(void)
{
    witness(INTERRUPT);
#if WHERE == IN_INTERRUPT
    if (due && !failed) {
        fail();
    }
#endif
}

#ifdef _WIN32
#define __wrap__tx_timer_interrupt _tx_timer_interrupt      /* no --wrap there */
#endif
VOID __real__tx_timer_interrupt(VOID);      /* ThreadX's */
VOID __wrap__tx_timer_interrupt(VOID);

VOID __wrap__tx_timer_interrupt(VOID)
{
    __real__tx_timer_interrupt();
    in_interrupt();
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

/* On several cores, the core each has: the tick's interrupt is core 0's. */
#define THREAD_CORE 1u
#define CALLER_CORE 2u
#define TIMER_CORE  3u

static TX_TIMER timer;
static TX_THREAD witness_thread;
static ALIGN_TYPE witness_stack[STACK_BYTES / sizeof(ALIGN_TYPE)];

static void start(TX_THREAD* thread, CHAR* name, VOID (*entry)(ULONG), ALIGN_TYPE* stack,
                  UINT priority, ULONG core)
{
    (void) canon_threadx_success(tx_thread_create(thread, name, entry, 0, stack, STACK_BYTES,
                                                  priority, priority, TX_NO_TIME_SLICE,
                                                  TX_DONT_START));
#ifdef TX_THREAD_SMP_MAX_CORES
    (void) canon_threadx_success(tx_thread_smp_core_exclude(thread, ~((ULONG) 1u << core)));
#else
    (void) core;
#endif
    (void) tx_thread_resume(thread);
}

#ifdef TX_THREAD_SMP_MAX_CORES
static TX_THREAD caller_thread;
static ALIGN_TYPE caller_stack[STACK_BYTES / sizeof(ALIGN_TYPE)];

static void caller_entry(ULONG input)
{
    (void) input;
    for (;;) {
        witness(CALLER);
    }
}
#endif

#if WHERE == IN_THREAD
static TX_THREAD victim;
static ALIGN_TYPE victim_stack[STACK_BYTES / sizeof(ALIGN_TYPE)];

static void victim_entry(ULONG input)
{
    (void) input;
    fail();
}

static int suspended(void)
{
    UINT state = TX_READY;
    (void) tx_thread_info_get(&victim, TX_NULL, &state, TX_NULL, TX_NULL, TX_NULL, TX_NULL,
                              TX_NULL, TX_NULL);
    return state == TX_SUSPENDED;
}
#endif

/* It waits by running: a thread that sleeps needs ThreadX's timer to wake
 * it, and so would not show that threads run on. */
static void witness_entry(ULONG input)
{
    (void) input;
    do {
        witness(THREAD);
    } while (!all_ran());
    say("before: a thread, a timer's function and an interrupt run\n");
    due = 1;
#if WHERE == IN_THREAD
    start(&victim, "victim", victim_entry, victim_stack, 5, TIMER_CORE);
    while (!suspended()) {                  /* more urgent, it is already on one core */
    }
    done = 1;
    do {
        witness(THREAD);
    } while (!all_ran_on());
    say("after: a thread, a timer's function and an interrupt run on\n");
    (void) interrupt_control(OFF);          /* no tick while the program ends */
    exit(0);
#else
    for (;;) {
        witness(THREAD);
    }
#endif
}

#if defined(_WIN32) && !defined(TX_THREAD_SMP_MAX_CORES)
/* On ThreadX's Windows port for one core this program once hung before its
 * second line, and nothing said why (VERIFY-345). Should it hang again, this
 * thread of Windows' says how often each witness ran and where ThreadX
 * stands, twice, a second apart; it only reads, as a call to ThreadX could
 * hang with it. A program that does as it should has ended long before. */
static const char* name_of(const TX_THREAD* thread)
{
    return (thread != TX_NULL) ? thread->tx_thread_name : "none";
}

static DWORD WINAPI hung(LPVOID unused)
{
    char text[256];
    int turn = 0;
    (void) unused;
    for (turn = 0; turn < 2; turn++) {
        Sleep((turn == 0) ? 20000u : 1000u);        /* adapter.py waits 30 s */
        (void) snprintf(text, sizeof text,
                        "hung: a thread ran %u times, a timer's function %u, an interrupt %u; "
                        "ThreadX runs %s, has %s to run, interrupts nested %lu, "
                        "the tick waiting %u\n",
                        ran[THREAD], ran[TIMER], ran[INTERRUPT],
                        name_of(_tx_thread_current_ptr), name_of(_tx_thread_execute_ptr),
                        (unsigned long) _tx_thread_system_state, _tx_win32_timer_waiting);
        say(text);
    }
    return 0;
}

static void watched(void)
{
    const HANDLE thread = CreateThread(NULL, 0, hung, NULL, 0, NULL);
    if (thread != NULL) {
        (void) SetThreadPriority(thread, THREAD_PRIORITY_TIME_CRITICAL);
    }
}
#endif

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
#ifdef TX_THREAD_SMP_MAX_CORES
    (void) canon_threadx_success(tx_timer_smp_core_exclude(&timer, ~((ULONG) 1u << TIMER_CORE)));
    start(&caller_thread, "caller", caller_entry, caller_stack, 10, CALLER_CORE);
#endif
#if defined(_WIN32) && !defined(TX_THREAD_SMP_MAX_CORES)
    watched();
#endif
    start(&witness_thread, "witness", witness_entry, witness_stack, 10, THREAD_CORE);
}

int main(void)
{
#ifdef _WIN32                               /* an access violation ends it at once */
    (void) SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#endif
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
