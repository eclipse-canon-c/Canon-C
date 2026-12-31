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
 * @file dynvec_test.c
 * @brief Tests for data/convenience/dynvec.h — auto-growing typed vector
 *
 * Two instantiations:
 *   DEFINE_DYNVEC(int)     — primary, all functions exercised
 *   DEFINE_DYNVEC(Point)   — struct coverage (get/set/push/pop)
 *
 * Covers:
 *   - dynvec_T_init()            — zero struct, no allocation
 *   - dynvec_T_with_capacity()   — pre-allocates; len==0, cap==N
 *   - dynvec_T_len()             — 0 for NULL; tracks pushes
 *   - dynvec_T_capacity()        — 0 for NULL; at least doubles on overflow
 *   - dynvec_T_is_empty()        — true on init; false after push
 *   - dynvec_T_push()            — grows automatically; NULL returns false
 *   - dynvec_T_pop()             — returns last; fails on empty / NULL
 *   - dynvec_T_get()             — bounds-checked copy; OOB returns false
 *   - dynvec_T_get_unchecked()   — fast path (debug-only preconditions)
 *   - dynvec_T_set()             — bounds-checked write
 *   - dynvec_T_data()            — raw pointer; NULL before first push
 *   - dynvec_T_first() / _last() — pointers to first/last; NULL when empty
 *   - dynvec_T_insert()          — shifts right; grows; OOB fails
 *   - dynvec_T_remove()          — shifts left; OOB fails
 *   - dynvec_T_clear()           — resets len; retains cap
 *   - dynvec_T_extend()          — bulk append; grows
 *   - dynvec_T_reserve()         — pre-allocates; no-op when sufficient
 *   - dynvec_T_shrink_to_fit()   — cap → len; frees when empty
 *   - dynvec_T_free()            — releases heap; resets fields
 *   - Growth semantics           — cap at least doubles on each realloc
 *   - Point struct               — get/set/push/pop with struct elements
 *   - CANON_LIFETIME_DEBUG       — open on init, restamp on grow-with-
 *                                   relocation, preserve on no-realloc
 *                                   operations and on clear, restamp on
 *                                   shrink-to-zero (recycle), close on free
 *
 * Fuzz entry point (CANON_FUZZING):
 *   - Single dynvec_int; reference model tracks expected contents
 *   - Operations: push, pop, clear, get
 *   - Invariants after every op:
 *       • len matches reference count
 *       • is_empty() == (len == 0)
 *       • get(i) matches reference[i] for all i in [0, len)
 */

#define CANON_CONTRACT_IMPL

#include "core/primitives/types.h"
#include "data/convenience/dynvec.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The two names a test may make fail, around the macros whose bodies read
 * them (test/support/memory_failures.h). */
#include "test/support/memory_failures.h"
#include "test/support/fires.h"

/* ── Type instantiations ─────────────────────────────────────────────────── */

typedef struct { int x; int y; } Point;

#define malloc(size)       g_malloc(size)
#define realloc(old, size) g_realloc(old, size)
DEFINE_DYNVEC(int)
DEFINE_DYNVEC(Point)
#undef malloc
#undef realloc

/* ════════════════════════════════════════════════════════════════════════════
   Unit test build
   ════════════════════════════════════════════════════════════════════════════ */

#ifndef CANON_FUZZING

static int g_failed = 0;

#define EXPECT(cond)                                                  \
    do {                                                              \
        if (!(cond)) {                                                \
            fprintf(stderr, "FAIL %s:%d  %s\n",                      \
                    __FILE__, __LINE__, #cond);                       \
            g_failed++;                                               \
        }                                                             \
    } while (0)

/* ── dynvec_int_init ─────────────────────────────────────────────────────── */
static void test_init(void)
{
    dynvec_int v = dynvec_int_init();
    EXPECT(v.data == NULL);
    EXPECT(v.len  == 0);
    EXPECT(v.cap  == 0);
    EXPECT(dynvec_int_is_empty(&v));
    EXPECT(dynvec_int_len(&v)      == 0);
    EXPECT(dynvec_int_capacity(&v) == 0);
    EXPECT(dynvec_int_data(&v)     == NULL);
    EXPECT(dynvec_int_first(&v)    == NULL);
    EXPECT(dynvec_int_last(&v)     == NULL);
    /* NULL-safe queries */
    EXPECT(dynvec_int_len(NULL)      == 0);
    EXPECT(dynvec_int_capacity(NULL) == 0);
    EXPECT(dynvec_int_is_empty(NULL));
    EXPECT(dynvec_int_data(NULL)  == NULL);
    EXPECT(dynvec_int_first(NULL) == NULL);
    EXPECT(dynvec_int_last(NULL)  == NULL);
    /* No free needed — no allocation */
}

/* ── dynvec_int_with_capacity ────────────────────────────────────────────── */
static void test_with_capacity(void)
{
    dynvec_int v = dynvec_int_with_capacity(16);
    EXPECT(v.data != NULL);
    EXPECT(v.len  == 0);
    EXPECT(v.cap  == 16);
    EXPECT(dynvec_int_is_empty(&v));
    EXPECT(dynvec_int_push(&v, 7) && v.len == 1);
    dynvec_int_free(&v);
    EXPECT(v.data == NULL);
    EXPECT(v.len  == 0 && v.cap == 0);

    /* capacity == 0 — no alloc */
    dynvec_int z = dynvec_int_with_capacity(0);
    EXPECT(z.data == NULL && z.cap == 0);
}

/* ── push / len / capacity / is_empty ───────────────────────────────────── */
static void test_push_basic(void)
{
    dynvec_int v = dynvec_int_init();

    EXPECT(dynvec_int_push(&v, 10));
    EXPECT(dynvec_int_capacity(&v) == DYNVEC_INITIAL_CAPACITY);
    EXPECT(dynvec_int_push(&v, 20));
    EXPECT(dynvec_int_push(&v, 30));
    EXPECT(v.len == 3);
    EXPECT(!dynvec_int_is_empty(&v));
    /* Use the bounds-checked API — avoids clang-analyzer false positive
     * that traces realloc failure leaving data == NULL */
    { int a=0, b=0, c=0;
      EXPECT(dynvec_int_get(&v, 0, &a) && a == 10);
      EXPECT(dynvec_int_get(&v, 1, &b) && b == 20);
      EXPECT(dynvec_int_get(&v, 2, &c) && c == 30); }

    /* NULL returns false */
    EXPECT(!dynvec_int_push(NULL, 99));

    dynvec_int_free(&v);
}

/* ── growth: cap at least doubles ────────────────────────────────────────── */
static void test_growth(void)
{
    dynvec_int v = dynvec_int_with_capacity(2);
    usize old_cap = v.cap;

    /* Force overflow of the initial capacity */
    EXPECT(dynvec_int_push(&v, 1));
    EXPECT(dynvec_int_push(&v, 2));
    EXPECT(dynvec_int_push(&v, 3)); /* triggers realloc */
    EXPECT(v.cap >= old_cap * 2);
    EXPECT(v.len == 3);

    dynvec_int_free(&v);
}

/* ── pop ─────────────────────────────────────────────────────────────────── */
static void test_pop(void)
{
    dynvec_int v = dynvec_int_init();
    dynvec_int_push(&v, 100);
    dynvec_int_push(&v, 200);
    dynvec_int_push(&v, 300);

    int out = 0;
    EXPECT(dynvec_int_pop(&v, &out));
    EXPECT(out == 300);
    EXPECT(v.len == 2);

    EXPECT(dynvec_int_pop(&v, &out));
    EXPECT(out == 200);

    EXPECT(dynvec_int_pop(&v, &out));
    EXPECT(out == 100);
    EXPECT(dynvec_int_is_empty(&v));

    /* Empty — fails */
    EXPECT(!dynvec_int_pop(&v, &out));

    /* NULL */
    EXPECT(!dynvec_int_pop(NULL, &out));
    EXPECT(!dynvec_int_pop(&v, NULL));

    dynvec_int_free(&v);
}

/* ── get / get_unchecked / set ───────────────────────────────────────────── */
static void test_get_set(void)
{
    dynvec_int v = dynvec_int_init();
    for (int i = 0; i < 5; i++) dynvec_int_push(&v, i * 10);

    int val = 0;
    EXPECT(dynvec_int_get(&v, 0, &val) && val == 0);
    EXPECT(dynvec_int_get(&v, 4, &val) && val == 40);

    /* OOB */
    EXPECT(!dynvec_int_get(&v, 5, &val));
    EXPECT(!dynvec_int_get(NULL, 0, &val));
    EXPECT(!dynvec_int_get(&v, 0, NULL));

    /* get_unchecked */
    EXPECT(dynvec_int_get_unchecked(&v, 2) == 20);

    /* set */
    EXPECT(dynvec_int_set(&v, 2, 999));
    EXPECT(dynvec_int_get_unchecked(&v, 2) == 999);
    EXPECT(!dynvec_int_set(&v, 5, 0));  /* OOB */
    EXPECT(!dynvec_int_set(NULL, 0, 0));

    dynvec_int_free(&v);
}

/* ── data / first / last ─────────────────────────────────────────────────── */
static void test_data_first_last(void)
{
    dynvec_int v = dynvec_int_init();

    EXPECT(dynvec_int_data(&v)  == NULL);
    EXPECT(dynvec_int_first(&v) == NULL);
    EXPECT(dynvec_int_last(&v)  == NULL);

    dynvec_int_push(&v, 1);
    dynvec_int_push(&v, 2);
    dynvec_int_push(&v, 3);

    EXPECT(dynvec_int_data(&v)  == v.data);
    EXPECT(*dynvec_int_first(&v) == 1);
    EXPECT(*dynvec_int_last(&v)  == 3);

    /* Mutate via pointer */
    *dynvec_int_first(&v) = 100;
    EXPECT(v.data[0] == 100);

    dynvec_int_free(&v);
}

/* ── insert ──────────────────────────────────────────────────────────────── */
static void test_insert(void)
{
    dynvec_int v = dynvec_int_init();
    dynvec_int_push(&v, 1);
    dynvec_int_push(&v, 2);
    dynvec_int_push(&v, 4);

    /* Insert 3 at index 2 → {1, 2, 3, 4} */
    EXPECT(dynvec_int_insert(&v, 2, 3));
    EXPECT(v.len == 4);
    EXPECT(v.data[2] == 3 && v.data[3] == 4);

    /* Insert at 0 → {0, 1, 2, 3, 4} */
    EXPECT(dynvec_int_insert(&v, 0, 0));
    EXPECT(v.len == 5 && v.data[0] == 0 && v.data[1] == 1);

    /* Insert at end (== len) */
    EXPECT(dynvec_int_insert(&v, 5, 99));
    EXPECT(v.len == 6 && v.data[5] == 99);

    /* OOB */
    EXPECT(!dynvec_int_insert(&v, 100, 0));
    EXPECT(!dynvec_int_insert(NULL, 0, 0));

    dynvec_int_free(&v);
}

/* ── remove ──────────────────────────────────────────────────────────────── */
static void test_remove(void)
{
    dynvec_int v = dynvec_int_init();
    for (int i = 0; i < 5; i++) dynvec_int_push(&v, i); /* 0,1,2,3,4 */

    int out = 0;
    /* Remove middle */
    EXPECT(dynvec_int_remove(&v, 2, &out));
    EXPECT(out == 2);
    EXPECT(v.len == 4);
    EXPECT(v.data[2] == 3); /* shifted */

    /* Remove first */
    EXPECT(dynvec_int_remove(&v, 0, &out));
    EXPECT(out == 0);
    EXPECT(v.data[0] == 1);

    /* Remove last */
    EXPECT(dynvec_int_remove(&v, v.len - 1, &out));
    EXPECT(out == 4);
    EXPECT(v.len == 2);

    /* OOB */
    EXPECT(!dynvec_int_remove(&v, 10, &out));
    EXPECT(!dynvec_int_remove(NULL, 0, &out));
    EXPECT(!dynvec_int_remove(&v, 0, NULL));

    dynvec_int_free(&v);
}

/* ── clear ───────────────────────────────────────────────────────────────── */
static void test_clear(void)
{
    dynvec_int v = dynvec_int_init();
    for (int i = 0; i < 8; i++) dynvec_int_push(&v, i);
    usize old_cap = v.cap;

    dynvec_int_clear(&v);
    EXPECT(v.len == 0);
    EXPECT(v.cap == old_cap); /* buffer retained */
    EXPECT(dynvec_int_is_empty(&v));

    /* Can push again after clear */
    EXPECT(dynvec_int_push(&v, 42));
    EXPECT(v.len == 1 && v.data[0] == 42);

    /* NULL-safe */
    dynvec_int_clear(NULL);

    dynvec_int_free(&v);
}

/* ── extend ──────────────────────────────────────────────────────────────── */
static void test_extend(void)
{
    dynvec_int v = dynvec_int_init();
    int src[] = {10, 20, 30, 40, 50};

    EXPECT(dynvec_int_extend(&v, src, 5));
    EXPECT(v.len == 5);
    for (usize i = 0; i < 5; i++) EXPECT(v.data[i] == src[i]);

    /* Extend with more, forcing growth */
    int more[] = {60, 70, 80, 90, 100};
    EXPECT(dynvec_int_extend(&v, more, 5));
    EXPECT(v.len == 10);
    EXPECT(v.data[9] == 100);

    /* NULL src/v */
    EXPECT(!dynvec_int_extend(NULL, src, 1));
    EXPECT(!dynvec_int_extend(&v, NULL, 1));

    /* count == 0 — no-op */
    EXPECT(dynvec_int_extend(&v, src, 0));
    EXPECT(v.len == 10);

    dynvec_int_free(&v);
}

/* A thousand steps, items put in at any place, taken out of any, and added by the
 * few, in no order: after each the vector is what an array beside it is. An item
 * goes into the array from hand to hand, upwards: GCC 13.4.1 for TriCore makes a
 * w[i] = w[i - 2] of a downward w[i] = w[i - 1] at -Os (VERIFY-411). */
static void test_against_an_array(void)
{
    enum { MOST = 64 };
    static const int few[3] = {-1, -2, -3};
    int   want[MOST];
    int   out  = 0;
    int   hand = 0;
    usize n    = 0u;
    u32   x    = 3u;
    dynvec_int v = dynvec_int_init();
    for (int step = 0; step < 1000; step++) {
        x = (x * 1103515245u) + 12345u;
        const usize at   = (usize)(x >> 20) % (n + 1u);       /* 0 to n */
        const usize some = (usize)((x >> 8) & 3u);            /* 0 to 3 */
        switch ((x >> 16) % 5u) {
        case 0u:
            if (n == MOST) { break; }
            EXPECT(dynvec_int_push(&v, step));
            want[n++] = step;
            break;
        case 1u:
            if (n == MOST) { break; }
            EXPECT(dynvec_int_insert(&v, at, step));
            hand = step;
            for (usize i = at; i < n; i++) { const int next = want[i]; want[i] = hand; hand = next; }
            want[n++] = hand;
            break;
        case 2u:
            EXPECT(dynvec_int_remove(&v, at, &out) == (at < n));
            if (at == n) { break; }
            EXPECT(out == want[at]);
            for (usize i = at; (i + 1u) < n; i++) { want[i] = want[i + 1u]; }
            n--;
            break;
        case 3u:
            if ((n + some) > MOST) { break; }
            EXPECT(dynvec_int_extend(&v, few, some));
            for (usize i = 0u; i < some; i++) { want[n++] = few[i]; }
            break;
        default:
            EXPECT(dynvec_int_pop(&v, &out) == (n > 0u));
            if (n > 0u) { EXPECT(out == want[--n]); }
            break;
        }
        EXPECT(dynvec_int_len(&v) == n);
        for (usize i = 0u; i < n; i++) { EXPECT(dynvec_int_get(&v, i, &out) && out == want[i]); }
        const int* const first = dynvec_int_first(&v);
        const int* const last  = dynvec_int_last(&v);
        EXPECT((first != NULL) == (n > 0u) && (last != NULL) == (n > 0u));
        if ((n > 0u) && (first != NULL) && (last != NULL)) {
            EXPECT(*first == want[0] && *last == want[n - 1u]);
        }
    }
    dynvec_int_free(&v);
}

/* ── reserve ─────────────────────────────────────────────────────────────── */
static void test_reserve(void)
{
    dynvec_int v = dynvec_int_init();

    EXPECT(dynvec_int_reserve(&v, 64));
    EXPECT(v.cap >= 64);
    EXPECT(v.len == 0);

    /* Already sufficient — no-op */
    usize cap_before = v.cap;
    EXPECT(dynvec_int_reserve(&v, 10));
    EXPECT(v.cap == cap_before);

    /* NULL */
    EXPECT(!dynvec_int_reserve(NULL, 10));

    dynvec_int_free(&v);
}

/* ── shrink_to_fit ───────────────────────────────────────────────────────── */
static void test_shrink_to_fit(void)
{
    dynvec_int v = dynvec_int_with_capacity(128);
    dynvec_int_push(&v, 1);
    dynvec_int_push(&v, 2);
    dynvec_int_push(&v, 3);
    EXPECT(v.cap == 128);

    EXPECT(dynvec_int_shrink_to_fit(&v));
    EXPECT(v.cap == 3);
    EXPECT(v.len == 3);
    { int first=0, last=0;
      EXPECT(dynvec_int_get(&v, 0, &first) && first == 1);
      EXPECT(dynvec_int_get(&v, 2, &last)  && last  == 3); }

    /* Shrink empty — frees buffer */
    dynvec_int_clear(&v);
    EXPECT(dynvec_int_shrink_to_fit(&v));
    EXPECT(v.data == NULL && v.cap == 0);

    /* Already minimal — no-op */
    dynvec_int m = dynvec_int_with_capacity(2);
    dynvec_int_push(&m, 10);
    dynvec_int_push(&m, 20);
    EXPECT(m.cap == 2);
    EXPECT(dynvec_int_shrink_to_fit(&m));
    EXPECT(m.cap == 2);
    dynvec_int_free(&m);

    /* NULL-safe */
    EXPECT(dynvec_int_shrink_to_fit(NULL));
}

/* ── Point struct instantiation ──────────────────────────────────────────── */
static void test_point(void)
{
    dynvec_Point v = dynvec_Point_init();
    EXPECT(dynvec_Point_is_empty(&v));

    Point p1 = {1, 2};
    Point p2 = {3, 4};
    Point p3 = {5, 6};

    EXPECT(dynvec_Point_push(&v, p1));
    EXPECT(dynvec_Point_push(&v, p2));
    EXPECT(dynvec_Point_push(&v, p3));
    EXPECT(v.len == 3);

    Point out = {0, 0};
    EXPECT(dynvec_Point_get(&v, 1, &out));
    EXPECT(out.x == 3 && out.y == 4);

    EXPECT(dynvec_Point_set(&v, 0, CANON_VALUE_(Point, 10, 20)));
    { Point check = {0, 0};
      EXPECT(dynvec_Point_get(&v, 0, &check) && check.x == 10 && check.y == 20); }

    Point popped = {0, 0};
    EXPECT(dynvec_Point_pop(&v, &popped));
    EXPECT(popped.x == 5 && popped.y == 6);
    EXPECT(v.len == 2);

    dynvec_Point_free(&v);
    EXPECT(v.data == NULL);
}

/* ── CANON_LIFETIME_DEBUG: lifetime token semantics ──────────────────────── *
 *
 * These tests exercise the (id, open) lifetime token embedded on each
 * dynvec_int instance when CANON_LIFETIME_DEBUG is defined. They verify
 * state-level invariants directly on v.lt — they do NOT construct borrows
 * or trigger lifetime_assert_valid. The borrow-side validation path
 * (fires require_msg) is covered in test/semantics/borrow_test.c.
 *
 * Contract per the file docblock:
 *   - init / with_capacity open the lifetime: lt.open == true, lt.id set.
 *   - grow restamps lt.id ONLY when realloc moves the buffer.
 *   - clear does NOT touch lt — buffer is unchanged, borrows are still
 *     valid addresses (substrate does not catch use-of-removed-element).
 *   - shrink_to_fit(empty) restamps and stays open — recycle semantics.
 *   - free closes lt: lt.open == false.
 */

#ifdef CANON_LIFETIME_DEBUG

static void test_lifetime_init_opens_token(void)
{
    dynvec_int v = dynvec_int_init();
    dynvec_int w = dynvec_int_init();
    EXPECT(v.lt.open == true);
    EXPECT(v.lt.id != REGION_ID_STATIC);
    EXPECT(v.lt.id != w.lt.id);                /* each has its own */
    dynvec_int_free(&v);
    dynvec_int_free(&w);
}

static void test_lifetime_grow_restamps_id_when_relocated(void)
{
    /* Force at least one grow. realloc from a fresh (NULL, 0) state always
     * allocates a new buffer — the old pointer was NULL, so new_data
     * cannot equal old_data. This is the canonical relocation case. */
    dynvec_int v = dynvec_int_init();
    region_id_t before = v.lt.id;

    /* First push triggers grow from cap=0 to DYNVEC_INITIAL_CAPACITY.
     * old_data was NULL, new_data is non-NULL → relocation, restamp. */
    dynvec_int_push(&v, 1);

    EXPECT(v.lt.id != before);
    EXPECT(v.lt.open == true);   /* grow recycles, does not close */
    dynvec_int_free(&v);
}

static void test_lifetime_clear_preserves_id(void)
{
    /* Clear must not touch lt.id. The substrate is honest that it does
     * not catch use-of-removed-element. This test documents that contract
     * — if a future refactor accidentally restamps on clear, this fires. */
    dynvec_int v = dynvec_int_init();
    dynvec_int_push(&v, 1);
    dynvec_int_push(&v, 2);
    region_id_t before = v.lt.id;
    dynvec_int_clear(&v);
    EXPECT(v.lt.id == before);
    EXPECT(v.lt.open == true);
    dynvec_int_free(&v);
}

static void test_lifetime_shrink_to_fit_empty_restamps(void)
{
    /* shrink_to_fit when len == 0 frees the buffer and restamps —
     * the container is recycled to empty state, not destroyed.
     * lt.open stays true; subsequent push will grow from zero. */
    dynvec_int v = dynvec_int_with_capacity(32);
    region_id_t before = v.lt.id;
    EXPECT(dynvec_int_shrink_to_fit(&v));
    EXPECT(v.lt.id != before);
    EXPECT(v.lt.open == true);  /* recycle, not close */
    EXPECT(v.data == NULL);     /* buffer freed */
    dynvec_int_free(&v);
}

static void test_lifetime_free_closes_token(void)
{
    dynvec_int v = dynvec_int_init();
    dynvec_int_push(&v, 1);
    dynvec_int_free(&v);
    EXPECT(v.lt.open == false);
    /* lt.id is preserved for post-mortem inspection but the lifetime
     * is closed. lifetime_assert_valid against the captured id would
     * fail the open check. */
}

#endif /* CANON_LIFETIME_DEBUG */

/* ── Suppress unused ─────────────────────────────────────────────────────── */
static void dynvec_suppress_unused(void)
{
    /* Internal grow functions — called only via push/insert/extend/reserve */
    (void)dynvec_int_grow;
    (void)dynvec_Point_grow;

    /* Point functions not exercised in test_point */
    (void)dynvec_Point_len;
    (void)dynvec_Point_capacity;
    (void)dynvec_Point_get_unchecked;
    (void)dynvec_Point_data;
    (void)dynvec_Point_first;
    (void)dynvec_Point_last;
    (void)dynvec_Point_insert;
    (void)dynvec_Point_remove;
    (void)dynvec_Point_clear;
    (void)dynvec_Point_extend;
    (void)dynvec_Point_reserve;
    (void)dynvec_Point_shrink_to_fit;
    (void)dynvec_Point_with_capacity;

    /* Lifetime helpers — exercised under CANON_LIFETIME_DEBUG only.
     * Reference them unconditionally so release builds don't warn
     * about unused inlines either. */
    (void)dynvec_int_lifetime_open_;
    (void)dynvec_int_lifetime_restamp_;
    (void)dynvec_int_lifetime_close_;
    (void)dynvec_Point_lifetime_open_;
    (void)dynvec_Point_lifetime_restamp_;
    (void)dynvec_Point_lifetime_close_;
}

/* ── Unit test entry point ───────────────────────────────────────────────── */
/* ── VERIFY-053 C1: a capacity whose byte count wraps is refused ───────── */
/* with_capacity and reserve computed n * sizeof(int) unchecked: the product
 * wrapped, the buffer allocated was small, and cap recorded n, so pushes
 * wrote past it. */
static void test_capacity_overflow_refused(void)
{
    const usize n = ((usize)-1 / sizeof(int)) + 2u;   /* n * 4 wraps to 4 */
    dynvec_int v = dynvec_int_with_capacity(n);
    EXPECT(v.cap == 0 && v.data == NULL);             /* refused, empty */
    EXPECT(dynvec_int_push(&v, 1));                    /* still usable */
    EXPECT(!dynvec_int_reserve(&v, n));                /* refused */
    EXPECT(v.cap >= 1 && v.cap < n);
    EXPECT(dynvec_int_push(&v, 2) && dynvec_int_len(&v) == 2);
    dynvec_int_free(&v);
}

/* ── VERIFY-053 C2: extend from the vector's own elements, with growth ──── */
/* extend(&v, v.data, v.len) grew the buffer, which freed the old one, then
 * copied from it: a use after free. */
static void test_extend_from_self(void)
{
    dynvec_int v = dynvec_int_init();
    for (int i = 0; i < 8; i++) { EXPECT(dynvec_int_push(&v, i)); }
    EXPECT(v.len == v.cap);                            /* the next one grows */
    EXPECT(dynvec_int_extend(&v, v.data, v.len));
    EXPECT(dynvec_int_len(&v) == 16);
    for (usize i = 0; i < 16; i++) {
        int x = -1;
        EXPECT(dynvec_int_get(&v, i, &x) && x == (int)(i % 8u));
    }
    /* a source in the middle of the buffer */
    EXPECT(dynvec_int_shrink_to_fit(&v));
    EXPECT(dynvec_int_extend(&v, &v.data[4], 4));
    EXPECT(dynvec_int_len(&v) == 20);
    int y = -1;
    EXPECT(dynvec_int_get(&v, 16, &y) && y == 4);
    EXPECT(dynvec_int_get(&v, 19, &y) && y == 7);
    dynvec_int_free(&v);
}

/* ── VERIFY-385: memory for what is asked, and none for the double ──────── */
static size_t g_most = 0u;
static void* at_most_block(void* old, size_t size) { return (size <= g_most) ? realloc(old, size) : NULL; }

static void test_growth_takes_what_there_is(void)
{
    dynvec_int v = dynvec_int_with_capacity(100);
    int x = -1;
    EXPECT(v.cap == 100u);
    EXPECT(dynvec_int_push(&v, 7));
    g_realloc = at_most_block;
    g_most = 110u * sizeof(int);                      /* not 200, the double */
    EXPECT(dynvec_int_reserve(&v, 110u));
    EXPECT(dynvec_int_capacity(&v) == 110u);
    EXPECT(!dynvec_int_reserve(&v, 111u));            /* and nothing for this */
    EXPECT(dynvec_int_grow(&v, 1u));                  /* less than it has    */
    EXPECT(dynvec_int_capacity(&v) == 110u);
    EXPECT(dynvec_int_get(&v, 0, &x) && x == 7);
    g_realloc = any_block;
    EXPECT(dynvec_int_reserve(&v, 111u));             /* the double again */
    EXPECT(dynvec_int_capacity(&v) == 220u);
    dynvec_int_free(&v);
}

/* ── VERIFY-403: a full vector, with no memory and then with it ─────────── */
/* What does not fit is refused, and nothing is lost by the refusal; with memory
 * an insert into a full vector makes room first, wherever the item goes. */
static void test_full(void)
{
    static const int few[2] = {8, 9};
    volatile usize   most   = CANON_USIZE_MAX;   /* read at run time: GCC 16 warns of the constant's bytes */
    dynvec_int v;
    for (usize at = 0u; at <= 4u; at++) {
        v = dynvec_int_with_capacity(4);
        for (int i = 0; i < 4; i++) { EXPECT(dynvec_int_push(&v, i)); }
        EXPECT(dynvec_int_capacity(&v) == 4u);
        g_realloc = no_block;
        EXPECT(!dynvec_int_push(&v, 9) && !dynvec_int_insert(&v, at, 9));
        EXPECT(!dynvec_int_extend(&v, few, 2) && !dynvec_int_reserve(&v, 5));
        EXPECT(dynvec_int_len(&v) == 4u && dynvec_int_capacity(&v) == 4u);
        g_realloc = any_block;
        EXPECT(dynvec_int_insert(&v, at, 9) && dynvec_int_len(&v) == 5u);
        for (usize i = 0u; i < 5u; i++) {
            const int want = (i < at) ? (int)i : ((i == at) ? 9 : ((int)i - 1));
            int       x    = -1;
            EXPECT(dynvec_int_get(&v, i, &x) && x == want);
        }
        dynvec_int_free(&v);
    }

    /* a shrink that gets no block keeps the one it has */
    v = dynvec_int_with_capacity(4);
    EXPECT(dynvec_int_push(&v, 7));
    g_realloc = no_block;
    EXPECT(!dynvec_int_shrink_to_fit(&v) && dynvec_int_capacity(&v) == 4u);
    g_realloc = any_block;
    EXPECT(dynvec_int_first(&v) != NULL && *dynvec_int_first(&v) == 7);
    dynvec_int_free(&v);
    dynvec_int_free(NULL);

    /* a count that no array has, and a first buffer that is not to be had */
    v = dynvec_int_init();
    EXPECT(dynvec_int_push(&v, 7) && !dynvec_int_extend(&v, few, most));
    EXPECT(dynvec_int_len(&v) == 1u);
    dynvec_int_free(&v);
    g_malloc = no_memory;
    v = dynvec_int_with_capacity(4);
    g_malloc = some_memory;
    EXPECT(dynvec_int_capacity(&v) == 0u && v.data == NULL);
    EXPECT(dynvec_int_push(&v, 7) && dynvec_int_len(&v) == 1u);
    dynvec_int_free(&v);
}

/* ── VERIFY-385: extend from what a clear left behind the last element ──── */
static void test_extend_from_what_was_cut_off(void)
{
    dynvec_int v = dynvec_int_with_capacity(16);
    int i;
    for (i = 0; i < 8; i++) { EXPECT(dynvec_int_push(&v, i)); }
    while (dynvec_int_len(&v) > 2u) { (void)dynvec_int_pop(&v, &i); }
    EXPECT(dynvec_int_extend(&v, &v.data[3], 5));     /* 3 to 7, onto 2 to 6 */
    EXPECT(dynvec_int_len(&v) == 7u);
    for (i = 1; i < 7; i++) {
        int x = -1;
        EXPECT(dynvec_int_get(&v, (usize)i, &x) && x == ((i < 2) ? i : (i + 1)));
    }
    dynvec_int_free(&v);
}

#ifdef CANON_LIFETIME_DEBUG
/* ── VERIFY-385: a shrink restamps, whether the buffer moves or not ─────── */
static void test_lifetime_shrink_restamps(void)
{
    dynvec_int v = dynvec_int_with_capacity(64);
    region_id_t before;
    EXPECT(dynvec_int_push(&v, 1));
    before = v.lt.id;
    g_realloc = same_block;                           /* it stays where it is */
    EXPECT(dynvec_int_shrink_to_fit(&v));
    EXPECT(dynvec_int_capacity(&v) == 1u);
    EXPECT(v.lt.id != before && v.lt.open);
    before = v.lt.id;
    EXPECT(dynvec_int_shrink_to_fit(&v));             /* nothing to give back */
    EXPECT(v.lt.id == before);
    g_realloc = any_block;
    dynvec_int_free(&v);
}

/* A growth that finds room behind the buffer moves nothing: a borrow taken
 * before it reads what it read (VERIFY-403). */
static void test_lifetime_growth_in_place(void)
{
    dynvec_int v = dynvec_int_init();
    region_id_t before;
    g_realloc = same_block;                           /* it stays where it is */
    EXPECT(dynvec_int_push(&v, 1));
    before = v.lt.id;
    EXPECT(dynvec_int_reserve(&v, 100) && dynvec_int_capacity(&v) >= 100u);
    EXPECT(v.lt.id == before && v.lt.open);
    g_realloc = any_block;
    dynvec_int_free(&v);
}
#endif

/* A wrong use of each function that asks, by its message. */
static void test_contracts_fire(void)
{
    static dynvec_int none;
    none = dynvec_int_init();
    EXPECT_ENSURES((void)dynvec_int_grow(FIRES_NULL(dynvec_int*), 1u),          "dynvec_int_grow: v cannot be NULL");
    EXPECT_ENSURES((void)dynvec_int_get_unchecked(FIRES_NULL(dynvec_int*), 0u), "dynvec_int_get_unchecked: v cannot be NULL");
    EXPECT_ENSURES((void)dynvec_int_get_unchecked(&none, 0u),                   "dynvec_int_get_unchecked: index out of bounds");
}

int main(void)
{
    (void)dynvec_suppress_unused;

    test_init();
    test_with_capacity();
    test_push_basic();
    test_growth();
    test_pop();
    test_get_set();
    test_data_first_last();
    test_insert();
    test_remove();
    test_clear();
    test_extend();
    test_against_an_array();
    test_reserve();
    test_shrink_to_fit();
    test_point();
    test_capacity_overflow_refused();
    test_extend_from_self();

#ifdef CANON_LIFETIME_DEBUG
    test_lifetime_init_opens_token();
    test_lifetime_grow_restamps_id_when_relocated();
    test_lifetime_clear_preserves_id();
    test_lifetime_shrink_to_fit_empty_restamps();
    test_lifetime_free_closes_token();
#endif

    test_growth_takes_what_there_is();
    test_full();
    test_extend_from_what_was_cut_off();
#ifdef CANON_LIFETIME_DEBUG
    test_lifetime_shrink_restamps();
    test_lifetime_growth_in_place();
#endif
    test_contracts_fire();

    if (g_failed == 0) {
        printf("OK  dynvec_test  (all assertions passed)\n");
        return 0;
    }
    fprintf(stderr,
            "FAILED  dynvec_test  (%d assertion(s) failed)\n", g_failed);
    return 1;
}

#else /* CANON_FUZZING */

/* ════════════════════════════════════════════════════════════════════════════
   Fuzz entry point
   ════════════════════════════════════════════════════════════════════════════ */

static void dynvec_fuzz_suppress_unused(void)
{
    /* dynvec_int — not used in fuzz path */
    (void)dynvec_int_grow;
    (void)dynvec_int_with_capacity;
    (void)dynvec_int_capacity;
    (void)dynvec_int_get_unchecked;
    (void)dynvec_int_set;
    (void)dynvec_int_data;
    (void)dynvec_int_first;
    (void)dynvec_int_last;
    (void)dynvec_int_insert;
    (void)dynvec_int_remove;
    (void)dynvec_int_extend;
    (void)dynvec_int_reserve;
    (void)dynvec_int_shrink_to_fit;
    (void)dynvec_int_lifetime_open_;
    (void)dynvec_int_lifetime_restamp_;
    (void)dynvec_int_lifetime_close_;

    /* Point — entirely unused in fuzz path */
    (void)dynvec_Point_init;
    (void)dynvec_Point_with_capacity;
    (void)dynvec_Point_len;
    (void)dynvec_Point_capacity;
    (void)dynvec_Point_is_empty;
    (void)dynvec_Point_get;
    (void)dynvec_Point_get_unchecked;
    (void)dynvec_Point_set;
    (void)dynvec_Point_data;
    (void)dynvec_Point_first;
    (void)dynvec_Point_last;
    (void)dynvec_Point_push;
    (void)dynvec_Point_pop;
    (void)dynvec_Point_insert;
    (void)dynvec_Point_remove;
    (void)dynvec_Point_clear;
    (void)dynvec_Point_extend;
    (void)dynvec_Point_reserve;
    (void)dynvec_Point_shrink_to_fit;
    (void)dynvec_Point_free;
    (void)dynvec_Point_grow;
    (void)dynvec_Point_lifetime_open_;
    (void)dynvec_Point_lifetime_restamp_;
    (void)dynvec_Point_lifetime_close_;
}

/*
 * Fuzz a single dynvec_int against a reference model.
 *
 * Reference model: a fixed-size int array + count tracking expected state.
 *
 * Input layout — each byte is one operation:
 *   high nibble: op (0–4)
 *   low  nibble: aux value (0–15)
 *
 * Operations:
 *   0 — push(aux)          ref_add(aux)
 *   1 — pop()              ref_remove_last()
 *   2 — get(i)             verify ref[i] matches
 *   3 — clear()            ref_reset()
 *   4 — free() + reinit()  ref_reset(); test free→reinit path
 *
 * Invariants after every op:
 *   - len() == ref_count
 *   - is_empty() == (ref_count == 0)
 *   - get(i) == ref[i] for all i in [0, ref_count)
 */

#define FUZZ_REF_MAX 512

int LLVMFuzzerTestOneInput(const u8* data, usize size)
{
    (void)dynvec_fuzz_suppress_unused;

    dynvec_int v = dynvec_int_init();

    int    ref[FUZZ_REF_MAX];
    usize  ref_count = 0;
    memset(ref, 0, sizeof(ref));

    #define CHECK_INVARIANTS()                                               \
        do {                                                                 \
            if (dynvec_int_len(&v) != ref_count)   __builtin_trap();        \
            if (dynvec_int_is_empty(&v) != (ref_count == 0)) __builtin_trap(); \
            for (usize _k = 0; _k < ref_count; _k++) {                      \
                int _val = 0;                                                \
                if (!dynvec_int_get(&v, _k, &_val)) __builtin_trap();       \
                if (_val != ref[_k])                 __builtin_trap();       \
            }                                                                \
        } while (0)

    CHECK_INVARIANTS();

    for (usize i = 0; i < size; i++) {
        u8    byte = data[i];
        u8    op   = (u8)(byte >> 4u) % 5u;
        int   aux  = (int)(byte & 0x0Fu);

        switch (op) {
            case 0: { /* push */
                if (ref_count < FUZZ_REF_MAX) {
                    bool ok = dynvec_int_push(&v, aux);
                    if (ok) ref[ref_count++] = aux;
                }
                break;
            }
            case 1: { /* pop */
                int out = 0;
                bool ok = dynvec_int_pop(&v, &out);
                if (ok) {
                    if (ref_count == 0)              __builtin_trap();
                    if (out != ref[ref_count - 1])   __builtin_trap();
                    ref_count--;
                } else {
                    if (ref_count != 0)              __builtin_trap();
                }
                break;
            }
            case 2: { /* get */
                if (ref_count > 0) {
                    usize idx = (usize)aux % ref_count;
                    int   out = 0;
                    if (!dynvec_int_get(&v, idx, &out)) __builtin_trap();
                    if (out != ref[idx])                __builtin_trap();
                }
                break;
            }
            case 3: { /* clear */
                dynvec_int_clear(&v);
                ref_count = 0;
                break;
            }
            case 4: { /* free + reinit */
                dynvec_int_free(&v);
                v = dynvec_int_init();
                ref_count = 0;
                break;
            }
            default:
                break;
        }

        CHECK_INVARIANTS();
    }

    #undef CHECK_INVARIANTS
    #undef FUZZ_REF_MAX

    dynvec_int_free(&v);
    return 0;
}

#endif /* CANON_FUZZING */
