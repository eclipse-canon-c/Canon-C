/*
 * failed_check.c -- Canon-C in a ThreadX application, an example of
 * docs/threadx/README.md: a failed check stops its own thread, and no
 * other.
 *
 * The worker, of priority 5, receives from a queue into NULL, a wrong
 * call: ThreadX returns TX_PTR_ERROR, and canon_threadx.h passes it to
 * Canon-C's contract handler, which canon_threadx_init() installed. The
 * handler calls the application's hook, below, which reports the failure and
 * wakes the supervisor, then suspends the worker for good. The supervisor
 * finds it suspended, never back in its code. 20 · ThreadX builds it on
 * ThreadX's Linux ports and, under QEMU, on its Cortex-M, Cortex-R, RISC-V
 * and Cortex-A9 ports, for one core and for several, and compares what it
 * prints with failed_check.out.
 */
#define CANON_CONTRACT_IMPL
#include <stdio.h>
#include <stdlib.h>

#include "canon_threadx.h"

#define STACK 8192u

static TX_THREAD worker;
static TX_THREAD supervisor;
static ALIGN_TYPE worker_stack[STACK / sizeof(ALIGN_TYPE)];
static ALIGN_TYPE supervisor_stack[STACK / sizeof(ALIGN_TYPE)];
static TX_QUEUE queue;
static ULONG queue_area[4];
static TX_SEMAPHORE failures;
static volatile int worker_went_on;

/* The application's hook: what a failed check reports, before its
   thread is suspended; it wakes the supervisor. */
void canon_threadx_contract_failed(const char* file, int line, const char* func,
                                   const char* expr, const char* msg)
{
    (void) file;
    (void) line;
    (void) expr;
    printf("contract failed in %s: %s\n", func, msg != NULL ? msg : "(no message)");
    (void) tx_semaphore_put(&failures);     /* ThreadX's own: a wrong call here is no check's */
}

static void worker_entry(ULONG input)
{
    (void) input;
    printf("worker: receiving into NULL\n");
    (void) canon_threadx_queue_receive(&queue, TX_NULL, TX_NO_WAIT);
    worker_went_on = 1;
}

static void supervisor_entry(ULONG input)
{
    UINT state = TX_READY;

    (void) input;
    (void) canon_threadx_semaphore_get(&failures, TX_WAIT_FOREVER);
    while (state != TX_SUSPENDED) {
        /* On several cores the hook has woken this thread before the worker
           is suspended, which comes next. */
        (void) canon_threadx_sleep(1);
        (void) tx_thread_info_get(&worker, TX_NULL, &state, TX_NULL, TX_NULL, TX_NULL, TX_NULL,
                                  TX_NULL, TX_NULL);
    }
    printf("supervisor: the worker is suspended, %s; the supervisor runs on\n",
           worker_went_on ? "and went on" : "never back in its code");
    fflush(stdout);
    (void) tx_interrupt_control(TX_INT_DISABLE);    /* no tick while the program ends */
    exit(worker_went_on ? 1 : 0);
}

void tx_application_define(void* first_unused_memory)
{
    (void) first_unused_memory;
    canon_threadx_init();
    (void) canon_threadx_success(tx_queue_create(&queue, "queue", TX_1_ULONG, queue_area,
                                                 sizeof queue_area));
    (void) canon_threadx_success(tx_semaphore_create(&failures, "failures", 0));
    (void) canon_threadx_success(tx_thread_create(&worker, "worker", worker_entry, 0,
                                                  worker_stack, sizeof worker_stack, 5, 5,
                                                  TX_NO_TIME_SLICE, TX_AUTO_START));
    (void) canon_threadx_success(tx_thread_create(&supervisor, "supervisor", supervisor_entry,
                                                  0, supervisor_stack, sizeof supervisor_stack,
                                                  10, 10, TX_NO_TIME_SLICE, TX_AUTO_START));
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, BUFSIZ);
    printf("failed_check: a wrong call in one thread\n");
    tx_kernel_enter();
    return 0;
}
