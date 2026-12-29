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

#ifndef CANON_DATA_SMALLVEC_H
#define CANON_DATA_SMALLVEC_H

#include <stdlib.h>
#include "core/primitives/types.h"       /* usize, bool */
#include "core/primitives/contract.h"    /* require_msg, ensure_msg */
#include "core/memory.h"                 /* mem_copy, mem_move */
#include "core/arena.h"                  /* Arena*, arena_alloc_array */
#include "data/vec/vec.h"                /* MANGLE_VEC_TYPE, MANGLE_VEC_INIT */

#ifdef CANON_LIFETIME_DEBUG
    #include <stdint.h>                    /* uintptr_t */
    #include "core/primitives/lifetime.h"  /* region_id_t, lifetime_t */
#endif

/**
 * @file convenience/smallvec.h
 * @brief Inline-first vector with at-most-one spill to heap or arena
 *
 * smallvec is a performance-oriented container optimized for small element
 * counts where heap allocation is the exception rather than the rule.
 *
 * Core ideas:
 * ────────────────────────────────────────────────────────────────────────────
 * - Inline storage always used first (inside the struct — no heap needed)
 * - At most ONE spill: inline → heap (malloc) or inline → arena
 * - No automatic shrinking, no hidden realloc loops
 * - After spill, capacity is fixed — no further growth
 * - Header-only, macro-generated, type-safe
 *
 * Memory layout:
 * ────────────────────────────────────────────────────────────────────────────
 * - inline_buf[INLINE_CAP] lives inside the struct itself
 * - While using_inline is true the elements are in inline_buf, and data
 *   is NULL. The active buffer is worked out from the struct at each call,
 *   so a smallvec can be returned by value, copied and moved: a copy of an
 *   inline smallvec is an independent copy (VERIFY-053 C3).
 * - After spill: data points to heap or arena memory, using_inline == false.
 *   A copy of a spilled smallvec shares that buffer; free only one of them.
 *
 * Spill rules:
 * ────────────────────────────────────────────────────────────────────────────
 * - Spill occurs exactly when len == cap and push/insert/extend is called
 * - Spill happens at most once — capacity doubles at spill time
 * - If arena != NULL: spill allocates from arena (no free needed)
 * - If arena == NULL: spill allocates via malloc (free on _free())
 * - After spill: push into a full non-inline buffer returns false (no regrow)
 *
 * Thread-safety:
 * ────────────────────────────────────────────────────────────────────────────
 * Each smallvec instance is independent — no shared state.
 * Concurrent modifications require external synchronization.
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Requires C99 or later
 * - Uses Canon-C core modules only
 * - No platform-specific code
 *
 * Lifetime tracking (define CANON_LIFETIME_DEBUG before including):
 * ────────────────────────────────────────────────────────────────────────────
 *   - Embeds a lifetime_t lt field (id + open) on each smallvec_##type
 *     instance.
 *   - smallvec_##type##_init() and smallvec_##type##_init_arena() open a
 *     fresh lifetime, with an ID that no owner has had (core/primitives/
 *     lifetime.h). An address would not do: the constructors
 *     return by value — the compiler reuses the same stack slot for
 *     consecutive constructor calls, so two smallvecs would have one
 *     ID.
 *   - smallvec_##type##_spill() RESTAMPS the lifetime ID unconditionally —
 *     the buffer always moves at spill time (inline_buf address ≠ heap or
 *     arena address), so the old/new pointer comparison that dynvec and
 *     dynstring perform inside grow() is unnecessary here. spill happens
 *     at most once per smallvec, so this is the only restamp event.
 *   - Restamp draws a fresh id, one that no owner has had (core/primitives/
 *     lifetime.h).
 *   - Operations that don't trigger spill (push when len < cap, pop,
 *     clear, get, set, remove) do NOT restamp because the buffer address
 *     is unchanged and existing borrows remain valid.
 *   - smallvec_##type##_free() CLOSES the lifetime (lt.open = false) and
 *     then re-opens it via the embedded init() call, so a freed-and-reused
 *     smallvec is guaranteed to get a fresh ID — any borrow that captured
 *     the pre-free ID will fire require_msg via lifetime_assert_valid()
 *     on the next read.
 *   - Not caught: a reset of the Arena that a smallvec has spilled into. The
 *     smallvec does not hear of it, as no container hears of the end of memory
 *     it was given. A borrow of arena memory takes the Arena's token too.
 *   - smallvec_##type##_clear() does NOT restamp. Clear only sets len = 0;
 *     the buffer is unchanged. Lifetime tracking catches use-after-spill
 *     and use-after-free; it does NOT catch use-of-removed-element,
 *     because the memory addresses of removed elements are still valid
 *     bytes in the same buffer. Same substrate honesty as dynvec and
 *     dynstring.
 *   Zero cost in release builds — struct layout is identical without the
 *   flag.
 *
 * Performance:
 * ────────────────────────────────────────────────────────────────────────────
 * - push (inline): O(1) — no allocation
 * - push (spill): O(n) — single allocation + mem_copy, at most once
 * - push (post-spill): O(1) if cap not yet exhausted, false if full
 * - pop: O(1)
 * - insert / remove: O(n) — mem_move
 * - extend: O(count) — mem_copy, may trigger one spill
 * - get / first / last: O(1)
 * - clear: O(1)
 * - free: O(1)
 * - struct size: sizeof(type*) + 2*sizeof(usize) + sizeof(Arena*) +
 *   sizeof(bool) + INLINE_CAP*sizeof(type)
 *   [+ sizeof(lifetime_t) under CANON_LIFETIME_DEBUG]
 *
 * Quick start:
 * ```c
 * #include "semantics/option/option.h"
 * #include "data/convenience/smallvec.h"
 *
 * // smallvec_##type##_as_vec names vec_##type, so the vec of the type is
 * // defined first, with what it needs (VERIFY-053 C4):
 * CANON_OPTION(int)
 * DEFINE_VEC(static inline, int)
 * DEFINE_SMALLVEC(int, 8)
 *
 * // Stack-local, inline storage — zero heap allocation for <= 8 elements
 * smallvec_int v = smallvec_int_init();
 * smallvec_int_push(&v, 1);
 * smallvec_int_push(&v, 2);
 * // ... no allocation yet
 *
 * // After the 9th push: spills to heap automatically
 * smallvec_int_free(&v); // REQUIRED if heap-spilled without arena
 *
 * // Arena-backed spill — no free needed
 * smallvec_int a = smallvec_int_init_arena(&my_arena);
 * smallvec_int_push(&a, 1);
 * // spill goes to arena — arena_reset() handles cleanup
 * ```
 *
 * When to use this instead of data/vec/vec.h:
 * ────────────────────────────────────────────────────────────────────────────
 * - Most elements fit in inline_buf (< INLINE_CAP)
 * - You want zero heap allocation for the common case
 * - You are OK with "at most once" growth semantics
 *
 * When to use data/vec/vec.h instead:
 * ────────────────────────────────────────────────────────────────────────────
 * - Element counts are large or highly variable
 * - You need full caller control over the backing buffer
 * - You need multi-stage growth or reuse across arena resets
 *
 * @sa data/vec/vec.h                  — fixed-capacity, explicit-allocation alternative
 * @sa data/convenience/dynvec.h       — unlimited growth, always heap
 * @sa core/primitives/lifetime.h      — canonical home of region_id_t and lifetime_t
 * @sa core/region.h                   — lifetime_assert_valid runtime check
 */

/* ════════════════════════════════════════════════════════════════════════════
   Branch hint helpers
   ════════════════════════════════════════════════════════════════════════════ */

#if (defined(__GNUC__) || defined(__clang__)) && !defined(CANON_NO_GNU_EXTENSIONS)
    #define SMALLVEC_LIKELY(x) __builtin_expect(!!(x), 1)
    #define SMALLVEC_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
    #define SMALLVEC_LIKELY(x) (x)
    #define SMALLVEC_UNLIKELY(x) (x)
#endif

/* ════════════════════════════════════════════════════════════════════════════
   Internal: lifetime macros for the field and the helper bodies
   ════════════════════════════════════════════════════════════════════════════
   Same pattern as dynvec: defined ONCE here (outside DEFINE_SMALLVEC) so
   the field declaration and helper bodies expand identically into every
   instantiation.

   The per-TU counter helper smallvec_lifetime_next_id_ is also file-scoped
   (not per-instantiation) — every DEFINE_SMALLVEC type in a TU draws from
   the same counter, producing distinct ids relative to each other.

   In release builds (CANON_LIFETIME_DEBUG undefined):
     - SMALLVEC_LIFETIME_FIELD_ expands to nothing — no lt field on the struct
     - The three _BODY_ macros expand to nothing — helpers become no-ops
       (the trailing `(void)v;` in each helper absorbs the unused-parameter
       warning)

   smallvec's restamp body is unconditional — the buffer always moves at
   spill time, so the conditional new_data != old_data check used by
   dynvec and dynstring is unnecessary here. The restamp is invoked exactly
   once per smallvec lifecycle (inside spill), reflecting smallvec's
   "at most one growth event" contract.
   ════════════════════════════════════════════════════════════════════════════ */

#ifdef CANON_LIFETIME_DEBUG
    /* The ids: from lifetime.h's generator, by this named call.
     *
     * Why not just use (uintptr_t)vp?
     *   smallvec_##type##_init() returns by value, and smallvec_##type##_free()
     *   then assigns a fresh init() result into *v. Both stampings would
     *   use the same constructor-local address (which the compiler reuses
     *   across calls), so a freed-and-reused smallvec could end up with
     *   the same id it had before — silently re-validating a stale borrow.
     *   The docstring promises "freed-and-reused gets a fresh ID"; the
     *   per-TU counter makes that guaranteed instead of probabilistic.
     *
     * Its counter is a `static` inside a `static inline` function, one in
     * each translation unit, and an id holds the count and which counter it
     * is of, so none comes twice, in one TU or in two (OWN-004).
     *
     * This helper is shared across every DEFINE_SMALLVEC instantiation in
     * a TU. Two smallvec types in the same TU draw from the same counter,
     * producing distinct ids relative to each other.
     *
     * The counter also makes restamp collision-proof: previously XOR with
     * the same constant could cycle (x ^ K ^ K == x). Smallvec spills at
     * most once per instance so this issue rarely manifested in practice,
     * but the contract is now ironclad regardless.
     *
     * Thread safety: the counter is core/primitives/lifetime.h's, atomic
     * where CANON_LIFETIME_ATOMIC_IDS is 1. Its plain fallback (0) can
     * collide under concurrent constructors or restamps; callers on that
     * fallback synchronize construction themselves
     * (docs/thread-safety.md, section 3).
     *
     * REGION_ID_STATIC (0) is reserved, and the generator never gives it
     * (VERIFY-021 proves so, at its level 4).
     */
    /* Delegates to the single shared generator in
     * core/primitives/lifetime.h — see docs/thread-safety.md for the
     * concurrency contract on token generation. */
    static inline region_id_t smallvec_lifetime_next_id_(void) {
        return canon_lifetime_next_id_();
    }

    #define SMALLVEC_LIFETIME_FIELD_                                    \
        lifetime_t lt; /**< [debug] Lifetime token: id + open */
    #define SMALLVEC_LIFETIME_OPEN_BODY_(vp)                            \
        do {                                                            \
            (vp)->lt.id   = smallvec_lifetime_next_id_();              \
            (vp)->lt.open = true;                                       \
        } while (0);
    /* Restamp draws a fresh id from the per-TU counter — guaranteed
     * distinct from any prior id within the TU. Smallvec restamps at
     * most once per instance (at spill), but the counter makes the
     * contract robust to future changes. */
    #define SMALLVEC_LIFETIME_RESTAMP_BODY_(vp)                         \
        do {                                                            \
            (vp)->lt.id = smallvec_lifetime_next_id_();                \
        } while (0);
    #define SMALLVEC_LIFETIME_CLOSE_BODY_(vp)                           \
        do { (vp)->lt.open = false; } while (0);
#else
    #define SMALLVEC_LIFETIME_FIELD_           /* empty */
    #define SMALLVEC_LIFETIME_OPEN_BODY_(vp)   /* empty */
    #define SMALLVEC_LIFETIME_RESTAMP_BODY_(vp) /* empty */
    #define SMALLVEC_LIFETIME_CLOSE_BODY_(vp)  /* empty */
#endif

/* ════════════════════════════════════════════════════════════════════════════
   DEFINE_SMALLVEC — instantiate a typed inline-first vector
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Instantiates a typed inline-first vector for element type `type`
 *
 * Requirements:
 * - INLINE_CAP > 0
 * - type must be trivially copyable (mem_copy-safe)
 * - vec_##type and vec_##type##_init must be declared first (DEFINE_VEC or
 *   DECLARE_VEC for the type): smallvec_##type##_as_vec returns a vec_##type.
 *   Without them DEFINE_SMALLVEC does not compile (VERIFY-053 C4).
 * - For pointer types, typedef first: typedef void* voidptr; DEFINE_SMALLVEC(voidptr, 8)
 *
 * Generated type: `smallvec_##type`
 *
 * Generated functions: (see quick start for examples)
 */
/* NOLINTBEGIN(bugprone-macro-parentheses): MISRA-DEV-012 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define DEFINE_SMALLVEC(type, INLINE_CAP) \
\
/** \
 * @brief Inline-first vector for type with INLINE_CAP elements inline \
 * \
 * Invariants: \
 * - data == NULL when using_inline == true; the elements are in inline_buf \
 * - data is the heap or arena spill buffer when using_inline == false \
 * - len <= cap always \
 * - cap == INLINE_CAP when using_inline == true \
 * \
 * Do not access fields directly — use the provided functions. \
 * \
 * Memory layout: \
 * - sizeof(smallvec_##type) includes INLINE_CAP inline element slots \
 *   [+ sizeof(lifetime_t) under CANON_LIFETIME_DEBUG] \
 * - No heap allocation unless/until a spill occurs \
 */ \
CANON_COPYABLE_(type) typedef struct { \
    type* data;             /**< Spill buffer (heap/arena); NULL while inline */ \
    usize len;              /**< Number of elements currently stored */ \
    usize cap;              /**< Capacity of active buffer in elements */ \
    Arena* arena;           /**< Spill destination (NULL = malloc) */ \
    bool using_inline;      /**< true if data == inline_buf */ \
    SMALLVEC_LIFETIME_FIELD_ \
    type inline_buf[INLINE_CAP]; /**< Inline storage — lives in the struct */ \
} smallvec_##type; \
\
/* ════════════════════════════════════════════════════════════════════════════ \
   Internal: lifetime helpers (per-instantiation, compiled away in release) \
   ════════════════════════════════════════════════════════════════════════════ \
   See file docblock for the full contract. Summary: \
     - _open_:    draws a fresh id, which no owner has had (OWN-004). \
                  Used by both constructors. \
     - _restamp_: draws another fresh id from the same counter. Used by \
                  spill. Unconditional — the buffer always moves at spill \
                  time. \
     - _close_:   marks closed. Used by free (immediately before re-init). \
   ════════════════════════════════════════════════════════════════════════════ */ \
\
static inline void smallvec_##type##_lifetime_open_(smallvec_##type* v) { \
    SMALLVEC_LIFETIME_OPEN_BODY_(v) \
    (void)v; \
} \
\
static inline void smallvec_##type##_lifetime_restamp_(smallvec_##type* v) { \
    SMALLVEC_LIFETIME_RESTAMP_BODY_(v) \
    (void)v; \
} \
\
static inline void smallvec_##type##_lifetime_close_(smallvec_##type* v) { \
    SMALLVEC_LIFETIME_CLOSE_BODY_(v) \
    (void)v; \
} \
\
/* ════════════════════════════════════════════════════════════════════════════ \
   Constructors \
   ════════════════════════════════════════════════════════════════════════════ */ \
\
/** \
 * @brief Initializes a smallvec using inline storage — no heap allocation \
 * \
 * @return Initialized smallvec_##type using its inline buffer \
 * \
 * @post v.data == NULL, v.len == 0, v.cap == (INLINE_CAP) \
 * @post v.using_inline == true, v.arena == NULL \
 * \
 * Lifetime (CANON_LIFETIME_DEBUG): opens a fresh lifetime token, with an \
 * ID that no owner has had (core/primitives/lifetime.h). Borrows \
 * constructed against this smallvec carry this ID. \
 * \
 * Performance: O(1), no heap allocation \
 */ \
static inline smallvec_##type smallvec_##type##_init(void) { \
    smallvec_##type v; \
    v.len = 0; \
    v.cap = (INLINE_CAP); \
    v.arena = NULL; \
    v.using_inline = true; \
    /* VERIFY-053 C3: not v.inline_buf. v is returned by value, and a \
       pointer to its inline_buf would point into this frame, gone once \
       init returns. The active buffer is derived at each call (buf_). */ \
    v.data = NULL; \
    smallvec_##type##_lifetime_open_(&v); \
    return v; \
} \
\
/** \
 * @brief Initializes a smallvec that spills into an arena when full \
 * \
 * Identical to smallvec_##type##_init() but stores the arena pointer \
 * so that the spill allocation comes from arena_alloc_array() instead \
 * of malloc(). arena_reset() handles cleanup — no _free() needed. \
 * \
 * @param arena Arena to use for spill allocation (must remain valid) \
 * @return Initialized smallvec_##type with inline storage \
 * \
 * @pre arena != NULL — checked via require_msg() \
 * \
 * Lifetime (CANON_LIFETIME_DEBUG): opens a fresh lifetime token, same as \
 * init. \
 * \
 * Performance: O(1), no heap allocation \
 */ \
static inline smallvec_##type smallvec_##type##_init_arena(Arena* arena) { \
    require_msg(arena != NULL, "smallvec_" #type "_init_arena: arena cannot be NULL"); \
    smallvec_##type v = smallvec_##type##_init(); \
    v.arena = arena; \
    return v; \
} \
\
/* The active buffer: inline_buf while using_inline, else the spill buffer. \
   Derived from the struct at each call, never stored (VERIFY-053 C3). The \
   cast drops const for the accessors that return type* from a const \
   smallvec, as data(), first() and last() did before. */ \
static inline type* smallvec_##type##_buf_(const smallvec_##type* v) { \
    return v->using_inline ? (type*)v->inline_buf : v->data; \
} \
\
/* ════════════════════════════════════════════════════════════════════════════ \
   Internal helper — single-shot spill \
   ════════════════════════════════════════════════════════════════════════════ */ \
\
/** \
 * @brief Spills inline buffer to heap or arena — called at most once \
 * \
 * Allocates new_cap = max(v->cap * 2, min_cap) elements from heap or arena, \
 * copies inline_buf into new allocation, then updates v->data, v->cap, \
 * and v->using_inline. \
 * \
 * @pre v != NULL — checked via ensure_msg() in debug builds \
 * @pre v->using_inline == true \
 * \
 * @note Internal use only — do not call directly. \
 * \
 * Lifetime (CANON_LIFETIME_DEBUG): RESTAMPS lt.id unconditionally on \
 * success. The buffer always moves at spill time (inline_buf address ≠ \
 * heap or arena address), so no old/new pointer comparison is needed — \
 * unlike dynvec's grow() which uses realloc and may keep the same address. \
 * Restamp is the only one this smallvec will ever do; spill happens at \
 * most once per instance. \
 * \
 * Performance: O(len) — single allocation + mem_copy \
 */ \
static inline bool smallvec_##type##_spill( \
    smallvec_##type* v, usize min_cap) { \
    ensure_msg(v != NULL, "smallvec_" #type "_spill: v cannot be NULL"); \
    ensure_msg(v->using_inline, "smallvec_" #type "_spill: not using inline buffer"); \
    if (!v || !v->using_inline) { return false; } \
    \
    usize new_cap = v->cap * 2; \
    if (new_cap < min_cap) { new_cap = min_cap; } \
    \
    type* new_buf = v->arena \
        ? (type*)arena_alloc_array(v->arena, type, new_cap) \
        : (type*)malloc(new_cap * sizeof(type)); \
    \
    if (!new_buf) { return false; } \
    \
    mem_copy(new_buf, v->inline_buf, v->len * sizeof(type)); \
    v->data = new_buf; \
    v->cap = new_cap; \
    v->using_inline = false; \
    smallvec_##type##_lifetime_restamp_(v); \
    return true; \
} \
\
/* ════════════════════════════════════════════════════════════════════════════ \
   Queries \
   ════════════════════════════════════════════════════════════════════════════ */ \
\
/** \
 * @brief Returns the current element count \
 * \
 * @param v smallvec to query (NULL-safe) \
 * @return usize — 0 if v == NULL \
 */ \
static inline usize smallvec_##type##_len(const smallvec_##type* v) { \
    return v ? v->len : 0; \
} \
\
/** \
 * @brief Returns the current buffer capacity in elements \
 * \
 * @param v smallvec to query (NULL-safe) \
 * @return usize — 0 if v == NULL \
 */ \
static inline usize smallvec_##type##_capacity(const smallvec_##type* v) { \
    return v ? v->cap : 0; \
} \
\
/** \
 * @brief Returns true if the vector has no elements \
 * \
 * @param v smallvec to check (NULL-safe) \
 * @return true if empty or NULL \
 */ \
static inline bool smallvec_##type##_is_empty(const smallvec_##type* v) { \
    return !v || v->len == 0; \
} \
\
/** \
 * @brief Returns true if currently using inline storage (no spill yet) \
 * \
 * @param v smallvec to check (NULL-safe) \
 * @return true if using_inline == true and v != NULL \
 */ \
static inline bool smallvec_##type##_using_inline(const smallvec_##type* v) { \
    return v && v->using_inline; \
} \
\
/* ════════════════════════════════════════════════════════════════════════════ \
   Element access \
   ════════════════════════════════════════════════════════════════════════════ */ \
\
/** \
 * @brief Copies element at index i into *out (bounds-checked) \
 * \
 * @param v smallvec to read from (NULL-safe) \
 * @param i Index to read \
 * @param out Pointer to store element value, outside v's own buffer \
 * @return true on success, false if v == NULL, out == NULL, or i >= v->len \
 */ \
static inline bool smallvec_##type##_get( \
    const smallvec_##type* v, usize i, type* out) { \
    if (!v || !out || i >= v->len) { return false; } \
    *out = smallvec_##type##_buf_(v)[i]; \
    return true; \
} \
\
/** \
 * @brief Returns element at index i without bounds checking (fast path) \
 * \
 * @param v smallvec to read from \
 * @param i Index to read \
 * @return Element value \
 * \
 * @pre v != NULL \
 * @pre i < v->len — caller must guarantee this \
 * \
 * @note Preconditions checked via ensure_msg() in debug builds only. \
 * Undefined behavior in release builds if violated. \
 */ \
static inline type smallvec_##type##_get_unchecked( \
    const smallvec_##type* v, usize i) { \
    ensure_msg(v != NULL, "smallvec_" #type "_get_unchecked: v cannot be NULL"); \
    ensure_msg(i < v->len, "smallvec_" #type "_get_unchecked: index out of bounds"); \
    return smallvec_##type##_buf_(v)[i]; \
} \
\
/** \
 * @brief Returns the raw buffer pointer \
 * \
 * @param v smallvec to query (NULL-safe) \
 * @return type* — NULL if v == NULL \
 */ \
static inline type* smallvec_##type##_data(const smallvec_##type* v) { \
    return v ? smallvec_##type##_buf_(v) : NULL; \
} \
\
/** \
 * @brief Returns pointer to first element, or NULL if empty \
 * \
 * @param v smallvec to query (NULL-safe) \
 */ \
static inline type* smallvec_##type##_first(const smallvec_##type* v) { \
    return (v && v->len > 0) ? &smallvec_##type##_buf_(v)[0] : NULL; \
} \
\
/** \
 * @brief Returns pointer to last element, or NULL if empty \
 * \
 * @param v smallvec to query (NULL-safe) \
 */ \
static inline type* smallvec_##type##_last(const smallvec_##type* v) { \
    return (v && v->len > 0) ? &smallvec_##type##_buf_(v)[v->len - 1] : NULL; \
} \
\
/* ════════════════════════════════════════════════════════════════════════════ \
   Push / Pop \
   ════════════════════════════════════════════════════════════════════════════ */ \
\
/** \
 * @brief Appends an element, spilling to heap/arena if inline is full \
 * \
 * If still in inline storage and full: spills once to heap or arena. \
 * If already spilled and full: returns false (no second growth). \
 * \
 * @param v smallvec to push into \
 * @param value Element to append \
 * @return true on success, false on spill failure or v == NULL or post-spill full \
 * \
 * @post On true: element appended, v->len incremented by 1 \
 * @post On false: v is unchanged \
 * \
 * Lifetime (CANON_LIFETIME_DEBUG): if push triggers spill, the spill helper \
 * restamps lt.id. If push fits in the existing buffer (whether inline or \
 * post-spill), lt.id is preserved. \
 */ \
static inline bool smallvec_##type##_push( \
    smallvec_##type* v, type value) { \
    if (!v) { return false; } \
    \
    if (SMALLVEC_LIKELY(v->len < v->cap)) { \
        smallvec_##type##_buf_(v)[v->len++] = value; \
        return true; \
    } \
    \
    if (v->using_inline && !smallvec_##type##_spill(v, v->len + 1)) { \
        return false; \
    } \
    \
    if (v->len >= v->cap) { return false; } /* post-spill still full */ \
    smallvec_##type##_buf_(v)[v->len++] = value; \
    return true; \
} \
\
/** \
 * @brief Removes and returns the last element \
 * \
 * @param v smallvec to pop from (NULL-safe) \
 * @param out Pointer to store the removed element, outside v's own buffer \
 * @return true on success, false if v == NULL, out == NULL, or v->len == 0 \
 */ \
static inline bool smallvec_##type##_pop( \
    smallvec_##type* v, type* out) { \
    if (!v || !out || v->len == 0) { return false; } \
    *out = smallvec_##type##_buf_(v)[--v->len]; \
    return true; \
} \
\
/* ════════════════════════════════════════════════════════════════════════════ \
   Insert / Remove (O(n)) \
   ════════════════════════════════════════════════════════════════════════════ */ \
\
/** \
 * @brief Inserts element at index i, shifting elements right (may spill once) \
 * \
 * @param v smallvec to insert into \
 * @param i Insertion index (must be <= v->len) \
 * @param value Element to insert \
 * @return true on success, false on v == NULL, i > v->len, or spill failure \
 * \
 * @note Returns false if already spilled and full — no second growth. \
 * \
 * Lifetime (CANON_LIFETIME_DEBUG): same as push — restamps if spill is \
 * triggered. \
 */ \
static inline bool smallvec_##type##_insert( \
    smallvec_##type* v, usize i, type value) { \
    if (!v || i > v->len) { return false; } \
    \
    if (v->len == v->cap) { \
        if (!v->using_inline || !smallvec_##type##_spill(v, v->len + 1)) { \
            return false; /* full and cannot grow */ \
        } \
    } \
    \
    if (i < v->len) { \
        mem_move(&smallvec_##type##_buf_(v)[i + 1], &smallvec_##type##_buf_(v)[i], \
                 (v->len - i) * sizeof(type)); \
    } \
    smallvec_##type##_buf_(v)[i] = value; \
    v->len++; \
    return true; \
} \
\
/** \
 * @brief Removes element at index i, shifting elements left \
 * \
 * @param v smallvec to remove from (NULL-safe) \
 * @param i Index to remove (must be < v->len) \
 * @param out Pointer to store the removed element. Not one inside v's own \
 *            buffer: it is written first, over an element that then moves \
 * @return true on success, false if v == NULL, out == NULL, or i >= v->len \
 */ \
static inline bool smallvec_##type##_remove( \
    smallvec_##type* v, usize i, type* out) { \
    if (!v || !out || i >= v->len) { return false; } \
    *out = smallvec_##type##_buf_(v)[i]; \
    if (i < v->len - 1) { \
        mem_move(&smallvec_##type##_buf_(v)[i], &smallvec_##type##_buf_(v)[i + 1], \
                 (v->len - i - 1) * sizeof(type)); \
    } \
    v->len--; \
    return true; \
} \
\
/* ════════════════════════════════════════════════════════════════════════════ \
   Bulk operations \
   ════════════════════════════════════════════════════════════════════════════ */ \
\
/** \
 * @brief Appends count elements from src array, spilling once if needed \
 * \
 * @param v smallvec to extend \
 * @param src Source array (must point to at least count elements) \
 * @param count Number of elements to append \
 * @return true on success, false on v == NULL, src == NULL, a count that no \
 * array has (the bytes of len + count would pass usize), or spill failure \
 * \
 * @note Returns false if already spilled and insufficient remaining capacity. \
 * \
 * Lifetime (CANON_LIFETIME_DEBUG): same as push — restamps if spill is \
 * triggered. \
 */ \
static inline bool smallvec_##type##_extend( \
    smallvec_##type* v, const type* src, usize count) { \
    if (!v || !src) { return false; } \
    if (count == 0) { return true; } \
    if (count > (CANON_USIZE_MAX / sizeof(type)) - v->len) { return false; } \
    \
    if (v->len + count > v->cap) { \
        if (!v->using_inline || !smallvec_##type##_spill(v, v->len + count)) { \
            return false; \
        } \
    } \
    \
    mem_copy(&smallvec_##type##_buf_(v)[v->len], src, count * sizeof(type)); \
    v->len += count; \
    return true; \
} \
\
/* ════════════════════════════════════════════════════════════════════════════ \
   Clear / Free \
   ════════════════════════════════════════════════════════════════════════════ */ \
\
/** \
 * @brief Resets element count to 0 without freeing any buffer \
 * \
 * @param v smallvec to clear (NULL-safe) \
 * \
 * @post v->len == 0 \
 * @note Buffer is not zeroed. Post-spill heap buffer is not freed. \
 * \
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT restamp. The buffer is \
 * unchanged and existing borrows to addresses in [0, old_len) still \
 * point at valid memory. The substrate does not catch use-of-removed- \
 * element — same honesty as dynvec/dynstring. \
 */ \
static inline void smallvec_##type##_clear(smallvec_##type* v) { \
    if (v) { v->len = 0; } \
} \
\
/** \
 * @brief Frees the spill buffer (if heap-allocated) and reinitializes inline \
 * \
 * @param v smallvec to free (NULL-safe) \
 * \
 * @post v is re-initialized to inline storage, and spills where it did: one \
 *       made by init_arena() keeps its arena (VERIFY-385: before, it lost it, \
 *       and the next spill was a malloc() that nobody freed) \
 * \
 * @note If the spill was into an arena, nothing is freed — arena_reset() \
 * handles cleanup. free() is called only if using_inline == false \
 * AND arena == NULL. \
 * \
 * Lifetime (CANON_LIFETIME_DEBUG): CLOSES the lifetime, then re-opens it \
 * via the embedded init() call, with an ID that no owner has had: any \
 * borrow that captured the pre-free ID fails the lifetime check on the \
 * next read. \
 */ \
static inline void smallvec_##type##_free(smallvec_##type* v) { \
    if (!v) { return; } \
    if (!v->using_inline && !v->arena) { \
        free(v->data); \
    } \
    smallvec_##type##_lifetime_close_(v); \
    Arena* const arena = v->arena; \
    *v = smallvec_##type##_init(); \
    v->arena = arena; \
} \
\
/* ════════════════════════════════════════════════════════════════════════════ \
   Interop \
   ════════════════════════════════════════════════════════════════════════════ */ \
\
/** \
 * @brief Returns a zero-copy borrowed vec_##type view over the buffer \
 * \
 * Allows passing a smallvec's contents to any API that accepts a vec. \
 * The returned vec does NOT own the buffer — do not store or outlive v. \
 * \
 * @param v smallvec to borrow from \
 * @return vec_##type over v's active buffer, with v->cap capacity and \
 *         v->len elements (before VERIFY-053, C5, the view's len was 0, so \
 *         none of v's elements were visible through it) \
 * \
 * @note The view's len is a copy: elements a vec function appends through \
 *       the view are in v's buffer but not counted in v->len. \
 * \
 * @note A push, insert or extend that spills moves v's elements, and _free() \
 *       ends them: take the view anew after each. With CANON_LIFETIME_DEBUG \
 *       the view has a token of its own, which hears of neither: borrow from \
 *       v->lt, not from the view's. \
 * \
 * @pre v != NULL — checked via require_msg() \
 * \
 * @note Mutating the returned vec's buffer also mutates v's buffer. \
 * Do not call vec functions that reallocate (e.g. vec_alloc). \
 */ \
static inline MANGLE_VEC_TYPE(type) smallvec_##type##_as_vec( \
    smallvec_##type* v) { \
    require_msg(v != NULL, "smallvec_" #type "_as_vec: v cannot be NULL"); \
    MANGLE_VEC_TYPE(type) w = MANGLE_VEC_INIT(type)(smallvec_##type##_buf_(v), v->cap); \
    w.len = v->len;   /* VERIFY-053 C5: the view holds v's elements */ \
    return w; \
}
/* NOLINTEND(bugprone-macro-parentheses) */

#endif /* CANON_DATA_SMALLVEC_H */
