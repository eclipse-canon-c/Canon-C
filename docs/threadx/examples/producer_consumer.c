/*
 * producer_consumer.c -- Canon-C in a ThreadX application, an example of
 * docs/threadx/README.md: two threads and a queue between them, each
 * batch's work in an arena on a byte pool, each ThreadX call through
 * integrations/threadx/canon_threadx.h.
 *
 * The producer, of priority 5, makes three batches of four values. For
 * each it takes an arena of 128 bytes from a byte pool sized for one
 * (CANON_THREADX_POOL_BYTES), fills it, sends the values through a queue
 * that holds two, waiting while the queue is full, and gives the arena
 * back: the queue copies each message, so the arena can go before they
 * are received. The consumer, of priority 10, receives the twelve, then
 * waits 10 ticks more: that wait runs out, ERR_TIMEOUT. 20 · ThreadX
 * builds it on ThreadX's Linux port and, under QEMU, on its Cortex-M and
 * RISC-V ports, and compares what it prints with producer_consumer.out.
 */
#define CANON_CONTRACT_IMPL
#include <stdio.h>
#include <stdlib.h>

#include "canon_threadx.h"

#define BATCHES   3u
#define PER_BATCH 4u
#define SCRATCH   128u
#define STACK     8192u

static TX_THREAD producer;
static TX_THREAD consumer;
static ALIGN_TYPE producer_stack[STACK / sizeof(ALIGN_TYPE)];
static ALIGN_TYPE consumer_stack[STACK / sizeof(ALIGN_TYPE)];
static TX_QUEUE queue;
static ULONG queue_area[2];
static TX_BYTE_POOL pool;
static ALIGN_TYPE pool_area[CANON_THREADX_POOL_BYTES(SCRATCH) / sizeof(ALIGN_TYPE)];

/* The application's hook: what a failed check reports, before its
   thread is suspended. */
void canon_threadx_contract_failed(const char* file, int line, const char* func,
                                   const char* expr, const char* msg)
{
    (void) file;
    (void) line;
    (void) expr;
    printf("contract failed in %s: %s\n", func, msg != NULL ? msg : "(no message)");
}

static void producer_entry(ULONG input)
{
    ULONG batch;

    (void) input;
    for (batch = 0; batch < BATCHES; batch++) {
        Arena scratch;
        ULONG* values;
        ULONG i;

        /* The pool holds one arena: this waits until the last is back. */
        if (canon_threadx_arena_create(&scratch, &pool, SCRATCH, TX_WAIT_FOREVER) != ERR_OK) {
            return;
        }
        values = (ULONG*) arena_alloc(&scratch, PER_BATCH * sizeof(ULONG));
        if (values == NULL) {
            return;
        }
        for (i = 0; i < PER_BATCH; i++) {
            values[i] = (batch * 10u) + i;
        }
        for (i = 0; i < PER_BATCH; i++) {
            /* The queue holds two: a full queue waits. */
            if (canon_threadx_queue_send(&queue, &values[i], TX_WAIT_FOREVER) != ERR_OK) {
                return;
            }
        }
        (void) canon_threadx_arena_release(&scratch);
    }
}

static void consumer_entry(ULONG input)
{
    ULONG value = 0;
    ULONG sum = 0;
    ULONG received = 0;
    Error e = ERR_OK;

    (void) input;
    while ((received < (BATCHES * PER_BATCH)) && (e == ERR_OK)) {
        e = canon_threadx_queue_receive(&queue, &value, TX_WAIT_FOREVER);
        if (e == ERR_OK) {
            received++;
            sum += value;
        }
    }
    /* Everything sent and received: one more wait runs out. */
    e = canon_threadx_queue_receive(&queue, &value, 10);
    printf("consumer: %lu values, sum %lu; a wait of 10 ticks more: %s\n",
           (unsigned long) received, (unsigned long) sum, error_message(e));
    fflush(stdout);
    (void) tx_interrupt_control(TX_INT_DISABLE);    /* no tick while the program ends */
    exit(((received == (BATCHES * PER_BATCH)) && (e == ERR_TIMEOUT)) ? 0 : 1);
}

void tx_application_define(void* first_unused_memory)
{
    (void) first_unused_memory;
    canon_threadx_init();
    (void) canon_threadx_success(tx_byte_pool_create(&pool, "scratch", pool_area,
                                                     sizeof pool_area));
    (void) canon_threadx_success(tx_queue_create(&queue, "values", TX_1_ULONG, queue_area,
                                                 sizeof queue_area));
    (void) canon_threadx_success(tx_thread_create(&producer, "producer", producer_entry, 0,
                                                  producer_stack, sizeof producer_stack, 5, 5,
                                                  TX_NO_TIME_SLICE, TX_AUTO_START));
    (void) canon_threadx_success(tx_thread_create(&consumer, "consumer", consumer_entry, 0,
                                                  consumer_stack, sizeof consumer_stack, 10, 10,
                                                  TX_NO_TIME_SLICE, TX_AUTO_START));
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, BUFSIZ);
    printf("producer_consumer: %u batches of %u values, a queue of 2, an arena of %u bytes "
           "a batch\n", BATCHES, PER_BATCH, SCRATCH);
    tx_kernel_enter();
    return 0;
}
