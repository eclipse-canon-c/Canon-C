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
 * @file deque_test.c
 * @brief Tests for data/deque/deque.h — bounded double-ended queue (ring buffer)
 *
 * Covers:
 *   - DEFINE_DEQUE instantiation for primitive and struct types
 *   - Constructor: init(), empty()
 *   - Queries: len(), capacity(), remaining(), is_empty(), is_full()
 *   - Push: push_front(), push_back() — success and ERR_CAPACITY_EXCEEDED
 *   - Push: try_push_front(), try_push_back() — bool variants
 *   - Push: push_front_unchecked(), push_back_unchecked() — unchecked variants
 *   - Pop:  pop_front(), pop_back()  — success and ERR_EMPTY
 *   - Pop option: pop_front_option(), pop_back_option()
 *   - Peek: peek_front(), peek_back() — non-mutating
 *   - Peek option: peek_front_option(), peek_back_option()
 *   - Misc: clear(), swap()
 *   - Ring buffer wrap-around correctness (head/tail modulo arithmetic)
 *   - NULL-guard paths: ERR_INVALID_ARG on NULL deque or NULL out-param
 *   - Sliding window pattern
 *   - CANON_LIFETIME_DEBUG: open on init/empty, swap exchanges tokens,
 *     in-place mutations preserve id. No close test — deque has no destructor.
 *
 * Fuzz entry point (CANON_FUZZING):
 *   - Feeds random bytes interpreted as a sequence of push/pop/peek operations
 *   - Verifies ring buffer invariants hold under arbitrary inputs:
 *     no crash, size always in [0, capacity], len + remaining == capacity,
 *     is_empty/is_full consistency, FIFO order preserved
 */

#define CANON_CONTRACT_IMPL
#include "semantics/option/option.h"
#include "data/deque/deque.h"

#include <stdio.h>
#include <string.h>

#include "test/support/fires.h"

/* ── Type instantiations ─────────────────────────────────────────────────── */

/* Option must be instantiated before DEFINE_DEQUE */
CANON_OPTION(int)
DEFINE_DEQUE(static inline, int)

/* Second instantiation — struct type, exercises all generated code paths */
typedef struct { int x; int y; } Point;
CANON_OPTION(Point)
DEFINE_DEQUE(static inline, Point)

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
 * if ptr is NULL. Prevents nullPointerRedundantCheck false positives that
 * arise when EXPECT(p != NULL) is followed by a dereference of p. */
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
    deque_int d;
    deque_int_init(&d, buf, 8);

    EXPECT(deque_int_len(&d)       == 0);
    EXPECT(deque_int_capacity(&d)  == 8);
    EXPECT(deque_int_remaining(&d) == 8);
    EXPECT(deque_int_is_empty(&d));
    EXPECT(!deque_int_is_full(&d));
}

/* ── Constructor: empty() ────────────────────────────────────────────────── */

static void test_empty_is_null_state(void)
{
    deque_int d = deque_int_empty();

    /* NULL-safe queries return safe defaults */
    EXPECT(deque_int_len(&d)       == 0);
    EXPECT(deque_int_capacity(&d)  == 0);
    EXPECT(deque_int_remaining(&d) == 0);
    EXPECT(deque_int_is_empty(&d));
    EXPECT(deque_int_is_full(&d));  /* NULL guard: is_full returns true on NULL */
    EXPECT(d.head == 0 && d.tail == 0);
}

/* ── NULL-safe queries ───────────────────────────────────────────────────── */

static void test_queries_null_safe(void)
{
    EXPECT(deque_int_len(NULL)       == 0);
    EXPECT(deque_int_capacity(NULL)  == 0);
    EXPECT(deque_int_remaining(NULL) == 0);
    EXPECT(deque_int_is_empty(NULL));
    EXPECT(deque_int_is_full(NULL));
}

/* ── push_back + pop_front (FIFO order) ──────────────────────────────────── */

static void test_push_back_pop_front_fifo(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    result__Bool_Error r;

    r = deque_int_push_back(&d, 1);
    EXPECT(result__Bool_Error_is_ok(r));
    r = deque_int_push_back(&d, 2);
    EXPECT(result__Bool_Error_is_ok(r));
    r = deque_int_push_back(&d, 3);
    EXPECT(result__Bool_Error_is_ok(r));

    EXPECT(deque_int_len(&d) == 3);

    int out = 0;
    r = deque_int_pop_front(&d, &out);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(out == 1);

    r = deque_int_pop_front(&d, &out);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(out == 2);

    r = deque_int_pop_front(&d, &out);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(out == 3);

    EXPECT(deque_int_is_empty(&d));
}

/* ── push_front + pop_back (reverse FIFO order) ──────────────────────────── */

static void test_push_front_pop_back(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    deque_int_push_front(&d, 10);
    deque_int_push_front(&d, 20);
    deque_int_push_front(&d, 30);

    /* deque front-to-back: 30, 20, 10 */

    int out = 0;
    deque_int_pop_back(&d, &out);
    EXPECT(out == 10);

    deque_int_pop_back(&d, &out);
    EXPECT(out == 20);

    deque_int_pop_back(&d, &out);
    EXPECT(out == 30);

    EXPECT(deque_int_is_empty(&d));
}

/* ── push_front + pop_front (LIFO / stack order) ─────────────────────────── */

static void test_push_front_pop_front_lifo(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    deque_int_push_front(&d, 1);
    deque_int_push_front(&d, 2);
    deque_int_push_front(&d, 3);

    int out = 0;
    deque_int_pop_front(&d, &out);
    EXPECT(out == 3);

    deque_int_pop_front(&d, &out);
    EXPECT(out == 2);

    deque_int_pop_front(&d, &out);
    EXPECT(out == 1);
}

/* ── capacity exceeded ───────────────────────────────────────────────────── */

static void test_push_back_full_returns_err(void)
{
    int buf[2];
    deque_int d;
    deque_int_init(&d, buf, 2);

    deque_int_push_back(&d, 1);
    deque_int_push_back(&d, 2);

    EXPECT(deque_int_is_full(&d));

    result__Bool_Error r = deque_int_push_back(&d, 3);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_CAPACITY_EXCEEDED);

    /* deque is unchanged */
    EXPECT(deque_int_len(&d) == 2);
}

static void test_push_front_full_returns_err(void)
{
    int buf[2];
    deque_int d;
    deque_int_init(&d, buf, 2);

    deque_int_push_front(&d, 1);
    deque_int_push_front(&d, 2);

    result__Bool_Error r = deque_int_push_front(&d, 3);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_CAPACITY_EXCEEDED);
}

/* ── try_push_back / try_push_front ──────────────────────────────────────── */

static void test_try_push_back_success(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    EXPECT(deque_int_try_push_back(&d, 1));
    EXPECT(deque_int_try_push_back(&d, 2));
    EXPECT(deque_int_try_push_back(&d, 3));

    EXPECT(deque_int_len(&d) == 3);

    int out = 0;
    deque_int_pop_front(&d, &out); EXPECT(out == 1);
    deque_int_pop_front(&d, &out); EXPECT(out == 2);
    deque_int_pop_front(&d, &out); EXPECT(out == 3);
}

static void test_try_push_back_full_returns_false(void)
{
    int buf[2];
    deque_int d;
    deque_int_init(&d, buf, 2);

    EXPECT(deque_int_try_push_back(&d, 1));
    EXPECT(deque_int_try_push_back(&d, 2));
    EXPECT(!deque_int_try_push_back(&d, 3));

    EXPECT(deque_int_len(&d) == 2);
}

static void test_try_push_front_success(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    EXPECT(deque_int_try_push_front(&d, 10));
    EXPECT(deque_int_try_push_front(&d, 20));

    /* front-to-back: 20, 10 */
    int out = 0;
    deque_int_pop_front(&d, &out); EXPECT(out == 20);
    deque_int_pop_front(&d, &out); EXPECT(out == 10);
}

static void test_try_push_front_full_returns_false(void)
{
    int buf[2];
    deque_int d;
    deque_int_init(&d, buf, 2);

    EXPECT(deque_int_try_push_front(&d, 1));
    EXPECT(deque_int_try_push_front(&d, 2));
    EXPECT(!deque_int_try_push_front(&d, 3));

    EXPECT(deque_int_len(&d) == 2);
}

static void test_try_push_null_returns_false(void)
{
    EXPECT(!deque_int_try_push_back(NULL, 1));
    EXPECT(!deque_int_try_push_front(NULL, 1));
}

/* ── push_back_unchecked / push_front_unchecked ──────────────────────────── */

static void test_push_back_unchecked_success(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    deque_int_push_back_unchecked(&d, 10);
    deque_int_push_back_unchecked(&d, 20);
    deque_int_push_back_unchecked(&d, 30);

    EXPECT(deque_int_len(&d) == 3);

    int out = 0;
    deque_int_pop_front(&d, &out); EXPECT(out == 10);
    deque_int_pop_front(&d, &out); EXPECT(out == 20);
    deque_int_pop_front(&d, &out); EXPECT(out == 30);
}

static void test_push_front_unchecked_success(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    deque_int_push_front_unchecked(&d, 10);
    deque_int_push_front_unchecked(&d, 20);
    deque_int_push_front_unchecked(&d, 30);

    /* front-to-back: 30, 20, 10 */
    EXPECT(deque_int_len(&d) == 3);

    int out = 0;
    deque_int_pop_front(&d, &out); EXPECT(out == 30);
    deque_int_pop_front(&d, &out); EXPECT(out == 20);
    deque_int_pop_front(&d, &out); EXPECT(out == 10);
}

static void test_push_unchecked_wraparound(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    /* Fill and drain to move head/tail forward */
    deque_int_push_back_unchecked(&d, 1);
    deque_int_push_back_unchecked(&d, 2);
    int out = 0;
    deque_int_pop_front(&d, &out);
    deque_int_pop_front(&d, &out);

    /* Now push_back_unchecked should wrap around correctly */
    deque_int_push_back_unchecked(&d, 3);
    deque_int_push_back_unchecked(&d, 4);
    deque_int_push_back_unchecked(&d, 5);
    deque_int_push_back_unchecked(&d, 6);

    EXPECT(deque_int_is_full(&d));

    deque_int_pop_front(&d, &out); EXPECT(out == 3);
    deque_int_pop_front(&d, &out); EXPECT(out == 4);
    deque_int_pop_front(&d, &out); EXPECT(out == 5);
    deque_int_pop_front(&d, &out); EXPECT(out == 6);
}

/* ── pop on empty ────────────────────────────────────────────────────────── */

static void test_pop_front_empty_returns_err(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    int out = 0;
    result__Bool_Error r = deque_int_pop_front(&d, &out);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_EMPTY);
}

static void test_pop_back_empty_returns_err(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    int out = 0;
    result__Bool_Error r = deque_int_pop_back(&d, &out);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_EMPTY);
}

/* ── NULL guard on push/pop ──────────────────────────────────────────────── */

static void test_push_null_deque_returns_err(void)
{
    result__Bool_Error r;

    r = deque_int_push_back(NULL, 1);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);

    r = deque_int_push_front(NULL, 1);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

static void test_pop_null_deque_returns_err(void)
{
    int out = 0;
    result__Bool_Error r;

    r = deque_int_pop_front(NULL, &out);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);

    r = deque_int_pop_back(NULL, &out);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

static void test_pop_null_out_returns_err(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);
    deque_int_push_back(&d, 1);

    result__Bool_Error r;

    r = deque_int_pop_front(&d, NULL);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);

    r = deque_int_pop_back(&d, NULL);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

/* ── peek_front / peek_back ──────────────────────────────────────────────── */

static void test_peek_front_does_not_remove(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    deque_int_push_back(&d, 10);
    deque_int_push_back(&d, 20);

    int out = 0;
    bool ok = deque_int_peek_front(&d, &out);
    EXPECT(ok);
    EXPECT(out == 10);
    EXPECT(deque_int_len(&d) == 2); /* unchanged */

    ok = deque_int_peek_front(&d, &out);
    EXPECT(ok);
    EXPECT(out == 10); /* same value again */
}

static void test_peek_back_does_not_remove(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    deque_int_push_back(&d, 10);
    deque_int_push_back(&d, 20);

    int out = 0;
    bool ok = deque_int_peek_back(&d, &out);
    EXPECT(ok);
    EXPECT(out == 20);
    EXPECT(deque_int_len(&d) == 2); /* unchanged */
}

static void test_peek_front_empty_returns_false(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    int out = 99;
    bool ok = deque_int_peek_front(&d, &out);
    EXPECT(!ok);
    EXPECT(out == 99); /* unchanged */
}

static void test_peek_back_empty_returns_false(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    int out = 99;
    bool ok = deque_int_peek_back(&d, &out);
    EXPECT(!ok);
    EXPECT(out == 99); /* unchanged */
}

/* ── Option variants: pop ────────────────────────────────────────────────── */

static void test_pop_front_option_some(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);
    deque_int_push_back(&d, 7);

    option_int o = deque_int_pop_front_option(&d);
    EXPECT(option_int_is_some(o));
    EXPECT(option_int_unwrap(o) == 7);
    EXPECT(deque_int_is_empty(&d));
}

static void test_pop_front_option_none_on_empty(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    option_int o = deque_int_pop_front_option(&d);
    EXPECT(option_int_is_none(o));
}

static void test_pop_back_option_some(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);
    deque_int_push_back(&d, 1);
    deque_int_push_back(&d, 2);

    option_int o = deque_int_pop_back_option(&d);
    EXPECT(option_int_is_some(o));
    EXPECT(option_int_unwrap(o) == 2);
    EXPECT(deque_int_len(&d) == 1);
}

static void test_pop_back_option_none_on_empty(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    option_int o = deque_int_pop_back_option(&d);
    EXPECT(option_int_is_none(o));
}

/* ── Option variants: peek ───────────────────────────────────────────────── */

static void test_peek_front_option_some(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);
    deque_int_push_back(&d, 42);

    option_int o = deque_int_peek_front_option(&d);
    EXPECT(option_int_is_some(o));
    EXPECT(option_int_unwrap(o) == 42);
    EXPECT(deque_int_len(&d) == 1); /* unchanged */
}

static void test_peek_front_option_none_on_empty(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    option_int o = deque_int_peek_front_option(&d);
    EXPECT(option_int_is_none(o));
}

static void test_peek_back_option_some(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);
    deque_int_push_back(&d, 1);
    deque_int_push_back(&d, 99);

    option_int o = deque_int_peek_back_option(&d);
    EXPECT(option_int_is_some(o));
    EXPECT(option_int_unwrap(o) == 99);
    EXPECT(deque_int_len(&d) == 2); /* unchanged */
}

static void test_peek_back_option_none_on_empty(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    option_int o = deque_int_peek_back_option(&d);
    EXPECT(option_int_is_none(o));
}

/* ── clear() ─────────────────────────────────────────────────────────────── */

static void test_clear_resets_state(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    deque_int_push_back(&d, 1);
    deque_int_push_back(&d, 2);
    deque_int_push_back(&d, 3);

    deque_int_clear(&d);

    EXPECT(deque_int_len(&d)       == 0);
    EXPECT(deque_int_capacity(&d)  == 4);
    EXPECT(deque_int_remaining(&d) == 4);
    EXPECT(deque_int_is_empty(&d));
    EXPECT(!deque_int_is_full(&d));
}

static void test_clear_allows_reuse(void)
{
    int buf[2];
    deque_int d;
    deque_int_init(&d, buf, 2);

    deque_int_push_back(&d, 10);
    deque_int_push_back(&d, 20);
    deque_int_clear(&d);

    /* After clear, deque is usable at full capacity again */
    result__Bool_Error r;
    r = deque_int_push_back(&d, 30);
    EXPECT(result__Bool_Error_is_ok(r));
    r = deque_int_push_back(&d, 40);
    EXPECT(result__Bool_Error_is_ok(r));

    int out = 0;
    deque_int_pop_front(&d, &out);
    EXPECT(out == 30);
    deque_int_pop_front(&d, &out);
    EXPECT(out == 40);

    /* and so wherever its first item lay, and the first free place */
    for (int moved = 0; moved < 2; moved++) {
        for (int held = 0; held <= 2; held++) {
            for (int i = 0; i < moved; i++) {
                EXPECT(result__Bool_Error_is_ok(deque_int_push_back(&d, 50)));
                EXPECT(result__Bool_Error_is_ok(deque_int_pop_front(&d, &out)));
            }
            for (int i = 0; i < held; i++) {
                EXPECT(result__Bool_Error_is_ok(deque_int_push_back(&d, 60)));
            }
            deque_int_clear(&d);
            EXPECT(result__Bool_Error_is_ok(deque_int_push_back(&d, 70)));
            EXPECT(result__Bool_Error_is_ok(deque_int_push_front(&d, 65)));
            EXPECT(result__Bool_Error_is_ok(deque_int_pop_front(&d, &out)) && (out == 65));
            EXPECT(result__Bool_Error_is_ok(deque_int_pop_front(&d, &out)) && (out == 70));
        }
    }
}

static void test_clear_null_safe(void)
{
    /* Must not crash */
    deque_int_clear(NULL);
}

/* ── swap() ──────────────────────────────────────────────────────────────── */

static void test_swap_exchanges_deques(void)
{
    int bufA[4], bufB[4];
    deque_int a, b;
    deque_int_init(&a, bufA, 4);
    deque_int_init(&b, bufB, 4);

    deque_int_push_back(&a, 1);
    deque_int_push_back(&a, 2);

    deque_int_push_back(&b, 9);

    deque_int_swap(&a, &b);

    EXPECT(deque_int_len(&a) == 1);
    EXPECT(deque_int_len(&b) == 2);

    int out = 0;
    deque_int_pop_front(&a, &out);
    EXPECT(out == 9);

    deque_int_pop_front(&b, &out);
    EXPECT(out == 1);
    deque_int_pop_front(&b, &out);
    EXPECT(out == 2);
}

static void test_swap_self(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);
    deque_int_push_back(&d, 5);

    deque_int_swap(&d, &d);

    EXPECT(deque_int_len(&d) == 1);

    int out = 0;
    deque_int_pop_front(&d, &out);
    EXPECT(out == 5);
}

/* ── Ring buffer wrap-around ─────────────────────────────────────────────── */

static void test_wraparound_push_back_pop_front(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    deque_int_push_back(&d, 1);
    deque_int_push_back(&d, 2);
    deque_int_push_back(&d, 3);
    deque_int_push_back(&d, 4);

    int out = 0;
    deque_int_pop_front(&d, &out); EXPECT(out == 1);
    deque_int_pop_front(&d, &out); EXPECT(out == 2);

    deque_int_push_back(&d, 5);
    deque_int_push_back(&d, 6);

    EXPECT(deque_int_is_full(&d));

    deque_int_pop_front(&d, &out); EXPECT(out == 3);
    deque_int_pop_front(&d, &out); EXPECT(out == 4);
    deque_int_pop_front(&d, &out); EXPECT(out == 5);
    deque_int_pop_front(&d, &out); EXPECT(out == 6);

    EXPECT(deque_int_is_empty(&d));
}

/* The last of a full deque lies at the buffer's end, where the next push goes to
 * its start; and a push that has room, like a pop, says true. */
static void test_the_back_at_the_end(void)
{
    int       buf[3];
    int       out = 0;
    deque_int d;
    deque_int_init(&d, buf, 3);
    EXPECT(result__Bool_Error_unwrap(deque_int_push_back(&d, 1)));
    EXPECT(result__Bool_Error_unwrap(deque_int_push_back(&d, 2)));
    EXPECT(result__Bool_Error_unwrap(deque_int_push_back(&d, 3)));
    EXPECT(deque_int_peek_back(&d, &out) && out == 3);
    EXPECT(result__Bool_Error_unwrap(deque_int_pop_back(&d, &out)) && out == 3);
    EXPECT(result__Bool_Error_unwrap(deque_int_push_front(&d, 0)));
    EXPECT(deque_int_peek_front(&d, &out) && out == 0);
    EXPECT(deque_int_peek_back(&d, &out) && out == 2);
    EXPECT(result__Bool_Error_unwrap(deque_int_pop_front(&d, &out)) && out == 0);
    EXPECT(deque_int_peek_front(&d, &out) && out == 1);
}

static void test_wraparound_push_front_pop_back(void)
{
    int buf[4];
    deque_int d;
    deque_int_init(&d, buf, 4);

    deque_int_push_front(&d, 4);
    deque_int_push_front(&d, 3);
    deque_int_push_front(&d, 2);
    deque_int_push_front(&d, 1);

    int out = 0;
    deque_int_pop_back(&d, &out); EXPECT(out == 4);
    deque_int_pop_back(&d, &out); EXPECT(out == 3);

    deque_int_push_front(&d, 0);
    deque_int_push_front(&d, -1);

    EXPECT(deque_int_is_full(&d));

    deque_int_pop_back(&d, &out); EXPECT(out == 2);
    deque_int_pop_back(&d, &out); EXPECT(out == 1);
    deque_int_pop_back(&d, &out); EXPECT(out == 0);
    deque_int_pop_back(&d, &out); EXPECT(out == -1);

    EXPECT(deque_int_is_empty(&d));
}

/* ── Sliding window pattern ──────────────────────────────────────────────── */

static void test_sliding_window(void)
{
    int buf[3];
    deque_int d;
    deque_int_init(&d, buf, 3);

    int stream[] = {10, 20, 30, 40, 50};
    int n = (int)(sizeof(stream) / sizeof(stream[0]));

    for (int i = 0; i < n; i++) {
        if (deque_int_is_full(&d)) {
            int dropped = 0;
            deque_int_pop_front(&d, &dropped);
        }
        deque_int_push_back(&d, stream[i]);
    }

    EXPECT(deque_int_len(&d) == 3);

    int out = 0;
    deque_int_pop_front(&d, &out); EXPECT(out == 30);
    deque_int_pop_front(&d, &out); EXPECT(out == 40);
    deque_int_pop_front(&d, &out); EXPECT(out == 50);
}

/* ── len + remaining invariant ───────────────────────────────────────────── */

static void test_len_remaining_invariant(void)
{
    int buf[5];
    deque_int d;
    deque_int_init(&d, buf, 5);

    for (int i = 0; i < 5; i++) {
        EXPECT(deque_int_len(&d) + deque_int_remaining(&d)
               == deque_int_capacity(&d));
        deque_int_push_back(&d, i);
    }

    EXPECT(deque_int_len(&d) + deque_int_remaining(&d)
           == deque_int_capacity(&d));

    for (int i = 0; i < 5; i++) {
        int out = 0;
        deque_int_pop_front(&d, &out);
        EXPECT(deque_int_len(&d) + deque_int_remaining(&d)
               == deque_int_capacity(&d));
    }
}

/* ── struct type: Point — exercises all generated code for a second type ─── */

static void test_struct_all_functions(void)
{
    Point buf[4];
    deque_Point d;
    deque_Point_init(&d, buf, 4);

    Point zero = {0, 0};
    Point a    = {1, 2};
    Point b    = {3, 4};
    Point c    = {5, 6};

    deque_Point empty_d = deque_Point_empty();
    EXPECT(deque_Point_len(&empty_d)      == 0);
    EXPECT(deque_Point_capacity(&empty_d) == 0);

    deque_Point_push_back(&d, b);
    deque_Point_push_front(&d, a);
    deque_Point_push_back(&d, c);

    EXPECT(deque_Point_len(&d)       == 3);
    EXPECT(deque_Point_remaining(&d) == 1);
    EXPECT(!deque_Point_is_empty(&d));
    EXPECT(!deque_Point_is_full(&d));

    /* try_push / push_unchecked on Point */
    EXPECT(deque_Point_try_push_back(&d, zero));
    EXPECT(deque_Point_is_full(&d));
    EXPECT(!deque_Point_try_push_front(&d, zero));

    Point pout = zero;
    deque_Point_pop_back(&d, &pout); /* remove the zero we just pushed */

    deque_Point_push_back_unchecked(&d, zero);
    deque_Point_pop_back(&d, &pout); /* remove it again */

    deque_Point_push_front_unchecked(&d, zero);
    deque_Point_pop_front(&d, &pout); /* remove it */

    /* peek_front / peek_back */
    Point peeked = zero;
    EXPECT(deque_Point_peek_front(&d, &peeked));
    EXPECT(point_eq(peeked, a));

    peeked = zero;
    EXPECT(deque_Point_peek_back(&d, &peeked));
    EXPECT(point_eq(peeked, c));

    /* peek options */
    option_Point pfo = deque_Point_peek_front_option(&d);
    EXPECT(option_Point_is_some(pfo));
    EXPECT(point_eq(option_Point_unwrap(pfo), a));

    option_Point pbo = deque_Point_peek_back_option(&d);
    EXPECT(option_Point_is_some(pbo));
    EXPECT(point_eq(option_Point_unwrap(pbo), c));

    /* pop_front / pop_back */
    Point out = zero;
    deque_Point_pop_front(&d, &out);
    EXPECT(point_eq(out, a));

    deque_Point_pop_back(&d, &out);
    EXPECT(point_eq(out, c));

    /* pop options */
    option_Point pfo2 = deque_Point_pop_front_option(&d);
    EXPECT(option_Point_is_some(pfo2));
    EXPECT(point_eq(option_Point_unwrap(pfo2), b));

    EXPECT(deque_Point_is_empty(&d));

    option_Point none_opt = deque_Point_pop_front_option(&d);
    EXPECT(option_Point_is_none(none_opt));

    none_opt = deque_Point_pop_back_option(&d);
    EXPECT(option_Point_is_none(none_opt));

    /* swap */
    Point buf2[4];
    deque_Point d2;
    deque_Point_init(&d2, buf2, 4);
    deque_Point_push_back(&d, a);
    deque_Point_push_back(&d2, b);

    deque_Point_swap(&d, &d2);
    EXPECT(deque_Point_len(&d) == 1);

    out = zero;
    deque_Point_pop_front(&d, &out);
    EXPECT(point_eq(out, b));

    /* clear */
    deque_Point_push_back(&d2, a);
    deque_Point_clear(&d2);
    EXPECT(deque_Point_is_empty(&d2));
}

/* ── CANON_LIFETIME_DEBUG: lifetime token semantics ──────────────────────── *
 *
 * State-level assertions on d.lt. Borrow-side validation (firing
 * require_msg via lifetime_assert_valid) is covered in borrow_test.c.
 *
 * Contract per the file docblock:
 *   - init and empty open the lifetime: lt.open == true, lt.id one that
 *     no owner has had, so successive constructor calls produce
 *     distinct ids even though empty() returns by value.
 *   - Deque has NO destructor — no close test. Lifetime stays open for
 *     the life of the struct. Callers must ensure all borrows die before
 *     the deque does.
 *   - swap exchanges the entire struct including lt — a's new id matches
 *     b's old id (and vice versa).
 *   - Deque has fixed capacity — no relocation, no restamp. All in-place
 *     mutations (push/pop/clear/peek) preserve lt.id and lt.open.
 */

#ifdef CANON_LIFETIME_DEBUG

static void test_lifetime_init_opens_token(void)
{
    int buf[8];
    deque_int d;
    deque_int_init(&d, buf, 8);
    EXPECT(d.lt.open == true);
    EXPECT(d.lt.id != REGION_ID_STATIC);
}

static void test_lifetime_empty_opens_token(void)
{
    deque_int d = deque_int_empty();
    EXPECT(d.lt.open == true);
    EXPECT(d.lt.id != REGION_ID_STATIC);
}

static void test_lifetime_swap_exchanges_tokens(void)
{
    /* The substrate contract: swap exchanges the entire DequeType struct,
     * including the embedded lt field. After swap, &a->lt still points
     * at a's struct but contains b's former lifetime token. A borrow
     * that captured a's old id reads the new id at the same address
     * and mismatches — invalidation by struct-copy, no restamp needed. */
    int bufA[4], bufB[4];
    deque_int a, b;
    deque_int_init(&a, bufA, 4);
    deque_int_init(&b, bufB, 4);

    region_id_t a_id_before = a.lt.id;
    region_id_t b_id_before = b.lt.id;
    EXPECT(a_id_before != b_id_before); /* no id is given twice */

    deque_int_swap(&a, &b);

    EXPECT(a.lt.id == b_id_before);
    EXPECT(b.lt.id == a_id_before);
    EXPECT(a.lt.open == true);  /* both still open — deque has no destructor */
    EXPECT(b.lt.open == true);
}

static void test_lifetime_in_place_mutations_preserve_id(void)
{
    /* Fixed-capacity deque never relocates. Every in-place mutation must
     * preserve lt.id. This test documents that contract — if a future
     * refactor accidentally restamps on any of these ops, this fires. */
    int buf[8];
    deque_int d;
    deque_int_init(&d, buf, 8);
    region_id_t id_before = d.lt.id;

    /* push_back / push_front — no relocation */
    deque_int_push_back(&d, 1);
    EXPECT(d.lt.id == id_before);
    deque_int_push_front(&d, 2);
    EXPECT(d.lt.id == id_before);

    /* try_push variants — same semantics */
    deque_int_try_push_back(&d, 3);
    EXPECT(d.lt.id == id_before);
    deque_int_try_push_front(&d, 4);
    EXPECT(d.lt.id == id_before);

    /* unchecked variants — same semantics */
    deque_int_push_back_unchecked(&d, 5);
    EXPECT(d.lt.id == id_before);
    deque_int_push_front_unchecked(&d, 6);
    EXPECT(d.lt.id == id_before);

    /* pop — shrinks, no relocation */
    int out = 0;
    deque_int_pop_front(&d, &out);
    EXPECT(d.lt.id == id_before);
    deque_int_pop_back(&d, &out);
    EXPECT(d.lt.id == id_before);

    /* peek — non-mutating */
    deque_int_peek_front(&d, &out);
    EXPECT(d.lt.id == id_before);
    deque_int_peek_back(&d, &out);
    EXPECT(d.lt.id == id_before);

    /* clear — resets indices but buffer is unchanged */
    deque_int_clear(&d);
    EXPECT(d.lt.id == id_before);
    EXPECT(d.lt.open == true);
}

#endif /* CANON_LIFETIME_DEBUG */

/* ── Suppress unused option API functions ──────────────────────────────────── */

static void deque_suppress_unused_option_fns(void)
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
    (void)deque_int_lifetime_open_;
    (void)deque_Point_lifetime_open_;
}

/* ── Unit test entry point ───────────────────────────────────────────────── */

/* A wrong use of each function that asks, by its message. */
static void test_contracts_fire(void)
{
    static int       buf[1];
    static deque_int d;
    static deque_int none;
    static int       out;
    #define NO_DEQUE FIRES_NULL(deque_int*)
    EXPECT_FIRES(deque_int_init(NO_DEQUE, buf, 1u),              "deque_int_init: d cannot be NULL");
    EXPECT_FIRES(deque_int_init(&d, FIRES_NULL(int*), 1u),       "deque_int_init: buffer cannot be NULL");
    EXPECT_FIRES(deque_int_init(&d, buf, FIRES_ZERO),            "deque_int_init: capacity must be > 0");
    EXPECT_FIRES(deque_int_init(&d, buf, FIRES_ZERO - 1u),       "deque_int_init: capacity exceeds CANON_DEQUE_MAX_CAPACITY");
    EXPECT_FIRES(deque_int_init(&d, buf, (CANON_DEQUE_MAX_CAPACITY / sizeof(int)) + 1u),
                 "deque_int_init: capacity exceeds CANON_DEQUE_MAX_CAPACITY");
    EXPECT_SILENT(deque_int_init(&d, buf, CANON_DEQUE_MAX_CAPACITY / sizeof(int)));      /* the most */
    EXPECT(deque_int_capacity(&d) == (CANON_DEQUE_MAX_CAPACITY / sizeof(int)));
    none = deque_int_empty();
    deque_int_init(&d, buf, 1u);
    EXPECT(deque_int_try_push_back(&d, 7));
    EXPECT_ENSURES(deque_int_push_front_unchecked(NO_DEQUE, 1),  "deque_int_push_front_unchecked: d cannot be NULL");
    EXPECT_ENSURES(deque_int_push_front_unchecked(&none, 1),     "deque_int_push_front_unchecked: d->buffer cannot be NULL");
    EXPECT_ENSURES(deque_int_push_front_unchecked(&d, 1),        "deque_int_push_front_unchecked: deque is full");
    EXPECT_ENSURES(deque_int_push_back_unchecked(NO_DEQUE, 1),   "deque_int_push_back_unchecked: d cannot be NULL");
    EXPECT_ENSURES(deque_int_push_back_unchecked(&none, 1),      "deque_int_push_back_unchecked: d->buffer cannot be NULL");
    EXPECT_ENSURES(deque_int_push_back_unchecked(&d, 1),         "deque_int_push_back_unchecked: deque is full");
    EXPECT_FIRES((void)deque_int_peek_front(NO_DEQUE, &out),     "deque_int_peek_front: d cannot be NULL");
    EXPECT_FIRES((void)deque_int_peek_front(&d, FIRES_NULL(int*)), "deque_int_peek_front: out cannot be NULL");
    EXPECT_FIRES((void)deque_int_peek_back(NO_DEQUE, &out),      "deque_int_peek_back: d cannot be NULL");
    EXPECT_FIRES((void)deque_int_peek_back(&d, FIRES_NULL(int*)), "deque_int_peek_back: out cannot be NULL");
    EXPECT_FIRES(deque_int_swap(NO_DEQUE, &d),                   "deque_int_swap: a cannot be NULL");
    EXPECT_FIRES(deque_int_swap(&d, NO_DEQUE),                   "deque_int_swap: b cannot be NULL");
    EXPECT(deque_int_len(&d) == 1u && deque_int_pop_back(&d, &out).is_ok && out == 7);
    #undef NO_DEQUE
}

int main(void)
{
    (void)deque_suppress_unused_option_fns;
    /* constructor */
    test_init_sets_state();
    test_empty_is_null_state();

    /* null-safe queries */
    test_queries_null_safe();

    /* push + pop */
    test_push_back_pop_front_fifo();
    test_push_front_pop_back();
    test_push_front_pop_front_lifo();

    /* capacity exceeded */
    test_push_back_full_returns_err();
    test_push_front_full_returns_err();

    /* try_push */
    test_try_push_back_success();
    test_try_push_back_full_returns_false();
    test_try_push_front_success();
    test_try_push_front_full_returns_false();
    test_try_push_null_returns_false();

    /* push_unchecked */
    test_push_back_unchecked_success();
    test_push_front_unchecked_success();
    test_push_unchecked_wraparound();

    /* pop on empty */
    test_pop_front_empty_returns_err();
    test_pop_back_empty_returns_err();

    /* null guards */
    test_push_null_deque_returns_err();
    test_pop_null_deque_returns_err();
    test_pop_null_out_returns_err();

    /* peek */
    test_peek_front_does_not_remove();
    test_peek_back_does_not_remove();
    test_peek_front_empty_returns_false();
    test_peek_back_empty_returns_false();

    /* option: pop */
    test_pop_front_option_some();
    test_pop_front_option_none_on_empty();
    test_pop_back_option_some();
    test_pop_back_option_none_on_empty();

    /* option: peek */
    test_peek_front_option_some();
    test_peek_front_option_none_on_empty();
    test_peek_back_option_some();
    test_peek_back_option_none_on_empty();

    /* clear */
    test_clear_resets_state();
    test_clear_allows_reuse();
    test_clear_null_safe();

    /* swap */
    test_swap_exchanges_deques();
    test_swap_self();

    /* ring buffer wrap-around */
    test_wraparound_push_back_pop_front();
    test_the_back_at_the_end();
    test_wraparound_push_front_pop_back();

    /* sliding window pattern */
    test_sliding_window();

    /* invariant */
    test_len_remaining_invariant();

    /* struct type — covers all generated Point functions */
    test_struct_all_functions();

#ifdef CANON_LIFETIME_DEBUG
    test_lifetime_init_opens_token();
    test_lifetime_empty_opens_token();
    test_lifetime_swap_exchanges_tokens();
    test_lifetime_in_place_mutations_preserve_id();
#endif
    test_contracts_fire();

    if (g_failed == 0) {
        printf("OK  deque_test  (all assertions passed)\n");
        return 0;
    }
    fprintf(stderr, "FAILED  deque_test  (%d assertion(s) failed)\n", g_failed);
    return 1;
}

#else /* CANON_FUZZING */

/* ── Fuzz entry point ────────────────────────────────────────────────────── */

static void deque_fuzz_suppress_unused(void)
{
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

    (void)deque_int_empty;
    (void)deque_int_capacity;
    (void)deque_int_swap;
    (void)deque_int_lifetime_open_;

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
    (void)deque_Point_init;
    (void)deque_Point_empty;
    (void)deque_Point_len;
    (void)deque_Point_capacity;
    (void)deque_Point_remaining;
    (void)deque_Point_is_empty;
    (void)deque_Point_is_full;
    (void)deque_Point_push_back;
    (void)deque_Point_push_front;
    (void)deque_Point_try_push_back;
    (void)deque_Point_try_push_front;
    (void)deque_Point_push_back_unchecked;
    (void)deque_Point_push_front_unchecked;
    (void)deque_Point_pop_front;
    (void)deque_Point_pop_back;
    (void)deque_Point_pop_front_option;
    (void)deque_Point_pop_back_option;
    (void)deque_Point_peek_front;
    (void)deque_Point_peek_back;
    (void)deque_Point_peek_front_option;
    (void)deque_Point_peek_back_option;
    (void)deque_Point_clear;
    (void)deque_Point_swap;
    (void)deque_Point_lifetime_open_;
}

/*
 * Input layout:
 *   [0..1]   capacity selector — maps to 1, 2, 4, or 8
 *   [2..N]   operation stream — each byte selects an operation and value:
 *              high nibble: operation index (0-12)
 *              low  nibble: element value (0-15)
 *
 * Operations:
 *   0  — push_back(value)
 *   1  — push_front(value)
 *   2  — pop_front
 *   3  — pop_back
 *   4  — peek_front
 *   5  — peek_back
 *   6  — pop_front_option
 *   7  — pop_back_option
 *   8  — peek_front_option / peek_back_option
 *   9  — clear
 *   10 — try_push_back(value)
 *   11 — try_push_front(value)
 *   12 — push_back_unchecked / push_front_unchecked (only if not full)
 */

int LLVMFuzzerTestOneInput(const u8 *data, usize size)
{
    static const usize cap_table[4] = {1, 2, 4, 8};
    int backing[8];
    deque_int d;

    (void)deque_fuzz_suppress_unused;

    if (size < 2) return 0;

    usize cap = cap_table[data[0] % 4u];
    deque_int_init(&d, backing, cap);

    int  ref[8];
    usize ref_head = 0;
    usize ref_size = 0;
    bool ref_dirty = false;

    for (usize i = 1; i < size; i++) {
        u8    byte  = data[i];
        u8    op    = (u8)(byte >> 4u) % 13u;
        int   val   = (int)(byte & 0x0Fu);

        #define CHECK_INVARIANTS()                                            \
            do {                                                              \
                usize len = deque_int_len(&d);                          \
                usize rem = deque_int_remaining(&d);                    \
                if (len + rem != cap)                   __builtin_trap();     \
                if (deque_int_is_empty(&d) != (len == 0))              \
                                                        __builtin_trap();     \
                if (deque_int_is_full(&d)  != (len == cap))            \
                                                        __builtin_trap();     \
            } while (0)

        switch (op) {
            case 0: { /* push_back */
                usize before = deque_int_len(&d);
                result__Bool_Error r = deque_int_push_back(&d, val);
                if (before >= cap) {
                    if (result__Bool_Error_is_ok(r))     __builtin_trap();
                } else {
                    if (!result__Bool_Error_is_ok(r))    __builtin_trap();
                    if (ref_size < cap) {
                        ref[(ref_head + ref_size) % cap] = val;
                        ref_size++;
                    }
                }
                break;
            }
            case 1: { /* push_front */
                result__Bool_Error r = deque_int_push_front(&d, val);
                if (!result__Bool_Error_is_ok(r) &&
                    deque_int_len(&d) < cap)      __builtin_trap();
                ref_dirty = true;
                ref_head  = 0;
                ref_size  = 0;
                break;
            }
            case 2: { /* pop_front */
                int out = 0;
                result__Bool_Error r = deque_int_pop_front(&d, &out);
                if (result__Bool_Error_is_ok(r)) {
                    if (!ref_dirty && ref_size > 0) {
                        int expected = ref[ref_head % cap];
                        if (out != expected)            __builtin_trap();
                        ref_head = (ref_head + 1) % cap;
                        ref_size--;
                    }
                }
                break;
            }
            case 3: { /* pop_back */
                int out = 0;
                deque_int_pop_back(&d, &out);
                ref_dirty = true;
                ref_head  = 0;
                ref_size  = 0;
                break;
            }
            case 4: { /* peek_front */
                int out = 0;
                bool ok = deque_int_peek_front(&d, &out);
                usize len = deque_int_len(&d);
                if (ok  && len == 0)                    __builtin_trap();
                if (!ok && len >  0)                    __builtin_trap();
                if (deque_int_len(&d) != len)     __builtin_trap();
                break;
            }
            case 5: { /* peek_back */
                int out = 0;
                bool ok = deque_int_peek_back(&d, &out);
                usize len = deque_int_len(&d);
                if (ok  && len == 0)                    __builtin_trap();
                if (!ok && len >  0)                    __builtin_trap();
                if (deque_int_len(&d) != len)     __builtin_trap();
                break;
            }
            case 6: { /* pop_front_option */
                usize before = deque_int_len(&d);
                option_int o = deque_int_pop_front_option(&d);
                if (before == 0 && option_int_is_some(o)) __builtin_trap();
                if (before >  0 && option_int_is_none(o)) __builtin_trap();
                ref_dirty = true;
                ref_head  = 0;
                ref_size  = 0;
                break;
            }
            case 7: { /* pop_back_option */
                usize before = deque_int_len(&d);
                option_int o = deque_int_pop_back_option(&d);
                if (before == 0 && option_int_is_some(o)) __builtin_trap();
                if (before >  0 && option_int_is_none(o)) __builtin_trap();
                ref_dirty = true;
                ref_head  = 0;
                ref_size  = 0;
                break;
            }
            case 8: { /* peek_front_option / peek_back_option */
                usize before = deque_int_len(&d);
                option_int pf = deque_int_peek_front_option(&d);
                option_int pb = deque_int_peek_back_option(&d);
                if (before == 0) {
                    if (option_int_is_some(pf))         __builtin_trap();
                    if (option_int_is_some(pb))         __builtin_trap();
                } else {
                    if (option_int_is_none(pf))         __builtin_trap();
                    if (option_int_is_none(pb))         __builtin_trap();
                }
                if (deque_int_len(&d) != before)  __builtin_trap();
                break;
            }
            case 9: { /* clear */
                deque_int_clear(&d);
                if (!deque_int_is_empty(&d))      __builtin_trap();
                if (deque_int_len(&d) != 0)       __builtin_trap();
                ref_head  = 0;
                ref_size  = 0;
                ref_dirty = false;
                break;
            }
            case 10: { /* try_push_back */
                usize before = deque_int_len(&d);
                bool ok = deque_int_try_push_back(&d, val);
                if (before >= cap) {
                    if (ok)                              __builtin_trap();
                } else {
                    if (!ok)                             __builtin_trap();
                    if (ref_size < cap) {
                        ref[(ref_head + ref_size) % cap] = val;
                        ref_size++;
                    }
                }
                break;
            }
            case 11: { /* try_push_front */
                bool ok = deque_int_try_push_front(&d, val);
                if (!ok && deque_int_len(&d) < cap) __builtin_trap();
                ref_dirty = true;
                ref_head  = 0;
                ref_size  = 0;
                break;
            }
            case 12: { /* push_back_unchecked / push_front_unchecked */
                if (!deque_int_is_full(&d)) {
                    if (val & 1) {
                        deque_int_push_back_unchecked(&d, val);
                    } else {
                        deque_int_push_front_unchecked(&d, val);
                    }
                    ref_dirty = true;
                    ref_head  = 0;
                    ref_size  = 0;
                }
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
