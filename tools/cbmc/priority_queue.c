/* priority_queue.c -- the priority queue's function whose goal WP leaves
 * unproved, pq_cmp_, under CBMC, against what data/priority_queue.h says
 * it does (tools/cbmc/cbmc.py, VERIFY-262).
 *
 * WP's unit frama-c-priority-queue leaves one goal of its own: in pq_cmp_,
 * the wrapper of the three calls through the queue's comparator, the
 * run-time check at that call, \valid_function, which WP 29 does not
 * implement (priority_queue.h, pq_cmp_'s banner). One harness,
 * harness_pq_cmp_. cbmc.py's check holds it to the goal
 * frama-c-priority-queue pins.
 *
 * A queue's comparator is one of two that record their call, which of the
 * two and with what, and return a value the harness chose, any: never
 * NULL, as pq_cmp_'s contract requires. Its context any, NULL or an
 * object; the two elements any, in objects of the queue's element size.
 * WP's configuration restricts the comparator to compare.h's 24; the
 * harness takes any.
 *
 * What it does, from priority_queue.h's words: the comparator's answer for
 * the two elements and the queue's context, pq->cmp(a, b, pq->ctx), the
 * comparator called once, through the queue's pointer, with them.
 *
 * One path, "default": pq_cmp_ makes no check. The contract handler checks
 * that no contract fails. The control: a false claim, which CBMC must
 * refute.
 */
#define CANON_CONTRACT_IMPL
#include "data/priority_queue.h"
#include <stdlib.h>

int nondet_int(void);
_Bool nondet_bool(void);

/* ── The handler, as in memory.c ─────────────────────────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract pq_cmp_ reaches fails only where its precondition is broken");
    __CPROVER_assume(0);
}

static void expect(_Bool is_broken)
{
    contract_set_handler(contract_fails);
    broken = is_broken;
}

static void returned(void)
{
    __CPROVER_assert(!broken, "a broken precondition is caught");
}

/* ── Comparators that record their call ──────────────────────────────── */

static unsigned calls;
static int which;
static const void *arg_a, *arg_b;
static void *arg_ctx;
static int ret;

static int called(int k, const void *a, const void *b, void *ctx)
{
    calls++;
    which = k;
    arg_a = a;
    arg_b = b;
    arg_ctx = ctx;
    return ret;
}

static int cmp_one(const void *a, const void *b, void *ctx) { return called(1, a, b, ctx); }
static int cmp_two(const void *a, const void *b, void *ctx) { return called(2, a, b, ctx); }

static PriorityQueue the_pq;

/* The queue, its comparator one of the two, its context NULL or an
 * object; the elements' objects. */
static int any_queue(const void **a, const void **b)
{
    const int given = nondet_int();
    __CPROVER_assume(given == 1 || given == 2);
    the_pq.cmp = given == 1 ? cmp_one : cmp_two;
    the_pq.elem_size = sizeof(int);
    the_pq.ctx = nondet_bool() ? NULL : malloc(sizeof(int));
    *a = malloc(sizeof(int));
    *b = malloc(sizeof(int));
    __CPROVER_assume(*a != NULL && *b != NULL);
    calls = 0u;
    which = 0;
    ret = nondet_int();
    return given;
}

void harness_pq_cmp_(void)
{
    const void *a, *b;
    const int given = any_queue(&a, &b);
    expect(0);
    const int r = pq_cmp_(&the_pq, a, b);
    returned();
    __CPROVER_assert(r == ret, "the comparator's answer");
    __CPROVER_assert(calls == 1u && which == given && arg_a == a && arg_b == b && arg_ctx == the_pq.ctx,
                     "the comparator called once, through the queue's pointer, with the two elements and the queue's context");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    const void *a, *b;
    (void)any_queue(&a, &b);
    expect(0);
    const int r = pq_cmp_(&the_pq, a, b);
    returned();
    __CPROVER_assert(r != ret || (arg_a == b && arg_b == a), "false: the elements passed swapped");
}
