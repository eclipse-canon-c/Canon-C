/*
 * tx_status.c -- VERIFY-320's program: what ThreadX's services return,
 * measured on the kernel itself, before Canon-C maps any of it.
 *
 * Canon-C's ThreadX adapter will turn each status a service returns into a
 * Canon-C Error, and put an arena on a byte pool. Both rest on what the
 * kernel does, not on what its manual says it does, so this program asks
 * the kernel: each call below is made where its outcome is known from
 * ThreadX's sources at the pinned commit (common/src/txe_*.c, the checks
 * the API runs with error checking on, which is the default, and the
 * services behind them), and the program prints, for each, the status it
 * got and the one expected. The expectations were written from those
 * sources before any run (VERIFY-320's predictions).
 *
 * Measured:
 *   - the sizes of UINT, ULONG, ALIGN_TYPE and a pointer, and of each
 *     control block (those printed alone, not expected);
 *   - calls from initialization (tx_application_define), where nothing may
 *     wait or sleep;
 *   - a byte pool's errors, and its geometry: what a fresh pool of 4096
 *     bytes has available, the largest block it gives, where three blocks
 *     land and what each costs, what a release gives back;
 *   - a block pool's count of blocks, and its exhaustion;
 *   - a queue's empty and full, a semaphore's ceiling, a mutex's owner,
 *     event flags, a thread's creation errors, a thread's suspension,
 *     resumption, abort and deletion, a timer and the tick.
 *
 * Each line is "case NAME got 0xNN expected 0xNN ok|DIFFERS" for a status,
 * "value NAME got N expected N ok|DIFFERS" for a number, or "size NAME N";
 * the last, "tx_status: N checks, M as expected". The program exits 0 when
 * M is N, 1 otherwise. Expectations that differ by width are written out
 * for each: x86_64 (the Linux port's 64-bit build: ALIGN_TYPE 8 bytes),
 * and 32 bits (its -m32 build, and Cortex-M: ALIGN_TYPE 4 bytes).
 */
#include <stdio.h>
#include <stdlib.h>

#include "tx_api.h"

#if defined(__x86_64__)
#define WIDE 1
#else
#define WIDE 0
#endif

/* x86_64 : 32 bits */
#define EXPECT(wide, narrow) ((unsigned long) (WIDE ? (wide) : (narrow)))

#define POOL_BYTES 4096u
#define BLOCK_POOL_BYTES 256u
#define STACK_BYTES 16384u

static TX_THREAD test_thread;
static TX_THREAD helper_thread;
static TX_THREAD spare_thread;
static ALIGN_TYPE test_stack[STACK_BYTES / sizeof(ALIGN_TYPE)];
static ALIGN_TYPE helper_stack[STACK_BYTES / sizeof(ALIGN_TYPE)];
static ALIGN_TYPE spare_stack[STACK_BYTES / sizeof(ALIGN_TYPE)];

static TX_BYTE_POOL pool;
static TX_BYTE_POOL pool2;
static ALIGN_TYPE pool_area[POOL_BYTES / sizeof(ALIGN_TYPE)];
static ALIGN_TYPE small_area[POOL_BYTES / sizeof(ALIGN_TYPE)];

static TX_BLOCK_POOL bpool;
static TX_BLOCK_POOL bpool2;
static ALIGN_TYPE bpool_area[BLOCK_POOL_BYTES / sizeof(ALIGN_TYPE)];
static ALIGN_TYPE bpool2_area[BLOCK_POOL_BYTES / sizeof(ALIGN_TYPE)];

static TX_QUEUE queue;
static TX_QUEUE queue2;
static ULONG queue_area[4];
static ULONG queue2_area[4];

static TX_SEMAPHORE sem;
static TX_SEMAPHORE gate;
static TX_MUTEX mutex;
static TX_MUTEX mutex2;
static TX_EVENT_FLAGS_GROUP events;
static TX_TIMER timer;
static TX_TIMER timer2;

static volatile ULONG timer_count;

/* What tx_application_define got, checked by the test thread. */
static UINT init_pool_create;
static UINT init_semaphore_create;
static UINT init_allocate_wait;
static UINT init_semaphore_wait;
static UINT init_sleep;
static UINT init_thread_create;

/* What the helper thread got. */
static volatile UINT helper_mutex_get;
static volatile UINT helper_gate_get;
static volatile UINT helper_mutex_put;

static unsigned checks;
static unsigned as_expected;

static void check(const char *name, UINT got, UINT expected)
{
    int ok = (got == expected);
    checks++;
    as_expected += (unsigned) ok;
    printf("case %-34s got 0x%02X expected 0x%02X %s\n", name, (unsigned) got,
           (unsigned) expected, ok ? "ok" : "DIFFERS");
}

static void check_value(const char *name, unsigned long got, unsigned long expected)
{
    int ok = (got == expected);
    checks++;
    as_expected += (unsigned) ok;
    printf("value %-33s got %lu expected %lu %s\n", name, got, expected,
           ok ? "ok" : "DIFFERS");
}

static void size(const char *name, unsigned long bytes)
{
    printf("size %-34s %lu\n", name, bytes);
}

static unsigned long offset_in(const void *area, const void *p)
{
    return (unsigned long) ((const UCHAR *) p - (const UCHAR *) area);
}

static unsigned long pool_available(void)
{
    ULONG available = 0;
    ULONG fragments = 0;
    (void) tx_byte_pool_info_get(&pool, TX_NULL, &available, &fragments, TX_NULL, TX_NULL,
                                 TX_NULL);
    return (unsigned long) available;
}

static unsigned long pool_fragments(void)
{
    ULONG available = 0;
    ULONG fragments = 0;
    (void) tx_byte_pool_info_get(&pool, TX_NULL, &available, &fragments, TX_NULL, TX_NULL,
                                 TX_NULL);
    return (unsigned long) fragments;
}

static void timer_expired(ULONG input)
{
    (void) input;
    timer_count++;
}

static void helper_entry(ULONG input)
{
    (void) input;
    helper_mutex_get = tx_mutex_get(&mutex, TX_NO_WAIT);
    helper_gate_get = tx_semaphore_get(&gate, TX_WAIT_FOREVER);
    helper_mutex_put = tx_mutex_put(&mutex);
}

static void unused_entry(ULONG input)
{
    (void) input;
}

static void sizes(void)
{
    check_value("sizeof UINT", (unsigned long) sizeof(UINT), 4ul);
    check_value("sizeof ULONG", (unsigned long) sizeof(ULONG), 4ul);
    check_value("sizeof ALIGN_TYPE", (unsigned long) sizeof(ALIGN_TYPE), EXPECT(8, 4));
    check_value("sizeof void *", (unsigned long) sizeof(void *), EXPECT(8, 4));
    size("TX_THREAD", (unsigned long) sizeof(TX_THREAD));
    size("TX_BYTE_POOL", (unsigned long) sizeof(TX_BYTE_POOL));
    size("TX_BLOCK_POOL", (unsigned long) sizeof(TX_BLOCK_POOL));
    size("TX_QUEUE", (unsigned long) sizeof(TX_QUEUE));
    size("TX_SEMAPHORE", (unsigned long) sizeof(TX_SEMAPHORE));
    size("TX_MUTEX", (unsigned long) sizeof(TX_MUTEX));
    size("TX_EVENT_FLAGS_GROUP", (unsigned long) sizeof(TX_EVENT_FLAGS_GROUP));
    size("TX_TIMER", (unsigned long) sizeof(TX_TIMER));
}

static void initialization(void)
{
    check("init byte_pool_create", init_pool_create, TX_SUCCESS);
    check("init semaphore_create", init_semaphore_create, TX_SUCCESS);
    check("init byte_allocate WAIT_FOREVER", init_allocate_wait, TX_WAIT_ERROR);
    check("init semaphore_get 5 ticks", init_semaphore_wait, TX_WAIT_ERROR);
    check("init thread_sleep", init_sleep, TX_CALLER_ERROR);
    check("init thread_create", init_thread_create, TX_SUCCESS);
}

static void byte_pool(void)
{
    VOID *p = TX_NULL;
    VOID *p1 = TX_NULL;
    VOID *p2 = TX_NULL;
    VOID *p3 = TX_NULL;
    /* A fresh pool of P bytes keeps one block's header and the end block
       out of what it reports available (Q + A each, Q a pointer's size, A
       ALIGN_TYPE's), and gives at most P - 2(Q + A) in one block. */
    const ULONG largest = (ULONG) (POOL_BYTES - 2u * (sizeof(VOID *) + sizeof(ALIGN_TYPE)));

    check_value("pool fresh available", pool_available(), EXPECT(4080, 4088));
    check_value("pool fresh fragments", pool_fragments(), 2ul);
    check("byte_pool_create again", tx_byte_pool_create(&pool, "again", pool_area, POOL_BYTES),
          TX_POOL_ERROR);
    check("byte_pool_create 99 bytes", tx_byte_pool_create(&pool2, "small", small_area, 99),
          TX_SIZE_ERROR);
    check("byte_pool_create NULL start", tx_byte_pool_create(&pool2, "null", TX_NULL, POOL_BYTES),
          TX_PTR_ERROR);
    check("byte_allocate 0", tx_byte_allocate(&pool, &p, 0, TX_NO_WAIT), TX_SIZE_ERROR);
    check("byte_allocate pool size + 1", tx_byte_allocate(&pool, &p, POOL_BYTES + 1u, TX_NO_WAIT),
          TX_SIZE_ERROR);
    check("byte_allocate pool size", tx_byte_allocate(&pool, &p, POOL_BYTES, TX_NO_WAIT),
          TX_NO_MEMORY);
    check("byte_allocate NULL pool", tx_byte_allocate(TX_NULL, &p, 8, TX_NO_WAIT), TX_POOL_ERROR);
    check("byte_allocate NULL pointer", tx_byte_allocate(&pool, TX_NULL, 8, TX_NO_WAIT),
          TX_PTR_ERROR);
    check_value("largest block", (unsigned long) largest, EXPECT(4064, 4080));
    check("byte_allocate largest + 1", tx_byte_allocate(&pool, &p, largest + 1u, TX_NO_WAIT),
          TX_NO_MEMORY);
    check("byte_allocate largest", tx_byte_allocate(&pool, &p, largest, TX_NO_WAIT), TX_SUCCESS);
    check_value("largest offset", offset_in(pool_area, p), EXPECT(16, 8));
    check_value("largest available after", pool_available(), 0ul);
    check("byte_release largest", tx_byte_release(p), TX_SUCCESS);
    check_value("largest available released", pool_available(), EXPECT(4080, 4088));
    check("byte_allocate 1", tx_byte_allocate(&pool, &p1, 1, TX_NO_WAIT), TX_SUCCESS);
    check_value("1 offset", offset_in(pool_area, p1), EXPECT(16, 8));
    check_value("1 available after", pool_available(), EXPECT(4056, 4076));
    check("byte_allocate 8", tx_byte_allocate(&pool, &p2, 8, TX_NO_WAIT), TX_SUCCESS);
    check_value("8 offset", offset_in(pool_area, p2), EXPECT(40, 20));
    check_value("8 available after", pool_available(), EXPECT(4032, 4060));
    check("byte_allocate 24", tx_byte_allocate(&pool, &p3, 24, TX_NO_WAIT), TX_SUCCESS);
    check_value("24 offset", offset_in(pool_area, p3), EXPECT(64, 36));
    check_value("24 available after", pool_available(), EXPECT(3992, 4028));
    check_value("fragments after three", pool_fragments(), 5ul);
    check("byte_release 1", tx_byte_release(p1), TX_SUCCESS);
    check_value("1 available released", pool_available(), EXPECT(4016, 4040));
    check("byte_release 1 again", tx_byte_release(p1), TX_PTR_ERROR);
    check("byte_release NULL", tx_byte_release(TX_NULL), TX_PTR_ERROR);
    check("byte_release 8", tx_byte_release(p2), TX_SUCCESS);
    check("byte_release 24", tx_byte_release(p3), TX_SUCCESS);
}

static void block_pool(void)
{
    VOID *block = TX_NULL;
    ULONG total = 0;
    unsigned long given = 0;
    unsigned long i;

    check("block_pool_create 32 x 256", tx_block_pool_create(&bpool, "blocks", 32, bpool_area,
                                                             BLOCK_POOL_BYTES), TX_SUCCESS);
    (void) tx_block_pool_info_get(&bpool, TX_NULL, TX_NULL, &total, TX_NULL, TX_NULL, TX_NULL);
    check_value("block_pool total", (unsigned long) total, EXPECT(6, 7));
    for (i = 0; i < (unsigned long) total; i++) {
        if (tx_block_allocate(&bpool, &block, TX_NO_WAIT) == TX_SUCCESS) {
            given++;
        }
    }
    check_value("block_allocate all", given, EXPECT(6, 7));
    check("block_allocate exhausted", tx_block_allocate(&bpool, &block, TX_NO_WAIT), TX_NO_MEMORY);
    check("block_pool_create one block short", tx_block_pool_create(&bpool2, "short", 32,
                                                                    bpool2_area, 32),
          TX_SIZE_ERROR);
}

static void queues(void)
{
    ULONG message = 7;
    ULONG received = 0;
    unsigned long sent = 0;
    int i;

    check("queue_create 1 word x 4", tx_queue_create(&queue, "queue", TX_1_ULONG, queue_area,
                                                     sizeof queue_area), TX_SUCCESS);
    check("queue_receive empty", tx_queue_receive(&queue, &received, TX_NO_WAIT), TX_QUEUE_EMPTY);
    for (i = 0; i < 4; i++) {
        if (tx_queue_send(&queue, &message, TX_NO_WAIT) == TX_SUCCESS) {
            sent++;
        }
    }
    check_value("queue_send until full", sent, 4ul);
    check("queue_send full", tx_queue_send(&queue, &message, TX_NO_WAIT), TX_QUEUE_FULL);
    check("queue_send NULL source", tx_queue_send(&queue, TX_NULL, TX_NO_WAIT), TX_PTR_ERROR);
    check("queue_receive", tx_queue_receive(&queue, &received, TX_NO_WAIT), TX_SUCCESS);
    check_value("queue_receive message", (unsigned long) received, 7ul);
    check("queue_create 0 words", tx_queue_create(&queue2, "q2", 0, queue2_area,
                                                  sizeof queue2_area), TX_SIZE_ERROR);
    check("queue_create 17 words", tx_queue_create(&queue2, "q2", 17, queue2_area,
                                                   sizeof queue2_area), TX_SIZE_ERROR);
    check("queue_create storage short", tx_queue_create(&queue2, "q2", TX_4_ULONG, queue2_area,
                                                        2u * sizeof(ULONG)), TX_SIZE_ERROR);
    check("queue_create NULL start", tx_queue_create(&queue2, "q2", TX_1_ULONG, TX_NULL,
                                                     sizeof queue2_area), TX_PTR_ERROR);
}

static void semaphores_and_mutexes(void)
{
    check("semaphore_get empty", tx_semaphore_get(&sem, TX_NO_WAIT), TX_NO_INSTANCE);
    check("semaphore_ceiling_put 1", tx_semaphore_ceiling_put(&sem, 1), TX_SUCCESS);
    check("semaphore_ceiling_put 1 again", tx_semaphore_ceiling_put(&sem, 1), TX_CEILING_EXCEEDED);
    check("semaphore_ceiling_put 0", tx_semaphore_ceiling_put(&sem, 0), TX_INVALID_CEILING);
    check("semaphore_get", tx_semaphore_get(&sem, TX_NO_WAIT), TX_SUCCESS);

    check("mutex_create", tx_mutex_create(&mutex, "mutex", TX_NO_INHERIT), TX_SUCCESS);
    check("mutex_create inherit 2", tx_mutex_create(&mutex2, "m2", 2), TX_INHERIT_ERROR);
    check("mutex_put not owned", tx_mutex_put(&mutex), TX_NOT_OWNED);
    check("mutex_get", tx_mutex_get(&mutex, TX_NO_WAIT), TX_SUCCESS);
    check("mutex_get again, by its owner", tx_mutex_get(&mutex, TX_NO_WAIT), TX_SUCCESS);
    check("mutex_put", tx_mutex_put(&mutex), TX_SUCCESS);
    check("mutex_put again", tx_mutex_put(&mutex), TX_SUCCESS);
}

static void event_flags(void)
{
    ULONG actual = 0;

    check("event_flags_create", tx_event_flags_create(&events, "events"), TX_SUCCESS);
    check("event_flags_get none set", tx_event_flags_get(&events, 0x1, TX_OR, &actual, TX_NO_WAIT),
          TX_NO_EVENTS);
    check("event_flags_get option 4", tx_event_flags_get(&events, 0x1, 4, &actual, TX_NO_WAIT),
          TX_OPTION_ERROR);
    check("event_flags_get NULL actual", tx_event_flags_get(&events, 0x1, TX_OR, TX_NULL,
                                                            TX_NO_WAIT), TX_PTR_ERROR);
    check("event_flags_set", tx_event_flags_set(&events, 0x1, TX_OR), TX_SUCCESS);
    check("event_flags_get OR_CLEAR", tx_event_flags_get(&events, 0x1, TX_OR_CLEAR, &actual,
                                                         TX_NO_WAIT), TX_SUCCESS);
    check_value("event_flags_get actual", (unsigned long) actual, 1ul);
    check("event_flags_get cleared", tx_event_flags_get(&events, 0x1, TX_OR, &actual, TX_NO_WAIT),
          TX_NO_EVENTS);
}

static void threads(void)
{
    check("thread_create stack 199", tx_thread_create(&spare_thread, "spare", unused_entry, 0,
                                                      spare_stack, TX_MINIMUM_STACK - 1u, 5, 5,
                                                      TX_NO_TIME_SLICE, TX_DONT_START),
          TX_SIZE_ERROR);
    check("thread_create priority 32", tx_thread_create(&spare_thread, "spare", unused_entry, 0,
                                                        spare_stack, sizeof spare_stack,
                                                        TX_MAX_PRIORITIES, TX_MAX_PRIORITIES,
                                                        TX_NO_TIME_SLICE, TX_DONT_START),
          TX_PRIORITY_ERROR);
    check("thread_create threshold 6 > 5", tx_thread_create(&spare_thread, "spare", unused_entry,
                                                            0, spare_stack, sizeof spare_stack,
                                                            5, 6, TX_NO_TIME_SLICE,
                                                            TX_DONT_START),
          TX_THRESH_ERROR);
    check("thread_create auto_start 2", tx_thread_create(&spare_thread, "spare", unused_entry, 0,
                                                         spare_stack, sizeof spare_stack, 5, 5,
                                                         TX_NO_TIME_SLICE, 2),
          TX_START_ERROR);
    check("thread_create NULL entry", tx_thread_create(&spare_thread, "spare", TX_NULL, 0,
                                                       spare_stack, sizeof spare_stack, 5, 5,
                                                       TX_NO_TIME_SLICE, TX_DONT_START),
          TX_PTR_ERROR);
    check("thread_create NULL stack", tx_thread_create(&spare_thread, "spare", unused_entry, 0,
                                                       TX_NULL, sizeof spare_stack, 5, 5,
                                                       TX_NO_TIME_SLICE, TX_DONT_START),
          TX_PTR_ERROR);
    check_value("TX_START_ERROR is TX_NO_MEMORY", (unsigned long) TX_START_ERROR,
                (unsigned long) TX_NO_MEMORY);

    /* The helper, priority 5 over this thread's 10, takes the mutex and
       waits on the gate as soon as it is resumed. */
    check("semaphore_create gate", tx_semaphore_create(&gate, "gate", 0), TX_SUCCESS);
    check("thread_create helper", tx_thread_create(&helper_thread, "helper", helper_entry, 0,
                                                   helper_stack, sizeof helper_stack, 5, 5,
                                                   TX_NO_TIME_SLICE, TX_DONT_START),
          TX_SUCCESS);
    check("thread_resume helper", tx_thread_resume(&helper_thread), TX_SUCCESS);
    check("helper mutex_get", helper_mutex_get, TX_SUCCESS);
    check("mutex_get, owned by the helper", tx_mutex_get(&mutex, TX_NO_WAIT), TX_NOT_AVAILABLE);
    check("mutex_put, owned by the helper", tx_mutex_put(&mutex), TX_NOT_OWNED);
    check("thread_delete, helper waiting", tx_thread_delete(&helper_thread), TX_DELETE_ERROR);
    check("thread_resume, helper waiting", tx_thread_resume(&helper_thread), TX_RESUME_ERROR);
    check("thread_wait_abort helper", tx_thread_wait_abort(&helper_thread), TX_SUCCESS);
    check("helper semaphore_get, aborted", helper_gate_get, TX_WAIT_ABORTED);
    check("helper mutex_put", helper_mutex_put, TX_SUCCESS);
    check("thread_wait_abort, helper done", tx_thread_wait_abort(&helper_thread),
          TX_WAIT_ABORT_ERROR);
    check("thread_delete, helper done", tx_thread_delete(&helper_thread), TX_SUCCESS);
    check("mutex_get, released", tx_mutex_get(&mutex, TX_NO_WAIT), TX_SUCCESS);
    check("mutex_put, released", tx_mutex_put(&mutex), TX_SUCCESS);
}

static void timers(void)
{
    ULONG before;
    ULONG after;

    check("timer_create 0 ticks", tx_timer_create(&timer2, "t2", timer_expired, 0, 0, 0,
                                                  TX_AUTO_ACTIVATE), TX_TICK_ERROR);
    check("timer_create activate 2", tx_timer_create(&timer2, "t2", timer_expired, 0, 5, 0, 2),
          TX_ACTIVATE_ERROR);
    check("timer_create 5 ticks, once", tx_timer_create(&timer, "timer", timer_expired, 0, 5, 0,
                                                        TX_AUTO_ACTIVATE), TX_SUCCESS);
    before = tx_time_get();
    check("thread_sleep 10", tx_thread_sleep(10), TX_SUCCESS);
    after = tx_time_get();
    check_value("ticks slept at least 10", (unsigned long) ((after - before) >= 10u), 1ul);
    printf("ticks slept %lu\n", (unsigned long) (after - before));
    check_value("timer expirations", (unsigned long) timer_count, 1ul);
}

static void test_entry(ULONG input)
{
    (void) input;
    sizes();
    initialization();
    byte_pool();
    block_pool();
    queues();
    semaphores_and_mutexes();
    event_flags();
    threads();
    timers();
    printf("tx_status: %u checks, %u as expected\n", checks, as_expected);
    fflush(stdout);
    exit(as_expected == checks ? 0 : 1);
}

void tx_application_define(void *first_unused_memory)
{
    VOID *p = TX_NULL;

    (void) first_unused_memory;
    init_pool_create = tx_byte_pool_create(&pool, "pool", pool_area, POOL_BYTES);
    init_semaphore_create = tx_semaphore_create(&sem, "sem", 0);
    init_allocate_wait = tx_byte_allocate(&pool, &p, 64, TX_WAIT_FOREVER);
    init_semaphore_wait = tx_semaphore_get(&sem, 5);
    init_sleep = tx_thread_sleep(1);
    init_thread_create = tx_thread_create(&test_thread, "test", test_entry, 0, test_stack,
                                          sizeof test_stack, 10, 10, TX_NO_TIME_SLICE,
                                          TX_AUTO_START);
}

int main(void)
{
    /* Line by line, so that a run stopped by its time limit keeps what it
       printed; the first line, here, before ThreadX starts, has the C
       library set its buffer up outside any ThreadX thread. */
    setvbuf(stdout, TX_NULL, _IOLBF, 0);
    printf("tx_status: ThreadX %d.%d.%d.%d, %s\n", THREADX_MAJOR_VERSION,
           THREADX_MINOR_VERSION, THREADX_PATCH_VERSION, THREADX_BUILD_VERSION,
           WIDE ? "x86_64" : "32 bits");
    tx_kernel_enter();
    return 0;
}
