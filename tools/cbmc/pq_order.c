/* pq_order.c -- what a priority queue is for, under CBMC (tools/cbmc/cbmc.py,
 * VERIFY-416): the element that it gives comes before every other, by whatever
 * order its comparator has, and each call keeps the elements, but the one that it
 * adds or takes.
 *
 * WP's unit frama-c-priority-queue proves that these functions keep to their
 * memory, that they end, and that the count is right. No contract says which
 * element is in front, for that rests on the comparator, which is the caller's.
 * pq_typed.c asks for it of six typed functions, for the two comparators of int.
 *
 * Here the comparator is any whose answers are those of an order: it gives a
 * negative number, 0 or a positive one, as the first element comes before the
 * second, as neither does, or as the second does. Elements that differ may rank
 * alike. Each harness starts from any queue of up to SLOTS elements whose heap is
 * in order, not from an empty one: any elements, any capacity. It makes one call,
 * and asks for its answer, that the heap is in order again, and that the queue
 * holds what it held, one element more or one less. So what holds here holds
 * after any number of calls. heapify starts from elements in no order.
 *
 * One path, "default". No contract may fail, and the comparator is given the
 * queue's context and elements of its size. The control: a false claim, which
 * CBMC must refute.
 */
#define CANON_CONTRACT_IMPL
#include "data/priority_queue.h"

#define SLOTS 7u        /* a heap of three levels, each of them full */

usize nondet_usize(void);
u16 nondet_u16(void);
int nondet_int(void);
_Bool nondet_bool(void);

/* An element: two bytes that the queue copies and does not read. */
typedef u16 item;

/* Its rank, any: the smaller one comes first. */
int __CPROVER_uninterpreted_rank(u16 it);

static int   g_object;          /* what a context points to */
static void* g_ctx;             /* the queue's context: NULL, or that */

static int any_order(const void* a, const void* b, void* ctx)
{
    const int first  = __CPROVER_uninterpreted_rank(*(const item*)a);
    const int second = __CPROVER_uninterpreted_rank(*(const item*)b);
    const int answer = nondet_int();
    __CPROVER_assert(ctx == g_ctx, "the comparator is given the queue's context");
    __CPROVER_assume((answer < 0) == (first < second));
    __CPROVER_assume((answer > 0) == (first > second));
    return answer;
}

/* ── A queue, and what it holds ──────────────────────────────────────── */

static PriorityQueue g_pq;
static item  g_buf[SLOTS];
static item  g_old[SLOTS];      /* the elements before the call */
static usize g_old_len;
static usize g_old_cap;
static item  g_some;            /* the element that is counted: any */

static bool not_after(item a, item b)
{
    return __CPROVER_uninterpreted_rank(a) <= __CPROVER_uninterpreted_rank(b);
}

/* Each element but the first comes not before the one above it. */
static bool in_order(const item* e, usize n)
{
    bool ok = true;
    for (usize i = 1u; i < SLOTS; i++) {
        if ((i < n) && !not_after(e[(i - 1u) / 2u], e[i])) { ok = false; }
    }
    return ok;
}

static unsigned how_many(const item* e, usize n)
{
    unsigned found = 0u;
    for (usize i = 0u; i < SLOTS; i++) {
        if ((i < n) && (e[i] == g_some)) { found++; }
    }
    return found;
}

/* No element that the queue had comes before this one. */
static bool comes_first(item it)
{
    bool ok = true;
    for (usize i = 0u; i < SLOTS; i++) {
        if ((i < g_old_len) && !not_after(it, g_old[i])) { ok = false; }
    }
    return ok;
}

static bool as_it_was(void)
{
    bool same = (g_pq.len == g_old_len);
    for (usize i = 0u; i < SLOTS; i++) {
        if (g_buf[i] != g_old[i]) { same = false; }
    }
    return same;
}

/* The queue's frame: what no call changes. */
static bool framed(void)
{
    return (g_pq.data == (void*)g_buf) && (g_pq.capacity == g_old_cap) && (g_pq.elem_size == sizeof(item)) &&
           (g_pq.cmp == any_order) && (g_pq.ctx == g_ctx);
}

static void contract_fails(const char* file, int line, const char* func, const char* expr, const char* msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(0, "no contract fails");
    __CPROVER_assume(0);
}

/* Any queue, its elements in any order. */
static void any_queue(void)
{
    contract_set_handler(contract_fails);
    g_ctx  = nondet_bool() ? (void*)&g_object : NULL;
    g_some = nondet_u16();
    for (usize i = 0u; i < SLOTS; i++) {
        g_buf[i] = nondet_u16();
        g_old[i] = g_buf[i];
    }
    g_pq.data      = g_buf;
    g_pq.capacity  = nondet_usize();
    g_pq.len       = nondet_usize();
    g_pq.elem_size = sizeof(item);
    g_pq.cmp       = any_order;
    g_pq.ctx       = g_ctx;
    __CPROVER_assume((g_pq.capacity >= 1u) && (g_pq.capacity <= SLOTS) && (g_pq.len <= g_pq.capacity));
    g_old_len = g_pq.len;
    g_old_cap = g_pq.capacity;
}

/* Any queue that a heap's order is kept in. */
static void any_heap(void)
{
    any_queue();
    __CPROVER_assume(in_order(g_buf, g_pq.len));
}

/* After a call that adds this element. */
static void check_added(item it)
{
    __CPROVER_assert(framed() && (g_pq.len == (g_old_len + 1u)), "one element more");
    __CPROVER_assert(in_order(g_buf, g_pq.len), "the heap is in order again");
    __CPROVER_assert(how_many(g_buf, g_pq.len) == (how_many(g_old, g_old_len) + ((it == g_some) ? 1u : 0u)),
                     "the elements it held, and the one added");
}

/* After a call that takes this element. */
static void check_taken(item it)
{
    __CPROVER_assert(framed() && (g_pq.len == (g_old_len - 1u)), "one element less");
    __CPROVER_assert(in_order(g_buf, g_pq.len), "the heap is in order again");
    __CPROVER_assert((how_many(g_buf, g_pq.len) + ((it == g_some) ? 1u : 0u)) == how_many(g_old, g_old_len),
                     "the elements it held, but the one taken");
}

/* ── The functions ───────────────────────────────────────────────────── */

void harness_pq_heapify(void)
{
    const usize given = nondet_usize();
    any_queue();
    pq_heapify(&g_pq, given);
    const usize n = (given < g_old_cap) ? given : g_old_cap;
    __CPROVER_assert(framed() && (g_pq.len == n), "as many elements as were given, the capacity at the most");
    __CPROVER_assert(in_order(g_buf, n), "in order");
    __CPROVER_assert(how_many(g_buf, n) == how_many(g_old, n), "the same elements");
    for (usize i = 0u; i < SLOTS; i++) {
        __CPROVER_assert((i < n) || (g_buf[i] == g_old[i]), "and nothing behind them changes");
    }
}

void harness_pq_push_result(void)
{
    item it = nondet_u16();
    const item kept = it;
    any_heap();
    const result__Bool_Error res = pq_push_result(&g_pq, &it);
    __CPROVER_assert(it == kept, "the element given is not changed");
    if (g_old_len < g_old_cap) {
        __CPROVER_assert(res.is_ok && res.val.ok, "there is room, and it is added");
        check_added(it);
    } else {
        __CPROVER_assert(!res.is_ok && (res.val.err == ERR_CAPACITY_EXCEEDED), "a full queue refuses it");
        __CPROVER_assert(framed() && as_it_was(), "and stays as it was");
    }
}

void harness_pq_push(void)
{
    item it = nondet_u16();
    any_heap();
    if (pq_push(&g_pq, &it)) {
        __CPROVER_assert(g_old_len < g_old_cap, "there was room");
        check_added(it);
    } else {
        __CPROVER_assert((g_old_len == g_old_cap) && framed() && as_it_was(), "a full queue stays as it was");
    }
}

void harness_pq_pop_raw(void)
{
    item out = nondet_u16();
    const item kept  = out;
    const bool wants = nondet_bool();
    any_heap();
    if (pq_pop_raw(&g_pq, wants ? &out : NULL)) {
        __CPROVER_assert(g_old_len > 0u, "there was an element");
        __CPROVER_assert(comes_first(g_old[0]), "no element comes before the one in front");
        __CPROVER_assert(out == (wants ? g_old[0] : kept), "which is given to who wants it");
        check_taken(g_old[0]);
    } else {
        __CPROVER_assert((g_old_len == 0u) && framed() && as_it_was() && (out == kept), "an empty queue gives none");
    }
}

void harness_pq_pop(void)
{
    item out = nondet_u16();
    const item kept  = out;
    const bool wants = nondet_bool();
    any_heap();
    if (pq_pop(&g_pq, wants ? &out : NULL)) {
        __CPROVER_assert((g_old_len > 0u) && comes_first(g_old[0]), "no element comes before the one in front");
        __CPROVER_assert(out == (wants ? g_old[0] : kept), "which is given to who wants it");
        check_taken(g_old[0]);
    } else {
        __CPROVER_assert((g_old_len == 0u) && framed() && as_it_was() && (out == kept), "an empty queue gives none");
    }
}

void harness_pq_peek_raw(void)
{
    any_heap();
    const void* const front = pq_peek_raw(&g_pq);
    __CPROVER_assert(framed() && as_it_was(), "a look changes nothing");
    if (g_old_len > 0u) {
        __CPROVER_assert(front == (const void*)g_buf, "the first element of the buffer");
        __CPROVER_assert(comes_first(*(const item*)front), "and none comes before it");
    } else {
        __CPROVER_assert(front == NULL, "an empty queue has none");
    }
}

void harness_pq_peek(void)
{
    item out = nondet_u16();
    const item kept  = out;
    const bool wants = nondet_bool();
    any_heap();
    if (pq_peek(&g_pq, wants ? &out : NULL)) {
        __CPROVER_assert(wants && (g_old_len > 0u), "there is one, and it is wanted");
        __CPROVER_assert((out == g_old[0]) && comes_first(out), "no element comes before it");
    } else {
        __CPROVER_assert((!wants || (g_old_len == 0u)) && (out == kept), "none is given");
    }
    __CPROVER_assert(framed() && as_it_was(), "a look changes nothing");
}

void harness_pq_remove_at_result(void)
{
    const usize at = nondet_usize();
    any_heap();
    const result__Bool_Error res = pq_remove_at_result(&g_pq, at);
    if (at < g_old_len) {
        __CPROVER_assert(res.is_ok && res.val.ok, "there is an element, and it is taken");
        check_taken(g_old[at]);
    } else {
        __CPROVER_assert(!res.is_ok && (res.val.err == ERR_OUT_OF_RANGE), "there is none");
        __CPROVER_assert(framed() && as_it_was(), "and the queue stays as it was");
    }
}

void harness_pq_remove_at(void)
{
    const usize at = nondet_usize();
    any_heap();
    if (pq_remove_at(&g_pq, at)) {
        __CPROVER_assert(at < g_old_len, "there was an element");
        check_taken(g_old[at]);
    } else {
        __CPROVER_assert((at >= g_old_len) && framed() && as_it_was(), "there was none");
    }
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    any_heap();
    if (pq_pop_raw(&g_pq, NULL) && (g_pq.len > 1u)) {
        __CPROVER_assert(!not_after(g_buf[1], g_buf[0]), "false: no two elements rank alike");
    }
}
