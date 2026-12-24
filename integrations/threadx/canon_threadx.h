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

#ifndef CANON_INTEGRATIONS_THREADX_CANON_THREADX_H
#define CANON_INTEGRATIONS_THREADX_CANON_THREADX_H

/*
 *
 * Canon-C -- integrations/threadx/canon_threadx.h
 * Canon-C in an Eclipse ThreadX application: what ThreadX's services
 * return, as Canon-C's Error; a call ThreadX refuses as wrong, as a failed
 * contract; Canon-C's arenas on ThreadX's byte pools; and a contract
 * handler that stops the thread whose check failed.
 *
 * Opt-in: no Canon-C header includes this one. It needs ThreadX's tx_api.h
 * and its port's tx_port.h on the include path, with the definitions the
 * application builds ThreadX with (those ThreadX's CMake target gives:
 * TX_INCLUDE_USER_DEFINE_FILE, and the port's). ThreadX's error checking
 * must be on, its default: it is what returns a status for a wrong call.
 * A compile that turns it off, with TX_DISABLE_ERROR_CHECKING, is refused
 * (VERIFY-332). Written for, and tested against, ThreadX v6.5.2.202603b
 * (tools/threadx/; VERIFY-320 measured what its services return, VERIFY-321
 * tests this header on its Linux port, and under QEMU VERIFY-323 and
 * VERIFY-325 on its Cortex-M0, M4, M7, M33 and M55 ports, VERIFY-326 on its
 * RISC-V 32 and RISC-V 64 ports, and VERIFY-341 on its Cortex-R5 and
 * Cortex-R52 ports; VERIFY-343 on ThreadX built for several cores, its Linux
 * and Cortex-A9 SMP ports). On each of them Cppcheck's MISRA C:2012 checks find
 * nothing in it, with the library's deviations of two advisory rules, 15.5
 * and 2.5 (docs/deviations.md: MISRA-DEV-001, MISRA-DEV-002; VERIFY-332).
 *
 * -- Statuses: an outcome, or a wrong call -------------------------------------
 * Each ThreadX service returns a UINT status. The author's choices of
 * 2026-12-21 (VERIFY-321):
 *
 *   - A status that says the call itself was wrong (a pointer, a size, an
 *     option, a priority, an object not created, a call made from where it
 *     may not be) is a failed contract: the functions below pass it to
 *     Canon-C's contract handler, with its name as the message, as Canon-C's
 *     own functions do a broken precondition. Under CANON_NO_REQUIRE the
 *     handler is not called, and the function returns
 *     canon_threadx_wrong_call_error(): ERR_INVALID_ARG for a wrong
 *     argument, ERR_NOT_SUPPORTED for a service ThreadX was built without,
 *     ERR_UNKNOWN for a value ThreadX does not define, and ERR_INVALID_STATE
 *     for any other status, a call made in the wrong state or from the
 *     wrong place.
 *   - A status that says how a correct call came out is an Error:
 *
 *       status                  from a correct call            no wait / a wait
 *       TX_SUCCESS              done                           ERR_OK
 *       TX_SUSPEND_LIFTED       a delayed suspension lifted    ERR_OK
 *       TX_DELETED              the object deleted meanwhile   ERR_INVALID_STATE
 *       TX_WAIT_ABORTED         another thread ended the wait  ERR_INVALID_STATE
 *       TX_NO_EVENTS            the flags not set              ERR_NOT_FOUND / ERR_TIMEOUT
 *       TX_QUEUE_EMPTY          nothing to receive             ERR_EMPTY / ERR_TIMEOUT
 *       TX_QUEUE_FULL           no room to send                ERR_CAPACITY_EXCEEDED / ERR_TIMEOUT
 *       TX_NO_INSTANCE          a semaphore at 0               ERR_EMPTY / ERR_TIMEOUT
 *       TX_NO_MEMORY            a pool without the memory      ERR_OUT_OF_MEMORY / ERR_TIMEOUT
 *       TX_NOT_AVAILABLE        a mutex owned by another       ERR_INVALID_STATE / ERR_TIMEOUT
 *       TX_CEILING_EXCEEDED     a semaphore at its ceiling     ERR_CAPACITY_EXCEEDED
 *       TX_FEATURE_NOT_ENABLED  ThreadX built without it       ERR_NOT_SUPPORTED
 *
 *   - Such an outcome after a wait that ran out is ERR_TIMEOUT: ThreadX
 *     returns the same status when a call that did not wait finds nothing
 *     and when a call that waited times out (its cleanup routines set it),
 *     so the functions read the wait they were given: TX_NO_WAIT gives the
 *     status's own Error, any other wait ERR_TIMEOUT.
 *
 * Read a status with the service that returned it: 0x10 is TX_NO_MEMORY
 * from an allocation and TX_START_ERROR from tx_thread_create, for an
 * auto-start other than TX_AUTO_START and TX_DONT_START (VERIFY-320).
 * canon_threadx_error() is for the services that wait or allocate, which
 * do not return TX_START_ERROR; canon_threadx_success() for those whose one
 * correct outcome is TX_SUCCESS, creating and deleting among them, for
 * which any other status is a wrong call.
 *
 * -- Failed contracts: the integrator's hook, then the thread stops, or all --
 * canon_threadx_init() installs canon_threadx_contract_handler as Canon-C's
 * contract handler; call it in tx_application_define(), or before
 * tx_kernel_enter(), before any other Canon-C call. The handler calls the
 * integrator's
 *
 *   void canon_threadx_contract_failed(const char* file, int line,
 *                                      const char* func, const char* expr,
 *                                      const char* msg);
 *
 * which records or reports the failure, and may put the system in its safe
 * state or reset it; a program that installs the handler does not link
 * without it. If it returns, the handler never returns to the code whose
 * check failed. The author's choices of 2026-12-21 and 2026-12-22:
 *
 *   - In a thread, it suspends that thread for good, again whenever it is
 *     resumed. The other threads run on, and can see it suspended.
 *   - Anywhere else, it stops everything: ThreadX's interrupts off, and an
 *     endless loop. That is before tx_kernel_enter(), in
 *     tx_application_define(), in an interrupt handler, and in a timer's
 *     expiration function, which ThreadX's own timer thread runs. No thread
 *     is at fault there; a watchdog can reset the system (VERIFY-327).
 *
 * On ThreadX built for several cores the first is the same: one thread
 * stops, those on the other cores run on. The second, by the author's choice
 * of 2026-12-24, also takes ThreadX's own lock and keeps it: every other core
 * stops at its next call to ThreadX or its next tick, and one that makes no
 * such call runs on; what must stop at once, the hook stops. Checks can fail
 * on several cores at the same time: the hook must then be ready to be called
 * by each, at once (VERIFY-343).
 *
 * tx_thread_sleep(0) tells the two apart: it returns at once, TX_SUCCESS in
 * a thread of the application and TX_CALLER_ERROR anywhere else. The hook
 * may ask it too: outside a thread it must not wait, and what
 * tx_thread_identify() names is not at fault. An interrupt handler is one
 * to ThreadX if it runs in a Cortex-M's handler mode, or between
 * _tx_thread_context_save() and _tx_thread_context_restore() on a port that
 * asks for them; make no Canon-C call in any other.
 *
 * -- Arenas on byte pools ---------------------------------------------------------
 * canon_threadx_arena_create() takes one block of a byte pool for an arena,
 * and canon_threadx_arena_release() gives it back. A byte pool keeps a
 * header, a pointer and an ALIGN_TYPE, before each block, and an end block
 * of the same size; a fresh pool of CANON_THREADX_POOL_BYTES(n) bytes gives
 * one block of n bytes (VERIFY-320 measured the geometry, at x86_64 and at
 * 32 bits), but ThreadX refuses a pool of fewer than TX_BYTE_POOL_MIN, 100.
 * A block starts on ALIGN_TYPE's alignment from the pool's start; the arena
 * aligns each allocation itself.
 *
 * -- Ownership ---------------------------------------------------------------------
 * The control blocks (TX_BYTE_POOL, TX_QUEUE...) are the application's,
 * created and deleted by it: every function here borrows them. Memory a
 * pool gives is owned by the caller until it is released.
 */

#include "tx_api.h"

/* After tx_api.h, since a tx_user.h, which it includes for the application,
   can define it too. With error checking off, most of ThreadX's services
   look neither at their arguments nor at where they are called from: a
   wrong call returns no status this header could report, and what it does
   is undefined. So the build stops, as the author chose on 2026-12-22
   (VERIFY-332). */
#ifdef TX_DISABLE_ERROR_CHECKING
#error "canon_threadx.h needs ThreadX's error checking: TX_DISABLE_ERROR_CHECKING must not be defined"
#endif

#include "core/primitives/types.h"     /* usize, bool */
#include "core/primitives/contract.h"  /* require_msg, contract_set_handler */
#include "core/ownership.h"            /* owned, borrowed */
#include "core/arena.h"                /* Arena, arena_init */
#include "semantics/error.h"           /* Error */

/* ============================================================================
   STATUSES
   ============================================================================ */

/**
 * @brief The status's name, for a message: "TX_PTR_ERROR"; for 0x10,
 *        "TX_NO_MEMORY or TX_START_ERROR"; for a value ThreadX does not
 *        define, "not a ThreadX status".
 */
static inline const char* canon_threadx_status_name(UINT status) {
    switch (status) {
        case TX_SUCCESS:             return "TX_SUCCESS";
        case TX_DELETED:             return "TX_DELETED";
        case TX_POOL_ERROR:          return "TX_POOL_ERROR";
        case TX_PTR_ERROR:           return "TX_PTR_ERROR";
        case TX_WAIT_ERROR:          return "TX_WAIT_ERROR";
        case TX_SIZE_ERROR:          return "TX_SIZE_ERROR";
        case TX_GROUP_ERROR:         return "TX_GROUP_ERROR";
        case TX_NO_EVENTS:           return "TX_NO_EVENTS";
        case TX_OPTION_ERROR:        return "TX_OPTION_ERROR";
        case TX_QUEUE_ERROR:         return "TX_QUEUE_ERROR";
        case TX_QUEUE_EMPTY:         return "TX_QUEUE_EMPTY";
        case TX_QUEUE_FULL:          return "TX_QUEUE_FULL";
        case TX_SEMAPHORE_ERROR:     return "TX_SEMAPHORE_ERROR";
        case TX_NO_INSTANCE:         return "TX_NO_INSTANCE";
        case TX_THREAD_ERROR:        return "TX_THREAD_ERROR";
        case TX_PRIORITY_ERROR:      return "TX_PRIORITY_ERROR";
        case TX_NO_MEMORY:           return "TX_NO_MEMORY or TX_START_ERROR";
        case TX_DELETE_ERROR:        return "TX_DELETE_ERROR";
        case TX_RESUME_ERROR:        return "TX_RESUME_ERROR";
        case TX_CALLER_ERROR:        return "TX_CALLER_ERROR";
        case TX_SUSPEND_ERROR:       return "TX_SUSPEND_ERROR";
        case TX_TIMER_ERROR:         return "TX_TIMER_ERROR";
        case TX_TICK_ERROR:          return "TX_TICK_ERROR";
        case TX_ACTIVATE_ERROR:      return "TX_ACTIVATE_ERROR";
        case TX_THRESH_ERROR:        return "TX_THRESH_ERROR";
        case TX_SUSPEND_LIFTED:      return "TX_SUSPEND_LIFTED";
        case TX_WAIT_ABORTED:        return "TX_WAIT_ABORTED";
        case TX_WAIT_ABORT_ERROR:    return "TX_WAIT_ABORT_ERROR";
        case TX_MUTEX_ERROR:         return "TX_MUTEX_ERROR";
        case TX_NOT_AVAILABLE:       return "TX_NOT_AVAILABLE";
        case TX_NOT_OWNED:           return "TX_NOT_OWNED";
        case TX_INHERIT_ERROR:       return "TX_INHERIT_ERROR";
        case TX_NOT_DONE:            return "TX_NOT_DONE";
        case TX_CEILING_EXCEEDED:    return "TX_CEILING_EXCEEDED";
        case TX_INVALID_CEILING:     return "TX_INVALID_CEILING";
        case TX_FEATURE_NOT_ENABLED: return "TX_FEATURE_NOT_ENABLED";
        default:                     return "not a ThreadX status";
    }
}

/**
 * @brief true for a status a correct call to a service that waits or
 *        allocates can return (the table above), false for one that says
 *        the call was wrong.
 */
static inline bool canon_threadx_is_outcome(UINT status) {
    switch (status) {
        case TX_SUCCESS:
        case TX_SUSPEND_LIFTED:
        case TX_DELETED:
        case TX_WAIT_ABORTED:
        case TX_NO_EVENTS:
        case TX_QUEUE_EMPTY:
        case TX_QUEUE_FULL:
        case TX_NO_INSTANCE:
        case TX_NO_MEMORY:
        case TX_NOT_AVAILABLE:
        case TX_CEILING_EXCEEDED:
        case TX_FEATURE_NOT_ENABLED:
            return true;
        default:
            return false;
    }
}

/**
 * @brief The Error a wrong call is returned as under CANON_NO_REQUIRE,
 *        where the contract handler is not called: ERR_INVALID_ARG for a
 *        wrong argument, ERR_NOT_SUPPORTED for a service ThreadX was built
 *        without, ERR_UNKNOWN for a value ThreadX does not define, and
 *        ERR_INVALID_STATE for any other status.
 */
static inline Error canon_threadx_wrong_call_error(UINT status) {
    switch (status) {
        case TX_POOL_ERROR:
        case TX_PTR_ERROR:
        case TX_SIZE_ERROR:
        case TX_GROUP_ERROR:
        case TX_OPTION_ERROR:
        case TX_QUEUE_ERROR:
        case TX_SEMAPHORE_ERROR:
        case TX_THREAD_ERROR:
        case TX_PRIORITY_ERROR:
        case TX_NO_MEMORY:
        case TX_TIMER_ERROR:
        case TX_TICK_ERROR:
        case TX_ACTIVATE_ERROR:
        case TX_THRESH_ERROR:
        case TX_MUTEX_ERROR:
        case TX_INHERIT_ERROR:
        case TX_INVALID_CEILING:
            return ERR_INVALID_ARG;
        case TX_FEATURE_NOT_ENABLED:
            return ERR_NOT_SUPPORTED;
        case TX_SUCCESS:
        case TX_DELETED:
        case TX_WAIT_ERROR:
        case TX_NO_EVENTS:
        case TX_QUEUE_EMPTY:
        case TX_QUEUE_FULL:
        case TX_NO_INSTANCE:
        case TX_DELETE_ERROR:
        case TX_RESUME_ERROR:
        case TX_CALLER_ERROR:
        case TX_SUSPEND_ERROR:
        case TX_SUSPEND_LIFTED:
        case TX_WAIT_ABORTED:
        case TX_WAIT_ABORT_ERROR:
        case TX_NOT_AVAILABLE:
        case TX_NOT_OWNED:
        case TX_NOT_DONE:
        case TX_CEILING_EXCEEDED:
            return ERR_INVALID_STATE;
        default:
            return ERR_UNKNOWN;
    }
}

/**
 * @brief The Error of a status from a service that waits or allocates,
 *        given the wait it was called with: the table above, ERR_TIMEOUT
 *        for an outcome a wait ran out on. For a wrong call, the contract
 *        handler; under CANON_NO_REQUIRE, canon_threadx_wrong_call_error().
 *
 * @param status  What the service returned.
 * @param wait    The wait it was called with: TX_NO_WAIT, a number of
 *                ticks or TX_WAIT_FOREVER; TX_NO_WAIT for a service that
 *                does not wait.
 */
static inline Error canon_threadx_error(UINT status, ULONG wait) {
    const bool waited = (wait != TX_NO_WAIT);
    require_msg(canon_threadx_is_outcome(status), canon_threadx_status_name(status));
    switch (status) {
        case TX_SUCCESS:
        case TX_SUSPEND_LIFTED:      return ERR_OK;
        case TX_DELETED:
        case TX_WAIT_ABORTED:        return ERR_INVALID_STATE;
        case TX_NO_EVENTS:           return waited ? ERR_TIMEOUT : ERR_NOT_FOUND;
        case TX_QUEUE_EMPTY:         return waited ? ERR_TIMEOUT : ERR_EMPTY;
        case TX_QUEUE_FULL:          return waited ? ERR_TIMEOUT : ERR_CAPACITY_EXCEEDED;
        case TX_NO_INSTANCE:         return waited ? ERR_TIMEOUT : ERR_EMPTY;
        case TX_NO_MEMORY:           return waited ? ERR_TIMEOUT : ERR_OUT_OF_MEMORY;
        case TX_NOT_AVAILABLE:       return waited ? ERR_TIMEOUT : ERR_INVALID_STATE;
        case TX_CEILING_EXCEEDED:    return ERR_CAPACITY_EXCEEDED;
        case TX_FEATURE_NOT_ENABLED: return ERR_NOT_SUPPORTED;
        default:                     return canon_threadx_wrong_call_error(status);
    }
}

/**
 * @brief The Error of a status from a service whose one correct outcome is
 *        TX_SUCCESS (creating, deleting, releasing, putting, setting):
 *        ERR_OK; any other status is a wrong call, for the contract
 *        handler; under CANON_NO_REQUIRE, canon_threadx_wrong_call_error().
 *        tx_thread_resume, which can return TX_SUSPEND_LIFTED, is not one.
 */
static inline Error canon_threadx_success(UINT status) {
    require_msg(status == TX_SUCCESS, canon_threadx_status_name(status));
    return (status == TX_SUCCESS) ? ERR_OK : canon_threadx_wrong_call_error(status);
}

/* ============================================================================
   SERVICES THAT WAIT OR ALLOCATE, AND THEIR COUNTERPARTS
   Each returns the Error canon_threadx_error() or canon_threadx_success()
   gives for what ThreadX returned.
   ============================================================================ */

/**
 * @brief tx_byte_allocate: *out the memory, or NULL.
 *
 * A size above what ULONG holds is a wrong call too (ERR_OUT_OF_RANGE under
 * CANON_NO_REQUIRE).
 */
static inline Error canon_threadx_byte_allocate(borrowed(TX_BYTE_POOL*) pool, usize size,
                                                ULONG wait, owned(void*)* out) {
    const ULONG most = ~(ULONG)0;
    if (out != NULL) {
        *out = NULL;
    }
    require_msg(size <= (usize)most, "canon_threadx_byte_allocate: size above ULONG's range");
    if (size > (usize)most) {
        return ERR_OUT_OF_RANGE;
    }
    return canon_threadx_error(tx_byte_allocate(pool, out, (ULONG)size, wait), wait);
}

/** @brief tx_byte_release. */
static inline Error canon_threadx_byte_release(owned(void*) memory) {
    return canon_threadx_success(tx_byte_release(memory));
}

/** @brief tx_block_allocate: *out the block, or NULL. */
static inline Error canon_threadx_block_allocate(borrowed(TX_BLOCK_POOL*) pool, ULONG wait,
                                                 owned(void*)* out) {
    if (out != NULL) {
        *out = NULL;
    }
    return canon_threadx_error(tx_block_allocate(pool, out, wait), wait);
}

/** @brief tx_block_release. */
static inline Error canon_threadx_block_release(owned(void*) block) {
    return canon_threadx_success(tx_block_release(block));
}

/** @brief tx_queue_send: the message, of the queue's message size, copied in. */
static inline Error canon_threadx_queue_send(borrowed(TX_QUEUE*) queue,
                                             borrowed(void*) message, ULONG wait) {
    return canon_threadx_error(tx_queue_send(queue, message, wait), wait);
}

/** @brief tx_queue_receive: the message copied to destination. */
static inline Error canon_threadx_queue_receive(borrowed(TX_QUEUE*) queue,
                                                borrowed(void*) destination, ULONG wait) {
    return canon_threadx_error(tx_queue_receive(queue, destination, wait), wait);
}

/** @brief tx_semaphore_get. */
static inline Error canon_threadx_semaphore_get(borrowed(TX_SEMAPHORE*) semaphore, ULONG wait) {
    return canon_threadx_error(tx_semaphore_get(semaphore, wait), wait);
}

/** @brief tx_semaphore_put. */
static inline Error canon_threadx_semaphore_put(borrowed(TX_SEMAPHORE*) semaphore) {
    return canon_threadx_success(tx_semaphore_put(semaphore));
}

/** @brief tx_semaphore_ceiling_put: ERR_CAPACITY_EXCEEDED at the ceiling. */
static inline Error canon_threadx_semaphore_ceiling_put(borrowed(TX_SEMAPHORE*) semaphore,
                                                        ULONG ceiling) {
    return canon_threadx_error(tx_semaphore_ceiling_put(semaphore, ceiling), TX_NO_WAIT);
}

/** @brief tx_mutex_get. */
static inline Error canon_threadx_mutex_get(borrowed(TX_MUTEX*) mutex, ULONG wait) {
    return canon_threadx_error(tx_mutex_get(mutex, wait), wait);
}

/** @brief tx_mutex_put: by a thread that does not own the mutex, a wrong call. */
static inline Error canon_threadx_mutex_put(borrowed(TX_MUTEX*) mutex) {
    return canon_threadx_success(tx_mutex_put(mutex));
}

/** @brief tx_event_flags_get: *actual the group's flags when it returned. */
static inline Error canon_threadx_event_flags_get(borrowed(TX_EVENT_FLAGS_GROUP*) group,
                                                  ULONG requested, UINT option,
                                                  ULONG* actual, ULONG wait) {
    return canon_threadx_error(tx_event_flags_get(group, requested, option, actual, wait), wait);
}

/** @brief tx_event_flags_set. */
static inline Error canon_threadx_event_flags_set(borrowed(TX_EVENT_FLAGS_GROUP*) group,
                                                  ULONG flags, UINT option) {
    return canon_threadx_success(tx_event_flags_set(group, flags, option));
}

/** @brief tx_thread_sleep: ERR_INVALID_STATE if another thread aborted it. */
static inline Error canon_threadx_sleep(ULONG ticks) {
    return canon_threadx_error(tx_thread_sleep(ticks), TX_NO_WAIT);
}

/* ============================================================================
   ARENAS ON BYTE POOLS
   ============================================================================ */

/**
 * @brief The bytes a fresh byte pool needs to give one block of capacity
 *        bytes: capacity rounded up to ALIGN_TYPE, a block's header and the
 *        pool's end block, each a pointer and an ALIGN_TYPE. ThreadX refuses
 *        a pool of fewer than TX_BYTE_POOL_MIN bytes.
 */
#define CANON_THREADX_POOL_BYTES(capacity)                                         \
    (((((capacity) + sizeof(ALIGN_TYPE)) - 1u) / sizeof(ALIGN_TYPE)) * sizeof(ALIGN_TYPE) \
     + (2u * (sizeof(void*) + sizeof(ALIGN_TYPE))))

/**
 * @brief An arena on one block of capacity bytes of the pool: ERR_OK and
 *        the arena ready, or the Error of the allocation and the arena
 *        untouched.
 */
static inline Error canon_threadx_arena_create(borrowed(Arena*) arena,
                                               borrowed(TX_BYTE_POOL*) pool,
                                               usize capacity, ULONG wait) {
    void* block = NULL;
    Error e;
    require_msg(arena != NULL, "canon_threadx_arena_create: arena cannot be NULL");
    if (arena == NULL) {
        return ERR_INVALID_ARG;
    }
    e = canon_threadx_byte_allocate(pool, capacity, wait, &block);
    if (e == ERR_OK) {
        arena_init(arena, block, capacity);
    }
    return e;
}

/**
 * @brief The arena's block given back to its pool; the arena emptied,
 *        no buffer and no capacity, its lifetime closed under
 *        CANON_LIFETIME_DEBUG. Its allocations are no longer valid.
 */
static inline Error canon_threadx_arena_release(borrowed(Arena*) arena) {
    Error e;
    require_msg(arena != NULL, "canon_threadx_arena_release: arena cannot be NULL");
    if (arena == NULL) {
        return ERR_INVALID_ARG;
    }
    e = canon_threadx_byte_release(arena->buffer);
    arena->buffer        = NULL;
    arena->capacity      = 0u;
    arena->offset        = 0u;
    arena->padding_accum = 0u;
    arena_debug_reset_(arena);
    arena_lifetime_close_(arena);
    return e;
}

/* ============================================================================
   FAILED CONTRACTS: THE INTEGRATOR'S HOOK, THEN THE THREAD STOPS, OR ALL
   ============================================================================ */

/* What turns ThreadX's interrupts off in tx_interrupt_control(). A Cortex-M
   port built to mask them by priority (TX_PORT_USE_BASEPRI) writes it to
   BASEPRI, where TX_INT_DISABLE, 1, masks none on a chip with fewer than 8
   bits of priority; TX_PORT_BASEPRI is what its own services write. */
#if defined(TX_PORT_USE_BASEPRI)
#define CANON_THREADX_INTERRUPTS_OFF_ ((UINT) (TX_PORT_BASEPRI))
#else
#define CANON_THREADX_INTERRUPTS_OFF_ ((UINT) TX_INT_DISABLE)
#endif

/**
 * @brief The integrator's: records or reports a failed contract, and may
 *        reset the system. If it returns, the thread that failed is
 *        suspended for good, or, outside a thread, everything stops.
 *
 * Declared here, defined by the application, in C or in C++, under its C
 * name in both (VERIFY-336). Runs where the check failed:
 * in the thread, or in an interrupt, a timer's expiration function, or
 * start-up, where it must not wait. On several cores it can be called by
 * more than one at the same time.
 */
CANON_C_LINKAGE_ void canon_threadx_contract_failed(const char* file, int line, const char* func,
                                                    const char* expr, const char* msg);

/**
 * @brief Canon-C's contract handler for a ThreadX application: the
 *        integrator's hook; then, in a thread, that thread suspended for
 *        good; anywhere else, ThreadX's interrupts off, on several cores
 *        ThreadX's lock taken for good, and an endless loop. Does not return.
 */
static inline void canon_threadx_contract_handler(const char* file, int line, const char* func,
                                                  const char* expr, const char* msg) {
    canon_threadx_contract_failed(file, line, func, expr, msg);
    if (tx_thread_sleep(0) == TX_SUCCESS) {    /* a thread of the application */
        TX_THREAD* self = tx_thread_identify();
        for (;;) {
            (void)tx_thread_suspend(self);
        }
    }
    (void)tx_interrupt_control(CANON_THREADX_INTERRUPTS_OFF_);
#ifdef TX_THREAD_SMP_MAX_CORES          /* ThreadX built for several cores: */
    (void)_tx_thread_smp_protect();     /* the lock each call to it takes */
#endif
    for (;;) {
    }
}

/**
 * @brief Installs canon_threadx_contract_handler as Canon-C's contract
 *        handler. Call once, before any other Canon-C call.
 */
static inline void canon_threadx_init(void) {
    contract_set_handler(canon_threadx_contract_handler);
}

#endif /* CANON_INTEGRATIONS_THREADX_CANON_THREADX_H */
