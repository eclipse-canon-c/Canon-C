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
 * @file hashmap_test.c
 * @brief Tests for data/hashmap/hashmap.h — Robin Hood open-addressed hashmap
 *
 * Covers:
 *   - hashmap_buffer_size()
 *   - hashmap_init() — valid and all error paths
 *   - Queries: len(), capacity(), is_empty(), load_factor()
 *   - hashmap_insert() — new key (Ok true), update (Ok false),
 *                        capacity exceeded, NULL errors
 *   - hashmap_get() — Some / None
 *   - hashmap_get_or_null() — pointer / NULL, in-place mutation
 *   - hashmap_contains_key()
 *   - hashmap_remove() — Ok(old_value), ERR_NOT_FOUND, NULL errors
 *   - hashmap_remove() then re-insert (backward shift deletion)
 *   - hashmap_clear() — len resets, buffer reusable
 *   - hashmap_iter_next() — visits every occupied slot exactly once
 *   - HASHMAP_FOR_EACH — the same, as a loop; break, continue, nesting
 *   - Robin Hood stress: 75%-load insert + remove + verify survivors
 *   - CANON_LIFETIME_DEBUG: init opens, every mutating op restamps,
 *     read-only ops preserve id. No close test — hashmap has no destructor.
 *
 * Fuzz entry point (CANON_FUZZING):
 *   - Keys drawn from nibble (0–15), values are key*10
 *   - Parallel bool ref_present[16] + int ref[16] tracks ground truth
 *   - Verifies get, get_or_null, contains_key, remove against ref after
 *     every operation
 *   - Structural invariant: is_empty iff len == 0, checked after every op
 */

#define CANON_CONTRACT_IMPL

/*
 * Hash and equality functions must be visible before hashmap.h so the
 * compiler can see their signatures when HASHMAP_HASH_FN / HASHMAP_EQ_FN
 * are referenced inside the generated static inline functions.
 */
#include "core/primitives/types.h"
#include <stdbool.h>
#include <string.h>

/* An odd multiplier: the hash is a bijection on u64, 0 only at key 0, and
 * hashmap normalises that 0 to 1 itself, the hash of the multiplier's
 * inverse (MCDC-021). Its low three bits are 101, so a key's home slot at
 * capacity 8 is 5 * key mod 8, and at capacity 2 the key's parity. */
#define HASH_MULT 11400714819323198485ULL

/* A context, where a map has one, counts the calls of each. */
static u64 hash_u64(const u64* key, void* ctx)
{
    if (ctx != NULL) { ((int*)ctx)[0]++; }
    return *key * HASH_MULT;
}

static bool eq_u64(const u64* a, const u64* b, void* ctx)
{
    if (ctx != NULL) { ((int*)ctx)[1]++; }
    return *a == *b;
}

#define HASHMAP_KEY_TYPE u64
#define HASHMAP_VAL_TYPE int
#define HASHMAP_HASH_FN  hash_u64
#define HASHMAP_EQ_FN    eq_u64
#include "data/hashmap/hashmap.h"

/* VERIFY-054: the range and fmt extensions, untested before */
#include "test/support/hashmap_vecs.h"
#include "test/support/fires.h"
#include "data/hashmap/hashmap_range.h"
#include "data/stringbuf.h"
static bool fmt_u64(StringBuf* sb, const u64* k) { return stringbuf_append_fmt(sb, "%llu", (unsigned long long)*k); }
static bool fmt_int(StringBuf* sb, const int* v) { return stringbuf_append_fmt(sb, "%d", *v); }
#define HASHMAP_FMT_KEY_FN fmt_u64
#define HASHMAP_FMT_VAL_FN fmt_int
#include "data/hashmap/hashmap_fmt.h"

#include <stdio.h>

/* ── Buffer sizing helper ────────────────────────────────────────────────── */

/*
 * hashmap_buffer_size(cap) is a runtime function so we cannot use it for
 * static array declarations. sizeof(hashmap_slot) * cap is equivalent and
 * is a compile-time constant when cap is a literal.
 */
#define HM_BUF(cap) ((cap) * sizeof(hashmap_slot))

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
 * if ptr is NULL, preventing null-dereference and Cppcheck ctunullpointer. */
#define EXPECT_NOT_NULL(ptr)                                      \
    do {                                                          \
        if ((ptr) == NULL) {                                      \
            fprintf(stderr, "FAIL %s:%d  %s != NULL\n",          \
                    __FILE__, __LINE__, #ptr);                    \
            g_failed++;                                           \
            return;                                               \
        }                                                         \
    } while (0)

/* Helper: initialize a map over a stack buffer, assert success */
static void init_map(hashmap* m, void* buf, usize buf_len, usize cap)
{
    *m = CANON_ZERO_(hashmap); /* ensure slots is NULL if init fails — prevents garbage reads */
    result__Bool_Error r = hashmap_init(m, bytes_from(buf, buf_len), cap, NULL);
    if (!result__Bool_Error_is_ok(r) || !result__Bool_Error_unwrap(r)) {
        fprintf(stderr, "FAIL: hashmap_init returned Err in helper\n");
        g_failed++;
    }
}

/* ── hashmap_buffer_size ─────────────────────────────────────────────────── */

static void test_buffer_size(void)
{
    EXPECT(hashmap_buffer_size(1)  == 1  * sizeof(hashmap_slot));
    EXPECT(hashmap_buffer_size(4)  == 4  * sizeof(hashmap_slot));
    EXPECT(hashmap_buffer_size(16) == 16 * sizeof(hashmap_slot));
}

/* ── hashmap_init — valid ────────────────────────────────────────────────── */

static void test_init_valid(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m = {0};      /* read below even if init fails, as in init_map (VERIFY-159) */
    result__Bool_Error r = hashmap_init(&m, bytes_from(buf, sizeof(buf)), 8, NULL);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(hashmap_len(&m)      == 0);
    EXPECT(hashmap_capacity(&m) == 8);
    EXPECT(hashmap_is_empty(&m));
    EXPECT(hashmap_load_factor(&m) == 0.0);
}

/* ── hashmap_init — error paths ──────────────────────────────────────────── */

static void test_init_null_map(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    result__Bool_Error r = hashmap_init(NULL, bytes_from(buf, sizeof(buf)), 8, NULL);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

static void test_init_null_buf(void)
{
    hashmap m;
    bytes_t empty;
    empty.ptr = NULL;
    empty.len = 0;
    result__Bool_Error r = hashmap_init(&m, empty, 8, NULL);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

static void test_init_zero_capacity(void)
{
    u8 buf[64];
    hashmap m;
    result__Bool_Error r = hashmap_init(&m, bytes_from(buf, sizeof(buf)), 0, NULL);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

static void test_init_non_power_of_two(void)
{
    hashmap_slot buf[16];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    /* 6 is not a power of 2 */
    result__Bool_Error r = hashmap_init(&m, bytes_from(buf, sizeof(buf)), 6, NULL);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

static void test_init_buf_too_small(void)
{
    u8 buf[4]; /* far too small for any slot array */
    hashmap m;
    result__Bool_Error r = hashmap_init(&m, bytes_from(buf, sizeof(buf)), 8, NULL);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_BUFFER_TOO_SMALL);
}

/* ── insert — new key ────────────────────────────────────────────────────── */

static void test_insert_new_key(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 key = 42; int val = 100;
    result__Bool_Error r = hashmap_insert(&m, &key, &val);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap(r)); /* true = new key */
    EXPECT(hashmap_len(&m) == 1);
    EXPECT(!hashmap_is_empty(&m));
}

/* ── insert — update existing key ───────────────────────────────────────── */

static void test_insert_update(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 key = 1; int val1 = 10; int val2 = 99;
    hashmap_insert(&m, &key, &val1);

    result__Bool_Error r = hashmap_insert(&m, &key, &val2);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(!result__Bool_Error_unwrap(r)); /* false = existing key updated */
    EXPECT(hashmap_len(&m) == 1);        /* no new entry */

    option_hashmap_val_t o = hashmap_get(&m, &key);
    EXPECT(option_hashmap_val_t_is_some(o));
    EXPECT(option_hashmap_val_t_unwrap(o) == 99);
}

/* ── insert — capacity exceeded at 75% load ─────────────────────────────── */

static void test_insert_capacity_exceeded(void)
{
    /*
     * cap=4, load limit = cap - cap/4 = 3.
     * Insert 3 elements (allowed), 4th must fail.
     */
    hashmap_slot buf[4];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 4);

    u64 k; int v = 0;
    k = 1; EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k, &v)));
    k = 2; EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k, &v)));
    k = 3; EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k, &v)));

    k = 4;
    result__Bool_Error r = hashmap_insert(&m, &k, &v);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_CAPACITY_EXCEEDED);
    EXPECT(hashmap_len(&m) == 3); /* unchanged */
}

/* At the load limit a key the map has still takes a new value, and only a
   new key is refused (VERIFY-356; until then both were). At capacities 1
   and 2, where a map at its limit is full, and at 4 and 64. */
static void test_insert_update_at_limit(void)
{
    static const usize caps[] = { 1u, 2u, 4u, 64u };
    hashmap_slot buf[64];
    usize c;

    for (c = 0; c < sizeof caps / sizeof caps[0]; c++) {
        const usize cap   = caps[c];
        const usize limit = cap - cap / 4u;
        hashmap m;
        u64 k;
        init_map(&m, buf, cap * sizeof buf[0], cap);
        for (k = 1u; k <= limit; k++) {
            const int v = (int)k;
            EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k, &v)));
        }

        for (k = 1u; k <= limit; k++) {
            const int v = (int)k + 1000;
            result__Bool_Error r = hashmap_insert(&m, &k, &v);
            EXPECT(result__Bool_Error_is_ok(r) && !result__Bool_Error_unwrap(r));
        }
        {
            const u64 absent = 5000u;
            const int v = -1;
            result__Bool_Error r = hashmap_insert(&m, &absent, &v);
            EXPECT(result__Bool_Error_is_err(r) &&
                   (result__Bool_Error_unwrap_err(r) == ERR_CAPACITY_EXCEEDED));
            EXPECT(option_hashmap_val_t_unwrap_or(hashmap_get(&m, &absent), 0) == 0);
        }
        EXPECT(hashmap_len(&m) == limit);
        for (k = 1u; k <= limit; k++) {
            EXPECT(option_hashmap_val_t_unwrap_or(hashmap_get(&m, &k), 0) == (int)k + 1000);
        }

        /* the value may be one the map itself holds */
        {
            const u64 one = 1u, last = (u64)limit;
            const int* held = hashmap_get_or_null(&m, &last);
            EXPECT(held != NULL);
            EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &one, held)));
            EXPECT(option_hashmap_val_t_unwrap_or(hashmap_get(&m, &one), 0) == (int)limit + 1000);
        }
    }
}

/* ── insert — NULL error paths ───────────────────────────────────────────── */

static void test_insert_null_errors(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);
    u64 k = 1; int v = 0;

    result__Bool_Error r;

    r = hashmap_insert(NULL, &k, &v);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);

    r = hashmap_insert(&m, NULL, &v);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);

    r = hashmap_insert(&m, &k, NULL);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

/* ── hashmap_get — found / not found ────────────────────────────────────── */

/* Both of the key's functions get the context that the map was made with. */
static void test_context(void)
{
    hashmap_slot buf[8];
    int          calls[2] = {0, 0};
    hashmap      m = CANON_ZERO_(hashmap);
    const u64    k = 7;
    const int    v = 42;
    EXPECT(result__Bool_Error_is_ok(hashmap_init(&m, bytes_from(buf, sizeof buf), 8, calls)));
    hashmap_insert(&m, &k, &v);
    EXPECT(calls[0] == 1 && calls[1] == 0);
    EXPECT(hashmap_contains_key(&m, &k));
    EXPECT(calls[0] == 2 && calls[1] == 1);
}

static void test_get_found(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 k = 7; int v = 42;
    hashmap_insert(&m, &k, &v);

    option_hashmap_val_t o = hashmap_get(&m, &k);
    EXPECT(option_hashmap_val_t_is_some(o));
    EXPECT(option_hashmap_val_t_unwrap(o) == 42);
}

static void test_get_not_found(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 k = 99;
    option_hashmap_val_t o = hashmap_get(&m, &k);
    EXPECT(option_hashmap_val_t_is_none(o));
}

static void test_get_multiple_keys(void)
{
    hashmap_slot buf[16];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 16);

    u64 keys[] = {10, 20, 30, 40};
    int vals[] = {1, 2, 3, 4};
    for (int i = 0; i < 4; i++) {
        hashmap_insert(&m, &keys[i], &vals[i]);
    }

    for (int i = 0; i < 4; i++) {
        option_hashmap_val_t o = hashmap_get(&m, &keys[i]);
        EXPECT(option_hashmap_val_t_is_some(o));
        EXPECT(option_hashmap_val_t_unwrap(o) == vals[i]);
    }

    u64 absent = 999;
    EXPECT(option_hashmap_val_t_is_none(hashmap_get(&m, &absent)));
}

/* ── hashmap_get_or_null ─────────────────────────────────────────────────── */

static void test_get_or_null_found(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 k = 5; int v = 55;
    hashmap_insert(&m, &k, &v);

    int* ptr = hashmap_get_or_null(&m, &k);
    EXPECT_NOT_NULL(ptr);
    EXPECT(*ptr == 55);

    /* Mutate in-place and verify via get */
    *ptr = 99;
    option_hashmap_val_t o = hashmap_get(&m, &k);
    EXPECT(option_hashmap_val_t_unwrap(o) == 99);
}

static void test_get_or_null_not_found(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 k = 123;
    EXPECT(hashmap_get_or_null(&m, &k) == NULL);
}

/* ── hashmap_contains_key ────────────────────────────────────────────────── */

static void test_contains_key(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 k1 = 1, k2 = 2; int v = 0;
    hashmap_insert(&m, &k1, &v);

    EXPECT(hashmap_contains_key(&m, &k1));
    EXPECT(!hashmap_contains_key(&m, &k2));
}

/* ── hashmap_remove ──────────────────────────────────────────────────────── */

static void test_remove_found(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 k = 3; int v = 33;
    hashmap_insert(&m, &k, &v);

    result_hashmap_val_t_Error r = hashmap_remove(&m, &k);
    EXPECT(result_hashmap_val_t_Error_is_ok(r));
    EXPECT(result_hashmap_val_t_Error_unwrap(r) == 33);
    EXPECT(hashmap_len(&m) == 0);
    EXPECT(hashmap_is_empty(&m));
    EXPECT(!hashmap_contains_key(&m, &k));
}

static void test_remove_not_found(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 k = 77;
    result_hashmap_val_t_Error r = hashmap_remove(&m, &k);
    EXPECT(!result_hashmap_val_t_Error_is_ok(r));
    EXPECT(result_hashmap_val_t_Error_unwrap_err(r) == ERR_NOT_FOUND);
}

static void test_remove_null_errors(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);
    u64 k = 1;

    result_hashmap_val_t_Error r;

    r = hashmap_remove(NULL, &k);
    EXPECT(!result_hashmap_val_t_Error_is_ok(r));
    EXPECT(result_hashmap_val_t_Error_unwrap_err(r) == ERR_INVALID_ARG);

    r = hashmap_remove(&m, NULL);
    EXPECT(!result_hashmap_val_t_Error_is_ok(r));
    EXPECT(result_hashmap_val_t_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

static void test_remove_then_reinsert(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 k = 10; int v1 = 1; int v2 = 2;
    hashmap_insert(&m, &k, &v1);
    hashmap_remove(&m, &k);

    result__Bool_Error r = hashmap_insert(&m, &k, &v2);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap(r)); /* true = new key again */
    EXPECT(option_hashmap_val_t_unwrap(hashmap_get(&m, &k)) == 2);
}

/* ── hashmap_clear ───────────────────────────────────────────────────────── */

static void test_clear(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 k; int v = 0;
    k = 1; hashmap_insert(&m, &k, &v);
    k = 2; hashmap_insert(&m, &k, &v);
    k = 3; hashmap_insert(&m, &k, &v);
    EXPECT(hashmap_len(&m) == 3);

    hashmap_clear(&m);
    EXPECT(hashmap_len(&m)      == 0);
    EXPECT(hashmap_capacity(&m) == 8); /* unchanged */
    EXPECT(hashmap_is_empty(&m));

    /* All previously-present keys must now be absent */
    k = 1; EXPECT(!hashmap_contains_key(&m, &k));
    k = 2; EXPECT(!hashmap_contains_key(&m, &k));
    k = 3; EXPECT(!hashmap_contains_key(&m, &k));

    /* Buffer is reusable after clear */
    k = 99; v = 42;
    result__Bool_Error r = hashmap_insert(&m, &k, &v);
    EXPECT(result__Bool_Error_is_ok(r));
    EXPECT(result__Bool_Error_unwrap(r));
}

/* ── load_factor ─────────────────────────────────────────────────────────── */

static void test_load_factor(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    EXPECT(hashmap_load_factor(&m) == 0.0);

    u64 k = 1; int v = 0;
    hashmap_insert(&m, &k, &v);
    /* 1/8 = 0.125 */
    double lf = hashmap_load_factor(&m);
    EXPECT(lf > 0.12 && lf < 0.13);
}

/* ── iteration ───────────────────────────────────────────────────────────── */

static void test_iter_visits_all(void)
{
    hashmap_slot buf[16];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 16);

    u64 keys[] = {1, 2, 3, 4, 5};
    int vals[] = {10, 20, 30, 40, 50};
    for (int i = 0; i < 5; i++) {
        hashmap_insert(&m, &keys[i], &vals[i]);
    }

    usize iter = 0;
    const u64* k;
    const int* v;
    int count = 0;

    while (hashmap_iter_next(&m, &iter, &k, &v)) {
        count++;
        int matched = 0;
        for (int i = 0; i < 5; i++) {
            if (*k == keys[i]) {
                EXPECT(*v == vals[i]);
                matched = 1;
                break;
            }
        }
        EXPECT(matched);
    }
    EXPECT(count == 5);
}

static void test_iter_empty_map(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    usize iter = 0;
    const u64* k;
    const int* v;
    EXPECT(!hashmap_iter_next(&m, &iter, &k, &v));
}

static void test_iter_after_remove(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 k; int v = 0;
    k = 1; hashmap_insert(&m, &k, &v);
    k = 2; hashmap_insert(&m, &k, &v);
    k = 3; hashmap_insert(&m, &k, &v);
    k = 2; hashmap_remove(&m, &k); /* remove middle */

    usize iter = 0;
    const u64* ik;
    const int* iv;
    int count = 0;
    while (hashmap_iter_next(&m, &iter, &ik, &iv)) {
        count++;
        EXPECT(*ik != 2); /* removed key must not appear */
    }
    EXPECT(count == 2);
}

/* HASHMAP_FOR_EACH, which no test had used (VERIFY-382): every pair once, no
 * pass over an empty map, break and continue, and one loop in another. */
static void test_for_each(void)
{
    hashmap_slot buf[16];
    hashmap m;
    const u64* k  = NULL;
    const int* v  = NULL;
    const u64* k2 = NULL;
    const int* v2 = NULL;
    u64 keys  = 0;
    int seen  = 0;
    int pairs = 0;
    init_map(&m, buf, sizeof(buf), 16);

    HASHMAP_FOR_EACH(&m, k, v) { seen++; }
    EXPECT(seen == 0);

    for (u64 i = 1; i <= 5; i++) {
        const int ten = (int)i * 10;
        hashmap_insert(&m, &i, &ten);
    }
    HASHMAP_FOR_EACH(&m, k, v) {
        EXPECT(*v == (int)*k * 10);
        keys += *k;
        seen++;
    }
    EXPECT(seen == 5);
    EXPECT(keys == 15);

    seen = 0;
    HASHMAP_FOR_EACH(&m, k, v) {
        if (*k == 3u) { continue; }
        seen++;
        if (seen == 4) { break; }
    }
    EXPECT(seen == 4);

    HASHMAP_FOR_EACH(&m, k, v) {
        HASHMAP_FOR_EACH(&m, k2, v2) { pairs++; }
    }
    EXPECT(pairs == 25);

    /* a full table, which capacities 1 and 2 allow: the first slot and the last
       hold a pair too */
    for (usize all = 1; all <= 2; all++) {
        init_map(&m, buf, sizeof(buf), all);
        for (u64 i = 1; i <= all; i++) {
            const int ten = (int)i * 10;
            hashmap_insert(&m, &i, &ten);
        }
        seen = 0;
        HASHMAP_FOR_EACH(&m, k, v) { seen++; }
        EXPECT(seen == (int)all);
    }
}

/* ── Robin Hood stress ───────────────────────────────────────────────────── */

static void test_robin_hood_stress(void)
{
    /*
     * Insert 12 elements into a cap=16 map (75% load exactly triggers
     * the cap check on the 13th attempt). Then remove evens, verify odds.
     */
    hashmap_slot buf[16];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 16);

    for (u64 i = 0; i < 12; i++) {
        u64 k = i * 13 + 7; /* spread across buckets */
        int v = (int)(i * 100);
        result__Bool_Error r = hashmap_insert(&m, &k, &v);
        EXPECT(result__Bool_Error_is_ok(r));
    }
    EXPECT(hashmap_len(&m) == 12);

    /* Remove even indices */
    for (u64 i = 0; i < 12; i += 2) {
        u64 k = i * 13 + 7;
        result_hashmap_val_t_Error r = hashmap_remove(&m, &k);
        EXPECT(result_hashmap_val_t_Error_is_ok(r));
        EXPECT(result_hashmap_val_t_Error_unwrap(r) == (int)(i * 100));
    }
    EXPECT(hashmap_len(&m) == 6);

    /* Odd-indexed keys still present with correct values */
    for (u64 i = 1; i < 12; i += 2) {
        u64 k = i * 13 + 7;
        option_hashmap_val_t o = hashmap_get(&m, &k);
        EXPECT(option_hashmap_val_t_is_some(o));
        EXPECT(option_hashmap_val_t_unwrap(o) == (int)(i * 100));
    }

    /* Even-indexed keys gone */
    for (u64 i = 0; i < 12; i += 2) {
        u64 k = i * 13 + 7;
        EXPECT(!hashmap_contains_key(&m, &k));
    }
}

/* Each occupied slot is as far from its key's own place as its count says, with
 * no empty slot between them; each other is empty in every field; and there are
 * as many as the map has keys. */
static bool table_is_sound(const hashmap* m)
{
    const usize mask = m->capacity - 1u;
    usize       many = 0u;
    for (usize i = 0u; i < m->capacity; i++) {
        const hashmap_slot* const at = &m->slots[i];
        if (!at->occupied) {
            if ((at->hash != 0u) || (at->psl != 0u)) { return false; }
            continue;
        }
        many++;
        if ((usize)at->psl != ((i - (usize)at->hash) & mask)) { return false; }
        for (usize k = 1u; k <= (usize)at->psl; k++) {
            if (!m->slots[(i - k) & mask].occupied) { return false; }
        }
    }
    return many == m->len;
}

/* Three thousand steps, keys put in, changed and taken out in no order, two of
 * them for each slot: the table is sound after each, and it says of each key what
 * an array beside it says. A mask picks the key, not a remainder, from which Visual
 * C++'s analyzer does not see that the index stays in the array (VERIFY-415). */
static void test_table_after_each_step(void)
{
    enum { CAP = 32, KEYS = 64 };
    static hashmap_slot buf[CAP];
    static int          held[KEYS];          /* the value, or -1 */
    hashmap m;
    u32     x   = 7u;
    usize   len = 0u;
    init_map(&m, buf, sizeof buf, CAP);
    for (usize i = 0u; i < KEYS; i++) { held[i] = -1; }
    for (int step = 0; step < 3000; step++) {
        x = (x * 1103515245u) + 12345u;
        const usize at = (x >> 16) & (KEYS - 1u);
        const u64   k  = at;
        if (((x >> 8) & 3u) != 0u) {
            const bool room = (held[at] >= 0) || (len < 24u);    /* three quarters of 32 */
            EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k, &step)) == room);
            if (room) { len += (held[at] < 0) ? 1u : 0u; held[at] = step; }
        } else {
            const result_hashmap_val_t_Error r = hashmap_remove(&m, &k);
            EXPECT(result_hashmap_val_t_Error_is_ok(r) == (held[at] >= 0));
            if (held[at] >= 0) {
                EXPECT(result_hashmap_val_t_Error_unwrap(r) == held[at]);
                held[at] = -1;
                len--;
            }
        }
        EXPECT(hashmap_len(&m) == len && table_is_sound(&m));
        const usize there = (x >> 20) & (KEYS - 1u);
        const u64   other = there;
        const int*  got   = hashmap_get_or_null(&m, &other);
        EXPECT((got == NULL) ? (held[there] < 0) : (*got == held[there]));
        EXPECT(hashmap_contains_key(&m, &other) == (held[there] >= 0));
    }
}

/* A key in the first slot is counted, collected and printed; and what does not
 * fit in the text's buffer, by as little as one byte, is refused. */
static void test_first_slot_and_last_byte(void)
{
    hashmap_slot buf[4];
    u64          kb[2];
    int          vb[2];
    vec_u64      keys = vec_u64_init(kb, 2);
    vec_int      vals = vec_int_init(vb, 2);
    char         want[80];
    char         text[80];
    usize        len;
    StringBuf    sb;
    hashmap      m;
    const u64    k = 4u;                     /* its place is slot 0 */
    const int    v = 5;
    init_map(&m, buf, sizeof buf, 4);
    EXPECT(result__Bool_Error_unwrap(hashmap_insert(&m, &k, &v)));
    EXPECT(buf[0].occupied);
    EXPECT(result__Bool_Error_unwrap(hashmap_collect_keys(&m, &keys)));
    EXPECT(result__Bool_Error_unwrap(hashmap_collect_values(&m, &vals)));
    EXPECT(vec_u64_len(&keys) == 1u && kb[0] == 4u && vec_int_len(&vals) == 1u && vb[0] == 5);
    EXPECT(result__Bool_Error_unwrap_err(hashmap_collect_keys(&m, NULL)) == ERR_INVALID_ARG);
    EXPECT(result__Bool_Error_unwrap_err(hashmap_collect_values(&m, NULL)) == ERR_INVALID_ARG);
    (void)snprintf(want, sizeof want, "hashmap { len=1, cap=4, load=%.3f } {\n  [4] => 5\n}\n", 0.25);
    len = strlen(want);
    for (usize n = 2u; n <= len; n++) {
        stringbuf_init_buffer(&sb, text, n);
        EXPECT(!hashmap_to_stringbuf(&sb, &m));
    }
    stringbuf_init_buffer(&sb, text, len + 1u);
    EXPECT(hashmap_to_stringbuf(&sb, &m) && strcmp(stringbuf_str(&sb), want) == 0);

    /* and of a map of one slot, which it fills */
    init_map(&m, buf, sizeof buf, 1);
    EXPECT(result__Bool_Error_unwrap(hashmap_insert(&m, &k, &v)));
    (void)snprintf(want, sizeof want, "hashmap { len=1, cap=1, load=%.3f } {\n  [", 1.0);
    stringbuf_init_buffer(&sb, text, sizeof text);
    EXPECT(hashmap_to_stringbuf(&sb, &m) && strstr(stringbuf_str(&sb), want) == stringbuf_str(&sb));
    EXPECT(strstr(stringbuf_str(&sb), "] => 5\n}\n") != NULL);
}

/* ── CANON_LIFETIME_DEBUG: lifetime token semantics ──────────────────────── *
 *
 * State-level assertions on m.lt. Borrow-side end-to-end validation
 * (firing require_msg via lifetime_assert_valid) is covered in Phase 4
 * tests in borrow_test.c.
 *
 * Contract per the file docblock:
 *   - hashmap_init opens the lifetime.
 *   - Hashmap has NO destructor — no close test.
 *   - Every successful mutating op restamps: insert (new key, update,
 *     and Robin Hood paths all restamp uniformly), remove, clear.
 *   - Error paths do not restamp.
 *   - Read-only ops (get, get_or_null, contains_key, iter_next, queries)
 *     preserve the id.
 */

#ifdef CANON_LIFETIME_DEBUG

static void test_lifetime_init_opens_token(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);
    EXPECT(m.lt.open == true);
    EXPECT(m.lt.id != REGION_ID_STATIC);
}

static void test_lifetime_insert_restamps(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);
    region_id_t id_before = m.lt.id;

    /* new key inserted — restamps */
    u64 k = 42; int v = 100;
    hashmap_insert(&m, &k, &v);
    EXPECT(m.lt.id != id_before);
    EXPECT(m.lt.open == true);

    /* update existing key — also restamps (slot value mutated) */
    region_id_t id_after_first = m.lt.id;
    v = 200;
    hashmap_insert(&m, &k, &v);
    EXPECT(m.lt.id != id_after_first);

    /* second new key — restamps again */
    region_id_t id_after_update = m.lt.id;
    u64 k2 = 43; int v2 = 7;
    hashmap_insert(&m, &k2, &v2);
    EXPECT(m.lt.id != id_after_update);
}

static void test_lifetime_insert_error_paths_preserve_id(void)
{
    /* Capacity exceeded does NOT restamp — nothing changed. */
    hashmap_slot buf[4];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 4);

    u64 k; int v = 0;
    k = 1; hashmap_insert(&m, &k, &v);
    k = 2; hashmap_insert(&m, &k, &v);
    k = 3; hashmap_insert(&m, &k, &v);

    region_id_t id_full = m.lt.id;
    k = 4;
    result__Bool_Error r = hashmap_insert(&m, &k, &v);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(m.lt.id == id_full); /* error path preserves id */

    /* NULL-arg error paths also preserve id */
    region_id_t id_before_null = m.lt.id;
    r = hashmap_insert(&m, NULL, &v);
    EXPECT(!result__Bool_Error_is_ok(r));
    EXPECT(m.lt.id == id_before_null);
}

static void test_lifetime_remove_restamps(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 k = 1; int v = 10;
    hashmap_insert(&m, &k, &v);

    region_id_t id_before = m.lt.id;
    result_hashmap_val_t_Error r = hashmap_remove(&m, &k);
    EXPECT(result_hashmap_val_t_Error_is_ok(r));
    EXPECT(m.lt.id != id_before);
    EXPECT(m.lt.open == true);

    /* remove of non-existent key does NOT restamp */
    region_id_t id_stable = m.lt.id;
    u64 absent = 999;
    r = hashmap_remove(&m, &absent);
    EXPECT(!result_hashmap_val_t_Error_is_ok(r));
    EXPECT(m.lt.id == id_stable);
}

static void test_lifetime_clear_restamps(void)
{
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 k = 1; int v = 10;
    hashmap_insert(&m, &k, &v);

    region_id_t id_before = m.lt.id;
    hashmap_clear(&m);
    EXPECT(m.lt.id != id_before);
    EXPECT(m.lt.open == true);
}

static void test_lifetime_read_only_ops_preserve_id(void)
{
    /* get, get_or_null, contains_key, iter_next, and all queries
     * must NOT touch lt. This documents the contract — if any read-only
     * op accidentally restamps, this fires. */
    hashmap_slot buf[8];  /* aligned for the slots (VERIFY-054) */
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);

    u64 k = 1; int v = 10;
    hashmap_insert(&m, &k, &v);

    region_id_t id_before = m.lt.id;

    /* get */
    (void)hashmap_get(&m, &k);
    EXPECT(m.lt.id == id_before);

    /* get_or_null */
    (void)hashmap_get_or_null(&m, &k);
    EXPECT(m.lt.id == id_before);

    /* contains_key */
    (void)hashmap_contains_key(&m, &k);
    EXPECT(m.lt.id == id_before);

    /* iter_next */
    usize iter = 0;
    const u64* ik;
    const int* iv;
    while (hashmap_iter_next(&m, &iter, &ik, &iv)) { /* iterate */ }
    EXPECT(m.lt.id == id_before);

    /* queries */
    (void)hashmap_len(&m);
    (void)hashmap_capacity(&m);
    (void)hashmap_is_empty(&m);
    (void)hashmap_load_factor(&m);
    EXPECT(m.lt.id == id_before);
}

#endif /* CANON_LIFETIME_DEBUG */

/* ── Suppress unused generated functions ────────────────────────────────── */

static void hashmap_suppress_unused(void)
{
    /* option_hashmap_val_t — only is_some, is_none, unwrap used in tests */
    (void)option_hashmap_val_t_get;
    (void)option_hashmap_val_t_unwrap_or;
    (void)option_hashmap_val_t_expect;
    (void)option_hashmap_val_t_map;
    (void)option_hashmap_val_t_and_then;
    (void)option_hashmap_val_t_or_else;
    (void)option_hashmap_val_t_filter;
    (void)option_hashmap_val_t_combine_with;
    (void)option_hashmap_val_t_replace;
    (void)option_hashmap_val_t_take;
    (void)option_hashmap_val_t_eq;

    /* result__Bool_Error — combinators not tested here (covered by result_test) */
    (void)result__Bool_Error_get_ok;
    (void)result__Bool_Error_get_err;
    (void)result__Bool_Error_is_err;
    (void)result__Bool_Error_unwrap_or;
    (void)result__Bool_Error_expect;
    (void)result__Bool_Error_map;
    (void)result__Bool_Error_map_err;
    (void)result__Bool_Error_and_then;
    (void)result__Bool_Error_or_else;
    (void)result__Bool_Error_and;
    (void)result__Bool_Error_or;
    (void)result__Bool_Error_eq;

    /* result_hashmap_val_t_Error — combinators not tested here */
    (void)result_hashmap_val_t_Error_is_err;
    (void)result_hashmap_val_t_Error_get_ok;
    (void)result_hashmap_val_t_Error_get_err;
    (void)result_hashmap_val_t_Error_unwrap_or;
    (void)result_hashmap_val_t_Error_expect;
    (void)result_hashmap_val_t_Error_map;
    (void)result_hashmap_val_t_Error_map_err;
    (void)result_hashmap_val_t_Error_and_then;
    (void)result_hashmap_val_t_Error_or_else;
    (void)result_hashmap_val_t_Error_and;
    (void)result_hashmap_val_t_Error_or;
    (void)result_hashmap_val_t_Error_eq;

    /* Lifetime helpers — exercised under CANON_LIFETIME_DEBUG only.
     * Reference unconditionally so release builds don't warn about
     * unused inlines either. */
    (void)hashmap_lifetime_open_;
    (void)hashmap_lifetime_restamp_;
}

/* ── Unit test entry point ───────────────────────────────────────────────── */

/* ── VERIFY-054 ──────────────────────────────────────────────────────────── */

static void test_range_and_fmt(void)
{
    hashmap_slot b[16];
    hashmap m;
    if (!result__Bool_Error_is_ok(hashmap_init(&m, bytes_from(b, sizeof b), 16, NULL))) {
        EXPECT(false);   /* init failed */
        return;
    }
    for (u64 k = 1; k <= 5; k++) {
        int v = (int)(k * 10u);
        EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k, &v)));
    }

    u64 kb[8]; int vb[8];
    vec_u64 keys = vec_u64_init(kb, 8);
    vec_int vals = vec_int_init(vb, 8);
    EXPECT(result__Bool_Error_is_ok(hashmap_collect_keys(&m, &keys)));
    EXPECT(result__Bool_Error_is_ok(hashmap_collect_values(&m, &vals)));
    EXPECT(vec_u64_len(&keys) == 5 && vec_int_len(&vals) == 5);
    u64 ksum = 0; int vsum = 0;
    for (usize i = 0; i < 5; i++) { ksum += kb[i]; vsum += vb[i]; }
    EXPECT(ksum == 15u && vsum == 150);

    /* a vec too small for the keys */
    u64 small[2];
    vec_u64 few = vec_u64_init(small, 2);
    EXPECT(result__Bool_Error_is_err(hashmap_collect_keys(&m, &few)));

    char text[256];
    StringBuf sb;
    stringbuf_init_buffer(&sb, text, sizeof text);
    EXPECT(hashmap_to_stringbuf(&sb, &m));
    EXPECT(strstr(stringbuf_str(&sb), "len=5") != NULL);
    EXPECT(strstr(stringbuf_str(&sb), "[3] => 30") != NULL);

    /* VERIFY-092: the header line, its len and cap printed without %zu by
     * a conversion that holds a usize (VERIFY-091) */
    EXPECT(strstr(stringbuf_str(&sb), "hashmap { len=5, cap=16, load=") != NULL);
    EXPECT(sizeof(hashmap_usize_fmt_) >= sizeof(usize));
}

/* VERIFY-054: the extensions' refusals. range: NULL arguments, and a vec too
 * small for the values. fmt: a StringBuf too small at each point of the
 * text, every size from 2 bytes (stringbuf_init_buffer's least) up to one
 * that fits. */
static void test_range_fmt_refusals(void)
{
    hashmap_slot b[8];
    hashmap m;
    if (!result__Bool_Error_is_ok(hashmap_init(&m, bytes_from(b, sizeof b), 8, NULL))) {
        EXPECT(false);   /* init failed */
        return;
    }
    u64 k = 3; int v = 44;
    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k, &v)));
    u64 k2 = 4; int v2 = 55;
    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k2, &v2)));

    u64 kb[4]; int vb[1];
    vec_u64 keys = vec_u64_init(kb, 4);
    vec_int vals = vec_int_init(vb, 1);
    EXPECT(result__Bool_Error_is_err(hashmap_collect_keys(NULL, &keys)));
    EXPECT(result__Bool_Error_is_err(hashmap_collect_keys(&m, NULL)));
    EXPECT(result__Bool_Error_is_err(hashmap_collect_values(NULL, &vals)));
    EXPECT(result__Bool_Error_is_err(hashmap_collect_values(&m, NULL)));
    EXPECT(result__Bool_Error_is_err(hashmap_collect_values(&m, &vals)));   /* 2 values, room for 1 */

    bool fitted = false;
    for (usize size = 2; size <= 128u && !fitted; size++) {   /* init requires 2 */
        char text[128];
        StringBuf sb;
        stringbuf_init_buffer(&sb, text, size);
        fitted = hashmap_to_stringbuf(&sb, &m);
    }
    EXPECT(fitted);
}

/* H1: a buffer misaligned for the slots is refused */
static void test_misaligned_buffer_refused(void)
{
    static hashmap_slot store[9];
    u8* raw = (u8*)(void*)store;
    hashmap m;
    result__Bool_Error r = hashmap_init(&m, bytes_from(raw + 1, 8 * sizeof(hashmap_slot)), 8, NULL);
    EXPECT(result__Bool_Error_is_err(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
    r = hashmap_init(&m, bytes_from(raw, 8 * sizeof(hashmap_slot)), 8, NULL);
    EXPECT(result__Bool_Error_is_ok(r));
#if defined(_MSC_VER) && defined(_M_IX86)
    /* VERIFY-180: 32-bit MSVC keeps its stack at 4, so there a slot's 8
       counts as 4: a buffer 4 bytes past an 8 is taken, as a slot array on
       that stack may be placed. */
    r = hashmap_init(&m, bytes_from(raw + 4, 8 * sizeof(hashmap_slot)), 8, NULL);
    EXPECT(result__Bool_Error_is_ok(r));
#endif
}

/* H2: the cap is capacity - capacity / 4 entries: 75% from capacity 4 on;
   at capacities 1 and 2 every slot can be filled. */
static void test_load_cap_small(void)
{
    const usize caps[3] = {1u, 2u, 4u};
    const usize most[3] = {1u, 2u, 3u};
    for (usize c = 0; c < 3u; c++) {
        hashmap_slot b[4];
        hashmap m;
        if (!result__Bool_Error_is_ok(hashmap_init(&m, bytes_from(b, caps[c] * sizeof(hashmap_slot)), caps[c], NULL))) {
            EXPECT(false);   /* init failed */
            continue;
        }
        usize stored = 0;
        for (u64 k = 1; k <= 5u; k++) {
            int v = (int)k;
            if (result__Bool_Error_is_ok(hashmap_insert(&m, &k, &v))) { stored++; }
        }
        EXPECT(stored == most[c]);
        for (u64 k = 1; k <= stored; k++) {
            EXPECT(hashmap_contains_key(&m, &k));
        }
    }
}

/* Counts the occupied slots by iterating. */
static usize hashmap_count_by_iter(const hashmap* m)
{
    usize iter = 0;
    usize n    = 0;
    const u64* k;
    const int* v;
    while (hashmap_iter_next(m, &iter, &k, &v)) { n++; }
    return n;
}

/* VERIFY-056: remove from a map with every slot occupied, which only
   capacities 1 and 2 allow. The shift used to run out of steps and leave
   its last slot occupied: the removed key stayed, and a second remove of it
   wrapped len. Capacity 1, then every pair of keys at capacity 2, removed
   in both orders, so that both placements (one home, two homes) occur. */
static void test_remove_full_small(void)
{
    hashmap_slot b[2];
    hashmap m;
    u64 k1 = 1;
    int v1 = 10;

    if (!result__Bool_Error_is_ok(hashmap_init(&m, bytes_from(b, sizeof(hashmap_slot)), 1u, NULL))) {
        EXPECT(false);   /* init failed */
        return;
    }
    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k1, &v1)));
    EXPECT(result_hashmap_val_t_Error_is_ok(hashmap_remove(&m, &k1)));
    EXPECT(!hashmap_contains_key(&m, &k1));
    EXPECT(hashmap_len(&m) == 0u);
    EXPECT(hashmap_count_by_iter(&m) == 0u);
    result_hashmap_val_t_Error again = hashmap_remove(&m, &k1);
    EXPECT(result_hashmap_val_t_Error_is_err(again));
    EXPECT(result_hashmap_val_t_Error_unwrap_err(again) == ERR_NOT_FOUND);
    EXPECT(hashmap_len(&m) == 0u);
    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k1, &v1)));
    EXPECT(hashmap_len(&m) == 1u);

    for (u64 a = 1; a <= 8u; a++) {
        for (u64 c = 1; c <= 8u; c++) {
            if (a == c) { continue; }
            if (!result__Bool_Error_is_ok(hashmap_init(&m, bytes_from(b, 2u * sizeof(hashmap_slot)), 2u, NULL))) {
                EXPECT(false);   /* init failed */
                continue;
            }
            int va = (int)a;
            int vc = (int)c;
            EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &a, &va)));
            EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &c, &vc)));
            EXPECT(hashmap_len(&m) == 2u);

            EXPECT(result_hashmap_val_t_Error_is_ok(hashmap_remove(&m, &a)));
            EXPECT(!hashmap_contains_key(&m, &a));
            EXPECT(hashmap_contains_key(&m, &c));
            EXPECT(hashmap_len(&m) == 1u);
            EXPECT(hashmap_count_by_iter(&m) == 1u);

            EXPECT(result_hashmap_val_t_Error_is_ok(hashmap_remove(&m, &c)));
            EXPECT(!hashmap_contains_key(&m, &c));
            EXPECT(hashmap_len(&m) == 0u);
            EXPECT(hashmap_count_by_iter(&m) == 0u);
            EXPECT(result_hashmap_val_t_Error_is_err(hashmap_remove(&m, &c)));
            EXPECT(hashmap_len(&m) == 0u);
        }
    }
}

/* ── MCDC-021: the paths no test above takes ──────────────────────────── */

/* Guards that reject what the documented domain excludes, each tested with
   such an input, as VERIFY-031's policy has it: no slot is touched.
   buffer_size's product overflows; init's capacity, a power of two beyond
   the 2^30 its contract allows, overflows it too; and load_factor and
   to_stringbuf guard a map of capacity 0, which no init makes. Its slots
   point at a real buffer, so that iter_next's requirement holds, and it
   finds no slot to visit. */
static void test_domain_guards(void)
{
    hashmap_slot b[1];
    hashmap m;
    hashmap z = {0};
    const usize top = (usize)1 << (sizeof(usize) * 8u - 1u);
    char text[64];
    char want[64];
    StringBuf sb;

    EXPECT(hashmap_buffer_size(CANON_USIZE_MAX) == 0u);
    result__Bool_Error r = hashmap_init(&m, bytes_from(b, sizeof(b)), top, NULL);
    EXPECT(result__Bool_Error_is_err(r));
    EXPECT(result__Bool_Error_unwrap_err(r) == ERR_BUFFER_TOO_SMALL);

    z.slots = b;
    EXPECT(hashmap_load_factor(&z) == 0.0);
    stringbuf_init_buffer(&sb, text, sizeof text);
    EXPECT(hashmap_to_stringbuf(&sb, &z));
    (void)snprintf(want, sizeof want, "hashmap { len=0, cap=0, load=%.3f } {", 0.0);
    EXPECT(strstr(stringbuf_str(&sb), want) != NULL);
}

/* Robin Hood's steal, and each lookup's early stop. At capacity 8, keys 1
   and 9 share home 5, and key 6's home is 6. Inserted in the order 1, 6, 9,
   9 passes 1 at slot 5 and takes slot 6 from 6, which is nearer its home
   than 9 is to its own; 6 moves to slot 7. Key 17, missing, has home 5
   too: each lookup stops at slot 7, whose key is one slot from its home
   where 17 would be two. 9 is found past 1, whose hash is not its own. */
static void test_probe_order(void)
{
    hashmap_slot buf[8];
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);
    const u64 k1 = 1, k6 = 6, k9 = 9, k17 = 17;
    int v = 0;

    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k1, &v)));
    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k6, &v)));
    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k9, &v)));
    EXPECT(hashmap_len(&m) == 3u);
    EXPECT(m.slots[5].occupied && m.slots[5].key == k1);
    EXPECT(m.slots[6].occupied && m.slots[6].key == k9);
    EXPECT(m.slots[7].occupied && m.slots[7].key == k6);

    EXPECT(!hashmap_contains_key(&m, &k17));
    EXPECT(hashmap_get_or_null(&m, &k17) == NULL);
    result_hashmap_val_t_Error r = hashmap_remove(&m, &k17);
    EXPECT(result_hashmap_val_t_Error_is_err(r));
    EXPECT(result_hashmap_val_t_Error_unwrap_err(r) == ERR_NOT_FOUND);

    EXPECT(hashmap_get_or_null(&m, &k9) != NULL);
    EXPECT(result_hashmap_val_t_Error_is_ok(hashmap_remove(&m, &k9)));
    EXPECT(hashmap_len(&m) == 2u);
    EXPECT(hashmap_contains_key(&m, &k1));
    EXPECT(hashmap_contains_key(&m, &k6));
    EXPECT(!hashmap_contains_key(&m, &k9));
}

/* Two keys with one hash: key 0 hashes to 0, which hashmap makes 1, and the
   multiplier's inverse hashes to 1. Each lookup of the inverse meets key 0
   at home 1, its hash equal and its key not; insert places the inverse past
   it, where each lookup then finds it. */
static void test_equal_hashes(void)
{
    hashmap_slot buf[8];
    hashmap m;
    init_map(&m, buf, sizeof(buf), 8);
    const u64 k0 = 0;
    u64 inv = HASH_MULT;   /* Newton's iteration: correct to 3 bits, then 6, 12, 24, 48, 96 */
    for (int i = 0; i < 5; i++) { inv *= 2u - HASH_MULT * inv; }
    int v0 = 10;
    int v1 = 11;

    EXPECT(inv * HASH_MULT == 1u);
    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k0, &v0)));
    EXPECT(m.slots[1].occupied && m.slots[1].hash == 1u);
    EXPECT(!hashmap_contains_key(&m, &inv));
    EXPECT(hashmap_get_or_null(&m, &inv) == NULL);
    EXPECT(result_hashmap_val_t_Error_is_err(hashmap_remove(&m, &inv)));

    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &inv, &v1)));
    EXPECT(hashmap_len(&m) == 2u);
    option_hashmap_val_t o = hashmap_get(&m, &inv);
    EXPECT(option_hashmap_val_t_is_some(o));
    EXPECT(option_hashmap_val_t_unwrap(o) == 11);
    int* p = hashmap_get_or_null(&m, &inv);
    EXPECT_NOT_NULL(p);
    EXPECT(*p == 11);
    result_hashmap_val_t_Error r = hashmap_remove(&m, &inv);
    EXPECT(result_hashmap_val_t_Error_is_ok(r));
    EXPECT(result_hashmap_val_t_Error_unwrap(r) == 11);
    EXPECT(hashmap_contains_key(&m, &k0));
}

/* A full map, which only capacities 1 and 2 allow: the probe for a missing
   key visits every slot, and each lookup's loop runs out. At capacity 2,
   keys 2 and 4 share home 0, 4 one slot from it, and 6, missing, has home
   0 too. */
static void test_full_map_missing_key(void)
{
    hashmap_slot b[2];
    hashmap m;
    init_map(&m, b, sizeof(b), 2);
    const u64 k2 = 2, k4 = 4, k6 = 6;
    int v = 0;

    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k2, &v)));
    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k4, &v)));
    EXPECT(hashmap_len(&m) == 2u);
    EXPECT(!hashmap_contains_key(&m, &k6));
    EXPECT(hashmap_get_or_null(&m, &k6) == NULL);
    result_hashmap_val_t_Error r = hashmap_remove(&m, &k6);
    EXPECT(result_hashmap_val_t_Error_is_err(r));
    EXPECT(result_hashmap_val_t_Error_unwrap_err(r) == ERR_NOT_FOUND);
    EXPECT(hashmap_len(&m) == 2u);
}

/* iter_next with one of its outputs NULL, which its contract allows. */
static void test_iter_null_outputs(void)
{
    hashmap_slot buf[4];
    hashmap m;
    init_map(&m, buf, sizeof(buf), 4);
    const u64 k = 3;
    int v = 30;
    usize it = 0;
    const u64* kp = NULL;
    const int* vp = NULL;

    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&m, &k, &v)));
    EXPECT(hashmap_iter_next(&m, &it, NULL, &vp));
    EXPECT_NOT_NULL(vp);
    EXPECT(*vp == 30);
    it = 0;
    EXPECT(hashmap_iter_next(&m, &it, &kp, NULL));
    EXPECT_NOT_NULL(kp);
    EXPECT(*kp == 3u);
}

/* A map that is NULL or was never made, and a key that is not there to read,
 * for each function that asks, by message. */
static void test_contracts_fire(void)
{
    static hashmap_slot slots[8];
    static hashmap      m;
    static hashmap      unmade;
    static vec_u64      keys;
    static vec_int      vals;
    static StringBuf    sb;
    static u64          k;
    static int          v;
    static usize        at;
    #define NO_MAP FIRES_NULL(hashmap*)
    #define NO_KEY FIRES_NULL(u64*)
    init_map(&m, slots, sizeof slots, 8u);
    EXPECT_FIRES(hashmap_clear(NO_MAP),                       "hashmap_clear: map cannot be NULL");
    EXPECT_FIRES(hashmap_clear(&unmade),                      "hashmap_clear: map is uninitialized");
    EXPECT_FIRES((void)hashmap_len(NO_MAP),                   "hashmap_len: map cannot be NULL");
    EXPECT_FIRES((void)hashmap_capacity(NO_MAP),              "hashmap_capacity: map cannot be NULL");
    EXPECT_FIRES((void)hashmap_is_empty(NO_MAP),              "hashmap_is_empty: map cannot be NULL");
    EXPECT_FIRES((void)hashmap_load_factor(NO_MAP),           "hashmap_load_factor: map cannot be NULL");
    EXPECT_FIRES((void)hashmap_get_or_null(NO_MAP, &k),       "hashmap_get_or_null: map cannot be NULL");
    EXPECT_FIRES((void)hashmap_get_or_null(&unmade, &k),      "hashmap_get_or_null: map is uninitialized");
    EXPECT_FIRES((void)hashmap_get_or_null(&m, NO_KEY),       "hashmap_get_or_null: key cannot be NULL");
    EXPECT_FIRES((void)hashmap_insert(&unmade, &k, &v),       "hashmap_insert: map is uninitialized");
    EXPECT_FIRES((void)hashmap_get(NO_MAP, &k),               "hashmap_get: map cannot be NULL");
    EXPECT_FIRES((void)hashmap_get(&unmade, &k),              "hashmap_get: map is uninitialized");
    EXPECT_FIRES((void)hashmap_get(&m, NO_KEY),               "hashmap_get: key cannot be NULL");
    EXPECT_FIRES((void)hashmap_contains_key(NO_MAP, &k),      "hashmap_contains_key: map cannot be NULL");
    EXPECT_FIRES((void)hashmap_contains_key(&m, NO_KEY),      "hashmap_contains_key: key cannot be NULL");
    EXPECT_FIRES((void)hashmap_remove(&unmade, &k),           "hashmap_remove: map is uninitialized");
    EXPECT_FIRES((void)hashmap_iter_next(NO_MAP, &at, NULL, NULL),  "hashmap_iter_next: map cannot be NULL");
    EXPECT_FIRES((void)hashmap_iter_next(&unmade, &at, NULL, NULL), "hashmap_iter_next: map is uninitialized");
    EXPECT_FIRES((void)hashmap_iter_next(&m, FIRES_NULL(usize*), NULL, NULL), "hashmap_iter_next: iter cannot be NULL");
    EXPECT_FIRES((void)hashmap_collect_keys(&unmade, &keys),  "hashmap_collect_keys: map is uninitialized");
    EXPECT_FIRES((void)hashmap_collect_values(&unmade, &vals), "hashmap_collect_values: map is uninitialized");
    EXPECT_FIRES((void)hashmap_to_stringbuf(FIRES_NULL(StringBuf*), &m), "hashmap_to_stringbuf: sb cannot be NULL");
    EXPECT_FIRES((void)hashmap_to_stringbuf(&sb, NO_MAP),     "hashmap_to_stringbuf: map cannot be NULL");
    EXPECT(hashmap_is_empty(&m));
    #undef NO_MAP
    #undef NO_KEY
}

int main(void)
{
    (void)hashmap_suppress_unused;

    /* buffer_size */
    test_buffer_size();

    /* init — valid and errors */
    test_init_valid();
    test_init_null_map();
    test_init_null_buf();
    test_init_zero_capacity();
    test_init_non_power_of_two();
    test_init_buf_too_small();

    /* queries on empty */
    /* (covered by test_init_valid) */

    /* insert */
    test_insert_new_key();
    test_insert_update();
    test_insert_capacity_exceeded();
    test_insert_update_at_limit();
    test_insert_null_errors();

    /* get */
    test_context();
    test_get_found();
    test_get_not_found();
    test_get_multiple_keys();

    /* get_or_null */
    test_get_or_null_found();
    test_get_or_null_not_found();

    /* contains_key */
    test_contains_key();

    /* remove */
    test_remove_found();
    test_remove_not_found();
    test_remove_null_errors();
    test_remove_then_reinsert();

    /* clear */
    test_clear();

    /* load_factor */
    test_load_factor();

    /* iteration */
    test_iter_visits_all();
    test_iter_empty_map();
    test_iter_after_remove();
    test_for_each();

    /* stress */
    test_robin_hood_stress();
    test_table_after_each_step();
    test_first_slot_and_last_byte();

    /* VERIFY-054 */
    test_range_and_fmt();
    test_range_fmt_refusals();
    test_misaligned_buffer_refused();
    test_load_cap_small();
    test_remove_full_small();

    /* MCDC-021 */
    test_domain_guards();
    test_probe_order();
    test_equal_hashes();
    test_full_map_missing_key();
    test_iter_null_outputs();

#ifdef CANON_LIFETIME_DEBUG
    test_lifetime_init_opens_token();
    test_lifetime_insert_restamps();
    test_lifetime_insert_error_paths_preserve_id();
    test_lifetime_remove_restamps();
    test_lifetime_clear_restamps();
    test_lifetime_read_only_ops_preserve_id();
#endif
    test_contracts_fire();

    if (g_failed == 0) {
        printf("OK  hashmap_test  (all assertions passed)\n");
        return 0;
    }
    fprintf(stderr, "FAILED  hashmap_test  (%d assertion(s) failed)\n", g_failed);
    return 1;
}

#else /* CANON_FUZZING */

/* ════════════════════════════════════════════════════════════════════════════
   Fuzz entry point
   ════════════════════════════════════════════════════════════════════════════ */

/*
 * Suppress functions not exercised in the fuzz path.
 */
static void hashmap_fuzz_suppress_unused(void)
{
    /* option_hashmap_val_t */
    (void)option_hashmap_val_t_is_none;
    (void)option_hashmap_val_t_get;
    (void)option_hashmap_val_t_unwrap_or;
    (void)option_hashmap_val_t_expect;
    (void)option_hashmap_val_t_map;
    (void)option_hashmap_val_t_and_then;
    (void)option_hashmap_val_t_or_else;
    (void)option_hashmap_val_t_filter;
    (void)option_hashmap_val_t_combine_with;
    (void)option_hashmap_val_t_replace;
    (void)option_hashmap_val_t_take;
    (void)option_hashmap_val_t_eq;

    /* result__Bool_Error */
    (void)result__Bool_Error_is_err;
    (void)result__Bool_Error_get_ok;
    (void)result__Bool_Error_get_err;
    (void)result__Bool_Error_unwrap;
    (void)result__Bool_Error_unwrap_or;
    (void)result__Bool_Error_unwrap_err;
    (void)result__Bool_Error_expect;
    (void)result__Bool_Error_map;
    (void)result__Bool_Error_map_err;
    (void)result__Bool_Error_and_then;
    (void)result__Bool_Error_or_else;
    (void)result__Bool_Error_and;
    (void)result__Bool_Error_or;
    (void)result__Bool_Error_eq;

    /* result_hashmap_val_t_Error */
    (void)result_hashmap_val_t_Error_is_err;
    (void)result_hashmap_val_t_Error_get_ok;
    (void)result_hashmap_val_t_Error_get_err;
    (void)result_hashmap_val_t_Error_unwrap_or;
    (void)result_hashmap_val_t_Error_expect;
    (void)result_hashmap_val_t_Error_map;
    (void)result_hashmap_val_t_Error_map_err;
    (void)result_hashmap_val_t_Error_and_then;
    (void)result_hashmap_val_t_Error_or_else;
    (void)result_hashmap_val_t_Error_and;
    (void)result_hashmap_val_t_Error_or;
    (void)result_hashmap_val_t_Error_eq;

    /* hashmap functions not used in fuzz path */
    (void)hashmap_capacity;
    (void)hashmap_load_factor;
    (void)hashmap_buffer_size;

    /* Lifetime helpers — always emitted, never called in fuzz path */
    (void)hashmap_lifetime_open_;
    (void)hashmap_lifetime_restamp_;
}

/*
 * Input layout (consumed in order, excess ignored):
 *   [0]    capacity selector — maps to 4, 8, 16, or 32
 *   [1..N] operation stream — each byte:
 *            high nibble: operation index (0-6)
 *            low  nibble: key value (0-15), val = key*10
 *
 * Operations:
 *   0 — insert(key, val)
 *   1 — get(key) — verify against ref
 *   2 — get_or_null(key) — verify against ref
 *   3 — contains_key(key) — verify against ref
 *   4 — remove(key) — verify result and update ref
 *   5 — clear — reset ref
 *   6 — iter_next — count entries, verify matches len
 *
 * Invariants checked after every operation:
 *   - is_empty iff len == 0
 *   - get(key) == Some(ref[key]) iff ref_present[key]
 *   - get_or_null(key) matches ref
 *   - contains_key(key) == ref_present[key]
 *   - remove returns Ok(ref[key]) iff ref_present[key], else Err(NOT_FOUND)
 */

int LLVMFuzzerTestOneInput(const u8* data, usize size)
{
    /* 1 and 2 since VERIFY-056: the only capacities at which every slot can
       be occupied, where remove's shift ran out of steps. */
    static const usize cap_table[6] = {1, 2, 4, 8, 16, 32};

    /* Max capacity is 32 — size the buffer for that */
    hashmap_slot buf[32];  /* aligned for the slots (VERIFY-054) */
    hashmap m;

    (void)hashmap_fuzz_suppress_unused;

    if (size < 2) return 0;

    usize cap       = cap_table[data[0] % 6u];
    usize buf_bytes = cap * sizeof(hashmap_slot);

    result__Bool_Error init_r = hashmap_init(
        &m, bytes_from(buf, buf_bytes), cap, NULL);
    if (!result__Bool_Error_is_ok(init_r)) return 0;

    /*
     * Reference arrays indexed by key (0–15).
     * ref_present[k] == true means key k is in the map with value ref[k].
     */
    int  ref[16];
    bool ref_present[16];
    memset(ref,         0, sizeof(ref));
    memset(ref_present, 0, sizeof(ref_present));

    #define CHECK_INVARIANTS()                                        \
        do {                                                          \
            if (hashmap_is_empty(&m) != (hashmap_len(&m) == 0))      \
                __builtin_trap();                                     \
        } while (0)

    for (usize i = 1; i < size; i++) {
        u8  byte = data[i];
        u8  op   = (u8)(byte >> 4u) % 7u;
        u64 key  = (u64)(byte & 0x0Fu);   /* 0–15 */
        int val  = (int)key * 10;

        switch (op) {

            case 0: { /* insert */
                usize before = hashmap_len(&m);
                result__Bool_Error r = hashmap_insert(&m, &key, &val);
                if (result__Bool_Error_is_ok(r)) {
                    bool was_new = result__Bool_Error_unwrap(r);
                    /* was_new must agree with ref */
                    if (was_new  &&  ref_present[key]) __builtin_trap();
                    if (!was_new && !ref_present[key]) __builtin_trap();
                    /* len must have incremented for new keys */
                    if (was_new && hashmap_len(&m) != before + 1)
                        __builtin_trap();
                    ref[key]         = val;
                    ref_present[key] = true;
                }
                /* ERR_CAPACITY_EXCEEDED is expected at 75% load — not a trap */
                break;
            }

            case 1: { /* get */
                option_hashmap_val_t o = hashmap_get(&m, &key);
                if (ref_present[key]) {
                    if (!option_hashmap_val_t_is_some(o))       __builtin_trap();
                    if (option_hashmap_val_t_unwrap(o) != ref[key]) __builtin_trap();
                } else {
                    if (option_hashmap_val_t_is_some(o))        __builtin_trap();
                }
                break;
            }

            case 2: { /* get_or_null */
                int* ptr = hashmap_get_or_null(&m, &key);
                if (ref_present[key]) {
                    if (!ptr)            __builtin_trap();
                    if (*ptr != ref[key]) __builtin_trap();
                } else {
                    if (ptr)             __builtin_trap();
                }
                break;
            }

            case 3: { /* contains_key */
                bool has = hashmap_contains_key(&m, &key);
                if (has != ref_present[key]) __builtin_trap();
                break;
            }

            case 4: { /* remove */
                usize before = hashmap_len(&m);
                result_hashmap_val_t_Error r = hashmap_remove(&m, &key);
                if (ref_present[key]) {
                    if (!result_hashmap_val_t_Error_is_ok(r))
                        __builtin_trap();
                    if (result_hashmap_val_t_Error_unwrap(r) != ref[key])
                        __builtin_trap();
                    if (hashmap_len(&m) != before - 1)
                        __builtin_trap();
                    ref_present[key] = false;
                } else {
                    if (result_hashmap_val_t_Error_is_ok(r))
                        __builtin_trap();
                    if (result_hashmap_val_t_Error_unwrap_err(r) != ERR_NOT_FOUND)
                        __builtin_trap();
                }
                break;
            }

            case 5: { /* clear */
                hashmap_clear(&m);
                if (hashmap_len(&m) != 0) __builtin_trap();
                memset(ref_present, 0, sizeof(ref_present));
                break;
            }

            case 6: { /* iter_next — count must match len */
                usize iter_state = 0;
                const u64* ik;
                const int* iv;
                usize count = 0;
                while (hashmap_iter_next(&m, &iter_state, &ik, &iv)) {
                    count++;
                    /* Every iterated key must be in ref */
                    if (*ik > 15)               __builtin_trap();
                    if (!ref_present[*ik])      __builtin_trap();
                    if (*iv != ref[*ik])        __builtin_trap();
                }
                if (count != hashmap_len(&m))   __builtin_trap();
                break;
            }

            default:
                break;
        }

        CHECK_INVARIANTS();
    }

    #undef CHECK_INVARIANTS

    return 0;
}

#endif /* CANON_FUZZING */
