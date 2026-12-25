/* pq_typed.c -- the priority queue's typed functions whose goals WP leaves
 * unproved, under CBMC, each against what data/priority_queue.h says it
 * does (tools/cbmc/cbmc.py, VERIFY-369).
 *
 * WP's unit cc-pq proves DEFINE_PRIORITY_QUEUE's 17 typed functions at int
 * and leaves eight goals of its own, in the six that hand an element on:
 * pq_int_push, pq_int_push_result, pq_int_pop, pq_int_pop_option,
 * pq_int_peek and pq_int_peek_option. Each is a precondition of the call to
 * the function of bytes behind it, that the element's bytes are valid or
 * apart from the queue's, which WP's typed model, where an int is one cell,
 * cannot say. One harness a function, harness_<function>. cbmc.py's check
 * holds the six to the goals cc-pq pins.
 *
 * A queue is any of up to SLOTS, 4, elements, any ints, in a buffer of its
 * own of 1 to 4 slots, ordered as its heap is: no element before its
 * parent, by algo_cmp_i32 or algo_cmp_i32_desc, whichever it was given. An
 * out is NULL or an int of its own.
 *
 * What each does is stated here, from priority_queue.h's words, not its
 * code: push and push_result add the value, and give false or
 * ERR_CAPACITY_EXCEEDED for a full queue, which stays as it was; pop and
 * pop_option remove the top, the first element of the buffer, which no
 * element comes before, and give it, pop with out NULL giving none; peek
 * and peek_option give it and change nothing, peek false for out NULL; an
 * empty queue gives false or None. After a push or a pop the queue is
 * ordered, and holds the elements it held, and the one pushed, or but the
 * one removed: each value as often, counted at any one value. The capacity
 * and the buffer stay.
 *
 * The loops of pq_sift_up_ and pq_sift_down_ are unwound 4 times (cbmc.py's
 * flags for this unit), more than a heap of 4 is deep; CBMC checks that
 * they need no more (--unwinding-assertions). One path, "default": the
 * contract handler checks that no contract fails.
 * The control: a false claim, which CBMC must refute.
 */
#define CANON_CONTRACT_IMPL
#include "semantics/option/option.h"
#include "data/priority_queue.h"

#include <stdlib.h>

usize nondet_usize(void);
int nondet_int(void);
_Bool nondet_bool(void);

CANON_OPTION(int)
DEFINE_PRIORITY_QUEUE(int)

#define SLOTS     ((usize)4)
#define OBJ_BYTES ((usize)16)
typedef char obj_bytes_hold_slots[(SLOTS * sizeof(int) == OBJ_BYTES) ? 1 : -1];

/* ── The handler, as in memory.c ─────────────────────────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract the queue reaches fails only where its precondition is broken");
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

/* ── Queues ──────────────────────────────────────────────────────────── */

static pq_int q;
static int *buf;             /* its buffer */
static int old[SLOTS];       /* its elements before the call */
static usize old_len, old_cap;
static _Bool least_first;    /* algo_cmp_i32, not algo_cmp_i32_desc */
static int some;             /* the value whose elements are counted */

/* a comes before b in the queue's order. */
static _Bool before(int a, int b) { return least_first ? a < b : a > b; }

/* No element of the first n before its parent. */
static _Bool ordered(const int *e, usize n)
{
    return (n < 2u || !before(e[1], e[0])) && (n < 3u || !before(e[2], e[0]))
        && (n < 4u || !before(e[3], e[1]));
}

static unsigned count(const int *e, usize n)
{
    unsigned c = 0u;
    for (usize i = 0u; i < SLOTS; i++) {
        c += (i < n && e[i] == some) ? 1u : 0u;
    }
    return c;
}

static void any_queue(void)
{
    old_cap = nondet_usize();
    old_len = nondet_usize();
    __CPROVER_assume(old_cap >= 1u && old_cap <= SLOTS && old_len <= old_cap);
    buf = malloc(OBJ_BYTES);
    __CPROVER_assume(buf != NULL);
    least_first = nondet_bool();
    expect(0);
    pq_int_init(&q, buf, old_cap, least_first ? algo_cmp_i32 : algo_cmp_i32_desc, NULL);
    returned();
    q._pq.len = old_len;
    for (usize i = 0u; i < SLOTS; i++) {
        old[i] = buf[i];
    }
    __CPROVER_assume(ordered(old, old_len));
    some = nondet_int();
}

/* The queue after a call: len elements, ordered, holding `added` more or
 * `removed` fewer of the value counted. */
static void holds(usize len, unsigned added, unsigned removed)
{
    __CPROVER_assert(q._pq.data == buf && q._pq.capacity == old_cap && q._pq.elem_size == sizeof(int),
                     "its buffer, capacity and element size as they were");
    __CPROVER_assert(q._pq.len == len, "its length");
    __CPROVER_assert(ordered(buf, len), "ordered: no element before its parent");
    __CPROVER_assert(count(buf, len) + removed == count(old, old_len) + added,
                     "each value as often as before, and the one pushed, or but the one removed");
}

static void unchanged(void)
{
    __CPROVER_assert(q._pq.data == buf && q._pq.capacity == old_cap && q._pq.elem_size == sizeof(int)
                     && q._pq.len == old_len, "the queue as it was");
    const usize i = nondet_usize();
    __CPROVER_assume(i < SLOTS);
    __CPROVER_assert(buf[i] == old[i], "its elements as they were");
}

/* ── The six ─────────────────────────────────────────────────────────── */

static void pushed(_Bool accepted, int val)
{
    __CPROVER_assert(accepted == (old_len < old_cap), "accepted exactly when there is room");
    if (accepted) {
        holds(old_len + 1u, val == some ? 1u : 0u, 0u);
    } else {
        unchanged();
    }
}

void harness_pq_int_push(void)
{
    any_queue();
    const int val = nondet_int();
    const bool r = pq_int_push(&q, val);
    returned();
    pushed(r, val);
}

void harness_pq_int_push_result(void)
{
    any_queue();
    const int val = nondet_int();
    const result__Bool_Error r = pq_int_push_result(&q, val);
    returned();
    __CPROVER_assert(result__Bool_Error_is_ok(r) || result__Bool_Error_unwrap_err(r) == ERR_CAPACITY_EXCEEDED,
                     "Ok, or ERR_CAPACITY_EXCEEDED");
    pushed(result__Bool_Error_is_ok(r), val);
}

static void popped(_Bool given)
{
    __CPROVER_assert(given == (old_len > 0u), "given exactly when the queue is not empty");
    if (given) {
        holds(old_len - 1u, 0u, old[0] == some ? 1u : 0u);
    } else {
        unchanged();
    }
}

void harness_pq_int_pop(void)
{
    any_queue();
    const _Bool discard = nondet_bool();
    const int was = nondet_int();
    int out = was;
    const bool r = pq_int_pop(&q, discard ? NULL : &out);
    returned();
    popped(r);
    __CPROVER_assert(out == ((r && !discard) ? old[0] : was), "the top, or out left as it was");
}

void harness_pq_int_pop_option(void)
{
    any_queue();
    const option_int r = pq_int_pop_option(&q);
    returned();
    popped(option_int_is_some(r));
    __CPROVER_assert(!option_int_is_some(r) || option_int_unwrap(r) == old[0], "Some of the top");
}

void harness_pq_int_peek(void)
{
    any_queue();
    const _Bool null = nondet_bool();
    const int was = nondet_int();
    int out = was;
    const bool r = pq_int_peek(&q, null ? NULL : &out);
    returned();
    __CPROVER_assert(r == (old_len > 0u && !null), "given exactly when the queue is not empty and out is not NULL");
    __CPROVER_assert(out == (r ? old[0] : was), "the top, or out left as it was");
    unchanged();
}

void harness_pq_int_peek_option(void)
{
    any_queue();
    const option_int r = pq_int_peek_option(&q);
    returned();
    __CPROVER_assert(option_int_is_some(r) == (old_len > 0u), "Some exactly when the queue is not empty");
    __CPROVER_assert(!option_int_is_some(r) || option_int_unwrap(r) == old[0], "Some of the top");
    unchanged();
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    any_queue();
    int out = 0;
    __CPROVER_assume(old_len > 1u);
    const bool r = pq_int_pop(&q, &out);
    returned();
    __CPROVER_assert(r && out == old[old_len - 1u], "false: pop gives the last element of the buffer");
}
