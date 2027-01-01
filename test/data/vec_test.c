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

/**
 * @file vec_test.c
 * @brief Tests for data/vec/vec.h — bounded typed vector
 *
 * Covers:
 *   - DEFINE_VEC instantiation for primitive and struct types
 *   - Constructors: init(), empty(), alloc(), free()
 *   - Queries: len(), capacity(), remaining(), is_empty(), is_full()
 *   - Element access: get(), get_option(), get_unchecked(), at(), set(),
 *                     first(), last(), data()
 *   - Push: push() — Result, try_push() — bool, push_unchecked()
 *   - Pop: pop() — Result, pop_option() — Option
 *   - Insert/remove: insert(), remove(), remove_option() — shift semantics
 *   - Bulk: append_array(), extend(), fill()
 *   - Misc: clear(), swap()
 *   - Iterator: iter_init(), iter_next()
 *   - Slice: slice_init(), slice_get()
 *   - NULL-guard paths: ERR_INVALID_ARG on NULL vec or NULL out-param
 *   - Error codes: ERR_CAPACITY_EXCEEDED, ERR_EMPTY, ERR_OUT_OF_RANGE
 *   - CANON_LIFETIME_DEBUG: open on init/empty/alloc/arena_alloc, close on
 *     free, swap exchanges tokens, in-place mutations preserve id
 *
 * Fuzz entry point (CANON_FUZZING):
 *   - Exercises push, pop, insert, remove, clear under arbitrary inputs
 *   - Verifies structural invariants after every operation:
 *     len + remaining == capacity, is_empty/is_full consistency,
 *     LIFO order of push/pop preserved
 */

#define CANON_CONTRACT_IMPL
/* vec_T_alloc()'s malloc, which has no memory where a test says so. */
#include "test/support/memory_failures.h"
#define malloc(size) g_malloc(size)
#include "core/memory.h"
#undef malloc
#include "semantics/option/option.h"
#include "data/vec/vec.h"
#include "data/vec/vec_range.h"   /* VERIFY-028 F5 regression */

#ifdef CANON_LIFETIME_DEBUG
#  include "core/arena.h"  /* needed for arena_alloc lifetime test */
#endif

#include <stdio.h>
#include <string.h>

#include "test/support/fires.h"

/* ── Type instantiations ─────────────────────────────────────────────────── */

/* Option must be instantiated before DEFINE_VEC */
CANON_OPTION(int)
DEFINE_VEC(static inline, int)
DEFINE_VEC_RANGE(static inline, int)

/* VERIFY-041: extend_from_range at an unsigned type as wide as isize, the
 * only instantiation where the representability check's sign clause can be
 * true. Only the structs are needed: extend_from_range calls no vec
 * function, so the vector is built by its fields. */
DEFINE_VEC_STRUCTS(u64)
DEFINE_VEC_RANGE(static inline, u64)
/* ... and at u8, narrower than isize on every target, so that F1's test
 * runs on 32-bit builds too, where isize is no wider than int. */
DEFINE_VEC_STRUCTS(u8)
DEFINE_VEC_RANGE(static inline, u8)

/* Second instantiation — struct type, exercises all generated code paths */
typedef struct { int x; int y; } Point;
CANON_OPTION(Point)
DEFINE_VEC(static inline, Point)

/* ── Helpers ─────────────────────────────────────────────────────────────── */

static bool point_eq(Point a, Point b) { return a.x == b.x && a.y == b.y; }

/* ════════════════════════════════════════════════════════════════════════════
   Unit test build
   ════════════════════════════════════════════════════════════════════════════ */

#ifndef CANON_FUZZING

static int g_failed = 0;

#define EXPECT(cond)                                              \
    do {                                                          \
        if (!(cond)) {                                            \
            fprintf(stderr, "FAIL %s:%d  %s\n",                  \
                    __FILE__, __LINE__, #cond);                   \
            g_failed++;                                           \
        }                                                         \
    } while (0)

/* EXPECT_NOT_NULL — records failure and returns from the calling function
 * if ptr is NULL. Prevents nullPointerRedundantCheck false positives. */
#define EXPECT_NOT_NULL(ptr)                                      \
    do {                                                          \
        if ((ptr) == NULL) {                                      \
            fprintf(stderr, "FAIL %s:%d  %s != NULL\n",          \
                    __FILE__, __LINE__, #ptr);                    \
            g_failed++;                                           \
            return;                                               \
        }                                                         \
    } while (0)

/* ── Constructor: init() ─────────────────────────────────────────────────── */

static void test_init_sets_state(void)
{
    int buf[8];
    vec_int v = vec_int_init(buf, 8);

    EXPECT(vec_int_len(&v)       == 0);
    EXPECT(vec_int_capacity(&v)  == 8);
    EXPECT(vec_int_remaining(&v) == 8);
    EXPECT(vec_int_is_empty(&v));
    EXPECT(!vec_int_is_full(&v));
}

/* VERIFY-062: the pointer is NULL exactly when the capacity is 0, so a
 * buffer passed with capacity 0 is not kept. */
static void test_init_zero_capacity_keeps_no_buffer(void)
{
    int buf[4];
    vec_int z = vec_int_init(buf, 0);
    vec_int v = vec_int_init(buf, 4);

    EXPECT(z.items    == NULL);
    EXPECT(z.len      == 0);
    EXPECT(z.capacity == 0);
    EXPECT(vec_int_is_empty(&z));
    EXPECT(vec_int_is_full(&z));
    EXPECT(v.items    == buf);
    EXPECT(v.capacity == 4);
}

/* ── Constructor: empty() ────────────────────────────────────────────────── */

static void test_empty_is_null_state(void)
{
    vec_int v = vec_int_empty();

    EXPECT(vec_int_len(&v)       == 0);
    EXPECT(vec_int_capacity(&v)  == 0);
    EXPECT(vec_int_remaining(&v) == 0);
    EXPECT(vec_int_is_empty(&v));
    EXPECT(vec_int_is_full(&v)); /* NULL-guard: is_full returns true */
}

/* ── Constructor: alloc() / free() ──────────────────────────────────────── */

static void test_alloc_and_free(void)
{
    vec_int v = vec_int_alloc(4);

    EXPECT(v.items != NULL);
    EXPECT(vec_int_capacity(&v) == 4);
    EXPECT(vec_int_len(&v)      == 0);

    vec_int_push(&v, 1);
    vec_int_push(&v, 2);
    EXPECT(vec_int_len(&v) == 2);

    vec_int_free(&v);

    EXPECT(v.items    == NULL);
    EXPECT(v.len      == 0);
    EXPECT(v.capacity == 0);
}

static void test_alloc_zero_returns_empty(void)
{
    vec_int v = vec_int_alloc(0);
    EXPECT(vec_int_capacity(&v) == 0);
    /* items may be NULL — do not call free on a zero-alloc */
}

/* One item is no zero; more than a vector may hold is none at all, and so is a
 * number of items whose bytes, 4 at an int of 4, are few once they wrapped. */
static void test_alloc_one_and_too_many(void)
{
    vec_int v = vec_int_alloc(1);
    EXPECT(vec_int_capacity(&v) == 1u && vec_int_try_push(&v, 5) && !vec_int_try_push(&v, 6));
    vec_int_free(&v);
    v = vec_int_alloc((CANON_VEC_MAX_CAPACITY / sizeof(int)) + 1u);
    EXPECT(vec_int_capacity(&v) == 0u && v.items == NULL);
    v = vec_int_alloc((CANON_USIZE_MAX / sizeof(int)) + 2u);
    EXPECT(vec_int_capacity(&v) == 0u && v.items == NULL);
    g_malloc = no_memory;                       /* and one that there is no memory for */
    v = vec_int_alloc(1);
    g_malloc = some_memory;
    EXPECT(vec_int_capacity(&v) == 0u && v.items == NULL);
    vec_int_free(&v);
    vec_int_free(NULL);
    (void)g_realloc;
}

/* The most items that a vector may have, and one more. The buffer is smaller, for
 * no object is that large; init() only writes down what it is told. */
static void test_init_of_the_most(void)
{
    int     one[1] = {0};
    vec_int v      = vec_int_init(one, CANON_VEC_MAX_CAPACITY / sizeof(int));
    EXPECT(vec_int_capacity(&v) == (CANON_VEC_MAX_CAPACITY / sizeof(int)) && v.items == one);
    v = vec_int_init(one, (CANON_VEC_MAX_CAPACITY / sizeof(int)) + 1u);
    EXPECT(vec_int_capacity(&v) == 0u && v.items == NULL);
}

/* ── NULL-safe queries ───────────────────────────────────────────────────── */

static void test_queries_null_safe(void)
{
    EXPECT(vec_int_len(NULL)       == 0);
    EXPECT(vec_int_capacity(NULL)  == 0);
    EXPECT(vec_int_remaining(NULL) == 0);
    EXPECT(vec_int_is_empty(NULL));
    EXPECT(vec_int_is_full(NULL));
    int out = 7;
    EXPECT(!vec_int_get(NULL, 0, &out) && out == 7);
    EXPECT(!vec_int_try_push(NULL, 1));
    vec_int_iter it = vec_int_iter_init(NULL);
    EXPECT(!vec_int_iter_next(&it, &out) && !vec_int_iter_next(NULL, &out) && out == 7);
}

/* ── push() ──────────────────────────────────────────────────────────────── */

static void test_push_appends_in_order(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);

    result__Bool_Error r;

    r = vec_int_push(&v, 10);
    EXPECT(result__Bool_Error_is_ok(r));
    r = vec_int_push(&v, 20);
    EXPECT(result__Bool_Error_is_ok(r));
    r = vec_int_push(&v, 30);
    EXPECT(result__Bool_Error_is_ok(r));

    EXPECT(vec_int_len(&v) == 3);
    EXPECT(buf[0] == 10);
    EXPECT(buf[1] == 20);
    EXPECT(buf[2] == 30);
}

static void test_push_full_returns_err(void)
{
    int buf[2];
    vec_int v = vec_int_init(buf, 2);
    vec_int_push(&v, 1);
    vec_int_push(&v, 2);

    EXPECT(vec_int_is_full(&v));

    result__Bool_Error r = vec_int_push(&v, 3);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_CAPACITY_EXCEEDED);
    EXPECT(vec_int_len(&v) == 2); /* unchanged */
}

static void test_push_null_vec_returns_err(void)
{
    result__Bool_Error r = vec_int_push(NULL, 1);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

/* ── try_push() ──────────────────────────────────────────────────────────── */

static void test_try_push_returns_bool(void)
{
    int buf[2];
    vec_int v = vec_int_init(buf, 2);

    EXPECT(vec_int_try_push(&v, 1));
    EXPECT(vec_int_try_push(&v, 2));
    EXPECT(!vec_int_try_push(&v, 3)); /* full */
    EXPECT(vec_int_len(&v) == 2);
}

/* ── pop() ───────────────────────────────────────────────────────────────── */

static void test_pop_removes_last(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 1);
    vec_int_push(&v, 2);
    vec_int_push(&v, 3);

    int out = 0;
    result__Bool_Error r = vec_int_pop(&v, &out);
    EXPECT(result__Bool_Error_is_ok(r) && result__Bool_Error_unwrap(r));
    EXPECT(out == 3);
    EXPECT(vec_int_len(&v) == 2);

    r = vec_int_pop(&v, &out);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(out == 2);
}

static void test_pop_empty_returns_err(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);

    int out = 0;
    result__Bool_Error r = vec_int_pop(&v, &out);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_EMPTY);
}

static void test_pop_null_returns_err(void)
{
    int out = 0;
    result__Bool_Error r = vec_int_pop(NULL, &out);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

static void test_pop_null_out_returns_err(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 1);

    result__Bool_Error r = vec_int_pop(&v, NULL);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

/* ── pop_option() ────────────────────────────────────────────────────────── */

static void test_pop_option_some(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 42);

    option_int o = vec_int_pop_option(&v);
    EXPECT(option_int_is_some(o));
    EXPECT(option_int_unwrap(o) == 42);
    EXPECT(vec_int_is_empty(&v));
}

static void test_pop_option_none_on_empty(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);

    option_int o = vec_int_pop_option(&v);
    EXPECT(option_int_is_none(o));
}

/* ── get() / get_option() ────────────────────────────────────────────────── */

static void test_get_reads_element(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 10);
    vec_int_push(&v, 20);

    int out = 0;
    EXPECT(vec_int_get(&v, 0, &out));
    EXPECT(out == 10);

    EXPECT(vec_int_get(&v, 1, &out));
    EXPECT(out == 20);

    EXPECT(!vec_int_get(&v, 2, &out)); /* out of range */
}

static void test_get_option_some_and_none(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 7);

    option_int o = vec_int_get_option(&v, 0);
    EXPECT(option_int_is_some(o));
    EXPECT(option_int_unwrap(o) == 7);

    option_int n = vec_int_get_option(&v, 1);
    EXPECT(option_int_is_none(n));
}

/* ── set() ───────────────────────────────────────────────────────────────── */

static void test_set_overwrites_element(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 1);
    vec_int_push(&v, 2);

    EXPECT(vec_int_set(&v, 0, 99));
    int out = 0;
    vec_int_get(&v, 0, &out);
    EXPECT(out == 99);

    EXPECT(!vec_int_set(&v, 2, 0)); /* out of range — len==2, so index 2 is invalid */
}

/* ── first() / last() / data() ───────────────────────────────────────────── */

static void test_first_last_data(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);

    EXPECT(vec_int_first(&v) == NULL); /* empty */
    EXPECT(vec_int_last(&v)  == NULL);

    vec_int_push(&v, 10);
    vec_int_push(&v, 20);
    vec_int_push(&v, 30);

    EXPECT_NOT_NULL(vec_int_first(&v));
    EXPECT(*vec_int_first(&v) == 10);

    EXPECT_NOT_NULL(vec_int_last(&v));
    EXPECT(*vec_int_last(&v) == 30);

    EXPECT(vec_int_data(&v) == buf);
}

/* ── insert() ────────────────────────────────────────────────────────────── */

static void test_insert_shifts_right(void)
{
    int buf[5];
    vec_int v = vec_int_init(buf, 5);
    vec_int_push(&v, 1);
    vec_int_push(&v, 2);
    vec_int_push(&v, 3);

    /* Insert at index 1: [1, 99, 2, 3] */
    result__Bool_Error r = vec_int_insert(&v, 1, 99);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(vec_int_len(&v) == 4);

    int out = 0;
    vec_int_get(&v, 0, &out); EXPECT(out == 1);
    vec_int_get(&v, 1, &out); EXPECT(out == 99);
    vec_int_get(&v, 2, &out); EXPECT(out == 2);
    vec_int_get(&v, 3, &out); EXPECT(out == 3);
}

static void test_insert_at_end_appends(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 1);
    vec_int_push(&v, 2);

    result__Bool_Error r = vec_int_insert(&v, 2, 3);
    EXPECT(result__Bool_Error_is_ok(r));

    int out = 0;
    vec_int_get(&v, 2, &out);
    EXPECT(out == 3);
}

static void test_insert_out_of_range_returns_err(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 1);

    result__Bool_Error r = vec_int_insert(&v, 5, 99);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_OUT_OF_RANGE);
}

static void test_insert_full_returns_err(void)
{
    int buf[2];
    vec_int v = vec_int_init(buf, 2);
    vec_int_push(&v, 1);
    vec_int_push(&v, 2);

    result__Bool_Error r = vec_int_insert(&v, 0, 99);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_CAPACITY_EXCEEDED);
}

/* ── remove() ────────────────────────────────────────────────────────────── */

static void test_remove_shifts_left(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 1);
    vec_int_push(&v, 2);
    vec_int_push(&v, 3);

    int out = 0;
    result__Bool_Error r = vec_int_remove(&v, 1, &out);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(out == 2);
    EXPECT(vec_int_len(&v) == 2);

    vec_int_get(&v, 0, &out); EXPECT(out == 1);
    vec_int_get(&v, 1, &out); EXPECT(out == 3);
}

static void test_remove_last_element(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 1);
    vec_int_push(&v, 2);

    int out = 0;
    vec_int_remove(&v, 1, &out);
    EXPECT(out == 2);
    EXPECT(vec_int_len(&v) == 1);
}

static void test_remove_out_of_range_returns_err(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 1);

    int out = 0;
    result__Bool_Error r = vec_int_remove(&v, 5, &out);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_OUT_OF_RANGE);
}

/* Each place of a full vector, whose buffer ends with it, and the one behind. */
static void test_remove_each(void)
{
    for (usize at = 0u; at <= 3u; at++) {
        int     buf[3] = {1, 2, 3};
        int     out    = 0;
        vec_int v      = vec_int_init(buf, 3);
        v.len = 3u;
        const result__Bool_Error r = vec_int_remove(&v, at, &out);
        if (at == 3u) {
            EXPECT(!r.is_ok && result__Bool_Error_unwrap_err(r) == ERR_OUT_OF_RANGE);
            EXPECT(v.len == 3u && out == 0);
        } else {
            EXPECT(r.is_ok && result__Bool_Error_unwrap(r) && out == (int)at + 1);
            EXPECT(v.len == 2u);
            EXPECT(buf[0] == ((at == 0u) ? 2 : 1) && buf[1] == ((at == 2u) ? 2 : 3));
        }
    }
}

static void test_remove_empty_returns_err(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);

    int out = 0;
    result__Bool_Error r = vec_int_remove(&v, 0, &out);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_EMPTY);
}

/* ── remove_option() ─────────────────────────────────────────────────────── */

static void test_remove_option_some(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 10);
    vec_int_push(&v, 20);

    option_int o = vec_int_remove_option(&v, 0);
    EXPECT(option_int_is_some(o));
    EXPECT(option_int_unwrap(o) == 10);
    EXPECT(vec_int_len(&v) == 1);
}

static void test_remove_option_none_out_of_range(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 1);

    option_int o = vec_int_remove_option(&v, 5);
    EXPECT(option_int_is_none(o));
}

/* ── append_array() / extend() ───────────────────────────────────────────── */

static void test_append_array_copies_elements(void)
{
    int buf[8];
    vec_int v = vec_int_init(buf, 8);

    int src[] = {1, 2, 3, 4};
    result__Bool_Error r = vec_int_append_array(&v, src, 4);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(vec_int_len(&v) == 4);

    int out = 0;
    vec_int_get(&v, 0, &out); EXPECT(out == 1);
    vec_int_get(&v, 3, &out); EXPECT(out == 4);
}

static void test_append_array_capacity_exceeded(void)
{
    int buf[2];
    vec_int v = vec_int_init(buf, 2);

    int src[] = {1, 2, 3};
    result__Bool_Error r = vec_int_append_array(&v, src, 3);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_CAPACITY_EXCEEDED);
}

/* A vector of five in a room of ten: what lies behind it stays as it is whatever
 * is put in, taken out or moved, at its start, in its middle and at its end. */
static void test_what_lies_behind_stays(void)
{
    static const int six[1] = {6};
    int     room[10];
    int     out = 0;
    vec_int v;
    for (int i = 0; i < 10; i++) { room[i] = 70 + i; }
    v = vec_int_init(room, 5);
    EXPECT(result__Bool_Error_unwrap(vec_int_push(&v, 2)));
    EXPECT(vec_int_first(&v) == &room[0] && vec_int_last(&v) == &room[0]);
    EXPECT(result__Bool_Error_unwrap(vec_int_insert(&v, 0, 1)));       /* before the first */
    EXPECT(result__Bool_Error_unwrap(vec_int_insert(&v, 2, 4)));       /* after the last   */
    EXPECT(result__Bool_Error_unwrap(vec_int_insert(&v, 2, 3)));       /* between          */
    EXPECT(result__Bool_Error_unwrap(vec_int_append_array(&v, six, 1)));   /* and it is full */
    EXPECT(room[0] == 1 && room[1] == 2 && room[2] == 3 && room[3] == 4 && room[4] == 6);
    EXPECT(result__Bool_Error_unwrap_err(vec_int_append_array(&v, six, 1)) == ERR_CAPACITY_EXCEEDED);
    EXPECT(result__Bool_Error_unwrap(vec_int_append_array(&v, six, 0)));
    EXPECT(result__Bool_Error_unwrap(vec_int_remove(&v, 4, &out)) && out == 6);
    EXPECT(result__Bool_Error_unwrap(vec_int_remove(&v, 0, &out)) && out == 1);
    EXPECT(result__Bool_Error_unwrap(vec_int_remove(&v, 1, &out)) && out == 3);
    EXPECT(vec_int_len(&v) == 2u && room[0] == 2 && room[1] == 4);
    vec_int_fill(&v, 9, 99);
    EXPECT(vec_int_len(&v) == 5u && room[1] == 4 && room[2] == 9 && room[4] == 9);
    for (int i = 5; i < 10; i++) { EXPECT(room[i] == 70 + i); }
}

/* No vector, one without a buffer, or nowhere to write: each function that says
 * how it went says that the argument is invalid, and the others do nothing. */
static void test_no_vector_is_an_invalid_argument(void)
{
    int          room[2];
    int          out = 5;
    vec_int      v    = vec_int_init(room, 2);
    vec_int      none = vec_int_empty();
    vec_int_iter it;
    EXPECT(result__Bool_Error_unwrap_err(vec_int_insert(NULL, 0, 1))         == ERR_INVALID_ARG);
    EXPECT(result__Bool_Error_unwrap_err(vec_int_insert(&none, 0, 1))        == ERR_INVALID_ARG);
    EXPECT(result__Bool_Error_unwrap_err(vec_int_remove(NULL, 0, &out))      == ERR_INVALID_ARG);
    EXPECT(result__Bool_Error_unwrap_err(vec_int_remove(&none, 0, &out))     == ERR_INVALID_ARG);
    EXPECT(result__Bool_Error_unwrap_err(vec_int_remove(&v, 0, NULL))        == ERR_INVALID_ARG);
    EXPECT(result__Bool_Error_unwrap_err(vec_int_append_array(NULL, room, 1))  == ERR_INVALID_ARG);
    EXPECT(result__Bool_Error_unwrap_err(vec_int_append_array(&none, room, 1)) == ERR_INVALID_ARG);
    EXPECT(result__Bool_Error_unwrap_err(vec_int_append_array(&v, NULL, 1))    == ERR_INVALID_ARG);
    vec_int_fill(NULL, 1, 1);
    vec_int_fill(&none, 1, 1);
    EXPECT(vec_int_is_empty(&none) && vec_int_is_empty(&v));
    it = vec_int_iter_init(&v);
    EXPECT(!vec_int_iter_next(NULL, &out) && !vec_int_iter_next(&it, NULL));
    EXPECT(out == 5);
}

/* A vector whose buffer comes from an arena; and more than there is, or than any
 * vector has: a vector without a buffer. */
static void test_arena_alloc(void)
{
    static u8   room[128];
    const usize most = CANON_VEC_MAX_CAPACITY / sizeof(int);
    int         one[1] = {0};
    Arena       arena;
    vec_int     v;
    arena_init(&arena, room, sizeof room);
    v = vec_int_arena_alloc(&arena, 4);
    EXPECT(v.items != NULL && vec_int_capacity(&v) == 4u && vec_int_is_empty(&v));
    for (int i = 0; i < 4; i++) { EXPECT(result__Bool_Error_unwrap(vec_int_push(&v, i))); }
    EXPECT(vec_int_is_full(&v) && v.items[0] == 0 && v.items[3] == 3);
    v = vec_int_arena_alloc(&arena, 1);
    EXPECT(v.items != NULL && vec_int_capacity(&v) == 1u);
    EXPECT(vec_int_arena_alloc(NULL, 4).items       == NULL);
    EXPECT(vec_int_arena_alloc(&arena, 0).items     == NULL);
    EXPECT(vec_int_arena_alloc(&arena, 1000).items  == NULL);
    EXPECT(vec_int_arena_alloc(&arena, most + 1u).items == NULL);
    v = vec_int_init(one, most + 1u);
    EXPECT(v.items == NULL && vec_int_capacity(&v) == 0u);
}

static void test_extend_is_alias_for_append_array(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);

    int src[] = {5, 6};
    result__Bool_Error r = vec_int_extend(&v, src, 2);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(vec_int_len(&v) == 2);
}

/* ── fill() ──────────────────────────────────────────────────────────────── */

static void test_fill_repeats_value(void)
{
    int buf[6];
    vec_int v = vec_int_init(buf, 6);
    vec_int_push(&v, 0); /* pre-existing element */

    vec_int_fill(&v, 7, 3);

    EXPECT(vec_int_len(&v) == 4);
    int out = 0;
    vec_int_get(&v, 1, &out); EXPECT(out == 7);
    vec_int_get(&v, 2, &out); EXPECT(out == 7);
    vec_int_get(&v, 3, &out); EXPECT(out == 7);
}

static void test_fill_truncates_at_capacity(void)
{
    int buf[3];
    vec_int v = vec_int_init(buf, 3);

    /* Ask for 10, only 3 slots available */
    vec_int_fill(&v, 1, 10);
    EXPECT(vec_int_len(&v) == 3);
}

/* ── clear() ─────────────────────────────────────────────────────────────── */

static void test_clear_resets_len(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 1);
    vec_int_push(&v, 2);

    vec_int_clear(&v);

    EXPECT(vec_int_len(&v)      == 0);
    EXPECT(vec_int_capacity(&v) == 4);
    EXPECT(vec_int_is_empty(&v));
}

static void test_clear_allows_reuse(void)
{
    int buf[2];
    vec_int v = vec_int_init(buf, 2);
    vec_int_push(&v, 1);
    vec_int_push(&v, 2);
    vec_int_clear(&v);

    result__Bool_Error r = vec_int_push(&v, 99);
    EXPECT(result__Bool_Error_is_ok(r));
}

static void test_clear_null_safe(void)
{
    vec_int_clear(NULL); /* must not crash */
}

/* ── swap() ──────────────────────────────────────────────────────────────── */

static void test_swap_exchanges_vecs(void)
{
    int bufA[4], bufB[4];
    vec_int a = vec_int_init(bufA, 4);
    vec_int b = vec_int_init(bufB, 4);

    vec_int_push(&a, 1);
    vec_int_push(&a, 2);
    vec_int_push(&b, 9);

    vec_int_swap(&a, &b);

    EXPECT(vec_int_len(&a) == 1);
    EXPECT(vec_int_len(&b) == 2);

    int out = 0;
    vec_int_get(&a, 0, &out); EXPECT(out == 9);
    vec_int_get(&b, 0, &out); EXPECT(out == 1);
    vec_int_get(&b, 1, &out); EXPECT(out == 2);
}

/* ── len + remaining invariant ───────────────────────────────────────────── */

static void test_len_remaining_invariant(void)
{
    int buf[5];
    vec_int v = vec_int_init(buf, 5);

    for (int i = 0; i < 5; i++) {
        EXPECT(vec_int_len(&v) + vec_int_remaining(&v)
               == vec_int_capacity(&v));
        vec_int_push(&v, i);
    }
    EXPECT(vec_int_len(&v) + vec_int_remaining(&v)
           == vec_int_capacity(&v));

    for (int i = 0; i < 5; i++) {
        int out = 0;
        vec_int_pop(&v, &out);
        EXPECT(vec_int_len(&v) + vec_int_remaining(&v)
               == vec_int_capacity(&v));
    }
}

/* ── Iterator ────────────────────────────────────────────────────────────── */

static void test_iter_visits_all_elements(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 10);
    vec_int_push(&v, 20);
    vec_int_push(&v, 30);

    vec_int_iter it = vec_int_iter_init(&v);
    int val = 0;
    int count = 0;
    int expected[] = {10, 20, 30};

    while (vec_int_iter_next(&it, &val)) {
        EXPECT(val == expected[count]);
        count++;
    }
    EXPECT(count == 3);
}

static void test_iter_empty_vec(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_iter it = vec_int_iter_init(&v);

    int val = 0;
    EXPECT(!vec_int_iter_next(&it, &val));
}

/* ── Slice ───────────────────────────────────────────────────────────────── */

static void test_slice_init_sub_range(void)
{
    int buf[6];
    vec_int v = vec_int_init(buf, 6);
    for (int i = 0; i < 6; i++) vec_int_push(&v, i * 10);

    /* Slice of elements [1, 3) → values 10, 20 */
    vec_int_slice s = vec_int_slice_init(&v, 1, 3);
    EXPECT(s.len == 2);
    EXPECT_NOT_NULL(s.items);
    EXPECT(*vec_int_slice_get(&s, 0) == 10);
    EXPECT(*vec_int_slice_get(&s, 1) == 20);
    s = vec_int_slice_init(&v, 2, 2);          /* of no items, and yet at a place */
    EXPECT(s.len == 0 && s.items == &buf[2]);
    v = vec_int_empty();                       /* without a buffer there is no place */
    s = vec_int_slice_init(&v, 0, 0);
    EXPECT(s.len == 0 && s.items == NULL);
    s = vec_int_slice_init(NULL, 0, 0);        /* nor in no vector */
    EXPECT(s.len == 0 && s.items == NULL);
}

static void test_slice_invalid_range_returns_empty(void)
{
    int buf[4];
    vec_int v = vec_int_init(buf, 4);
    vec_int_push(&v, 1);

    vec_int_slice s = vec_int_slice_init(&v, 2, 1); /* start > end */
    EXPECT(s.len == 0);
}

static void test_slice_full_vec(void)
{
    int buf[3];
    vec_int v = vec_int_init(buf, 3);
    vec_int_push(&v, 1);
    vec_int_push(&v, 2);
    vec_int_push(&v, 3);

    vec_int_slice s = vec_int_slice_init(&v, 0, 3);
    EXPECT(s.len == 3);
    EXPECT(*vec_int_slice_get(&s, 2) == 3);
}

/* ── Point type — exercises all generated code for the second instantiation ── */

/*
 * These tests ensure the full generated API for Point compiles and runs
 * correctly, and prevent -Wunused-function warnings.
 */
static void test_struct_all_functions(void)
{
    Point buf[4];
    vec_Point v = vec_Point_init(buf, 4);

    Point zero = {0, 0};
    Point a    = {1, 2};
    Point b    = {3, 4};
    Point c    = {5, 6};

    /* empty() */
    vec_Point empty_v = vec_Point_empty();
    EXPECT(vec_Point_len(&empty_v)      == 0);
    EXPECT(vec_Point_capacity(&empty_v) == 0);

    /* push / len / capacity / remaining / is_empty / is_full */
    vec_Point_push(&v, a);
    vec_Point_push(&v, b);
    vec_Point_push(&v, c);
    EXPECT(vec_Point_len(&v)       == 3);
    EXPECT(vec_Point_remaining(&v) == 1);
    EXPECT(!vec_Point_is_empty(&v));
    EXPECT(!vec_Point_is_full(&v));

    /* get */
    Point out = zero;
    EXPECT(vec_Point_get(&v, 0, &out));
    EXPECT(point_eq(out, a));

    /* get_option */
    option_Point go = vec_Point_get_option(&v, 1);
    EXPECT(option_Point_is_some(go));
    EXPECT(point_eq(option_Point_unwrap(go), b));
    EXPECT(option_Point_is_none(vec_Point_get_option(&v, 99)));

    /* get_unchecked */
    EXPECT(point_eq(vec_Point_get_unchecked(&v, 2), c));

    /* at / set */
    Point* ptr = vec_Point_at(&v, 0);
    EXPECT_NOT_NULL(ptr);
    EXPECT(point_eq(*ptr, a));
    EXPECT(vec_Point_set(&v, 0, b));
    vec_Point_get(&v, 0, &out);
    EXPECT(point_eq(out, b));
    vec_Point_set(&v, 0, a); /* restore */

    /* first / last / data */
    EXPECT_NOT_NULL(vec_Point_first(&v));
    EXPECT(point_eq(*vec_Point_first(&v), a));
    EXPECT_NOT_NULL(vec_Point_last(&v));
    EXPECT(point_eq(*vec_Point_last(&v), c));
    EXPECT(vec_Point_data(&v) == buf);

    /* try_push */
    EXPECT(vec_Point_try_push(&v, zero)); /* fills slot 4 */
    EXPECT(vec_Point_is_full(&v));
    EXPECT(!vec_Point_try_push(&v, zero)); /* full */

    /* pop_option */
    option_Point po = vec_Point_pop_option(&v);
    EXPECT(option_Point_is_some(po));
    EXPECT(point_eq(option_Point_unwrap(po), zero));

    /* pop (Result) */
    result__Bool_Error r = vec_Point_pop(&v, &out);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(point_eq(out, c));
    EXPECT(vec_Point_len(&v) == 2); /* a, b remain */

    /* insert */
    r = vec_Point_insert(&v, 1, c);
    EXPECT(result__Bool_Error_is_ok(r));
    vec_Point_get(&v, 1, &out);
    EXPECT(point_eq(out, c));

    /* remove */
    r = vec_Point_remove(&v, 1, &out);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(point_eq(out, c));

    /* remove_option */
    option_Point ro = vec_Point_remove_option(&v, 0);
    EXPECT(option_Point_is_some(ro));
    EXPECT(point_eq(option_Point_unwrap(ro), a));

    /* append_array */
    Point src[2] = {{10, 20}, {30, 40}};
    r = vec_Point_append_array(&v, src, 2);
    EXPECT(result__Bool_Error_is_ok(r));

    /* extend */
    vec_Point_clear(&v);
    r = vec_Point_extend(&v, src, 2);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(vec_Point_len(&v) == 2);

    /* fill */
    vec_Point_clear(&v);
    vec_Point_fill(&v, zero, 3);
    EXPECT(vec_Point_len(&v) == 3);

    /* swap */
    Point buf2[4];
    vec_Point v2 = vec_Point_init(buf2, 4);
    vec_Point_push(&v2, a);
    vec_Point_swap(&v, &v2);
    EXPECT(vec_Point_len(&v) == 1);
    vec_Point_get(&v, 0, &out);
    EXPECT(point_eq(out, a));

    /* iterator */
    vec_Point_clear(&v);
    vec_Point_push(&v, a);
    vec_Point_push(&v, b);
    vec_Point_iter it = vec_Point_iter_init(&v);
    Point itval = zero;
    int itcount = 0;
    while (vec_Point_iter_next(&it, &itval)) { itcount++; }
    EXPECT(itcount == 2);

    /* slice */
    vec_Point_slice s = vec_Point_slice_init(&v, 0, 2);
    EXPECT(s.len == 2);
    EXPECT_NOT_NULL(vec_Point_slice_get(&s, 0));

    /* push_unchecked */
    vec_Point_clear(&v);
    vec_Point_push_unchecked(&v, a);
    EXPECT(vec_Point_len(&v) == 1);

    /* free (heap-allocated) */
    vec_Point heap_v = vec_Point_alloc(2);
    EXPECT(heap_v.items != NULL);
    vec_Point_push(&heap_v, a);
    vec_Point_free(&heap_v);
    EXPECT(heap_v.items == NULL);
}

/* ── CANON_LIFETIME_DEBUG: lifetime token semantics ──────────────────────── *
 *
 * State-level assertions on v.lt. Borrow-side validation (firing
 * require_msg via lifetime_assert_valid) is covered in borrow_test.c.
 *
 * Contract per the file docblock:
 *   - init / empty / alloc / arena_alloc open the lifetime: lt.open == true,
 *     lt.id derived from &v.
 *   - free closes lt: lt.open == false.
 *   - swap exchanges the entire struct including lt — a's new id matches
 *     b's old id (and vice versa).
 *   - Vec has fixed capacity — no relocation, no restamp. push, pop,
 *     insert, remove, clear, set, fill, append_array, extend all preserve
 *     lt.id and lt.open.
 */

#ifdef CANON_LIFETIME_DEBUG

static void test_lifetime_init_opens_token(void)
{
    int buf[8];
    vec_int v = vec_int_init(buf, 8);
    EXPECT(v.lt.open == true);
    EXPECT(v.lt.id != REGION_ID_STATIC);
}

static void test_lifetime_empty_opens_token(void)
{
    vec_int v = vec_int_empty();
    EXPECT(v.lt.open == true);
    EXPECT(v.lt.id != REGION_ID_STATIC);
}

static void test_lifetime_alloc_opens_token(void)
{
    vec_int v = vec_int_alloc(4);
    EXPECT(v.lt.open == true);
    EXPECT(v.lt.id != REGION_ID_STATIC);
    vec_int_free(&v);
}

static void test_lifetime_arena_alloc_opens_token(void)
{
    u8 backing[256];
    Arena arena;
    arena_init(&arena, backing, sizeof(backing));

    vec_int v = vec_int_arena_alloc(&arena, 4);
    EXPECT(v.lt.open == true);
    EXPECT(v.lt.id != REGION_ID_STATIC);
    /* No free needed — arena owns the buffer */
}

static void test_lifetime_free_closes_token(void)
{
    vec_int v = vec_int_alloc(4);
    vec_int_push(&v, 1);
    vec_int_free(&v);
    EXPECT(v.lt.open == false);
    /* lt.id is preserved for post-mortem inspection but the lifetime
     * is closed. lifetime_assert_valid against the captured id would
     * fail the open check. */
}

static void test_lifetime_swap_exchanges_tokens(void)
{
    /* The substrate contract: swap exchanges the entire VecType struct,
     * including the embedded lt field. After swap, &a->lt still points
     * at a's struct but contains b's former lifetime token. A borrow
     * that captured a's old id reads the new id at the same address
     * and mismatches — invalidation by struct-copy, no restamp needed. */
    int bufA[4], bufB[4];
    vec_int a = vec_int_init(bufA, 4);
    vec_int b = vec_int_init(bufB, 4);

    region_id_t a_id_before = a.lt.id;
    region_id_t b_id_before = b.lt.id;
    EXPECT(a_id_before != b_id_before); /* no id is given twice */

    vec_int_swap(&a, &b);

    EXPECT(a.lt.id == b_id_before);
    EXPECT(b.lt.id == a_id_before);
    EXPECT(a.lt.open == true);  /* both still open — neither was freed */
    EXPECT(b.lt.open == true);
}

static void test_lifetime_in_place_mutations_preserve_id(void)
{
    /* Fixed-capacity vec never relocates. Every in-place mutation must
     * preserve lt.id. This test documents that contract — if a future
     * refactor accidentally restamps on any of these ops, this fires. */
    int buf[8];
    vec_int v = vec_int_init(buf, 8);
    region_id_t id_before = v.lt.id;

    /* push — appends, no relocation */
    vec_int_push(&v, 1);
    EXPECT(v.lt.id == id_before);

    vec_int_push(&v, 2);
    vec_int_push(&v, 3);
    EXPECT(v.lt.id == id_before);

    /* pop — shrinks, no relocation */
    int out = 0;
    vec_int_pop(&v, &out);
    EXPECT(v.lt.id == id_before);

    /* insert — shifts in place */
    vec_int_insert(&v, 0, 99);
    EXPECT(v.lt.id == id_before);

    /* remove — shifts in place */
    vec_int_remove(&v, 0, &out);
    EXPECT(v.lt.id == id_before);

    /* set — writes one slot */
    vec_int_set(&v, 0, 42);
    EXPECT(v.lt.id == id_before);

    /* append_array — bulk copy into existing buffer */
    int src[] = {10, 20};
    vec_int_append_array(&v, src, 2);
    EXPECT(v.lt.id == id_before);

    /* fill — writes multiple slots */
    vec_int_clear(&v);
    EXPECT(v.lt.id == id_before);  /* clear preserves id */
    vec_int_fill(&v, 7, 3);
    EXPECT(v.lt.id == id_before);

    EXPECT(v.lt.open == true);
}

#endif /* CANON_LIFETIME_DEBUG */

/* ── Suppress unused option API functions ────────────────────────────────── */

/* ── VERIFY-028 F5: extend_from_range on a range wider than ISIZE_MAX ──────
 * Before F1/F5: range_len returned 0, the capacity check passed, and the
 * loop wrote all 3 elements into a capacity-1 buffer (ASan: buffer
 * overflow). Now the call is rejected and nothing is written. The range's
 * values never reach the (int) cast on the rejected path. */
static void test_extend_from_range_wide_rejected_f5(void)
{
    int buf[1] = { 42 };
    vec_int v = vec_int_init(buf, 1);
    range r = range_make(CANON_ISIZE_MIN, CANON_ISIZE_MAX, CANON_ISIZE_MAX);
    result__Bool_Error res = vec_int_extend_from_range(&v, r);
    EXPECT(!res.is_ok);
    EXPECT(v.len == 0u);
    EXPECT(buf[0] == 42);
}

/* the ordinary path still works */
static void test_extend_from_range_basic(void)
{
    int buf[8] = { 0 };
    vec_int v = vec_int_init(buf, 8);
    EXPECT(vec_int_push(&v, 7).is_ok);
    result__Bool_Error res = vec_int_extend_from_range(&v, range_make(0, 10, 3));
    EXPECT(res.is_ok);
    EXPECT(v.len == 5u);               /* 7, 0, 3, 6, 9 */
    EXPECT(buf[0] == 7 && buf[1] == 0 && buf[4] == 9);
    res = vec_int_extend_from_range(&v, range_make(0, 4, 1));
    EXPECT(!res.is_ok);                /* 5 + 4 > 8: rejected, untouched */
    EXPECT(v.len == 5u);
    res = vec_int_extend_from_range(&v, range_make(1, 4, 1));
    EXPECT(res.is_ok && result__Bool_Error_unwrap(res));
    EXPECT(v.len == 8u && buf[5] == 1 && buf[7] == 3);     /* the last place too */
    res = vec_int_extend_from_range(&v, range_make(0, 1, 1));
    EXPECT(!res.is_ok && result__Bool_Error_unwrap_err(res) == ERR_CAPACITY_EXCEEDED);
    res = vec_int_extend_from_range(&v, range_make(0, 0, 1));
    EXPECT(res.is_ok && v.len == 8u);  /* nothing fits a full one */
}

/* No vector, and one without a buffer: both are the caller's mistake. */
static void test_extend_from_range_no_vector(void)
{
    vec_int none = { .items = NULL, .len = 0, .capacity = 0 };
    result__Bool_Error res = vec_int_extend_from_range(NULL, range_make(0, 1, 1));
    EXPECT(!res.is_ok && result__Bool_Error_unwrap_err(res) == ERR_INVALID_ARG);
    res = vec_int_extend_from_range(&none, range_make(0, 0, 1));
    EXPECT(!res.is_ok && result__Bool_Error_unwrap_err(res) == ERR_INVALID_ARG);
}

/* ── VERIFY-041 F1: a value the element type cannot hold ───────────────────
 * Before: converted silently, Ok returned. Now: ERR_OUT_OF_RANGE, len and
 * the elements below it unchanged. At int, a value int cannot hold exists
 * only where isize is wider than int: not on -m32 builds, where these
 * ranges' bounds would themselves overflow (CI #1383's 32-bit jobs). int
 * is 32 bits on every target the CI builds. <limits.h> was Canon-C's own
 * core/primitives/limits.h on this include path until VERIFY-140 split it
 * into types.h, sizes.h and ptr.h; so int's bounds are computed. */
static void test_extend_from_range_value_beyond_int_f1(void)
{
#if CANON_ISIZE_MAX > 0x7FFFFFFF
    const isize imax = (isize)(int)(~0u >> 1);
    const isize imin = -imax - 1;
    int buf[8] = { 0 };
    vec_int v = vec_int_init(buf, 8);
    EXPECT(vec_int_push(&v, 7).is_ok);
    /* up past INT_MAX: the third value is INT_MAX + 1 */
    result__Bool_Error res = vec_int_extend_from_range(&v, range_make(imax - 1, imax + 2, 1));
    EXPECT(!res.is_ok && result__Bool_Error_unwrap_err(res) == ERR_OUT_OF_RANGE);
    EXPECT(v.len == 1u && buf[0] == 7);
    /* down past INT_MIN */
    res = vec_int_extend_from_range(&v, range_make(imin + 1, imin - 2, -1));
    EXPECT(!res.is_ok && result__Bool_Error_unwrap_err(res) == ERR_OUT_OF_RANGE);
    EXPECT(v.len == 1u && buf[0] == 7);
    /* the first value already outside */
    res = vec_int_extend_from_range(&v, range_make(imax + 1, imax + 3, 1));
    EXPECT(!res.is_ok && result__Bool_Error_unwrap_err(res) == ERR_OUT_OF_RANGE);
    EXPECT(v.len == 1u);
    /* the boundary values themselves fit */
    res = vec_int_extend_from_range(&v, range_make(imax - 1, imax + 1, 1));
    EXPECT(res.is_ok && v.len == 3u);
    EXPECT((isize)buf[1] == imax - 1 && (isize)buf[2] == imax);
    res = vec_int_extend_from_range(&v, range_make(imin + 1, imin - 1, -1));
    EXPECT(res.is_ok && v.len == 5u);
    EXPECT((isize)buf[3] == imin + 1 && (isize)buf[4] == imin);
#endif
}

/* VERIFY-041 F1 at u8, on every target: past 255, below 0, and the top
 * values themselves. */
static void test_extend_from_range_beyond_u8_f1(void)
{
    u8 b8[4] = { 0 };
    vec_u8 w = { .items = b8, .len = 0, .capacity = 4 };
    result__Bool_Error res = vec_u8_extend_from_range(&w, range_make(254, 257, 1));
    EXPECT(!res.is_ok && result__Bool_Error_unwrap_err(res) == ERR_OUT_OF_RANGE);
    EXPECT(w.len == 0u);
    res = vec_u8_extend_from_range(&w, range_make(-1, 1, 1));
    EXPECT(!res.is_ok && result__Bool_Error_unwrap_err(res) == ERR_OUT_OF_RANGE);
    EXPECT(w.len == 0u);
    res = vec_u8_extend_from_range(&w, range_make(253, 256, 1));
    EXPECT(res.is_ok && w.len == 3u);
    EXPECT(b8[0] == 253u && b8[1] == 254u && b8[2] == 255u);
}

/* VERIFY-041 F1 at u64: a negative value is rejected; an ordinary range is
 * appended. */
static void test_extend_from_range_negative_into_u64_f1(void)
{
    u64 ub[4] = { 0 };
    vec_u64 u = { .items = ub, .len = 0, .capacity = 4 };
    result__Bool_Error res = vec_u64_extend_from_range(&u, range_make(-1, 2, 1));
    EXPECT(!res.is_ok && result__Bool_Error_unwrap_err(res) == ERR_OUT_OF_RANGE);
    EXPECT(u.len == 0u);
    res = vec_u64_extend_from_range(&u, range_make(0, 3, 1));
    EXPECT(res.is_ok && u.len == 3u);
    EXPECT(ub[0] == 0u && ub[1] == 1u && ub[2] == 2u);
}

/* ── VERIFY-041 F2: step ISIZE_MIN reached range_len's negation ────────────
 * A range built by hand (the struct is public), or by range_make in a build
 * without require_msg. Now rejected before range_len. Step 0, also outside
 * range_wf, is defined and stays Ok with nothing appended. */
static void test_extend_from_range_malformed_step_f2(void)
{
    int buf[4] = { 0 };
    vec_int v = vec_int_init(buf, 4);
    range bad = { 0, -10, CANON_ISIZE_MIN };
    result__Bool_Error res = vec_int_extend_from_range(&v, bad);
    EXPECT(!res.is_ok && result__Bool_Error_unwrap_err(res) == ERR_INVALID_ARG);
    EXPECT(v.len == 0u);
    range zero = { 0, 10, 0 };
    res = vec_int_extend_from_range(&v, zero);
    EXPECT(res.is_ok && v.len == 0u);
}

static void vec_suppress_unused_option_fns(void)
{
    (void)option_int_get;
    (void)option_int_unwrap_or;
    (void)option_int_expect;
    (void)option_int_map;
    (void)option_int_and_then;
    (void)option_int_or_else;
    (void)option_int_filter;
    (void)option_int_combine_with;
    (void)option_int_replace;
    (void)option_int_take;
    (void)option_int_eq;

    /* int vec functions only exercised via the Point path in test_struct_all_functions */
    (void)vec_int_arena_alloc;
    (void)vec_int_get_unchecked;
    (void)vec_int_at;
    (void)vec_int_push_unchecked;

    /* Point arena_alloc — no Arena available in test context */
    (void)vec_Point_arena_alloc;

    (void)option_Point_get;
    (void)option_Point_unwrap_or;
    (void)option_Point_expect;
    (void)option_Point_map;
    (void)option_Point_and_then;
    (void)option_Point_or_else;
    (void)option_Point_filter;
    (void)option_Point_combine_with;
    (void)option_Point_replace;
    (void)option_Point_take;
    (void)option_Point_eq;

    /* Lifetime helpers — exercised under CANON_LIFETIME_DEBUG only.
     * Reference them unconditionally so release builds don't warn
     * about unused inlines either. */
    (void)vec_int_lifetime_open_;
    (void)vec_int_lifetime_close_;
    (void)vec_u64_lifetime_open_;
    (void)vec_u64_lifetime_close_;
    (void)vec_u8_lifetime_open_;
    (void)vec_u8_lifetime_close_;
    (void)vec_Point_lifetime_open_;
    (void)vec_Point_lifetime_close_;
}

/* ── Unit test entry point ───────────────────────────────────────────────── */

/* A wrong use of each function that asks, by its message. */
static void test_contracts_fire(void)
{
    static int           buf[2];      /* the vector has one of them */
    static vec_int       v;
    static vec_int       none;
    static vec_int_slice s;
    #define NO_VEC FIRES_NULL(vec_int*)
    EXPECT_FIRES((void)vec_int_init(FIRES_NULL(int*), 1u),    "vec_int_init: buffer cannot be NULL when capacity > 0");
    none = vec_int_init(NULL, 0u);
    v    = vec_int_init(buf, 1u);
    s    = vec_int_slice_init(&v, 0u, 0u);
    EXPECT_ENSURES((void)vec_int_get_unchecked(NO_VEC, 0u),   "vec_int_get_unchecked: v cannot be NULL");
    EXPECT_ENSURES((void)vec_int_get_unchecked(&none, 0u),    "vec_int_get_unchecked: v->items cannot be NULL");
    EXPECT_ENSURES((void)vec_int_get_unchecked(&v, 0u),       "vec_int_get_unchecked: index out of bounds");
    EXPECT_ENSURES((void)vec_int_at(NO_VEC, 0u),              "vec_int_at: v cannot be NULL");
    EXPECT_ENSURES((void)vec_int_at(&v, 0u),                  "vec_int_at: index out of bounds");
    EXPECT_ENSURES(vec_int_push_unchecked(NO_VEC, 1),         "vec_int_push_unchecked: v cannot be NULL");
    EXPECT_ENSURES(vec_int_push_unchecked(&none, 1),          "vec_int_push_unchecked: v->items cannot be NULL");
    vec_int_push_unchecked(&v, 7);
    EXPECT_ENSURES(vec_int_push_unchecked(&v, 1),             "vec_int_push_unchecked: vector is full");
    EXPECT_FIRES(vec_int_swap(NO_VEC, &v),                    "vec_int_swap: a cannot be NULL");
    EXPECT_FIRES(vec_int_swap(&v, NO_VEC),                    "vec_int_swap: b cannot be NULL");
    EXPECT_ENSURES((void)vec_int_slice_get(FIRES_NULL(vec_int_slice*), 0u), "vec_int_slice_get: s cannot be NULL");
    EXPECT_ENSURES((void)vec_int_slice_get(&s, 0u),           "vec_int_slice_get: index out of bounds");
    EXPECT(vec_int_len(&v) == 1u && *vec_int_at(&v, 0u) == 7);
    #undef NO_VEC
}

int main(void)
{
    (void)vec_suppress_unused_option_fns;

    /* VERIFY-028 F5 */
    test_extend_from_range_wide_rejected_f5();
    test_extend_from_range_basic();
    test_extend_from_range_no_vector();
    test_extend_from_range_value_beyond_int_f1();
    test_extend_from_range_beyond_u8_f1();
    test_extend_from_range_negative_into_u64_f1();
    test_extend_from_range_malformed_step_f2();

    /* constructor */
    test_init_sets_state();
    test_init_zero_capacity_keeps_no_buffer();
    test_empty_is_null_state();
    test_alloc_and_free();
    test_alloc_zero_returns_empty();
    test_alloc_one_and_too_many();
    test_init_of_the_most();

    /* null-safe queries */
    test_queries_null_safe();

    /* push */
    test_push_appends_in_order();
    test_push_full_returns_err();
    test_push_null_vec_returns_err();

    /* try_push */
    test_try_push_returns_bool();

    /* pop */
    test_pop_removes_last();
    test_pop_empty_returns_err();
    test_pop_null_returns_err();
    test_pop_null_out_returns_err();

    /* pop_option */
    test_pop_option_some();
    test_pop_option_none_on_empty();

    /* get / get_option */
    test_get_reads_element();
    test_get_option_some_and_none();

    /* set */
    test_set_overwrites_element();

    /* first / last / data */
    test_first_last_data();

    /* insert */
    test_insert_shifts_right();
    test_insert_at_end_appends();
    test_insert_out_of_range_returns_err();
    test_insert_full_returns_err();

    /* remove */
    test_remove_shifts_left();
    test_remove_last_element();
    test_remove_out_of_range_returns_err();
    test_remove_each();
    test_remove_empty_returns_err();

    /* remove_option */
    test_remove_option_some();
    test_remove_option_none_out_of_range();

    /* append_array / extend */
    test_append_array_copies_elements();
    test_append_array_capacity_exceeded();
    test_what_lies_behind_stays();
    test_no_vector_is_an_invalid_argument();
    test_arena_alloc();
    test_extend_is_alias_for_append_array();

    /* fill */
    test_fill_repeats_value();
    test_fill_truncates_at_capacity();

    /* clear */
    test_clear_resets_len();
    test_clear_allows_reuse();
    test_clear_null_safe();

    /* swap */
    test_swap_exchanges_vecs();

    /* invariant */
    test_len_remaining_invariant();

    /* iterator */
    test_iter_visits_all_elements();
    test_iter_empty_vec();

    /* slice */
    test_slice_init_sub_range();
    test_slice_invalid_range_returns_empty();
    test_slice_full_vec();

    /* struct type — covers all generated Point functions */
    test_struct_all_functions();

#ifdef CANON_LIFETIME_DEBUG
    test_lifetime_init_opens_token();
    test_lifetime_empty_opens_token();
    test_lifetime_alloc_opens_token();
    test_lifetime_arena_alloc_opens_token();
    test_lifetime_free_closes_token();
    test_lifetime_swap_exchanges_tokens();
    test_lifetime_in_place_mutations_preserve_id();
#endif
    test_contracts_fire();

    if (g_failed == 0) {
        printf("OK  vec_test  (all assertions passed)\n");
        return 0;
    }
    fprintf(stderr, "FAILED  vec_test  (%d assertion(s) failed)\n", g_failed);
    return 1;
}

#else /* CANON_FUZZING */

/* ── Fuzz entry point ────────────────────────────────────────────────────── */

/*
 * Suppress unused functions in the fuzz build.
 * Only push, pop, insert, remove, clear are exercised in the fuzz path.
 */
static void vec_fuzz_suppress_unused(void)
{
    /* VERIFY-028 F5 tests are unit-only; the fuzz build never calls it */
    (void)vec_int_extend_from_range;
    (void)vec_u64_extend_from_range;
    (void)vec_u8_extend_from_range;

    /* int option API */
    (void)option_int_is_some;
    (void)option_int_is_none;
    (void)option_int_get;
    (void)option_int_unwrap;
    (void)option_int_unwrap_or;
    (void)option_int_expect;
    (void)option_int_map;
    (void)option_int_and_then;
    (void)option_int_or_else;
    (void)option_int_filter;
    (void)option_int_combine_with;
    (void)option_int_replace;
    (void)option_int_take;
    (void)option_int_eq;

    /* int vec functions not used in fuzz path */
    (void)vec_int_empty;
    (void)vec_int_alloc;
    (void)vec_int_arena_alloc;
    (void)vec_int_free;
    (void)vec_int_capacity;
    (void)vec_int_get_option;
    (void)vec_int_get_unchecked;
    (void)vec_int_at;
    (void)vec_int_set;
    (void)vec_int_first;
    (void)vec_int_last;
    (void)vec_int_data;
    (void)vec_int_try_push;
    (void)vec_int_push_unchecked;
    (void)vec_int_pop_option;
    (void)vec_int_remove_option;
    (void)vec_int_append_array;
    (void)vec_int_extend;
    (void)vec_int_fill;
    (void)vec_int_swap;
    (void)vec_int_iter_init;
    (void)vec_int_iter_next;
    (void)vec_int_slice_init;
    (void)vec_int_slice_get;
    (void)vec_int_lifetime_open_;
    (void)vec_int_lifetime_close_;
    (void)vec_u64_lifetime_open_;
    (void)vec_u64_lifetime_close_;
    (void)vec_u8_lifetime_open_;
    (void)vec_u8_lifetime_close_;

    /* Point type — not fuzzed at all */
    (void)point_eq;
    (void)option_Point_some;
    (void)option_Point_none;
    (void)option_Point_is_some;
    (void)option_Point_is_none;
    (void)option_Point_get;
    (void)option_Point_unwrap;
    (void)option_Point_unwrap_or;
    (void)option_Point_expect;
    (void)option_Point_map;
    (void)option_Point_and_then;
    (void)option_Point_or_else;
    (void)option_Point_filter;
    (void)option_Point_combine_with;
    (void)option_Point_replace;
    (void)option_Point_take;
    (void)option_Point_eq;
    (void)vec_Point_init;
    (void)vec_Point_empty;
    (void)vec_Point_alloc;
    (void)vec_Point_arena_alloc;
    (void)vec_Point_free;
    (void)vec_Point_len;
    (void)vec_Point_capacity;
    (void)vec_Point_remaining;
    (void)vec_Point_is_empty;
    (void)vec_Point_is_full;
    (void)vec_Point_get;
    (void)vec_Point_get_option;
    (void)vec_Point_get_unchecked;
    (void)vec_Point_at;
    (void)vec_Point_set;
    (void)vec_Point_first;
    (void)vec_Point_last;
    (void)vec_Point_data;
    (void)vec_Point_push;
    (void)vec_Point_try_push;
    (void)vec_Point_push_unchecked;
    (void)vec_Point_pop;
    (void)vec_Point_pop_option;
    (void)vec_Point_clear;
    (void)vec_Point_insert;
    (void)vec_Point_remove;
    (void)vec_Point_remove_option;
    (void)vec_Point_append_array;
    (void)vec_Point_extend;
    (void)vec_Point_fill;
    (void)vec_Point_swap;
    (void)vec_Point_iter_init;
    (void)vec_Point_iter_next;
    (void)vec_Point_slice_init;
    (void)vec_Point_slice_get;
    (void)vec_Point_lifetime_open_;
    (void)vec_Point_lifetime_close_;
}

/*
 * Input layout (consumed in order, excess ignored):
 *   [0]    capacity selector — maps to 1, 2, 4, or 8
 *   [1..N] operation stream — each byte:
 *            high nibble: operation index (0-6)
 *            low  nibble: element value (0-15)
 *
 * Operations:
 *   0 — push(value)
 *   1 — pop
 *   2 — insert(index=value%len, value) — only when non-empty
 *   3 — remove(index=value%len)        — only when non-empty
 *   4 — get(index=value%len)           — only when non-empty
 *   5 — set(index=value%len, value+1)  — only when non-empty
 *   6 — clear
 *
 * Invariants checked after every operation:
 *   - len + remaining == capacity (always)
 *   - is_empty iff len == 0
 *   - is_full  iff len == capacity
 *   - push when full must fail
 *   - pop/remove on empty must fail
 *   - get/set within bounds must succeed
 *   - LIFO order: values pushed are popped in reverse order
 */

int LLVMFuzzerTestOneInput(const u8 *data, usize size)
{
    static const usize cap_table[4] = {1, 2, 4, 8};
    int backing[8];
    vec_int v;

    (void)vec_fuzz_suppress_unused;

    if (size < 2) return 0;

    usize cap = cap_table[data[0] % 4u];
    v = vec_int_init(backing, cap);

    /* LIFO reference stack to verify push/pop ordering */
    int  ref[8];
    usize ref_top = 0; /* number of elements in ref */

    for (usize i = 1; i < size; i++) {
        u8  byte = data[i];
        u8  op   = (u8)(byte >> 4u) % 7u;
        int val  = (int)(byte & 0x0Fu);

        #define CHECK_INVARIANTS()                                            \
            do {                                                              \
                usize len = vec_int_len(&v);                            \
                usize rem = vec_int_remaining(&v);                      \
                if (len + rem != cap)                   __builtin_trap();     \
                if (vec_int_is_empty(&v) != (len == 0))                \
                                                        __builtin_trap();     \
                if (vec_int_is_full(&v)  != (len == cap))              \
                                                        __builtin_trap();     \
            } while (0)

        switch (op) {
            case 0: { /* push */
                usize before = vec_int_len(&v);
                result__Bool_Error r = vec_int_push(&v, val);
                if (before >= cap) {
                    if (result__Bool_Error_is_ok(r))    __builtin_trap();
                } else {
                    if (!result__Bool_Error_is_ok(r))   __builtin_trap();
                    if (ref_top < cap) ref[ref_top++] = val;
                }
                break;
            }
            case 1: { /* pop */
                int out = 0;
                result__Bool_Error r = vec_int_pop(&v, &out);
                if (result__Bool_Error_is_ok(r)) {
                    if (vec_int_is_empty(&v) &&
                        vec_int_len(&v) != 0)     __builtin_trap();
                    /* verify LIFO ordering against ref */
                    if (ref_top > 0) {
                        ref_top--;
                        if (out != ref[ref_top])        __builtin_trap();
                    }
                } else {
                    if (vec_int_len(&v) != 0)     __builtin_trap();
                }
                break;
            }
            case 2: { /* insert at position */
                usize len = vec_int_len(&v);
                if (len == 0) break;
                usize idx = (usize)val % (len + 1);
                result__Bool_Error r = vec_int_insert(&v, idx, val);
                if (len >= cap) {
                    if (result__Bool_Error_is_ok(r))    __builtin_trap();
                } else {
                    if (!result__Bool_Error_is_ok(r))   __builtin_trap();
                }
                /* ref is now stale — any insert breaks LIFO ordering */
                ref_top = 0;
                break;
            }
            case 3: { /* remove */
                usize len = vec_int_len(&v);
                if (len == 0) break;
                usize idx = (usize)val % len;
                int out = 0;
                result__Bool_Error r = vec_int_remove(&v, idx, &out);
                if (!result__Bool_Error_is_ok(r))       __builtin_trap();
                ref_top = 0; /* stale after remove */
                break;
            }
            case 4: { /* get */
                usize len = vec_int_len(&v);
                if (len == 0) break;
                usize idx = (usize)val % len;
                int out = 0;
                if (!vec_int_get(&v, idx, &out))  __builtin_trap();
                /* get must not mutate len */
                if (vec_int_len(&v) != len)       __builtin_trap();
                break;
            }
            case 5: { /* set */
                usize len = vec_int_len(&v);
                if (len == 0) break;
                usize idx = (usize)val % len;
                if (!vec_int_set(&v, idx, val + 1)) __builtin_trap();
                if (vec_int_len(&v) != len)         __builtin_trap();
                ref_top = 0; /* set changed a value, ref is stale */
                break;
            }
            case 6: { /* clear */
                vec_int_clear(&v);
                if (!vec_int_is_empty(&v))        __builtin_trap();
                if (vec_int_len(&v) != 0)         __builtin_trap();
                ref_top = 0;
                break;
            }
            default:
                break;
        }

        CHECK_INVARIANTS();
        #undef CHECK_INVARIANTS
    }

    return 0;
}

#endif /* CANON_FUZZING */
