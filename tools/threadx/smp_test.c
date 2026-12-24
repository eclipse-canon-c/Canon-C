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
 * smp_test.c -- integrations/threadx/canon_threadx.h on ThreadX built for
 * several cores, by threads that run at the same time, one on each core
 * (VERIFY-343).
 *
 * tools/threadx/adapter.py builds it as it builds adapter_test.c, whose
 * threads, on several cores, are all kept to core 0: with contracts on, and
 * with CANON_NO_REQUIRE. Here a director, on core 0, has a worker on every
 * core do one task, each worker kept to its core, waits until all are done,
 * and compares:
 *
 *   - that they run at the same time: each waits, with no call to ThreadX,
 *     until all have come;
 *   - the Error of a wait that a thread on another core ends, by a put, by
 *     a message, by a flag, by deleting the object; of one that runs out,
 *     on every core at once; and of a call that does not wait;
 *   - that nothing is lost or done twice: a count each core adds to under
 *     one mutex, messages through a queue of two, arenas on a byte pool
 *     that holds one fewer than there are cores;
 *   - a check that fails (the default build): on one core, where its thread
 *     is suspended and the others run on; on every core at once, where the
 *     hook is called on each, at the same time, for its own thread. With
 *     CANON_NO_REQUIRE: the Error each wrong call returns instead, and the
 *     hook never called.
 *
 * The hook below keeps what it is told apart for each core, as an
 * application's must on several.
 */
#define CANON_CONTRACT_IMPL
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "canon_threadx.h"

#ifndef TX_THREAD_SMP_MAX_CORES
#error "smp_test.c is for ThreadX built for several cores, THREADX_SMP"
#endif

#define CORES        ((unsigned) TX_THREAD_SMP_MAX_CORES)
#define ROUNDS       100u
#define ARENA_BYTES  64u
#define ARENA_USED   32u                 /* as much as fits at any alignment */
#define BLOCK_BYTES  (ARENA_BYTES + sizeof(void*) + sizeof(ALIGN_TYPE))
#define ARENAS       ((TX_THREAD_SMP_MAX_CORES - 1u) * BLOCK_BYTES)
#define STACK_BYTES  16384u
#define TICKS        2u
#define PATIENCE     2000u               /* ticks the director waits: 20 s */
#define BUT(core)    (~((ULONG) 1u << (core)))   /* every core but one */

static TX_THREAD director;
static ALIGN_TYPE director_stack[STACK_BYTES / sizeof(ALIGN_TYPE)];
static TX_THREAD workers[TX_THREAD_SMP_MAX_CORES];
static ALIGN_TYPE worker_stacks[TX_THREAD_SMP_MAX_CORES][STACK_BYTES / sizeof(ALIGN_TYPE)];

static TX_SEMAPHORE batons[TX_THREAD_SMP_MAX_CORES];
static TX_SEMAPHORE empty;
static TX_SEMAPHORE doomed;
static TX_MUTEX mutex;
static TX_QUEUE queue;
static ULONG queue_area[2];
static TX_EVENT_FLAGS_GROUP events;
static TX_BYTE_POOL pool;
static ALIGN_TYPE pool_area[CANON_THREADX_POOL_BYTES(ARENAS) / sizeof(ALIGN_TYPE)];

/* What each worker saw: its own, read by the director once it is done. */
typedef struct {
    unsigned long right;            /* calls that came out as they must */
    unsigned long other;            /* and any that did not */
    unsigned long sum;
    Error error;
    int returned;
} Seen;

static volatile Seen seen[TX_THREAD_SMP_MAX_CORES];

/* What the hook saw, on each core. */
static TX_THREAD* volatile hook_thread[TX_THREAD_SMP_MAX_CORES];
static const char* volatile hook_msg[TX_THREAD_SMP_MAX_CORES];
static volatile unsigned hook_calls;

/* One more, and how many it is now, for all the cores at the same time:
 * GCC's and Clang's own functions, and on Windows its own. */
#ifdef _WIN32
static void one_more(volatile unsigned* n)
{
    (void) InterlockedIncrement((volatile LONG*) n);
}

static unsigned now(volatile unsigned* n)
{
    return (unsigned) InterlockedCompareExchange((volatile LONG*) n, 0, 0);
}
#else
static void one_more(volatile unsigned* n)
{
    (void) __atomic_add_fetch(n, 1u, __ATOMIC_SEQ_CST);
}

static unsigned now(volatile unsigned* n)
{
    return __atomic_load_n(n, __ATOMIC_SEQ_CST);
}
#endif

typedef void (*Task)(unsigned core);

static volatile Task task;
static volatile unsigned arrived;
static volatile unsigned long counter;      /* the mutex's */

static unsigned checks;
static unsigned as_expected;

/* As adapter_test.c's: the program's end, with no tick while it ends. */
static void finish(int status)
{
    fflush(stdout);
    (void) tx_interrupt_control(TX_INT_DISABLE);
    exit(status);
}

void canon_threadx_contract_failed(const char* file, int line, const char* func,
                                   const char* expr, const char* msg)
{
    const UINT core = tx_thread_smp_core_get();
    TX_THREAD* const thread = tx_thread_identify();

    (void) file;
    (void) line;
    (void) expr;
    if (thread != &workers[core]) {         /* the test's own: it cannot go on */
        printf("smp_test: %s: %s\n", func, msg);
        finish(1);
    }
    hook_thread[core] = thread;
    hook_msg[core] = msg;
    one_more(&hook_calls);
}

static void check(const char* name, long got, long expected)
{
    int ok = (got == expected);
    checks++;
    as_expected += (unsigned) ok;
    printf("case %-46s got %ld expected %ld %s\n", name, got, expected, ok ? "ok" : "DIFFERS");
}

static void expect(unsigned core, Error got, Error expected)
{
    if (got == expected) {
        seen[core].right = seen[core].right + 1u;
    } else {
        seen[core].other = seen[core].other + 1u;
    }
}

/* ---- the tasks, each run by a worker on every core ---- */

/* Back when a worker on every core is here, the first time in a task, or the
 * second: each spins, so all run at once. */
static void meet(unsigned time)
{
    one_more(&arrived);
    while (now(&arrived) < (time * CORES)) {
    }
}

static void together(unsigned core)
{
    meet(1);
    seen[core].right = (tx_thread_smp_core_get() == (UINT) core) ? 1u : 0u;
}

/* One baton goes round the cores: each worker's wait is ended by another's
 * put. */
static void relay(unsigned core)
{
    unsigned n;
    for (n = 0; n < ROUNDS; n++) {
        expect(core, canon_threadx_semaphore_get(&batons[core], TX_WAIT_FOREVER), ERR_OK);
        expect(core, canon_threadx_semaphore_put(&batons[(core + 1u) % CORES]), ERR_OK);
    }
}

static void waits_out(unsigned core)
{
    meet(1);
    expect(core, canon_threadx_semaphore_get(&empty, TICKS), ERR_TIMEOUT);
    expect(core, canon_threadx_semaphore_get(&empty, TX_NO_WAIT), ERR_EMPTY);
}

static void waits_deleted(unsigned core)
{
    expect(core, canon_threadx_semaphore_get(&doomed, TX_WAIT_FOREVER), ERR_INVALID_STATE);
}

/* Half of the cores send, half receive. */
static void passes(unsigned core)
{
    unsigned n;
    for (n = 0; n < ROUNDS; n++) {
        ULONG message = (core * ROUNDS) + n;
        if ((core % 2u) == 0u) {
            expect(core, canon_threadx_queue_send(&queue, &message, TX_WAIT_FOREVER), ERR_OK);
        } else {
            message = 0;
            expect(core, canon_threadx_queue_receive(&queue, &message, TX_WAIT_FOREVER), ERR_OK);
        }
        seen[core].sum = seen[core].sum + message;
    }
}

static void waits_flag(unsigned core)
{
    const ULONG own = (ULONG) 1u << core;
    ULONG actual = 0;
    expect(core, canon_threadx_event_flags_get(&events, own, TX_AND_CLEAR, &actual,
                                               TX_WAIT_FOREVER), ERR_OK);
    seen[core].sum = ((actual & own) != 0u) ? 1u : 0u;
}

/* The count is read, then, a little later, written: two workers at once
 * would lose one. */
static void add_one(void)
{
    const unsigned long read = counter;
    volatile unsigned later = 0;
    while (later < 200u) {
        later = later + 1u;
    }
    counter = read + 1u;
}

static void counts(unsigned core)
{
    unsigned n;
    meet(1);
    for (n = 0; n < ROUNDS; n++) {
        expect(core, canon_threadx_mutex_get(&mutex, TX_WAIT_FOREVER), ERR_OK);
        add_one();
        expect(core, canon_threadx_mutex_put(&mutex), ERR_OK);
    }
}

/* One worker has the mutex: those on the other cores are refused it, at once
 * and after a wait. */
static void refused(unsigned core)
{
    if (core == 0u) {
        expect(core, canon_threadx_mutex_get(&mutex, TX_NO_WAIT), ERR_OK);
        meet(1);
        meet(2);
        expect(core, canon_threadx_mutex_put(&mutex), ERR_OK);
    } else {
        meet(1);
        expect(core, canon_threadx_mutex_get(&mutex, TX_NO_WAIT), ERR_INVALID_STATE);
        expect(core, canon_threadx_mutex_get(&mutex, TICKS), ERR_TIMEOUT);
        meet(2);
    }
}

/* Each arena filled with its core's mark, and still so after a call that
 * gives the other cores time: no two share memory. */
static void arenas(unsigned core)
{
    unsigned n;
    meet(1);
    for (n = 0; n < ROUNDS; n++) {
        const unsigned char mark = (unsigned char) ((core * 32u) + (n % 32u));
        Arena arena;
        unsigned char* bytes;
        unsigned i;
        unsigned kept = 0;

        memset(&arena, 0, sizeof arena);
        expect(core, canon_threadx_arena_create(&arena, &pool, ARENA_BYTES, TX_WAIT_FOREVER),
               ERR_OK);
        bytes = (unsigned char*) arena_alloc(&arena, ARENA_USED);
        if (bytes == NULL) {
            return;
        }
        memset(bytes, mark, ARENA_USED);
        expect(core, canon_threadx_semaphore_get(&empty, TX_NO_WAIT), ERR_EMPTY);
        for (i = 0; i < ARENA_USED; i++) {
            kept += (bytes[i] == mark) ? 1u : 0u;
        }
        seen[core].sum = seen[core].sum + kept;
        expect(core, canon_threadx_arena_release(&arena), ERR_OK);
    }
}

/* A wrong call, another on each core of four. */
static Error wrong_call(unsigned core)
{
    void* p = NULL;
    Error e;

    switch (core % 4u) {
        case 0:
            e = canon_threadx_byte_allocate(&pool, 0, TX_NO_WAIT, &p);
            break;
        case 1:
            e = canon_threadx_mutex_put(&mutex);
            break;
        case 2:
            e = canon_threadx_queue_receive(&queue, TX_NULL, TX_NO_WAIT);
            break;
        default:
            e = canon_threadx_arena_create(NULL, &pool, ARENA_BYTES, TX_NO_WAIT);
            break;
    }
    return e;
}

static void all_fail(unsigned core)
{
    meet(1);
    seen[core].error = wrong_call(core);
}

/* ---- the director ---- */

static UINT state_of(TX_THREAD* thread)
{
    UINT state = 0xFFu;
    (void) tx_thread_info_get(thread, NULL, &state, NULL, NULL, NULL, NULL, NULL,   /* TX_NULL */
                              NULL);                  /* is a void*, which C++ does not convert */
    return state;
}

/* Whether the workers on the cores from first to last come to the state in
 * time. */
static int are(unsigned first, unsigned last, UINT state)
{
    unsigned ticks;
    for (ticks = 0; ticks < PATIENCE; ticks++) {
        unsigned core = first;
        while ((core <= last) && (state_of(&workers[core]) == state)) {
            core++;
        }
        if (core > last) {
            return 1;
        }
        (void) canon_threadx_sleep(1);
    }
    return 0;
}

static int all_are(UINT state)
{
    return are(0, CORES - 1u, state);
}

static void worker_entry(ULONG core)
{
    const Task t = task;
    t((unsigned) core);
    seen[core].returned = 1;
}

static void begin(Task t)
{
    unsigned core;

    task = t;
    arrived = 0;
    counter = 0;
    for (core = 0; core < CORES; core++) {
        seen[core].right = 0;
        seen[core].other = 0;
        seen[core].sum = 0;
        seen[core].error = ERR_UNKNOWN;
        seen[core].returned = 0;
        (void) canon_threadx_success(tx_thread_create(&workers[core], "worker", worker_entry,
                                                      core, worker_stacks[core], STACK_BYTES, 15,
                                                      15, TX_NO_TIME_SLICE, TX_DONT_START));
        (void) canon_threadx_success(tx_thread_smp_core_exclude(&workers[core], BUT(core)));
    }
    for (core = 0; core < CORES; core++) {
        (void) tx_thread_resume(&workers[core]);
    }
}

static void end(void)
{
    unsigned core;
    for (core = 0; core < CORES; core++) {
        (void) canon_threadx_success(tx_thread_terminate(&workers[core]));
        while (tx_thread_delete(&workers[core]) != TX_SUCCESS) {
            (void) canon_threadx_sleep(1);          /* not quite off its core yet */
        }
    }
}

/* The end of a task: every worker back, and what their calls came to. */
static void done(const char* name, unsigned long right)
{
    char label[96];
    unsigned long total = 0;
    unsigned long other = 0;
    unsigned core;

    (void) snprintf(label, sizeof label, "%s: every worker done", name);
    check(label, all_are(TX_COMPLETED), 1);
    for (core = 0; core < CORES; core++) {
        total += seen[core].right;
        other += seen[core].other;
    }
    (void) snprintf(label, sizeof label, "%s: calls as expected", name);
    check(label, (long) total, (long) right);
    (void) snprintf(label, sizeof label, "%s: calls that differ", name);
    check(label, (long) other, 0);
    end();
}

static unsigned long sums(void)
{
    unsigned long total = 0;
    unsigned core;
    for (core = 0; core < CORES; core++) {
        total += seen[core].sum;
    }
    return total;
}

static void statuses(void)
{
    const ULONG all = ((ULONG) 1u << (CORES - 1u)) | (((ULONG) 1u << (CORES - 1u)) - 1u);
    ULONG actual = 0;

    begin(together);
    done("a worker on each core, at the same time", CORES);

    begin(relay);
    (void) canon_threadx_success(tx_semaphore_put(&batons[0]));
    done("a baton round the cores", 2uL * ROUNDS * CORES);
    check("the baton back", (long) canon_threadx_semaphore_get(&batons[0], TX_NO_WAIT),
          (long) ERR_OK);
    check("and no other", (long) canon_threadx_semaphore_get(&batons[0], TX_NO_WAIT),
          (long) ERR_EMPTY);

    begin(waits_out);
    done("a wait that runs out on each core", 2uL * CORES);

    begin(waits_deleted);
    check("a worker waits on each core", all_are(TX_SEMAPHORE_SUSP), 1);
    check("semaphore_delete under them", (long) tx_semaphore_delete(&doomed), (long) TX_SUCCESS);
    done("a semaphore deleted under a wait", CORES);

    begin(waits_flag);
    check("a worker waits for its flag on each core", all_are(TX_EVENT_FLAG), 1);
    check("event_flags_set all", (long) canon_threadx_event_flags_set(&events, all, TX_OR),
          (long) ERR_OK);
    done("a flag for each core", CORES);
    check("each its own flag", (long) sums(), (long) CORES);
    check("every flag cleared",
          (long) canon_threadx_event_flags_get(&events, all, TX_OR, &actual, TX_NO_WAIT),
          (long) ERR_NOT_FOUND);
}

static void shared(void)
{
    unsigned long sum = 0;
    unsigned core;
    unsigned n;
    void* p = NULL;

    begin(counts);
    done("a mutex each core takes", 2uL * ROUNDS * CORES);
    check("the count under it", (long) counter, (long) (ROUNDS * CORES));

    begin(refused);
    done("a mutex one core keeps", 2uL * CORES);

    for (core = 0; core < CORES; core++) {
        for (n = 0; n < ROUNDS; n++) {              /* sent, and received */
            sum += ((core % 2u) == 0u) ? (2uL * ((core * ROUNDS) + n)) : 0uL;
        }
    }
    begin(passes);
    done("a queue between the cores", (unsigned long) ROUNDS * CORES);
    check("every message once", (long) sums(), (long) sum);

    begin(arenas);
    done("arenas on one pool", 3uL * ROUNDS * CORES);
    check("each arena its worker's alone", (long) sums(), (long) (ROUNDS * CORES * ARENA_USED));
    check("the pool whole again",
          (long) canon_threadx_byte_allocate(&pool, ARENAS, TX_NO_WAIT, &p), (long) ERR_OK);
    check("byte_release", (long) canon_threadx_byte_release(p), (long) ERR_OK);
}

#ifndef CANON_NO_REQUIRE
static volatile int stop;

/* One worker's check fails; the others run on, with no call to ThreadX. */
static void one_fails(unsigned core)
{
    if (core == (CORES - 1u)) {
        seen[core].error = wrong_call(2);
    } else {
        while (!stop) {
            seen[core].sum = seen[core].sum + 1u;
        }
    }
}

static void check_text(const char* name, const char* got, const char* expected)
{
    int ok = (got != NULL) && (strcmp(got, expected) == 0);
    checks++;
    as_expected += (unsigned) ok;
    printf("case %-46s got \"%s\" expected \"%s\" %s\n", name, got != NULL ? got : "(null)",
           expected, ok ? "ok" : "DIFFERS");
}

static int hooked(void)
{
    int right = 1;
    unsigned core;
    for (core = 0; core < CORES; core++) {
        right = right && (hook_thread[core] == &workers[core]);
        hook_thread[core] = NULL;
    }
    return right;
}

/* Whether the others' counts go up yet. */
static int run_on(void)
{
    unsigned core;
    for (core = 0; core < (CORES - 1u); core++) {
        const unsigned long before = seen[core].sum;
        unsigned ticks = 0;
        while ((seen[core].sum == before) && (ticks < PATIENCE)) {
            (void) canon_threadx_sleep(1);
            ticks++;
        }
        if (seen[core].sum == before) {
            return 0;
        }
    }
    return 1;
}

static int returned(void)
{
    int any = 0;
    unsigned core;
    for (core = 0; core < CORES; core++) {
        any += seen[core].returned;
    }
    return any;
}

static void failures(void)
{
    static const char* const messages[4] = {
        "TX_SIZE_ERROR", "TX_NOT_OWNED", "TX_PTR_ERROR",
        "canon_threadx_arena_create: arena cannot be NULL"
    };
    unsigned core;

    begin(one_fails);
    check("a check fails on one core: its worker suspended",
          are(CORES - 1u, CORES - 1u, TX_SUSPENDED), 1);
    check("the hook called once", (long) hook_calls, 1);
    check("for that worker, on that core",
          (long) (hook_thread[CORES - 1u] == &workers[CORES - 1u]), 1);
    check_text("its message", hook_msg[CORES - 1u], "TX_PTR_ERROR");
    check("the workers on the other cores run on", run_on(), 1);
    stop = 1;
    check("and come back", are(0, CORES - 2u, TX_COMPLETED), 1);
    check("the suspended one does not", (long) seen[CORES - 1u].returned, 0);
    end();
    hook_thread[CORES - 1u] = NULL;
    hook_calls = 0;

    begin(all_fail);
    check("a check fails on every core: all suspended", all_are(TX_SUSPENDED), 1);
    check("the hook called on each", (long) hook_calls, (long) CORES);
    check("each time for the worker there", hooked(), 1);
    for (core = 0; core < CORES; core++) {
        char label[32];
        (void) snprintf(label, sizeof label, "the message on core %u", core);
        check_text(label, hook_msg[core], messages[core % 4u]);
    }
    for (core = 0; core < CORES; core++) {
        (void) tx_thread_resume(&workers[core]);
    }
    check("resumed: all suspended again", all_are(TX_SUSPENDED), 1);
    check("the hook not called again", (long) hook_calls, (long) CORES);
    check("none ever back", (long) returned(), 0);
    end();
}
#else
static void failures(void)
{
    static const Error errors[4] = {
        ERR_INVALID_ARG, ERR_INVALID_STATE, ERR_INVALID_ARG, ERR_INVALID_ARG
    };
    unsigned core;

    begin(all_fail);
    check("a wrong call on every core: all done", all_are(TX_COMPLETED), 1);
    for (core = 0; core < CORES; core++) {
        char label[32];
        (void) snprintf(label, sizeof label, "the Error on core %u", core);
        check(label, (long) seen[core].error, (long) errors[core % 4u]);
    }
    check("the hook never called", (long) hook_calls, 0);
    end();
}
#endif

static void director_entry(ULONG input)
{
    (void) input;
    statuses();
    shared();
    failures();
    printf("smp_test: %u checks, %u as expected\n", checks, as_expected);
    finish(as_expected == checks ? 0 : 1);
}

void tx_application_define(void* first_unused_memory)
{
    unsigned core;

    (void) first_unused_memory;
    canon_threadx_init();
    for (core = 0; core < CORES; core++) {
        (void) canon_threadx_success(tx_semaphore_create(&batons[core], "baton", 0));
    }
    (void) canon_threadx_success(tx_semaphore_create(&empty, "empty", 0));
    (void) canon_threadx_success(tx_semaphore_create(&doomed, "doomed", 0));
    (void) canon_threadx_success(tx_mutex_create(&mutex, "mutex", TX_NO_INHERIT));
    (void) canon_threadx_success(tx_queue_create(&queue, "queue", TX_1_ULONG, queue_area,
                                                 sizeof queue_area));
    (void) canon_threadx_success(tx_event_flags_create(&events, "events"));
    (void) canon_threadx_success(tx_byte_pool_create(&pool, "pool", pool_area, sizeof pool_area));
    (void) canon_threadx_success(tx_thread_create(&director, "director", director_entry, 0,
                                                  director_stack, sizeof director_stack, 10, 10,
                                                  TX_NO_TIME_SLICE, TX_DONT_START));
    (void) canon_threadx_success(tx_thread_smp_core_exclude(&director, BUT(0)));
    (void) tx_thread_resume(&director);
}

#ifdef CANON_NO_REQUIRE
#define MODE "CANON_NO_REQUIRE"
#else
#define MODE "contracts on"
#endif

int main(void)
{
#ifdef _WIN32                           /* as adapter_test.c */
    setvbuf(stdout, NULL, _IONBF, 0);
#else
    setvbuf(stdout, NULL, _IOLBF, 0);
#endif
    printf("smp_test: ThreadX %d.%d.%d.%d, %u cores, %s\n", THREADX_MAJOR_VERSION,
           THREADX_MINOR_VERSION, THREADX_PATCH_VERSION, THREADX_BUILD_VERSION, CORES, MODE);
    tx_kernel_enter();
    return 0;
}
