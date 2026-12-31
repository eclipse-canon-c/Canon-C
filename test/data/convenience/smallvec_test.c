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
 * @file smallvec_test.c
 * @brief Tests for data/convenience/smallvec.h — inline-first vector
 *
 * Two instantiations:
 *   DEFINE_SMALLVEC(int, 4)
 *       — primary, all functions exercised; INLINE_CAP=4 makes spill easy to trigger
 *   DEFINE_SMALLVEC(Point, 2)
 *       — struct coverage; INLINE_CAP=2 forces spill after two elements
 *
 * Covers:
 *   - smallvec_T_init()           — data==inline_buf, len==0, cap==INLINE_CAP
 *   - smallvec_T_init_arena()     — same as init but arena stored
 *   - smallvec_T_using_inline()   — true until spill
 *   - smallvec_T_len()            — NULL-safe; tracks pushes
 *   - smallvec_T_capacity()       — NULL-safe; INLINE_CAP before spill, 2× after
 *   - smallvec_T_is_empty()       — true on init; false after push
 *   - smallvec_T_push()           — fills inline; spills at INLINE_CAP+1; post-spill
 *                                    full returns false (no second growth)
 *   - smallvec_T_pop()            — returns last; fails on empty/NULL
 *   - smallvec_T_get()            — bounds-checked copy; OOB returns false
 *   - smallvec_T_get_unchecked()  — fast path (debug-only preconditions)
 *   - smallvec_T_data()           — raw pointer; NULL-safe
 *   - smallvec_T_first() / _last()— pointer to first/last; NULL when empty
 *   - smallvec_T_insert()         — shifts right; may spill; post-spill full fails
 *   - smallvec_T_remove()         — shifts left; OOB fails
 *   - smallvec_T_extend()         — bulk append; may spill; post-spill overflow fails;
 *                                     a count that no array has is refused
 *   - smallvec_T_clear()          — resets len; buffer retained; NULL-safe
 *   - smallvec_T_free()           — frees heap spill; reinitializes inline
 *   - smallvec_T_as_vec()         — borrowed vec view; same data pointer
 *   - Inline invariant             — data==inline_buf when using_inline==true
 *   - Spill semantics              — spills exactly once; cap doubles at spill time
 *   - Post-spill capacity fixed    — subsequent push into full buffer returns false
 *   - Arena-backed spill           — no free needed; data points to arena memory
 *   - Point struct                 — push/pop/get/set with struct elements
 *   - CANON_LIFETIME_DEBUG         — open on init/init_arena, unconditional
 *                                     restamp on spill, preserve on no-spill ops
 *                                     and on clear, close+reopen on free
 *
 * Fuzz entry point (CANON_FUZZING):
 *   - Single smallvec_int with INLINE_CAP=4; reference model tracks expected contents
 *   - Operations: push, pop, clear, get, free+reinit
 *   - Invariants after every op:
 *       • len() == ref_count
 *       • is_empty() == (ref_count == 0)
 *       • using_inline() == (ref_count <= INLINE_CAP and not yet spilled)
 *       • get(i) == ref[i] for all i in [0, ref_count)
 */

#define CANON_CONTRACT_IMPL

#include "core/primitives/types.h"
#include "core/arena.h"
#include "data/convenience/smallvec.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test/support/fires.h"

/* ── Type instantiations ─────────────────────────────────────────────────── */

/* DEFINE_SMALLVEC unconditionally emits as_vec, which references
 * vec_##type and vec_##type##_init. DEFINE_VEC(linkage, type)
 * would provide these but requires CANON_OPTION and CANON_RESULT first.
 * Instead, provide minimal shim typedefs — just the struct layout and the
 * init constructor that as_vec actually calls. The vec struct has exactly
 * three fields (data, len, cap) matching the standard vec layout. */

typedef struct { int*   data; usize len; usize cap; } vec_int;
static inline vec_int vec_int_init(int* d, usize n)
    { vec_int v; v.data = d; v.len = 0; v.cap = n; return v; }

/* MSVC 19.52's optimizer reports warning C4789, an error under /WX, in
 * test_insert: that smallvec_int_insert(&v, 100, 0), inlined, writes four
 * bytes at index 100 of the 4-element inline_buf (offset 436 of the
 * 56-byte smallvec_int). The insert returns false before that store,
 * since 100 > len, and while the elements are inline len <= cap == 4: the
 * store is unreachable, and the warning a false positive (VERIFY-090;
 * MSVC 19.51 reports nothing). A code-generation warning (4700-4999)
 * takes the state in force where the compiler reaches the definition of
 * the function it is generating, which inlining can make test_insert or
 * main; so it is off for this file, and for MSVC alone. */
#ifdef _MSC_VER
#pragma warning(disable: 4789)
#endif

#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wuninitialized"
#if !defined(__clang__)
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif
#endif
DEFINE_SMALLVEC(int,   4)
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif

typedef struct { int x; int y; } Point;

typedef struct { Point* data; usize len; usize cap; } vec_Point;
static inline vec_Point vec_Point_init(Point* d, usize n)
    { vec_Point v; v.data = d; v.len = 0; v.cap = n; return v; }

#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wuninitialized"
#if !defined(__clang__)
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif
#endif
DEFINE_SMALLVEC(Point, 2)
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif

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

/* ── init ────────────────────────────────────────────────────────────────── */
static void test_init(void)
{
    smallvec_int v = smallvec_int_init();

    EXPECT(v.len          == 0);
    EXPECT(v.cap          == 4);  /* INLINE_CAP */
    EXPECT(v.arena        == NULL);
    EXPECT(v.using_inline == true);
    EXPECT(v.data         == NULL);   /* VERIFY-053 C3: no stored self-pointer */
    EXPECT(smallvec_int_data(&v) == v.inline_buf);

    EXPECT(smallvec_int_is_empty(&v));
    EXPECT(smallvec_int_using_inline(&v));
    EXPECT(smallvec_int_len(&v)      == 0);
    EXPECT(smallvec_int_capacity(&v) == 4);
    EXPECT(smallvec_int_data(&v)     == v.inline_buf);
    EXPECT(smallvec_int_first(&v)    == NULL);
    EXPECT(smallvec_int_last(&v)     == NULL);

    /* NULL-safe queries */
    EXPECT(smallvec_int_len(NULL)         == 0);
    EXPECT(smallvec_int_capacity(NULL)    == 0);
    EXPECT(smallvec_int_is_empty(NULL));
    EXPECT(!smallvec_int_using_inline(NULL));
    EXPECT(smallvec_int_data(NULL)  == NULL);
    EXPECT(smallvec_int_first(NULL) == NULL);
    EXPECT(smallvec_int_last(NULL)  == NULL);
    /* No free needed — inline only */
}

/* ── init_arena ──────────────────────────────────────────────────────────── */
static void test_init_arena(void)
{
    u8    abuf[512];
    Arena arena;
    arena_init(&arena, abuf, sizeof(abuf));

    smallvec_int v = smallvec_int_init_arena(&arena);
    EXPECT(v.arena        == &arena);
    EXPECT(v.using_inline == true);
    EXPECT(v.len          == 0);
    EXPECT(v.cap          == 4);
    /* No free needed — spill would go to arena */
}

/* ── push inline (no spill) ──────────────────────────────────────────────── */
static void test_push_inline(void)
{
    smallvec_int v = smallvec_int_init();

    EXPECT(smallvec_int_push(&v, 10));
    EXPECT(smallvec_int_push(&v, 20));
    EXPECT(smallvec_int_push(&v, 30));
    EXPECT(smallvec_int_push(&v, 40));
    EXPECT(v.len == 4);
    EXPECT(v.using_inline == true);  /* still inline — exactly at capacity */
    EXPECT(smallvec_int_data(&v) == v.inline_buf);

    /* NULL returns false */
    EXPECT(!smallvec_int_push(NULL, 99));

    /* No free needed — still inline */
}

/* ── spill to heap ───────────────────────────────────────────────────────── */
static void test_spill_heap(void)
{
    smallvec_int v = smallvec_int_init();
    /* Fill inline buffer */
    EXPECT(smallvec_int_push(&v, 1));
    EXPECT(smallvec_int_push(&v, 2));
    EXPECT(smallvec_int_push(&v, 3));
    EXPECT(smallvec_int_push(&v, 4));
    EXPECT(v.using_inline == true);

    /* 5th push triggers spill */
    EXPECT(smallvec_int_push(&v, 5));
    EXPECT(v.using_inline == false);
    EXPECT(v.data != v.inline_buf);
    EXPECT(v.cap  == 8);  /* 4 * 2 */
    EXPECT(v.len  == 5);
    EXPECT(v.arena == NULL); /* heap spill */

    /* Contents preserved after spill */
    int val = 0;
    EXPECT(smallvec_int_get(&v, 0, &val) && val == 1);
    EXPECT(smallvec_int_get(&v, 4, &val) && val == 5);

    /* Can continue pushing until new cap exhausted */
    EXPECT(smallvec_int_push(&v, 6));
    EXPECT(smallvec_int_push(&v, 7));
    EXPECT(smallvec_int_push(&v, 8));
    EXPECT(v.len == 8 && v.cap == 8);

    /* Post-spill full — no second growth; returns false */
    EXPECT(!smallvec_int_push(&v, 9));
    EXPECT(v.len == 8); /* unchanged */

    smallvec_int_free(&v);
    EXPECT(v.using_inline == true); /* free reinitializes inline */
    EXPECT(smallvec_int_data(&v) == v.inline_buf);
    EXPECT(v.len  == 0);
}

/* ── spill to arena ──────────────────────────────────────────────────────── */
static void test_spill_arena(void)
{
    u8    abuf[512];
    Arena arena;
    arena_init(&arena, abuf, sizeof(abuf));

    smallvec_int v = smallvec_int_init_arena(&arena);
    EXPECT(smallvec_int_push(&v, 10));
    EXPECT(smallvec_int_push(&v, 20));
    EXPECT(smallvec_int_push(&v, 30));
    EXPECT(smallvec_int_push(&v, 40));
    EXPECT(v.using_inline == true);

    /* 5th push spills into arena */
    EXPECT(smallvec_int_push(&v, 50));
    EXPECT(v.using_inline == false);
    EXPECT(v.arena == &arena);
    /* data points inside arena buffer — not heap */
    EXPECT(v.data >= (int*)(void*)abuf);
    EXPECT(v.data < (int*)(void*)(abuf + sizeof(abuf)));

    int val = 0;
    EXPECT(smallvec_int_get(&v, 4, &val) && val == 50);

    /* free() with arena does NOT call free() — no-op for spill memory */
    smallvec_int_free(&v);
    EXPECT(v.using_inline == true); /* reinitializes inline */
}

/* ── pop ─────────────────────────────────────────────────────────────────── */
static void test_pop(void)
{
    smallvec_int v = smallvec_int_init();
    smallvec_int_push(&v, 100);
    smallvec_int_push(&v, 200);
    smallvec_int_push(&v, 300);

    int out = 0;
    EXPECT(smallvec_int_pop(&v, &out) && out == 300);
    EXPECT(smallvec_int_pop(&v, &out) && out == 200);
    EXPECT(smallvec_int_pop(&v, &out) && out == 100);
    EXPECT(v.len == 0);
    EXPECT(!smallvec_int_pop(&v, &out));   /* empty */
    EXPECT(!smallvec_int_pop(NULL, &out)); /* NULL */
    EXPECT(!smallvec_int_pop(&v, NULL));   /* NULL out */
}

/* ── get / get_unchecked ─────────────────────────────────────────────────── */
static void test_get(void)
{
    smallvec_int v = smallvec_int_init();
    for (int i = 0; i < 4; i++) smallvec_int_push(&v, i * 10);

    int val = 0;
    EXPECT(smallvec_int_get(&v, 0, &val) && val == 0);
    EXPECT(smallvec_int_get(&v, 3, &val) && val == 30);
    EXPECT(!smallvec_int_get(&v, 4, &val));   /* OOB */
    EXPECT(!smallvec_int_get(NULL, 0, &val)); /* NULL v */
    EXPECT(!smallvec_int_get(&v, 0, NULL));   /* NULL out */

    EXPECT(smallvec_int_get_unchecked(&v, 1) == 10);
    EXPECT(smallvec_int_get_unchecked(&v, 2) == 20);
}

/* ── data / first / last ─────────────────────────────────────────────────── */
static void test_data_first_last(void)
{
    smallvec_int v = smallvec_int_init();
    EXPECT(smallvec_int_data(&v)  == v.inline_buf);
    EXPECT(smallvec_int_first(&v) == NULL);
    EXPECT(smallvec_int_last(&v)  == NULL);

    smallvec_int_push(&v, 1);
    smallvec_int_push(&v, 2);
    smallvec_int_push(&v, 3);

    EXPECT(*smallvec_int_first(&v) == 1);
    EXPECT(*smallvec_int_last(&v)  == 3);

    /* Mutate via pointer */
    *smallvec_int_first(&v) = 99;
    int val = 0;
    EXPECT(smallvec_int_get(&v, 0, &val) && val == 99);
}

/* ── insert ──────────────────────────────────────────────────────────────── */
static void test_insert(void)
{
    smallvec_int v = smallvec_int_init();
    smallvec_int_push(&v, 1);
    smallvec_int_push(&v, 2);
    smallvec_int_push(&v, 4);

    /* Insert 3 at index 2 — still inline */
    EXPECT(smallvec_int_insert(&v, 2, 3));
    EXPECT(v.len == 4 && v.using_inline == true);
    int val = 0;
    EXPECT(smallvec_int_get(&v, 2, &val) && val == 3);
    EXPECT(smallvec_int_get(&v, 3, &val) && val == 4);

    /* Insert at index 0 — triggers spill (len was 4 == cap) */
    EXPECT(smallvec_int_insert(&v, 0, 0));
    EXPECT(v.len == 5 && v.using_inline == false);
    EXPECT(smallvec_int_get(&v, 0, &val) && val == 0);
    EXPECT(smallvec_int_get(&v, 1, &val) && val == 1);

    /* OOB */
    EXPECT(!smallvec_int_insert(&v, 100, 0));
    EXPECT(!smallvec_int_insert(NULL, 0, 0));

    smallvec_int_free(&v);
}

/* ── remove ──────────────────────────────────────────────────────────────── */
static void test_remove(void)
{
    smallvec_int v = smallvec_int_init();
    for (int i = 0; i < 4; i++) smallvec_int_push(&v, i); /* 0,1,2,3 */

    int out = 0;
    /* Remove middle */
    EXPECT(smallvec_int_remove(&v, 1, &out) && out == 1);
    EXPECT(v.len == 3);
    EXPECT(smallvec_int_get(&v, 1, &out) && out == 2);

    /* Remove first */
    EXPECT(smallvec_int_remove(&v, 0, &out) && out == 0);
    EXPECT(v.len == 2);

    /* Remove last */
    EXPECT(smallvec_int_remove(&v, v.len - 1, &out) && out == 3);
    EXPECT(v.len == 1);

    /* OOB */
    EXPECT(!smallvec_int_remove(&v, 10, &out));
    EXPECT(!smallvec_int_remove(NULL, 0, &out));
    EXPECT(!smallvec_int_remove(&v, 0, NULL));
}

/* ── extend ──────────────────────────────────────────────────────────────── */
static void test_extend(void)
{
    smallvec_int v = smallvec_int_init();
    int src3[] = {10, 20, 30};

    /* 3 elements fit inline */
    EXPECT(smallvec_int_extend(&v, src3, 3));
    EXPECT(v.len == 3 && v.using_inline == true);

    /* 2 more triggers spill (3+2 > 4) */
    int src2[] = {40, 50};
    EXPECT(smallvec_int_extend(&v, src2, 2));
    EXPECT(v.len == 5 && v.using_inline == false);
    int val = 0;
    EXPECT(smallvec_int_get(&v, 4, &val) && val == 50);

    /* Extend beyond post-spill cap fails */
    int big[10] = {0};
    EXPECT(!smallvec_int_extend(&v, big, 10));
    EXPECT(v.len == 5); /* unchanged */

    /* NULL */
    EXPECT(!smallvec_int_extend(NULL, src3, 1));
    EXPECT(!smallvec_int_extend(&v, NULL, 1));

    /* count == 0 */
    EXPECT(smallvec_int_extend(&v, src3, 0));
    EXPECT(v.len == 5);

    smallvec_int_free(&v);
}

/* A thousand steps, items put in at any place, taken out of any, and added by the
 * few, in no order: after each the vector is what an array beside it is. An item
 * goes into the array from hand to hand, upwards: GCC 13.4.1 for TriCore makes a
 * w[i] = w[i - 2] of a downward w[i] = w[i - 1] at -Os (VERIFY-411). */
static void test_against_an_array(void)
{
    enum { MOST = 8 };      /* four in the vector itself, and as many again once it has a buffer */
    static const int few[3] = {-1, -2, -3};
    int   want[MOST];
    int   out  = 0;
    int   hand = 0;
    usize n    = 0u;
    u32   x    = 3u;
    smallvec_int v = smallvec_int_init();
    for (int step = 0; step < 1000; step++) {
        x = (x * 1103515245u) + 12345u;
        const usize at   = (usize)(x >> 20) % (n + 1u);       /* 0 to n */
        const usize some = (usize)((x >> 8) & 3u);            /* 0 to 3 */
        switch ((x >> 16) % 5u) {
        case 0u:
            if (n == MOST) { break; }
            EXPECT(smallvec_int_push(&v, step));
            want[n++] = step;
            break;
        case 1u:
            if (n == MOST) { break; }
            EXPECT(smallvec_int_insert(&v, at, step));
            hand = step;
            for (usize i = at; i < n; i++) { const int next = want[i]; want[i] = hand; hand = next; }
            want[n++] = hand;
            break;
        case 2u:
            EXPECT(smallvec_int_remove(&v, at, &out) == (at < n));
            if (at == n) { break; }
            EXPECT(out == want[at]);
            for (usize i = at; (i + 1u) < n; i++) { want[i] = want[i + 1u]; }
            n--;
            break;
        case 3u:
            if ((n + some) > MOST) { break; }
            EXPECT(smallvec_int_extend(&v, few, some));
            for (usize i = 0u; i < some; i++) { want[n++] = few[i]; }
            break;
        default:
            EXPECT(smallvec_int_pop(&v, &out) == (n > 0u));
            if (n > 0u) { EXPECT(out == want[--n]); }
            break;
        }
        EXPECT(smallvec_int_len(&v) == n);
        for (usize i = 0u; i < n; i++) { EXPECT(smallvec_int_get(&v, i, &out) && out == want[i]); }
        const int* const first = smallvec_int_first(&v);
        const int* const last  = smallvec_int_last(&v);
        EXPECT((first != NULL) == (n > 0u) && (last != NULL) == (n > 0u));
        if ((n > 0u) && (first != NULL) && (last != NULL)) {
            EXPECT(*first == want[0] && *last == want[n - 1u]);
        }
    }
    smallvec_int_free(&v);
}

/* A buffer that is not to be had: here an arena with no room for one. What does
 * not fit in the vector itself is refused, and what is in it stays. */
static void test_no_room_to_spill(void)
{
    static const int few[2] = {8, 9};
    u8    little[4u * sizeof(int)];
    Arena arena;
    arena_init(&arena, little, sizeof(little));
    smallvec_int v = smallvec_int_init_arena(&arena);
    for (int i = 0; i < 4; i++) { EXPECT(smallvec_int_push(&v, i)); }
    EXPECT(!smallvec_int_push(&v, 9) && !smallvec_int_insert(&v, 2, 9) && !smallvec_int_extend(&v, few, 2));
    EXPECT(smallvec_int_len(&v) == 4u && smallvec_int_using_inline(&v));
    for (usize i = 0u; i < 4u; i++) {
        int x = -1;
        EXPECT(smallvec_int_get(&v, i, &x) && x == (int)i);
    }
}

/* More at once than twice the room: the buffer is as large as is needed. */
static void test_extend_by_many(void)
{
    int many[20];
    smallvec_int v = smallvec_int_init();
    for (int i = 0; i < 20; i++) { many[i] = i + 1; }
    EXPECT(smallvec_int_push(&v, 0) && smallvec_int_extend(&v, many, 20));
    EXPECT(smallvec_int_len(&v) == 21u && smallvec_int_capacity(&v) >= 21u);
    for (usize i = 0u; i < 21u; i++) {
        int x = -1;
        EXPECT(smallvec_int_get(&v, i, &x) && x == (int)i);
    }
    smallvec_int_free(&v);
}

/* ── VERIFY-382: extend refuses a count that no array has ────────────────── */
/* len + count, or its bytes, would pass usize and wrap: a small buffer, or
 * none, for a large count. dynvec's extend refuses it since VERIFY-053. */
static void test_extend_count_refused(void)
{
    const int src[2] = {1, 2};
    volatile usize most = CANON_USIZE_MAX;       /* read at run time: GCC 16 warns of the constant's bytes */
    smallvec_int v = smallvec_int_init();
    int x = 0;

    EXPECT(smallvec_int_push(&v, 7));
    EXPECT(!smallvec_int_extend(&v, src, most));
    EXPECT(!smallvec_int_extend(&v, src, most / sizeof(int)));
    EXPECT(smallvec_int_using_inline(&v));
    EXPECT(smallvec_int_len(&v) == 1);
    EXPECT(smallvec_int_get(&v, 0, &x) && x == 7);
    smallvec_int_free(&v);
}

/* ── clear ───────────────────────────────────────────────────────────────── */
static void test_clear(void)
{
    smallvec_int v = smallvec_int_init();
    smallvec_int_push(&v, 1);
    smallvec_int_push(&v, 2);
    smallvec_int_push(&v, 3);

    smallvec_int_clear(&v);
    EXPECT(v.len == 0);
    EXPECT(smallvec_int_is_empty(&v));
    EXPECT(v.using_inline == true); /* clear doesn't affect inline state */

    /* Can push again */
    EXPECT(smallvec_int_push(&v, 42));
    EXPECT(v.len == 1);

    /* NULL-safe */
    smallvec_int_clear(NULL);
}

/* ── free reinitializes ──────────────────────────────────────────────────── */
static void test_free(void)
{
    smallvec_int v = smallvec_int_init();
    /* Spill to heap */
    for (int i = 0; i < 5; i++) smallvec_int_push(&v, i);
    EXPECT(v.using_inline == false);

    smallvec_int_free(&v);
    EXPECT(v.using_inline == true);
    EXPECT(smallvec_int_data(&v) == v.inline_buf);
    EXPECT(v.len  == 0);
    EXPECT(v.cap  == 4);

    /* Can use again after free */
    EXPECT(smallvec_int_push(&v, 7));
    EXPECT(v.len == 1);

    /* NULL-safe */
    smallvec_int_free(NULL);
}

/* ── inline invariant ────────────────────────────────────────────────────── */
static void test_inline_invariant(void)
{
    smallvec_int v = smallvec_int_init();

    /* Before spill: the active buffer is inline_buf */
    EXPECT(smallvec_int_data(&v) == v.inline_buf);
    smallvec_int_push(&v, 1);
    EXPECT(smallvec_int_data(&v) == v.inline_buf);
    smallvec_int_push(&v, 2);
    EXPECT(smallvec_int_data(&v) == v.inline_buf);
    smallvec_int_push(&v, 3);
    EXPECT(smallvec_int_data(&v) == v.inline_buf);
    smallvec_int_push(&v, 4); /* still inline at cap */
    EXPECT(smallvec_int_data(&v) == v.inline_buf && v.using_inline == true);

    /* After spill: the active buffer is the spill buffer, data */
    smallvec_int_push(&v, 5);
    EXPECT(v.data != v.inline_buf && v.using_inline == false);

    smallvec_int_free(&v);
}

/* ── as_vec interop ──────────────────────────────────────────────────────── */
static void test_as_vec(void)
{
    smallvec_int v = smallvec_int_init();
    smallvec_int_push(&v, 10);
    smallvec_int_push(&v, 20);
    smallvec_int_push(&v, 30);

    vec_int vv = smallvec_int_as_vec(&v);
    /* Borrowed view — same buffer, same capacity */
    EXPECT(vv.data == smallvec_int_data(&v));
    EXPECT(vv.cap  == v.cap);
    /* VERIFY-053 C5: the view holds v's elements. It read len 0 before,
       which this test asserted, contrary to the header's "pass a
       smallvec's contents to any API that accepts a vec". */
    EXPECT(vv.len  == 3);
    EXPECT(vv.data[0] == 10 && vv.data[2] == 30);
}

/* ── VERIFY-053 C3: by-value construction and copies ─────────────────────── */
/* smallvec_init() returned a struct whose data pointed at inline_buf in
 * init's own frame: every use after return was undefined (a plain -O2 build
 * segfaulted on the quick start), and the tests carried a "fixup" line after
 * each init. Now the active buffer is derived from the struct. */
static bool smallvec_int_set_check_(smallvec_int* c)
{
    int out = 0;
    return smallvec_int_pop(c, &out) && out == 3 &&
           smallvec_int_push(c, 9) && smallvec_int_push(c, 8);
}

static smallvec_int make_three_(void)
{
    smallvec_int v = smallvec_int_init();
    smallvec_int_push(&v, 1);
    smallvec_int_push(&v, 2);
    smallvec_int_push(&v, 3);
    return v;                                 /* returned by value, inline */
}

static void test_by_value_and_copy(void)
{
    smallvec_int v = make_three_();
    int x = 0;
    EXPECT(smallvec_int_len(&v) == 3);
    EXPECT(smallvec_int_get(&v, 2, &x) && x == 3);
    EXPECT(smallvec_int_data(&v) == v.inline_buf);

    smallvec_int c = v;                       /* a copy of an inline smallvec */
    EXPECT(smallvec_int_set_check_(&c));
    EXPECT(smallvec_int_get(&v, 0, &x) && x == 1);   /* the original unchanged */
    EXPECT(smallvec_int_data(&c) == c.inline_buf);
}

/* ── Point struct instantiation ──────────────────────────────────────────── */
static void test_point(void)
{
    smallvec_Point v = smallvec_Point_init();
    EXPECT(v.cap == 2 && v.using_inline == true);

    Point p1 = {1, 2};
    Point p2 = {3, 4};
    EXPECT(smallvec_Point_push(&v, p1));
    EXPECT(smallvec_Point_push(&v, p2));
    EXPECT(v.using_inline == true && v.len == 2);

    /* 3rd push spills */
    Point p3 = {5, 6};
    EXPECT(smallvec_Point_push(&v, p3));
    EXPECT(v.using_inline == false && v.len == 3 && v.cap == 4);

    Point out = {0, 0};
    EXPECT(smallvec_Point_get(&v, 0, &out) && out.x == 1 && out.y == 2);
    EXPECT(smallvec_Point_get(&v, 2, &out) && out.x == 5 && out.y == 6);

    Point popped = {0, 0};
    EXPECT(smallvec_Point_pop(&v, &popped) && popped.x == 5 && popped.y == 6);

    smallvec_Point_free(&v);
    v.data = v.inline_buf;
    EXPECT(v.using_inline == true);
}

/* ── CANON_LIFETIME_DEBUG: lifetime token semantics ──────────────────────── *
 *
 * These tests exercise the (id, open) lifetime token embedded on each
 * smallvec_int instance when CANON_LIFETIME_DEBUG is defined. They verify
 * state-level invariants directly on v.lt — they do NOT construct borrows
 * or trigger lifetime_assert_valid. The borrow-side validation path
 * (fires require_msg) is covered in test/semantics/borrow_test.c.
 *
 * Contract per the file docblock:
 *   - init / init_arena open the lifetime: lt.open == true, lt.id set
 *     to v's address.
 *   - spill restamps lt.id UNCONDITIONALLY — the buffer always moves at
 *     spill time, so no old/new pointer check is needed. spill happens
 *     at most once per smallvec.
 *   - clear does NOT touch lt — buffer is unchanged, borrows are still
 *     valid addresses (substrate does not catch use-of-removed-element).
 *   - free closes lt, then re-opens it via the embedded init() call. The
 *     final state is lt.open == true with a freshly-stamped id that
 *     differs from the pre-free id — any borrow that captured the
 *     pre-free id fails the lifetime check.
 */

#ifdef CANON_LIFETIME_DEBUG

static void test_lifetime_init_opens_token(void)
{
    smallvec_int v = smallvec_int_init();
    EXPECT(v.lt.open == true);
    EXPECT(v.lt.id != REGION_ID_STATIC);
    /* No free needed — still inline. */
}

static void test_lifetime_init_arena_opens_token(void)
{
    u8    abuf[256];
    Arena arena;
    arena_init(&arena, abuf, sizeof(abuf));

    smallvec_int v = smallvec_int_init_arena(&arena);
    EXPECT(v.lt.open == true);
    EXPECT(v.lt.id != REGION_ID_STATIC);
    EXPECT(v.arena == &arena);
    /* No free needed — still inline; arena reset is caller's job. */
}

static void test_lifetime_spill_restamps_id(void)
{
    /* Fill inline buffer, then force spill on the 5th push. spill is the
     * one and only restamp event in smallvec's lifecycle. */
    smallvec_int v = smallvec_int_init();
    region_id_t before = v.lt.id;

    for (int i = 0; i < 4; i++) {
        EXPECT(smallvec_int_push(&v, i));
    }
    /* Pre-spill: still using inline buffer, id unchanged. */
    EXPECT(v.using_inline == true);
    EXPECT(v.lt.id == before);
    EXPECT(v.lt.open == true);

    /* 5th push triggers spill. spill is unconditional — the buffer
     * always moves (inline_buf address ≠ heap address). Restamp fires. */
    EXPECT(smallvec_int_push(&v, 4));
    EXPECT(v.using_inline == false);
    EXPECT(v.lt.id != before);
    EXPECT(v.lt.open == true);    /* spill recycles, does not close */

    smallvec_int_free(&v);
}

static void test_lifetime_clear_preserves_id(void)
{
    /* Clear must not touch lt.id. The substrate is honest that it does
     * not catch use-of-removed-element. This test documents that contract
     * — if a future refactor accidentally restamps on clear, this fires. */
    smallvec_int v = smallvec_int_init();
    smallvec_int_push(&v, 1);
    smallvec_int_push(&v, 2);
    region_id_t before = v.lt.id;
    smallvec_int_clear(&v);
    EXPECT(v.lt.id == before);
    EXPECT(v.lt.open == true);
    /* No free needed — still inline. */
}

static void test_lifetime_free_closes_then_reopens(void)
{
    /* free closes the lifetime and then re-opens it via the embedded
     * init() call. After free, lt.open == true and lt.id has changed
     * relative to the pre-free value — a borrow that captured the
     * pre-free id sees a different id on the next read. */
    smallvec_int v = smallvec_int_init();

    /* Force spill so the heap-free path is exercised. */
    for (int i = 0; i < 5; i++) {
        EXPECT(smallvec_int_push(&v, i));
    }
    EXPECT(v.using_inline == false);

    region_id_t before_free = v.lt.id;

    smallvec_int_free(&v);

    /* free → close → re-init → open: lt.open ends up true. */
    EXPECT(v.lt.open == true);

    /* Pre-free id was (orig_address_id XOR golden_ratio) after spill's
     * restamp. Post-free id was stamped inside init()'s local frame and
     * then copied into v by struct-assignment, so its exact numeric value
     * isn't a stable part of the contract — what matters is that it
     * differs from the pre-free id. This is the property a borrow's
     * lifetime check depends on: stale captured IDs no longer match after
     * free. */
    EXPECT(v.lt.id != before_free);
}

#endif /* CANON_LIFETIME_DEBUG */

/* ── Suppress unused ─────────────────────────────────────────────────────── */
static void smallvec_suppress_unused(void)
{
    (void)smallvec_int_spill;
    (void)smallvec_Point_spill;
    (void)smallvec_Point_as_vec; /* exercised indirectly via suppress; Point path tested in test_point */

    /* Point functions not exercised in test_point */
    (void)smallvec_Point_len;
    (void)smallvec_Point_capacity;
    (void)smallvec_Point_is_empty;
    (void)smallvec_Point_using_inline;
    (void)smallvec_Point_get_unchecked;
    (void)smallvec_Point_data;
    (void)smallvec_Point_first;
    (void)smallvec_Point_last;
    (void)smallvec_Point_insert;
    (void)smallvec_Point_remove;
    (void)smallvec_Point_extend;
    (void)smallvec_Point_clear;
    (void)smallvec_Point_init_arena;

    /* Lifetime helpers — exercised under CANON_LIFETIME_DEBUG only.
     * Reference them unconditionally so release builds don't warn
     * about unused inlines either. */
    (void)smallvec_int_lifetime_open_;
    (void)smallvec_int_lifetime_restamp_;
    (void)smallvec_int_lifetime_close_;
    (void)smallvec_Point_lifetime_open_;
    (void)smallvec_Point_lifetime_restamp_;
    (void)smallvec_Point_lifetime_close_;
}

/* ── Unit test entry point ───────────────────────────────────────────────── */
/* ── VERIFY-385: _free() leaves the vector the arena it spills into ─────── */
/* It was lost, and the next spill was a malloc() that nobody frees. */
static void test_free_keeps_the_arena(void)
{
    static u8 memory[1024];
    Arena arena;
    smallvec_int v;
    usize used;
    int   i;
    arena_init(&arena, memory, sizeof memory);
    v = smallvec_int_init_arena(&arena);
    for (i = 0; i < 6; i++) { EXPECT(smallvec_int_push(&v, i)); }
    used = arena.offset;
    EXPECT(used > 0u);
    smallvec_int_free(&v);
    EXPECT(v.arena == &arena);
    EXPECT(smallvec_int_len(&v) == 0u && smallvec_int_using_inline(&v));
    for (i = 0; i < 6; i++) { EXPECT(smallvec_int_push(&v, i)); }
    EXPECT(arena.offset > used);                      /* from the arena again */
    smallvec_int_free(&v);
}

/* A wrong use of each function that asks, by its message. */
static void test_contracts_fire(void)
{
    static smallvec_int v;
    static u8           buf[256];
    static Arena        arena;
    #define NO_VEC FIRES_NULL(smallvec_int*)
    arena_init(&arena, buf, sizeof buf);
    v = smallvec_int_init_arena(&arena);
    EXPECT_FIRES((void)smallvec_int_init_arena(FIRES_NULL(Arena*)), "smallvec_int_init_arena: arena cannot be NULL");
    EXPECT_ENSURES((void)smallvec_int_get_unchecked(NO_VEC, 0u),    "smallvec_int_get_unchecked: v cannot be NULL");
    EXPECT_ENSURES((void)smallvec_int_get_unchecked(&v, 0u),        "smallvec_int_get_unchecked: index out of bounds");
    EXPECT_ENSURES((void)smallvec_int_spill(NO_VEC, 8u),            "smallvec_int_spill: v cannot be NULL");
    EXPECT_FIRES((void)smallvec_int_as_vec(NO_VEC),                 "smallvec_int_as_vec: v cannot be NULL");
    EXPECT(smallvec_int_spill(&v, 8u));
    EXPECT_ENSURES((void)smallvec_int_spill(&v, 16u),               "smallvec_int_spill: not using inline buffer");
    smallvec_int_free(&v);
    #undef NO_VEC
}

int main(void)
{
    (void)smallvec_suppress_unused;

    test_init();
    test_by_value_and_copy();
    test_init_arena();
    test_push_inline();
    test_spill_heap();
    test_spill_arena();
    test_pop();
    test_get();
    test_data_first_last();
    test_insert();
    test_remove();
    test_extend();
    test_against_an_array();
    test_no_room_to_spill();
    test_extend_by_many();
    test_extend_count_refused();
    test_clear();
    test_free();
    test_as_vec();
    test_inline_invariant();
    test_point();

#ifdef CANON_LIFETIME_DEBUG
    test_lifetime_init_opens_token();
    test_lifetime_init_arena_opens_token();
    test_lifetime_spill_restamps_id();
    test_lifetime_clear_preserves_id();
    test_lifetime_free_closes_then_reopens();
#endif

    test_free_keeps_the_arena();
    test_contracts_fire();

    if (g_failed == 0) {
        printf("OK  smallvec_test  (all assertions passed)\n");
        return 0;
    }
    fprintf(stderr,
            "FAILED  smallvec_test  (%d assertion(s) failed)\n", g_failed);
    return 1;
}

#else /* CANON_FUZZING */

/* ════════════════════════════════════════════════════════════════════════════
   Fuzz entry point
   ════════════════════════════════════════════════════════════════════════════ */

/*
 * Invariant note: using_inline is ONLY guaranteed to be true while
 * ref_count <= INLINE_CAP AND no spill has happened yet.
 * After spill, using_inline stays false even if len drops back to 0.
 * The reference model tracks this with a separate `spilled` flag.
 */

static void smallvec_fuzz_suppress_unused(void)
{
    (void)smallvec_int_spill;
    (void)smallvec_int_init_arena;
    (void)smallvec_int_capacity;
    (void)smallvec_int_using_inline;
    (void)smallvec_int_get_unchecked;
    (void)smallvec_int_data;
    (void)smallvec_int_first;
    (void)smallvec_int_last;
    (void)smallvec_int_insert;
    (void)smallvec_int_remove;
    (void)smallvec_int_extend;
    (void)smallvec_int_as_vec;
    (void)smallvec_int_lifetime_open_;
    (void)smallvec_int_lifetime_restamp_;
    (void)smallvec_int_lifetime_close_;

    (void)smallvec_Point_init;
    (void)smallvec_Point_init_arena;
    (void)smallvec_Point_spill;
    (void)smallvec_Point_len;
    (void)smallvec_Point_capacity;
    (void)smallvec_Point_is_empty;
    (void)smallvec_Point_using_inline;
    (void)smallvec_Point_get;
    (void)smallvec_Point_get_unchecked;
    (void)smallvec_Point_data;
    (void)smallvec_Point_first;
    (void)smallvec_Point_last;
    (void)smallvec_Point_push;
    (void)smallvec_Point_pop;
    (void)smallvec_Point_insert;
    (void)smallvec_Point_remove;
    (void)smallvec_Point_extend;
    (void)smallvec_Point_clear;
    (void)smallvec_Point_free;
    (void)smallvec_Point_as_vec;
    (void)smallvec_Point_lifetime_open_;
    (void)smallvec_Point_lifetime_restamp_;
    (void)smallvec_Point_lifetime_close_;
}

/*
 * Fuzz a single smallvec_int (INLINE_CAP=4) against a reference model.
 *
 * Reference model: fixed int array + count.
 *
 * Input layout — each byte is one operation:
 *   high nibble: op (0–4)
 *   low  nibble: aux value (0–15)
 *
 * Operations:
 *   0 — push(aux)          if ref_count < REF_MAX
 *   1 — pop()              if ref_count > 0
 *   2 — get(aux % len)     verify value matches ref
 *   3 — clear()            ref_count = 0
 *   4 — free()+reinit()    ref_count = 0; spilled = false
 *
 * Invariants after every op:
 *   - len() == ref_count
 *   - is_empty() == (ref_count == 0)
 *   - get(i) == ref[i] for all i in [0, ref_count)
 */

#define FUZZ_INLINE_CAP 4
#define FUZZ_REF_MAX    (FUZZ_INLINE_CAP * 2)  /* post-spill cap */

int LLVMFuzzerTestOneInput(const u8* data, usize size)
{
    (void)smallvec_fuzz_suppress_unused;

    smallvec_int v = smallvec_int_init();

    int    ref[FUZZ_REF_MAX];
    usize  ref_count = 0;
    memset(ref, 0, sizeof(ref));

    #define CHECK_INVARIANTS()                                               \
        do {                                                                 \
            if (smallvec_int_len(&v) != ref_count)   __builtin_trap();      \
            if (smallvec_int_is_empty(&v) != (ref_count == 0)) __builtin_trap(); \
            for (usize _k = 0; _k < ref_count; _k++) {                      \
                int _val = 0;                                                \
                if (!smallvec_int_get(&v, _k, &_val)) __builtin_trap();     \
                if (_val != ref[_k])                   __builtin_trap();     \
            }                                                                \
        } while (0)

    CHECK_INVARIANTS();

    for (usize i = 0; i < size; i++) {
        u8   byte = data[i];
        u8   op   = (u8)(byte >> 4u) % 5u;
        int  aux  = (int)(byte & 0x0Fu);

        switch (op) {
            case 0: { /* push — only when ref has room */
                if (ref_count < FUZZ_REF_MAX) {
                    bool ok = smallvec_int_push(&v, aux);
                    if (ok) ref[ref_count++] = aux;
                    /* push can return false when post-spill cap is full;
                     * that's valid — ref_count stays in sync */
                }
                break;
            }
            case 1: { /* pop */
                int out = 0;
                bool ok = smallvec_int_pop(&v, &out);
                if (ok) {
                    if (ref_count == 0)             __builtin_trap();
                    if (out != ref[ref_count - 1])  __builtin_trap();
                    ref_count--;
                } else {
                    if (ref_count != 0)             __builtin_trap();
                }
                break;
            }
            case 2: { /* get */
                if (ref_count > 0) {
                    usize idx = (usize)aux % ref_count;
                    int   out = 0;
                    if (!smallvec_int_get(&v, idx, &out)) __builtin_trap();
                    if (out != ref[idx])                  __builtin_trap();
                }
                break;
            }
            case 3: { /* clear */
                smallvec_int_clear(&v);
                ref_count = 0;
                break;
            }
            case 4: { /* free + reinit */
                smallvec_int_free(&v);
                v = smallvec_int_init();
                v.data = v.inline_buf;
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
    #undef FUZZ_INLINE_CAP

    smallvec_int_free(&v);
    return 0;
}

#endif /* CANON_FUZZING */
