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
      axiom intern_fnv_none{L}: \forall char* s, integer n; n <= 0 ==> intern_fnv(s, n) == 14695981039346656037;
      axiom intern_fnv_next{L}: \forall char* s, integer n; 0 <= n ==>
        intern_fnv(s, n + 1) == (u64)((u64)(intern_fnv(s, n) ^ (u64)(unsigned char)s[n]) * 1099511628211);
    }

    // the hash of the n bytes at s, never 0, and the slot from which on that
    // text is looked for in a table of cap slots
    logic integer intern_hashed{L}(char* s, integer n) = intern_fnv(s, n) <= 0 ? 1 : intern_fnv(s, n);
    logic integer intern_home{L}(char* s, integer n, integer cap) = intern_hashed(s, n) % cap;
    // the slot d places after h, and how many places i comes after h: the
    // table's first slot follows its last
    logic integer intern_after(integer h, integer d, integer cap) = h + d < cap ? h + d : h + d - cap;
    logic integer intern_places(integer h, integer i, integer cap) = h <= i ? i - h : i - h + cap;

    // slot i holds the text of n bytes at s
    predicate intern_holds{L}(str_t* table, integer i, char* s, integer n) =
      table[i].ptr != \null && table[i].len == n && str_same(table[i].ptr, s, n);
    // no slot holds it; and no slot is empty
    predicate intern_new{L}(str_t* table, integer cap, char* s, integer n) = \forall integer i; 0 <= i < cap ==> !intern_holds(table, i, s, n);
    predicate intern_full{L}(str_t* table, integer cap) = \forall integer i; 0 <= i < cap ==> table[i].ptr != \null;

    // Every text of the table can be read, and ends in a zero byte,
    predicate intern_texts{L}(str_t* table, integer cap) = \forall integer i; 0 <= i < cap && table[i].ptr != \null ==>
      0 <= table[i].len && \valid_read(table[i].ptr + (0 .. table[i].len)) && table[i].ptr[table[i].len] == 0;
    // none is there twice,
    predicate intern_once{L}(str_t* table, integer cap) = \forall integer i, j;
      0 <= i < cap && 0 <= j < cap && i != j && table[j].ptr != \null ==> !intern_holds(table, i, table[j].ptr, table[j].len);
    // and no slot is empty from the one where it is looked for first to its own
    predicate intern_reached{L}(str_t* table, integer cap) = \forall integer i, d;
      0 <= i < cap && table[i].ptr != \null && 0 <= d < intern_places(intern_home(table[i].ptr, table[i].len, cap), i, cap) ==>
      table[intern_after(intern_home(table[i].ptr, table[i].len, cap), d, cap)].ptr != \null;
    predicate intern_table{L}(str_t* table, integer cap) =
      cap > 0 && \valid_read(table + (0 .. cap - 1)) && intern_texts(table, cap) && intern_once(table, cap) && intern_reached(table, cap);

    // the first slots on a text's way are used, and none of them holds it
    predicate intern_walked{L}(str_t* table, integer cap, char* s, integer n, integer slots) = \forall integer d; 0 <= d < slots ==>
      table[intern_after(intern_home(s, n, cap), d, cap)].ptr != \null && !intern_holds(table, intern_after(intern_home(s, n, cap), d, cap), s, n);

    // the n bytes at s, and the one after them, are as they were
    predicate intern_text_kept{L1, L2}(char* s, integer n) = \forall integer k; 0 <= k <= n ==> \at(s[k], L1) == \at(s[k], L2);
    // the n bytes at t are those that were at s
    predicate intern_put{L1, L2}(char* s, char* t, integer n) = \forall integer k; 0 <= k < n ==> \at(t[k], L2) == \at(s[k], L1);
    // every slot but j is as it was, and so is the text that it holds
    predicate intern_rest_kept{L1, L2}(str_t* table, integer cap, integer j) = \forall integer i; 0 <= i < cap && i != j ==>
      \at(table[i].ptr, L1) == \at(table[i].ptr, L2) && \at(table[i].len, L1) == \at(table[i].len, L2) &&
      (\at(table[i].ptr, L1) != \null ==> intern_text_kept{L1, L2}(\at(table[i].ptr, L1), \at(table[i].len, L1)));
    // a text more: slot j, empty at L1, holds at L2 the n bytes that were at s
    predicate intern_more{L1, L2}(str_t* table, integer cap, integer j, char* s, integer n) =
      0 <= j < cap && 0 <= n && intern_rest_kept{L1, L2}(table, cap, j) && \at(table[j].ptr, L1) == \null && \at(table[j].ptr, L2) != \null && \at(table[j].len, L2) == n &&
      intern_put{L1, L2}(s, \at(table[j].ptr, L2), n);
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

/*@ // the n bytes at s are not in what the arena has left, where the next text goes
    predicate intern_apart{L}(char* s, integer n, Arena* a) =
      n == 0 || \separated(s + (0 .. n - 1), a->buffer + (a->offset .. a->capacity - 1));

    // The pool, the arena's struct and the table lie apart, and neither they nor
    // a text of the table are in what the arena has left.
    predicate intern_pool_apart{L}(InternPool* p) =
      \separated(p, p->arena, p->entries + (0 .. p->capacity - 1)) &&
      \separated(p, p->arena->buffer + (p->arena->offset .. p->arena->capacity - 1)) &&
      \separated(p->entries + (0 .. p->capacity - 1), p->arena->buffer + (p->arena->offset .. p->arena->capacity - 1)) &&
      (\forall integer i; 0 <= i < p->capacity && p->entries[i].ptr != \null ==>
        intern_apart(p->entries[i].ptr, p->entries[i].len + 1, p->arena));
    // a pool as intern_pool_init makes it and intern_string leaves it
    predicate intern_pool_ok{L}(InternPool* p) =
      \valid(p) && arena_invariant(p->arena) && \valid(p->entries + (0 .. p->capacity - 1)) &&
      intern_pool_apart(p) && intern_table(p->entries, p->capacity);
 */

/**
 * @brief The slot that holds a text, or the empty one where it goes
 *
 * Looks from the slot that the text's hash names on, one after another, the
 * table's first after its last.
 *
 * @return The slot's place in the table; the table's capacity if it is full
 *         and does not hold the text
 *
 * @remark Internal — do not call directly.
 */
/*@
    requires pool: \valid_read(pool) && intern_table(pool->entries, pool->capacity);
    requires text: str_valid(s);
    assigns  \nothing;
    ensures  slot: \result <= pool->capacity;
    ensures  held: \result < pool->capacity && pool->entries[\result].ptr != \null ==>
               intern_holds(pool->entries, \result, s.ptr, s.len);
    ensures  way: \result < pool->capacity ==>
               intern_walked(pool->entries, pool->capacity, s.ptr, s.len, intern_places(intern_home(s.ptr, s.len, pool->capacity), \result, pool->capacity));
    ensures  new: \result == pool->capacity || pool->entries[\result].ptr == \null ==>
               intern_new(pool->entries, pool->capacity, s.ptr, s.len);
    ensures  full: \result == pool->capacity ==> intern_full(pool->entries, pool->capacity);
 */
static inline usize intern_slot_(borrowed(const InternPool*) pool, str_t s) {
    usize index = (usize)(intern_hash_(s.ptr, s.len) % pool->capacity);
    usize probes;
    /*@ loop invariant 0 <= probes <= pool->capacity && 0 <= index < pool->capacity;
        loop invariant at: probes < pool->capacity ==> index == intern_after(intern_home(s.ptr, s.len, pool->capacity), probes, pool->capacity);
        loop invariant walked: intern_walked(pool->entries, pool->capacity, s.ptr, s.len, probes);
        loop assigns probes, index;
        loop variant pool->capacity - probes;
     */
    for (probes = 0; probes < pool->capacity; probes++) {
        const str_t entry = pool->entries[index];
        if ((entry.ptr == NULL) || str_equal(entry, s)) { return index; }
        index = (index + 1u) % pool->capacity;
    }
    return pool->capacity;
}

/**
 * @brief A copy of a text in the arena, a null terminator after it
 *
 * @return NULL if it does not fit in what is left of the arena
 *
 * @remark Internal — do not call directly.
 */
/*@
    requires arena: arena_invariant(arena);
    requires text: s.len < CANON_USIZE_MAX && str_valid(s);
    requires apart: intern_apart(s.ptr, s.len, arena);
    assigns  *arena, ((char*)arena->buffer)[arena->offset .. arena->capacity - 1];
    ensures  arena: arena_invariant(arena) && arena->buffer == \old(arena->buffer) && arena->capacity == \old(arena->capacity);
    ensures  none: \result == \null ==> arena->offset == \old(arena->offset);
    ensures  taken: \result != \null ==> \result == (char*)arena->buffer + (arena->offset - (s.len + 1)) &&
               \old(arena->offset) + s.len + 1 <= arena->offset <= arena->capacity && \valid(\result + (0 .. s.len));
    ensures  text: \result != \null ==> intern_put{Pre, Post}(s.ptr, \result, s.len) && \result[s.len] == 0;
 */
static inline char* intern_copy_(borrowed(Arena*) arena, str_t s) {
    char* copy = (char*)arena_alloc(arena, s.len + 1u);
    if (copy != NULL) {
        if (s.len > 0u) { mem_copy(copy, s.ptr, s.len); }
        copy[s.len] = '\0';
    }
    return copy;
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
/*@
    requires pool: intern_pool_ok(pool);
    requires text: s.len < CANON_USIZE_MAX && str_valid(s);
    requires apart: intern_apart(s.ptr, s.len, pool->arena);
    assigns  pool->count, pool->entries[0 .. pool->capacity - 1], *pool->arena,
             ((char*)pool->arena->buffer)[pool->arena->offset .. pool->arena->capacity - 1];
    ensures  pool: intern_pool_ok(pool);
    ensures  same: pool->arena == \old(pool->arena) && pool->entries == \old(pool->entries) && pool->capacity == \old(pool->capacity) &&
               pool->arena->buffer == \old(pool->arena->buffer) && pool->arena->capacity == \old(pool->arena->capacity) &&
               \old(pool->arena->offset) <= pool->arena->offset;
    ensures  text: \result.is_ok ==> \result.val.ok.ptr != \null && \result.val.ok.len == s.len &&
               str_same(\result.val.ok.ptr, s.ptr, s.len) && \result.val.ok.ptr[s.len] == 0;
    ensures  shared: \result.is_ok ==>
               \exists integer i; 0 <= i < pool->capacity && pool->entries[i].ptr == \result.val.ok.ptr && pool->entries[i].len == s.len;
    ensures  known: \forall integer i; 0 <= i < pool->capacity && \at(intern_holds(pool->entries, i, s.ptr, s.len), Pre) ==>
               \result.is_ok && \result.val.ok.ptr == \at(pool->entries[i].ptr, Pre) &&
               pool->count == \old(pool->count) && pool->arena->offset == \old(pool->arena->offset);
    ensures  kept: \forall integer i; 0 <= i < pool->capacity && \at(pool->entries[i].ptr, Pre) != \null ==>
               pool->entries[i].ptr == \at(pool->entries[i].ptr, Pre) && pool->entries[i].len == \at(pool->entries[i].len, Pre);
    ensures  added: \result.is_ok && \at(intern_new(pool->entries, pool->capacity, s.ptr, s.len), Pre) ==>
               pool->count == (usize)(\old(pool->count) + 1);
    ensures  failed: !\result.is_ok ==> pool->count == \old(pool->count) && pool->arena->offset == \old(pool->arena->offset) &&
               (\result.val.err == ERR_CAPACITY_EXCEEDED || \result.val.err == ERR_OUT_OF_MEMORY);
    ensures  full: !\result.is_ok && \result.val.err == ERR_CAPACITY_EXCEEDED ==> intern_full{Pre}(pool->entries, pool->capacity);
 */
static inline result_str_t_Error intern_string(
    borrowed(InternPool*)  pool,
    str_t                  s)
{
    usize  index;
    str_t* entry;

    require_msg(pool          != NULL, "intern_string: pool is NULL");
    require_msg(pool->arena   != NULL, "intern_string: pool->arena is NULL");
    require_msg(pool->entries != NULL, "intern_string: pool->entries is NULL");

    index = intern_slot_(pool, s);
    if (index == pool->capacity) { return result_str_t_Error_err(ERR_CAPACITY_EXCEEDED); }

    /*@ assert held: CANON_WP_STEP_(pool->entries[index].ptr != \null ==>
              intern_holds(pool->entries, index, s.ptr, s.len) && !intern_new(pool->entries, pool->capacity, s.ptr, s.len)); */
    entry = &pool->entries[index];
    if (entry->ptr == NULL) {
        /* The text is new */
        /*@ assert table_apart: CANON_WP_STEP_(\separated(pool, pool->arena) && \forall integer i; 0 <= i < pool->capacity ==> \separated(pool->entries + i, pool, pool->arena)); */
        /*@ assert texts_apart: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity && pool->entries[i].ptr != \null ==>
              \separated(pool->entries[i].ptr + (0 .. pool->entries[i].len), pool->arena->buffer + (pool->arena->offset .. pool->arena->capacity - 1))); */
        /*@ assert entry_apart: CANON_WP_STEP_(\separated(pool->entries + index, pool, pool->arena)); */
        char* copy = intern_copy_(pool->arena, s);
        /*@ ghost Copied: ; */
        /*@ assert count_kept: CANON_WP_STEP_(pool->count == \at(pool->count, Pre)); */
        /*@ assert same_pool: CANON_WP_STEP_(pool->arena == \at(pool->arena, Pre) && pool->entries == \at(pool->entries, Pre) && pool->capacity == \at(pool->capacity, Pre)); */
        /*@ assert same_ptrs: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity ==> pool->entries[i].ptr == \at(pool->entries[i].ptr, Pre)); */
        /*@ assert same_lens: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity ==> pool->entries[i].len == \at(pool->entries[i].len, Pre)); */
        /*@ assert texts_kept: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity && \at(pool->entries[i].ptr, Pre) != \null ==>
              intern_text_kept{Pre, Here}(\at(pool->entries[i].ptr, Pre), \at(pool->entries[i].len, Pre))); */
        /*@ assert all_kept: CANON_WP_STEP_(intern_rest_kept{Pre, Here}(pool->entries, pool->capacity, -1)); */
        /*@ assert once_kept: CANON_WP_STEP_(intern_once(pool->entries, pool->capacity)); */
        /*@ assert reached_kept: CANON_WP_STEP_(intern_reached(pool->entries, pool->capacity)); */
        /*@ assert texts_read: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity && pool->entries[i].ptr != \null ==>
              \valid_read(pool->entries[i].ptr + (0 .. pool->entries[i].len))); */
        /*@ assert texts_ended: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity && \at(pool->entries[i].ptr, Pre) != \null ==>
              \at(pool->entries[i].ptr[pool->entries[i].len], Pre) == 0); */
        /*@ assert texts_len: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity && \at(pool->entries[i].ptr, Pre) != \null ==> 0 <= \at(pool->entries[i].len, Pre)); */
        /*@ assert texts_same_end: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity && \at(pool->entries[i].ptr, Pre) != \null ==>
              \at(pool->entries[i].ptr, Pre)[\at(pool->entries[i].len, Pre)] == \at(pool->entries[i].ptr[pool->entries[i].len], Pre)); */
        /*@ assert texts_ends: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity && \at(pool->entries[i].ptr, Pre) != \null ==>
              \at(pool->entries[i].ptr, Pre)[\at(pool->entries[i].len, Pre)] == 0); */
        /*@ assert texts_end: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity && pool->entries[i].ptr != \null ==>
              pool->entries[i].ptr[pool->entries[i].len] == 0); */
        /*@ assert texts_still: CANON_WP_STEP_(intern_texts(pool->entries, pool->capacity)); */
        /*@ assert rest_apart: CANON_WP_STEP_(\separated(pool->entries + (0 .. pool->capacity - 1), pool->arena->buffer + (pool->arena->offset .. pool->arena->capacity - 1)) &&
              \separated(pool, pool->arena->buffer + (pool->arena->offset .. pool->arena->capacity - 1))); */
        /*@ assert less_left: CANON_WP_STEP_(\at(pool->arena->offset, Pre) <= pool->arena->offset && pool->arena->buffer == \at(pool->arena->buffer, Pre) && pool->arena->capacity == \at(pool->arena->capacity, Pre)); */
        /*@ assert apart_still: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity && pool->entries[i].ptr != \null ==>
              intern_apart(pool->entries[i].ptr, pool->entries[i].len + 1, pool->arena)); */
        /*@ assert ok_still: CANON_WP_STEP_(intern_pool_ok(pool)); */
        if (copy == NULL) { return result_str_t_Error_err(ERR_OUT_OF_MEMORY); }
        entry->ptr = copy;
        entry->len = s.len;
        pool->count++;
        /*@ assert count_more: CANON_WP_STEP_(pool->count == (usize)(\at(pool->count, Pre) + 1)); */
        /*@ assert pool_still: CANON_WP_STEP_(pool->arena == \at(pool->arena, Copied) && pool->entries == \at(pool->entries, Copied) && pool->capacity == \at(pool->capacity, Copied)); */
        /*@ assert offset_still: CANON_WP_STEP_(\at(pool->arena, Copied)->offset == \at(pool->arena->offset, Copied)); */
        /*@ assert buffer_still: CANON_WP_STEP_(\at(pool->arena, Copied)->buffer == \at(pool->arena->buffer, Copied)); */
        /*@ assert capacity_still: CANON_WP_STEP_(\at(pool->arena, Copied)->capacity == \at(pool->arena->capacity, Copied)); */
        /*@ assert arena_ok: CANON_WP_STEP_(arena_invariant(pool->arena)); */
        /*@ assert others: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity && i != index ==>
              pool->entries[i].ptr == \at(pool->entries[i].ptr, Pre) && pool->entries[i].len == \at(pool->entries[i].len, Pre)); */
        /*@ assert others_still: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity && i != index ==>
              pool->entries[i].ptr == \at(pool->entries[i].ptr, Copied) && pool->entries[i].len == \at(pool->entries[i].len, Copied)); */
        /*@ assert stored: CANON_WP_STEP_(pool->entries[index].ptr == copy && pool->entries[index].len == s.len); */
        /*@ assert rest_still: CANON_WP_STEP_(intern_rest_kept{Pre, Here}(pool->entries, pool->capacity, index)); */
        /*@ assert more: CANON_WP_STEP_(intern_more{Pre, Here}(pool->entries, pool->capacity, index, s.ptr, s.len)); */
        /*@ assert once: CANON_WP_STEP_(intern_once(pool->entries, pool->capacity)); */
        /*@ assert reached: CANON_WP_STEP_(intern_reached(pool->entries, pool->capacity)); */
        /*@ assert old_texts: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity && i != index && pool->entries[i].ptr != \null ==>
              \valid_read(pool->entries[i].ptr + (0 .. pool->entries[i].len)) && pool->entries[i].ptr[pool->entries[i].len] == 0); */
        /*@ assert texts: CANON_WP_STEP_(intern_texts(pool->entries, pool->capacity)); */
        /*@ assert old_apart: CANON_WP_STEP_(\forall integer i; 0 <= i < pool->capacity && i != index && pool->entries[i].ptr != \null ==>
              intern_apart(pool->entries[i].ptr, pool->entries[i].len + 1, pool->arena)); */
        /*@ assert new_apart: CANON_WP_STEP_(intern_apart(copy, s.len + 1, pool->arena)); */
        /*@ assert apart: CANON_WP_STEP_(intern_pool_apart(pool)); */
    }
    return result_str_t_Error_ok(*entry);
}

/* ────────────────────────────────────────────────────────────────────────────
   Initialization
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Initializes a string interning pool backed by an arena
 *
 * Allocates the hash table from the arena and empties every slot.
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
/*@
    requires pool: \valid(pool);
    requires arena: arena_invariant(arena);
    requires slots: capacity > 0;
    requires apart: \separated(pool, arena) && \separated(pool, arena->buffer + (0 .. arena->capacity - 1));
    assigns  *pool, *arena, ((char*)arena->buffer)[arena->offset .. arena->capacity - 1];
    ensures  made: \result == \true ==> intern_pool_ok(pool) && pool->arena == arena && pool->capacity == capacity && pool->count == 1;
    ensures  empty: \result == \true ==>
               \exists integer i; 0 <= i < capacity && pool->entries[i].ptr != \null && pool->entries[i].len == 0;
    ensures  failed: \result == \false ==> pool->entries == \null && pool->capacity == 0 && pool->count == 0 &&
               arena_invariant(arena) && arena->offset == \old(arena->offset);
 */
static inline bool intern_pool_init(
    borrowed(InternPool*)  pool,
    borrowed(Arena*)       arena,
    usize                  capacity)
{
    str_t* entries;
    usize bytes = 0;
    usize i;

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
    entries = (str_t*)arena_alloc(arena, bytes);
    if (!entries) { return false; }
    /*@ assert size: CANON_WP_STEP_(bytes == capacity * sizeof(str_t) && \at(arena->offset, Pre) + bytes <= arena->offset <= arena->capacity); */
    /*@ assert place: CANON_WP_STEP_((u8*)entries == (u8*)arena->buffer + (arena->offset - bytes)); */
    /*@ assert same_arena: CANON_WP_STEP_(arena->buffer == \at(arena->buffer, Pre) && arena->capacity == \at(arena->capacity, Pre) && arena_invariant(arena)); */
    /*@ assert room: CANON_WP_STEP_(\valid(entries + (0 .. capacity - 1))); */
    /*@ assert table_apart: CANON_WP_STEP_(\separated(entries + (0 .. capacity - 1), pool, arena)); */
    /*@ assert rest_apart: CANON_WP_STEP_(\separated(entries + (0 .. capacity - 1), arena->buffer + (arena->offset .. arena->capacity - 1))); */
    /*@ assert pool_apart: CANON_WP_STEP_(\separated(pool, arena->buffer + (0 .. arena->capacity - 1))); */

    /*@ loop invariant 0 <= i <= capacity;
        loop invariant empty: \forall integer k; 0 <= k < i ==> entries[k].ptr == \null;
        loop assigns i, entries[0 .. capacity - 1];
        loop variant capacity - i;
     */
    for (i = 0; i < capacity; i++) { entries[i].ptr = NULL; entries[i].len = 0; }
    /*@ assert emptied: CANON_WP_STEP_(\forall integer k; 0 <= k < capacity ==> entries[k].ptr == \null); */
    /*@ assert arena_still: CANON_WP_STEP_(arena_invariant(arena) && arena->buffer == \at(arena->buffer, Pre) && arena->capacity == \at(arena->capacity, Pre) && \at(arena->offset, Pre) + bytes <= arena->offset); */
    /*@ assert pool_still: CANON_WP_STEP_(pool->arena == arena && pool->count == 0); */

    pool->entries  = entries;
    pool->capacity = capacity;
    /*@ assert fields: CANON_WP_STEP_(pool->arena == arena && pool->entries == entries && pool->capacity == capacity && pool->count == 0); */
    /*@ assert no_text: CANON_WP_STEP_(\forall integer k; 0 <= k < pool->capacity ==> pool->entries[k].ptr == \null); */
    /*@ assert arena_ok: CANON_WP_STEP_(arena_invariant(pool->arena)); */
    /*@ assert table_ok: CANON_WP_STEP_(intern_table(pool->entries, pool->capacity)); */
    /*@ assert apart_ok: CANON_WP_STEP_(intern_pool_apart(pool)); */
    /*@ assert pool_ok: CANON_WP_STEP_(intern_pool_ok(pool)); */
    /*@ assert all_new: CANON_WP_STEP_(intern_new(pool->entries, pool->capacity, (char*)\null, 0)); */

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
