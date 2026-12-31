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

#ifndef CANON_DATA_DEQUE_IMPL_H
#define CANON_DATA_DEQUE_IMPL_H

#include "core/primitives/types.h"
#include "core/primitives/sizes.h"       /* CANON_DEQUE_MAX_CAPACITY fallback: CANON_VEC_MAX_CAPACITY */
#include "core/primitives/contract.h"    /* require_msg, ensure_msg */
#include "core/ownership.h"              /* borrowed() */
#include "semantics/result/result.h"     /* CANON_RESULT */
#include "semantics/error.h"             /* Error, ERR_* */

#ifdef CANON_LIFETIME_DEBUG
    #include <stdint.h>                       /* uintptr_t */
    #include "core/primitives/lifetime.h"     /* region_id_t, lifetime_t */
#endif

/**
 * @file deque_impl.h
 * @brief Pure implementation logic macros for the Canon-C deque module
 *
 * Contains all function body macros. No naming decisions are made here —
 * every identifier is received as a parameter from deque_defn.h.
 *
 * Core ideas:
 * ────────────────────────────────────────────────────────────────────────────
 * - Zero naming assumptions — all identifiers are parameters
 * - Ring buffer arithmetic uses usize throughout — no raw size_t
 * - Preconditions use require_msg(), debug invariants use ensure_msg()
 * - CANON_DEQUE_MAX_CAPACITY enforced at init time
 * - Option variants provided for pop and peek alongside Result/bool variants
 * - Three-tier push API: Result (full diagnostics), try (bool), unchecked (void)
 * - All pointer parameters annotated with borrowed() per ownership.h conventions
 *
 * Ring buffer invariant:
 * ────────────────────────────────────────────────────────────────────────────
 * - head = index of front element (where pop_front reads)
 * - tail = index where next push_back writes
 * - size = current element count (0 <= size <= capacity)
 * - full when size == capacity
 * - empty when size == 0
 * - all indices are modulo capacity
 *
 * Lifetime tracking (define CANON_LIFETIME_DEBUG before including):
 * ────────────────────────────────────────────────────────────────────────────
 *   - Embeds a lifetime_t lt field (id + open) on each generated deque type.
 *   - init and empty open a fresh lifetime, with an ID that no owner has
 *     had (core/primitives/lifetime.h). An address would not do: empty()
 *     returns by value — the local's stack slot is reused across calls, and
 *     two deques would have one ID.
 *   - Deque has NO destructor. The buffer is caller-owned and the struct
 *     is caller-allocated; the deque module has no hook to call "close" on.
 *     Consequently, the substrate cannot catch use-of-deque-after-the-
 *     struct-goes-out-of-scope. Callers must ensure all borrows die before
 *     the deque does — the same discipline required of any caller-owned
 *     storage in Canon-C.
 *   - swap exchanges the entire struct (including lt) between two deques.
 *     A borrow that captured a's old id will read a's new id (= b's old id)
 *     and mismatch — invalidation by struct-copy, no extra restamp call.
 *   - Deque has FIXED CAPACITY — it never relocates its buffer. Every
 *     in-place mutation (push_front/back, pop_front/back, clear) does NOT
 *     touch lt — the buffer address is unchanged and existing borrows
 *     remain valid. The substrate does not catch use-of-removed-element;
 *     that bug class is out of scope (matches vec/dynvec contract).
 *   Zero cost in release builds — struct layout is identical without the flag.
 *
 * Do NOT include this file directly. Use:
 * - data/deque/deque_defn.h  — to instantiate a typed deque
 * - data/deque/deque.h       — for the full user-facing API
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * deque_impl.h may only include from core/ and semantics/.
 * No data/ headers may be included here.
 *
 * Thread-safety:
 * ────────────────────────────────────────────────────────────────────────────
 * All generated functions are thread-safe per instance.
 * Concurrent access to the same deque instance requires external locking.
 *
 * @sa deque_mangle.h, deque_defn.h, deque_decl.h, deque.h
 * @sa core/primitives/lifetime.h — canonical home of region_id_t and lifetime_t
 */

/* ════════════════════════════════════════════════════════════════════════════
   CANON_DEQUE_MAX_CAPACITY — practical limit
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Maximum capacity for any deque instance
 *
 * Reuses CANON_VEC_MAX_CAPACITY from sizes.h (both are 1GB by default).
 * Override by defining CANON_DEQUE_MAX_CAPACITY before including this file.
 *
 * Must be defined before any IMPL_DEQUE_INIT expansion.
 */
#ifndef CANON_DEQUE_MAX_CAPACITY
    #define CANON_DEQUE_MAX_CAPACITY CANON_VEC_MAX_CAPACITY
#endif

/* ════════════════════════════════════════════════════════════════════════════
   result__Bool_Error instantiation
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Instantiate result__Bool_Error exactly once across all translation units
 *
 * push_front, push_back, pop_front, pop_back all return result__Bool_Error.
 * Guard prevents duplicate definition if multiple deque types are instantiated,
 * or if both vec and deque are instantiated in the same translation unit.
 *
 * Note: CANON_RESULT(_Bool, Error) token-pastes to result__Bool_Error in every
 * standard (_Bool is pasted as written; VERIFY-044). The generated type name is result__Bool_Error,
 * not result_bool_Error. All push/pop signatures and call sites use the correct
 * generated name.
 *
 * Must be defined before any IMPL_DEQUE_PUSH_* or POP_* expansion.
 */
#ifndef CANON_RESULT_BOOL_ERROR_DEFINED
    #define CANON_RESULT_BOOL_ERROR_DEFINED
    /* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
    CANON_RESULT(_Bool, Error)
#endif

/* ════════════════════════════════════════════════════════════════════════════
   Internal: lifetime macros for the field and the open body
   ════════════════════════════════════════════════════════════════════════════
   These are defined ONCE here (outside IMPL_DEQUE_STRUCT) so the same field
   declaration and helper body expand identically into every instantiation.

   Deque has no close body — it has no destructor (no free function). Only
   an open body is needed (for init and empty). Swap invalidation is handled
   by struct copy of the entire deque, including the embedded lt field.

   In release builds (CANON_LIFETIME_DEBUG undefined):
     - DEQUE_LIFETIME_FIELD_ expands to nothing — no lt field on the struct
     - DEQUE_LIFETIME_OPEN_BODY_ expands to nothing — helper becomes a no-op
       (the trailing `(void)v;` in the helper absorbs the unused-parameter
       warning)
   ════════════════════════════════════════════════════════════════════════════ */

#ifdef CANON_LIFETIME_DEBUG
    #define DEQUE_LIFETIME_FIELD_                                       \
        lifetime_t lt; /**< [debug] Lifetime token: id + open */

    /* The ids: from lifetime.h's generator, by this named call.
     *
     * Same rationale as vec: empty() returns by value, so &local-variable
     * collides across consecutive calls when the compiler reuses the stack
     * slot. The generator counts its draws, one counter in each TU, and an
     * id holds the count and which counter it is of, so none comes twice
     * (OWN-004).
     *
     * No thread-safety guarantee on concurrent construction — same as every
     * other Canon-C container. Callers must externally synchronize.
     *
     * REGION_ID_STATIC (0) is reserved, and the generator never gives it
     * (VERIFY-021 proves so, at its level 4).
     */
    /* Delegates to the single shared generator in
     * core/primitives/lifetime.h — see docs/thread-safety.md for the
     * concurrency contract on token generation. */
    static inline region_id_t deque_lifetime_next_id_(void) {
        return canon_lifetime_next_id_();
    }

    #define DEQUE_LIFETIME_OPEN_BODY_(dp)                               \
        do {                                                            \
            (dp)->lt.id   = deque_lifetime_next_id_();                  \
            (dp)->lt.open = true;                                       \
        } while (0);
#else
    #define DEQUE_LIFETIME_FIELD_            /* empty */
    #define DEQUE_LIFETIME_OPEN_BODY_(dp)    /* empty */
#endif

/* ════════════════════════════════════════════════════════════════════════════
   IMPL_DEQUE_STRUCT — struct typedef for the deque
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Generates the struct typedef for a typed deque
 *
 * Ring buffer layout:
 * - buffer[head] is the front element
 * - buffer[(tail-1+capacity)%capacity] is the back element
 * - Elements wrap around via modulo arithmetic
 *
 * Also generates a per-instantiation static inline lifetime-open helper
 * (named via fn_lt_open). The helper wraps DEQUE_LIFETIME_OPEN_BODY_ and
 * absorbs the (void)d unused-parameter warning suppression so that release
 * builds (where the body is empty) compile cleanly.
 *
 * The lifetime helper name is passed in as a parameter rather than formed
 * via token-pasting inside the macro, because DequeType is itself the
 * expansion of MANGLE_DEQUE_TYPE(type) — and C99 does not re-scan macro
 * arguments before they participate in ##. Threading the name through is
 * the same pattern every other IMPL_DEQUE_* macro uses.
 *
 * @param DequeType    Mangled deque type name
 * @param DequeTag     Mangled deque struct tag
 * @param fn_lt_open   Mangled name of the lifetime-open helper
 * @param type         Element type
 *
 * Performance:
 * - Time:  O(1) — compile-time only
 * - Space: sizeof(DequeType) = sizeof(type*) + 4*sizeof(usize)
 *                              [+ sizeof(lifetime_t) under CANON_LIFETIME_DEBUG]
 *          Total memory: sizeof(DequeType) + capacity*sizeof(type)
 */
/* NOLINTBEGIN(bugprone-macro-parentheses): MISRA-DEV-012 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_DEQUE_STRUCT(DequeType, DequeTag, fn_lt_open, type) \
typedef struct DequeTag { \
    type* buffer;   /**< Caller-owned element buffer (must remain valid for lifetime) */ \
    usize capacity; /**< Fixed maximum number of elements (never changes after init) */ \
    usize head;     /**< Index of front element (pop_front reads here) */ \
    usize tail;     /**< Index where next push_back writes */ \
    usize size;     /**< Current element count (0 <= size <= capacity) */ \
    DEQUE_LIFETIME_FIELD_ \
} DequeType; \
\
/* ════════════════════════════════════════════════════════════════════════════ \
   Internal: lifetime helper (per-instantiation, compiled away in release) \
   ════════════════════════════════════════════════════════════════════════════ \
   - (fn_lt_open): sets id (via TU-local counter) and marks open. \
                 Used by init and empty. No close helper — deque has no \
                 destructor. \
   ════════════════════════════════════════════════════════════════════════════ */ \
\
/*@ assigns \nothing; */                                                         \
static inline void fn_lt_open(DequeType* d) { \
    DEQUE_LIFETIME_OPEN_BODY_(d) \
    (void)d; \
}
/* NOLINTEND(bugprone-macro-parentheses) */

/* ════════════════════════════════════════════════════════════════════════════
   Constructor
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Initializes a deque using a caller-owned buffer
 *
 * Generated function signature:
 * ```c
 * void fn(borrowed(DequeType*) d, borrowed(type*) buffer, usize capacity);
 * ```
 *
 * @pre d != NULL
 * @pre buffer != NULL
 * @pre capacity > 0
 * @pre capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(type)
 * @pre *d does not lie in the buffer
 *
 * @post d->buffer == buffer
 * @post d->capacity == capacity
 * @post d->head == 0, d->tail == 0, d->size == 0
 *
 * @note Capacity is fixed forever — no growth possible.
 * @note require_msg() panics on precondition violation — never returns on failure.
 *
 * Lifetime (CANON_LIFETIME_DEBUG): opens a fresh lifetime token, with an ID
 * that no owner has had (core/primitives/lifetime.h). Borrows constructed
 * against this deque carry this ID.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1) — no allocation, wraps caller-provided buffer
 */
#define IMPL_DEQUE_INIT(linkage, DequeType, fn, fn_lt_open, type) \
/*@ requires \valid(d);                                                          \
    requires buffer != \null;                                                    \
    requires capacity > 0;                                                       \
    requires capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*buffer);             \
    requires \valid(buffer + (0 .. capacity - 1));                               \
    requires \separated(d, buffer + (0 .. capacity - 1));                        \
    assigns *d;                                                                  \
    ensures d->buffer == buffer;                                                 \
    ensures d->capacity == capacity;                                             \
    ensures d->head == 0;                                                        \
    ensures d->tail == 0;                                                        \
    ensures d->size == 0;                                                        \
    ensures ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1)))); \
    ensures (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity); */ \
linkage void fn(borrowed(DequeType*) d, borrowed(type*) buffer, usize capacity) { \
    require_msg(d != NULL,      CANON_QUOTE_(fn) ": d cannot be NULL"); \
    require_msg(buffer != NULL, CANON_QUOTE_(fn) ": buffer cannot be NULL"); \
    require_msg(capacity > 0,   CANON_QUOTE_(fn) ": capacity must be > 0"); \
    require_msg(capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(type), \
        CANON_QUOTE_(fn) ": capacity exceeds CANON_DEQUE_MAX_CAPACITY"); \
    d->buffer   = buffer; \
    d->capacity = capacity; \
    d->head     = 0; \
    d->tail     = 0; \
    d->size     = 0; \
    fn_lt_open(d); \
}

/**
 * @brief Returns an empty zero-initialized deque (no buffer)
 *
 * Generated function signature:
 * ```c
 * DequeType fn(void);
 * ```
 *
 * @post result.buffer == NULL, result.capacity == 0, result.size == 0
 *
 * Lifetime (CANON_LIFETIME_DEBUG): opens a fresh lifetime token, same as init.
 * Even though the deque has no buffer, opening the token keeps the struct
 * semantically usable — a subsequent caller can swap it with a populated
 * deque without tripping lifetime checks on the swap partner.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_DEQUE_EMPTY(linkage, DequeType, fn, fn_lt_open) \
/*@ assigns \nothing;                                                            \
    ensures \result.buffer == \null;                                             \
    ensures \result.capacity == 0;                                               \
    ensures \result.head == 0;                                                   \
    ensures \result.tail == 0;                                                   \
    ensures \result.size == 0; */                                                \
linkage DequeType fn(void) { \
    DequeType d; \
    d.buffer   = NULL; \
    d.capacity = 0; \
    d.head     = 0; \
    d.tail     = 0; \
    d.size     = 0; \
    fn_lt_open(&d); \
    return d; \
}

/* ════════════════════════════════════════════════════════════════════════════
   Query functions
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Returns current number of elements
 *
 * Generated function signature:
 * ```c
 * usize fn(borrowed(const DequeType*) d);
 * ```
 *
 * @post Returns 0 if d == NULL
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_DEQUE_LEN(linkage, DequeType, fn) \
/*@ requires d == \null || (\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)); \
    assigns \nothing;                                                            \
    ensures d == \null ==> \result == 0;                                         \
    ensures d != \null ==> \result == d->size; */                                \
linkage usize fn(borrowed(const DequeType*) d) { \
    return d ? d->size : 0; \
}

/**
 * @brief Returns fixed maximum capacity
 *
 * Generated function signature:
 * ```c
 * usize fn(borrowed(const DequeType*) d);
 * ```
 *
 * @post Returns 0 if d == NULL
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_DEQUE_CAPACITY(linkage, DequeType, fn) \
/*@ requires d == \null || (\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)); \
    assigns \nothing;                                                            \
    ensures d == \null ==> \result == 0;                                         \
    ensures d != \null ==> \result == d->capacity; */                            \
linkage usize fn(borrowed(const DequeType*) d) { \
    return d ? d->capacity : 0; \
}

/**
 * @brief Returns number of free slots remaining (capacity - size)
 *
 * Generated function signature:
 * ```c
 * usize fn(borrowed(const DequeType*) d);
 * ```
 *
 * @post Returns 0 if d == NULL
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_DEQUE_REMAINING(linkage, DequeType, fn) \
/*@ requires d == \null || (\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)); \
    assigns \nothing;                                                            \
    ensures d == \null ==> \result == 0;                                         \
    ensures d != \null ==> \result == d->capacity - d->size;                     \
    ensures \result <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer); */         \
linkage usize fn(borrowed(const DequeType*) d) { \
    return d ? (d->capacity - d->size) : 0; \
}

/**
 * @brief Returns true if the deque has no elements (size == 0)
 *
 * Generated function signature:
 * ```c
 * bool fn(borrowed(const DequeType*) d);
 * ```
 *
 * @post Returns true if d == NULL
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_DEQUE_IS_EMPTY(linkage, DequeType, fn) \
/*@ requires d == \null || (\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)); \
    assigns \nothing;                                                            \
    ensures \result <==> (d == \null || d->size == 0); */                        \
linkage bool fn(borrowed(const DequeType*) d) { \
    return !d || d->size == 0; \
}

/**
 * @brief Returns true if the deque is at capacity (size == capacity)
 *
 * Generated function signature:
 * ```c
 * bool fn(borrowed(const DequeType*) d);
 * ```
 *
 * @post Returns true if d == NULL
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_DEQUE_IS_FULL(linkage, DequeType, fn) \
/*@ requires d == \null || (\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)); \
    assigns \nothing;                                                            \
    ensures \result <==> (d == \null || d->size >= d->capacity); */              \
linkage bool fn(borrowed(const DequeType*) d) { \
    return !d || d->size >= d->capacity; \
}

/* ════════════════════════════════════════════════════════════════════════════
   Push operations — Result tier (full diagnostics)
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Inserts element at the front of the deque, returns Result
 *
 * Generated function signature:
 * ```c
 * result__Bool_Error fn(borrowed(DequeType*) d, type item);
 * ```
 *
 * @post Returns Err(ERR_INVALID_ARG)       if d == NULL or d->buffer == NULL
 * @post Returns Err(ERR_CAPACITY_EXCEEDED) if d->size >= d->capacity
 * @post On Ok: item is at buffer[new_head], d->size incremented by 1
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT touch lt. Fixed capacity means
 * no buffer relocation; existing borrows remain valid.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1) — no allocation
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_DEQUE_PUSH_FRONT(linkage, DequeType, fn, type) \
/*@ requires d == \null || (((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1))) && \separated(d, d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity)); \
                                                                                 \
    behavior unusable:                                                           \
    assumes d == \null || d->buffer == \null;                                    \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false;                                             \
    ensures \result.val.err == ERR_INVALID_ARG;                                  \
    ensures unchanged: d != \null ==> d->head == \old(d->head);                  \
    ensures unchanged: d != \null ==> d->size == \old(d->size);                  \
    ensures unchanged: d != \null ==> \forall integer k; 0 <= k < d->capacity    \
        ==> d->buffer[k] == \old(d->buffer[k]);                                  \
                                                                                 \
    behavior full:                                                               \
    assumes d != \null && d->buffer != \null && d->size >= d->capacity;          \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false;                                             \
    ensures \result.val.err == ERR_CAPACITY_EXCEEDED;                            \
    ensures unchanged: d != \null ==> d->head == \old(d->head);                  \
    ensures unchanged: d != \null ==> d->size == \old(d->size);                  \
    ensures unchanged: d != \null ==> \forall integer k; 0 <= k < d->capacity    \
        ==> d->buffer[k] == \old(d->buffer[k]);                                  \
                                                                                 \
    behavior ok:                                                                 \
    assumes d != \null && d->buffer != \null && d->size < d->capacity;           \
    assigns d->head, d->size, d->buffer[0 .. d->capacity - 1];                   \
    ensures \result.is_ok == \true;                                              \
    ensures d->head == (\old(d->head) == 0 ? d->capacity - 1                     \
    : \old(d->head) - 1);                                                        \
    ensures d->buffer[d->head] == item;                                          \
    ensures d->size == \old(d->size) + 1;                                        \
    ensures d->tail == \old(d->tail);                                            \
    ensures d->capacity == \old(d->capacity);                                    \
    ensures ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1)))); \
    ensures (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity);  \
    ensures kept: \forall integer k; 0 <= k < d->capacity && k != d->head        \
        ==> d->buffer[k] == \old(d->buffer[k]);                                  \
                                                                                 \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage result__Bool_Error fn(borrowed(DequeType*) d, type item) { \
    if (!d || !d->buffer) { return result__Bool_Error_err(ERR_INVALID_ARG); } \
    if (d->size >= d->capacity) { return result__Bool_Error_err(ERR_CAPACITY_EXCEEDED); } \
    d->head = (d->head == 0) ? d->capacity - 1 : d->head - 1; \
    d->buffer[d->head] = item; \
    d->size++; \
    return result__Bool_Error_ok(true); \
}

/**
 * @brief Inserts element at the back of the deque, returns Result
 *
 * Generated function signature:
 * ```c
 * result__Bool_Error fn(borrowed(DequeType*) d, type item);
 * ```
 *
 * @post Returns Err(ERR_INVALID_ARG)       if d == NULL or d->buffer == NULL
 * @post Returns Err(ERR_CAPACITY_EXCEEDED) if d->size >= d->capacity
 * @post On Ok: item written at buffer[old_tail], tail advanced, size incremented
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT touch lt. In-place mutation only.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1) — no allocation
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_DEQUE_PUSH_BACK(linkage, DequeType, fn, type) \
/*@ requires d == \null || (((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1))) && \separated(d, d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity)); \
                                                                                 \
    behavior unusable:                                                           \
    assumes d == \null || d->buffer == \null;                                    \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false;                                             \
    ensures \result.val.err == ERR_INVALID_ARG;                                  \
    ensures unchanged: d != \null ==> d->tail == \old(d->tail);                  \
    ensures unchanged: d != \null ==> d->size == \old(d->size);                  \
    ensures unchanged: d != \null ==> \forall integer k; 0 <= k < d->capacity    \
        ==> d->buffer[k] == \old(d->buffer[k]);                                  \
                                                                                 \
    behavior full:                                                               \
    assumes d != \null && d->buffer != \null && d->size >= d->capacity;          \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false;                                             \
    ensures \result.val.err == ERR_CAPACITY_EXCEEDED;                            \
    ensures unchanged: d != \null ==> d->tail == \old(d->tail);                  \
    ensures unchanged: d != \null ==> d->size == \old(d->size);                  \
    ensures unchanged: d != \null ==> \forall integer k; 0 <= k < d->capacity    \
        ==> d->buffer[k] == \old(d->buffer[k]);                                  \
                                                                                 \
    behavior ok:                                                                 \
    assumes d != \null && d->buffer != \null && d->size < d->capacity;           \
    assigns d->tail, d->size, d->buffer[0 .. d->capacity - 1];                   \
    ensures \result.is_ok == \true;                                              \
    ensures d->buffer[\old(d->tail)] == item;                                    \
    ensures d->tail == (\old(d->tail) + 1) % d->capacity;                        \
    ensures d->size == \old(d->size) + 1;                                        \
    ensures d->head == \old(d->head);                                            \
    ensures d->capacity == \old(d->capacity);                                    \
    ensures ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1)))); \
    ensures (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity);  \
    ensures kept: \forall integer k; 0 <= k < d->capacity && k != \old(d->tail)  \
        ==> d->buffer[k] == \old(d->buffer[k]);                                  \
                                                                                 \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage result__Bool_Error fn(borrowed(DequeType*) d, type item) { \
    if (!d || !d->buffer) { return result__Bool_Error_err(ERR_INVALID_ARG); } \
    if (d->size >= d->capacity) { return result__Bool_Error_err(ERR_CAPACITY_EXCEEDED); } \
    d->buffer[d->tail] = item; \
    d->tail = (d->tail + 1) % d->capacity; \
    d->size++; \
    return result__Bool_Error_ok(true); \
}

/* ════════════════════════════════════════════════════════════════════════════
   Push operations — try tier (bool, no Result overhead)
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Inserts element at the front, returns bool (no Result overhead)
 *
 * Generated function signature:
 * ```c
 * bool fn(borrowed(DequeType*) d, type item);
 * ```
 *
 * @post Returns false if d == NULL, d->buffer == NULL, or d is full
 * @post On true: item is at buffer[new_head], d->size incremented by 1
 *
 * @remark O(1) time, O(1) space — no allocation, no Result construction
 * @remark Preferred over push_front in hot paths where only pass/fail matters
 *
 * @sa IMPL_DEQUE_PUSH_FRONT — Result variant with specific error codes
 * @sa IMPL_DEQUE_PUSH_FRONT_UNCHECKED — unchecked variant for maximum throughput
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_DEQUE_TRY_PUSH_FRONT(linkage, DequeType, fn, type) \
/*@ requires d == \null || (((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1))) && \separated(d, d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity)); \
                                                                                 \
    behavior rejected:                                                           \
    assumes d == \null || d->buffer == \null || d->size >= d->capacity;          \
    assigns \nothing;                                                            \
    ensures \result == \false;                                                   \
    ensures unchanged: d != \null ==> d->head == \old(d->head);                  \
    ensures unchanged: d != \null ==> d->size == \old(d->size);                  \
    ensures unchanged: d != \null ==> \forall integer k; 0 <= k < d->capacity    \
        ==> d->buffer[k] == \old(d->buffer[k]);                                  \
                                                                                 \
    behavior ok:                                                                 \
    assumes d != \null && d->buffer != \null && d->size < d->capacity;           \
    assigns d->head, d->size, d->buffer[0 .. d->capacity - 1];                   \
    ensures \result == \true;                                                    \
    ensures d->head == (\old(d->head) == 0 ? d->capacity - 1                     \
    : \old(d->head) - 1);                                                        \
    ensures d->buffer[d->head] == item;                                          \
    ensures d->size == \old(d->size) + 1;                                        \
    ensures ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1)))); \
    ensures (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity);  \
    ensures kept: \forall integer k; 0 <= k < d->capacity && k != d->head        \
        ==> d->buffer[k] == \old(d->buffer[k]);                                  \
                                                                                 \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage bool fn(borrowed(DequeType*) d, type item) { \
    if (!d || !d->buffer || d->size >= d->capacity) { return false; } \
    d->head = (d->head == 0) ? d->capacity - 1 : d->head - 1; \
    d->buffer[d->head] = item; \
    d->size++; \
    return true; \
}

/**
 * @brief Inserts element at the back, returns bool (no Result overhead)
 *
 * Generated function signature:
 * ```c
 * bool fn(borrowed(DequeType*) d, type item);
 * ```
 *
 * @post Returns false if d == NULL, d->buffer == NULL, or d is full
 * @post On true: item written at buffer[old_tail], tail advanced, size incremented
 *
 * @remark O(1) time, O(1) space — no allocation, no Result construction
 * @remark Preferred over push_back in hot paths where only pass/fail matters
 *
 * @sa IMPL_DEQUE_PUSH_BACK — Result variant with specific error codes
 * @sa IMPL_DEQUE_PUSH_BACK_UNCHECKED — unchecked variant for maximum throughput
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_DEQUE_TRY_PUSH_BACK(linkage, DequeType, fn, type) \
/*@ requires d == \null || (((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1))) && \separated(d, d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity)); \
                                                                                 \
    behavior rejected:                                                           \
    assumes d == \null || d->buffer == \null || d->size >= d->capacity;          \
    assigns \nothing;                                                            \
    ensures \result == \false;                                                   \
    ensures unchanged: d != \null ==> d->tail == \old(d->tail);                  \
    ensures unchanged: d != \null ==> d->size == \old(d->size);                  \
    ensures unchanged: d != \null ==> \forall integer k; 0 <= k < d->capacity    \
        ==> d->buffer[k] == \old(d->buffer[k]);                                  \
                                                                                 \
    behavior ok:                                                                 \
    assumes d != \null && d->buffer != \null && d->size < d->capacity;           \
    assigns d->tail, d->size, d->buffer[0 .. d->capacity - 1];                   \
    ensures \result == \true;                                                    \
    ensures d->buffer[\old(d->tail)] == item;                                    \
    ensures d->tail == (\old(d->tail) + 1) % d->capacity;                        \
    ensures d->size == \old(d->size) + 1;                                        \
    ensures ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1)))); \
    ensures (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity);  \
    ensures kept: \forall integer k; 0 <= k < d->capacity && k != \old(d->tail)  \
        ==> d->buffer[k] == \old(d->buffer[k]);                                  \
                                                                                 \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage bool fn(borrowed(DequeType*) d, type item) { \
    if (!d || !d->buffer || d->size >= d->capacity) { return false; } \
    d->buffer[d->tail] = item; \
    d->tail = (d->tail + 1) % d->capacity; \
    d->size++; \
    return true; \
}

/* ════════════════════════════════════════════════════════════════════════════
   Push operations — unchecked tier (void, debug-only assertions)
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Inserts element at the front without any checking (fast path)
 *
 * Generated function signature:
 * ```c
 * void fn(borrowed(DequeType*) d, type item);
 * ```
 *
 * @pre d != NULL
 * @pre d->buffer != NULL
 * @pre d->size < d->capacity — caller must guarantee this
 *
 * @note Preconditions enforced by ensure_msg() in debug builds only.
 *       Undefined behavior in release builds if violated.
 *
 * @remark O(1) time, O(1) space — zero overhead in release builds
 * @remark Use in tight loops where you have already checked is_full
 *
 * @sa IMPL_DEQUE_PUSH_FRONT — Result variant with full diagnostics
 * @sa IMPL_DEQUE_TRY_PUSH_FRONT — bool variant with runtime checks
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_DEQUE_PUSH_FRONT_UNCHECKED(linkage, DequeType, fn, type) \
/*@ requires ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1))) && \separated(d, d->buffer + (0 .. d->capacity - 1))); \
    requires (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity); \
    requires d->buffer != \null;                                                 \
    requires d->size < d->capacity;                                              \
    assigns d->head, d->size, d->buffer[0 .. d->capacity - 1];                   \
    ensures d->head == (\old(d->head) == 0 ? d->capacity - 1                     \
    : \old(d->head) - 1);                                                        \
    ensures d->buffer[d->head] == item;                                          \
    ensures d->size == \old(d->size) + 1;                                        \
    ensures kept: \forall integer k; 0 <= k < d->capacity && k != d->head        \
        ==> d->buffer[k] == \old(d->buffer[k]);                                  \
    ensures d->tail == \old(d->tail);                                            \
    ensures ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1)))); \
    ensures (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity); */ \
linkage void fn(borrowed(DequeType*) d, type item) { \
    ensure_msg(d != NULL,              CANON_QUOTE_(fn) ": d cannot be NULL"); \
    ensure_msg(d->buffer != NULL,      CANON_QUOTE_(fn) ": d->buffer cannot be NULL"); \
    ensure_msg(d->size < d->capacity,  CANON_QUOTE_(fn) ": deque is full"); \
    d->head = (d->head == 0) ? d->capacity - 1 : d->head - 1; \
    d->buffer[d->head] = item; \
    d->size++; \
}

/**
 * @brief Inserts element at the back without any checking (fast path)
 *
 * Generated function signature:
 * ```c
 * void fn(borrowed(DequeType*) d, type item);
 * ```
 *
 * @pre d != NULL
 * @pre d->buffer != NULL
 * @pre d->size < d->capacity — caller must guarantee this
 *
 * @note Preconditions enforced by ensure_msg() in debug builds only.
 *       Undefined behavior in release builds if violated.
 *
 * @remark O(1) time, O(1) space — zero overhead in release builds
 * @remark Use in tight loops where you have already checked is_full
 *
 * @sa IMPL_DEQUE_PUSH_BACK — Result variant with full diagnostics
 * @sa IMPL_DEQUE_TRY_PUSH_BACK — bool variant with runtime checks
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_DEQUE_PUSH_BACK_UNCHECKED(linkage, DequeType, fn, type) \
/*@ requires ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1))) && \separated(d, d->buffer + (0 .. d->capacity - 1))); \
    requires (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity); \
    requires d->buffer != \null;                                                 \
    requires d->size < d->capacity;                                              \
    assigns d->tail, d->size, d->buffer[0 .. d->capacity - 1];                   \
    ensures d->buffer[\old(d->tail)] == item;                                    \
    ensures d->tail == (\old(d->tail) + 1) % d->capacity;                        \
    ensures d->size == \old(d->size) + 1;                                        \
    ensures kept: \forall integer k; 0 <= k < d->capacity && k != \old(d->tail)  \
        ==> d->buffer[k] == \old(d->buffer[k]);                                  \
    ensures d->head == \old(d->head);                                            \
    ensures ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1)))); \
    ensures (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity); */ \
linkage void fn(borrowed(DequeType*) d, type item) { \
    ensure_msg(d != NULL,              CANON_QUOTE_(fn) ": d cannot be NULL"); \
    ensure_msg(d->buffer != NULL,      CANON_QUOTE_(fn) ": d->buffer cannot be NULL"); \
    ensure_msg(d->size < d->capacity,  CANON_QUOTE_(fn) ": deque is full"); \
    d->buffer[d->tail] = item; \
    d->tail = (d->tail + 1) % d->capacity; \
    d->size++; \
}

/* ════════════════════════════════════════════════════════════════════════════
   Pop operations
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Removes and returns the front element via Result
 *
 * Generated function signature:
 * ```c
 * result__Bool_Error fn(borrowed(DequeType*) d, borrowed(type*) out);
 * ```
 *
 * @pre out, if non-NULL, does not point into d's buffer: the copy would
 *      write a live element (VERIFY-051, as vec's G1). The contract requires
 *      it since VERIFY-413.
 *
 * @post Returns Err(ERR_INVALID_ARG)   if d == NULL, out == NULL, or d->buffer == NULL
 * @post Returns Err(ERR_EMPTY)         if d->size == 0
 * @post On Ok: *out holds removed element, head advanced, size decremented
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT touch lt. In-place mutation only.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_DEQUE_POP_FRONT(linkage, DequeType, fn, type) \
/*@ requires d == \null || (((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1))) && \separated(d, d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity)); \
    requires out == \null || \valid(out);                                        \
    requires d == \null || out == \null || (\separated(d, out)                   \
        && \separated(out, d->buffer + (0 .. d->capacity - 1)));                 \
    assigns *out, d->head, d->size;                                              \
                                                                                 \
    behavior unusable:                                                           \
    assumes d == \null || out == \null || d->buffer == \null;                    \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false;                                             \
    ensures \result.val.err == ERR_INVALID_ARG;                                  \
    ensures unchanged: d != \null ==> d->head == \old(d->head);                  \
    ensures unchanged: d != \null ==> d->size == \old(d->size);                  \
    ensures unchanged: out != \null ==> *out == \old(*out);                      \
                                                                                 \
    behavior empty:                                                              \
    assumes d != \null && out != \null && d->buffer != \null                     \
    && d->size == 0;                                                             \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false;                                             \
    ensures \result.val.err == ERR_EMPTY;                                        \
    ensures unchanged: d != \null ==> d->head == \old(d->head);                  \
    ensures unchanged: d != \null ==> d->size == \old(d->size);                  \
    ensures unchanged: out != \null ==> *out == \old(*out);                      \
                                                                                 \
    behavior ok:                                                                 \
    assumes d != \null && out != \null && d->buffer != \null                     \
    && d->size > 0;                                                              \
    assigns *out, d->head, d->size;                                              \
    ensures \result.is_ok == \true;                                              \
    ensures *out == \old(d->buffer[d->head]);                                    \
    ensures d->head == (\old(d->head) + 1) % d->capacity;                        \
    ensures d->size == \old(d->size) - 1;                                        \
    ensures d->tail == \old(d->tail);                                            \
    ensures ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1)))); \
    ensures (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity);  \
                                                                                 \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage result__Bool_Error fn(borrowed(DequeType*) d, borrowed(type*) out) { \
    if (!d || !out || !d->buffer) { return result__Bool_Error_err(ERR_INVALID_ARG); } \
    if (d->size == 0) { return result__Bool_Error_err(ERR_EMPTY); }         \
    *out = d->buffer[d->head]; \
    d->head = (d->head + 1) % d->capacity; \
    d->size--; \
    return result__Bool_Error_ok(true); \
}

/**
 * @brief Removes and returns the back element via Result
 *
 * Generated function signature:
 * ```c
 * result__Bool_Error fn(borrowed(DequeType*) d, borrowed(type*) out);
 * ```
 *
 * @pre out, if non-NULL, does not point into d's buffer: the copy would
 *      write a live element (VERIFY-051, as vec's G1). The contract requires
 *      it since VERIFY-413.
 *
 * @post Returns Err(ERR_INVALID_ARG)   if d == NULL, out == NULL, or d->buffer == NULL
 * @post Returns Err(ERR_EMPTY)         if d->size == 0
 * @post On Ok: *out holds removed element, tail decremented, size decremented
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT touch lt. In-place mutation only.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_DEQUE_POP_BACK(linkage, DequeType, fn, type) \
/*@ requires d == \null || (((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1))) && \separated(d, d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity)); \
    requires out == \null || \valid(out);                                        \
    requires d == \null || out == \null || (\separated(d, out)                   \
        && \separated(out, d->buffer + (0 .. d->capacity - 1)));                 \
    assigns *out, d->tail, d->size;                                              \
                                                                                 \
    behavior unusable:                                                           \
    assumes d == \null || out == \null || d->buffer == \null;                    \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false;                                             \
    ensures \result.val.err == ERR_INVALID_ARG;                                  \
    ensures unchanged: d != \null ==> d->tail == \old(d->tail);                  \
    ensures unchanged: d != \null ==> d->size == \old(d->size);                  \
    ensures unchanged: out != \null ==> *out == \old(*out);                      \
                                                                                 \
    behavior empty:                                                              \
    assumes d != \null && out != \null && d->buffer != \null                     \
    && d->size == 0;                                                             \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false;                                             \
    ensures \result.val.err == ERR_EMPTY;                                        \
    ensures unchanged: d != \null ==> d->tail == \old(d->tail);                  \
    ensures unchanged: d != \null ==> d->size == \old(d->size);                  \
    ensures unchanged: out != \null ==> *out == \old(*out);                      \
                                                                                 \
    behavior ok:                                                                 \
    assumes d != \null && out != \null && d->buffer != \null                     \
    && d->size > 0;                                                              \
    assigns *out, d->tail, d->size;                                              \
    ensures \result.is_ok == \true;                                              \
    ensures d->tail == (\old(d->tail) == 0 ? d->capacity - 1                     \
    : \old(d->tail) - 1);                                                        \
    ensures *out == d->buffer[d->tail];                                          \
    ensures d->size == \old(d->size) - 1;                                        \
    ensures d->head == \old(d->head);                                            \
    ensures ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1)))); \
    ensures (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity);  \
                                                                                 \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage result__Bool_Error fn(borrowed(DequeType*) d, borrowed(type*) out) { \
    if (!d || !out || !d->buffer) { return result__Bool_Error_err(ERR_INVALID_ARG); } \
    if (d->size == 0) { return result__Bool_Error_err(ERR_EMPTY); }         \
    d->tail = (d->tail == 0) ? d->capacity - 1 : d->tail - 1; \
    *out = d->buffer[d->tail]; \
    d->size--; \
    return result__Bool_Error_ok(true); \
}

/**
 * @brief Removes and returns the front element as Option<type>
 *
 * Generated function signature:
 * ```c
 * OptionType fn(borrowed(DequeType*) d);
 * ```
 *
 * @post Returns None if d == NULL, d->buffer == NULL, or d->size == 0
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_DEQUE_POP_FRONT_OPTION(linkage, DequeType, fn, fn_pop_front, OptionType, fn_some, fn_none, fn_result_is_ok, type) \
/*@ requires d == \null || (((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1))) && \separated(d, d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity)); \
                                                                                 \
    assigns d->head, d->size;                                                    \
                                                                                 \
    behavior none:                                                               \
    assumes d == \null || d->buffer == \null || d->size == 0;                    \
    ensures \result.has_value == \false;                                         \
    ensures unchanged: d != \null ==> d->head == \old(d->head);                  \
    ensures unchanged: d != \null ==> d->size == \old(d->size);                  \
                                                                                 \
    behavior some:                                                               \
    assumes d != \null && d->buffer != \null && d->size > 0;                     \
    assigns d->head, d->size;                                                    \
    ensures \result.has_value == \true;                                          \
    ensures \result.value == \old(d->buffer[d->head]);                           \
    ensures d->size == \old(d->size) - 1;                                        \
    ensures ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1)))); \
    ensures (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity);  \
                                                                                 \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage OptionType fn(borrowed(DequeType*) d) { \
    type out = CANON_ZERO_INIT_; \
    if ((fn_result_is_ok)((fn_pop_front)(d, &out))) { \
        return (fn_some)(out); } \
    return (fn_none)(); \
}

/**
 * @brief Removes and returns the back element as Option<type>
 *
 * Generated function signature:
 * ```c
 * OptionType fn(borrowed(DequeType*) d);
 * ```
 *
 * @post Returns None if d == NULL, d->buffer == NULL, or d->size == 0
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_DEQUE_POP_BACK_OPTION(linkage, DequeType, fn, fn_pop_back, OptionType, fn_some, fn_none, fn_result_is_ok, type) \
/*@ requires d == \null || (((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1))) && \separated(d, d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity)); \
                                                                                 \
    assigns d->tail, d->size;                                                    \
                                                                                 \
    behavior none:                                                               \
    assumes d == \null || d->buffer == \null || d->size == 0;                    \
    ensures \result.has_value == \false;                                         \
    ensures unchanged: d != \null ==> d->tail == \old(d->tail);                  \
    ensures unchanged: d != \null ==> d->size == \old(d->size);                  \
                                                                                 \
    behavior some:                                                               \
    assumes d != \null && d->buffer != \null && d->size > 0;                     \
    assigns d->tail, d->size;                                                    \
    ensures \result.has_value == \true;                                          \
    ensures d->size == \old(d->size) - 1;                                        \
    ensures ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1)))); \
    ensures (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity);  \
                                                                                 \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage OptionType fn(borrowed(DequeType*) d) { \
    type out = CANON_ZERO_INIT_; \
    if ((fn_result_is_ok)((fn_pop_back)(d, &out))) { \
        return (fn_some)(out); } \
    return (fn_none)(); \
}

/* ════════════════════════════════════════════════════════════════════════════
   Peek operations (non-mutating)
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Copies front element into *out without removing it
 *
 * Generated function signature:
 * ```c
 * bool fn(borrowed(const DequeType*) d, borrowed(type*) out);
 * ```
 *
 * @pre d   != NULL (programming error — triggers require_msg)
 * @pre out != NULL (programming error — triggers require_msg)
 * @pre out, if non-NULL, does not point into d's buffer: the copy would
 *      write a live element (VERIFY-051, as vec's G1). The contract requires
 *      it since VERIFY-413.
 *
 * @post Returns false if deque is empty — this is a normal query result
 * @post *out set on true return only
 * @post d is unchanged, and so are its elements if out is outside its buffer
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_DEQUE_PEEK_FRONT(linkage, DequeType, fn, type) \
/*@ requires (\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)); \
    requires (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity); \
    requires \valid(out);                                                        \
    requires \separated(d, out);                                                 \
    requires \separated(out, d->buffer + (0 .. d->capacity - 1));                \
    assigns *out;                                                                \
                                                                                 \
    behavior empty:                                                              \
    assumes d->size == 0;                                                        \
    assigns \nothing;                                                            \
    ensures \result == \false;                                                   \
    ensures unchanged: *out == \old(*out);                                       \
                                                                                 \
    behavior nonempty:                                                           \
    assumes d->size > 0;                                                         \
    assigns *out;                                                                \
    ensures \result == \true;                                                    \
    ensures *out == d->buffer[d->head];                                          \
                                                                                 \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage bool fn(borrowed(const DequeType*) d, borrowed(type*) out) { \
    require_msg(d   != NULL, CANON_QUOTE_(fn) ": d cannot be NULL"); \
    require_msg(out != NULL, CANON_QUOTE_(fn) ": out cannot be NULL"); \
    if (d->size == 0) { return false; } \
    *out = d->buffer[d->head]; \
    return true; \
}

/**
 * @brief Copies back element into *out without removing it
 *
 * Generated function signature:
 * ```c
 * bool fn(borrowed(const DequeType*) d, borrowed(type*) out);
 * ```
 *
 * @pre d   != NULL (programming error — triggers require_msg)
 * @pre out != NULL (programming error — triggers require_msg)
 * @pre out, if non-NULL, does not point into d's buffer: the copy would
 *      write a live element (VERIFY-051, as vec's G1). The contract requires
 *      it since VERIFY-413.
 *
 * @post Returns false if deque is empty — this is a normal query result
 * @post *out set on true return only
 * @post d is unchanged, and so are its elements if out is outside its buffer
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_DEQUE_PEEK_BACK(linkage, DequeType, fn, type) \
/*@ requires (\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)); \
    requires (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity); \
    requires \valid(out);                                                        \
    requires \separated(d, out);                                                 \
    requires \separated(out, d->buffer + (0 .. d->capacity - 1));                \
    assigns *out;                                                                \
                                                                                 \
    behavior empty:                                                              \
    assumes d->size == 0;                                                        \
    assigns \nothing;                                                            \
    ensures \result == \false;                                                   \
    ensures unchanged: *out == \old(*out);                                       \
                                                                                 \
    behavior nonempty:                                                           \
    assumes d->size > 0;                                                         \
    assigns *out;                                                                \
    ensures \result == \true;                                                    \
    ensures *out == d->buffer[d->tail == 0 ? d->capacity - 1                     \
    : d->tail - 1];                                                              \
                                                                                 \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage bool fn(borrowed(const DequeType*) d, borrowed(type*) out) { \
    require_msg(d   != NULL, CANON_QUOTE_(fn) ": d cannot be NULL"); \
    require_msg(out != NULL, CANON_QUOTE_(fn) ": out cannot be NULL"); \
    if (d->size == 0) { return false; } \
    usize back_idx = (d->tail == 0) ? d->capacity - 1 : d->tail - 1; \
    *out = d->buffer[back_idx]; \
    return true; \
}

/**
 * @brief Returns front element as Option<type> without removing it
 *
 * Generated function signature:
 * ```c
 * OptionType fn(borrowed(const DequeType*) d);
 * ```
 *
 * @pre d != NULL (programming error — triggers require_msg via peek_front)
 *
 * @post Returns None if d->size == 0
 * @post d is unchanged
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_DEQUE_PEEK_FRONT_OPTION(linkage, DequeType, fn, fn_peek_front, OptionType, fn_some, fn_none, type) \
/*@ requires (\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)); \
    requires (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity); \
    assigns \nothing;                                                            \
    behavior none:                                                               \
    assumes d->size == 0;                                                        \
    ensures \result.has_value == \false;                                         \
    behavior some:                                                               \
    assumes d->size > 0;                                                         \
    ensures \result.has_value == \true;                                          \
    ensures \result.value == d->buffer[d->head];                                 \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage OptionType fn(borrowed(const DequeType*) d) { \
    type out = CANON_ZERO_INIT_; \
    if (fn_peek_front(d, &out)) { \
        return fn_some(out); \
    } \
    return fn_none(); \
}

/**
 * @brief Returns back element as Option<type> without removing it
 *
 * Generated function signature:
 * ```c
 * OptionType fn(borrowed(const DequeType*) d);
 * ```
 *
 * @pre d != NULL (programming error — triggers require_msg via peek_back)
 *
 * @post Returns None if d->size == 0
 * @post d is unchanged
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_DEQUE_PEEK_BACK_OPTION(linkage, DequeType, fn, fn_peek_back, OptionType, fn_some, fn_none, type) \
/*@ requires (\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)); \
    requires (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity); \
    assigns \nothing;                                                            \
    behavior none:                                                               \
    assumes d->size == 0;                                                        \
    ensures \result.has_value == \false;                                         \
    behavior some:                                                               \
    assumes d->size > 0;                                                         \
    ensures \result.has_value == \true;                                          \
    ensures \result.value == d->buffer[d->tail == 0 ? d->capacity - 1            \
    : d->tail - 1];                                                              \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage OptionType fn(borrowed(const DequeType*) d) { \
    type out = CANON_ZERO_INIT_; \
    if (fn_peek_back(d, &out)) { \
        return fn_some(out); \
    } \
    return fn_none(); \
}

/* ════════════════════════════════════════════════════════════════════════════
   Misc operations
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Resets the deque to empty state (O(1), does not zero buffer)
 *
 * Generated function signature:
 * ```c
 * void fn(borrowed(DequeType*) d);
 * ```
 *
 * @post d->size == 0, d->head == 0, d->tail == 0
 * @post Buffer contents are NOT zeroed — only logical state is reset
 * @note NULL-safe — does nothing if d == NULL
 * @note For sensitive data, zero the buffer manually before calling clear
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT touch lt. The buffer is unchanged
 * and existing borrows to addresses inside it still point at valid memory.
 * The substrate does not catch use-of-removed-element — that bug class is
 * out of scope (matches vec/dynvec contract).
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_DEQUE_CLEAR(linkage, DequeType, fn) \
/*@ requires d == \null || ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1)))); \
                                                                                 \
    behavior null:                                                               \
    assumes d == \null;                                                          \
    assigns \nothing;                                                            \
                                                                                 \
    behavior live:                                                               \
    assumes d != \null;                                                          \
    assigns d->size, d->head, d->tail;                                           \
    ensures d->size == 0;                                                        \
    ensures d->head == 0;                                                        \
    ensures d->tail == 0;                                                        \
    ensures d->buffer == \old(d->buffer);                                        \
    ensures d->capacity == \old(d->capacity);                                    \
    ensures ((\valid_read(d) && d->size <= d->capacity && d->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*d->buffer) && (d->buffer == \null <==> d->capacity == 0) && (d->capacity > 0 ==> \valid_read(d->buffer + (0 .. d->capacity - 1))) && (d->capacity > 0 ==> d->head < d->capacity && d->tail < d->capacity)) && \valid(d) && (d->capacity > 0 ==> \valid(d->buffer + (0 .. d->capacity - 1)))); \
    ensures (d->capacity > 0 ==> d->tail == (d->head + d->size) % d->capacity);  \
                                                                                 \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage void fn(borrowed(DequeType*) d) { \
    if (!d) { return; } \
    d->size = 0; \
    d->head = 0; \
    d->tail = 0; \
}

/**
 * @brief Swaps two deques in O(1) by exchanging their struct values
 *
 * Generated function signature:
 * ```c
 * void fn(borrowed(DequeType*) a, borrowed(DequeType*) b);
 * ```
 *
 * @pre a != NULL
 * @pre b != NULL
 * @pre a == b, or a and b do not overlap: two deques that overlap in part
 *      cannot be exchanged by assignment (C11 6.5.16.1p3; VERIFY-040)
 *
 * Lifetime (CANON_LIFETIME_DEBUG): the struct copy exchanges the entire
 * DequeType including the embedded lt field. After swap, &a->lt still
 * points at a's struct but contains b's former (id, open) pair.
 * A borrow that captured a's old id will read the new id (= b's old id)
 * and mismatch — the safety check fires correctly without an explicit
 * restamp call.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1) — struct copy on stack
 */
#define IMPL_DEQUE_SWAP(linkage, DequeType, fn) \
/*@ requires \valid(a) && \valid(b);                                             \
    requires a == b || \separated(a, b);                                         \
    requires ((\valid_read(a) && a->size <= a->capacity && a->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*a->buffer) && (a->buffer == \null <==> a->capacity == 0) && (a->capacity > 0 ==> \valid_read(a->buffer + (0 .. a->capacity - 1))) && (a->capacity > 0 ==> a->head < a->capacity && a->tail < a->capacity)) && \valid(a) && (a->capacity > 0 ==> \valid(a->buffer + (0 .. a->capacity - 1)))) && ((\valid_read(b) && b->size <= b->capacity && b->capacity <= CANON_DEQUE_MAX_CAPACITY / sizeof(*b->buffer) && (b->buffer == \null <==> b->capacity == 0) && (b->capacity > 0 ==> \valid_read(b->buffer + (0 .. b->capacity - 1))) && (b->capacity > 0 ==> b->head < b->capacity && b->tail < b->capacity)) && \valid(b) && (b->capacity > 0 ==> \valid(b->buffer + (0 .. b->capacity - 1)))); \
    assigns *a, *b;                                                              \
    ensures a->buffer == \old(b->buffer) && a->capacity == \old(b->capacity)     \
    && a->head == \old(b->head) && a->tail == \old(b->tail)                      \
    && a->size == \old(b->size);                                                 \
    ensures b->buffer == \old(a->buffer) && b->capacity == \old(a->capacity)     \
    && b->head == \old(a->head) && b->tail == \old(a->tail)                      \
    && b->size == \old(a->size); */                                              \
linkage void fn(borrowed(DequeType*) a, borrowed(DequeType*) b) { \
    require_msg(a != NULL, CANON_QUOTE_(fn) ": a cannot be NULL"); \
    require_msg(b != NULL, CANON_QUOTE_(fn) ": b cannot be NULL"); \
    DequeType tmp = *a; \
    *a = *b; \
    *b = tmp; \
}

#endif /* CANON_DATA_DEQUE_IMPL_H */
