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
 * @file hashmap_impl.h
 * @brief Pure implementation logic for Canon-C hashmap (Robin Hood open addressing)
 *
 * This file contains the raw struct definition and all function bodies.
 * It has zero naming assumptions — every identifier comes from hashmap_mangle.h.
 * Do NOT include this file directly. Include hashmap.h (header-only) or use
 * hashmap_decl.h + hashmap_defn.h for separate compilation.
 *
 * Algorithm: Robin Hood hashing with linear probing
 * ────────────────────────────────────────────────────────────────────────────
 * Robin Hood hashing is open addressing with a fairness rule: during insertion,
 * if the new element has traveled farther from its home slot than the element
 * currently occupying a slot (i.e., the newcomer is "poorer"), they swap.
 * The displaced element then continues probing. This keeps probe sequence
 * lengths (PSL) short and variance low, making lookups fast and predictable.
 *
 * Key properties:
 * - No per-element allocation — all data lives in the caller-owned flat buffer
 * - Capacity must be a power of 2 — bitmask replaces modulo
 * - Load factor capped at 75% — a new key is refused there (ERR_CAPACITY_EXCEEDED)
 * - Cached hash in each slot — avoids rehashing during Robin Hood swaps
 * - Tombstone-free deletion — backward shift deletion restores contiguity
 *
 * Note on result__Bool_Error:
 * ────────────────────────────────────────────────────────────────────────────
 * CANON_RESULT(_Bool, Error) generates result__Bool_Error (not result_bool_Error)
 * in every standard: _Bool is pasted as written. All function
 * signatures and call sites use the correct generated name result__Bool_Error.
 *
 * Lifetime tracking (define CANON_LIFETIME_DEBUG before including):
 * ────────────────────────────────────────────────────────────────────────────
 *   - Embeds a lifetime_t lt field on the hashmap struct.
 *   - hashmap_init opens a fresh lifetime, with an ID that no owner has had
 *     (core/primitives/lifetime.h), as vec's, deque's and PQ's are.
 *   - Hashmap has NO destructor. The buffer is caller-owned and the struct
 *     is caller-allocated; there is no hook on which to call close. The
 *     lifetime stays open for the life of the struct — use-after-out-of-
 *     scope is caller's responsibility, not the substrate's.
 *   - Restamp on EVERY successful mutating operation:
 *       * hashmap_clear  — all entries gone, prior borrows invalid
 *       * hashmap_insert — Robin Hood may shift adjacent slots even on
 *                          "new key into empty slot", and value updates
 *                          mutate slot contents in place. We restamp on
 *                          every success path conservatively rather than
 *                          try to distinguish "shift happened" from "shift
 *                          did not happen" — the latter requires reasoning
 *                          about the entire probe chain, brittle to express
 *                          and harder to verify. False positives (firing
 *                          when not strictly necessary) are a usability
 *                          cost; false negatives are a correctness bug.
 *       * hashmap_remove — backward shift deletion moves entries downstream;
 *                          prior pointers into the affected region are invalid.
 *     Error paths (NULL args, capacity exceeded, key not found) do NOT
 *     restamp — nothing changed.
 *   - Operations that do NOT restamp: hashmap_get, hashmap_get_or_null,
 *     hashmap_contains_key, hashmap_iter_next, and all queries (len,
 *     capacity, is_empty, load_factor). All read-only.
 *   - Iteration contract: hashmap_iter_next does not restamp, but the
 *     caller must not mutate the map during iteration (same caller-
 *     discipline rule the function already documents). The substrate
 *     does not catch mutation-during-iteration; HASHMAP_FOR_EACH users
 *     must observe the same contract.
 *   Zero cost in release builds — struct layout is identical without
 *   the flag.
 *
 * Multi-instantiation note (CANON_LIFETIME_DEBUG):
 * ────────────────────────────────────────────────────────────────────────────
 * When a single translation unit instantiates multiple hashmap types (via
 * repeated #include with different HASHMAP_TYPE_NAME), each instantiation
 * gets its own type-specific open/restamp helpers via HASHMAP_FN-mangled
 * names. They all share a single TU-wide counter helper, hm_lifetime_next_id_,
 * which is guarded against duplicate definition. Two hashmap types in the
 * same TU therefore produce distinct ids relative to each other — desirable.
 *
 * @sa hashmap.h         — user-facing entry point (include this)
 * @sa hashmap_mangle.h  — name customization
 * @sa hashmap_decl.h    — forward declarations for separate compilation
 * @sa hashmap_defn.h    — definitions for separate compilation
 * @sa core/primitives/lifetime.h — canonical home of region_id_t and lifetime_t
 */

/* ============================================================================
 * Guard: this file must be included with a linkage specifier set
 * ========================================================================= */
#ifndef HASHMAP_LINKAGE
    #error "hashmap_impl.h must not be included directly. Include hashmap.h instead."
#endif

#include "hashmap_mangle.h"

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/primitives/bits.h"
#include "core/primitives/checked.h"
#include "core/slice.h"
#include "core/ownership.h"
#include "semantics/option/option.h"
#include "semantics/result/result.h"
#include "semantics/error.h"

#ifdef CANON_LIFETIME_DEBUG
    #include <stdint.h>                       /* uintptr_t */
    #include "core/primitives/lifetime.h"     /* region_id_t, lifetime_t */
#endif

#include <stddef.h>  /* offsetof */
#include <stdint.h>  /* uintptr_t */

/* ============================================================================
 * Required user definitions (must be #defined before including hashmap_impl.h)
 * ========================================================================= */
#ifndef HASHMAP_KEY_TYPE
    #error "hashmap_impl.h: define HASHMAP_KEY_TYPE before including"
#endif
#ifndef HASHMAP_VAL_TYPE
    #error "hashmap_impl.h: define HASHMAP_VAL_TYPE before including"
#endif
#ifndef HASHMAP_HASH_FN
    #error "hashmap_impl.h: define HASHMAP_HASH_FN (u64 fn(const K*, void*)) before including"
#endif
#ifndef HASHMAP_EQ_FN
    #error "hashmap_impl.h: define HASHMAP_EQ_FN (bool fn(const K*, const K*, void*)) before including"
#endif

/* ============================================================================
 * Type aliases for readability inside impl
 * ========================================================================= */
/* VERIFY-054: hm_key_t and hm_val_t are macros, not typedefs. As typedefs
   of a fixed name, a second map in the translation unit redefined them, and
   the option and result types named after hm_val_t, so two maps did not
   compile. The key and value types get per-map aliases, HASHMAP_FN(key_t)
   and HASHMAP_FN(val_t), and the option and result types are named after
   the value's (hashmap_mangle.h). */
typedef HASHMAP_KEY_TYPE HM_KEY_ALIAS_; CANON_COPYABLE_(HM_KEY_ALIAS_)
#define hm_key_t HM_KEY_ALIAS_
typedef HASHMAP_VAL_TYPE HM_VAL_ALIAS_; CANON_COPYABLE_(HM_VAL_ALIAS_)
#define hm_val_t HM_VAL_ALIAS_

/* For the contracts: what HASHMAP_HASH_FN gives for a key, and whether
   HASHMAP_EQ_FN finds two keys the same, as logic functions of the keys. A
   proof of a program's own map defines the two before it includes the header,
   and its two functions' contracts say that they compute them:
     HASHMAP_KEY_HASH(k), HASHMAP_KEY_SAME(a, b).
   Where it does not, nothing is known of them but that a key is the same as
   itself, that the relation goes both ways and on, and that two keys that are
   the same have one hash: what a map needs of any two such functions. */
#if defined(__FRAMAC__)
    #if defined(HASHMAP_KEY_HASH) && defined(HASHMAP_KEY_SAME)
        #define HM_HASH_OF_(k)  HASHMAP_KEY_HASH(k)
        #define HM_SAME_(a, b)  HASHMAP_KEY_SAME(a, b)
    #else
        /*@ axiomatic HASHMAP_FN(Keys_) {
              logic integer HASHMAP_FN(hash_of_)(hm_key_t k);
              predicate HASHMAP_FN(same_)(hm_key_t a, hm_key_t b);
              axiom HASHMAP_FN(same_self_): \forall hm_key_t a; HASHMAP_FN(same_)(a, a);
              axiom HASHMAP_FN(same_back_): \forall hm_key_t a, hm_key_t b; HASHMAP_FN(same_)(a, b) ==> HASHMAP_FN(same_)(b, a);
              axiom HASHMAP_FN(same_on_): \forall hm_key_t a, hm_key_t b, hm_key_t c;
                HASHMAP_FN(same_)(a, b) && HASHMAP_FN(same_)(b, c) ==> HASHMAP_FN(same_)(a, c);
              axiom HASHMAP_FN(same_hash_): \forall hm_key_t a, hm_key_t b;
                HASHMAP_FN(same_)(a, b) ==> HASHMAP_FN(hash_of_)(a) == HASHMAP_FN(hash_of_)(b);
            } */
        #define HM_HASH_OF_(k)  HASHMAP_FN(hash_of_)(k)
        #define HM_SAME_(a, b)  HASHMAP_FN(same_)(a, b)
    #endif
#endif

/* ============================================================================
 * Result and Option instantiations needed by the API
 *
 * CANON_RESULT(_Bool, Error) generates result__Bool_Error (not result_bool_Error)
 * in every standard: _Bool is pasted as written.
 * ========================================================================= */

HM_CANON_OPTION_(HM_VAL_ALIAS_)
#ifndef CANON_RESULT_BOOL_ERROR_DEFINED
    #define CANON_RESULT_BOOL_ERROR_DEFINED
    /* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
    CANON_RESULT(_Bool, Error)
#endif
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
HM_CANON_RESULT_(HM_VAL_ALIAS_, Error)

/* ============================================================================
 * Internal: lifetime field macro
 * ========================================================================= */

#ifdef CANON_LIFETIME_DEBUG
    #define HM_LIFETIME_FIELD_ \
        lifetime_t lt; /**< [debug] Lifetime token: id + open */
#else
    #define HM_LIFETIME_FIELD_  /* empty */
#endif

/* ============================================================================
 * Slot struct
 * ========================================================================= */

typedef struct {
    u64       hash;     /**< Cached full hash (non-zero for occupied slots) */
    u32       psl;      /**< Probe sequence length (distance from home slot) */
    bool      occupied; /**< Explicit occupancy flag */
    hm_key_t  key;     /**< Stored key */
    hm_val_t  value;   /**< Stored value */
} HASHMAP_SLOT_NAME;

/* For the slot's alignment, read by hashmap_init (VERIFY-054): offsetof of a
   member that follows a char is the member type's alignment requirement. */
typedef struct {
    char              c_;
    HASHMAP_SLOT_NAME s_;
} HASHMAP_FN(slot_align_);

/* ============================================================================
 * Hashmap struct
 * ========================================================================= */

typedef struct {
    HASHMAP_SLOT_NAME* slots;    /**< Flat slot array (points into caller buffer) */
    usize              capacity; /**< Total slot count (power of 2) */
    usize              len;      /**< Number of occupied slots */
    void*              ctx;      /**< Optional caller context forwarded to hash/eq fns */
    HM_LIFETIME_FIELD_
} HASHMAP_TYPE_NAME;

/* For the contracts: the places of a ring of cap slots, the first after the
   last. Once per translation unit, as the helpers below. */
#ifndef CANON_HM_INTERNAL_HELPERS_DEFINED
/*@ logic integer hm_next_of(integer j, integer cap) = j + 1 < cap ? j + 1 : 0;
    logic integer hm_prev_of(integer j, integer cap) = j > 0 ? j - 1 : cap - 1;
    // the slot d places after h, and the one d places before j
    logic integer hm_after(integer h, integer d, integer cap) = h + d < cap ? h + d : h + d - cap;
    logic integer hm_before(integer j, integer d, integer cap) = j - d >= 0 ? j - d : j - d + cap;
    // a hash as a slot keeps it, never 0, and the slot from which on it is looked for
    logic integer hm_kept(integer hash) = hash == 0 ? 1 : hash;
    logic integer hm_home_of(integer hash, integer cap) = hash & (cap - 1);
*/
#endif

/* The map's invariant, per map (the names are mangled, so two maps in one
   translation unit define two of each). What the struct says (VERIFY-055):
   - capacity: at least 1, at most 2^30, so that a distance, a u32, cannot
     overflow (a contract limit: the code does not refuse a larger capacity;
     the verified unit does not admit one). It is a power of 2, of which no
     more is asked here than that it is not 3: from 4 on, three quarters leave
     a slot empty;
   - slots: capacity of them, valid, apart from the map struct;
   - len: how many of them are used, at most three quarters of the capacity,
     or all where it is 1 or 2.
   What the slots say, and what "get finds what insert stored" rests on
   (VERIFY-410), for each slot that is used:
   - placed: it holds its key's hash, and lies psl places after the slot that
     the hash names;
   - led: where psl is not 0 the slot before it is used too, and its element is
     as far from home, less one at the most. So nobody who looks for a key, from
     its home on, meets an empty slot or an element nearer to its own home
     before the key: there he can stop;
   - once: no other slot holds the same key. */
/*@ axiomatic HASHMAP_FN(Used_) {
      // how many of the first n slots are used
      logic integer HASHMAP_FN(used_){L}(HASHMAP_SLOT_NAME* s, integer n) reads s[0 .. n - 1].occupied;
      axiom HASHMAP_FN(used_none_){L}: \forall HASHMAP_SLOT_NAME* s, integer n; n <= 0 ==> HASHMAP_FN(used_)(s, n) == 0;
      axiom HASHMAP_FN(used_more_){L}: \forall HASHMAP_SLOT_NAME* s, integer n; 0 < n ==>
        HASHMAP_FN(used_)(s, n) == HASHMAP_FN(used_)(s, n - 1) + (s[n - 1].occupied ? 1 : 0);
    }
    predicate HASHMAP_FN(placed_){L}(HASHMAP_SLOT_NAME* s, integer cap) =
      \forall integer j; 0 <= j < cap && s[j].occupied ==>
        0 <= s[j].psl < cap && s[j].hash == hm_kept(HM_HASH_OF_(s[j].key)) &&
        0 <= hm_home_of(s[j].hash, cap) < cap && hm_after(hm_home_of(s[j].hash, cap), s[j].psl, cap) == j;
    predicate HASHMAP_FN(led_){L}(HASHMAP_SLOT_NAME* s, integer cap) =
      \forall integer j; 0 <= j < cap && s[j].occupied && s[j].psl > 0 ==>
        s[hm_prev_of(j, cap)].occupied && s[hm_prev_of(j, cap)].psl + 1 >= s[j].psl;
    predicate HASHMAP_FN(once_){L}(HASHMAP_SLOT_NAME* s, integer cap) =
      \forall integer i, integer j; 0 <= i < cap && 0 <= j < cap && i != j && s[i].occupied && s[j].occupied ==> !HM_SAME_(s[i].key, s[j].key);
    predicate HASHMAP_FN(order_){L}(HASHMAP_SLOT_NAME* s, integer cap) =
      HASHMAP_FN(placed_)(s, cap) && HASHMAP_FN(led_)(s, cap) && HASHMAP_FN(once_)(s, cap);

    // what the slots hold: slot j the key k; none the key k; one the key k, with the value v
    predicate HASHMAP_FN(holds_){L}(HASHMAP_SLOT_NAME* s, integer j, hm_key_t k) = s[j].occupied && HM_SAME_(s[j].key, k);
    predicate HASHMAP_FN(none_){L}(HASHMAP_SLOT_NAME* s, integer cap, hm_key_t k) =
      \forall integer j; 0 <= j < cap && s[j].occupied ==> !HM_SAME_(s[j].key, k);
    predicate HASHMAP_FN(some_){L}(HASHMAP_SLOT_NAME* s, integer cap, hm_key_t k, hm_val_t v) =
      \exists integer j; 0 <= j < cap && HASHMAP_FN(holds_)(s, j, k) && s[j].value == v;

    // an element in the hand, so far from home, may stand at slot at: the slot before it is as led_ asks
    predicate HASHMAP_FN(hand_){L}(HASHMAP_SLOT_NAME* s, integer cap, integer hash, integer psl, hm_key_t k, integer at) =
      0 <= psl && hash == hm_kept(HM_HASH_OF_(k)) && 0 <= hm_home_of(hash, cap) < cap && hm_after(hm_home_of(hash, cap), psl, cap) == at &&
      (psl > 0 ==> s[hm_prev_of(at, cap)].occupied && s[hm_prev_of(at, cap)].psl + 1 >= psl);
    // what the slots hold, or the hand
    predicate HASHMAP_FN(here_){L}(HASHMAP_SLOT_NAME* s, integer cap, hm_key_t hk, hm_val_t hv, hm_key_t k, hm_val_t v) =
      HASHMAP_FN(some_)(s, cap, k, v) || (HM_SAME_(hk, k) && hv == v);
    // an empty slot is ahead, i places or more from start
    predicate HASHMAP_FN(ahead_){L}(HASHMAP_SLOT_NAME* s, integer cap, integer start, integer i) =
      \exists integer e; i <= e < cap && !s[hm_after(start, e, cap)].occupied;
    // slot p holds an element, and each other what it held
    predicate HASHMAP_FN(put_at_){L1, L2}(HASHMAP_SLOT_NAME* s, integer cap, integer p, integer hash, integer psl, hm_key_t k, hm_val_t v) =
      0 <= p < cap && \at(s[p].occupied, L2) && \at(s[p].hash, L2) == hash && \at(s[p].psl, L2) == psl &&
      \at(s[p].key, L2) == k && \at(s[p].value, L2) == v && \forall integer j; 0 <= j < cap && j != p ==>
        (\at(s[j].occupied, L2) <==> \at(s[j].occupied, L1)) && \at(s[j].hash, L2) == \at(s[j].hash, L1) &&
        \at(s[j].psl, L2) == \at(s[j].psl, L1) && \at(s[j].key, L2) == \at(s[j].key, L1) && \at(s[j].value, L2) == \at(s[j].value, L1);
    // the element of the next slot, one nearer to its home, goes into the hole, and the next slot is the hole
    predicate HASHMAP_FN(moved_){L1, L2}(HASHMAP_SLOT_NAME* s, integer cap, integer hole) =
      0 <= hole < cap && \at(s[hm_next_of(hole, cap)].occupied, L1) && \at(s[hm_next_of(hole, cap)].psl, L1) > 0 &&
      HASHMAP_FN(put_at_){L1, L2}(s, cap, hole, \at(s[hm_next_of(hole, cap)].hash, L1), \at(s[hm_next_of(hole, cap)].psl, L1) - 1,
                              \at(s[hm_next_of(hole, cap)].key, L1), \at(s[hm_next_of(hole, cap)].value, L1));
    // the hole is emptied
    predicate HASHMAP_FN(emptied_){L1, L2}(HASHMAP_SLOT_NAME* s, integer cap, integer hole) =
      0 <= hole < cap && !\at(s[hole].occupied, L2) && \forall integer j; 0 <= j < cap && j != hole ==>
        (\at(s[j].occupied, L2) <==> \at(s[j].occupied, L1)) && \at(s[j].hash, L2) == \at(s[j].hash, L1) &&
        \at(s[j].psl, L2) == \at(s[j].psl, L1) && \at(s[j].key, L2) == \at(s[j].key, L1) && \at(s[j].value, L2) == \at(s[j].value, L1);
    // every slot is as it was; or but for one element's value
    predicate HASHMAP_FN(kept_){L1, L2}(HASHMAP_SLOT_NAME* s, integer cap) = \forall integer j; 0 <= j < cap ==>
        (\at(s[j].occupied, L2) <==> \at(s[j].occupied, L1)) && \at(s[j].hash, L2) == \at(s[j].hash, L1) &&
        \at(s[j].psl, L2) == \at(s[j].psl, L1) && \at(s[j].key, L2) == \at(s[j].key, L1) && \at(s[j].value, L2) == \at(s[j].value, L1);
    predicate HASHMAP_FN(renewed_){L1, L2}(HASHMAP_SLOT_NAME* s, integer cap, integer p, hm_val_t v) =
      0 <= p < cap && \at(s[p].value, L2) == v && \forall integer j; 0 <= j < cap ==>
        (\at(s[j].occupied, L2) <==> \at(s[j].occupied, L1)) && \at(s[j].hash, L2) == \at(s[j].hash, L1) &&
        \at(s[j].psl, L2) == \at(s[j].psl, L1) && \at(s[j].key, L2) == \at(s[j].key, L1) && (j != p ==> \at(s[j].value, L2) == \at(s[j].value, L1));
    // the slots but one, which is a hole: what is in it does not count
    predicate HASHMAP_FN(once_but_){L}(HASHMAP_SLOT_NAME* s, integer cap, integer hole) =
      \forall integer i, integer j; 0 <= i < cap && 0 <= j < cap && i != j && i != hole && j != hole && s[i].occupied && s[j].occupied ==>
        !HM_SAME_(s[i].key, s[j].key);
    predicate HASHMAP_FN(none_but_){L}(HASHMAP_SLOT_NAME* s, integer cap, integer hole, hm_key_t k) =
      \forall integer j; 0 <= j < cap && j != hole && s[j].occupied ==> !HM_SAME_(s[j].key, k);
    predicate HASHMAP_FN(some_but_){L}(HASHMAP_SLOT_NAME* s, integer cap, integer hole, hm_key_t k, hm_val_t v) =
      \exists integer j; 0 <= j < cap && j != hole && HASHMAP_FN(holds_)(s, j, k) && s[j].value == v;

    // for the callers: what the map gives for a key
    predicate HASHMAP_FN(maps_){L}(HASHMAP_TYPE_NAME* m, hm_key_t k, hm_val_t v) = HASHMAP_FN(some_)(m->slots, m->capacity, k, v);
    predicate HASHMAP_FN(lacks_){L}(HASHMAP_TYPE_NAME* m, hm_key_t k) = HASHMAP_FN(none_)(m->slots, m->capacity, k);

    predicate HASHMAP_FN(shape_){L}(HASHMAP_TYPE_NAME* m) =
      \valid(m) &&
      1 <= m->capacity <= 1073741824 && (m->capacity <= 2 || 4 <= m->capacity) &&
      \valid(m->slots + (0 .. m->capacity - 1)) &&
      \separated(m, m->slots + (0 .. m->capacity - 1));
    predicate HASHMAP_FN(count_){L}(HASHMAP_TYPE_NAME* m) =
      m->len == HASHMAP_FN(used_)(m->slots, m->capacity) && m->len <= m->capacity - m->capacity / 4;
    predicate HASHMAP_FN(inv_){L}(HASHMAP_TYPE_NAME* m) =
      HASHMAP_FN(shape_)(m) && HASHMAP_FN(count_)(m) && HASHMAP_FN(order_)(m->slots, m->capacity);

    // VERIFY-066: shape_ and inv_ for a map read through a pointer to
    // const. \valid(m) asks that the map be writable through m, which in
    // Frama-C's reading of ACSL a pointer to const never is: Eva found every
    // call of the read-only functions invalid. Those functions only read the
    // map, so they require it readable. The other conjuncts are shape_'s,
    // and must stay so.
    predicate HASHMAP_FN(shape_read_){L}(HASHMAP_TYPE_NAME* m) =
      \valid_read(m) &&
      1 <= m->capacity <= 1073741824 && (m->capacity <= 2 || 4 <= m->capacity) &&
      \valid(m->slots + (0 .. m->capacity - 1)) &&
      \separated(m, m->slots + (0 .. m->capacity - 1));
    predicate HASHMAP_FN(inv_read_){L}(HASHMAP_TYPE_NAME* m) =
      HASHMAP_FN(shape_read_)(m) && HASHMAP_FN(count_)(m) && HASHMAP_FN(order_)(m->slots, m->capacity);
*/

/* ============================================================================
 * Internal: TU-wide lifetime counter helper
 * ============================================================================
 * Shared across all hashmap instantiations in the translation unit. Two
 * hashmap types in the same TU draw from the same counter, producing
 * distinct ids relative to each other.
 *
 * Guarded against duplicate definition because hashmap_impl.h may be
 * included multiple times per TU (once per instantiation). Same pattern
 * as CANON_RESULT_BOOL_ERROR_DEFINED in deque_impl.h.
 *
 * No thread-safety guarantee on concurrent construction or mutation —
 * the same constraint that applies to every other Canon-C container.
 *
 * REGION_ID_STATIC (0) is reserved, and the generator never gives it
 * (VERIFY-021 proves so, at its level 4).
 * ========================================================================= */

#ifdef CANON_LIFETIME_DEBUG
#ifndef CANON_HM_LIFETIME_NEXT_ID_DEFINED
#define CANON_HM_LIFETIME_NEXT_ID_DEFINED
    /* Delegates to the single shared generator in
     * core/primitives/lifetime.h — see docs/thread-safety.md for the
     * concurrency contract on token generation. */
    static inline region_id_t hm_lifetime_next_id_(void) {
        return canon_lifetime_next_id_();
    }
#endif
#endif

/* ============================================================================
 * Internal: per-instantiation lifetime open/restamp helpers
 * ============================================================================
 * Mangled via HASHMAP_FN so each hashmap type gets its own helpers (the
 * function parameter type differs per instantiation). The helpers are
 * always emitted; in release builds they are empty no-ops.
 * ========================================================================= */

#ifdef CANON_LIFETIME_DEBUG
    HASHMAP_LINKAGE void HM_LIFETIME_OPEN_(HASHMAP_TYPE_NAME* map) {
        map->lt.id   = hm_lifetime_next_id_();
        map->lt.open = true;
    }
    HASHMAP_LINKAGE void HM_LIFETIME_RESTAMP_(HASHMAP_TYPE_NAME* map) {
        map->lt.id = hm_lifetime_next_id_();
        /* lt.open stays true — restamp is not destruction */
    }
#else
    /*@ assigns \nothing; */
    HASHMAP_LINKAGE void HM_LIFETIME_OPEN_(HASHMAP_TYPE_NAME* map)    { (void)map; }
    /*@ assigns \nothing; */
    HASHMAP_LINKAGE void HM_LIFETIME_RESTAMP_(HASHMAP_TYPE_NAME* map) { (void)map; }
#endif

/* ============================================================================
 * Internal helpers (not part of public API)
 * ========================================================================= */

/* Defined once per translation unit (VERIFY-054): they do not depend on the
   map's types, and a second map redefined them. */
#ifndef CANON_HM_INTERNAL_HELPERS_DEFINED
#define CANON_HM_INTERNAL_HELPERS_DEFINED
/*@ requires capacity >= 1;
    assigns \nothing;
    ensures \result < capacity;
    ensures home: \result == hm_home_of(hash, capacity); */
static inline usize hm_home(u64 hash, usize capacity) {
    return (usize)(hash & (u64)(capacity - 1u));
}

/* The slot that an index one behind another's names: the first after the last. */
/*@ requires capacity >= 1;
    assigns \nothing;
    ensures \result == (index < capacity ? index : 0); */
static inline usize hm_wrap(usize index, usize capacity) {
    return (index < capacity) ? index : 0u;
}

/*@ assigns \nothing;
    ensures \result == hm_kept(h); */
static inline u64 hm_normalize_hash(u64 h) {
    return (h == 0u) ? 1u : h;
}

/* Where the search for a key ended: at a slot, so many places from the key's
   home. found: the slot holds it. If not, no slot does, and a new key goes
   there. */
typedef struct {
    usize at;
    u32   psl;
    bool  found;
} hm_probe_;
#endif /* CANON_HM_INTERNAL_HELPERS_DEFINED */

/* ============================================================================
 * hashmap_buffer_size
 * ========================================================================= */

/* Empties every slot, a typed store per slot (VERIFY-055). It replaces a
   memset of the slot array: WP's typed model does not carry a byte fill to
   the slots' fields, so with memset no clause about the emptied slots could
   be proved. The fields read afterwards are the same: occupied false,
   hash 0, psl 0. Key and value are left as they were, as they are when a
   remove empties a slot; they are never read from an unoccupied slot. */
/*@ requires \valid(slots + (0 .. capacity - 1));
    assigns slots[0 .. capacity - 1];
    ensures \forall integer k; 0 <= k < capacity ==>
            !slots[k].occupied && slots[k].hash == 0 && slots[k].psl == 0; */
static inline void HASHMAP_FN(empty_slots_)(HASHMAP_SLOT_NAME* slots, usize capacity) {
    /*@ loop invariant 0 <= j <= capacity;
        loop invariant \forall integer k; 0 <= k < j ==>
            !slots[k].occupied && slots[k].hash == 0 && slots[k].psl == 0;
        loop assigns j, slots[0 .. capacity - 1];
        loop variant capacity - j; */
    for (usize j = 0; j < capacity; j++) {
        slots[j].occupied = false;
        slots[j].hash     = 0u;
        slots[j].psl      = 0u;
    }
}

/* ============================================================================
 * Internal: one search, one way in, one way out
 * ========================================================================= */

/* Looks for a key from its home on, one slot after another, and stops where it
   is, or where it would have been: at an empty slot, or at an element nearer to
   its own home than the key would be there. */
/*@ requires HASHMAP_FN(inv_read_)(map) && \valid_read(key);
    requires hash:  hash == hm_kept(HM_HASH_OF_(*key));
    assigns \nothing;
    ensures in:    \result.at < map->capacity && 0 <= \result.psl <= map->capacity;
    ensures found: \result.found ==> HASHMAP_FN(holds_)(map->slots, \result.at, *key);
    ensures not:   !\result.found ==> HASHMAP_FN(none_)(map->slots, map->capacity, *key);
    ensures way:   !\result.found && \result.psl < map->capacity ==>
              HASHMAP_FN(hand_)(map->slots, map->capacity, hash, \result.psl, *key, \result.at);
    ensures room:  !\result.found && HASHMAP_FN(used_)(map->slots, map->capacity) < map->capacity ==>
              \result.psl < map->capacity && HASHMAP_FN(ahead_)(map->slots, map->capacity, hm_home_of(hash, map->capacity), \result.psl); */
static inline hm_probe_ HASHMAP_FN(find_)(const HASHMAP_TYPE_NAME* map, const hm_key_t* key, u64 hash) {
    hm_probe_ p;
    p.at    = hm_home(hash, map->capacity);
    p.psl   = 0u;
    p.found = false;
    /*@ loop invariant 0 <= i <= map->capacity;
        loop invariant p.at < map->capacity && p.psl == i && !p.found;
        loop invariant at:     i < map->capacity ==> p.at == hm_after(hm_home_of(hash, map->capacity), i, map->capacity);
        loop invariant before: 0 < i < map->capacity ==>
                         map->slots[hm_prev_of(p.at, map->capacity)].occupied && map->slots[hm_prev_of(p.at, map->capacity)].psl + 1 >= i;
        loop invariant room:   HASHMAP_FN(used_)(map->slots, map->capacity) < map->capacity ==>
                         HASHMAP_FN(ahead_)(map->slots, map->capacity, hm_home_of(hash, map->capacity), i);
        loop invariant walked: \forall integer e; 0 <= e < i ==>
                         map->slots[hm_after(hm_home_of(hash, map->capacity), e, map->capacity)].occupied &&
                         !HASHMAP_FN(holds_)(map->slots, hm_after(hm_home_of(hash, map->capacity), e, map->capacity), *key);
        loop assigns i, p;
        loop variant map->capacity - i; */
    for (usize i = 0; i < map->capacity; i++) {
        const HASHMAP_SLOT_NAME* slot = &map->slots[p.at];
        if (!slot->occupied || (slot->psl < p.psl)) { return p; }
        if ((slot->hash == hash) && HASHMAP_EQ_FN(&slot->key, key, map->ctx)) {
            p.found = true;
            return p;
        }
        p.psl++;
        p.at = hm_wrap(p.at + 1u, map->capacity);
    }
    return p;
}

/* Puts an element into a slot. */
/*@ requires at < capacity <= 1073741824 && \valid(slots + (0 .. capacity - 1)) && element.occupied;
    assigns slots[at];
    ensures put: HASHMAP_FN(put_at_){Pre, Post}(slots, capacity, at, element.hash, element.psl, element.key, element.value); */
static inline void HASHMAP_FN(set_)(HASHMAP_SLOT_NAME* slots, usize capacity, usize at, HASHMAP_SLOT_NAME element) {
    (void)capacity;
    slots[at] = element;
}

/* Empties a slot. Its key and value are left as they are: nobody reads them. */
/*@ requires at < capacity <= 1073741824 && \valid(slots + (0 .. capacity - 1));
    assigns slots[at];
    ensures emptied: HASHMAP_FN(emptied_){Pre, Post}(slots, capacity, at); */
static inline void HASHMAP_FN(empty_)(HASHMAP_SLOT_NAME* slots, usize capacity, usize at) {
    (void)capacity;
    slots[at].occupied = false;
    slots[at].hash     = 0u;
    slots[at].psl      = 0u;
}

/* Robin Hood: a new key goes in where the search for it stopped. An element that
   is nearer to its home than the one in the hand gives it its place, and goes
   on itself, one slot after another, until one is empty. So the order holds
   again: each later search still finds what it looks for before it may stop. */
/*@ requires 1 <= capacity <= 1073741824 && \valid(slots + (0 .. capacity - 1));
    requires \valid_read(key) && \valid_read(val);
    requires order: HASHMAP_FN(order_)(slots, capacity) && HASHMAP_FN(none_)(slots, capacity, *key);
    requires room:  capacity - psl > 0 && HASHMAP_FN(ahead_)(slots, capacity, hm_home_of(hash, capacity), psl);
    requires place: at < capacity && HASHMAP_FN(hand_)(slots, capacity, hash, psl, *key, at);
    assigns slots[0 .. capacity - 1];
    ensures order: HASHMAP_FN(order_)(slots, capacity);
    ensures there: HASHMAP_FN(some_)(slots, capacity, \old(*key), \old(*val));
    ensures rest:  \forall hm_key_t k, hm_val_t v; !HM_SAME_(\old(*key), k) ==>
              (HASHMAP_FN(some_){Post}(slots, capacity, k, v) <==> HASHMAP_FN(some_){Pre}(slots, capacity, k, v));
    ensures more:  HASHMAP_FN(used_)(slots, capacity) == \old(HASHMAP_FN(used_)(slots, capacity)) + 1; */
static inline void HASHMAP_FN(put_)(
    HASHMAP_SLOT_NAME* slots,
    usize              capacity,
    const hm_key_t*    key,
    const hm_val_t*    val,
    u64                hash,
    usize              at,
    u32                psl
) {
    usize probe_idx = at;
    HASHMAP_SLOT_NAME incoming;
    incoming.hash     = hash;
    incoming.psl      = psl;
    incoming.occupied = true;
    incoming.key      = *key;
    incoming.value    = *val;

    /*@ loop invariant 0 <= i <= capacity && probe_idx < capacity;
        loop invariant way:    psl + i < capacity ==> probe_idx == hm_after(hm_home_of(hash, capacity), psl + i, capacity);
        loop invariant far:    incoming.psl <= psl + i;
        loop invariant used:   incoming.occupied;
        loop invariant hand:   HASHMAP_FN(hand_)(slots, capacity, incoming.hash, incoming.psl, incoming.key, probe_idx);
        loop invariant new:    HASHMAP_FN(none_)(slots, capacity, incoming.key);
        loop invariant order:  HASHMAP_FN(order_)(slots, capacity);
        loop invariant ahead:  HASHMAP_FN(ahead_)(slots, capacity, hm_home_of(hash, capacity), psl + i);
        loop invariant count:  HASHMAP_FN(used_)(slots, capacity) == \at(HASHMAP_FN(used_)(slots, capacity), Pre);
        loop invariant hold:   \forall hm_key_t k, hm_val_t v; HASHMAP_FN(here_)(slots, capacity, incoming.key, incoming.value, k, v) <==>
                                 (HASHMAP_FN(some_){Pre}(\at(slots, Pre), \at(capacity, Pre), k, v) || (HM_SAME_(\at(*key, Pre), k) && v == \at(*val, Pre)));
        loop assigns i, probe_idx, incoming, slots[0 .. capacity - 1];
        loop variant capacity - i; */
    for (usize i = 0; i < capacity; i++) {
        /*@ ghost Before: ; */
        if (!slots[probe_idx].occupied) {
            HASHMAP_FN(set_)(slots, capacity, probe_idx, incoming);
            /*@ assert into: CANON_WP_STEP_(\forall hm_key_t k, hm_val_t v; HASHMAP_FN(some_)(slots, capacity, k, v) <==>
                  (HASHMAP_FN(some_){Pre}(\at(slots, Pre), \at(capacity, Pre), k, v) || (HM_SAME_(\at(*key, Pre), k) && v == \at(*val, Pre)))); */
            return;
        }
        if (slots[probe_idx].psl < incoming.psl) {
            const HASHMAP_SLOT_NAME displaced = slots[probe_idx];
            HASHMAP_FN(set_)(slots, capacity, probe_idx, incoming);
            /*@ assert swap: CANON_WP_STEP_(\forall hm_key_t k, hm_val_t v; HASHMAP_FN(here_)(slots, capacity, displaced.key, displaced.value, k, v) <==>
                  (HASHMAP_FN(some_){Pre}(\at(slots, Pre), \at(capacity, Pre), k, v) || (HM_SAME_(\at(*key, Pre), k) && v == \at(*val, Pre)))); */
            incoming = displaced;
        }
        incoming.psl++;
        probe_idx = hm_wrap(probe_idx + 1u, capacity);
    }
    /*@ assert never: \false; */
}

/* Takes the element out of a slot. Each behind it that is not at home moves one
   slot nearer, so that no search ends at the slot that is empty then. */
/*@ requires 1 <= capacity <= 1073741824 && \valid(slots + (0 .. capacity - 1));
    requires order: HASHMAP_FN(order_)(slots, capacity) && at < capacity && slots[at].occupied;
    requires room:  capacity <= 2 || HASHMAP_FN(used_)(slots, capacity) < capacity;
    assigns slots[0 .. capacity - 1];
    ensures order: HASHMAP_FN(order_)(slots, capacity);
    ensures gone:  HASHMAP_FN(none_)(slots, capacity, \old(slots[at].key));
    ensures rest:  \forall hm_key_t k, hm_val_t v; HASHMAP_FN(some_){Post}(slots, capacity, k, v) <==>
              HASHMAP_FN(some_){Pre}(slots, capacity, k, v) && !HM_SAME_(\old(slots[at].key), k);
    ensures less:  HASHMAP_FN(used_)(slots, capacity) == \old(HASHMAP_FN(used_)(slots, capacity)) - 1; */
static inline void HASHMAP_FN(take_)(HASHMAP_SLOT_NAME* slots, usize capacity, usize at) {
    usize curr = at;
    /*@ assert here: CANON_WP_STEP_(slots[hm_after(at, 0, capacity)].occupied); */
    /*@ loop invariant 0 <= i <= capacity - 1 && curr < capacity;
        loop invariant way:    curr == hm_after(at, i, capacity);
        loop invariant placed: HASHMAP_FN(placed_)(slots, capacity);
        loop invariant led:    HASHMAP_FN(led_)(slots, capacity);
        loop invariant once:   HASHMAP_FN(once_but_)(slots, capacity, curr);
        loop invariant used:   slots[curr].occupied;
        loop invariant gone:   HASHMAP_FN(none_but_)(slots, capacity, curr, \at(slots[at].key, Pre));
        loop invariant hold:   \forall hm_key_t k, hm_val_t v; HASHMAP_FN(some_but_)(slots, capacity, curr, k, v) <==>
                                 (HASHMAP_FN(some_){Pre}(\at(slots, Pre), \at(capacity, Pre), k, v) && !HM_SAME_(\at(slots[at].key, Pre), k));
        loop invariant count:  HASHMAP_FN(used_)(slots, capacity) == \at(HASHMAP_FN(used_)(slots, capacity), Pre);
        loop invariant ahead:  capacity <= 2 || HASHMAP_FN(ahead_)(slots, capacity, at, i + 1);
        loop invariant first:  i > 0 ==> slots[at].psl + 2 <= capacity;
        loop assigns i, curr, slots[0 .. capacity - 1];
        loop variant capacity - 1 - i; */
    for (usize i = 0; i < (capacity - 1u); i++) {
        const usize next = hm_wrap(curr + 1u, capacity);
        if (!slots[next].occupied || (slots[next].psl == 0u)) { break; }
        HASHMAP_SLOT_NAME nearer = slots[next];
        nearer.psl -= 1u;
        /*@ assert from: CANON_WP_STEP_(next == hm_next_of(curr, capacity) && nearer.occupied && nearer.hash == slots[next].hash &&
              nearer.psl == slots[next].psl - 1 && nearer.key == slots[next].key && nearer.value == slots[next].value); */
        /*@ ghost Before: ; */
        HASHMAP_FN(set_)(slots, capacity, curr, nearer);
        /*@ assert moved: CANON_WP_STEP_(HASHMAP_FN(moved_){Before, Here}(slots, capacity, curr)); */
        curr = next;
    }
    /*@ assert last: CANON_WP_STEP_(hm_next_of(curr, capacity) != curr && slots[hm_next_of(curr, capacity)].occupied ==>
          slots[hm_next_of(curr, capacity)].psl == 0); */
    HASHMAP_FN(empty_)(slots, capacity, curr);
}

/*@ assigns \nothing;
    ensures \result == 0 || \result == capacity * sizeof(HASHMAP_SLOT_NAME); */
HASHMAP_LINKAGE usize HM_BUFFER_SIZE_(usize capacity) {
    usize total = 0;
    if (!checked_mul(capacity, sizeof(HASHMAP_SLOT_NAME), &total)) { return 0; }
    return total;
}

/* ============================================================================
 * hashmap_init
 * ========================================================================= */

/*@ requires map == \null || \valid(map);
    requires buf.ptr == \null || buf.len == 0 || \valid(buf.ptr + (0 .. buf.len - 1));
    requires map == \null || buf.ptr == \null || buf.len == 0 ||
             \separated(map, buf.ptr + (0 .. buf.len - 1));
    requires capacity <= 1073741824;
    assigns *map, buf.ptr[0 .. buf.len - 1];
    ensures \result.is_ok ==> HASHMAP_FN(inv_)(map) && map->len == 0 &&
            map->capacity == capacity && map->ctx == ctx;
    ensures empty: \result.is_ok ==> \forall hm_key_t k; HASHMAP_FN(lacks_)(map, k);
    ensures !\result.is_ok ==>
            (\result.val.err == ERR_INVALID_ARG || \result.val.err == ERR_BUFFER_TOO_SMALL); */
HASHMAP_LINKAGE result__Bool_Error HM_INIT_(
    borrowed(HASHMAP_TYPE_NAME*) map,
    bytes_t                      buf,
    usize                        capacity,
    void*                        ctx
) {
    if (!map)           { return result__Bool_Error_err(ERR_INVALID_ARG); }
    if (!buf.ptr)       { return result__Bool_Error_err(ERR_INVALID_ARG); }
    if (capacity == 0u)  { return result__Bool_Error_err(ERR_INVALID_ARG); }

    if (!bits_is_power_of_two((u64)capacity)) {
        return result__Bool_Error_err(ERR_INVALID_ARG);
    }
    /*@ assert not_3: CANON_WP_STEP_(capacity != 3); */

    usize required = HM_BUFFER_SIZE_(capacity);
    if ((required == 0u) || (buf.len < required)) {
        return result__Bool_Error_err(ERR_BUFFER_TOO_SMALL);
    }

    /* VERIFY-054 H1: the slots are accessed as HASHMAP_SLOT_NAME, so the buffer
       must be aligned for it: HM_SLOT_ALIGN_ (hashmap_mangle.h), 8 counting as 4
       at 32-bit MSVC (VERIFY-180). A byte buffer is not, in general; one accepted
       here made the first insert undefined. Tested by address value, which C defines for any pointer. */
    if (((uintptr_t)buf.ptr % (uintptr_t)HM_SLOT_ALIGN_) != 0u) {
        return result__Bool_Error_err(ERR_INVALID_ARG);
    }

    map->slots    = (HASHMAP_SLOT_NAME*)buf.ptr;
    map->capacity = capacity;
    map->len      = 0;
    map->ctx      = ctx;

    HASHMAP_FN(empty_slots_)(map->slots, capacity);

    HM_LIFETIME_OPEN_(map);

    return result__Bool_Error_ok(true);
}

/* ============================================================================
 * hashmap_clear
 * ========================================================================= */

/*@ requires HASHMAP_FN(inv_)(map);
    assigns map->len, map->slots[0 .. map->capacity - 1];
    ensures HASHMAP_FN(inv_)(map);
    ensures map->len == 0;
    ensures empty: \forall hm_key_t k; HASHMAP_FN(lacks_)(map, k); */
HASHMAP_LINKAGE void HM_CLEAR_(borrowed(HASHMAP_TYPE_NAME*) map) {
    require_msg(map != NULL, "hashmap_clear: map cannot be NULL");
    require_msg(map->slots != NULL, "hashmap_clear: map is uninitialized");
    HASHMAP_FN(empty_slots_)(map->slots, map->capacity);
    map->len = 0;
    HM_LIFETIME_RESTAMP_(map);
}

/* ============================================================================
 * State queries
 * ========================================================================= */

/*@ requires \valid_read(map);
    assigns \nothing;
    ensures \result == map->len; */
HASHMAP_LINKAGE usize HM_LEN_(const HASHMAP_TYPE_NAME* map) {
    require_msg(map != NULL, "hashmap_len: map cannot be NULL");
    return map->len;
}

/*@ requires \valid_read(map);
    assigns \nothing;
    ensures \result == map->capacity; */
HASHMAP_LINKAGE usize HM_CAPACITY_(const HASHMAP_TYPE_NAME* map) {
    require_msg(map != NULL, "hashmap_capacity: map cannot be NULL");
    return map->capacity;
}

/*@ requires \valid_read(map);
    assigns \nothing;
    ensures \result <==> map->len == 0; */
HASHMAP_LINKAGE bool HM_IS_EMPTY_(const HASHMAP_TYPE_NAME* map) {
    require_msg(map != NULL, "hashmap_is_empty: map cannot be NULL");
    return map->len == 0u;
}

/*@ requires HASHMAP_FN(inv_read_)(map);
    assigns \nothing; */
HASHMAP_LINKAGE f64 HM_LOAD_FACTOR_(const HASHMAP_TYPE_NAME* map) {
    require_msg(map != NULL, "hashmap_load_factor: map cannot be NULL");
    if (map->capacity == 0u) { return 0.0; }
    return (f64)map->len / (f64)map->capacity;
}

/* ============================================================================
 * hashmap_get_or_null
 * ========================================================================= */

/*@ requires HASHMAP_FN(inv_)(map);
    requires \valid_read(key);
    assigns \nothing;
    ensures held: \result != \null ==>
            (\exists integer j; 0 <= j < map->capacity && HASHMAP_FN(holds_)(map->slots, j, *key) && \result == &map->slots[j].value);
    ensures found: \forall hm_val_t v; HASHMAP_FN(maps_)(map, *key, v) <==> (\result != \null && *\result == v);
    ensures none: \result == \null <==> HASHMAP_FN(lacks_)(map, *key); */
HASHMAP_LINKAGE borrowed(hm_val_t*) HM_GET_OR_NULL_(
    borrowed(HASHMAP_TYPE_NAME*) map,
    const hm_key_t*              key
) {
    require_msg(map != NULL,        "hashmap_get_or_null: map cannot be NULL");
    require_msg(map->slots != NULL, "hashmap_get_or_null: map is uninitialized");
    require_msg(key != NULL,        "hashmap_get_or_null: key cannot be NULL");

    const hm_probe_ p = HASHMAP_FN(find_)(map, key, hm_normalize_hash(HASHMAP_HASH_FN(key, map->ctx)));
    return p.found ? &map->slots[p.at].value : NULL;
}

/* ============================================================================
 * hashmap_insert — Robin Hood insertion
 * ========================================================================= */

/*@ requires map == \null || HASHMAP_FN(inv_)(map);
    requires key == \null || \valid_read(key);
    requires val == \null || \valid_read(val);
    assigns map->len, map->slots[0 .. map->capacity - 1];
    behavior invalid:
      assumes map == \null || key == \null || val == \null;
      ensures !\result.is_ok && \result.val.err == ERR_INVALID_ARG;
    behavior valid:
      assumes map != \null && key != \null && val != \null;
      ensures HASHMAP_FN(inv_)(map);
      ensures stored:  \result.is_ok ==> HASHMAP_FN(maps_)(map, \old(*key), \old(*val));
      ensures rest:    \forall hm_key_t k, hm_val_t v; !HM_SAME_(\old(*key), k) ==> (HASHMAP_FN(maps_){Post}(map, k, v) <==> HASHMAP_FN(maps_){Pre}(map, k, v));
      ensures fresh:   \result.is_ok ==> (\result.val.ok <==> HASHMAP_FN(lacks_){Pre}(map, \old(*key)));
      ensures count:   map->len == \old(map->len) + (\result.is_ok && \result.val.ok ? 1 : 0);
      ensures refused: !\result.is_ok <==> (HASHMAP_FN(lacks_){Pre}(map, \old(*key)) && \old(map->len) >= map->capacity - map->capacity / 4);
      ensures error:   !\result.is_ok ==> \result.val.err == ERR_CAPACITY_EXCEEDED;
      ensures as_was:  !\result.is_ok ==> \forall hm_key_t k, hm_val_t v; HASHMAP_FN(maps_){Post}(map, k, v) <==> HASHMAP_FN(maps_){Pre}(map, k, v);
    complete behaviors;
    disjoint behaviors; */
HASHMAP_LINKAGE result__Bool_Error HM_INSERT_(
    borrowed(HASHMAP_TYPE_NAME*)   map,
    const hm_key_t*                key,
    const hm_val_t*                val
) {
    if (!map)  { return result__Bool_Error_err(ERR_INVALID_ARG); }
    if (!key)  { return result__Bool_Error_err(ERR_INVALID_ARG); }
    if (!val)  { return result__Bool_Error_err(ERR_INVALID_ARG); }
    require_msg(map->slots != NULL, "hashmap_insert: map is uninitialized");

    const u64       h = hm_normalize_hash(HASHMAP_HASH_FN(key, map->ctx));
    const hm_probe_ p = HASHMAP_FN(find_)(map, key, h);

    /* A key that the map has takes the value, at the load limit too */
    /*@ ghost Before: ; */
    if (p.found) {
        map->slots[p.at].value = *val;
        /*@ assert renewed: CANON_WP_STEP_(map->slots == \at(map->slots, Pre) && map->capacity == \at(map->capacity, Pre) && map->len == \at(map->len, Pre) &&
              HASHMAP_FN(renewed_){Before, Here}(map->slots, map->capacity, p.at, \at(*val, Pre))); */
        HM_LIFETIME_RESTAMP_(map);
        return result__Bool_Error_ok(false);
    }

    /* At the 75% load cap no key is added */
    if (map->len >= (map->capacity - (map->capacity / 4u))) {
        return result__Bool_Error_err(ERR_CAPACITY_EXCEEDED);
    }

    HASHMAP_FN(put_)(map->slots, map->capacity, key, val, h, p.at, p.psl);
    /*@ ghost Put: ; */
    map->len++;
    /*@ assert kept: CANON_WP_STEP_(map->slots == \at(map->slots, Pre) && map->capacity == \at(map->capacity, Pre) &&
          HASHMAP_FN(kept_){Put, Here}(map->slots, map->capacity)); */
    HM_LIFETIME_RESTAMP_(map);
    return result__Bool_Error_ok(true);
}

/* ============================================================================
 * hashmap_get — lookup by key, returns Option<VAL>
 * ========================================================================= */

/*@ requires HASHMAP_FN(inv_read_)(map);
    requires \valid_read(key);
    assigns \nothing;
    ensures found: \forall hm_val_t v; HASHMAP_FN(maps_)(map, *key, v) <==> (\result.has_value && \result.value == v);
    ensures none:  !\result.has_value <==> HASHMAP_FN(lacks_)(map, *key); */
HASHMAP_LINKAGE HM_OPT_T_ HM_GET_(
    const HASHMAP_TYPE_NAME* map,
    const hm_key_t*          key
) {
    require_msg(map != NULL,        "hashmap_get: map cannot be NULL");
    require_msg(map->slots != NULL, "hashmap_get: map is uninitialized");
    require_msg(key != NULL,        "hashmap_get: key cannot be NULL");

    const hm_probe_ p = HASHMAP_FN(find_)(map, key, hm_normalize_hash(HASHMAP_HASH_FN(key, map->ctx)));
    if (!p.found) { return HM_OPT_NONE_(); }
    return HM_OPT_SOME_(map->slots[p.at].value);
}

/* ============================================================================
 * hashmap_contains_key
 * ========================================================================= */

/*@ requires HASHMAP_FN(inv_read_)(map);
    requires \valid_read(key);
    assigns \nothing;
    ensures \result <==> !HASHMAP_FN(lacks_)(map, *key); */
HASHMAP_LINKAGE bool HM_CONTAINS_KEY_(
    const HASHMAP_TYPE_NAME* map,
    const hm_key_t*          key
) {
    require_msg(map != NULL, "hashmap_contains_key: map cannot be NULL");
    require_msg(key != NULL, "hashmap_contains_key: key cannot be NULL");
    return HM_OPT_IS_SOME_(HM_GET_(map, key));
}

/* ============================================================================
 * hashmap_remove — remove by key, backward shift deletion
 * ========================================================================= */

/*@ requires map == \null || HASHMAP_FN(inv_)(map);
    requires key == \null || \valid_read(key);
    assigns map->len, map->slots[0 .. map->capacity - 1];
    behavior invalid:
      assumes map == \null || key == \null;
      ensures !\result.is_ok && \result.val.err == ERR_INVALID_ARG;
    behavior valid:
      assumes map != \null && key != \null;
      ensures HASHMAP_FN(inv_)(map);
      ensures taken:   \forall hm_val_t v; HASHMAP_FN(maps_){Pre}(map, \old(*key), v) <==> (\result.is_ok && \result.val.ok == v);
      ensures gone:    HASHMAP_FN(lacks_)(map, \old(*key));
      ensures rest:    \forall hm_key_t k, hm_val_t v; !HM_SAME_(\old(*key), k) ==> (HASHMAP_FN(maps_){Post}(map, k, v) <==> HASHMAP_FN(maps_){Pre}(map, k, v));
      ensures count:   map->len == \old(map->len) - (\result.is_ok ? 1 : 0);
      ensures missing: !\result.is_ok <==> HASHMAP_FN(lacks_){Pre}(map, \old(*key));
      ensures error:   !\result.is_ok ==> \result.val.err == ERR_NOT_FOUND;
    complete behaviors;
    disjoint behaviors; */
HASHMAP_LINKAGE HM_RES_T_ HM_REMOVE_(
    borrowed(HASHMAP_TYPE_NAME*) map,
    const hm_key_t*              key
) {
    if (!map) { return HM_RES_FN_(_err)(ERR_INVALID_ARG); }
    if (!key) { return HM_RES_FN_(_err)(ERR_INVALID_ARG); }
    require_msg(map->slots != NULL, "hashmap_remove: map is uninitialized");

    const hm_probe_ p = HASHMAP_FN(find_)(map, key, hm_normalize_hash(HASHMAP_HASH_FN(key, map->ctx)));
    if (!p.found) { return HM_RES_FN_(_err)(ERR_NOT_FOUND); }

    const hm_val_t old_value = map->slots[p.at].value;
    HASHMAP_FN(take_)(map->slots, map->capacity, p.at);
    /*@ ghost Taken: ; */
    map->len--;
    /*@ assert kept: CANON_WP_STEP_(map->slots == \at(map->slots, Pre) && map->capacity == \at(map->capacity, Pre) &&
          HASHMAP_FN(kept_){Taken, Here}(map->slots, map->capacity)); */
    HM_LIFETIME_RESTAMP_(map);
    return HM_RES_FN_(_ok)(old_value);
}

/* ============================================================================
 * hashmap_iter_next
 * ========================================================================= */

/*@ requires HASHMAP_FN(inv_read_)(map);
    requires \valid(iter);
    requires key_out == \null || \valid(key_out);
    requires val_out == \null || \valid(val_out);
    requires \separated(iter, key_out, val_out);
    requires \separated(map, iter) &&
             (key_out == \null || \separated(map, key_out)) &&
             (val_out == \null || \separated(map, val_out));
    requires apart: \separated(iter, map->slots + (0 .. map->capacity - 1)) &&
             (key_out == \null || \separated(key_out, map->slots + (0 .. map->capacity - 1))) &&
             (val_out == \null || \separated(val_out, map->slots + (0 .. map->capacity - 1)));
    assigns *iter, *key_out, *val_out;
    ensures next: \result ==> \old(*iter) < *iter && map->slots[*iter - 1].occupied &&
             \forall integer j; \old(*iter) <= j < *iter - 1 ==> !map->slots[j].occupied;
    ensures last: !\result ==> \forall integer j; \old(*iter) <= j < map->capacity ==> !map->slots[j].occupied;
    ensures \result ==> *iter <= map->capacity &&
            (key_out != \null ==> *key_out == &map->slots[*iter - 1].key) &&
            (val_out != \null ==> *val_out == &map->slots[*iter - 1].value);
    ensures !\result ==> *iter == \max(\old(*iter), map->capacity); */
HASHMAP_LINKAGE bool HM_ITER_NEXT_(
    const HASHMAP_TYPE_NAME* map,
    usize*                   iter,
    const hm_key_t**         key_out,
    const hm_val_t**         val_out
) {
    require_msg(map != NULL,        "hashmap_iter_next: map cannot be NULL");
    require_msg(map->slots != NULL, "hashmap_iter_next: map is uninitialized");
    require_msg(iter != NULL,       "hashmap_iter_next: iter cannot be NULL");

    /*@ loop invariant \at(*iter, Pre) <= *iter;
    loop invariant *iter <= map->capacity || *iter == \at(*iter, Pre);
    loop invariant passed: \forall integer j; \at(*iter, Pre) <= j < *iter ==> !map->slots[j].occupied;
    loop assigns *iter;
    loop variant map->capacity - *iter; */
    while (*iter < map->capacity) {
        const HASHMAP_SLOT_NAME* slot = &map->slots[*iter];
        (*iter)++;

        if (slot->occupied) {
            if (key_out) { *key_out = &slot->key; }
            if (val_out) { *val_out = &slot->value; }
            return true;
        }
    }

    return false;
}

/* ============================================================================
 * Clean up internal macros
 * ========================================================================= */
#undef hm_key_t
#undef hm_val_t
#undef HM_HASH_OF_
#undef HM_SAME_
#undef HM_LIFETIME_FIELD_
