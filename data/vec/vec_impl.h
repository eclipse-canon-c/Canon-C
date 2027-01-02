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

#ifndef CANON_DATA_VEC_IMPL_H
#define CANON_DATA_VEC_IMPL_H

#include "core/primitives/types.h"
#include "core/primitives/sizes.h"
#include "core/primitives/contract.h"
#include "core/primitives/checked.h"
#include "core/memory.h"
#include "core/arena.h"
#include "core/ownership.h"              /* borrowed(), owned() */
#include "semantics/result/result.h"
#include "semantics/error.h"

#ifdef CANON_LIFETIME_DEBUG
    #include "core/primitives/lifetime.h"  /* region_id_t, lifetime_t */
#endif

/**
 * @file vec_impl.h
 * @brief Pure implementation logic macros for the Canon-C vec module
 *
 * Contains all function body macros. No naming decisions are made here —
 * every identifier is received as a parameter from vec_defn.h.
 * This strict separation means you can change all names in vec_mangle.h
 * without touching any logic here.
 *
 * Core ideas:
 * ────────────────────────────────────────────────────────────────────────────
 * - Zero naming assumptions — all identifiers are parameters
 * - All size arithmetic is overflow-protected via checked.h
 * - Preconditions use require_msg(), debug invariants use ensure_msg()
 * - usize used throughout — no raw size_t
 * - mem_copy/mem_move used — no raw memcpy/memmove
 * - mem_alloc/mem_free used — no raw malloc/free
 * - CANON_VEC_MAX_CAPACITY enforced at construction time
 * - All pointer parameters annotated with borrowed() per ownership.h conventions
 *
 * Lifetime tracking (define CANON_LIFETIME_DEBUG before including):
 * ────────────────────────────────────────────────────────────────────────────
 *   - Embeds a lifetime_t lt field (id + open) on each generated vec type.
 *   - init / empty / alloc / arena_alloc open a fresh lifetime, with an ID
 *     that no owner has had (core/primitives/lifetime.h). An address would
 *     not do: vec is returned by value, and the compiler reuses the same
 *     stack slot for the constructors' local variable, so two vecs made one
 *     after the other would have one ID, and the substrate's invalidation
 *     check would miss a swap of the two. A count, and not an address, is
 *     what tells them apart.
 *   - free CLOSES the lifetime (lt.open = false). Any borrow that captured
 *     this vec's ID will fire require_msg via lifetime_assert_valid() on
 *     the next read.
 *   - swap exchanges the entire struct (including lt) between two vecs.
 *     A borrow that captured a's old id will read a's new id (= b's old id)
 *     and mismatch — no extra restamp needed; the struct copy handles it.
 *   - Vec has FIXED CAPACITY — it never relocates its buffer. There is no
 *     restamp path in the substrate sense. Operations that mutate length
 *     in place (push, pop, insert, remove, clear, fill, append_array,
 *     extend, set) do NOT touch lt — the buffer address is unchanged and
 *     existing borrows remain valid. The substrate does not catch
 *     use-of-removed-element; that bug class is out of scope.
 *   Zero cost in release builds — struct layout is identical without the flag.
 *
 * Do NOT include this file directly. Use:
 * - data/vec/vec_defn.h  — to instantiate a typed vector
 * - data/vec/vec.h       — for the full user-facing API
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * vec_impl.h may only include from core/ and semantics/.
 * data/range.h and data/stringbuf.h are NOT included here —
 * they belong in the extension files vec_range.h and vec_fmt.h.
 *
 * Thread-safety:
 * ────────────────────────────────────────────────────────────────────────────
 * All generated functions are thread-safe per instance.
 * Concurrent access to the same vector instance requires external locking.
 *
 * @sa vec_mangle.h, vec_defn.h, vec_decl.h, vec.h
 * @sa core/primitives/lifetime.h — canonical home of region_id_t and lifetime_t
 */

/* ────────────────────────────────────────────────────────────────────────────
   result__Bool_Error instantiation
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Instantiate result__Bool_Error exactly once across all translation units
 *
 * push, pop, insert, remove all return result__Bool_Error.
 * Guard prevents duplicate definition if multiple vec types are instantiated.
 *
 * Note: CANON_RESULT(_Bool, Error) token-pastes to result__Bool_Error in every
 * standard (_Bool is pasted as written; VERIFY-044). The generated type name is result__Bool_Error,
 * not result_bool_Error. All push/pop/insert/remove signatures and call sites
 * use the correct generated name.
 */
#ifndef CANON_RESULT_BOOL_ERROR_DEFINED
    #define CANON_RESULT_BOOL_ERROR_DEFINED
    /* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
    CANON_RESULT(_Bool, Error)
#endif

/* ════════════════════════════════════════════════════════════════════════════
   Internal: lifetime macros for the field and the helper bodies
   ════════════════════════════════════════════════════════════════════════════
   These are defined ONCE here (outside IMPL_VEC_STRUCTS) so the same field
   declaration and helper bodies expand identically into every instantiation.

   Vec has no restamp body — fixed capacity means no buffer relocation.
   Only open (on construction) and close (on destruction) are needed.

   In release builds (CANON_LIFETIME_DEBUG undefined):
     - VEC_LIFETIME_FIELD_ expands to nothing — no lt field on the struct
     - The _BODY_ macros expand to nothing — helpers become no-ops
       (the trailing `(void)v;` in each helper absorbs the unused-parameter
       warning)
   ════════════════════════════════════════════════════════════════════════════ */

#ifdef CANON_LIFETIME_DEBUG
    #define VEC_LIFETIME_FIELD_                                         \
        lifetime_t lt; /**< [debug] Lifetime token: id + open */

    /* The ids: from lifetime.h's generator, by this named call.
     *
     * Why not just use (uintptr_t)&v?
     *   Vec is a value type — init/empty/alloc/arena_alloc all stamp the
     *   lifetime against the constructor's local variable, then return by
     *   value. The compiler reuses the same stack slot for consecutive
     *   constructor calls, so &v collides across calls. After the struct
     *   copy out of the constructor, the caller's vecs end up with identical
     *   ids — defeating the substrate's invalidation check on swap.
     *
     * Its counter is a `static` inside a `static inline` function, so each
     * translation unit has its own copy and increments are TU-local. An id
     * holds the count, and in its upper half the address of the counter,
     * which says which TU's it is. So no two vecs get one id, constructed
     * in the same TU or in different ones (region_id_t in lifetime.h;
     * OWN-004).
     *
     * Thread safety: the counter is core/primitives/lifetime.h's, atomic
     * where CANON_LIFETIME_ATOMIC_IDS is 1. Its plain fallback (0) can
     * collide under concurrent constructors; callers on that fallback
     * synchronize construction themselves (docs/thread-safety.md, section 3).
     *
     * REGION_ID_STATIC (0) is reserved, and the generator never gives it:
     * the one count at which the two halves of an id would cancel is out of
     * any program's reach, and it is tested for all the same (VERIFY-021
     * proves so, at its level 4).
     */
    /* Delegates to the single shared generator in
     * core/primitives/lifetime.h — see docs/thread-safety.md for the
     * concurrency contract on token generation. */
    static inline region_id_t vec_lifetime_next_id_(void) {
        return canon_lifetime_next_id_();
    }

    #define VEC_LIFETIME_OPEN_BODY_(vp)                                 \
        do {                                                            \
            (vp)->lt.id   = vec_lifetime_next_id_();                    \
            (vp)->lt.open = true;                                       \
        } while (0);
    #define VEC_LIFETIME_CLOSE_BODY_(vp)                                \
        do { (vp)->lt.open = false; } while (0);
#else
    #define VEC_LIFETIME_FIELD_              /* empty */
    #define VEC_LIFETIME_OPEN_BODY_(vp)      /* empty */
    #define VEC_LIFETIME_CLOSE_BODY_(vp)     /* empty */
#endif

/* ════════════════════════════════════════════════════════════════════════════
   IMPL_VEC_STRUCTS — struct typedefs for vec, iter, slice
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Generates the three struct typedefs for a typed vector
 *
 * Produces:
 * - VecType   — the vector struct (items, len, capacity, [lt under debug])
 * - IterType  — forward iterator struct (vec pointer + index)
 * - SliceType — zero-copy view struct (items pointer + len)
 *
 * A vector must not overlap its own buffer: the contracts of the functions
 * that modify one in place require *v to be separated from
 * items[0 .. capacity - 1] (VERIFY-039 G4). swap, which only exchanges the
 * two structs, does not need it.
 *
 * Also generates per-instantiation static inline lifetime helpers
 * (named via fn_lt_open and fn_lt_close, by default
 * vec_##type##_lifetime_open_ and vec_##type##_lifetime_close_) that
 * wrap the module-level VEC_LIFETIME_*_BODY_ macros. The helpers absorb
 * the `(void)v;` unused-parameter warning suppression so that release
 * builds (where the bodies are empty) compile cleanly.
 *
 * The lifetime helper names are passed in as parameters rather than
 * formed via token-pasting inside the macro, because VecType is itself
 * the expansion of MANGLE_VEC_TYPE(type) — and C99 does not re-scan
 * macro arguments before they participate in ##. Threading the names
 * through is the same pattern every other IMPL_VEC_* macro uses.
 *
 * @param VecType    Mangled vector type name
 * @param VecTag     Mangled vector struct tag
 * @param IterType   Mangled iterator type name
 * @param IterTag    Mangled iterator struct tag
 * @param SliceType  Mangled slice type name
 * @param SliceTag   Mangled slice struct tag
 * @param fn_lt_open  Mangled name of the lifetime-open helper
 * @param fn_lt_close Mangled name of the lifetime-close helper
 * @param type       Element type
 *
 * Performance:
 * - Time:  O(1) — compile-time only
 * - Space: sizeof(VecType) = sizeof(type*) + 2*sizeof(usize)
 *                            [+ sizeof(lifetime_t) under CANON_LIFETIME_DEBUG]
 *          sizeof(IterType) = sizeof(VecType*) + sizeof(usize)
 *          sizeof(SliceType) = sizeof(type*) + sizeof(usize)
 */
/* NOLINTBEGIN(bugprone-macro-parentheses): MISRA-DEV-012 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_STRUCTS(VecType, VecTag, IterType, IterTag, SliceType, SliceTag, fn_lt_open, fn_lt_close, type) \
\
typedef struct VecTag { \
    type* items;    /**< Caller-owned element buffer (NULL iff capacity == 0) */ \
    usize len;      /**< Current number of valid elements (0 <= len <= capacity) */ \
    usize capacity; /**< Maximum elements buffer can hold */ \
    VEC_LIFETIME_FIELD_ \
} VecType; \
\
typedef struct IterTag { \
    VecType* vec;   /**< Vector being iterated (invalidated by any modification) */ \
    usize    index; /**< Current position (0 = start) */ \
} IterType; \
\
typedef struct SliceTag { \
    type* items; /**< Pointer into parent vector's buffer (not owned) */ \
    usize len;   /**< Number of elements in the slice */ \
} SliceType; \
\
/* ════════════════════════════════════════════════════════════════════════════ \
   Internal: lifetime helpers (per-instantiation, compiled away in release) \
   ════════════════════════════════════════════════════════════════════════════ \
   - (fn_lt_open):  sets id (from &v) and marks open. Used by init / empty. \
   - (fn_lt_close): marks closed. Used by free. \
   ════════════════════════════════════════════════════════════════════════════ */ \
\
/*@ assigns \nothing; */                                                         \
static inline void fn_lt_open(VecType* v) { \
    VEC_LIFETIME_OPEN_BODY_(v) \
    (void)v; \
} \
\
/*@ assigns \nothing; */                                                         \
static inline void fn_lt_close(VecType* v) { \
    VEC_LIFETIME_CLOSE_BODY_(v) \
    (void)v; \
}
/* NOLINTEND(bugprone-macro-parentheses) */

/* ════════════════════════════════════════════════════════════════════════════
   IMPL_VEC_INIT — caller-owned buffer constructor
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Initializes a vector using a caller-owned buffer
 *
 * Generated function signature:
 * ```c
 * VecType fn(borrowed(type*) buffer, usize capacity);
 * ```
 *
 * @pre buffer != NULL || capacity == 0
 * @pre capacity <= CANON_VEC_MAX_CAPACITY / sizeof(type)
 *
 * @post result.items == buffer if capacity > 0, NULL if capacity == 0: the
 *       pointer is NULL exactly when the capacity is 0 (VERIFY-062), so a
 *       buffer passed with capacity 0 is not kept
 * @post result.len == 0
 * @post result.capacity == capacity
 *
 * @note A vector of capacity 0 is fn_empty()'s, whatever buffer is passed:
 *       the functions that test the buffer for NULL take that path for it.
 *       Since VERIFY-062, push returns ERR_INVALID_ARG for it where it
 *       returned ERR_CAPACITY_EXCEEDED, and data() NULL where it returned
 *       the buffer.
 *
 * @note The buffer is stored by an if, not a conditional expression: the
 *       conditional takes this function's control-flow graph to 14 blocks,
 *       where clang's static analyzer counts a function as large and
 *       inlines it at most 32 times per translation unit; past that it
 *       reads the vector as unknown, and clang-tidy reported a false
 *       out-of-bounds read in test/data/vec_test.c (VERIFY-062, run 1). The
 *       if keeps the graph at 13 blocks, with the requires on.
 *
 * Lifetime (CANON_LIFETIME_DEBUG): opens a fresh lifetime token. The ID is
 * derived from the returned struct's address — borrows constructed against
 * this vec carry this ID. On overflow check failure the returned zero-init
 * struct has lt.open == false (unusable), which correctly trips any borrow.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1) — no allocation, wraps caller-provided buffer
 */
#define IMPL_VEC_INIT(linkage, VecType, fn, fn_lt_open, type) \
/*@ requires buffer == \null ==> capacity == 0;                                  \
    requires (capacity > 0 && capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*buffer)) \
    ==> \valid(buffer + (0 .. capacity - 1));                                    \
    assigns \nothing;                                                            \
    behavior too_big:                                                            \
    assumes capacity > CANON_VEC_MAX_CAPACITY / sizeof(*buffer);                 \
    ensures \result.items == \null && \result.len == 0 && \result.capacity == 0; \
    behavior ok:                                                                 \
    assumes capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*buffer);                \
    ensures (capacity > 0 ==> \result.items == buffer)                           \
         && (capacity == 0 ==> \result.items == \null);                          \
    ensures \result.len == 0;                                                    \
    ensures \result.capacity == capacity;                                        \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage VecType fn(borrowed(type*) buffer, usize capacity) { \
    require_msg(buffer != NULL || capacity == 0, \
        CANON_QUOTE_(fn) ": buffer cannot be NULL when capacity > 0"); \
    if (capacity > CANON_VEC_MAX_CAPACITY / sizeof(type)) { \
        return CANON_ZERO_(VecType); \
    } \
    VecType v; \
    v.items    = NULL; \
    v.len      = 0; \
    v.capacity = capacity; \
    if (capacity > 0u) { \
        v.items = buffer; \
    } \
    fn_lt_open(&v); \
    return v; \
}

/* ════════════════════════════════════════════════════════════════════════════
   IMPL_VEC_EMPTY — null/zero constructor
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Returns an empty zero-initialized vector (no buffer)
 *
 * Generated function signature:
 * ```c
 * VecType fn(void);
 * ```
 *
 * @post result.items == NULL
 * @post result.len == 0
 * @post result.capacity == 0
 *
 * Lifetime (CANON_LIFETIME_DEBUG): opens a fresh lifetime token, same as init.
 * Even though the vec has no buffer, opening the token keeps the struct
 * semantically usable — a subsequent caller can swap it with a populated
 * vec, or treat it as a placeholder, without tripping lifetime checks.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_VEC_EMPTY(linkage, VecType, fn, fn_lt_open) \
/*@ assigns \nothing;                                                            \
    ensures \result.items == \null && \result.len == 0 && \result.capacity == 0; */ \
linkage VecType fn(void) { \
    VecType v; \
    v.items    = NULL; \
    v.len      = 0; \
    v.capacity = 0; \
    fn_lt_open(&v); \
    return v; \
}

/* ════════════════════════════════════════════════════════════════════════════
   IMPL_VEC_ALLOC — heap allocation constructor
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Allocates a vector buffer on the heap with fixed capacity
 *
 * Generated function signature:
 * ```c
 * VecType fn_alloc(usize capacity);
 * ```
 *
 * @pre capacity > 0 (capacity == 0 returns empty vec, not an error)
 * @pre capacity <= CANON_VEC_MAX_CAPACITY / sizeof(type)
 *
 * @post On success: result.items != NULL, result.capacity == capacity, result.len == 0
 * @post On failure (OOM or overflow): returns fn_empty()
 *
 * @note Caller must call fn_free() when done.
 * @note Capacity is FIXED — no automatic growth.
 *       For auto-growing vectors, use data/convenience/dynvec.h.
 * @note A freestanding build (CANON_FREESTANDING) has no heap: there the
 *       macro expands to nothing, and DECLARE_VEC declares no fn_alloc
 *       (README, "Freestanding").
 *
 * Lifetime (CANON_LIFETIME_DEBUG): routes through fn_init, which opens the
 * lifetime. Both success and OOM paths return a lifetime-open struct
 * (OOM returns fn_empty(), which is also open).
 *
 * Performance:
 * - Time:  O(1) amortized (single mem_alloc)
 * - Space: O(capacity * sizeof(type))
 */
/* NOLINTBEGIN(bugprone-macro-parentheses): MISRA-DEV-012 */
#ifdef CANON_FREESTANDING
#define IMPL_VEC_ALLOC(linkage, VecType, fn_alloc, fn_empty, fn_init, type)
#else
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_ALLOC(linkage, VecType, fn_alloc, fn_empty, fn_init, type) \
/*@ allocates \result.items;                                                     \
    assigns __fc_heap_status;                                                    \
    ensures \result.len == 0;                                                    \
    ensures capacity == 0 ==> \result.items == \null;                            \
    ensures capacity > CANON_VEC_MAX_CAPACITY / sizeof(*\result.items) ==> \result.items == \null; \
    ensures \result.items == \null <==> \result.capacity == 0;                    \
    ensures \result.items != \null ==>                                           \
    \result.capacity == capacity                                                 \
    && \valid(\result.items + (0 .. capacity - 1)); */                           \
linkage VecType fn_alloc(usize capacity) { \
    if (capacity == 0) { return (fn_empty)(); } \
    if (capacity > CANON_VEC_MAX_CAPACITY / sizeof(type)) { \
        return (fn_empty)(); \
    } \
    usize total_bytes; \
    if (!checked_mul(capacity, (usize)sizeof(type), &total_bytes)) { \
        return (fn_empty)(); \
    } \
    type* buf = (type*)mem_alloc(total_bytes); \
    if (!buf) { return (fn_empty)(); } \
    return (fn_init)(buf, capacity); \
}
#endif /* CANON_FREESTANDING */
/* NOLINTEND(bugprone-macro-parentheses) */

/* ════════════════════════════════════════════════════════════════════════════
   IMPL_VEC_FREE — heap deallocation
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Frees a heap-allocated vector's buffer
 *
 * Generated function signature:
 * ```c
 * void fn(dropped(VecType*) v);
 * ```
 *
 * @pre v was allocated via fn_alloc() — NOT stack or arena backed
 * @pre the vector, if v is non-NULL, does not overlap its own buffer (VERIFY-039 G4)
 *
 * @post v->items == NULL
 * @post v->len == 0
 * @post v->capacity == 0
 *
 * @note NULL-safe — does nothing if v == NULL or v->items == NULL
 * @note Does NOT free elements pointed to by items (caller responsibility)
 *
 * Lifetime (CANON_LIFETIME_DEBUG): CLOSES the lifetime (lt.open = false).
 * Any borrow that captured this vec's ID will fire require_msg on the
 * next read. The close happens unconditionally — even on NULL items, the
 * struct is considered destroyed from the caller's point of view.
 *
 * A freestanding build (CANON_FREESTANDING) has no heap: there the macro
 * expands to nothing, and DECLARE_VEC declares no fn (README, "Freestanding").
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#ifdef CANON_FREESTANDING
#define IMPL_VEC_FREE(linkage, VecType, fn, fn_lt_close)
#else
#define IMPL_VEC_FREE(linkage, VecType, fn, fn_lt_close) \
/*@ requires v == \null || ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    requires (v != \null && v->items != \null) ==> \freeable(v->items);          \
    frees v->items;                                                              \
    assigns *v, __fc_heap_status;                                                \
    behavior null:                                                               \
    assumes v == \null;                                                          \
    assigns \nothing;                                                            \
    frees \nothing;                                                              \
    behavior live:                                                               \
    assumes v != \null;                                                          \
    assigns *v, __fc_heap_status;                                                \
    ensures v->items == \null && v->len == 0 && v->capacity == 0;                \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage void fn(dropped(VecType*) v) { \
    if (!v) { return; } \
    if (v->items) { mem_free(v->items); } \
    v->items    = NULL; \
    v->len      = 0; \
    v->capacity = 0; \
    fn_lt_close(v); \
}
#endif /* CANON_FREESTANDING */

/* ════════════════════════════════════════════════════════════════════════════
   IMPL_VEC_ARENA_ALLOC — arena allocation constructor
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Allocates a vector buffer from an arena with fixed capacity
 *
 * Generated function signature:
 * ```c
 * VecType fn_alloc(borrowed(Arena*) arena, usize capacity);
 * ```
 *
 * @pre arena != NULL and initialized via arena_init()
 * @pre capacity <= CANON_VEC_MAX_CAPACITY / sizeof(type)
 *
 * @post On success: result.items points into arena, result.capacity == capacity
 * @post On failure (insufficient arena space or overflow): returns fn_empty()
 *
 * @note Buffer lifetime is tied to the arena — no free() required.
 * @note Capacity is FIXED — arena-backed vectors cannot grow.
 *
 * Lifetime (CANON_LIFETIME_DEBUG): routes through fn_init, which opens the
 * lifetime. Note that the vec's own lifetime is independent of the arena's
 * lifetime — a borrow that captured this vec's ID will trip if the vec is
 * destroyed (freed/cleared+swapped), but NOT automatically if the arena is
 * reset out from under it. Cross-module reset is documented caller error.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(capacity * sizeof(type)) consumed from arena
 */
/* NOLINTBEGIN(bugprone-macro-parentheses): MISRA-DEV-012 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_ARENA_ALLOC(linkage, VecType, fn_alloc, fn_empty, fn_init, type) \
/*@ requires arena == \null || arena_invariant(arena);                           \
    assigns *arena;                                                              \
    ensures \result.len == 0;                                                    \
    ensures arena == \null ==> \result.items == \null;                           \
    ensures capacity == 0 ==> \result.items == \null;                            \
    ensures capacity > CANON_VEC_MAX_CAPACITY / sizeof(*\result.items) ==> \result.items == \null; \
    ensures \result.items == \null <==> \result.capacity == 0;                    \
    ensures \result.items != \null ==>                                           \
    \result.capacity == capacity                                                 \
    && \valid(\result.items + (0 .. capacity - 1)); */                           \
linkage VecType fn_alloc(borrowed(Arena*) arena, usize capacity) { \
    if (!arena || capacity == 0) { return (fn_empty)(); } \
    if (capacity > CANON_VEC_MAX_CAPACITY / sizeof(type)) { \
        return (fn_empty)(); \
    } \
    usize total_bytes; \
    if (!checked_mul(capacity, (usize)sizeof(type), &total_bytes)) { \
        return (fn_empty)(); \
    } \
    type* buf = (type*)arena_alloc(arena, total_bytes); \
    if (!buf) { return (fn_empty)(); } \
    return (fn_init)(buf, capacity); \
}
/* NOLINTEND(bugprone-macro-parentheses) */

/* ════════════════════════════════════════════════════════════════════════════
   Query functions
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Returns the current number of elements
 *
 * Generated function signature:
 * ```c
 * usize fn(borrowed(const VecType*) v);
 * ```
 *
 * @post Returns 0 if v == NULL
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_VEC_LEN(linkage, VecType, fn) \
/*@ requires v == \null || (\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))); \
    assigns \nothing;                                                            \
    ensures \result == (v == \null ? 0 : v->len); */                             \
linkage usize fn(borrowed(const VecType*) v) { \
    return v ? v->len : 0; \
}

/**
 * @brief Returns the maximum number of elements
 *
 * Generated function signature:
 * ```c
 * usize fn(borrowed(const VecType*) v);
 * ```
 *
 * @post Returns 0 if v == NULL
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_VEC_CAPACITY(linkage, VecType, fn) \
/*@ requires v == \null || (\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))); \
    assigns \nothing;                                                            \
    ensures \result == (v == \null ? 0 : v->capacity); */                        \
linkage usize fn(borrowed(const VecType*) v) { \
    return v ? v->capacity : 0; \
}

/**
 * @brief Returns remaining free slots (capacity - len)
 *
 * Generated function signature:
 * ```c
 * usize fn(borrowed(const VecType*) v);
 * ```
 *
 * @post Returns 0 if v == NULL
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_VEC_REMAINING(linkage, VecType, fn) \
/*@ requires v == \null || (\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))); \
    assigns \nothing;                                                            \
    ensures v == \null ==> \result == 0;                                         \
    ensures v != \null ==> \result == v->capacity - v->len; */                   \
linkage usize fn(borrowed(const VecType*) v) { \
    return v ? (v->capacity - v->len) : 0; \
}

/**
 * @brief Returns true if the vector has no elements
 *
 * Generated function signature:
 * ```c
 * bool fn(borrowed(const VecType*) v);
 * ```
 *
 * @post Returns true if v == NULL
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_VEC_IS_EMPTY(linkage, VecType, fn) \
/*@ requires v == \null || (\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))); \
    assigns \nothing;                                                            \
    ensures \result <==> (v == \null || v->len == 0); */                         \
linkage bool fn(borrowed(const VecType*) v) { \
    return !v || v->len == 0; \
}

/**
 * @brief Returns true if the vector is at capacity
 *
 * Generated function signature:
 * ```c
 * bool fn(borrowed(const VecType*) v);
 * ```
 *
 * @post Returns true if v == NULL
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_VEC_IS_FULL(linkage, VecType, fn) \
/*@ requires v == \null || (\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))); \
    assigns \nothing;                                                            \
    ensures \result <==> (v == \null || v->len >= v->capacity); */               \
linkage bool fn(borrowed(const VecType*) v) { \
    return !v || v->len >= v->capacity; \
}

/* ════════════════════════════════════════════════════════════════════════════
   Element access
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Copies element at index into *out (bounds-checked)
 *
 * Generated function signature:
 * ```c
 * bool fn(borrowed(const VecType*) v, usize i, borrowed(type*) out);
 * ```
 *
 * @pre out, if non-NULL, does not point into v's buffer (VERIFY-039 G1)
 * @pre out, if non-NULL, does not overlap the vector (VERIFY-039 G4)
 *
 * @post *out is set if return is true
 * @post Returns false if v == NULL, out == NULL, or i >= v->len
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_VEC_GET(linkage, VecType, fn, type) \
/*@ requires v == \null || (\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))); \
    requires out == \null || \valid(out);                                        \
    requires (v != \null && out != \null) ==>                                    \
    \separated(out, v->items + (0 .. v->capacity - 1))                           \
    && \separated(out, v);                                                       \
    assigns *out;                                                                \
    behavior hit:                                                                \
    assumes v != \null && out != \null && i < v->len;                            \
    assigns *out;                                                                \
    ensures \result == \true;                                                    \
    ensures *out == v->items[i];                                                 \
    behavior miss:                                                               \
    assumes v == \null || out == \null || (v != \null && i >= v->len);           \
    assigns \nothing;                                                            \
    ensures \result == \false;                                                   \
    ensures unchanged: out != \null ==> *out == \old(*out);                      \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage bool fn(borrowed(const VecType*) v, usize i, borrowed(type*) out) { \
    if (!v || !out || i >= v->len) { return false; } \
    *out = v->items[i]; \
    return true; \
}

/**
 * @brief Returns element at index as Option<type>
 *
 * Generated function signature:
 * ```c
 * OptionType fn(borrowed(const VecType*) v, usize i);
 * ```
 *
 * @post Returns None if v == NULL or i >= v->len
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_VEC_GET_OPTION(linkage, VecType, fn, OptionType, fn_some, fn_none, type) \
/*@ requires v == \null || (\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))); \
    assigns \nothing;                                                            \
    behavior hit:                                                                \
    assumes v != \null && i < v->len;                                            \
    ensures \result.has_value == \true;                                          \
    ensures \result.value == v->items[i];                                        \
    behavior miss:                                                               \
    assumes v == \null || (v != \null && i >= v->len);                           \
    ensures \result.has_value == \false;                                         \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage OptionType fn(borrowed(const VecType*) v, usize i) { \
    if (!v || i >= v->len) { return fn_none(); } \
    return fn_some(v->items[i]); \
}

/**
 * @brief Returns element at index without bounds checking
 *
 * Generated function signature:
 * ```c
 * type fn(borrowed(const VecType*) v, usize i);
 * ```
 *
 * @pre v != NULL
 * @pre v->items != NULL
 * @pre i < v->len — caller must guarantee this
 *
 * @note Preconditions checked via ensure_msg() in debug builds only.
 *       Undefined behavior in release builds if violated.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_VEC_GET_UNCHECKED(linkage, VecType, fn, type) \
/*@ requires (\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))); \
    requires i < v->len;                                                         \
    assigns \nothing;                                                            \
    ensures \result == v->items[i]; */                                           \
linkage type fn(borrowed(const VecType*) v, usize i) { \
    ensure_msg(v != NULL,        CANON_QUOTE_(fn) ": v cannot be NULL"); \
    ensure_msg(v->items != NULL, CANON_QUOTE_(fn) ": v->items cannot be NULL"); \
    ensure_msg(i < v->len,       CANON_QUOTE_(fn) ": index out of bounds"); \
    return v->items[i]; \
}

/**
 * @brief Returns a borrowed pointer to the element at index (bounds-checked via ensure)
 *
 * Generated function signature:
 * ```c
 * borrowed(type*) fn(borrowed(const VecType*) v, usize i);
 * ```
 *
 * @pre v != NULL
 * @pre i < v->len
 *
 * @note Use for in-place mutation. Pointer is invalidated by any modification.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_AT(linkage, VecType, fn, type) \
/*@ requires (\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))); \
    requires i < v->len;                                                         \
    assigns \nothing;                                                            \
    ensures \result == v->items + i; */                                          \
linkage borrowed(type*) fn(borrowed(const VecType*) v, usize i) { \
    ensure_msg(v != NULL,  CANON_QUOTE_(fn) ": v cannot be NULL"); \
    ensure_msg(i < v->len, CANON_QUOTE_(fn) ": index out of bounds"); \
    return &v->items[i]; \
}

/**
 * @brief Sets element at index (bounds-checked)
 *
 * Generated function signature:
 * ```c
 * bool fn(borrowed(VecType*) v, usize i, type val);
 * ```
 *
 * @pre the vector, if v is non-NULL, does not overlap its own buffer (VERIFY-039 G4)
 *
 * @post Returns false if v == NULL or i >= v->len
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_SET(linkage, VecType, fn, type) \
/*@ requires v == \null || ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    assigns v->items[0 .. v->capacity - 1];                                      \
    behavior hit:                                                                \
    assumes v != \null && i < v->len;                                            \
    assigns v->items[i];                                                         \
    ensures \result == \true;                                                    \
    ensures v->items[i] == val;                                                  \
    ensures \forall integer k; 0 <= k < v->len && k != i                         \
    ==> v->items[k] == \old(v->items[k]);                                        \
    behavior miss:                                                               \
    assumes v == \null || (v != \null && i >= v->len);                           \
    assigns \nothing;                                                            \
    ensures \result == \false;                                                   \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage bool fn(borrowed(VecType*) v, usize i, type val) { \
    if (!v || i >= v->len) { return false; } \
    v->items[i] = val; \
    return true; \
}

/**
 * @brief Returns a borrowed pointer to the first element, or NULL if empty
 *
 * Generated function signature:
 * ```c
 * borrowed(type*) fn(borrowed(const VecType*) v);
 * ```
 *
 * @post Returns NULL if v == NULL or v->len == 0
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_FIRST(linkage, VecType, fn, type) \
/*@ requires v == \null || (\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))); \
    assigns \nothing;                                                            \
    ensures (v != \null && v->len > 0) ==> \result == v->items;                  \
    ensures (v == \null || v->len == 0) ==> \result == \null; */                 \
linkage borrowed(type*) fn(borrowed(const VecType*) v) { \
    return (v && v->len > 0) ? &v->items[0] : NULL; \
}

/**
 * @brief Returns a borrowed pointer to the last element, or NULL if empty
 *
 * Generated function signature:
 * ```c
 * borrowed(type*) fn(borrowed(const VecType*) v);
 * ```
 *
 * @post Returns NULL if v == NULL or v->len == 0
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_LAST(linkage, VecType, fn, type) \
/*@ requires v == \null || (\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))); \
    assigns \nothing;                                                            \
    ensures (v != \null && v->len > 0) ==> \result == v->items + (v->len - 1);   \
    ensures (v == \null || v->len == 0) ==> \result == \null; */                 \
linkage borrowed(type*) fn(borrowed(const VecType*) v) { \
    return (v && v->len > 0) ? &v->items[v->len - 1] : NULL; \
}

/**
 * @brief Returns a borrowed pointer to the raw buffer
 *
 * Generated function signature:
 * ```c
 * borrowed(type*) fn(borrowed(const VecType*) v);
 * ```
 *
 * @post Returns NULL if v == NULL
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_DATA(linkage, VecType, fn, type) \
/*@ requires v == \null || (\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))); \
    assigns \nothing;                                                            \
    ensures v == \null ==> \result == \null;                                     \
    ensures v != \null ==> \result == v->items; */                               \
linkage borrowed(type*) fn(borrowed(const VecType*) v) { \
    return v ? v->items : NULL; \
}

/* ════════════════════════════════════════════════════════════════════════════
   Modification — push
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Appends one element, returns result__Bool_Error
 *
 * Generated function signature:
 * ```c
 * result__Bool_Error fn(borrowed(VecType*) v, type item);
 * ```
 *
 * @pre the vector, if v is non-NULL, does not overlap its own buffer (VERIFY-039 G4)
 *
 * @post Returns Err(ERR_INVALID_ARG)       if v == NULL or v->items == NULL
 * @post Returns Err(ERR_CAPACITY_EXCEEDED) if v->len >= v->capacity
 * @post On Ok: v->len incremented by 1, item stored at v->items[old_len]
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT touch lt. Fixed capacity means
 * no buffer relocation; existing borrows remain valid.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1) — no allocation
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_PUSH(linkage, VecType, fn, type) \
/*@ requires v == \null || ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    assigns v->len, v->items[0 .. v->capacity - 1];                              \
    behavior invalid:                                                            \
    assumes v == \null || (v != \null && v->items == \null);                     \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false && \result.val.err == ERR_INVALID_ARG;       \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    behavior full:                                                               \
    assumes v != \null && v->items != \null && v->len >= v->capacity;            \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false && \result.val.err == ERR_CAPACITY_EXCEEDED; \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    behavior ok:                                                                 \
    assumes v != \null && v->items != \null && v->len < v->capacity;             \
    assigns v->len, v->items[v->len];                                            \
    ensures \result.is_ok == \true;                                              \
    ensures v->len == \old(v->len) + 1;                                          \
    ensures v->items[\old(v->len)] == item;                                      \
    ensures \forall integer k; 0 <= k < \old(v->len)                             \
    ==> v->items[k] == \old(v->items[k]);                                        \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage result__Bool_Error fn(borrowed(VecType*) v, type item) { \
    if (!v || !v->items) { return result__Bool_Error_err(ERR_INVALID_ARG); } \
    if (v->len >= v->capacity) { return result__Bool_Error_err(ERR_CAPACITY_EXCEEDED); } \
    v->items[v->len++] = item; \
    return result__Bool_Error_ok(true); \
}

/**
 * @brief Appends one element, returns bool (no Result overhead)
 *
 * Generated function signature:
 * ```c
 * bool fn(borrowed(VecType*) v, type item);
 * ```
 *
 * @pre the vector, if v is non-NULL, does not overlap its own buffer (VERIFY-039 G4)
 *
 * @post Returns false if v == NULL, v->items == NULL, or v is full
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_TRY_PUSH(linkage, VecType, fn, type) \
/*@ requires v == \null || ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    assigns v->len, v->items[0 .. v->capacity - 1];                              \
    behavior refuse:                                                             \
    assumes v == \null || (v != \null && (v->items == \null || v->len >= v->capacity)); \
    assigns \nothing;                                                            \
    ensures \result == \false;                                                   \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    behavior ok:                                                                 \
    assumes v != \null && v->items != \null && v->len < v->capacity;             \
    assigns v->len, v->items[v->len];                                            \
    ensures \result == \true;                                                    \
    ensures v->len == \old(v->len) + 1;                                          \
    ensures v->items[\old(v->len)] == item;                                      \
    ensures \forall integer k; 0 <= k < \old(v->len)                             \
    ==> v->items[k] == \old(v->items[k]);                                        \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage bool fn(borrowed(VecType*) v, type item) { \
    if (!v || !v->items || v->len >= v->capacity) { return false; } \
    v->items[v->len++] = item; \
    return true; \
}

/**
 * @brief Appends one element without any checking (fast path)
 *
 * Generated function signature:
 * ```c
 * void fn(borrowed(VecType*) v, type item);
 * ```
 *
 * @pre v != NULL
 * @pre v->items != NULL
 * @pre v->len < v->capacity — caller must guarantee this
 * @pre the vector does not overlap its own buffer (VERIFY-039 G4)
 *
 * @note Preconditions enforced by ensure_msg() in debug builds only.
 *       Undefined behavior in release builds if violated.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_PUSH_UNCHECKED(linkage, VecType, fn, type) \
/*@ requires ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    requires v->items != \null;                                                  \
    requires v->len < v->capacity;                                               \
    assigns v->len, v->items[v->len];                                            \
    ensures v->len == \old(v->len) + 1;                                          \
    ensures v->items[\old(v->len)] == item;                                      \
    ensures \forall integer k; 0 <= k < \old(v->len)                             \
    ==> v->items[k] == \old(v->items[k]); */                                     \
linkage void fn(borrowed(VecType*) v, type item) { \
    ensure_msg(v != NULL,            CANON_QUOTE_(fn) ": v cannot be NULL"); \
    ensure_msg(v->items != NULL,     CANON_QUOTE_(fn) ": v->items cannot be NULL"); \
    ensure_msg(v->len < v->capacity, CANON_QUOTE_(fn) ": vector is full"); \
    v->items[v->len++] = item; \
}

/* ════════════════════════════════════════════════════════════════════════════
   Modification — pop
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Removes and returns last element via result__Bool_Error
 *
 * Generated function signature:
 * ```c
 * result__Bool_Error fn(borrowed(VecType*) v, borrowed(type*) out);
 * ```
 *
 * @pre out, if non-NULL, does not point into v's buffer (VERIFY-039 G1)
 * @pre out, if non-NULL, does not overlap the vector (VERIFY-039 G4)
 * @pre the vector, if v is non-NULL, does not overlap its own buffer (VERIFY-039 G4)
 *
 * @post Returns Err(ERR_INVALID_ARG)   if v == NULL, out == NULL, or v->items == NULL
 * @post Returns Err(ERR_EMPTY)         if v->len == 0
 * @post On Ok: v->len decremented by 1, *out holds removed element
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT touch lt. In-place mutation only.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_POP(linkage, VecType, fn, type) \
/*@ requires v == \null || ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    requires out == \null || \valid(out);                                        \
    requires (v != \null && out != \null) ==>                                    \
    \separated(out, v->items + (0 .. v->capacity - 1))                           \
    && \separated(out, v);                                                       \
    assigns v->len, *out;                                                        \
    behavior invalid:                                                            \
    assumes v == \null || out == \null || (v != \null && v->items == \null);     \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false && \result.val.err == ERR_INVALID_ARG;       \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: out != \null ==> *out == \old(*out);                      \
    behavior empty:                                                              \
    assumes v != \null && out != \null && v->items != \null && v->len == 0;      \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false && \result.val.err == ERR_EMPTY;             \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: out != \null ==> *out == \old(*out);                      \
    behavior ok:                                                                 \
    assumes v != \null && out != \null && v->items != \null && v->len > 0;       \
    assigns v->len, *out;                                                        \
    ensures \result.is_ok == \true;                                              \
    ensures v->len == \old(v->len) - 1;                                          \
    ensures *out == \old(v->items[v->len - 1]);                                  \
    ensures \forall integer k; 0 <= k < v->len                                   \
    ==> v->items[k] == \old(v->items[k]);                                        \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage result__Bool_Error fn(borrowed(VecType*) v, borrowed(type*) out) { \
    if (!v || !out || !v->items) { return result__Bool_Error_err(ERR_INVALID_ARG); } \
    if (v->len == 0) { return result__Bool_Error_err(ERR_EMPTY); }         \
    *out = v->items[--v->len]; \
    return result__Bool_Error_ok(true); \
}

/**
 * @brief Removes and returns last element as Option<type>
 *
 * Generated function signature:
 * ```c
 * OptionType fn(borrowed(VecType*) v);
 * ```
 *
 * @pre the vector, if v is non-NULL, does not overlap its own buffer (VERIFY-039 G4)
 *
 * @post Returns None if v == NULL, v->items == NULL, or v->len == 0
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_POP_OPTION(linkage, VecType, fn, fn_pop, OptionType, fn_some, fn_none, fn_result_is_ok, type) \
/*@ requires v == \null || ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    assigns v->len;                                                              \
    behavior some:                                                               \
    assumes v != \null && v->items != \null && v->len > 0;                       \
    assigns v->len;                                                              \
    ensures \result.has_value == \true;                                          \
    ensures \result.value == \old(v->items[v->len - 1]);                         \
    ensures v->len == \old(v->len) - 1;                                          \
    behavior none:                                                               \
    assumes v == \null || (v != \null && (v->items == \null || v->len == 0));    \
    ensures \result.has_value == \false;                                         \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage OptionType fn(borrowed(VecType*) v) { \
    type out = CANON_ZERO_INIT_; \
    if ((fn_result_is_ok)((fn_pop)(v, &out))) { \
        return (fn_some)(out); } \
    return (fn_none)(); \
}

/**
 * @brief Resets length to 0 (does not zero memory)
 *
 * Generated function signature:
 * ```c
 * void fn(borrowed(VecType*) v);
 * ```
 *
 * @pre the vector, if v is non-NULL, does not overlap its own buffer (VERIFY-039 G4)
 *
 * @note NULL-safe — does nothing if v == NULL
 * @note Memory contents are not zeroed. For sensitive data, zero manually first.
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT touch lt. The buffer is unchanged
 * and existing borrows to addresses in [0, old_len) still point at valid
 * memory. The substrate does not catch use-of-removed-element — that bug
 * class is out of scope (matches dynvec contract).
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
#define IMPL_VEC_CLEAR(linkage, VecType, fn) \
/*@ requires v == \null || ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    assigns v->len;                                                              \
    behavior null:                                                               \
    assumes v == \null;                                                          \
    assigns \nothing;                                                            \
    behavior live:                                                               \
    assumes v != \null;                                                          \
    assigns v->len;                                                              \
    ensures v->len == 0;                                                         \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage void fn(borrowed(VecType*) v) { \
    if (v) { v->len = 0; } \
}

/* ════════════════════════════════════════════════════════════════════════════
   Modification — insert / remove
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Inserts element at index i, shifting elements right
 *
 * Generated function signature:
 * ```c
 * result__Bool_Error fn(borrowed(VecType*) v, usize i, type item);
 * ```
 *
 * @pre the vector, if v is non-NULL, does not overlap its own buffer (VERIFY-039 G4)
 *
 * @post Returns Err(ERR_INVALID_ARG)       if v or v->items is NULL
 * @post Returns Err(ERR_OUT_OF_RANGE)      if i > v->len
 * @post Returns Err(ERR_CAPACITY_EXCEEDED) if v->len >= v->capacity
 * @post On Ok: element at i is item, elements [i..old_len) shifted right by 1
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT touch lt. Buffer is unchanged.
 *
 * Performance:
 * - Time:  O(n) — shifts up to n elements right
 * - Space: O(1) — no allocation
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_INSERT(linkage, VecType, fn, type) \
/*@ requires v == \null || ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    assigns v->len, v->items[0 .. v->capacity - 1];                              \
    behavior invalid:                                                            \
    assumes v == \null || (v != \null && v->items == \null);                     \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false && \result.val.err == ERR_INVALID_ARG;       \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    behavior out_of_range:                                                       \
    assumes v != \null && v->items != \null && i > v->len;                       \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false && \result.val.err == ERR_OUT_OF_RANGE;      \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    behavior full:                                                               \
    assumes v != \null && v->items != \null && i <= v->len && v->len >= v->capacity; \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false && \result.val.err == ERR_CAPACITY_EXCEEDED; \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    behavior ok:                                                                 \
    assumes v != \null && v->items != \null && i <= v->len && v->len < v->capacity; \
    assigns v->len, v->items[i .. v->len];                                       \
    ensures \result.is_ok == \true;                                              \
    ensures v->len == \old(v->len) + 1;                                          \
    ensures v->items[i] == item;                                                 \
    ensures \forall integer k; 0 <= k < i                                        \
    ==> v->items[k] == \old(v->items[k]);                                        \
    ensures \forall integer k; i < k <= \old(v->len)                             \
    ==> v->items[k] == \old(v->items[k - 1]);                                    \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage result__Bool_Error fn(borrowed(VecType*) v, usize i, type item) { \
    if (!v || !v->items) { return result__Bool_Error_err(ERR_INVALID_ARG); }   \
    if (i > v->len) { return result__Bool_Error_err(ERR_OUT_OF_RANGE); }        \
    if (v->len >= v->capacity) { return result__Bool_Error_err(ERR_CAPACITY_EXCEEDED); } \
    if (i < v->len) { \
        mem_move(&v->items[i + 1], &v->items[i], (v->len - i) * sizeof(type)); \
    } \
    v->items[i] = item; \
    v->len++; \
    return result__Bool_Error_ok(true); \
}

/**
 * @brief Removes element at index i, shifting elements left, returns via Result
 *
 * Generated function signature:
 * ```c
 * result__Bool_Error fn(borrowed(VecType*) v, usize i, borrowed(type*) out);
 * ```
 *
 * @pre out, if non-NULL, does not point into v's buffer (VERIFY-039 G1)
 * @pre out, if non-NULL, does not overlap the vector (VERIFY-039 G4)
 * @pre the vector, if v is non-NULL, does not overlap its own buffer (VERIFY-039 G4)
 *
 * @post Returns Err(ERR_INVALID_ARG)   if v, v->items, or out is NULL
 * @post Returns Err(ERR_EMPTY)         if v->len == 0
 * @post Returns Err(ERR_OUT_OF_RANGE)  if i >= v->len
 * @post On Ok: *out holds removed element, elements [i+1..len) shifted left by 1
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT touch lt. Buffer is unchanged.
 *
 * Performance:
 * - Time:  O(n) — shifts up to n elements left
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_REMOVE(linkage, VecType, fn, type) \
/*@ requires v == \null || ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    requires out == \null || \valid(out);                                        \
    requires (v != \null && out != \null) ==>                                    \
    \separated(out, v->items + (0 .. v->capacity - 1))                           \
    && \separated(out, v);                                                       \
    assigns v->len, *out, v->items[0 .. v->capacity - 1];                        \
    behavior invalid:                                                            \
    assumes v == \null || out == \null || (v != \null && v->items == \null);     \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false && \result.val.err == ERR_INVALID_ARG;       \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    ensures unchanged: out != \null ==> *out == \old(*out);                      \
    behavior empty:                                                              \
    assumes v != \null && out != \null && v->items != \null && v->len == 0;      \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false && \result.val.err == ERR_EMPTY;             \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    ensures unchanged: out != \null ==> *out == \old(*out);                      \
    behavior out_of_range:                                                       \
    assumes v != \null && out != \null && v->items != \null                      \
    && v->len > 0 && i >= v->len;                                                \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false && \result.val.err == ERR_OUT_OF_RANGE;      \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    ensures unchanged: out != \null ==> *out == \old(*out);                      \
    behavior ok:                                                                 \
    assumes v != \null && out != \null && v->items != \null && i < v->len;       \
    assigns v->len, *out, v->items[i .. v->len - 1];                             \
    ensures \result.is_ok == \true;                                              \
    ensures *out == \old(v->items[i]);                                           \
    ensures v->len == \old(v->len) - 1;                                          \
    ensures \forall integer k; 0 <= k < i                                        \
    ==> v->items[k] == \old(v->items[k]);                                        \
    ensures \forall integer k; i <= k < v->len                                   \
    ==> v->items[k] == \old(v->items[k + 1]);                                    \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage result__Bool_Error fn(borrowed(VecType*) v, usize i, borrowed(type*) out) { \
    if (!v || !v->items || !out) { return result__Bool_Error_err(ERR_INVALID_ARG); } \
    if (v->len == 0) { return result__Bool_Error_err(ERR_EMPTY); }                 \
    if (i >= v->len) { return result__Bool_Error_err(ERR_OUT_OF_RANGE); }         \
    *out = v->items[i]; \
    if (i < v->len - 1) { \
        mem_move(&v->items[i], &v->items[i + 1], (v->len - i - 1) * sizeof(type)); \
    } \
    v->len--; \
    return result__Bool_Error_ok(true); \
}

/**
 * @brief Removes element at index i, returns as Option<type>
 *
 * Generated function signature:
 * ```c
 * OptionType fn(borrowed(VecType*) v, usize i);
 * ```
 *
 * @pre the vector, if v is non-NULL, does not overlap its own buffer (VERIFY-039 G4)
 *
 * @post Returns None if v == NULL, v->items == NULL, v->len == 0, or i >= v->len
 *
 * Performance:
 * - Time:  O(n)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_REMOVE_OPTION(linkage, VecType, fn, fn_remove, OptionType, fn_some, fn_none, fn_result_is_ok, type) \
/*@ requires v == \null || ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    assigns v->len, v->items[0 .. v->capacity - 1];                              \
    behavior some:                                                               \
    assumes v != \null && v->items != \null && i < v->len;                       \
    assigns v->len, v->items[0 .. v->capacity - 1];                              \
    ensures \result.has_value == \true;                                          \
    ensures \result.value == \old(v->items[i]);                                  \
    ensures v->len == \old(v->len) - 1;                                          \
    ensures rest: \forall integer k; 0 <= k < i                                  \
        ==> v->items[k] == \old(v->items[k]);                                    \
    ensures rest: \forall integer k; i <= k < v->len                             \
        ==> v->items[k] == \old(v->items[k + 1]);                                \
    behavior none:                                                               \
    assumes v == \null || (v != \null && (v->items == \null || i >= v->len));    \
    ensures \result.has_value == \false;                                         \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage OptionType fn(borrowed(VecType*) v, usize i) { \
    type out = CANON_ZERO_INIT_; \
    if ((fn_result_is_ok)((fn_remove)(v, i, &out))) { \
        return (fn_some)(out); } \
    return (fn_none)(); \
}

/* ════════════════════════════════════════════════════════════════════════════
   Bulk operations
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Appends count elements from src array
 *
 * Generated function signature:
 * ```c
 * result__Bool_Error fn(borrowed(VecType*) v, borrowed(const type*) src, usize count);
 * ```
 *
 * @pre the vector, if v is non-NULL, does not overlap its own buffer (VERIFY-039 G4)
 * @pre if v, v->items and src are non-NULL and v->len + count, computed
 *      without overflow, is at most v->capacity, src's count elements
 *      overlap neither v's buffer (VERIFY-018 F1) nor the vector
 *      (VERIFY-039 G9)
 *
 * @post Returns Err(ERR_INVALID_ARG)       if v, v->items, or src is NULL
 * @post Returns Err(ERR_OVERFLOW)          if v->len + count overflows usize
 * @post Returns Err(ERR_CAPACITY_EXCEEDED) if total > v->capacity
 * @post On Ok: v->len increased by count, elements copied from src, the
 *       buffer's other elements unchanged
 *
 * Performance:
 * - Time:  O(count)
 * - Space: O(1) — no allocation, copies into existing buffer
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_APPEND_ARRAY(linkage, VecType, fn, type) \
/*@ requires v == \null || ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    requires (v != \null && v->items != \null && src != \null                    \
    && v->len + count <= v->capacity) ==>                                        \
    \valid_read(src + (0 .. count - 1));                                         \
    requires (v != \null && v->items != \null && src != \null                    \
    && v->len + count <= v->capacity) ==>                                        \
    \separated(src + (0 .. count - 1),                                           \
    v->items + (0 .. v->capacity - 1))                                           \
    && \separated(src + (0 .. count - 1), v);                                    \
    assigns v->len, v->items[0 .. v->capacity - 1];                              \
    behavior invalid:                                                            \
    assumes v == \null || src == \null || (v != \null && v->items == \null);     \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false && \result.val.err == ERR_INVALID_ARG;       \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    behavior overflow:                                                           \
    assumes v != \null && v->items != \null && src != \null                      \
    && v->len + count > CANON_USIZE_MAX;                                         \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false && \result.val.err == ERR_OVERFLOW;          \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    behavior too_big:                                                            \
    assumes v != \null && v->items != \null && src != \null                      \
    && v->len + count <= CANON_USIZE_MAX                                         \
    && v->len + count > v->capacity;                                             \
    assigns \nothing;                                                            \
    ensures \result.is_ok == \false && \result.val.err == ERR_CAPACITY_EXCEEDED; \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    behavior ok:                                                                 \
    assumes v != \null && v->items != \null && src != \null                      \
    && v->len + count <= v->capacity;                                            \
    assigns v->len, v->items[v->len .. v->len + count - 1];                      \
    ensures \result.is_ok == \true;                                              \
    ensures v->len == \old(v->len) + count;                                      \
    ensures \forall integer k; 0 <= k < \old(v->len)                             \
    ==> v->items[k] == \old(v->items[k]);                                        \
    ensures \forall integer k; 0 <= k < count                                    \
    ==> v->items[\old(v->len) + k] == src[k];                                    \
    ensures \forall integer k; \old(v->len) + count <= k < v->capacity           \
    ==> v->items[k] == \old(v->items[k]);                                        \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage result__Bool_Error fn(borrowed(VecType*) v, borrowed(const type*) src, usize count) { \
    if (!v || !v->items || !src) { return result__Bool_Error_err(ERR_INVALID_ARG); } \
    usize total; \
    if (!checked_add(v->len, count, &total)) { \
        return result__Bool_Error_err(ERR_OVERFLOW); } \
    if (total > v->capacity) { \
        return result__Bool_Error_err(ERR_CAPACITY_EXCEEDED); } \
    mem_copy(&v->items[v->len], src, count * sizeof(type)); \
    v->len = total; \
    return result__Bool_Error_ok(true); \
}

/**
 * @brief Appends count elements from src (alias for append_array)
 *
 * Generated function signature:
 * ```c
 * result__Bool_Error fn(borrowed(VecType*) v, borrowed(const type*) src, usize count);
 * ```
 *
 * @pre the vector, if v is non-NULL, does not overlap its own buffer (VERIFY-039 G4)
 * @pre if v, v->items and src are non-NULL and v->len + count, computed
 *      without overflow, is at most v->capacity, src's count elements
 *      overlap neither v's buffer (VERIFY-018 F1) nor the vector
 *      (VERIFY-039 G9)
 *
 * @sa IMPL_VEC_APPEND_ARRAY — identical semantics
 *
 * Performance:
 * - Time:  O(count)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_EXTEND(linkage, VecType, fn, fn_append_array, type) \
/*@ requires v == \null || ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    requires (v != \null && v->items != \null && src != \null                    \
    && v->len + count <= v->capacity) ==>                                        \
    \valid_read(src + (0 .. count - 1));                                         \
    requires (v != \null && v->items != \null && src != \null                    \
    && v->len + count <= v->capacity) ==>                                        \
    \separated(src + (0 .. count - 1),                                           \
    v->items + (0 .. v->capacity - 1))                                           \
    && \separated(src + (0 .. count - 1), v);                                    \
    assigns v->len, v->items[0 .. v->capacity - 1];                              \
    behavior invalid:                                                            \
    assumes v == \null || src == \null || (v != \null && v->items == \null);     \
    ensures \result.is_ok == \false && \result.val.err == ERR_INVALID_ARG;       \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    behavior overflow:                                                           \
    assumes v != \null && v->items != \null && src != \null                      \
    && v->len + count > CANON_USIZE_MAX;                                         \
    ensures \result.is_ok == \false && \result.val.err == ERR_OVERFLOW;          \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    behavior too_big:                                                            \
    assumes v != \null && v->items != \null && src != \null                      \
    && v->len + count <= CANON_USIZE_MAX                                         \
    && v->len + count > v->capacity;                                             \
    ensures \result.is_ok == \false && \result.val.err == ERR_CAPACITY_EXCEEDED; \
    ensures unchanged: v != \null ==> v->len == \old(v->len);                    \
    ensures unchanged: v != \null ==> \forall integer k; 0 <= k < v->len         \
        ==> v->items[k] == \old(v->items[k]);                                    \
    behavior ok:                                                                 \
    assumes v != \null && v->items != \null && src != \null                      \
    && v->len + count <= v->capacity;                                            \
    ensures \result.is_ok == \true;                                              \
    ensures v->len == \old(v->len) + count;                                      \
    ensures \forall integer k; 0 <= k < count                                    \
    ==> v->items[\old(v->len) + k] == src[k];                                    \
    ensures \forall integer k; 0 <= k < \old(v->len)                             \
    ==> v->items[k] == \old(v->items[k]);                                        \
    ensures \forall integer k; \old(v->len) + count <= k < v->capacity           \
    ==> v->items[k] == \old(v->items[k]);                                        \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage result__Bool_Error fn(borrowed(VecType*) v, borrowed(const type*) src, usize count) { \
    return (fn_append_array)(v, src, count); \
}

/**
 * @brief Appends value repeated count times (up to remaining capacity)
 *
 * Generated function signature:
 * ```c
 * void fn(borrowed(VecType*) v, type value, usize count);
 * ```
 *
 * @pre the vector, if v is non-NULL, does not overlap its own buffer (VERIFY-039 G4)
 *
 * @note Silently fills min(count, remaining) elements — does not error on overflow.
 *       If strict filling is required, check remaining() before calling.
 * @note NULL-safe — does nothing if v == NULL or v->items == NULL
 *
 * Performance:
 * - Time:  O(min(count, remaining))
 * - Space: O(1)
 */
/* The loop speaks of the vector as it came (\at(., Pre)), and says that a slot
   is no part of it. Where a struct's field has the type of the length, as a u32
   at 32 bits, WP keeps the two in one memory, and the slot that is written could
   else be the length (VERIFY-451). */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_FILL(linkage, VecType, fn, type) \
/*@ requires v == \null || ((\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))) && \valid(v) && (v->capacity > 0 ==> \valid(v->items + (0 .. v->capacity - 1))) && \separated(v, v->items + (0 .. v->capacity - 1))); \
    assigns v->len, v->items[0 .. v->capacity - 1];                              \
    behavior skip:                                                               \
    assumes v == \null || (v != \null && v->items == \null);                     \
    assigns \nothing;                                                            \
    behavior live:                                                               \
    assumes v != \null && v->items != \null;                                     \
    assigns v->len, v->items[v->len .. v->capacity - 1];                         \
    ensures v->len == \old(v->len)                                               \
    + \min(count, (usize)(\old(v->capacity) - \old(v->len)));                    \
    ensures \forall integer k; \old(v->len) <= k < v->len                        \
    ==> v->items[k] == value;                                                    \
    ensures \forall integer k; 0 <= k < \old(v->len)                             \
    ==> v->items[k] == \old(v->items[k]);                                        \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage void fn(borrowed(VecType*) v, type value, usize count) { \
    if (!v || !v->items) { return; } \
    usize remaining = v->capacity - v->len; \
    usize to_fill   = (count < remaining) ? count : remaining; \
    /*@ assert apart: \separated(v, v->items + (v->len .. v->len + to_fill - 1)); */ \
    /*@ loop invariant 0 <= i <= to_fill;                                        \
        loop invariant kept: v->len == \at(v->len, Pre) && v->items == \at(v->items, Pre) \
        && v->capacity == \at(v->capacity, Pre);                                 \
        loop invariant \forall integer k; v->len <= k < v->len + i               \
        ==> v->items[k] == value;                                                \
        loop assigns i, v->items[\at(v->len, Pre) .. \at(v->len, Pre) + to_fill - 1]; \
        loop variant to_fill - i; */                                             \
    for (usize i = 0; i < to_fill; i++) { \
        /*@ assert slot: \separated(v, v->items + (v->len + i)); */ \
        v->items[v->len + i] = value; \
    } \
    v->len += to_fill; \
}

/**
 * @brief Swaps two vectors in O(1) by exchanging their struct values
 *
 * Generated function signature:
 * ```c
 * void fn(borrowed(VecType*) a, borrowed(VecType*) b);
 * ```
 *
 * @pre a != NULL
 * @pre b != NULL
 * @pre a == b, or a and b do not overlap: two vecs that overlap in part
 *      cannot be exchanged by assignment (C11 6.5.16.1p3; VERIFY-040)
 *
 * Lifetime (CANON_LIFETIME_DEBUG): the struct copy exchanges the entire
 * VecType including the embedded lt field. After swap, &a->lt still
 * points at a's struct but contains b's former (id, open) pair.
 * A borrow that captured a's old id will read the new id (= b's old id)
 * and mismatch — the safety check fires correctly without an explicit
 * restamp call.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1) — struct copy on stack
 */
#define IMPL_VEC_SWAP(linkage, VecType, fn) \
/*@ requires \valid(a);                                                          \
    requires \valid(b);                                                          \
    requires a == b || \separated(a, b);                                         \
    assigns *a, *b;                                                              \
    ensures a->items == \old(b->items) && a->len == \old(b->len)                 \
    && a->capacity == \old(b->capacity);                                         \
    ensures b->items == \old(a->items) && b->len == \old(a->len)                 \
    && b->capacity == \old(a->capacity); */                                      \
linkage void fn(borrowed(VecType*) a, borrowed(VecType*) b) { \
    require_msg(a != NULL, CANON_QUOTE_(fn) ": a cannot be NULL"); \
    require_msg(b != NULL, CANON_QUOTE_(fn) ": b cannot be NULL"); \
    VecType tmp = *a; \
    *a = *b; \
    *b = tmp; \
}

/* ════════════════════════════════════════════════════════════════════════════
   Iterator
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Creates a forward iterator positioned at the first element
 *
 * Generated function signature:
 * ```c
 * IterType fn(borrowed(VecType*) v);
 * ```
 *
 * @note Invalidated by any modification to v.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1) — iterator is stack-allocated
 */
#define IMPL_VEC_ITER_INIT(linkage, IterType, fn, VecType) \
/*@ assigns \nothing;                                                            \
    ensures \result.vec == v && \result.index == 0; */                           \
linkage IterType fn(borrowed(VecType*) v) { \
    return CANON_VALUE_(IterType, v, 0);       \
}

/**
 * @brief Advances iterator and copies next element into *out
 *
 * Generated function signature:
 * ```c
 * bool fn(borrowed(IterType*) it, borrowed(type*) out);
 * ```
 *
 * @pre out, if non-NULL, does not point into the iterated vector's buffer (VERIFY-039 G1)
 * @pre out, if non-NULL, overlaps neither the iterator nor the vector (VERIFY-039 G4)
 *
 * @post Returns false when iteration is exhausted
 * @post *out is set on true return only
 *
 * Typical usage:
 * ```c
 * vec_int_iter it = vec_int_iter_init(&v);
 * int val;
 * while (vec_int_iter_next(&it, &val)) {
 *     // use val
 * }
 * ```
 *
 * Performance:
 * - Time:  O(1) per call
 * - Space: O(1)
 */
#define IMPL_VEC_ITER_NEXT(linkage, IterType, fn, type) \
/*@ requires it == \null || \valid(it);                                          \
    requires (it != \null && it->vec != \null) ==> (\valid_read(it->vec) && it->vec->len <= it->vec->capacity && it->vec->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*it->vec->items) && (it->vec->items == \null <==> it->vec->capacity == 0) && (it->vec->capacity > 0 ==> \valid_read(it->vec->items + (0 .. it->vec->capacity - 1)))); \
    requires out == \null || \valid(out);                                        \
    requires (it != \null && it->vec != \null && out != \null) ==>               \
    \separated(out, it->vec->items + (0 .. it->vec->capacity - 1))               \
    && \separated(out, it) && \separated(out, it->vec);                          \
    assigns it->index, *out;                                                     \
    behavior exhausted_or_invalid:                                               \
    assumes it == \null || out == \null                                          \
    || (it != \null && it->vec == \null)                                         \
    || (it != \null && it->vec != \null && it->index >= it->vec->len);           \
    assigns \nothing;                                                            \
    ensures \result == \false;                                                   \
    ensures unchanged: it != \null ==> it->index == \old(it->index);             \
    ensures unchanged: out != \null ==> *out == \old(*out);                      \
    behavior yield:                                                              \
    assumes it != \null && out != \null && it->vec != \null                      \
    && it->index < it->vec->len;                                                 \
    assigns it->index, *out;                                                     \
    ensures \result == \true;                                                    \
    ensures it->index == \old(it->index) + 1;                                    \
    ensures *out == it->vec->items[\old(it->index)];                             \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage bool fn(borrowed(IterType*) it, borrowed(type*) out) { \
    if (!it || !it->vec || !out) { return false; } \
    if (it->index >= it->vec->len) { return false; } \
    *out = it->vec->items[it->index++]; \
    return true; \
}

/* ════════════════════════════════════════════════════════════════════════════
   Slice
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Creates a zero-copy slice view of elements [start, end)
 *
 * Generated function signature:
 * ```c
 * SliceType fn(borrowed(VecType*) v, usize start, usize end);
 * ```
 *
 * @post result.items points into v's buffer at &v->items[start]
 * @post result.len == end - start
 * @post Returns empty slice (items=NULL, len=0) on invalid range, and of a
 *       vec without a buffer
 *
 * @note Invalidated by any modification to v.
 * @note Does not copy data — O(1) regardless of slice size.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1) — no allocation, pointer into existing buffer
 */
#define IMPL_VEC_SLICE_INIT(linkage, SliceType, fn, VecType, type) \
/*@ requires v == \null || (\valid_read(v) && v->len <= v->capacity && v->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*v->items) && (v->items == \null <==> v->capacity == 0) && (v->capacity > 0 ==> \valid_read(v->items + (0 .. v->capacity - 1)))); \
    assigns \nothing;                                                            \
    behavior invalid:                                                            \
    assumes v == \null || v->items == \null || start > end || end > v->len;      \
    ensures \result.items == \null && \result.len == 0;                          \
    behavior ok:                                                                 \
    assumes v != \null && v->items != \null && start <= end && end <= v->len;    \
    ensures \result.items == v->items + start;                                   \
    ensures \result.len == end - start;                                          \
    complete behaviors;                                                          \
    disjoint behaviors; */                                                       \
linkage SliceType fn(borrowed(VecType*) v, usize start, usize end) { \
    SliceType s = CANON_ZERO_INIT_; \
    if (!v || !v->items || start > end || end > v->len) { return s; } \
    s.items = &v->items[start]; \
    s.len   = end - start; \
    return s; \
}

/**
 * @brief Returns a borrowed pointer to slice element at index (debug-checked)
 *
 * Generated function signature:
 * ```c
 * borrowed(type*) fn(borrowed(const SliceType*) s, usize i);
 * ```
 *
 * @pre s != NULL
 * @pre i < s->len — caller must guarantee this
 *
 * @note Preconditions enforced by ensure_msg() in debug builds only.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1)
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define IMPL_VEC_SLICE_GET(linkage, SliceType, fn, type) \
/*@ requires (\valid_read(s) && (s->len > 0 ==> \valid_read(s->items + (0 .. s->len - 1)))); \
    requires i < s->len;                                                         \
    assigns \nothing;                                                            \
    ensures \result == s->items + i; */                                          \
linkage borrowed(type*) fn(borrowed(const SliceType*) s, usize i) { \
    ensure_msg(s != NULL,  CANON_QUOTE_(fn) ": s cannot be NULL"); \
    ensure_msg(i < s->len, CANON_QUOTE_(fn) ": index out of bounds"); \
    return &s->items[i]; \
}

#endif /* CANON_DATA_VEC_IMPL_H */
