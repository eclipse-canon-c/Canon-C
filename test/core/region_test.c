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
 * @file region_test.c
 * @brief Tests for region.h — explicit lifetime region tokens
 *
 * Covers:
 *   - region_begin: initialization, ID assignment, open state
 *   - region_end: closes region, calls hooks LIFO, resets arena
 *   - region_end: hooks may allocate from the attached arena before reset
 *   - region_attach_arena: arena reset on region_end
 *   - region_register: hook registration, LIFO call order, table full
 *   - region_set_parent / region_has_parent
 *   - region_id / region_is_open / region_hook_count
 *   - region_assert_open / region_assert_borrow_valid (debug builds)
 *   - REGION_ID_STATIC: static lifetime never expires
 *   - Nested regions
 *   - CANON_NO_REGION_PARENT: region_has_parent always false
 *   - Recommended cleanup patterns with core/scope.h:
 *       * region_end via DEFER for run-to-completion blocks
 *       * region_end via goto cleanup for error-handled functions
 *   - REGION_SCOPE removal (regression check)
 */

/* Must be defined in exactly one TU before including contract.h (via region.h) */
#define CANON_CONTRACT_IMPL
#include "core/region.h"
#include "core/scope.h"

#include <stdio.h>
#include <string.h>

#include "test/support/fires.h"

/* ── Harness ─────────────────────────────────────────────────────────────── */

static int g_failed = 0;

#define EXPECT(cond)                                             \
    do {                                                         \
        if (!(cond)) {                                           \
            fprintf(stderr, "FAIL %s:%d  %s\n",                 \
                    __FILE__, __LINE__, #cond);                  \
            g_failed++;                                          \
        }                                                        \
    } while (0)

/* ── Hook helpers — file scope (C99 forbids nested functions) ────────────── */

static int g_hook_order[REGION_MAX_CLEANUP + 1];
static int g_hook_count = 0;

static void hook_record(void* ctx)
{
    int id = (int)(uintptr_t)ctx;
    if (g_hook_count < REGION_MAX_CLEANUP) {
        g_hook_order[g_hook_count++] = id;
    }
}

static int g_hook_null_ctx_called = 0;
static void hook_null_ctx(void* ctx)
{
    (void)ctx;
    g_hook_null_ctx_called = 1;
}

static u8    g_hook_arena_buf[256];
static Arena g_hook_arena;
static int   g_hook_saw_alloc = 0;

static void hook_check_arena_live(void* ctx)
{
    Arena* a = (Arena*)ctx;
    g_hook_saw_alloc = (arena_remaining(a) > 0) ? 1 : 0;
}

/* Hook that actively allocates from the attached arena during region_end.
 * Confirms the arena is not merely un-reset but fully usable while hooks
 * run — the contract's "hooks may still allocate from it" guarantee. */
static u8    g_alloc_hook_buf[256];
static Arena g_alloc_hook_arena;
static int   g_alloc_hook_ptr_was_valid = 0;

static void hook_alloc_from_arena(void* ctx)
{
    Arena* a = (Arena*)ctx;
    void*  p = arena_alloc(a, 32);
    g_alloc_hook_ptr_was_valid = (p != NULL) ? 1 : 0;
}

/* ── region_begin ────────────────────────────────────────────────────────── */

static void test_begin_sets_open(void)
{
    Region r;
    region_begin(&r);
    EXPECT(region_is_open(&r));
    region_end(&r);
}

/* The Region's address, or with CANON_LIFETIME_DEBUG one of the generator's. */
static void test_begin_id(void)
{
    Region r;
    region_begin(&r);
#ifndef CANON_LIFETIME_DEBUG
    EXPECT(r.id == (region_id_t)(uintptr_t)&r);
#endif
    EXPECT(r.id != REGION_ID_STATIC);
    region_end(&r);
}

static void test_begin_clears_arena(void)
{
    Region r;
    region_begin(&r);
    EXPECT(r.arena == NULL);
    region_end(&r);
}

static void test_begin_clears_hooks(void)
{
    Region r;
    region_begin(&r);
    EXPECT(r.num_hooks == 0);
    region_end(&r);
}

static void test_begin_two_regions_distinct_ids(void)
{
    Region a;
    Region b;
    region_begin(&a);
    region_begin(&b);
    EXPECT(a.id != b.id);
    region_end(&b);
    region_end(&a);
}

/* ── region_end ──────────────────────────────────────────────────────────── */

static void test_end_sets_closed(void)
{
    Region r;
    region_begin(&r);
    region_end(&r);
    EXPECT(!region_is_open(&r));
}

static void test_end_preserves_id(void)
{
    Region      r;
    region_id_t id;
    region_begin(&r);
    id = r.id;
    region_end(&r);
    EXPECT(r.id == id);
}

static void test_end_clears_hooks(void)
{
    Region r;
    region_begin(&r);
    region_end(&r);
    EXPECT(region_hook_count(&r) == 0);
}

/* ── region_attach_arena ─────────────────────────────────────────────────── */

static void test_attach_arena_reset_on_end(void)
{
    u8     buf[256];
    Arena  arena;
    Region r;

    memset(buf, 0, sizeof(buf));
    arena_init(&arena, buf, sizeof(buf));
    arena_alloc(&arena, 64);
    EXPECT(arena_used(&arena) > 0);

    region_begin(&r);
    region_attach_arena(&r, &arena);
    region_end(&r);

    EXPECT(arena_used(&arena) == 0);
    EXPECT(r.arena == NULL);
}

static void test_attach_arena_null_after_end(void)
{
    u8     buf[64];
    Arena  arena;
    Region r;

    memset(buf, 0, sizeof(buf));
    arena_init(&arena, buf, sizeof(buf));
    region_begin(&r);
    region_attach_arena(&r, &arena);
    region_end(&r);
    EXPECT(r.arena == NULL);
}

static void test_attach_arena_replace(void)
{
    u8     buf1[64];
    u8     buf2[64];
    Arena  a1;
    Arena  a2;
    Region r;

    memset(buf1, 0, sizeof(buf1));
    memset(buf2, 0, sizeof(buf2));
    arena_init(&a1, buf1, sizeof(buf1));
    arena_init(&a2, buf2, sizeof(buf2));
    arena_alloc(&a2, 32);

    region_begin(&r);
    region_attach_arena(&r, &a1);
    region_attach_arena(&r, &a2);
    region_end(&r);

    EXPECT(arena_used(&a2) == 0);
}

/* ── region_register / cleanup hooks ────────────────────────────────────── */

static void test_hooks_called_on_end(void)
{
    Region r;
    g_hook_count = 0;

    region_begin(&r);
    region_register(&r, hook_record, (void*)(uintptr_t)1);
    region_end(&r);

    EXPECT(g_hook_count == 1);
    EXPECT(g_hook_order[0] == 1);
}

static void test_hooks_called_lifo(void)
{
    Region r;
    g_hook_count = 0;

    region_begin(&r);
    region_register(&r, hook_record, (void*)(uintptr_t)1);
    region_register(&r, hook_record, (void*)(uintptr_t)2);
    region_register(&r, hook_record, (void*)(uintptr_t)3);
    region_end(&r);

    EXPECT(g_hook_count    == 3);
    EXPECT(g_hook_order[0] == 3);
    EXPECT(g_hook_order[1] == 2);
    EXPECT(g_hook_order[2] == 1);
}

static void test_hooks_cleared_after_end(void)
{
    Region r;
    region_begin(&r);
    region_register(&r, hook_record, (void*)(uintptr_t)1);
    region_end(&r);
    EXPECT(region_hook_count(&r) == 0);
    EXPECT(r.cleanups[0].fn == NULL && r.cleanups[0].ctx == NULL);
}

static void test_register_returns_false_when_full(void)
{
    Region r;
    usize  i;
    bool   ok;

    region_begin(&r);
    for (i = 0; i < (usize)REGION_MAX_CLEANUP; i++) {
        ok = region_register(&r, hook_record, NULL);
        EXPECT(ok);
    }
    ok = region_register(&r, hook_record, NULL);
    EXPECT(!ok);
    EXPECT(region_hook_count(&r) == (usize)REGION_MAX_CLEANUP);
    region_end(&r);
}

/* A hook may take one below it off the list, by a null fn, as region.h's rule
 * of a hook says: region_end() passes over it. */
static void hook_drops_the_one_below(void* ctx)
{
    Region* const r = (Region*)ctx;
    r->cleanups[r->num_hooks - 1u].fn = NULL;
}

static void test_hook_drops_the_one_below(void)
{
    static Region r;
    g_hook_count = 0;
    region_begin(&r);
    EXPECT(region_register(&r, hook_record, (void*)(uintptr_t)1));
    EXPECT(region_register(&r, hook_record, (void*)(uintptr_t)2));
    EXPECT(region_register(&r, hook_drops_the_one_below, &r));
    region_end(&r);
    EXPECT(g_hook_count == 1 && g_hook_order[0] == 1);
    EXPECT(!region_is_open(&r) && region_hook_count(&r) == 0);
}

static void test_hook_ctx_null_ok(void)
{
    Region r;
    g_hook_null_ctx_called = 0;
    region_begin(&r);
    region_register(&r, hook_null_ctx, NULL);
    region_end(&r);
    EXPECT(g_hook_null_ctx_called == 1);
}

/* ── hooks run before arena reset ────────────────────────────────────────── */

static void test_hooks_run_before_arena_reset(void)
{
    Region r;
    memset(g_hook_arena_buf, 0, sizeof(g_hook_arena_buf));
    arena_init(&g_hook_arena, g_hook_arena_buf, sizeof(g_hook_arena_buf));
    arena_alloc(&g_hook_arena, 32);
    g_hook_saw_alloc = 0;

    region_begin(&r);
    region_attach_arena(&r, &g_hook_arena);
    region_register(&r, hook_check_arena_live, &g_hook_arena);
    region_end(&r);

    EXPECT(g_hook_saw_alloc == 1);
    EXPECT(arena_used(&g_hook_arena) == 0);
}

/* A hook allocates from the attached arena during region_end. The reorder in
 * region_end (capture arena before hooks, reset after) must keep the arena
 * fully usable while the hook runs, then reset it once all hooks return. */
static void test_hook_can_alloc_from_arena(void)
{
    Region r;
    memset(g_alloc_hook_buf, 0, sizeof(g_alloc_hook_buf));
    arena_init(&g_alloc_hook_arena, g_alloc_hook_buf, sizeof(g_alloc_hook_buf));
    g_alloc_hook_ptr_was_valid = 0;

    region_begin(&r);
    region_attach_arena(&r, &g_alloc_hook_arena);
    region_register(&r, hook_alloc_from_arena, &g_alloc_hook_arena);
    region_end(&r);

    EXPECT(g_alloc_hook_ptr_was_valid == 1);       /* arena usable during hook */
    EXPECT(arena_used(&g_alloc_hook_arena) == 0);  /* reset after hooks */
}

/* A hook may register another while it runs: that one is called next, before
 * those registered earlier (VERIFY-385: it was taken, and never called). */
static Region g_late_region;

static void hook_registers_another(void* ctx)
{
    hook_record(ctx);
    EXPECT(region_register(&g_late_region, hook_record, (void*)(uintptr_t)20));
}

static void test_hook_registered_by_a_hook(void)
{
    g_hook_count = 0;
    region_begin(&g_late_region);
    EXPECT(region_register(&g_late_region, hook_record, (void*)(uintptr_t)1));
    EXPECT(region_register(&g_late_region, hook_registers_another, (void*)(uintptr_t)2));
    EXPECT(region_register(&g_late_region, hook_record, (void*)(uintptr_t)3));
    region_end(&g_late_region);
    EXPECT(g_hook_count == 4);
    EXPECT(g_hook_order[0] == 3 && g_hook_order[1] == 2);
    EXPECT(g_hook_order[2] == 20 && g_hook_order[3] == 1);
    EXPECT(!region_is_open(&g_late_region) && region_hook_count(&g_late_region) == 0u);
}

/* There is room for it in a full table: the running hook's slot is free. */
static void test_hook_registered_by_a_hook_of_a_full_table(void)
{
    usize k;
    g_hook_count = 0;
    region_begin(&g_late_region);
    for (k = 1u; k < REGION_MAX_CLEANUP; k++) {
        EXPECT(region_register(&g_late_region, hook_null_ctx, NULL));
    }
    EXPECT(region_register(&g_late_region, hook_registers_another, (void*)(uintptr_t)2));
    EXPECT(!region_register(&g_late_region, hook_null_ctx, NULL));
    region_end(&g_late_region);
    EXPECT(g_hook_count == 2 && g_hook_order[1] == 20);
}

#if !defined(CANON_NO_REQUIRE) && defined(FIRES_CAN_JUMP)
/* A hook that leaves by longjmp, as a contract handler's does, is not called a
 * second time; the next region_end() goes on with those left (VERIFY-385). */
static void hook_breaks_a_contract(void* ctx)
{
    hook_record(ctx);
    require_msg(FIRES_ZERO == 1u, "region_test: the hook's own contract");
}

static void test_hook_left_by_longjmp(void)
{
    g_hook_count = 0;
    region_begin(&g_late_region);
    EXPECT(region_register(&g_late_region, hook_record, (void*)(uintptr_t)1));
    EXPECT(region_register(&g_late_region, hook_breaks_a_contract, (void*)(uintptr_t)2));
    EXPECT_FIRES(region_end(&g_late_region), "region_test: the hook's own contract");
    EXPECT(region_is_open(&g_late_region) && g_hook_count == 1);
    region_end(&g_late_region);
    EXPECT(g_hook_count == 2);
    EXPECT(g_hook_order[0] == 2 && g_hook_order[1] == 1);
    EXPECT(!region_is_open(&g_late_region));
}
#endif

/* ── query — NULL safety ─────────────────────────────────────────────────── */

static void test_query_null_safe(void)
{
    EXPECT(region_id(NULL)         == REGION_ID_STATIC);
    EXPECT(region_is_open(NULL)    == false);
    EXPECT(region_hook_count(NULL) == 0);
    EXPECT(region_has_parent(NULL) == false);
}

static void test_region_is_open_false_before_begin(void)
{
    Region r;
    memset(&r, 0, sizeof(r));
    EXPECT(!region_is_open(&r));
}

/* ── region_assert_open / region_assert_borrow_valid ─────────────────────── */

static void test_assert_open_passes_when_open(void)
{
    Region r;
    region_begin(&r);
    region_assert_open(&r);
    EXPECT(1);
    region_end(&r);
}

static void test_assert_borrow_valid_static_lifetime(void)
{
    Region r;
    region_begin(&r);
    region_assert_borrow_valid(&r, REGION_ID_STATIC);
    EXPECT(1);
    region_end(&r);
}

static void test_assert_borrow_valid_matching_id(void)
{
    Region      r;
    region_id_t rid;
    region_begin(&r);
    rid = region_id(&r);
    region_assert_borrow_valid(&r, rid);
    EXPECT(1);
    region_end(&r);
}

/* ── parent tracking ─────────────────────────────────────────────────────── */

static void test_parent_tracking(void)
{
#ifdef CANON_NO_REGION_PARENT
    EXPECT(1);
#else
    Region outer;
    Region inner;

    region_begin(&outer);
    region_begin(&inner);

    EXPECT(!region_has_parent(&inner));
    region_set_parent(&inner, &outer);
    EXPECT(region_has_parent(&inner));
    EXPECT(inner.parent == &outer);

    region_end(&inner);
    region_end(&outer);
#endif
}

static void test_has_parent_false_without_set(void)
{
    Region r;
    region_begin(&r);
    EXPECT(!region_has_parent(&r));
    region_end(&r);
}

/* ── nested regions ──────────────────────────────────────────────────────── */

static void test_nested_regions_independent(void)
{
    u8     buf_outer[256];
    u8     buf_inner[128];
    Arena  outer_arena;
    Arena  inner_arena;
    Region outer;
    Region inner;

    memset(buf_outer, 0, sizeof(buf_outer));
    memset(buf_inner, 0, sizeof(buf_inner));
    arena_init(&outer_arena, buf_outer, sizeof(buf_outer));
    arena_init(&inner_arena, buf_inner, sizeof(buf_inner));
    arena_alloc(&outer_arena, 64);
    arena_alloc(&inner_arena, 32);

    region_begin(&outer);
    region_attach_arena(&outer, &outer_arena);

    region_begin(&inner);
    region_attach_arena(&inner, &inner_arena);

    region_end(&inner);
    EXPECT(arena_used(&inner_arena) == 0);
    EXPECT(arena_used(&outer_arena) > 0);
    EXPECT(region_is_open(&outer));

    region_end(&outer);
    EXPECT(arena_used(&outer_arena) == 0);
}

static void test_nested_ids_distinct(void)
{
    Region outer;
    Region inner;
    region_begin(&outer);
    region_begin(&inner);
    EXPECT(outer.id != inner.id);
    EXPECT(outer.id != REGION_ID_STATIC);
    EXPECT(inner.id != REGION_ID_STATIC);
    region_end(&inner);
    region_end(&outer);
}

/* ── reuse after end ─────────────────────────────────────────────────────── */

static void test_reuse_after_end(void)
{
    Region r;
    region_begin(&r);
    region_end(&r);
    EXPECT(!region_is_open(&r));

    region_begin(&r);
    EXPECT(region_is_open(&r));
    EXPECT(r.id != REGION_ID_STATIC);
    region_end(&r);
    EXPECT(!region_is_open(&r));
}

/* An id kept from before region_end(): a borrow has it. With
 * CANON_LIFETIME_DEBUG no later opening has it, of the same Region or of
 * another at its address, so region_assert_borrow_valid() fires, as
 * borrow_test.c shows. Without the flag the id is the address, and each
 * opening has it: the limit that region.h's "ID design" states (OWN-004). */
static void test_id_of_an_earlier_opening(void)
{
    Region      r;
    region_id_t first;
    region_id_t again;
    region_id_t other;

    region_begin(&r);
    first = region_id(&r);
    region_end(&r);
    region_begin(&r);
    again = region_id(&r);
    region_end(&r);
    memset(&r, 0xA5, sizeof(r));   /* the memory used for something else */
    region_begin(&r);
    other = region_id(&r);
    region_end(&r);
#ifdef CANON_LIFETIME_DEBUG
    EXPECT(again != first);
    EXPECT(other != first);
    EXPECT(other != again);
#else
    EXPECT(again == first);
    EXPECT(other == first);
#endif
}

/* One Region open throughout, and one opened a thousand times beside it: the
 * two never have one id, so a borrow of the one never passes for the other. */
static void test_ids_of_regions_open_together(void)
{
    Region outer;
    Region inner;
    u32    i;
    int    met = 0;

    region_begin(&outer);
    for (i = 0; i < 1000u; i++) {
        region_begin(&inner);
        if (region_id(&inner) == region_id(&outer)) { met = 1; }
        region_end(&inner);
    }
    region_end(&outer);
    EXPECT(met == 0);
}

/* ── REGION_ID_STATIC ────────────────────────────────────────────────────── */

static void test_region_id_static_is_zero(void)
{
    EXPECT(REGION_ID_STATIC == (region_id_t)0);
}

static void test_live_region_id_not_static(void)
{
    Region r;
    region_begin(&r);
    EXPECT(region_id(&r) != REGION_ID_STATIC);
    region_end(&r);
}

/* ════════════════════════════════════════════════════════════════════════
   Recommended cleanup patterns with core/scope.h

   region.h recommends two patterns for running region_end() at function
   exit, depending on the function's control-flow shape. These tests
   verify both patterns work correctly with the new DEFER(expr) { body }
   macro from scope.h, and confirm the old REGION_SCOPE macro is gone.
   ════════════════════════════════════════════════════════════════════════ */

/* ── Pattern 1: region_end via DEFER (run-to-completion blocks) ──────────── */

static void test_region_end_via_defer(void)
{
    u8     buf[256];
    Arena  arena;
    Region r;

    memset(buf, 0, sizeof(buf));
    arena_init(&arena, buf, sizeof(buf));

    region_begin(&r);
    DEFER(region_end(&r)) {
        region_attach_arena(&r, &arena);
        arena_alloc(&arena, 64);
        EXPECT(arena_used(&arena) >= 64);
        EXPECT(region_is_open(&r));
    }

    /* DEFER fired region_end on normal block exit */
    EXPECT(!region_is_open(&r));
    EXPECT(arena_used(&arena) == 0);
}

/* ── Pattern 2: region_end via goto cleanup (error-handled functions) ───── */

static int helper_region_goto_cleanup(int fail_at, Arena* arena)
{
    int    rc = 0;
    Region r;

    region_begin(&r);
    region_attach_arena(&r, arena);

    if (fail_at == 1) { rc = -1; goto done; }

    if (arena_alloc(arena, 32) == NULL) { rc = -2; goto done; }
    if (fail_at == 2) { rc = -3; goto done; }

    if (arena_alloc(arena, 64) == NULL) { rc = -4; goto done; }

done:
    region_end(&r);
    return rc;
}

static void test_region_end_via_goto_cleanup(void)
{
    u8    buf[256];
    Arena arena;
    int   rc;

    /* Success path — region_end fires at done: */
    memset(buf, 0, sizeof(buf));
    arena_init(&arena, buf, sizeof(buf));
    rc = helper_region_goto_cleanup(0, &arena);
    EXPECT(rc == 0);
    EXPECT(arena_used(&arena) == 0);  /* region_end reset the arena */

    /* Failure before any allocation — region_end still fires */
    arena_init(&arena, buf, sizeof(buf));
    rc = helper_region_goto_cleanup(1, &arena);
    EXPECT(rc == -1);
    EXPECT(arena_used(&arena) == 0);

    /* Failure after first allocation — region_end still fires */
    arena_init(&arena, buf, sizeof(buf));
    rc = helper_region_goto_cleanup(2, &arena);
    EXPECT(rc == -3);
    EXPECT(arena_used(&arena) == 0);
}

/* ── REGION_SCOPE removal — regression check ─────────────────────────────── */

/* Earlier versions of region.h defined a REGION_SCOPE(name) macro that
 * was built on scope.h's old broken SCOPE_DEFER and inherited its bugs.
 * The macro has been removed. This test fails at compile time if anyone
 * ever reintroduces it without a full re-review. */
static void test_region_scope_removed(void)
{
#ifdef REGION_SCOPE
    EXPECT(!"REGION_SCOPE should have been removed from region.h");
#else
    EXPECT(1);  /* confirmed absent */
#endif
}

/* ── Entry point ─────────────────────────────────────────────────────────── */

static void hook_that_does_nothing(void* ctx) { (void)ctx; }

/* A wrong use of each function: its contract fires, by its message. */
static void test_contracts_fire(void)
{
    static Region r;
    static Region closed;
    static Region other;
    static u8     buf[16];
    static Arena  arena;
    static void (*volatile no_hook)(void*);
    arena_init(&arena, buf, sizeof buf);
    region_begin(&closed);
    region_end(&closed);
    region_begin(&other);
    region_begin(&r);
    EXPECT_FIRES(region_begin(FIRES_NULL(Region*)),             "region_begin: r cannot be NULL");
    EXPECT_FIRES(region_end(FIRES_NULL(Region*)),               "region_end: r cannot be NULL");
    EXPECT_FIRES(region_end(&closed),                           "region_end: region is already closed");
    EXPECT_FIRES(region_attach_arena(FIRES_NULL(Region*), &arena), "region_attach_arena: r cannot be NULL");
    EXPECT_FIRES(region_attach_arena(&closed, &arena),          "region_attach_arena: region is not open");
    EXPECT_FIRES(region_attach_arena(&r, FIRES_NULL(Arena*)),   "region_attach_arena: arena cannot be NULL");
    EXPECT_FIRES((void)region_register(FIRES_NULL(Region*), hook_that_does_nothing, NULL),
                 "region_register: r cannot be NULL");
    EXPECT_FIRES((void)region_register(&closed, hook_that_does_nothing, NULL),
                 "region_register: region is not open");
    EXPECT_FIRES((void)region_register(&r, no_hook, NULL),      "region_register: fn cannot be NULL");
    EXPECT_FIRES(region_set_parent(FIRES_NULL(Region*), &other), "region_set_parent: r cannot be NULL");
    EXPECT_FIRES(region_set_parent(&closed, &other),            "region_set_parent: region is not open");
    EXPECT_FIRES(region_set_parent(&r, FIRES_NULL(Region*)),    "region_set_parent: parent cannot be NULL");
    EXPECT_FIRES(region_set_parent(&r, &closed),                "region_set_parent: parent is not open");
    EXPECT_ENSURES(region_assert_open(FIRES_NULL(Region*)),     "region_assert_open: r cannot be NULL");
    EXPECT_ENSURES(region_assert_open(&closed),
                   "region_assert_open: region is closed — borrow may be invalid");
    EXPECT_ENSURES(region_assert_borrow_valid(FIRES_NULL(Region*), region_id(&r)),
                   "region_assert_borrow_valid: r cannot be NULL");
    EXPECT_ENSURES(region_assert_borrow_valid(&closed, region_id(&r)),
                   "region_assert_borrow_valid: region is closed");
    EXPECT_ENSURES(region_assert_borrow_valid(&r, region_id(&other)),
                   "region_assert_borrow_valid: ID mismatch — another region, or an earlier opening");
    /* a borrow's check names the place that asked; a static one and a live one pass */
    EXPECT_SILENT(lifetime_assert_valid(region_id(&r), false, REGION_ID_STATIC, "a static borrow"));
    EXPECT_SILENT(lifetime_assert_valid(region_id(&r), true, region_id(&r), "a live borrow"));
    EXPECT_FIRES(lifetime_assert_valid(region_id(&r), false, region_id(&r), "the source is closed"),
                 "the source is closed");
    EXPECT_FIRES(lifetime_assert_valid(region_id(&r), true, region_id(&other), "another source"),
                 "another source");
    EXPECT(region_hook_count(&r) == 0u && !region_has_parent(&r));
    region_end(&r);
    region_end(&other);
}

int main(void)
{
    /* region_begin */
    test_begin_sets_open();
    test_begin_id();
    test_begin_clears_arena();
    test_begin_clears_hooks();
    test_begin_two_regions_distinct_ids();

    /* region_end */
    test_end_sets_closed();
    test_end_preserves_id();
    test_end_clears_hooks();

    /* region_attach_arena */
    test_attach_arena_reset_on_end();
    test_attach_arena_null_after_end();
    test_attach_arena_replace();

    /* region_register / hooks */
    test_hooks_called_on_end();
    test_hooks_called_lifo();
    test_hooks_cleared_after_end();
    test_register_returns_false_when_full();
    test_hook_ctx_null_ok();
    test_hook_drops_the_one_below();
    test_hooks_run_before_arena_reset();
    test_hook_can_alloc_from_arena();

    test_hook_registered_by_a_hook();
    test_hook_registered_by_a_hook_of_a_full_table();
#if !defined(CANON_NO_REQUIRE) && defined(FIRES_CAN_JUMP)
    test_hook_left_by_longjmp();
#endif

    /* query — NULL safety */
    test_query_null_safe();
    test_region_is_open_false_before_begin();

    /* assert_open / assert_borrow_valid */
    test_assert_open_passes_when_open();
    test_assert_borrow_valid_static_lifetime();
    test_assert_borrow_valid_matching_id();

    /* parent tracking */
    test_parent_tracking();
    test_has_parent_false_without_set();

    /* nested regions */
    test_nested_regions_independent();
    test_nested_ids_distinct();

    /* reuse */
    test_reuse_after_end();
    test_id_of_an_earlier_opening();
    test_ids_of_regions_open_together();

    /* REGION_ID_STATIC */
    test_region_id_static_is_zero();
    test_live_region_id_not_static();

    /* Recommended cleanup patterns with scope.h */
    test_region_end_via_defer();
    test_region_end_via_goto_cleanup();
    test_region_scope_removed();
    test_contracts_fire();

    if (g_failed == 0) {
        printf("OK  region_test  (all assertions passed)\n");
        return 0;
    }
    fprintf(stderr, "FAILED  region_test  (%d assertion(s) failed)\n",
            g_failed);
    return 1;
}
