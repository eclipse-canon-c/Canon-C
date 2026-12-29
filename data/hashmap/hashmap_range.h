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
 * @file hashmap_range.h
 * @brief Optional extension: collect hashmap keys or values into a vec
 *
 * Provides helpers that drain a hashmap's contents into caller-owned
 * vec instances, and a HASHMAP_FOR_EACH macro for ergonomic iteration.
 * Useful when you need a snapshot of keys or values for sorting, indexed
 * access, or passing to algo/ functions.
 *
 * This is an OPTIONAL extension. It is NOT included by hashmap.h by default.
 * Include it explicitly only when you need bulk collection operations.
 *
 * Dependencies:
 * ────────────────────────────────────────────────────────────────────────────
 * Requires data/vec/vec.h. The key and value vec types must be instantiated
 * with DEFINE_VEC before including this header:
 *
 *   DEFINE_VEC(static inline, u64)  →  vec_u64
 *   DEFINE_VEC(static inline, int)  →  vec_int
 *
 * Unlike hashmap_fmt.h, this extension does NOT require you to supply push
 * function names manually. They are derived directly from HASHMAP_KEY_TYPE
 * and HASHMAP_VAL_TYPE using the vec naming convention:
 *
 *   push fn = vec_<HASHMAP_KEY_TYPE>_push, e.g. vec_u64_push
 *
 * This works because DEFINE_VEC always generates functions with this exact
 * naming pattern. No HASHMAP_KEY_PUSH_FN or HASHMAP_VAL_PUSH_FN needed. So
 * the key and value types must each be a single identifier (typedef a
 * pointer or a qualified type first), as for DEFINE_VEC.
 *
 * Before VERIFY-054 this header did not compile: it pasted the macro names
 * themselves (vec_HASHMAP_KEY_TYPE), and passed push a pointer where vec
 * takes the element. No test included it. It is now tested, and it can be
 * included once per map (it has no include guard; HASHMAP_FOR_EACH is
 * defined once).
 *
 * Required user definitions (must be set before including this file):
 * ────────────────────────────────────────────────────────────────────────────
 * These must already be set (they are the same macros used for hashmap.h):
 *   HASHMAP_KEY_TYPE   — e.g. u64
 *   HASHMAP_VAL_TYPE   — e.g. int
 *   HASHMAP_FN(name)   — function prefix (from hashmap_mangle.h)
 *
 * And ensure the corresponding vec types have been instantiated, each after its
 * option:
 *   CANON_OPTION(u64)
 *   CANON_OPTION(int)
 *   DEFINE_VEC(static inline, u64)
 *   DEFINE_VEC(static inline, int)
 *
 * Note on result__Bool_Error:
 * ────────────────────────────────────────────────────────────────────────────
 * collect_keys and collect_values return result__Bool_Error (not
 * result_bool_Error) because CANON_RESULT(_Bool, Error) token-pastes to
 * result__Bool_Error in every standard: _Bool is pasted as written.
 *
 * Usage example:
 * ────────────────────────────────────────────────────────────────────────────
 * ```c
 * #include "semantics/option/option.h"
 * #include "data/vec/vec.h"
 * CANON_OPTION(u64)
 * CANON_OPTION(int)
 * DEFINE_VEC(static inline, u64)
 * DEFINE_VEC(static inline, int)
 *
 * #define HASHMAP_KEY_TYPE  u64
 * #define HASHMAP_VAL_TYPE  int
 * #define HASHMAP_HASH_FN   hash_u64
 * #define HASHMAP_EQ_FN     eq_u64
 * #include "data/hashmap/hashmap.h"
 * #include "data/hashmap/hashmap_range.h"
 *
 * // Collect all keys into a caller-owned vec
 * u64 key_buf[64];
 * vec_u64 keys = vec_u64_init(key_buf, 64);
 * result__Bool_Error r = hashmap_collect_keys(&my_map, &keys);
 *
 * // Collect all values into a caller-owned vec
 * int val_buf[64];
 * vec_int vals = vec_int_init(val_buf, 64);
 * result__Bool_Error r2 = hashmap_collect_values(&my_map, &vals);
 *
 * // Ergonomic iteration macro (no vec needed)
 * const u64* k;
 * const int* v;
 * HASHMAP_FOR_EACH(&my_map, k, v) {
 *     printf("%llu => %d\n", (unsigned long long)*k, *v);
 * }
 * ```
 *
 * @sa hashmap.h      — main entry point, must be included before this
 * @sa data/vec/vec.h — required dependency (DEFINE_VEC)
 */

/* No include guard (VERIFY-054): re-includable, one set of collect
   functions per map configuration, like hashmap.h. */

#include "hashmap_mangle.h"
#include "data/vec/vec.h"
#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/ownership.h"
#include "semantics/result/result.h"
#include "semantics/error.h"

/* ============================================================================
 * Validate required definitions
 * ========================================================================= */
#ifndef HASHMAP_KEY_TYPE
    #error "hashmap_range.h: HASHMAP_KEY_TYPE must be defined (same as for hashmap.h)"
#endif
#ifndef HASHMAP_VAL_TYPE
    #error "hashmap_range.h: HASHMAP_VAL_TYPE must be defined (same as for hashmap.h)"
#endif

/* ============================================================================
 * Internal: derive vec push function names from key/value types
 * ========================================================================= */

/** @brief Expands to the vec type for a given element type */
#define HM_RANGE_VEC_(type)  HM_PASTE_(vec_, type)

/** @brief Calls the vec push function for a given element type */
/* The push function's name in one HM_PASTE_ chain of its own: cppcheck's
   preprocessor does not expand HM_PASTE_(HM_RANGE_VEC_(type), _push). */
#define HM_RANGE_PUSH_FN_(type) HM_PASTE_(HM_PASTE_(vec_, type), _push)
#define HM_RANGE_PUSH_(type, vec_ptr, elem_ptr) \
    HM_RANGE_PUSH_FN_(type)((vec_ptr), *(elem_ptr))

/* ============================================================================
 * hashmap_collect_keys
 * ========================================================================= */

/**
 * @brief Collects all keys from the hashmap into a caller-owned vec
 *
 * Iterates all occupied slots and pushes each key into *out using
 * vec_##HASHMAP_KEY_TYPE##_push(). The vec must have sufficient
 * capacity — if it fills before all keys are pushed, returns
 * Err(ERR_CAPACITY_EXCEEDED). Keys are appended to whatever is already
 * in the vec; it is NOT cleared before insertion.
 *
 * @param map  Pointer to initialized hashmap (must not be NULL)
 * @param out  Caller-owned vec for keys to append into (must not be NULL)
 * @return     result__Bool_Error — Ok(true) on success,
 *             Err(ERR_CAPACITY_EXCEEDED) if vec fills before all keys are pushed,
 *             Err(ERR_INVALID_ARG) if any pointer is NULL
 *
 * Performance:
 * - Time:  O(capacity) — iterates all slots, pushes only occupied ones
 * - Space: O(1) — no allocation; output goes into caller's vec buffer
 */
static inline result__Bool_Error HASHMAP_FN(collect_keys)(
    const HASHMAP_TYPE_NAME*                   map,
    borrowed(HM_RANGE_VEC_(HASHMAP_KEY_TYPE)*) out
) {
    if (!map) { return result__Bool_Error_err(ERR_INVALID_ARG); }
    if (!out) { return result__Bool_Error_err(ERR_INVALID_ARG); }
    require_msg(map->slots != NULL, "hashmap_collect_keys: map is uninitialized");

    usize iter = 0;
    const HASHMAP_KEY_TYPE* k;
    const HASHMAP_VAL_TYPE* v;

    while (HASHMAP_FN(iter_next)(map, &iter, &k, &v)) {
        (void)v; /* only collecting keys */
        result__Bool_Error push_res = HM_RANGE_PUSH_(HASHMAP_KEY_TYPE, out, k);
        if (result__Bool_Error_is_err(push_res)) {
            return result__Bool_Error_err(ERR_CAPACITY_EXCEEDED);
        }
    }

    return result__Bool_Error_ok(true);
}

/* ============================================================================
 * hashmap_collect_values
 * ========================================================================= */

/**
 * @brief Collects all values from the hashmap into a caller-owned vec
 *
 * Iterates all occupied slots and appends each value into *out using
 * vec_##HASHMAP_VAL_TYPE##_push(). Value ordering corresponds to
 * the order returned by iter_next (unspecified). The vec is NOT cleared
 * before insertion.
 *
 * @param map  Pointer to initialized hashmap (must not be NULL)
 * @param out  Caller-owned vec for values to append into (must not be NULL)
 * @return     result__Bool_Error — Ok(true) on success,
 *             Err(ERR_CAPACITY_EXCEEDED) if vec fills before all values are pushed,
 *             Err(ERR_INVALID_ARG) if any pointer is NULL
 *
 * Performance:
 * - Time:  O(capacity)
 * - Space: O(1)
 */
static inline result__Bool_Error HASHMAP_FN(collect_values)(
    const HASHMAP_TYPE_NAME*                   map,
    borrowed(HM_RANGE_VEC_(HASHMAP_VAL_TYPE)*) out
) {
    if (!map) { return result__Bool_Error_err(ERR_INVALID_ARG); }
    if (!out) { return result__Bool_Error_err(ERR_INVALID_ARG); }
    require_msg(map->slots != NULL, "hashmap_collect_values: map is uninitialized");

    usize iter = 0;
    const HASHMAP_KEY_TYPE* k;
    const HASHMAP_VAL_TYPE* v;

    while (HASHMAP_FN(iter_next)(map, &iter, &k, &v)) {
        (void)k; /* only collecting values */
        result__Bool_Error push_res = HM_RANGE_PUSH_(HASHMAP_VAL_TYPE, out, v);
        if (result__Bool_Error_is_err(push_res)) {
            return result__Bool_Error_err(ERR_CAPACITY_EXCEEDED);
        }
    }

    return result__Bool_Error_ok(true);
}

/* ============================================================================
 * HASHMAP_FOR_EACH — ergonomic iteration macro
 * ========================================================================= */

/**
 * @def HASHMAP_FOR_EACH
 * @brief Clean for-loop syntax for iterating all key-value pairs
 *
 * Expands to a for-loop that visits every occupied slot. Inside the loop body,
 * key_var and val_var are const pointers to the current slot's key and value.
 * No vec, no allocation — direct forward iteration over the map.
 *
 * The map must not be mutated during iteration.
 *
 * It loops over the map configured LAST above it in the file: its names are
 * read where the loop stands. For another map write the loop it stands for,
 * with that map's own function:
 *   usize it = 0;
 *   while (map_u64_int_iter_next(&m, &it, &k, &v)) { ... }
 *
 * @param map_ptr   Pointer to initialized hashmap
 * @param key_var   Declared variable of type (const HASHMAP_KEY_TYPE*)
 * @param val_var   Declared variable of type (const HASHMAP_VAL_TYPE*)
 *
 * @note key_var and val_var must be declared before the macro invocation
 * @note break and continue work normally
 * @note Uses __LINE__ to generate unique iterator variable names,
 *       allowing nested HASHMAP_FOR_EACH loops without name collisions
 */
#ifndef HASHMAP_FOR_EACH
#define HM_ITER_VAR2_(line)  hm_iter_##line
#define HM_ITER_VAR_(line)   HM_ITER_VAR2_(line)

#define HASHMAP_FOR_EACH(map_ptr, key_var, val_var)           \
    for (usize HM_ITER_VAR_(__LINE__) = 0;                    \
         HASHMAP_FN(iter_next)(                                \
             (map_ptr),                                        \
             &HM_ITER_VAR_(__LINE__),                         \
             &(key_var),                                      \
             &(val_var)                                       \
         ); )
#endif /* HASHMAP_FOR_EACH */

/* ============================================================================
 * Clean up internal macros
 * ========================================================================= */
#undef HM_RANGE_VEC_
#undef HM_RANGE_PUSH_
#undef HM_RANGE_PUSH_FN_

/* (no include guard: see the top of the file) */
