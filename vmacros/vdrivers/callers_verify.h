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

/* Callers that go on after a call that was refused (VERIFY-405, VERIFY-407).
 * Each fills a container of one place, asks for more, and then uses it: what WP
 * must know for the last call is what the refused one left. WP takes from a
 * callee what its contract gives as a result; the frame that a behavior states
 * for itself it does not take, only that of the whole function. So the headers
 * say it as a result, `unchanged`, and these prove that a caller can use it, in
 * the family `callers` of 7. Read by frama-c -wp only, with -CC. */
#ifndef CANON_VDRIVER_CALLERS_VERIFY_H
#define CANON_VDRIVER_CALLERS_VERIFY_H

#include "vmacros/vdrivers/stack_verify.h"

#include "data/deque/deque_defn.h"
DEFINE_DEQUE_STRUCTS(int)
DEFINE_DEQUE_FUNCTIONS(static inline, int)

#include "data/priority_queue.h"
DEFINE_PRIORITY_QUEUE(int)

#include "core/pool.h"

/*@ // a vector, or a stack, which is one, of one place, and nothing in it
    predicate one_place(vec_int* v) =
        \valid(v) && v->items != \null && v->len == 0 && v->capacity == 1 && \valid(v->items) && \separated(v, v->items);
 */

/*@ requires one_place(s) && \valid(out) && \separated(out, s, s->items);
    ensures first: \result == \true && *out == 7 && s->len == 0;
 */
static inline bool caller_stack(stack_int* s, int* out) {
    (void)stack_int_push(s, 7);
    (void)stack_int_push(s, 8);               /* full */
    if (stack_int_try_push(s, 9)) { return false; }
    return stack_int_pop(s, out).is_ok;
}

/*@ requires one_place(v) && \valid(out) && \separated(out, v, v->items);
    ensures first: \result == \true && *out == 7 && v->len == 1;
 */
static inline bool caller_vec(vec_int* v, int* out) {
    (void)vec_int_push(v, 7);
    (void)vec_int_insert(v, 5, 8);            /* no such place */
    (void)vec_int_insert(v, 0, 8);            /* full */
    (void)vec_int_remove(v, 3, out);          /* no such item */
    return vec_int_get(v, 0, out);
}

/*@ requires \valid(d) && d->buffer != \null && d->size == 0 && d->capacity == 1 && d->head == 0 && d->tail == 0;
    requires \valid(d->buffer) && \separated(d, d->buffer) && \valid(out) && \separated(out, d, d->buffer);
    ensures first: \result == \true && *out == 7 && d->size == 0;
 */
static inline bool caller_deque(deque_int* d, int* out) {
    (void)deque_int_push_back(d, 7);
    (void)deque_int_push_back(d, 8);          /* full */
    if (deque_int_try_push_front(d, 9)) { return false; }
    return deque_int_pop_front(d, out).is_ok;
}

/*@ requires \valid(h) && pq_wf(&h->_pq) && h->_pq.elem_size == sizeof(int) && h->_pq.len == h->_pq.capacity;
    ensures one_less: \result == \true && h->_pq.len == h->_pq.capacity - 1;
 */
static inline bool caller_queue(pq_int* h) {
    if (pq_int_push(h, 8)) { return false; }  /* full */
    if (pq_int_remove_at(h, pq_int_len(h))) { return false; }     /* no such item */
    return pq_int_pop(h, NULL);
}

/*@ requires pool_invariant(p) && p->used == p->capacity && p->capacity > 0;
    ensures still_full: \result == \null && p->used == p->capacity;
 */
static inline void* caller_pool(Pool* p) {
    if (pool_alloc(p) != NULL) { return p; }                      /* full */
    if (pool_alloc_zero(p) != NULL) { return p; }
    return pool_alloc(p);
}

#endif /* CANON_VDRIVER_CALLERS_VERIFY_H */
