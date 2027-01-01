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

/* Callers of the library's functions, proved from their contracts alone, in the
 * family `callers` of 7: what is proved of a function is worth what its caller
 * can prove from it. Read by frama-c -wp only, with -CC.
 *
 * The first five go on after a call that was refused (VERIFY-405, VERIFY-407).
 * Each fills a container of one place, asks for more, and then uses it: what WP
 * must know for the last call is what the refused one left. WP takes from a
 * callee what its contract gives as a result; the frame that a behavior states
 * for itself it does not take, only that of the whole function. So the headers
 * say it as a result, `unchanged`, and these prove that a caller can use it.
 * The other twenty-two follow them (VERIFY-408, VERIFY-413, VERIFY-422,
 * VERIFY-432). */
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

/* Seventeen that go on with what a call gave them (VERIFY-408, VERIFY-413): each
 * asks one thing that a reader takes for granted of the functions that it
 * calls. Ten could not be proved until the contracts said it. */
#include "vmacros/vdrivers/queue_lemmas.h"

#include "data/queue.h"
DEFINE_QUEUE(static inline, int)

#include "core/slice.h"
DEFINE_SLICE(int)

#include "data/array.h"
DEFINE_ARRAY(int, 4)

#include "core/primitives/checked.h"
#include "core/memory.h"
#include "core/arena.h"
#include "data/bitset.h"
#include "data/range.h"
#include "data/stringbuf.h"

/*@ // a stack or a vector, and a queue or a deque, of n places or more, empty
    predicate empty_stack(vec_int* v, integer n) =
        \valid(v) && v->items != \null && v->len == 0 && n <= v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(int) &&
        \valid(v->items + (0 .. v->capacity - 1)) && \separated(v, v->items + (0 .. v->capacity - 1));
    predicate empty_deque(deque_int* d, integer n) =
        \valid(d) && d->buffer != \null && d->size == 0 && n <= d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(int) &&
        \valid(d->buffer + (0 .. d->capacity - 1)) && \separated(d, d->buffer + (0 .. d->capacity - 1)) &&
        0 <= d->head < d->capacity && d->tail == d->head;
 */

/*@ requires empty_stack(s, 2) && \valid(a) && \valid(b) && \separated(a, b, s, s->items + (0 .. s->capacity - 1));
    ensures last_in_first_out: *a == 8 && *b == 7 && s->len == 0;
 */
static inline void use_stack(stack_int* s, int* a, int* b) {
    (void)stack_int_push(s, 7);
    (void)stack_int_push(s, 8);
    (void)stack_int_pop(s, a);
    (void)stack_int_pop(s, b);
}

/*@ requires empty_deque(q, 2) && \valid(a) && \valid(b) && \separated(a, b, q, q->buffer + (0 .. q->capacity - 1));
    ensures first_in_first_out: *a == 7 && *b == 8 && q->size == 0;
 */
static inline void use_queue(queue_int* q, int* a, int* b) {
    (void)queue_int_enqueue(q, 7);
    (void)queue_int_enqueue(q, 8);
    (void)queue_int_dequeue(q, a);
    (void)queue_int_dequeue(q, b);
}

/*@ requires empty_deque(d, 2) && \valid(a) && \valid(b) && \separated(a, b, d, d->buffer + (0 .. d->capacity - 1));
    ensures from_either_end: *a == 5 && *b == 7 && d->size == 0;
 */
static inline void use_deque(deque_int* d, int* a, int* b) {
    (void)deque_int_push_back(d, 7);
    (void)deque_int_push_front(d, 5);
    (void)deque_int_pop_front(d, a);
    (void)deque_int_pop_back(d, b);
}

/*@ requires empty_stack(v, 3) && \valid(a) && \separated(a, v, v->items + (0 .. v->capacity - 1));
    ensures in_order: *a == 7 && v->len == 2 && v->items[0] == 5 && v->items[1] == 8;
 */
static inline void use_vec(vec_int* v, int* a) {
    (void)vec_int_push(v, 7);
    (void)vec_int_push(v, 8);
    (void)vec_int_insert(v, 0, 5);
    (void)vec_int_remove(v, 1, a);
}

/*@ requires \valid(x);
    assigns  *x;
    ensures  one_changed: \result == 7 && x->items[2] == 0;
 */
static inline int use_array(array_int_4* x) {
    array_int_4_fill_all(x, 0);
    (void)array_int_4_set(x, 3u, 7);
    return array_int_4_get_unchecked(x, 3u);
}

/*@ requires \valid(q) && pq_wf(q) && q->len == 1 && \valid(top + (0 .. q->elem_size - 1)) && \valid(out + (0 .. q->elem_size - 1));
    requires \separated(top + (0 .. q->elem_size - 1), out + (0 .. q->elem_size - 1), q, (char*)q->data + (0 .. q->capacity * q->elem_size - 1));
    ensures same_front: \result == \true && \forall integer k; 0 <= k < q->elem_size ==> out[k] == top[k];
 */
static inline bool use_priority_queue(PriorityQueue* q, char* top, char* out) {
    return pq_peek(q, top) && pq_pop(q, out);
}

/*@ requires \valid(b) && \valid(w + (0 .. 1)) && \separated(b, w + (0 .. 1));
    ensures one_bit: \result == \true;
 */
static inline bool use_bitset(Bitset* b, u64* w) {
    bitset_init(b, w, 100u);
    bitset_set(b, 3u);
    bitset_set(b, 5u);
    bitset_set(b, 70u);
    bitset_clear(b, 3u);
    return bitset_test(b, 5u) && bitset_test(b, 70u) && !bitset_test(b, 3u) && !bitset_test(b, 4u);
}

/*@ requires stringbuf_ok(sb) && stringbuf_wf(sb) && sb->len == 0 && sb->capacity >= 4 && \valid_read(t + (0 .. 1));
    requires \separated(t + (0 .. 1), sb, sb->data + (0 .. sb->capacity - 1)) && t[0] == 'a' && t[1] == 'b';
    ensures text: \result == \true && sb->len == 3 && sb->data[0] == 'a' && sb->data[1] == 'b' && sb->data[2] == 'c' && sb->data[3] == 0;
 */
static inline bool use_text(StringBuf* sb, const char* t) {
    return stringbuf_append_n(sb, t, 2u) && stringbuf_append_char(sb, 'c');
}

/*@ requires pool_invariant(p) && p->used == 0 && p->capacity >= 2 && p->object_size >= 1;
    ensures two_slots: \result == \true;
 */
static inline bool use_pool(Pool* p) {
    u8* a = (u8*)pool_alloc(p);
    u8* b = (u8*)pool_alloc(p);
    if ((a == NULL) || (b == NULL)) { return false; }
    *a = 1u;
    *b = 2u;
    return *a == 1u;
}

/*@ requires arena_invariant(m) && m->capacity <= 1000000 && \separated(m, (u8*)m->buffer + (0 .. m->capacity - 1));
    requires \valid(a) && \valid(b) && \separated(a, b, m, (u8*)m->buffer + (0 .. m->capacity - 1));
    ensures two_blocks: \result == \true ==> (u8*)*b >= (u8*)*a + 8;
 */
static inline bool use_arena(Arena* m, void** a, void** b) {
    return arena_try_alloc(m, 8u, a) && arena_try_alloc(m, 8u, b);
}

/*@ requires \valid(a + (0 .. n - 1)) && 1 < n < 1000;
    ensures filled: \result == 5;
 */
static inline char use_set(char* a, usize n) {
    mem_set(a, 5, n);
    return a[1];
}

/*@ requires \valid_read(a + (0 .. n - 1)) && 1 < n < 1000 && a[1] == 7;
    ensures not_zero: \result == \false;
 */
static inline bool use_is_zero(const u8* a, usize n) {
    return mem_is_zero(a, n);
}

/*@ requires \valid(a + (0 .. n - 1)) && \valid_read(b + (0 .. n - 1)) && \separated(a + (0 .. n - 1), b + (0 .. n - 1)) && 1 < n < 1000 && b[1] == 9;
    ensures copied: \result == 9;
 */
static inline char use_copy_bytes(char* a, const char* b, usize n) {
    (void)mem_copy_bytes(bytes_from(a, n), cbytes_from(b, n));
    return a[1];
}

/*@ requires \valid(x.ptr + (0 .. x.len - 1)) && x.len == 5 && x.ptr != \null;
    assigns  \nothing;
    ensures  part: \result.ptr == x.ptr + 1 && \result.len == 2;
 */
static inline slice_int use_slice(slice_int x) {
    return slice_int_take(slice_int_skip(x, 1u), 2u);
}

/*@ requires \valid_read(t + (0 .. 4)) && t[4] == 0;
    assigns  \nothing;
    ensures  part: \result.ptr == t + 2 && \result.len == 1;
 */
static inline str_t use_str(const char* t) {
    return str_take(str_skip(str_from(t, 4u), 2u), 1u);
}

/*@ assigns \nothing;
    ensures three_steps: \result == 3;
 */
static inline isize use_range(void) {
    range r = range_upto(3);
    isize s = range_next(&r);
    s += range_next(&r);
    s += range_next(&r);
    return range_has_next(&r) ? -1 : s;
}

/*@ assigns \nothing;
    ensures sum_and_product: \result == \true;
 */
static inline bool use_checked(void) {
    usize r = 0;
    return checked_add(3u, 4u, &r) && (r == 7u) && checked_mul(r, 6u, &r) && (r == 42u);
}

/*@ requires \valid(b) && \valid(w + (0 .. 1)) && \valid(c) && \valid(x + (0 .. 1)) && \separated(b, w + (0 .. 1), c, x + (0 .. 1));
    ensures of_either: \result == \true;
 */
static inline bool use_bitset_or(Bitset* b, u64* w, Bitset* c, u64* x) {
    bitset_init(b, w, 100u);
    bitset_init(c, x, 100u);
    bitset_set(b, 3u);
    bitset_set(c, 70u);
    bitset_or(b, c);
    return bitset_test(b, 3u) && bitset_test(b, 70u);
}

/*@ requires \valid_read(a + (0 .. n - 1)) && 0 < n < 1000;
    assigns  \nothing;
    ensures  whole: \result == n;
 */
static inline usize use_distance(const u8* a, usize n) {
    return ptr_span(ptr_offset_const(a, n), a);      /* from one past the end */
}

/*@ requires pool_invariant(p) && p->used > 1;
    assigns  \nothing;
    ensures  second: \result == \true;
 */
static inline bool use_pool_view(Pool* p) {
    const bytes_t used = pool_as_bytes(p);
    return pool_get_const(p, 1u) == (const void*)(used.ptr + pool_object_size(p));
}

/*@ requires \valid_read(t + (0 .. 3));
    assigns  \nothing;
    ensures  second: \result == t[1];
 */
static inline char use_borrowed_cut(const char* t) {
    const borrowed_str whole = borrowed_str_from(str_from(t, 4u), NULL);
    const borrowed_str part  = borrowed_str_slice(whole, 1u, 3u);
    return borrowed_str_get(&part).ptr[0];
}

/*@ assigns \nothing;
    ensures nothing: \result == \true;
 */
static inline bool use_no_vec(void) {
    vec_int v = vec_int_empty();
    const vec_int_slice s = vec_int_slice_init(&v, 0u, 0u);
    return s.items == NULL && s.len == 0u;
}

#endif /* CANON_VDRIVER_CALLERS_VERIFY_H */
