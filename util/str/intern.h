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

#ifndef CANON_UTIL_INTERN_H
#define CANON_UTIL_INTERN_H

#include <stdbool.h>

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/primitives/checked.h"
#include "core/ownership.h"
#include "core/memory.h"
#include "core/slice.h"
#include "core/arena.h"
#include "semantics/result/result.h"
#include "semantics/error.h"

/**
 * @file util/str/intern.h
 * @brief Minimal string interning — returns shared immutable str_t
 *
 * Interning maps unique texts to a single shared copy.
 * All returned views point into the arena — lifetime = arena lifetime.
 *
 * Core properties:
 * ────────────────────────────────────────────────────────────────────────────
 * - Views in, views out — takes and returns str_t (ptr + len), so part of a
 *   larger text is interned as it stands (API-003)
 * - Arena-backed — no heap unless you use a heap arena
 * - Deterministic — fixed capacity, no resizing
 * - Collision-safe — uses FNV-1a + linear probing
 * - Empty text handled efficiently
 * - Thread-safe if arena access is synchronized
 *
 * Contracts:
 * ────────────────────────────────────────────────────────────────────────────
 * - pool must not be NULL — violated → contract abort
 * - arena must not be NULL — violated → contract abort
 * - capacity must be > 0 — violated → contract abort
 * - Pool full or arena exhausted are data errors →
 *   Err(ERR_CAPACITY_EXCEEDED), Err(ERR_OUT_OF_MEMORY)
 *
 * Load factor:
 * ────────────────────────────────────────────────────────────────────────────
 * Linear probing degrades significantly above 70% load. For best performance
 * size capacity to at least ceil(expected_strings / 0.7). Power-of-2
 * capacity is recommended for future hash masking compatibility.
 *
 * Lifetime:
 * ────────────────────────────────────────────────────────────────────────────
 * All interned string data lives in the arena, each text followed by a null
 * terminator: its ptr is a C string too, where it holds no zero byte.
 * Returned str_t values are valid only as long as the arena is alive and has
 * not been reset. Do NOT free individual views — they are not heap-allocated.
 *
 * The pool keeps pointers to those texts, and does not hear of the arena's
 * resets. Do not roll the arena back past a text interned (arena_reset_to), nor
 * reset it, and use the pool afterwards: the next text may take the place of
 * one the pool still knows, and two different texts then have one handle, equal
 * by intern_equals(). Give the pool an arena of its own, or make it anew with
 * intern_pool_init() after a reset.
 *
 * Usage pattern:
 * ────────────────────────────────────────────────────────────────────────────
 *   InternPool pool;
 *   if (!intern_pool_init(&pool, &arena, 1024)) { ... }
 *   result_str_t_Error r = intern_string(&pool, str_from_cstr("hello"));
 *   if (result_str_t_Error_is_err(r)) { ... }
 *   str_t name = result_str_t_Error_unwrap(r);   // the same pointer each time
 */

/* ────────────────────────────────────────────────────────────────────────────
   result_str_t_Error — the interned text, or why there is none

   Shared with util/file.h, under a guard: a program that makes
   result_str_t_Error itself first defines CANON_RESULT_STR_T_ERROR_DEFINED
   too.
   ──────────────────────────────────────────────────────────────────────────── */

#ifndef CANON_RESULT_STR_T_ERROR_DEFINED
#define CANON_RESULT_STR_T_ERROR_DEFINED
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
CANON_RESULT(str_t, Error)
#endif

/**
 * @brief Fixed-size string interning pool backed by an arena
 */
typedef struct {
    Arena*  arena;    ///< all interned string data lives here
    str_t*  entries;  ///< flat hash table of (ptr, len) pairs
    usize   capacity; ///< total number of slots
    usize   count;    ///< number of unique strings currently interned
} InternPool;

/* ────────────────────────────────────────────────────────────────────────────
   Internal: FNV-1a hash over a byte sequence
   ──────────────────────────────────────────────────────────────────────────── */

/*@ axiomatic InternHash {
      // FNV-1a of the first n bytes: for each, XOR it in and multiply, in 64 bits
      logic integer intern_fnv{L}(char* s, integer n) reads s[0 .. n - 1];
      axiom intern_fnv_none{L}: \forall char* s; intern_fnv(s, 0) == 14695981039346656037;
      axiom intern_fnv_next{L}: \forall char* s, integer n; 0 <= n ==>
        intern_fnv(s, n + 1) == (u64)((u64)(intern_fnv(s, n) ^ (u64)(unsigned char)s[n]) * 1099511628211);
    }
 */

/**
 * @brief Computes FNV-1a hash of a byte sequence
 *
 * Returns a non-zero hash. The value 0 is remapped to 1 to avoid
 * collision with the empty-slot sentinel.
 *
 * @remark Internal — do not call directly.
 */
/*@
    requires len == 0 || \valid_read(s + (0 .. len - 1));
    assigns  \nothing;
    ensures  hashed: \result == (intern_fnv(s, len) == 0 ? 1 : intern_fnv(s, len));
    ensures  used: \result != 0;
 */
static inline u64 intern_hash_(borrowed(const char*) s, usize len) {
    u64 h = 14695981039346656037ULL;
    usize i;
    /*@ loop invariant 0 <= i <= len;
        loop invariant so_far: h == intern_fnv(s, i);
        loop assigns i, h;
        loop variant len - i;
     */
    for (i = 0; i < len; i++) {
        h ^= (u64)(unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    return h ? h : 1u;
}

/* ────────────────────────────────────────────────────────────────────────────
   Core interning function — declared before intern_pool_init
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Interns a text — returns the shared view of it
 *
 * If the text is in the pool → returns the existing view (pointer equality).
 * If new → allocates a null-terminated copy in the arena and stores the view.
 *
 * @param pool Valid initialized InternPool (must not be NULL — contract)
 * @param s    Text to intern: any view, an empty one too, whatever its
 *             pointer; str_from_cstr() makes one of a C string
 * @return Ok(shared view), its pointer never NULL
 *         Err(ERR_CAPACITY_EXCEEDED) if the text is new and the pool is full
 *         Err(ERR_OUT_OF_MEMORY) if the text is new and does not fit in what
 *         is left of the arena
 *
 * @remark Returned view valid only while backing arena is alive
 * @remark Pointer equality (intern_equals) valid only within same pool
 */
static inline result_str_t_Error intern_string(
    borrowed(InternPool*)  pool,
    str_t                  s)
{
    usize probes;
    usize index;

    require_msg(pool          != NULL, "intern_string: pool is NULL");
    require_msg(pool->arena   != NULL, "intern_string: pool->arena is NULL");
    require_msg(pool->entries != NULL, "intern_string: pool->entries is NULL");

    index = (usize)(intern_hash_(s.ptr, s.len) % pool->capacity);

    for (probes = 0; probes < pool->capacity; probes++) {
        str_t* entry = &pool->entries[index];

        if (entry->ptr == NULL) {
            /* Empty slot — the text is new: insert it */
            char* copy = (char*)arena_alloc(pool->arena, s.len + 1u);
            if (!copy) { return result_str_t_Error_err(ERR_OUT_OF_MEMORY); }

            if (s.len > 0u) { mem_copy(copy, s.ptr, s.len); }
            copy[s.len] = '\0';

            *entry = str_from(copy, s.len);
            pool->count++;
            return result_str_t_Error_ok(*entry);
        }

        /* Occupied slot — check for match */
        if (str_equal(*entry, s)) { return result_str_t_Error_ok(*entry); }

        index = (index + 1u) % pool->capacity;
    }

    /* No empty slot, and no match */
    return result_str_t_Error_err(ERR_CAPACITY_EXCEEDED);
}

/* ────────────────────────────────────────────────────────────────────────────
   Initialization
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Initializes a string interning pool backed by an arena
 *
 * Allocates the hash table from the arena and zero-initializes all slots.
 * Pre-interns the empty string, so that intern_string(pool, str_empty())
 * always succeeds.
 *
 * @param pool     Pool struct to initialize (must not be NULL — contract)
 * @param arena    Arena for all interned data (must not be NULL — contract)
 * @param capacity Number of unique string slots (must be > 0 — contract)
 * @return true on success, false if the table and the empty string do not
 *         fit in what is left of the arena, whatever the capacity: no space
 *         of the arena is then used, and the pool must not be
 *
 * @remark Pool valid only while arena is alive and not reset
 */
static inline bool intern_pool_init(
    borrowed(InternPool*)  pool,
    borrowed(Arena*)       arena,
    usize                  capacity)
{
    str_t* entries;
    usize bytes = 0;

    require_msg(pool     != NULL, "intern_pool_init: pool is NULL");
    require_msg(arena    != NULL, "intern_pool_init: arena is NULL");
    require_msg(capacity  > 0u,    "intern_pool_init: capacity is 0");

    ArenaMark mark = arena_mark(arena);

    pool->arena    = arena;
    pool->entries  = NULL;
    pool->capacity = 0;
    pool->count    = 0;

    /* Checked: a product that wrapped gave a table smaller than capacity
       (VERIFY-328) */
    if (!checked_mul(capacity, sizeof(*entries), &bytes)) { return false; }
    entries = (str_t*)arena_alloc_zero(arena, bytes);
    if (!entries) { return false; }

    pool->entries  = entries;
    pool->capacity = capacity;

    /* Pre-intern empty string — intern_string is defined above */
    if (result_str_t_Error_is_err(intern_string(pool, str_empty()))) {
        pool->entries  = NULL;
        pool->capacity = 0;
        arena_reset_to(arena, mark);
        return false;
    }

    return true;
}

/* ────────────────────────────────────────────────────────────────────────────
   Helpers
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Checks if two interned views refer to the exact same string
 *
 * Since interned strings are deduplicated, pointer equality is sufficient
 * and O(1). Only valid for views obtained from the same pool.
 */
/*@
    assigns  \nothing;
    ensures  \result <==> a.ptr == b.ptr;
 */
static inline bool intern_equals(str_t a, str_t b) {
    return a.ptr == b.ptr;
}

/**
 * @brief Returns the number of unique strings currently interned
 *
 * @param pool Pool to query (must not be NULL — contract)
 */
/*@
    requires \valid_read(pool);
    assigns  \nothing;
    ensures  \result == pool->count;
 */
static inline usize intern_count(borrowed(const InternPool*) pool) {
    require_msg(pool != NULL, "intern_count: pool is NULL");
    return pool->count;
}

/**
 * @brief Returns the current load factor of the pool (count / capacity)
 *
 * Values above 0.7 indicate probe chains are likely growing.
 *
 * @param pool Pool to query (must not be NULL — contract)
 * @return Load factor in [0.0, 1.0]
 */
/*@
    requires \valid_read(pool);
    assigns  \nothing;
    ensures  none: pool->capacity == 0 ==> \result == 0.0;
 */
static inline f64 intern_load_factor(borrowed(const InternPool*) pool) {
    require_msg(pool != NULL, "intern_load_factor: pool is NULL");
    if (pool->capacity == 0u) { return 0.0; }
    return (f64)pool->count / (f64)pool->capacity;
}

#endif /* CANON_UTIL_INTERN_H */
