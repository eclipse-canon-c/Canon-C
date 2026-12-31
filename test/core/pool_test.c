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
 * @file pool_test.c
 * @brief Tests for pool.h — fixed-size object pool allocator
 *
 * Covers:
 *   - pool_init: basic setup, arena reservation, failure cases
 *   - pool_init from an UNALIGNED arena offset (regression: base_mark must be
 *     the post-padding data start, not the pre-padding mark)
 *   - pool_alloc: sequential allocation, exhaustion, NULL pool
 *   - pool_alloc_zero: memory is zeroed
 *   - pool_try_alloc / pool_try_alloc_zero: bool return variants
 *   - pool_get / pool_get_const: bounds-checked index access
 *   - pool_reset: fast reset, reuse after reset
 *   - pool_reset_secure: wipes allocated object memory
 *   - Query: pool_used, pool_capacity, pool_remaining,
 *            pool_is_full, pool_is_empty, pool_object_size,
 *            pool_memory_used, pool_memory_reserved
 *   - Byte views: pool_as_bytes, pool_reserved_bytes
 *   - Type-safe macros: pool_init_type, pool_alloc_type,
 *     pool_alloc_type_zero, pool_get_type, pool_get_type_const
 *   - Multiple pools from the same arena
 *   - CANON_LIFETIME_DEBUG: lifetime ID stamping and restamping on reset
 *
 * Fuzz entry point (CANON_FUZZING):
 *   - Feeds random allocation counts and object sizes into the pool,
 *     plus a random pre-pad of the backing arena so the pool's base_mark
 *     is exercised at every alignment, verifying no crash, no out-of-bounds
 *     access, and correct state.
 */

/* Must be defined in exactly one TU before including contract.h (via pool.h) */
#define CANON_CONTRACT_IMPL
#include "core/pool.h"

#include <stdio.h>
#include <string.h>

#include "test/support/fires.h"

/* ── Harness ─────────────────────────────────────────────────────────────── */

#ifndef CANON_FUZZING

static int g_failed = 0;

#define EXPECT(cond)                                             \
    do {                                                         \
        if (!(cond)) {                                           \
            fprintf(stderr, "FAIL %s:%d  %s\n",                 \
                    __FILE__, __LINE__, #cond);                  \
            g_failed++;                                          \
        }                                                        \
    } while (0)

#define EXPECT_NOT_NULL(ptr)                                     \
    do {                                                         \
        if ((ptr) == NULL) {                                     \
            fprintf(stderr, "FAIL %s:%d  %s != NULL\n",         \
                    __FILE__, __LINE__, #ptr);                   \
            g_failed++;                                          \
            return;                                              \
        }                                                        \
    } while (0)

/* ── Helpers ─────────────────────────────────────────────────────────────── */

#define ARENA_SIZE ((usize)4096)

static u8    g_buf[ARENA_SIZE];
static Arena g_arena;
static Pool  g_pool;

static void setup(void)
{
    memset(g_buf, 0xAB, ARENA_SIZE);
    arena_init(&g_arena, g_buf, ARENA_SIZE);
}

/* Simple test struct */
typedef struct {
    i32 x;
    i32 y;
} Vec2;

/* ── pool_init ───────────────────────────────────────────────────────────── */

static void test_init_basic(void)
{
    bool ok;
    setup();
    ok = pool_init(&g_pool, &g_arena, sizeof(Vec2), 16);
    EXPECT(ok);
    EXPECT(pool_capacity(&g_pool)  == 16);
    EXPECT(pool_used(&g_pool)      == 0);
    EXPECT(pool_remaining(&g_pool) == 16);
    EXPECT(pool_is_empty(&g_pool));
    EXPECT(!pool_is_full(&g_pool));
    EXPECT(pool_object_size(&g_pool) >= sizeof(Vec2));
}

static void test_init_reserves_arena_space(void)
{
    usize before;
    usize after;
    bool  ok;
    setup();
    before = arena_used(&g_arena);
    ok     = pool_init(&g_pool, &g_arena, sizeof(Vec2), 8);
    EXPECT(ok);
    after = arena_used(&g_arena);
    EXPECT(after > before);
    EXPECT(after - before >= sizeof(Vec2) * 8);
}

static void test_init_arena_too_small(void)
{
    bool ok;
    setup();
    /* Request more than the arena can hold */
    ok = pool_init(&g_pool, &g_arena, sizeof(Vec2), ARENA_SIZE);
    EXPECT(!ok);
    /* Arena must be unchanged on failure */
    EXPECT(arena_used(&g_arena) == 0);
}

typedef struct { u8 bytes[2u * CANON_DEFAULT_ALIGN]; } Full;

static void test_init_type_macro(void)
{
    bool ok;
    setup();
    ok = pool_init_type(&g_pool, &g_arena, Vec2, 8);
    EXPECT(ok);
    EXPECT(pool_object_size(&g_pool) >= sizeof(Vec2));
    /* a type that fills its slots to the last byte has no byte more */
    ok = pool_init_type(&g_pool, &g_arena, Full, 2);
    EXPECT(ok);
    EXPECT(pool_object_size(&g_pool) == sizeof(Full));
}

static void test_init_post_arena_alloc_safe(void)
{
    /* Allocations after pool_init must not collide with pool region */
    void* extra;
    bool  ok;
    setup();
    ok = pool_init(&g_pool, &g_arena, sizeof(Vec2), 4);
    EXPECT(ok);
    extra = arena_alloc(&g_arena, 64);
    EXPECT(extra != NULL);
    /* extra must be outside the pool's reserved region */
    EXPECT((u8*)extra >= g_buf + (usize)g_pool.end_mark);
}

/* ── pool_init from an unaligned arena offset (REGRESSION) ───────────────────
 *
 * arena_alloc inserts alignment padding BEFORE the pointer it returns. If
 * pool_init captured base_mark from arena_mark() *before* the reservation
 * (the pre-pad offset) instead of from arena_alloc's returned region (the
 * post-pad data start), then with a non-aligned starting offset every pool
 * slot would sit `pad` bytes below the reserved region and the last object
 * would overrun end_mark. This test forces a non-aligned offset by doing a
 * 1-byte arena_alloc first, then verifies the last object stays within the
 * reserved region. It fails on the pre-fix code and passes on the fixed code.
 */
static void test_init_unaligned_base_no_overrun(void)
{
    void* throwaway;
    Vec2* last;
    u8*   last_end;
    u8*   region_end;
    usize i;
    bool  ok;

    setup();
    /* Push the arena offset to a deliberately odd value. */
    throwaway = arena_alloc(&g_arena, 1);
    EXPECT_NOT_NULL(throwaway);

    ok = pool_init(&g_pool, &g_arena, sizeof(Vec2), 4);
    EXPECT(ok);

    /* base_mark must be the post-pad data start: the byte at base_mark must
     * be at or after the throwaway allocation's end, never before it. */
    EXPECT((usize)g_pool.base_mark >=
           (usize)((u8*)throwaway - g_buf) + 1);

    /* Fill the pool and check the last object's end is within [base, end). */
    for (i = 0; i < 4; i++) {
        Vec2* v = pool_alloc_type(&g_pool, Vec2);
        EXPECT_NOT_NULL(v);
    }
    last = pool_get_type(&g_pool, 3, Vec2);
    EXPECT_NOT_NULL(last);

    last_end   = (u8*)last + pool_object_size(&g_pool);
    region_end = g_buf + (usize)g_pool.end_mark;
    /* The crux: no overrun of the reserved region. */
    EXPECT(last_end <= region_end);
    /* And the first slot starts exactly at base_mark. */
    EXPECT((u8*)pool_get_type(&g_pool, 0, Vec2) == g_buf + (usize)g_pool.base_mark);
}

/* ── pool_init overflow guards (MC/DC gap closure) ───────────────────────────
 *
 * These two tests exercise the overflow branches in pool_init that the
 * baseline suite never reached (gcov L283 alignment-overflow, L291
 * checked_mul-overflow — both reported "condition 0 not covered (true)").
 * Both pass valid-but-pathological sizes that satisfy the > 0 preconditions
 * yet trip the internal overflow guards, so pool_init must return false and
 * leave the arena untouched.
 */
static void test_init_object_size_alignment_overflow(void)
{
    bool ok;
    setup();
    /* mem_align(CANON_USIZE_MAX) returns CANON_USIZE_MAX (overflow sentinel),
     * so pool_init must reject at the aligned_size == CANON_USIZE_MAX guard.
     * object_size > 0 holds, so the require_msg precondition is satisfied. */
    ok = pool_init(&g_pool, &g_arena, CANON_USIZE_MAX, 1);
    EXPECT(!ok);
    EXPECT(arena_used(&g_arena) == 0);
}

static void test_init_reservation_mul_overflow(void)
{
    bool ok;
    setup();
    /* A large object_size times a large max_objects overflows usize in the
     * reservation-size computation, so checked_mul fails and pool_init must
     * return false. Both args are > 0, satisfying the preconditions. The
     * exact product overflows on both 32- and 64-bit usize: half of
     * CANON_USIZE_MAX times 4 wraps. */
    usize big = (CANON_USIZE_MAX / 2u) + 1u;
    ok = pool_init(&g_pool, &g_arena, big, 4);
    EXPECT(!ok);
    EXPECT(arena_used(&g_arena) == 0);
}

/* Exercises pool_init's post-arena_alloc NULL guard (gcov L309): pool_init's
 * own `needed > arena_remaining` check uses arena_remaining's RAW
 * (capacity - offset) figure, which does NOT account for the alignment pad
 * arena_alloc inserts before the region. From an unaligned offset there is a
 * window where pool_init's guard passes (needed <= raw remaining) but
 * arena_alloc then fails its own offset + pad + needed <= capacity check and
 * returns NULL. This test lands exactly in that window: a 65-byte arena, a
 * 1-byte throwaway alloc (offset = 1 → arena_alloc needs pad = 15), and a
 * reservation of 16 * 4 = 64 bytes. raw remaining = 65 - 1 = 64, so the
 * guard passes (64 > 64 is false); arena_alloc then computes
 * 1 + 15 + 64 = 80 > 65 and returns NULL, so pool_init must return false via
 * the line-309 guard. The arena offset is left at the 1-byte throwaway. */
static void test_init_arena_alloc_fails_after_guard(void)
{
    /* The window this test aims at is reached only if the FIRST allocation
     * lands at offset 1 exactly — which requires arena_alloc to insert no
     * padding, which requires the arena's base to be CANON_DEFAULT_ALIGN
     * aligned already.
     *
     * A plain `static u8 buf[65]` does NOT guarantee that. C99 only requires
     * alignof(unsigned char) == 1; GCC and Clang happen to over-align arrays
     * of this size to 16 bytes, so the test passed everywhere it had ever
     * run. CompCert does not over-align, and the `compcert` CI job caught it
     * on its first run: with a base at offset%16 == k > 0 the throwaway lands
     * at pad + 1 instead of 1, raw remaining drops to 64 - pad, and pool_init
     * returns false at the EARLY guard rather than at line 309 — the test
     * would still "pass" its EXPECT(!ok) while silently no longer exercising
     * the branch it exists for. The EXPECT(arena_used == 1) below is what
     * failed, and it is what makes this test self-checking; keep it.
     *
     * Align the base explicitly so the precondition is guaranteed rather
     * than inherited from a compiler's discretion. ptr_align_up is the
     * library's own primitive (ptr.h, fully proved and 100% MC/DC), so this
     * introduces no hand-rolled pointer arithmetic. */
    static u8 small_raw[65 + CANON_DEFAULT_ALIGN];
    u8*       small_buf = (u8*)ptr_align_up(small_raw, CANON_DEFAULT_ALIGN);
    Arena     small_arena;
    void*     throwaway;
    bool      ok;
    Pool      before;

    memset(small_raw, 0xAB, sizeof(small_raw));
    arena_init(&small_arena, small_buf, 65); /* capacity 65, aligned base */

    /* Precondition made explicit: an aligned base means the first alloc
     * inserts no padding, so the offset arithmetic below holds. */
    EXPECT(((uintptr_t)small_buf % CANON_DEFAULT_ALIGN) == 0u);

    /* Push offset to 1 (unaligned) → arena_alloc will insert pad = 15. */
    throwaway = arena_alloc(&small_arena, 1);
    EXPECT_NOT_NULL(throwaway);
    EXPECT(arena_used(&small_arena) == 1);   /* pad was 0 — window is open */

    /* The pool's fields set to values the call below would not write, so
     * that a write to any of them shows (VERIFY-161). */
    g_pool.arena       = &g_arena;
    g_pool.object_size = 3u;
    g_pool.capacity    = 7u;
    g_pool.used        = 5u;
    g_pool.base_mark   = 11u;
    g_pool.end_mark    = 13u;
    before = g_pool;

    /* needed = 16 * 4 = 64. raw remaining = 65 - 1 = 64 → guard passes.
     * arena_alloc: 1 + 15 + 64 = 80 > 65 → NULL → pool_init false at L309. */
    ok = pool_init(&g_pool, &small_arena, 16, 4);
    EXPECT(!ok);
    /* Only the 1-byte throwaway was consumed; the failed reservation left
     * the arena offset untouched. */
    EXPECT(arena_used(&small_arena) == 1);
    /* And the pool: a pool_init that fails writes none of its fields, as
     * its @post says (VERIFY-161). */
    EXPECT(g_pool.arena       == before.arena);
    EXPECT(g_pool.object_size == before.object_size);
    EXPECT(g_pool.capacity    == before.capacity);
    EXPECT(g_pool.used        == before.used);
    EXPECT(g_pool.base_mark   == before.base_mark);
    EXPECT(g_pool.end_mark    == before.end_mark);
}

/* ── pool_alloc ──────────────────────────────────────────────────────────── */

static void test_alloc_returns_non_null(void)
{
    void* p;
    setup();
    pool_init(&g_pool, &g_arena, sizeof(Vec2), 4);
    p = pool_alloc(&g_pool);
    EXPECT(p != NULL);
    EXPECT(pool_used(&g_pool) == 1);
}

static void test_alloc_sequential_non_overlapping(void)
{
    u8* a;
    u8* b;
    setup();
    pool_init(&g_pool, &g_arena, sizeof(Vec2), 4);
    a = (u8*)pool_alloc(&g_pool);
    b = (u8*)pool_alloc(&g_pool);
    EXPECT_NOT_NULL(a);
    EXPECT_NOT_NULL(b);
    EXPECT(b >= a + pool_object_size(&g_pool));
}

static void test_alloc_exhaustion_returns_null(void)
{
    usize i;
    void* p;
    setup();
    pool_init(&g_pool, &g_arena, sizeof(Vec2), 4);
    for (i = 0; i < 4; i++) {
        p = pool_alloc(&g_pool);
        EXPECT(p != NULL);
    }
    EXPECT(pool_is_full(&g_pool));
    EXPECT(pool_alloc(&g_pool) == NULL);
}

static void test_alloc_fills_used(void)
{
    usize i;
    setup();
    pool_init(&g_pool, &g_arena, sizeof(Vec2), 8);
    for (i = 0; i < 8; i++) pool_alloc(&g_pool);
    EXPECT(pool_used(&g_pool)      == 8);
    EXPECT(pool_remaining(&g_pool) == 0);
}

/* ── pool_alloc_zero ─────────────────────────────────────────────────────── */

static void test_alloc_zero_is_zeroed(void)
{
    Vec2* v;
    setup();
    /* poison then re-init so the pool points at poisoned memory */
    memset(g_buf, 0xAB, ARENA_SIZE);
    arena_init(&g_arena, g_buf, ARENA_SIZE);
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    v = (Vec2*)pool_alloc_zero(&g_pool);
    EXPECT_NOT_NULL(v);
    EXPECT(v->x == 0 && v->y == 0);
}

/* Exercises pool_alloc_zero's `if (p)` false branch (gcov L372): when the
 * pool is full, pool_alloc returns NULL and alloc_zero must NOT call mem_zero
 * — it returns NULL without dereferencing. */
static void test_alloc_zero_full_returns_null(void)
{
    usize i;
    void* p;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 2);
    for (i = 0; i < 2; i++) {
        p = pool_alloc_zero(&g_pool);
        EXPECT(p != NULL);
    }
    /* Pool is now full — alloc_zero must return NULL via the !p path. */
    EXPECT(pool_alloc_zero(&g_pool) == NULL);
    EXPECT(pool_used(&g_pool) == 2);
}

/* ── pool_try_alloc ──────────────────────────────────────────────────────── */

static void test_try_alloc_success(void)
{
    void* p  = NULL;
    bool  ok;
    setup();
    pool_init(&g_pool, &g_arena, sizeof(Vec2), 4);
    ok = pool_try_alloc(&g_pool, &p);
    EXPECT(ok);
    EXPECT(p != NULL);
}

static void test_try_alloc_failure(void)
{
    void* p  = NULL;
    bool  ok;
    usize i;
    setup();
    pool_init(&g_pool, &g_arena, sizeof(Vec2), 2);
    for (i = 0; i < 2; i++) pool_alloc(&g_pool);
    ok = pool_try_alloc(&g_pool, &p);
    EXPECT(!ok);
    EXPECT(p == NULL);
}

static void test_try_alloc_zero_success(void)
{
    void* p  = NULL;
    bool  ok;
    setup();
    pool_init(&g_pool, &g_arena, sizeof(Vec2), 4);
    ok = pool_try_alloc_zero(&g_pool, &p);
    EXPECT(ok);
    EXPECT(p != NULL);
}

/* Exercises the `if (out)` false branch in pool_try_alloc (gcov L386) and
 * pool_try_alloc_zero (gcov L400): passing out == NULL must still allocate
 * and return the success bool, just without writing through the null out. */
static void test_try_alloc_null_out(void)
{
    bool ok;
    setup();
    pool_init(&g_pool, &g_arena, sizeof(Vec2), 4);
    ok = pool_try_alloc(&g_pool, NULL);
    EXPECT(ok);
    EXPECT(pool_used(&g_pool) == 1);
}

static void test_try_alloc_zero_null_out(void)
{
    bool ok;
    setup();
    pool_init(&g_pool, &g_arena, sizeof(Vec2), 4);
    ok = pool_try_alloc_zero(&g_pool, NULL);
    EXPECT(ok);
    EXPECT(pool_used(&g_pool) == 1);
}

/* ── pool_get ────────────────────────────────────────────────────────────── */

static void test_get_returns_correct_slot(void)
{
    Vec2* a;
    Vec2* b;
    Vec2* got;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    a = pool_alloc_type(&g_pool, Vec2);
    b = pool_alloc_type(&g_pool, Vec2);
    EXPECT_NOT_NULL(a);
    EXPECT_NOT_NULL(b);
    a->x = 10; a->y = 20;
    b->x = 30; b->y = 40;
    got = pool_get_type(&g_pool, 0, Vec2);
    EXPECT_NOT_NULL(got);
    EXPECT(got->x == 10 && got->y == 20);
    got = pool_get_type(&g_pool, 1, Vec2);
    EXPECT_NOT_NULL(got);
    EXPECT(got->x == 30 && got->y == 40);
}

static void test_get_out_of_bounds_returns_null(void)
{
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    pool_alloc(&g_pool);
    EXPECT(pool_get(&g_pool, 1)  == NULL);   /* used == 1, index 1 OOB */
    EXPECT(pool_get(&g_pool, 99) == NULL);
}

static void test_get_null_pool_returns_null(void)
{
    EXPECT(pool_get(NULL, 0) == NULL);
}

static void test_get_const_returns_correct_slot(void)
{
    Vec2*       v;
    const Vec2* got;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    v = pool_alloc_type(&g_pool, Vec2);
    EXPECT_NOT_NULL(v);
    v->x = 7; v->y = 8;
    got = pool_get_type_const(&g_pool, 0, Vec2);
    EXPECT_NOT_NULL(got);
    EXPECT(got->x == 7 && got->y == 8);
}

/* Exercises pool_get_const's null-pool (gcov L464 cond 0) and OOB (cond 2)
 * outcomes, mirroring test_get_null_pool_returns_null and
 * test_get_out_of_bounds_returns_null, which previously only covered the
 * non-const pool_get. test_pool_never_made has a pool without an arena, the
 * condition between the two. */
static void test_get_const_null_and_oob_return_null(void)
{
    setup();
    EXPECT(pool_get_const(NULL, 0) == NULL);      /* null pool */
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    pool_alloc(&g_pool);
    EXPECT(pool_get_const(&g_pool, 1)  == NULL);  /* used == 1, index 1 OOB */
    EXPECT(pool_get_const(&g_pool, 99) == NULL);
}

/* ── pool_reset ──────────────────────────────────────────────────────────── */

static void test_reset_clears_used(void)
{
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    pool_alloc(&g_pool);
    pool_alloc(&g_pool);
    pool_reset(&g_pool);
    EXPECT(pool_used(&g_pool)      == 0);
    EXPECT(pool_remaining(&g_pool) == 4);
    EXPECT(pool_is_empty(&g_pool));
}

static void test_reset_allows_reuse(void)
{
    Vec2* a;
    Vec2* b;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    a = pool_alloc_type(&g_pool, Vec2);
    EXPECT_NOT_NULL(a);
    pool_reset(&g_pool);
    b = pool_alloc_type(&g_pool, Vec2);
    EXPECT_NOT_NULL(b);
    /* After reset the first slot is reused — same address */
    EXPECT(b == a);
}

static void test_reset_null_safe(void)
{
    pool_reset(NULL);
    EXPECT(1);
}

/* Reset must preserve base_mark/end_mark even when the pool was created at an
 * unaligned offset. */
static void test_reset_unaligned_base_stable(void)
{
    void*     throwaway;
    ArenaMark base_before;
    ArenaMark end_before;
    Vec2*     a;
    Vec2*     b;
    setup();
    throwaway = arena_alloc(&g_arena, 1);
    EXPECT_NOT_NULL(throwaway);
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    base_before = g_pool.base_mark;
    end_before  = g_pool.end_mark;
    a = pool_alloc_type(&g_pool, Vec2);
    EXPECT_NOT_NULL(a);
    pool_reset(&g_pool);
    EXPECT(g_pool.base_mark == base_before);
    EXPECT(g_pool.end_mark  == end_before);
    b = pool_alloc_type(&g_pool, Vec2);
    EXPECT_NOT_NULL(b);
    EXPECT(b == a);  /* same slot reused at same address */
}

/* ── pool_reset_secure ───────────────────────────────────────────────────── */

static void test_reset_secure_wipes_memory(void)
{
    Vec2* v;
    u8*   raw;
    usize i;
    usize obj_size;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    v = pool_alloc_type(&g_pool, Vec2);
    EXPECT_NOT_NULL(v);
    v->x = 0x12345678;
    v->y = 0x9ABCDEF0;
    raw      = (u8*)v;
    obj_size = pool_object_size(&g_pool);
    pool_reset_secure(&g_pool);
    EXPECT(pool_used(&g_pool) == 0);
    for (i = 0; i < obj_size; i++) EXPECT(raw[i] == 0);
}

static void test_reset_secure_null_safe(void)
{
    pool_reset_secure(NULL);
    EXPECT(1);
}

/* Exercises pool_reset_secure's empty-pool path (gcov L644 cond 2): a
 * non-null pool with used == 0 must route through the early pool_reset
 * branch without calling mem_secure_zero. The baseline only covered the
 * used > 0 secure-wipe path (test_reset_secure_wipes_memory). */
static void test_reset_secure_empty_pool(void)
{
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    pool_reset_secure(&g_pool);                   /* used == 0 → early path */
    EXPECT(pool_used(&g_pool) == 0);
    EXPECT(pool_is_empty(&g_pool));
    EXPECT(pool_alloc(&g_pool) != NULL);          /* still usable after */
}

/* ── query functions ─────────────────────────────────────────────────────── */

static void test_query_null_safe(void)
{
    EXPECT(pool_used(NULL)            == 0);
    EXPECT(pool_capacity(NULL)        == 0);
    EXPECT(pool_remaining(NULL)       == 0);
    EXPECT(pool_is_full(NULL)         == true);
    EXPECT(pool_is_empty(NULL)        == true);
    EXPECT(pool_object_size(NULL)     == 0);
    EXPECT(pool_memory_used(NULL)     == 0);
    EXPECT(pool_memory_reserved(NULL) == 0);
}

static void test_query_memory_used(void)
{
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 8);
    pool_alloc(&g_pool);
    pool_alloc(&g_pool);
    EXPECT(pool_memory_used(&g_pool)     == pool_object_size(&g_pool) * 2);
    EXPECT(pool_memory_reserved(&g_pool) == pool_object_size(&g_pool) * 8);
}

static void test_query_remaining_decreases(void)
{
    usize before;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 8);
    before = pool_remaining(&g_pool);
    pool_alloc(&g_pool);
    EXPECT(pool_remaining(&g_pool) == before - 1);
    EXPECT(pool_used(&g_pool) + pool_remaining(&g_pool) == pool_capacity(&g_pool));
}

/* Exercises pool_is_empty's false outcomes (gcov L510): the baseline only
 * called pool_is_empty on empty pools (post-init / post-reset), leaving the
 * (non-null, used != 0) vector unexercised — the single vector needed for
 * BOTH conditions' independence under masking MC/DC. One call closes both. */
static void test_is_empty_false_when_used(void)
{
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    pool_alloc(&g_pool);
    EXPECT(!pool_is_empty(&g_pool));
    EXPECT(pool_used(&g_pool) == 1);
}

/* ── byte views ──────────────────────────────────────────────────────────── */

static void test_as_bytes_empty(void)
{
    bytes_t b;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    b = pool_as_bytes(&g_pool);
    EXPECT(b.ptr == NULL && b.len == 0);
}

static void test_as_bytes_after_alloc(void)
{
    bytes_t b;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    pool_alloc(&g_pool);
    pool_alloc(&g_pool);
    b = pool_as_bytes(&g_pool);
    EXPECT(b.ptr != NULL);
    EXPECT(b.len == pool_object_size(&g_pool) * 2);
}

static void test_reserved_bytes(void)
{
    bytes_t b;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    b = pool_reserved_bytes(&g_pool);
    EXPECT(b.ptr != NULL);
    EXPECT(b.len == pool_object_size(&g_pool) * 4);
}

static void test_as_bytes_null_safe(void)
{
    bytes_t b = pool_as_bytes(NULL);
    EXPECT(b.ptr == NULL && b.len == 0);
}

/* Exercises pool_reserved_bytes's null-pool outcome (gcov L557 cond 0),
 * mirroring test_as_bytes_null_safe for pool_as_bytes. test_pool_never_made
 * has a pool without an arena. */
static void test_reserved_bytes_null_safe(void)
{
    bytes_t b = pool_reserved_bytes(NULL);
    EXPECT(b.ptr == NULL && b.len == 0);
}

/* ── multiple pools from same arena ─────────────────────────────────────── */

static void test_two_pools_same_arena(void)
{
    Pool  pool_a;
    Pool  pool_b = {0};
    Vec2* va;
    i32*  vb;
    bool  ok_a;
    bool  ok_b;
    setup();
    ok_a = pool_init_type(&pool_a, &g_arena, Vec2, 4);
    ok_b = pool_init_type(&pool_b, &g_arena, i32,  8);
    EXPECT(ok_a && ok_b);
    va = pool_alloc_type(&pool_a, Vec2);
    vb = pool_alloc_type(&pool_b, i32);
    EXPECT_NOT_NULL(va);
    EXPECT_NOT_NULL(vb);
    va->x = 1; va->y = 2;
    *vb   = 99;
    EXPECT(va->x == 1 && va->y == 2);
    EXPECT(*vb == 99);
    /* regions must not overlap */
    EXPECT((u8*)vb >= (u8*)va + pool_object_size(&pool_a) * 4 ||
           (u8*)va >= (u8*)vb + pool_object_size(&pool_b) * 8);
}

/* A reset empties its pool and touches nothing else of the arena: neither what
 * was allocated after the pool, nor another pool (VERIFY-385: it released
 * both, whose memory the arena then gave out again). */
static void test_reset_leaves_the_rest_of_the_arena(void)
{
    Pool  first;
    Pool  second;
    i32*  in_second;
    i32*  after;
    i32*  later;
    usize used;
    setup();
    EXPECT(pool_init_type(&first,  &g_arena, i32, 4));
    EXPECT(pool_init_type(&second, &g_arena, i32, 4));
    EXPECT_NOT_NULL(pool_alloc(&first));
    in_second = pool_alloc_type(&second, i32);
    after     = arena_alloc_type(&g_arena, i32);
    EXPECT_NOT_NULL(in_second);
    EXPECT_NOT_NULL(after);
    *in_second = 99;
    *after     = 7;
    used = arena_used(&g_arena);

    pool_reset(&first);
    EXPECT(pool_is_empty(&first));
    EXPECT(arena_used(&g_arena) == used);
    later = arena_alloc_type(&g_arena, i32);
    EXPECT_NOT_NULL(later);
    *later = 1;
    EXPECT(*in_second == 99 && *after == 7);
    EXPECT(pool_get_type(&second, 0, i32) == in_second);

    pool_reset_secure(&second);              /* the same, and its own bytes */
    EXPECT(*in_second == 0 && *after == 7 && *later == 1);
    EXPECT(pool_alloc(&first) != NULL && pool_alloc(&second) == (void*)in_second);
}

/* A secure reset zeroes the whole region, slots that an earlier plain reset
 * freed among them (VERIFY-385: those kept their bytes). */
static void test_reset_secure_after_a_plain_one(void)
{
    u8*   slot;
    usize i;
    usize left = 0u;
    setup();
    EXPECT(pool_init_type(&g_pool, &g_arena, Vec2, 4));
    slot = (u8*)pool_alloc(&g_pool);
    EXPECT_NOT_NULL(slot);
    memset(slot, 0x5A, pool_object_size(&g_pool));
    pool_reset(&g_pool);
    EXPECT(slot[0] == 0x5A);
    pool_reset_secure(&g_pool);
    for (i = 0; i < pool_memory_reserved(&g_pool); i++) { left += (usize)(slot[i] != 0u); }
    EXPECT(left == 0u);
}

/* Once the arena was reset, or rolled back, below the pool's end, its slots may
 * be someone else's: every call that hands one out says so (VERIFY-385: none
 * did, and the check that pool_get had could not fail). */
static void test_arena_reset_below_the_pool_fires(void)
{
    static Pool pool;
    ArenaMark   before;
    setup();
    before = arena_mark(&g_arena);
    EXPECT(pool_init_type(&pool, &g_arena, Vec2, 4));
    EXPECT_NOT_NULL(pool_alloc(&pool));
    EXPECT_SILENT((void)pool_get(&pool, 0));
    arena_reset_to(&g_arena, before);
    EXPECT_FIRES((void)pool_alloc(&pool),           "pool_alloc: the arena was reset below the pool");
    EXPECT_FIRES((void)pool_get(&pool, 0),          "pool_get: the arena was reset below the pool");
    EXPECT_FIRES((void)pool_get_const(&pool, 0),    "pool_get_const: the arena was reset below the pool");
    EXPECT_FIRES((void)pool_as_bytes(&pool),        "pool_as_bytes: the arena was reset below the pool");
    EXPECT_FIRES((void)pool_as_cbytes(&pool),       "pool_as_cbytes: the arena was reset below the pool");
    EXPECT_FIRES((void)pool_reserved_bytes(&pool),  "pool_reserved_bytes: the arena was reset below the pool");
    EXPECT_FIRES((void)pool_reserved_cbytes(&pool), "pool_reserved_cbytes: the arena was reset below the pool");
    EXPECT_FIRES(pool_reset(&pool),                 "pool_reset: the arena was reset below the pool");
    EXPECT_FIRES(pool_reset_secure(&pool),          "pool_reset_secure: the arena was reset below the pool");
    EXPECT(pool_init_type(&pool, &g_arena, Vec2, 4));       /* made anew */
    EXPECT_SILENT((void)pool_alloc(&pool));
}

/* ── type-safe macro round-trip ─────────────────────────────────────────── */

static void test_type_macro_round_trip(void)
{
    Vec2* w;
    Vec2* got;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 8);
    w = pool_alloc_type_zero(&g_pool, Vec2);
    EXPECT_NOT_NULL(w);
    EXPECT(w->x == 0 && w->y == 0);
    w->x = 42; w->y = 99;
    got = pool_get_type(&g_pool, 0, Vec2);
    EXPECT_NOT_NULL(got);
    EXPECT(got->x == 42 && got->y == 99);
}

/* ── CANON_LIFETIME_DEBUG: lifetime token semantics ──────────────────────── *
 *
 * These tests exercise the (id, open) lifetime token embedded on the Pool
 * when CANON_LIFETIME_DEBUG is defined. They verify state-level invariants
 * directly on g_pool.lt — they do NOT construct borrows or trigger
 * lifetime_assert_valid. The borrow-side validation path (fires require_msg
 * after reset) is covered in test/semantics/borrow_test.c.
 *
 *   - pool_init opens the lifetime: lt.open == true, lt.id is set.
 *   - pool_reset re-stamps lt.id: new ID differs from old ID.
 *   - pool_reset_secure also re-stamps lt.id.
 *
 * There is no pool_reset_to equivalent (pool has no rollback API), so no
 * preserve-on-rollback test is needed — unlike arena.
 */

#ifdef CANON_LIFETIME_DEBUG

static void test_lifetime_init_opens_token(void)
{
    region_id_t before;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    EXPECT(g_pool.lt.open == true);
    EXPECT(g_pool.lt.id != REGION_ID_STATIC);
    before = g_pool.lt.id;
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    EXPECT(g_pool.lt.id != before);            /* a new one each time it is opened */
}

static void test_lifetime_reset_restamps_id(void)
{
    region_id_t before;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    before = g_pool.lt.id;
    pool_reset(&g_pool);
    EXPECT(g_pool.lt.id != before);
    EXPECT(g_pool.lt.open == true); /* reset recycles, does not close */
}

static void test_lifetime_reset_secure_restamps_id(void)
{
    region_id_t before;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    pool_alloc(&g_pool);
    before = g_pool.lt.id;
    pool_reset_secure(&g_pool);
    EXPECT(g_pool.lt.id != before);
    EXPECT(g_pool.lt.open == true);
}

/* OWN-002 no-cycle property: two consecutive resets must produce three
 * distinct IDs (no XOR-with-constant A -> A^K -> A cycle). Mirrors the
 * arena/pool regression intent from OWN-002. */
static void test_lifetime_two_resets_no_cycle(void)
{
    region_id_t id0;
    region_id_t id1;
    region_id_t id2;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    id0 = g_pool.lt.id;
    pool_reset(&g_pool);
    id1 = g_pool.lt.id;
    pool_reset(&g_pool);
    id2 = g_pool.lt.id;
    EXPECT(id0 != id1);
    EXPECT(id1 != id2);
    EXPECT(id0 != id2);  /* the property the XOR-with-constant scheme violated */
}

#endif /* CANON_LIFETIME_DEBUG */

/* ── Entry point ─────────────────────────────────────────────────────────── */

/* The read-only views (API-001) are what the writable ones are: of a pool with
 * nothing in it, of one in use, and of none. */
static void test_pool_cbytes_accessors(void)
{
    const Pool* cp = &g_pool;
    setup();
    pool_init_type(&g_pool, &g_arena, Vec2, 4);
    EXPECT(pool_as_cbytes(cp).ptr       == NULL);
    EXPECT(pool_as_cbytes(cp).len       == 0u);
    EXPECT(pool_reserved_cbytes(cp).len == pool_memory_reserved(cp));
    (void)pool_alloc(&g_pool);
    (void)pool_alloc(&g_pool);
    EXPECT(pool_as_cbytes(cp).ptr       == pool_as_bytes(&g_pool).ptr);
    EXPECT(pool_as_cbytes(cp).len       == pool_memory_used(cp));
    EXPECT(pool_reserved_cbytes(cp).ptr == pool_reserved_bytes(&g_pool).ptr);
    EXPECT(pool_reserved_cbytes(cp).len == pool_reserved_bytes(&g_pool).len);
    EXPECT(pool_as_cbytes(NULL).len       == 0u);
    EXPECT(pool_reserved_cbytes(NULL).len == 0u);
}

/* A Pool that pool_init() has not made, all zero bytes and so with no arena: it
 * gives no object and views of nothing, and there is nothing to reset. */
static void test_pool_never_made(void)
{
    static Pool p;
    EXPECT(pool_get(&p, 0u)              == NULL);
    EXPECT(pool_get_const(&p, 0u)        == NULL);
    EXPECT(pool_as_bytes(&p).ptr         == NULL);
    EXPECT(pool_as_cbytes(&p).ptr        == NULL);
    EXPECT(pool_reserved_bytes(&p).ptr   == NULL);
    EXPECT(pool_reserved_cbytes(&p).ptr  == NULL);
    pool_reset(&p);
    pool_reset_secure(&p);
    EXPECT(pool_used(&p) == 0u && pool_is_empty(&p));
}

/* A pool of all that the arena has left, to the last byte; and one of objects of
 * a byte each. */
static void test_pool_of_all_that_is_left(void)
{
    static u8 buf[5u * CANON_DEFAULT_ALIGN];
    Arena     a;
    Pool      p = {0};
    arena_init(&a, ptr_align_up(buf, CANON_DEFAULT_ALIGN), 4u * CANON_DEFAULT_ALIGN);
    EXPECT(!pool_init(&p, &a, CANON_DEFAULT_ALIGN, 5));
    EXPECT(pool_init(&p, &a, CANON_DEFAULT_ALIGN, 4));
    EXPECT(arena_remaining(&a) == 0u && pool_remaining(&p) == 4u);
    arena_reset(&a);
    EXPECT(pool_init(&p, &a, 1, 3));
    EXPECT(pool_capacity(&p) == 3u);
}

/* A NULL, or a size of none, for each function that asks. */
static void test_contracts_fire(void)
{
    static u8    buf[64];
    static Arena arena;
    static Pool  pool;
    static void* out;
    arena_init(&arena, buf, sizeof buf);
    EXPECT_FIRES((void)pool_init(FIRES_NULL(Pool*), &arena, 8u, 2u), "pool_init: pool cannot be NULL");
    EXPECT_FIRES((void)pool_init(&pool, FIRES_NULL(Arena*), 8u, 2u), "pool_init: arena cannot be NULL");
    EXPECT_FIRES((void)pool_init(&pool, &arena, FIRES_ZERO, 2u),     "pool_init: object_size must be > 0");
    EXPECT_FIRES((void)pool_init(&pool, &arena, 8u, FIRES_ZERO),     "pool_init: max_objects must be > 0");
    EXPECT_FIRES((void)pool_alloc(FIRES_NULL(Pool*)),                "pool_alloc: pool cannot be NULL");
    EXPECT_FIRES((void)pool_try_alloc(FIRES_NULL(Pool*), &out),      "pool_try_alloc: pool cannot be NULL");
    EXPECT_FIRES((void)pool_try_alloc_zero(FIRES_NULL(Pool*), &out), "pool_try_alloc_zero: pool cannot be NULL");
}

int main(void)
{
    /* API-001 read-only twins */
    test_pool_cbytes_accessors();
    test_pool_never_made();
    test_pool_of_all_that_is_left();

    /* pool_init */
    test_init_basic();
    test_init_reserves_arena_space();
    test_init_arena_too_small();
    test_init_type_macro();
    test_init_post_arena_alloc_safe();
    test_init_unaligned_base_no_overrun();   /* regression */
    test_init_object_size_alignment_overflow();  /* MC/DC gap */
    test_init_reservation_mul_overflow();        /* MC/DC gap */
    test_init_arena_alloc_fails_after_guard();   /* MC/DC gap — L309 */

    /* pool_alloc */
    test_alloc_returns_non_null();
    test_alloc_sequential_non_overlapping();
    test_alloc_exhaustion_returns_null();
    test_alloc_fills_used();

    /* pool_alloc_zero */
    test_alloc_zero_is_zeroed();
    test_alloc_zero_full_returns_null();     /* MC/DC gap */

    /* pool_try_alloc */
    test_try_alloc_success();
    test_try_alloc_failure();
    test_try_alloc_zero_success();
    test_try_alloc_null_out();               /* MC/DC gap */
    test_try_alloc_zero_null_out();          /* MC/DC gap */

    /* pool_get */
    test_get_returns_correct_slot();
    test_get_out_of_bounds_returns_null();
    test_get_null_pool_returns_null();
    test_get_const_returns_correct_slot();
    test_get_const_null_and_oob_return_null();   /* MC/DC gap */

    /* pool_reset */
    test_reset_clears_used();
    test_reset_allows_reuse();
    test_reset_null_safe();
    test_reset_unaligned_base_stable();      /* regression companion */

    /* pool_reset_secure */
    test_reset_secure_wipes_memory();
    test_reset_secure_null_safe();
    test_reset_secure_empty_pool();          /* MC/DC gap */

    /* query */
    test_query_null_safe();
    test_query_memory_used();
    test_query_remaining_decreases();
    test_is_empty_false_when_used();         /* MC/DC gap */

    /* byte views */
    test_as_bytes_empty();
    test_as_bytes_after_alloc();
    test_reserved_bytes();
    test_as_bytes_null_safe();
    test_reserved_bytes_null_safe();         /* MC/DC gap */

    /* multiple pools */
    test_two_pools_same_arena();

    test_reset_leaves_the_rest_of_the_arena();
    test_reset_secure_after_a_plain_one();
    test_arena_reset_below_the_pool_fires();

    /* type-safe macros */
    test_type_macro_round_trip();

#ifdef CANON_LIFETIME_DEBUG
    test_lifetime_init_opens_token();
    test_lifetime_reset_restamps_id();
    test_lifetime_reset_secure_restamps_id();
    test_lifetime_two_resets_no_cycle();
#endif
    test_contracts_fire();

    if (g_failed == 0) {
        printf("OK  pool_test  (all assertions passed)\n");
        return 0;
    }
    fprintf(stderr, "FAILED  pool_test  (%d assertion(s) failed)\n", g_failed);
    return 1;
}

#else /* CANON_FUZZING */

/* ── Fuzz entry point ────────────────────────────────────────────────────── */
/*
 * Input layout:
 *   [0]    u8   obj_size_raw  — object size 1..64 (raw % 63 + 1)
 *   [1]    u8   capacity_raw  — pool capacity 1..32 (raw % 31 + 1)
 *   [2]    u8   n_allocs_raw  — number of allocs to attempt (raw % 33)
 *   [3]    u8   do_reset      — if non-zero, reset after allocs
 *   [4]    u8   n_allocs2_raw — allocs after reset (raw % 33)
 *   [5]    u8   prepad_raw    — pre-pad the arena 0..15 bytes (raw % 16) so
 *                              pool base_mark is exercised at every alignment
 */

#define FUZZ_ARENA_SIZE ((usize)8192)

int LLVMFuzzerTestOneInput(const u8* data, usize size)
{
    static u8 fuzz_buf[FUZZ_ARENA_SIZE];
    Arena     arena;
    Pool      pool;
    u8        raw[6];
    usize     obj_size;
    usize     capacity;
    usize     n_allocs;
    usize     n_allocs2;
    usize     prepad;
    bool      do_reset;
    usize     i;
    bool      ok;

    memset(raw, 0, sizeof(raw));
    if (size > sizeof(raw)) size = sizeof(raw);
    memcpy(raw, data, size);

    obj_size  = (usize)(raw[0] % 63u) + 1u;
    capacity  = (usize)(raw[1] % 31u) + 1u;
    n_allocs  = (usize)(raw[2] % 33u);
    do_reset  = raw[3] != 0;
    n_allocs2 = (usize)(raw[4] % 33u);
    prepad    = (usize)(raw[5] % 16u);

    arena_init(&arena, fuzz_buf, FUZZ_ARENA_SIZE);

    /* Push the arena to an arbitrary offset before pool_init so base_mark
     * is exercised at every alignment, not just the 16-aligned start. */
    if (prepad > 0) {
        if (arena_alloc(&arena, prepad) == NULL) return 0;
    }

    ok = pool_init(&pool, &arena, obj_size, capacity);
    if (!ok) return 0;

    /* First wave of allocations */
    for (i = 0; i < n_allocs; i++) {
        void* p = pool_alloc(&pool);
        if (p == NULL) {
            if (pool_used(&pool) < pool_capacity(&pool)) __builtin_trap();
            break;
        }
        /* Verify pointer is inside the reserved region */
        if ((u8*)p < fuzz_buf + pool.base_mark)   __builtin_trap();
        if ((u8*)p >= fuzz_buf + pool.end_mark)   __builtin_trap();
        /* Verify the object's END also stays within the reserved region —
         * this is the assertion that the base_mark fix protects. */
        if ((u8*)p + pool_object_size(&pool) > fuzz_buf + pool.end_mark)
            __builtin_trap();
        /* Verify used counter is consistent */
        if (pool_used(&pool) > pool_capacity(&pool)) __builtin_trap();
    }

    if (do_reset) {
        pool_reset(&pool);
        if (pool_used(&pool) != 0) __builtin_trap();

        /* Second wave after reset */
        for (i = 0; i < n_allocs2; i++) {
            void* p = pool_alloc_zero(&pool);
            if (p == NULL) break;
            if (!mem_is_zero(p, pool_object_size(&pool))) __builtin_trap();
            if ((u8*)p + pool_object_size(&pool) > fuzz_buf + pool.end_mark)
                __builtin_trap();
            if (pool_used(&pool) > pool_capacity(&pool))  __builtin_trap();
        }
    }

    /* pool_get consistency */
    for (i = 0; i < pool_used(&pool); i++) {
        void* p = pool_get(&pool, i);
        if (p == NULL)                           __builtin_trap();
        if ((u8*)p < fuzz_buf + pool.base_mark)  __builtin_trap();
        if ((u8*)p >= fuzz_buf + pool.end_mark)  __builtin_trap();
    }

    /* OOB get must return NULL */
    if (pool_get(&pool, pool_used(&pool)) != NULL) __builtin_trap();

    return 0;
}

#endif /* CANON_FUZZING */
