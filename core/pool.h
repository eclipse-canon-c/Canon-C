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

#ifndef CANON_CORE_POOL_H
#define CANON_CORE_POOL_H

#include "core/primitives/types.h"
#include "core/primitives/sizes.h"
#include "core/primitives/contract.h"
#include "core/primitives/checked.h"   /* checked_mul */
#include "core/primitives/ptr.h"
#include "core/arena.h"
#include "core/memory.h"
#include "core/slice.h"

#ifdef CANON_LIFETIME_DEBUG
    #include <stdint.h>                    /* uintptr_t */
    #include "core/primitives/lifetime.h"  /* region_id_t, lifetime_t */
#endif

/**
 * @file pool.h
 * @brief Fixed-size object pool allocator backed by an Arena
 *
 * Provides fast, deterministic O(1) allocation for many objects of the same size.
 * Objects are allocated sequentially from a contiguous region reserved upfront
 * from the arena at pool_init() time.
 *
 * Key properties:
 * ────────────────────────────────────────────────────────────────────────────
 * - Fixed maximum capacity (no growth)
 * - No individual deallocation — only full pool reset
 * - O(1) alloc, get, reset, query
 * - Objects are contiguous — index access via pool_get() / pool_as_bytes()
 * - All allocated objects live until pool_reset() or arena teardown
 *
 * Ownership and arena usage:
 * ────────────────────────────────────────────────────────────────────────────
 * pool_init() reserves capacity * object_size bytes from the arena immediately
 * and advances the arena offset by that amount, PLUS any alignment padding the
 * arena inserts before the region. The pool owns this region exclusively for
 * its lifetime.
 *
 * IMPORTANT — base_mark is the post-padding data start:
 * arena_alloc() inserts alignment padding BEFORE the pointer it returns, so the
 * pool's data does not begin at the arena offset that was current before the
 * reservation — it begins at the address arena_alloc() actually returned.
 * base_mark therefore records the offset of that returned region (the post-pad
 * data start), captured from the returned pointer, not from arena_mark() before
 * the call. Capturing the pre-pad mark would place every pool slot `pad` bytes
 * below the reserved region and the last slot would overrun end_mark.
 *
 * You MAY make other arena allocations after pool_init() — they will land
 * beyond the reserved region and will not interfere with the pool.
 *
 * pool_reset() empties the pool and touches nothing else: its region stays
 * reserved, and what was allocated from the arena after pool_init() stays too,
 * another pool included. (Until VERIFY-385 it rolled the arena back to the
 * pool's start and released all of it.) To give the region back, roll the
 * arena back with arena_reset_to() to a mark taken before pool_init(): the
 * pool is then gone, as after arena_reset().
 *
 * pool_alloc(), pool_get(), the byte views and the resets check that the arena
 * still holds the pool's region: that its offset is not below end_mark. It is,
 * once a reset or a rollback of the arena has taken the region back, whose
 * slots may then be handed to someone else. An arena filled up past end_mark
 * again they cannot tell from one never reset. The check is a require_msg, on
 * in every build but with CANON_NO_REQUIRE, the one the WP proofs run under.
 *
 * Safe patterns:
 * ✓ Dedicated arena exclusively for the pool
 * ✓ Shared arena — allocate non-pool data after pool_init()
 * ✓ Multiple pools from the same arena (each reserves its own region), reset
 *   in any order
 *
 * Unsafe patterns:
 * ✗ Calling arena_reset() / arena_reset_secure() on the pool's backing arena
 *   while the pool is still live — see "Lifetime tracking" below. The pool's
 *   contracts require the arena's offset to be at or above the region's end
 *   (since VERIFY-385; its start before, VERIFY-039 G7), so after this call
 *   they admit no pool call but pool_init().
 * ✗ Calling arena_reset_to() on the pool's backing arena with a mark below
 *   the pool's end while the pool is still live: the same.
 * ✗ Placing the Pool struct in the arena's free tail, where its own slots
 *   will be reserved: pool_reset_secure() zeroes the slots and would zero
 *   the Pool (VERIFY-039 G4)
 * ✗ Placing the Pool struct over its Arena: pool_init() stores the Pool's
 *   fields and calls arena functions that store the Arena's, and each would
 *   overwrite the other (VERIFY-039 G5)
 * ✗ pool_alloc_type() of a type aligned more strictly than CANON_DEFAULT_ALIGN,
 *   the alignment of every slot. pool_init_type() refuses one at compile time;
 *   take such objects from arena_alloc_array(), or raise CANON_DEFAULT_ALIGN
 *
 * Lifetime tracking (define CANON_LIFETIME_DEBUG before including):
 * ────────────────────────────────────────────────────────────────────────────
 *   - Embeds a lifetime_t lt field (id + open) on the Pool.
 *   - pool_init() opens a fresh lifetime, with an ID that no owner has
 *     had (core/primitives/lifetime.h). See "Internal: lifetime
 *     helpers" below.
 *   - pool_reset() and pool_reset_secure() RE-STAMP the pool's lifetime ID,
 *     invalidating every borrow that captured the previous ID. Borrow
 *     reads stamped with the old ID will fire require_msg via
 *     lifetime_assert_valid() in semantics/borrow.h.
 *   - Pool's lifetime is independent of the arena's. The pool's field
 *     catches pool_reset-class bugs (using a pool pointer after the
 *     pool was reset). It does NOT catch arena_reset-class bugs:
 *     if the caller resets the backing arena directly while the pool
 *     is still live, the pool's reserved region is gone but the pool's
 *     lt.id is unchanged. This is caller error and out of scope for
 *     pool's lifetime tracking — same way it would be caller error to
 *     free the arena's backing buffer while the pool is live. Use a
 *     dedicated arena for the pool if this matters.
 *   - There is no pool_destroy(); pools are reset, not destroyed.
 *   Zero cost in release builds — struct layout is identical without the flag.
 *
 * Performance:
 * ────────────────────────────────────────────────────────────────────────────
 * - pool_init()         O(1)
 * - pool_alloc()        O(1)
 * - pool_get()          O(1)
 * - pool_reset()        O(1)
 * - pool_as_bytes()     O(1)
 * - All queries         O(1)
 *
 * Formal verification:
 * ────────────────────────────────────────────────────────────────────────────
 * Every public function carries an ACSL contract, which WP proves under the
 * Typed+Cast memory model. The predicate pool_invariant says what a live
 * pool is: an arena, the pool's place in it, the size and the number of its
 * objects, and how many are in use. pool_init gives it; each function that
 * changes a pool asks for it and gives it back. pool.h includes memory.h
 * (which pulls in ptr.h, slice.h, checked.h and contract.h), so its proof
 * job proves those headers' functions again, and leaves the goals there
 * that their own jobs leave.
 *
 * docs/verification.md says of each function what is proved, and how many
 * goals are left, and VERIFY-010 in docs/deviations.md what was argued of
 * the pool's own.
 *
 * @sa pool_init(), pool_alloc(), pool_get(), pool_reset()
 * @sa core/primitives/ptr.h      — ptr_offset, ptr_elem for index/offset calculation
 * @sa core/primitives/checked.h  — checked_mul for overflow-safe reservation size
 * @sa core/slice.h               — bytes_t / bytes_from for contiguous object views
 * @sa core/primitives/lifetime.h — canonical home of region_id_t and lifetime_t
 * @sa core/region.h              — lifetime_assert_valid runtime check
 */

/* ════════════════════════════════════════════════════════════════════════════
   Pool struct
   ════════════════════════════════════════════════════════════════════════════ */

typedef struct {
    Arena*    arena;        /**< Backing arena (caller-owned, must outlive pool)    */
    usize     object_size;  /**< Aligned size of each object in bytes               */
    usize     capacity;     /**< Maximum number of objects                          */
    usize     used;         /**< Number of allocated objects                        */
    ArenaMark base_mark;    /**< Arena offset of the POST-PADDING data start —
                                 the offset of the pointer arena_alloc() returned,
                                 not the pre-padding offset. See file header.       */
    ArenaMark end_mark;     /**< base_mark + capacity * object_size                 */
#ifdef CANON_LIFETIME_DEBUG
    lifetime_t lt;          /**< [debug] Lifetime token: id + open                  */
#endif
} Pool;

/* ════════════════════════════════════════════════════════════════════════════
   ACSL predicates for verification

   Note: ACSL identifier resolution is separate from C identifier resolution.
   These predicates compose arena_invariant (from arena.h) and add pool-local
   structure. The end_mark - base_mark == capacity * object_size equality is
   the load-bearing conjunct — it is what makes pool_get's region check and
   pool_as_bytes's length provable, and it holds exactly (not >=) only because
   base_mark is captured from arena_alloc's returned pointer (post-pad).
   ════════════════════════════════════════════════════════════════════════════ */

/*@
  // VERIFY-039 G4: \separated(p, p->arena->buffer + ...) keeps the Pool
  // out of its own slots. pool_reset_secure zeroes the slots through
  // `char *`, which WP's typed model cannot see reach the Pool's fields; in
  // C this is what keeps it off them.
  // VERIFY-039 G5: \separated(p, p->arena) keeps the Pool off its Arena.
  // pool_init stores into *p and calls functions that assign *p->arena;
  // each would otherwise be free to overwrite the other.
  // VERIFY-385: p->end_mark <= p->arena->offset says that the arena still
  // holds the pool's region, so that it hands no slot to anyone else;
  // resetting it below end_mark leaves the pool outside its contract. (Until
  // then base_mark stood here, VERIFY-039 G7: what pool_reset's rollback to
  // it required.)
  predicate pool_invariant(Pool *p) =
      \valid(p) &&
      arena_invariant(p->arena) &&
      p->object_size > 0 &&
      p->used <= p->capacity &&
      p->capacity <= CANON_USIZE_MAX / p->object_size &&
      p->base_mark <= p->end_mark &&
      p->end_mark <= p->arena->capacity &&
      p->end_mark - p->base_mark == p->capacity * p->object_size &&
      \separated(p, p->arena->buffer + (p->base_mark .. p->end_mark - 1)) &&
      \separated(p, p->arena) &&
      p->end_mark <= p->arena->offset;

  // VERIFY-066: pool_invariant for a Pool read through a pointer to const,
  // as arena_invariant_read is for an Arena: \valid(p) asks that the Pool be
  // writable through p, which a pointer to const never is. The other
  // conjuncts are pool_invariant's, and must stay so.
  predicate pool_invariant_read(Pool *p) =
      \valid_read(p) &&
      arena_invariant(p->arena) &&
      p->object_size > 0 &&
      p->used <= p->capacity &&
      p->capacity <= CANON_USIZE_MAX / p->object_size &&
      p->base_mark <= p->end_mark &&
      p->end_mark <= p->arena->capacity &&
      p->end_mark - p->base_mark == p->capacity * p->object_size &&
      \separated(p, p->arena->buffer + (p->base_mark .. p->end_mark - 1)) &&
      \separated(p, p->arena) &&
      p->end_mark <= p->arena->offset;
*/

/* ════════════════════════════════════════════════════════════════════════════
   Internal: lifetime helpers (compiled away in release)
   ════════════════════════════════════════════════════════════════════════════
   When CANON_LIFETIME_DEBUG is enabled, a Pool exposes a lifetime_t
   that borrows can capture and validate against. The helpers below
   manage the (id, open) pair across the pool lifecycle:

     pool_lifetime_open_(p)     — called by pool_init; draws a fresh id
     pool_lifetime_restamp_(p)  — called by pool_reset / pool_reset_secure
     pool_lifetime_close_(p)    — reserved; not called by any current API

   In release builds (CANON_LIFETIME_DEBUG undefined) all three helpers
   are no-ops and the Pool struct does not have an lt field.

   History: Phase 1 shipped with bare-address derivation for _open_ and
   XOR-with-`0x9E3779B97F4A7C15ULL` for _restamp_. The XOR-with-constant
   approach cycled after two resets (A -> A^K -> A), silently re-validating
   a borrow captured at the original id. OWN-002 migrated both _open_ and
   _restamp_ to the counter that every container draws from, and since
   OWN-004 no id is given twice, in one translation unit or in two. See
   arena.h's matching helper and docs/design-decisions.md.
   ════════════════════════════════════════════════════════════════════════════ */

#ifdef CANON_LIFETIME_DEBUG
    /*@
      // no assigns clause: the generator counts, in a static of its own
      ensures \result != REGION_ID_STATIC;
    */
    /* Delegates to the single shared generator in
     * core/primitives/lifetime.h — see docs/thread-safety.md for the
     * concurrency contract on token generation. */
    static inline region_id_t pool_lifetime_next_id_(void) {
        return canon_lifetime_next_id_();
    }

    #define pool_lifetime_open_(p)                                        \
        do {                                                              \
            (p)->lt.id   = pool_lifetime_next_id_();                      \
            (p)->lt.open = true;                                          \
        } while (0)
    #define pool_lifetime_restamp_(p)                                     \
        do {                                                              \
            (p)->lt.id = pool_lifetime_next_id_();                        \
        } while (0)
    #define pool_lifetime_close_(p)                                       \
        do { (p)->lt.open = false; } while (0)
#else
    #define pool_lifetime_open_(p)     ((void)0)
    #define pool_lifetime_restamp_(p)  ((void)0)
    #define pool_lifetime_close_(p)    ((void)0)
#endif

/* ════════════════════════════════════════════════════════════════════════════
   Initialization
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Initializes a pool and reserves its entire region from the arena
 *
 * Immediately advances the arena offset by capacity * aligned(object_size),
 * plus any alignment padding the arena inserts before the region. Other arena
 * allocations made after this call are safe — they land beyond the reserved
 * region and do not interfere with pool address calculations.
 *
 * @param pool        Valid pointer to an uninitialized Pool
 * @param arena       Valid initialized Arena
 * @param object_size Size of each object (aligned up internally)
 * @param max_objects Maximum number of objects the pool can hold
 * @return true on success, false if the arena has insufficient space or
 *         if the required size overflows usize
 *
 * @pre  pool != NULL && arena != NULL
 * @pre  object_size > 0 && max_objects > 0
 * @post On success: pool is ready; arena offset advanced past the reservation
 * @post On failure: pool is untouched; arena offset unchanged
 *
 * Lifetime (CANON_LIFETIME_DEBUG): opens a fresh lifetime token on success.
 *
 */
/*@
  requires \valid(pool) && arena_invariant(arena);
  requires object_size > 0;
  requires max_objects > 0;
  // VERIFY-039 G4: the slots come from the arena's free tail; the Pool must
  // not lie there (as stringbuf_init_arena's sep_storage).
  requires \separated(pool,
                      ((char *)arena->buffer) + (arena->offset .. arena->capacity - 1));
  // VERIFY-039 G5: pool_init stores into *pool and calls arena_alloc, which
  // assigns *arena; the two must not overlap.
  requires \separated(pool, arena);
  assigns  *pool, *arena;
  ensures  \result == \true ==> pool_invariant(pool);
  ensures  \result == \true ==> pool->used == 0;
  ensures  \result == \true ==> pool->capacity == max_objects;
  ensures  \result == \false ==> arena->offset == \old(arena->offset);
  // Each slot lies at a multiple of CANON_DEFAULT_ALIGN (arena_block_aligned).
  ensures  aligned: \result == \true ==>
             (\forall integer i; 0 <= i < max_objects ==>
                arena_block_aligned(arena->buffer + \old(arena->offset),
                  pool->base_mark - \old(arena->offset) + i * pool->object_size,
                  CANON_DEFAULT_ALIGN));
  // VERIFY-363: a pool_init that fails leaves the pool as it was.
  ensures  \result == \false ==> *pool == \old(*pool);
*/
static inline bool pool_init(
    Pool* pool, Arena* arena, usize object_size, usize max_objects)
{
    usize  aligned_size;
    usize  needed;
    void*  region;

    require_msg(pool        != NULL, "pool_init: pool cannot be NULL");
    require_msg(arena       != NULL, "pool_init: arena cannot be NULL");
    require_msg(object_size  > 0u,    "pool_init: object_size must be > 0");
    require_msg(max_objects  > 0u,    "pool_init: max_objects must be > 0");

    aligned_size = mem_align(object_size);
    if (aligned_size == CANON_USIZE_MAX) {
        return false;  /* object_size alignment overflowed usize */
    }
    /*@ assert times: \forall integer i; i * aligned_size ==
          CANON_DEFAULT_ALIGN * (i * (aligned_size / CANON_DEFAULT_ALIGN)); */

    /* Overflow-safe reservation size via the verified primitive (checked_mul,
     * VERIFY-002 residual class) rather than a hand-rolled division guard.
     * The count comes first, as in pool_invariant's bound on it, which is
     * then what checked_mul's contract says of a product that fits. */
    if (!checked_mul(max_objects, aligned_size, &needed)) {
        return false;
    }
    if (needed > arena_remaining(arena)) {
        return false;
    }

    /* Reserve the entire region upfront. arena_alloc inserts alignment
     * padding BEFORE the returned pointer, so base_mark is captured from
     * the RETURNED region (the post-pad data start), not from arena_mark
     * before the call. This keeps base_mark, the per-slot ptr_elem
     * calculation in pool_alloc, and end_mark mutually consistent. */
    region = arena_alloc(arena, needed);
    if (!region) { return false; }

    /* The pool is written only once its reservation is made, so that a
     * pool_init that fails leaves it untouched, as @post says (VERIFY-161). */
    pool->arena       = arena;
    pool->object_size = aligned_size;
    pool->capacity    = max_objects;
    pool->used        = 0;

    const isize region_off = (u8*)region - arena->buffer;
    pool->base_mark = (ArenaMark)region_off;
    pool->end_mark  = arena_mark(arena);
    pool_lifetime_open_(pool);
    return true;
}

/* sizeof(Type), and a compile error for a type aligned more strictly than a slot */
#define POOL_SIZE_OF_(Type) \
    (sizeof(Type) + (sizeof(char[(CANON_ALIGN_FOR_(Type) == CANON_DEFAULT_ALIGN) ? 1 : -1]) - 1u))

/** @brief Type-safe pool initialization; no type aligned over CANON_DEFAULT_ALIGN */
#define pool_init_type(pool, arena, Type, max_objects) \
    pool_init((pool), (arena), POOL_SIZE_OF_(Type), (max_objects))

/* ════════════════════════════════════════════════════════════════════════════
   Allocation
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Allocates the next object slot from the pool
 *
 * Returns a pointer into the pre-reserved region. Does not advance the
 * arena offset (the region was fully committed at pool_init()).
 *
 * @pre  pool != NULL (NULL is a contract violation, as in arena_alloc)
 * @pre  the arena was not reset, or rolled back, below the pool's end
 * @return Pointer to the object slot, or NULL if the pool is full
 */
/*@
  requires pool_invariant(pool);
  assigns  pool->used;
  behavior full:
    assumes pool != \null && pool->used >= pool->capacity;
    assigns \nothing;
    ensures \result == \null;
    ensures unchanged: pool->used == \old(pool->used);
  behavior alloc:
    assumes pool != \null && pool->used < pool->capacity;
    ensures pool->used == \old(pool->used) + 1;
    ensures pool_invariant(pool);
    ensures address: (u8*)\result == pool->arena->buffer + pool->base_mark
                                     + \old(pool->used) * pool->object_size;
    ensures slot: \valid((u8*)\result + (0 .. pool->object_size - 1));
  complete behaviors;
  disjoint behaviors;
*/
static inline void* pool_alloc(Pool* pool) {
    void* base;
    void* slot;

    require_msg(pool != NULL, "pool_alloc: pool cannot be NULL");
    if (pool->used >= pool->capacity) { return NULL; }
    require_msg(pool->end_mark <= pool->arena->offset,
                "pool_alloc: the arena was reset below the pool");

    /*@ assert slot_in_region: pool->used * pool->object_size + pool->object_size
              <= pool->capacity * pool->object_size; */
    base = ptr_offset(pool->arena->buffer, pool->base_mark);
    slot = ptr_elem(base, pool->used, pool->object_size);
    pool->used++;
    return slot;
}

/** @brief Allocates and zeroes the next object slot; pool must not be NULL */
/*@
  requires pool_invariant(pool);
  assigns  pool->used,
           ((char *)pool->arena->buffer)[pool->base_mark .. pool->end_mark - 1];
  behavior full:
    assumes pool != \null && pool->used >= pool->capacity;
    ensures \result == \null;
    ensures unchanged: pool->used == \old(pool->used);
  behavior alloc:
    assumes pool != \null && pool->used < pool->capacity;
    ensures pool->used == \old(pool->used) + 1;
    ensures pool_invariant(pool);
    ensures address: (u8*)\result == pool->arena->buffer + pool->base_mark
                                     + \old(pool->used) * pool->object_size;
    ensures slot: \valid((u8*)\result + (0 .. pool->object_size - 1));
    ensures zeroed: \forall integer i; 0 <= i < pool->object_size ==>
                        ((char *)\result)[i] == 0;
  complete behaviors;
  disjoint behaviors;
*/
static inline void* pool_alloc_zero(Pool* pool) {
    void* p;
    p = pool_alloc(pool);
    if (p != NULL) { mem_zero(p, pool->object_size); }
    return p;
}

/**
 * @brief Allocates and writes result to *out; returns false if full; pool must not be NULL
 * @pre  out, if not NULL, does not point into the Pool or its Arena (VERIFY-039)
 */
/*@
  requires pool_invariant(pool);
  requires out == \null || \valid(out);
  // VERIFY-039: the postconditions read the Pool and its Arena after
  // the store to *out, so out lies apart from both: WP needs it, and
  // in allocated storage C lets the store reach either.
  requires out == \null || \separated(out, pool);
  requires out == \null || \separated(out, pool->arena);
  assigns  pool->used, *out;
  behavior full:
    assumes pool != \null && pool->used >= pool->capacity;
    ensures \result == \false;
    ensures out != \null ==> *out == \null;
    ensures unchanged: pool->used == \old(pool->used);
  behavior alloc:
    assumes pool != \null && pool->used < pool->capacity;
    ensures \result == \true;
    ensures pool->used == \old(pool->used) + 1;
    ensures pool_invariant(pool);
    ensures address: out != \null ==>
        (u8*)*out == pool->arena->buffer + pool->base_mark
                     + \old(pool->used) * pool->object_size;
    ensures slot: out != \null ==> \valid((u8*)*out + (0 .. pool->object_size - 1));
  complete behaviors;
  disjoint behaviors;
*/
static inline bool pool_try_alloc(Pool* pool, void** out) {
    void* p;
    require_msg(pool != NULL, "pool_try_alloc: pool cannot be NULL");
    p = pool_alloc(pool);
    if (out != NULL) { *out = p; }
    return p != NULL;
}

/**
 * @brief Allocates, zeroes, and writes result to *out; returns false if full; pool must not be NULL
 * @pre  out, if not NULL, does not point into the Pool, its Arena or the
 *       slot this call hands out (VERIFY-039)
 */
/*@
  requires pool_invariant(pool);
  requires out == \null || \valid(out);
  // VERIFY-039: as pool_try_alloc's, and apart from the slot handed
  // out, whose bytes the postcondition states zero after the store.
  requires out == \null || \separated(out, pool);
  requires out == \null || \separated(out, pool->arena);
  requires out != \null && pool->used < pool->capacity ==>
           \separated(out, pool->arena->buffer
               + (pool->base_mark + pool->used * pool->object_size ..
                  pool->base_mark + (pool->used + 1) * pool->object_size - 1));
  assigns  pool->used, *out,
           ((char *)pool->arena->buffer)[pool->base_mark .. pool->end_mark - 1];
  behavior full:
    assumes pool != \null && pool->used >= pool->capacity;
    ensures \result == \false;
    ensures out != \null ==> *out == \null;
    ensures unchanged: pool->used == \old(pool->used);
  behavior alloc:
    assumes pool != \null && pool->used < pool->capacity;
    ensures \result == \true;
    ensures pool->used == \old(pool->used) + 1;
    ensures pool_invariant(pool);
    ensures address: out != \null ==>
        (u8*)*out == pool->arena->buffer + pool->base_mark
                     + \old(pool->used) * pool->object_size;
    ensures slot: out != \null ==> \valid((u8*)*out + (0 .. pool->object_size - 1));
    ensures zeroed: out != \null ==>
        \forall integer i; 0 <= i < pool->object_size ==>
            ((char *)*out)[i] == 0;
  complete behaviors;
  disjoint behaviors;
*/
static inline bool pool_try_alloc_zero(Pool* pool, void** out) {
    void* p;
    require_msg(pool != NULL, "pool_try_alloc_zero: pool cannot be NULL");
    p = pool_alloc_zero(pool);
    if (out != NULL) { *out = p; }
    return p != NULL;
}

/* ════════════════════════════════════════════════════════════════════════════
   Index access
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Returns a pointer to the object at index i (bounds-checked)
 *
 * Address is calculated as: arena->buffer + base_mark + i * object_size.
 *
 * @param pool  Valid initialized Pool
 * @param i     Index (must be < pool->used)
 * @return Pointer to object at index i, or NULL if out of bounds
 *
 * @pre  the arena was not reset, or rolled back, below the pool's end: checked,
 *       as the file's comment says (until VERIFY-385 the address was compared
 *       with the region's bounds, in which it always lies)
 */
/*@
  requires pool == \null || pool_invariant(pool);
  assigns  \nothing;
  behavior oob:
    assumes pool == \null || pool->arena == \null || i >= pool->used;
    ensures \result == \null;
  behavior in_bounds:
    assumes pool != \null && pool->arena != \null && i < pool->used;
    ensures \result != \null;
    ensures address: (u8*)\result ==
        pool->arena->buffer + pool->base_mark + i * pool->object_size;
  complete behaviors;
  disjoint behaviors;
*/
static inline void* pool_get(Pool* pool, usize i) {
    void* base;
    void* p;

    if (!pool || !pool->arena || (i >= pool->used)) { return NULL; }

    require_msg(pool->end_mark <= pool->arena->offset,
                "pool_get: the arena was reset below the pool");

    base = ptr_offset(pool->arena->buffer, pool->base_mark);
    p    = ptr_elem(base, i, pool->object_size);
    return p;
}

/*@
  requires pool == \null || pool_invariant_read(pool);
  assigns  \nothing;
  behavior oob:
    assumes pool == \null || pool->arena == \null || i >= pool->used;
    ensures \result == \null;
  behavior in_bounds:
    assumes pool != \null && pool->arena != \null && i < pool->used;
    ensures \result != \null;
    ensures address: (const u8*)\result ==
        pool->arena->buffer + pool->base_mark + i * pool->object_size;
  complete behaviors;
  disjoint behaviors;
*/
static inline const void* pool_get_const(const Pool* pool, usize i) {
    const void* base;
    const void* p;

    if (!pool || !pool->arena || (i >= pool->used)) { return NULL; }

    require_msg(pool->end_mark <= pool->arena->offset,
                "pool_get_const: the arena was reset below the pool");

    base = ptr_offset_const(pool->arena->buffer, pool->base_mark);
    p    = ptr_elem_const(base, i, pool->object_size);
    return p;
}

/* ════════════════════════════════════════════════════════════════════════════
   Query
   ════════════════════════════════════════════════════════════════════════════ */

/*@ requires pool == \null || \valid_read(pool); assigns \nothing;
    behavior null: assumes pool == \null; ensures \result == 0;
    behavior nn:   assumes \valid_read(pool);   ensures \result == pool->used;
    complete behaviors; disjoint behaviors; */
static inline usize pool_used(const Pool* pool)            { return pool ? pool->used     : 0u; }

/*@ requires pool == \null || \valid_read(pool); assigns \nothing;
    behavior null: assumes pool == \null; ensures \result == 0;
    behavior nn:   assumes \valid_read(pool);   ensures \result == pool->capacity;
    complete behaviors; disjoint behaviors; */
static inline usize pool_capacity(const Pool* pool)        { return pool ? pool->capacity : 0u; }

/*@ requires pool == \null || pool_invariant_read(pool); assigns \nothing;
    behavior null: assumes pool == \null; ensures \result == 0;
    behavior nn:   assumes \valid_read(pool) && pool->used <= pool->capacity;
                   ensures \result == pool->capacity - pool->used;
    complete behaviors; disjoint behaviors; */
static inline usize pool_remaining(const Pool* pool)       { return pool ? (pool->capacity - pool->used) : 0u; }

/*@ requires pool == \null || \valid_read(pool); assigns \nothing;
    behavior null: assumes pool == \null; ensures \result == \true;
    behavior nn:   assumes \valid_read(pool);   ensures \result == (pool->used >= pool->capacity);
    complete behaviors; disjoint behaviors; */
static inline bool  pool_is_full(const Pool* pool)         { return !pool || (pool->used >= pool->capacity); }

/*@ requires pool == \null || \valid_read(pool); assigns \nothing;
    behavior null: assumes pool == \null; ensures \result == \true;
    behavior nn:   assumes \valid_read(pool);   ensures \result == (pool->used == 0);
    complete behaviors; disjoint behaviors; */
static inline bool  pool_is_empty(const Pool* pool)        { return !pool || (pool->used == 0u); }

/*@ requires pool == \null || \valid_read(pool); assigns \nothing;
    behavior null: assumes pool == \null; ensures \result == 0;
    behavior nn:   assumes \valid_read(pool);   ensures \result == pool->object_size;
    complete behaviors; disjoint behaviors; */
static inline usize pool_object_size(const Pool* pool)     { return pool ? pool->object_size : 0u; }

/*@ requires pool == \null || pool_invariant_read(pool); assigns \nothing;
    ensures \result == (pool == \null ? 0 : pool->object_size * pool->used); */
static inline usize pool_memory_used(const Pool* pool) {
    /*@ assert fits: pool == \null || pool->used == 0 ||
          pool->used * pool->object_size <= pool->capacity * pool->object_size; */
    return pool ? (pool->object_size * pool->used) : 0u;
}

/*@ requires pool == \null || pool_invariant_read(pool); assigns \nothing;
    ensures \result == (pool == \null ? 0 : pool->object_size * pool->capacity); */
static inline usize pool_memory_reserved(const Pool* pool) { return pool ? (pool->object_size * pool->capacity) : 0u; }

/* ════════════════════════════════════════════════════════════════════════════
   Byte views — slice.h integration
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Returns a bytes_t view over all currently allocated objects
 *
 * Covers [base_mark, base_mark + used * object_size).
 * Non-owning — becomes invalid after pool_reset(). Checks that the arena still
 * holds the region, as pool_get() does.
 */
/*@
  requires pool == \null || pool_invariant(pool);
  assigns  \nothing;
  ensures  \result.len == 0 ==> \result.ptr == \null;
  ensures none: (pool == \null || pool->arena == \null || pool->used == 0) ==>
      \result.ptr == \null && \result.len == 0;
  ensures view: pool != \null && pool->arena != \null && pool->used > 0 ==>
      \result.ptr == pool->arena->buffer + pool->base_mark &&
      \result.len == pool->object_size * pool->used;
*/
static inline bytes_t pool_as_bytes(Pool* pool) {
    void* base;
    if (!pool || !pool->arena || (pool->used == 0u)) { return bytes_empty(); }
    require_msg(pool->end_mark <= pool->arena->offset,
                "pool_as_bytes: the arena was reset below the pool");
    base = ptr_offset(pool->arena->buffer, pool->base_mark);
    /*@ assert fits: pool->used * pool->object_size <= pool->capacity * pool->object_size; */
    return bytes_from(base, pool->object_size * pool->used);
}

/**
 * @brief Read-only twin of pool_as_bytes() — see API-001
 */
/*@
  requires pool == \null || pool_invariant_read(pool);
  assigns  \nothing;
  ensures  \result.len == 0 ==> \result.ptr == \null;
  ensures none: (pool == \null || pool->arena == \null || pool->used == 0) ==>
      \result.ptr == \null && \result.len == 0;
  ensures view: pool != \null && pool->arena != \null && pool->used > 0 ==>
      \result.ptr == pool->arena->buffer + pool->base_mark &&
      \result.len == pool->object_size * pool->used;
*/
static inline cbytes_t pool_as_cbytes(const Pool* pool) {
    const void* base;
    if (!pool || !pool->arena || (pool->used == 0u)) { return cbytes_empty(); }
    require_msg(pool->end_mark <= pool->arena->offset,
                "pool_as_cbytes: the arena was reset below the pool");
    base = ptr_offset_const(pool->arena->buffer, pool->base_mark);
    /*@ assert fits: pool->used * pool->object_size <= pool->capacity * pool->object_size; */
    return cbytes_from(base, pool->object_size * pool->used);
}

/**
 * @brief Returns a bytes_t view over the entire reserved pool region
 *
 * Covers [base_mark, end_mark). Includes unallocated slots. Non-owning.
 */
/*@
  requires pool == \null || pool_invariant(pool);
  assigns  \nothing;
  ensures none: (pool == \null || pool->arena == \null) ==>
      \result.ptr == \null && \result.len == 0;
  ensures view: pool != \null && pool->arena != \null ==>
      \result.ptr == pool->arena->buffer + pool->base_mark &&
      \result.len == pool->object_size * pool->capacity;
*/
static inline bytes_t pool_reserved_bytes(Pool* pool) {
    void* base;
    if (!pool || !pool->arena) { return bytes_empty(); }
    require_msg(pool->end_mark <= pool->arena->offset,
                "pool_reserved_bytes: the arena was reset below the pool");
    base = ptr_offset(pool->arena->buffer, pool->base_mark);
    return bytes_from(base, pool->object_size * pool->capacity);
}

/**
 * @brief Read-only twin of pool_reserved_bytes() — see API-001
 */
/*@
  requires pool == \null || pool_invariant_read(pool);
  assigns  \nothing;
  ensures none: (pool == \null || pool->arena == \null) ==>
      \result.ptr == \null && \result.len == 0;
  ensures view: pool != \null && pool->arena != \null ==>
      \result.ptr == pool->arena->buffer + pool->base_mark &&
      \result.len == pool->object_size * pool->capacity;
*/
static inline cbytes_t pool_reserved_cbytes(const Pool* pool) {
    const void* base;
    if (!pool || !pool->arena) { return cbytes_empty(); }
    require_msg(pool->end_mark <= pool->arena->offset,
                "pool_reserved_cbytes: the arena was reset below the pool");
    base = ptr_offset_const(pool->arena->buffer, pool->base_mark);
    return cbytes_from(base, pool->object_size * pool->capacity);
}

/* ════════════════════════════════════════════════════════════════════════════
   Reset
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Resets the pool to empty — O(1), no zeroing
 *
 * Every slot can be allocated again. The region stays reserved, and the arena
 * is left as it is: what was allocated from it after pool_init() stays.
 *
 * @pre  the arena was not reset, or rolled back, below the pool's end: the pool
 *       is then gone, and pool_init() makes it anew
 * @post pool->used == 0
 * @post All pointers returned by pool_alloc() / pool_get() are invalid
 *
 * Lifetime (CANON_LIFETIME_DEBUG): re-stamps the pool's lifetime ID with a
 * fresh draw from the generator's counter, invalidating each one captured
 * before this call. Multiple resets produce distinct ids — no cycling.
 */
/*@
  requires pool == \null || pool_invariant(pool);
  assigns  pool->used;
  behavior null:
    assumes pool == \null || pool->arena == \null;
    assigns \nothing;
  behavior reset:
    assumes pool != \null && pool->arena != \null;
    ensures pool->used == 0;
    ensures pool_invariant(pool);
  complete behaviors;
  disjoint behaviors;
*/
static inline void pool_reset(Pool* pool) {
    if (!pool || !pool->arena) { return; }
    require_msg(pool->end_mark <= pool->arena->offset,
                "pool_reset: the arena was reset below the pool");
    pool->used = 0;
    pool_lifetime_restamp_(pool);
}

/**
 * @brief Resets the pool and securely zeroes its whole region
 *
 * All of it, not the slots in use alone: an earlier pool_reset() leaves the
 * bytes of the slots it frees (VERIFY-385). O(capacity * object_size).
 *
 * @pre  as pool_reset()'s
 * @post pool->used == 0
 * @post every byte of the region, [base_mark, end_mark), is zero
 *
 * Lifetime (CANON_LIFETIME_DEBUG): re-stamps the pool's lifetime ID, same
 * as pool_reset(). Borrows captured before this call are invalidated.
 */
/*@
  requires pool == \null || pool_invariant(pool);
  assigns  pool->used,
           (pool->arena->buffer)[pool->base_mark .. pool->end_mark - 1];
  behavior null:
    assumes pool == \null || pool->arena == \null;
    assigns \nothing;
  behavior secure:
    assumes pool != \null && pool->arena != \null;
    ensures pool->used == 0;
    ensures pool_invariant(pool);
  complete behaviors;
  disjoint behaviors;
*/
static inline void pool_reset_secure(Pool* pool) {
    void* base;

    if (!pool || !pool->arena) { return; }
    require_msg(pool->end_mark <= pool->arena->offset,
                "pool_reset_secure: the arena was reset below the pool");
    base = ptr_offset(pool->arena->buffer, pool->base_mark);
    mem_secure_zero(base, pool->object_size * pool->capacity);
    pool_reset(pool);
}

/* ════════════════════════════════════════════════════════════════════════════
   Type-safe macros
   ════════════════════════════════════════════════════════════════════════════ */

/** @brief Type-safe pool allocation */
#define pool_alloc_type(pool, Type) \
    ((Type*)pool_alloc(pool))

/** @brief Type-safe zero-initialized pool allocation */
#define pool_alloc_type_zero(pool, Type) \
    ((Type*)pool_alloc_zero(pool))

/** @brief Type-safe index access */
#define pool_get_type(pool, i, Type) \
    ((Type*)pool_get((pool), (i)))

/** @brief Type-safe const index access */
#define pool_get_type_const(pool, i, Type) \
    ((const Type*)pool_get_const((pool), (i)))

#endif /* CANON_CORE_POOL_H */
