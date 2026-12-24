/*
 * adapter_test.c -- integrations/threadx/canon_threadx.h against ThreadX
 * itself (VERIFY-321).
 *
 * Built and run by tools/threadx/adapter.py on ThreadX's Linux port, at
 * x86_64 and at i386, on its Windows ports at x64 and at x86 (VERIFY-345),
 * and under QEMU on its Cortex-M0, M4, M7, M33 and M55 ports (VERIFY-323,
 * VERIFY-325) and its RISC-V 32 and 64 ports (VERIFY-326), twice at each: as
 * it is, and with CANON_NO_REQUIRE.
 * Each check prints "case NAME got N expected N ok|DIFFERS"; the last line
 * is "adapter_test: N checks, M as expected", and the program exits 0 only
 * if M is N.
 *
 *   - canon_threadx_error(): each outcome of the header's table, without a
 *     wait and with one; canon_threadx_wrong_call_error(), each status
 *     ThreadX defines and one it does not; canon_threadx_status_name() and
 *     canon_threadx_is_outcome() at their edges.
 *   - The wrappers on ThreadX's own objects: each outcome a correct call
 *     comes to, without a wait and after a wait that runs out (a real
 *     timeout, of 2 ticks), a wait another thread aborts, an object deleted
 *     under a waiting thread.
 *   - Arenas on byte pools: CANON_THREADX_POOL_BYTES(256) bytes give an
 *     arena of 256 bytes and no more; release gives the block back.
 *   - A wrong call (the default build): a thread of priority 5, resumed
 *     from this one, of priority 10, makes it; the handler canon_threadx_init()
 *     installed calls the hook below, which records the function and the
 *     message, then suspends that thread: it never returns to its code, and
 *     resumed, it suspends again. With CANON_NO_REQUIRE: the Error each
 *     wrong call returns instead, and the hook never called.
 *
 * On ThreadX built for several cores the threads here, which count on the
 * more urgent one to run while the other waits, are all kept to core 0
 * (VERIFY-343); smp_test.c has one on each core.
 */
#define CANON_CONTRACT_IMPL
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "canon_threadx.h"

#if defined(__LP64__) || defined(_WIN64)    /* x86_64 and RISC-V 64, and Windows at x64 */
#define WIDE 1
#else
#define WIDE 0
#endif
#define EXPECT(wide, narrow) ((long) (WIDE ? (wide) : (narrow)))

#define POOL_BYTES 4096u
#define STACK_BYTES 16384u
#define ARENA_BYTES 256u
#define TICKS 2u

static TX_THREAD test_thread;
static TX_THREAD helper_thread;
static ALIGN_TYPE test_stack[STACK_BYTES / sizeof(ALIGN_TYPE)];
static ALIGN_TYPE helper_stack[STACK_BYTES / sizeof(ALIGN_TYPE)];
static ALIGN_TYPE spare_stack[STACK_BYTES / sizeof(ALIGN_TYPE)];
static TX_THREAD spare_thread;
#ifndef CANON_NO_REQUIRE
static TX_THREAD victim_thread;
static ALIGN_TYPE victim_stack[STACK_BYTES / sizeof(ALIGN_TYPE)];
#endif

static TX_BYTE_POOL pool;
static ALIGN_TYPE pool_area[POOL_BYTES / sizeof(ALIGN_TYPE)];
static TX_BYTE_POOL arena_pool;
static ALIGN_TYPE arena_pool_area[CANON_THREADX_POOL_BYTES(ARENA_BYTES) / sizeof(ALIGN_TYPE)];
static TX_BLOCK_POOL blocks;
static ALIGN_TYPE blocks_area[256u / sizeof(ALIGN_TYPE)];
static TX_QUEUE queue;
static ULONG queue_area[4];
static TX_SEMAPHORE sem;
static TX_SEMAPHORE gate;
static TX_SEMAPHORE doomed;
static TX_MUTEX mutex;
static TX_EVENT_FLAGS_GROUP events;

/* What the hook saw. */
static volatile unsigned hook_calls;
static const char* volatile hook_func;
static const char* volatile hook_msg;

/* What the helper and the victim did. */
static volatile int helper_task;
static volatile Error helper_error;
#ifndef CANON_NO_REQUIRE
static volatile int victim_task;
static volatile int victim_returned;
#endif

static unsigned checks;
static unsigned as_expected;

/* The program's end, with no tick while it ends. On ThreadX's Windows ports
 * the tick is a thread that stops this one and lets it go on, and the end of
 * the program could take it away between the two (VERIFY-345). */
static void finish(int status)
{
    fflush(stdout);
    (void) tx_interrupt_control(TX_INT_DISABLE);
    exit(status);
}

void canon_threadx_contract_failed(const char* file, int line, const char* func,
                                   const char* expr, const char* msg)
{
    (void) file;
    (void) line;
    (void) expr;
#ifndef CANON_NO_REQUIRE
    if (tx_thread_identify() != &victim_thread) {   /* the test's own: it cannot go on */
        printf("adapter_test: %s: %s\n", func, msg);
        finish(1);
    }
#endif
    hook_calls++;
    hook_func = func;
    hook_msg = msg;
}

static void check(const char* name, long got, long expected)
{
    int ok = (got == expected);
    checks++;
    as_expected += (unsigned) ok;
    printf("case %-46s got %ld expected %ld %s\n", name, got, expected, ok ? "ok" : "DIFFERS");
}

static void check_text(const char* name, const char* got, const char* expected)
{
    int ok = (got != NULL) && (strcmp(got, expected) == 0);
    checks++;
    as_expected += (unsigned) ok;
    printf("case %-46s got \"%s\" expected \"%s\" %s\n", name, got != NULL ? got : "(null)",
           expected, ok ? "ok" : "DIFFERS");
}

/* A thread created and started. */
static void start(TX_THREAD* thread, VOID (*entry)(ULONG), ALIGN_TYPE* stack, UINT priority)
{
    (void) canon_threadx_success(tx_thread_create(thread, "adapter_test", entry, 0, stack,
                                                  STACK_BYTES, priority, priority,
                                                  TX_NO_TIME_SLICE, TX_DONT_START));
#ifdef TX_THREAD_SMP_MAX_CORES
    (void) canon_threadx_success(tx_thread_smp_core_exclude(thread, ~(ULONG) 1u));
#endif
    (void) tx_thread_resume(thread);
}

/* ---- the helper: a thread of priority 5 that does one task ---- */

enum { HOLD_MUTEX = 1, SLEEP_LONG, WAIT_DOOMED };

static void helper_entry(ULONG input)
{
    (void) input;
    switch (helper_task) {
        case HOLD_MUTEX:
            helper_error = canon_threadx_mutex_get(&mutex, TX_NO_WAIT);
            (void) canon_threadx_semaphore_get(&gate, TX_WAIT_FOREVER);
            (void) canon_threadx_mutex_put(&mutex);
            break;
        case SLEEP_LONG:
            helper_error = canon_threadx_sleep(1000u);
            break;
        case WAIT_DOOMED:
            helper_error = canon_threadx_semaphore_get(&doomed, TX_WAIT_FOREVER);
            break;
        default:
            break;
    }
}

static void helper_run(int task)
{
    helper_task = task;
    helper_error = ERR_UNKNOWN;
    start(&helper_thread, helper_entry, helper_stack, 5);
}

static void helper_done(void)
{
    (void) tx_thread_terminate(&helper_thread);
    (void) tx_thread_delete(&helper_thread);
}

/* ---- the mapping, alone ---- */

static void mapping(void)
{
    static const struct { const char* name; UINT status; Error now; Error waited; } rows[] = {
        { "TX_SUCCESS",             TX_SUCCESS,             ERR_OK,                ERR_OK },
        { "TX_SUSPEND_LIFTED",      TX_SUSPEND_LIFTED,      ERR_OK,                ERR_OK },
        { "TX_DELETED",             TX_DELETED,             ERR_INVALID_STATE,     ERR_INVALID_STATE },
        { "TX_WAIT_ABORTED",        TX_WAIT_ABORTED,        ERR_INVALID_STATE,     ERR_INVALID_STATE },
        { "TX_NO_EVENTS",           TX_NO_EVENTS,           ERR_NOT_FOUND,         ERR_TIMEOUT },
        { "TX_QUEUE_EMPTY",         TX_QUEUE_EMPTY,         ERR_EMPTY,             ERR_TIMEOUT },
        { "TX_QUEUE_FULL",          TX_QUEUE_FULL,          ERR_CAPACITY_EXCEEDED, ERR_TIMEOUT },
        { "TX_NO_INSTANCE",         TX_NO_INSTANCE,         ERR_EMPTY,             ERR_TIMEOUT },
        { "TX_NO_MEMORY",           TX_NO_MEMORY,           ERR_OUT_OF_MEMORY,     ERR_TIMEOUT },
        { "TX_NOT_AVAILABLE",       TX_NOT_AVAILABLE,       ERR_INVALID_STATE,     ERR_TIMEOUT },
        { "TX_CEILING_EXCEEDED",    TX_CEILING_EXCEEDED,    ERR_CAPACITY_EXCEEDED, ERR_CAPACITY_EXCEEDED },
        { "TX_FEATURE_NOT_ENABLED", TX_FEATURE_NOT_ENABLED, ERR_NOT_SUPPORTED,     ERR_NOT_SUPPORTED },
    };
    static const struct { const char* name; UINT status; Error e; } wrong[] = {
        { "TX_SUCCESS",             TX_SUCCESS,             ERR_INVALID_STATE },
        { "TX_DELETED",             TX_DELETED,             ERR_INVALID_STATE },
        { "TX_POOL_ERROR",          TX_POOL_ERROR,          ERR_INVALID_ARG },
        { "TX_PTR_ERROR",           TX_PTR_ERROR,           ERR_INVALID_ARG },
        { "TX_WAIT_ERROR",          TX_WAIT_ERROR,          ERR_INVALID_STATE },
        { "TX_SIZE_ERROR",          TX_SIZE_ERROR,          ERR_INVALID_ARG },
        { "TX_GROUP_ERROR",         TX_GROUP_ERROR,         ERR_INVALID_ARG },
        { "TX_NO_EVENTS",           TX_NO_EVENTS,           ERR_INVALID_STATE },
        { "TX_OPTION_ERROR",        TX_OPTION_ERROR,        ERR_INVALID_ARG },
        { "TX_QUEUE_ERROR",         TX_QUEUE_ERROR,         ERR_INVALID_ARG },
        { "TX_QUEUE_EMPTY",         TX_QUEUE_EMPTY,         ERR_INVALID_STATE },
        { "TX_QUEUE_FULL",          TX_QUEUE_FULL,          ERR_INVALID_STATE },
        { "TX_SEMAPHORE_ERROR",     TX_SEMAPHORE_ERROR,     ERR_INVALID_ARG },
        { "TX_NO_INSTANCE",         TX_NO_INSTANCE,         ERR_INVALID_STATE },
        { "TX_THREAD_ERROR",        TX_THREAD_ERROR,        ERR_INVALID_ARG },
        { "TX_PRIORITY_ERROR",      TX_PRIORITY_ERROR,      ERR_INVALID_ARG },
        { "0x10",                   TX_NO_MEMORY,           ERR_INVALID_ARG },
        { "TX_DELETE_ERROR",        TX_DELETE_ERROR,        ERR_INVALID_STATE },
        { "TX_RESUME_ERROR",        TX_RESUME_ERROR,        ERR_INVALID_STATE },
        { "TX_CALLER_ERROR",        TX_CALLER_ERROR,        ERR_INVALID_STATE },
        { "TX_SUSPEND_ERROR",       TX_SUSPEND_ERROR,       ERR_INVALID_STATE },
        { "TX_TIMER_ERROR",         TX_TIMER_ERROR,         ERR_INVALID_ARG },
        { "TX_TICK_ERROR",          TX_TICK_ERROR,          ERR_INVALID_ARG },
        { "TX_ACTIVATE_ERROR",      TX_ACTIVATE_ERROR,      ERR_INVALID_ARG },
        { "TX_THRESH_ERROR",        TX_THRESH_ERROR,        ERR_INVALID_ARG },
        { "TX_SUSPEND_LIFTED",      TX_SUSPEND_LIFTED,      ERR_INVALID_STATE },
        { "TX_WAIT_ABORTED",        TX_WAIT_ABORTED,        ERR_INVALID_STATE },
        { "TX_WAIT_ABORT_ERROR",    TX_WAIT_ABORT_ERROR,    ERR_INVALID_STATE },
        { "TX_MUTEX_ERROR",         TX_MUTEX_ERROR,         ERR_INVALID_ARG },
        { "TX_NOT_AVAILABLE",       TX_NOT_AVAILABLE,       ERR_INVALID_STATE },
        { "TX_NOT_OWNED",           TX_NOT_OWNED,           ERR_INVALID_STATE },
        { "TX_INHERIT_ERROR",       TX_INHERIT_ERROR,       ERR_INVALID_ARG },
        { "TX_NOT_DONE",            TX_NOT_DONE,            ERR_INVALID_STATE },
        { "TX_CEILING_EXCEEDED",    TX_CEILING_EXCEEDED,    ERR_INVALID_STATE },
        { "TX_INVALID_CEILING",     TX_INVALID_CEILING,     ERR_INVALID_ARG },
        { "TX_FEATURE_NOT_ENABLED", TX_FEATURE_NOT_ENABLED, ERR_NOT_SUPPORTED },
        { "0x42, not defined",      0x42u,                  ERR_UNKNOWN },
    };
    char name[96];
    size_t i;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++) {
        (void) snprintf(name, sizeof name, "error %s, no wait", rows[i].name);
        check(name, (long) canon_threadx_error(rows[i].status, TX_NO_WAIT), (long) rows[i].now);
        (void) snprintf(name, sizeof name, "error %s, a wait", rows[i].name);
        check(name, (long) canon_threadx_error(rows[i].status, TICKS), (long) rows[i].waited);
    }
    for (i = 0; i < sizeof wrong / sizeof wrong[0]; i++) {
        (void) snprintf(name, sizeof name, "wrong call %s", wrong[i].name);
        check(name, (long) canon_threadx_wrong_call_error(wrong[i].status), (long) wrong[i].e);
    }
    check_text("name TX_PTR_ERROR", canon_threadx_status_name(TX_PTR_ERROR), "TX_PTR_ERROR");
    check_text("name 0x10", canon_threadx_status_name(0x10u), "TX_NO_MEMORY or TX_START_ERROR");
    check_text("name 0x42", canon_threadx_status_name(0x42u), "not a ThreadX status");
    check("is_outcome TX_SUCCESS", (long) canon_threadx_is_outcome(TX_SUCCESS), 1);
    check("is_outcome TX_PTR_ERROR", (long) canon_threadx_is_outcome(TX_PTR_ERROR), 0);
    check("is_outcome 0x10", (long) canon_threadx_is_outcome(0x10u), 1);
    check("is_outcome 0x42", (long) canon_threadx_is_outcome(0x42u), 0);
}

/* ---- the wrappers on ThreadX's objects ---- */

static void services(void)
{
    void* p = &p;
    void* block = NULL;
    void* taken[8];
    ULONG message = 7;
    ULONG received = 0;
    ULONG actual = 0;
    unsigned given = 0;
    unsigned i;

    check("byte_allocate 64", (long) canon_threadx_byte_allocate(&pool, 64, TX_NO_WAIT, &p),
          (long) ERR_OK);
    check("byte_allocate 64 gave memory", (long) (p != NULL), 1);
    check("byte_allocate whole pool, no wait",
          (long) canon_threadx_byte_allocate(&pool, POOL_BYTES, TX_NO_WAIT, &block),
          (long) ERR_OUT_OF_MEMORY);
    check("byte_allocate failed gave NULL", (long) (block == NULL), 1);
    check("byte_allocate whole pool, 2 ticks",
          (long) canon_threadx_byte_allocate(&pool, POOL_BYTES, TICKS, &block),
          (long) ERR_TIMEOUT);
    check("byte_release", (long) canon_threadx_byte_release(p), (long) ERR_OK);

    for (i = 0; i < 8u; i++) {
        if (canon_threadx_block_allocate(&blocks, TX_NO_WAIT, &taken[given]) == ERR_OK) {
            given++;
        }
    }
    check("block_allocate until none", (long) given, EXPECT(6, 7));
    check("block_allocate none, no wait",
          (long) canon_threadx_block_allocate(&blocks, TX_NO_WAIT, &block),
          (long) ERR_OUT_OF_MEMORY);
    check("block_allocate none, 2 ticks",
          (long) canon_threadx_block_allocate(&blocks, TICKS, &block), (long) ERR_TIMEOUT);
    for (i = 0; i < given; i++) {
        check("block_release", (long) canon_threadx_block_release(taken[i]), (long) ERR_OK);
    }

    check("queue_receive empty, no wait",
          (long) canon_threadx_queue_receive(&queue, &received, TX_NO_WAIT), (long) ERR_EMPTY);
    check("queue_receive empty, 2 ticks",
          (long) canon_threadx_queue_receive(&queue, &received, TICKS), (long) ERR_TIMEOUT);
    for (i = 0; i < 4u; i++) {
        check("queue_send", (long) canon_threadx_queue_send(&queue, &message, TX_NO_WAIT),
              (long) ERR_OK);
    }
    check("queue_send full, no wait",
          (long) canon_threadx_queue_send(&queue, &message, TX_NO_WAIT),
          (long) ERR_CAPACITY_EXCEEDED);
    check("queue_send full, 2 ticks", (long) canon_threadx_queue_send(&queue, &message, TICKS),
          (long) ERR_TIMEOUT);
    for (i = 0; i < 4u; i++) {
        received = 0;
        check("queue_receive", (long) canon_threadx_queue_receive(&queue, &received, TX_NO_WAIT),
              (long) ERR_OK);
        check("queue_receive the message", (long) received, 7);
    }

    check("semaphore_get at 0, no wait", (long) canon_threadx_semaphore_get(&sem, TX_NO_WAIT),
          (long) ERR_EMPTY);
    check("semaphore_get at 0, 2 ticks", (long) canon_threadx_semaphore_get(&sem, TICKS),
          (long) ERR_TIMEOUT);
    check("semaphore_ceiling_put 1", (long) canon_threadx_semaphore_ceiling_put(&sem, 1),
          (long) ERR_OK);
    check("semaphore_ceiling_put 1 at 1", (long) canon_threadx_semaphore_ceiling_put(&sem, 1),
          (long) ERR_CAPACITY_EXCEEDED);
    check("semaphore_get", (long) canon_threadx_semaphore_get(&sem, TX_NO_WAIT), (long) ERR_OK);
    check("semaphore_put", (long) canon_threadx_semaphore_put(&sem), (long) ERR_OK);
    check("semaphore_get after put", (long) canon_threadx_semaphore_get(&sem, TX_NO_WAIT),
          (long) ERR_OK);

    helper_run(HOLD_MUTEX);
    check("helper mutex_get", (long) helper_error, (long) ERR_OK);
    check("mutex_get, the helper's, no wait", (long) canon_threadx_mutex_get(&mutex, TX_NO_WAIT),
          (long) ERR_INVALID_STATE);
    check("mutex_get, the helper's, 2 ticks", (long) canon_threadx_mutex_get(&mutex, TICKS),
          (long) ERR_TIMEOUT);
    check("semaphore_put, the helper's gate", (long) canon_threadx_semaphore_put(&gate),
          (long) ERR_OK);
    check("mutex_get, released", (long) canon_threadx_mutex_get(&mutex, TX_NO_WAIT),
          (long) ERR_OK);
    check("mutex_put", (long) canon_threadx_mutex_put(&mutex), (long) ERR_OK);
    helper_done();

    check("event_flags_get none set, no wait",
          (long) canon_threadx_event_flags_get(&events, 0x1u, TX_OR, &actual, TX_NO_WAIT),
          (long) ERR_NOT_FOUND);
    check("event_flags_get none set, 2 ticks",
          (long) canon_threadx_event_flags_get(&events, 0x1u, TX_OR, &actual, TICKS),
          (long) ERR_TIMEOUT);
    check("event_flags_set", (long) canon_threadx_event_flags_set(&events, 0x1u, TX_OR),
          (long) ERR_OK);
    check("event_flags_get OR_CLEAR",
          (long) canon_threadx_event_flags_get(&events, 0x1u, TX_OR_CLEAR, &actual, TX_NO_WAIT),
          (long) ERR_OK);
    check("event_flags_get the flags", (long) actual, 1);

    check("sleep 1 tick", (long) canon_threadx_sleep(1), (long) ERR_OK);
    helper_run(SLEEP_LONG);
    check("thread_wait_abort the sleeper", (long) tx_thread_wait_abort(&helper_thread),
          (long) TX_SUCCESS);
    check("sleep aborted", (long) helper_error, (long) ERR_INVALID_STATE);
    helper_done();

    helper_run(WAIT_DOOMED);
    check("semaphore_delete under a waiter", (long) tx_semaphore_delete(&doomed),
          (long) TX_SUCCESS);
    check("semaphore_get, deleted", (long) helper_error, (long) ERR_INVALID_STATE);
    helper_done();
}

/* ---- arenas on byte pools ---- */

static void arenas(void)
{
    Arena arena;
    void* first;

    memset(&arena, 0, sizeof arena);
    check("POOL_BYTES(256)", (long) CANON_THREADX_POOL_BYTES(ARENA_BYTES), EXPECT(288, 272));
    check("arena_create 256", (long) canon_threadx_arena_create(&arena, &arena_pool, ARENA_BYTES,
                                                                TX_NO_WAIT), (long) ERR_OK);
    check("arena capacity", (long) arena_capacity(&arena), (long) ARENA_BYTES);
    first = arena_alloc(&arena, 100);
    check("arena_alloc 100", (long) (first != NULL), 1);
    check("arena_alloc 100 inside the pool",
          (long) (((UCHAR*) first >= (UCHAR*) arena_pool_area) &&
                  ((UCHAR*) first < (UCHAR*) arena_pool_area + sizeof arena_pool_area)), 1);
    check("byte_allocate 1 more, no wait",
          (long) canon_threadx_byte_allocate(&arena_pool, 1, TX_NO_WAIT, &first),
          (long) ERR_OUT_OF_MEMORY);
    check("byte_allocate 1 more, 2 ticks",
          (long) canon_threadx_byte_allocate(&arena_pool, 1, TICKS, &first), (long) ERR_TIMEOUT);
    check("arena_release", (long) canon_threadx_arena_release(&arena), (long) ERR_OK);
    check("arena released, capacity", (long) arena.capacity, 0);
    check("arena released, buffer", (long) (arena.buffer == NULL), 1);
    check("arena_create 256 + ALIGN_TYPE",
          (long) canon_threadx_arena_create(&arena, &arena_pool, ARENA_BYTES + sizeof(ALIGN_TYPE),
                                            TX_NO_WAIT), (long) ERR_OUT_OF_MEMORY);
    check("arena_create 256 again", (long) canon_threadx_arena_create(&arena, &arena_pool,
                                                                      ARENA_BYTES, TX_NO_WAIT),
          (long) ERR_OK);
    check("arena_release again", (long) canon_threadx_arena_release(&arena), (long) ERR_OK);
}

/* ---- wrong calls ---- */

enum {
    SIZE_ZERO = 1, RELEASE_TWICE, MUTEX_NOT_OWNED, START_OPTION, FLAGS_OPTION,
    RECEIVE_NULL, ARENA_NULL, OWN_CHECK
};

static Error wrong_call(int task)
{
    void* p = NULL;
    ULONG actual = 0;
    Error e = ERR_UNKNOWN;

    switch (task) {
        case SIZE_ZERO:
            e = canon_threadx_byte_allocate(&pool, 0, TX_NO_WAIT, &p);
            break;
        case RELEASE_TWICE:
            (void) canon_threadx_byte_allocate(&pool, 8, TX_NO_WAIT, &p);
            (void) canon_threadx_byte_release(p);
            e = canon_threadx_byte_release(p);
            break;
        case MUTEX_NOT_OWNED:
            e = canon_threadx_mutex_put(&mutex);
            break;
        case START_OPTION:
            e = canon_threadx_success(tx_thread_create(&spare_thread, "spare", helper_entry, 0,
                                                       spare_stack, sizeof spare_stack, 5, 5,
                                                       TX_NO_TIME_SLICE, 2));
            break;
        case FLAGS_OPTION:
            e = canon_threadx_event_flags_get(&events, 0x1u, 4, &actual, TX_NO_WAIT);
            break;
        case RECEIVE_NULL:
            e = canon_threadx_queue_receive(&queue, TX_NULL, TX_NO_WAIT);
            break;
        case ARENA_NULL:
            e = canon_threadx_arena_create(NULL, &pool, 64, TX_NO_WAIT);
            break;
        case OWN_CHECK:
            require_msg(task < 0, "adapter_test: the application's own check");
            e = ERR_OK;
            break;
        default:
            break;
    }
    return e;
}

#ifndef CANON_NO_REQUIRE
static UINT state_of(TX_THREAD* thread)
{
    UINT state = 0xFFu;
    (void) tx_thread_info_get(thread, NULL, &state, NULL, NULL, NULL, NULL, NULL,   /* TX_NULL */
                              NULL);                  /* is a void*, which C++ does not convert */
    return state;
}

static void victim_entry(ULONG input)
{
    (void) input;
    (void) wrong_call(victim_task);
    victim_returned = 1;
}

static void contract(int task, const char* name, const char* func, const char* msg)
{
    char label[96];
    unsigned before = hook_calls;

    victim_task = task;
    victim_returned = 0;
    start(&victim_thread, victim_entry, victim_stack, 5);
    (void) snprintf(label, sizeof label, "%s: hook called once", name);
    check(label, (long) (hook_calls - before), 1);
    (void) snprintf(label, sizeof label, "%s: function", name);
    check_text(label, hook_func, func);
    (void) snprintf(label, sizeof label, "%s: message", name);
    check_text(label, hook_msg, msg);
    (void) snprintf(label, sizeof label, "%s: thread suspended", name);
    check(label, (long) state_of(&victim_thread), (long) TX_SUSPENDED);
    (void) tx_thread_resume(&victim_thread);
    (void) snprintf(label, sizeof label, "%s: resumed, suspended again", name);
    check(label, (long) state_of(&victim_thread), (long) TX_SUSPENDED);
    (void) snprintf(label, sizeof label, "%s: never returned", name);
    check(label, victim_returned + (int) (hook_calls - before), 1);
    (void) tx_thread_terminate(&victim_thread);
    (void) tx_thread_delete(&victim_thread);
}

static void wrong_calls(void)
{
    contract(SIZE_ZERO, "byte_allocate size 0", "canon_threadx_error", "TX_SIZE_ERROR");
    contract(RELEASE_TWICE, "byte_release twice", "canon_threadx_success", "TX_PTR_ERROR");
    contract(MUTEX_NOT_OWNED, "mutex_put not owned", "canon_threadx_success", "TX_NOT_OWNED");
    contract(START_OPTION, "thread_create auto_start 2", "canon_threadx_success",
             "TX_NO_MEMORY or TX_START_ERROR");
    contract(FLAGS_OPTION, "event_flags_get option 4", "canon_threadx_error",
             "TX_OPTION_ERROR");
    contract(RECEIVE_NULL, "queue_receive NULL", "canon_threadx_error", "TX_PTR_ERROR");
    contract(ARENA_NULL, "arena_create NULL", "canon_threadx_arena_create",
             "canon_threadx_arena_create: arena cannot be NULL");
    contract(OWN_CHECK, "the application's check", "wrong_call",
             "adapter_test: the application's own check");
}
#else
static void wrong_calls(void)
{
    check("NO_REQUIRE byte_allocate size 0", (long) wrong_call(SIZE_ZERO), (long) ERR_INVALID_ARG);
    check("NO_REQUIRE byte_release twice", (long) wrong_call(RELEASE_TWICE),
          (long) ERR_INVALID_ARG);
    check("NO_REQUIRE mutex_put not owned", (long) wrong_call(MUTEX_NOT_OWNED),
          (long) ERR_INVALID_STATE);
    check("NO_REQUIRE thread_create auto_start 2", (long) wrong_call(START_OPTION),
          (long) ERR_INVALID_ARG);
    check("NO_REQUIRE event_flags_get option 4", (long) wrong_call(FLAGS_OPTION),
          (long) ERR_INVALID_ARG);
    check("NO_REQUIRE queue_receive NULL", (long) wrong_call(RECEIVE_NULL),
          (long) ERR_INVALID_ARG);
    check("NO_REQUIRE arena_create NULL", (long) wrong_call(ARENA_NULL), (long) ERR_INVALID_ARG);
    check("NO_REQUIRE the application's check", (long) wrong_call(OWN_CHECK), (long) ERR_OK);
    check("NO_REQUIRE hook never called", (long) hook_calls, 0);
}
#endif

static void test_entry(ULONG input)
{
    (void) input;
    mapping();
    services();
    arenas();
    wrong_calls();
    printf("adapter_test: %u checks, %u as expected\n", checks, as_expected);
    finish(as_expected == checks ? 0 : 1);
}

void tx_application_define(void* first_unused_memory)
{
    (void) first_unused_memory;
    canon_threadx_init();
    (void) canon_threadx_success(tx_byte_pool_create(&pool, "pool", pool_area, POOL_BYTES));
    (void) canon_threadx_success(tx_byte_pool_create(&arena_pool, "arena pool", arena_pool_area,
                                                     sizeof arena_pool_area));
    (void) canon_threadx_success(tx_block_pool_create(&blocks, "blocks", 32, blocks_area,
                                                      sizeof blocks_area));
    (void) canon_threadx_success(tx_queue_create(&queue, "queue", TX_1_ULONG, queue_area,
                                                 sizeof queue_area));
    (void) canon_threadx_success(tx_semaphore_create(&sem, "sem", 0));
    (void) canon_threadx_success(tx_semaphore_create(&gate, "gate", 0));
    (void) canon_threadx_success(tx_semaphore_create(&doomed, "doomed", 0));
    (void) canon_threadx_success(tx_mutex_create(&mutex, "mutex", TX_NO_INHERIT));
    (void) canon_threadx_success(tx_event_flags_create(&events, "events"));
    start(&test_thread, test_entry, test_stack, 10);
}

#ifdef CANON_NO_REQUIRE
#define MODE "CANON_NO_REQUIRE"
#else
#define MODE "contracts on"
#endif

int main(void)
{
    /* Line by line, so that a run stopped by its time limit keeps what it
       printed; the first line, here, before ThreadX starts, has the C
       library set its buffer up outside any ThreadX thread. Microsoft's
       has no buffer by the line: there each printf goes out at once. */
#ifdef _WIN32
    setvbuf(stdout, NULL, _IONBF, 0);
#else
    setvbuf(stdout, NULL, _IOLBF, 0);
#endif
    printf("adapter_test: ThreadX %d.%d.%d.%d, %s, %s\n", THREADX_MAJOR_VERSION,
           THREADX_MINOR_VERSION, THREADX_PATCH_VERSION, THREADX_BUILD_VERSION,
           WIDE ? "64 bits" : "32 bits", MODE);
    tx_kernel_enter();
    return 0;
}
