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
 * @file search.h
 * @brief Binary search utilities for sorted sequences
 *
 * This is the entry point for header-only usage. Including this file
 * generates statically-inlined implementations of all five search
 * functions, plus typed macro wrappers and the DEFINE_ALGO_SEARCH
 * instantiation macro. 
 *
 * For separate compilation (external linkage), use search_decl.h in
 * headers and search_defn.h in exactly one .c file instead.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * PRECONDITION: ARRAYS MUST BE SORTED
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * All functions in this module require the input array to be sorted
 * according to the same comparator used in the search call. Searching
 * an unsorted array produces wrong results — not crashes. The array is
 * never validated for sortedness; that is the caller's responsibility.
 *
 * Always use the same comparator for sorting and searching:
 *   algo_sort(arr, n, sizeof(T), my_cmp, ctx, tmp);       // sort
 *   algo_lower_bound(arr, n, sizeof(T), &k, my_cmp, ctx); // search ✓
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * QUICK START
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Level 1 — Generic (void* interface, works on any type):
 * ```c
 * i32 arr[] = {1, 2, 2, 2, 5, 7, 9};
 * i32 key   = 2;
 *
 * usize lo = algo_lower_bound(arr, 7, sizeof(i32), &key, algo_cmp_i32, NULL);
 * // lo = 1 (first index where arr[i] >= 2)
 *
 * usize hi = algo_upper_bound(arr, 7, sizeof(i32), &key, algo_cmp_i32, NULL);
 * // hi = 4 (first index where arr[i] > 2)
 *
 * option_usize at = algo_find_sorted(arr, 7, sizeof(i32), &key, algo_cmp_i32, NULL);
 * if (option_usize_is_some(at)) { usize idx = option_usize_unwrap(at); }
 * // idx = 1 (first exact match); None if the key is absent
 *
 * bool found = algo_binary_search(arr, 7, sizeof(i32), &key, algo_cmp_i32, NULL);
 * // found = true
 *
 * usize range[2];
 * algo_equal_range(arr, 7, sizeof(i32), &key, algo_cmp_i32, NULL, range);
 * // range = {1, 4} — indices [1, 4) all equal 2
 * ```
 *
 * Level 2 — Typed macro (compile-time sizeof, same fn signature):
 * ```c
 * usize lo   = ALGO_LOWER_BOUND_TYPED(arr, 7, i32, &key, algo_cmp_i32, NULL);
 * usize hi   = ALGO_UPPER_BOUND_TYPED(arr, 7, i32, &key, algo_cmp_i32, NULL);
 * bool found = ALGO_BINARY_SEARCH_TYPED(arr, 7, i32, &key, algo_cmp_i32, NULL);
 * option_usize at = ALGO_FIND_SORTED_TYPED(arr, 7, i32, &key, algo_cmp_i32, NULL);
 * usize range[2];
 * ALGO_EQUAL_RANGE_TYPED(arr, 7, i32, &key, algo_cmp_i32, NULL, range);
 * ```
 *
 * Level 3 — Typed slice instantiation (takes a slice_##type):
 * ```c
 * DEFINE_SLICE(i32)
 * DEFINE_ALGO_SEARCH(i32)
 *
 * i32 buf[] = {1, 2, 2, 2, 5, 7, 9};
 * slice_i32 sv = slice_i32_from(buf, 7);
 * i32 key = 2;
 *
 * usize lo   = algo_lower_bound_slice_i32(sv, &key, algo_cmp_i32, NULL);
 * usize hi   = algo_upper_bound_slice_i32(sv, &key, algo_cmp_i32, NULL);
 * bool found = algo_binary_search_slice_i32(sv, &key, algo_cmp_i32, NULL);
 * option_usize at = algo_find_sorted_slice_i32(sv, &key, algo_cmp_i32, NULL);
 * usize range[2];
 * algo_equal_range_slice_i32(sv, &key, algo_cmp_i32, NULL, range);
 * ```
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * EMPTY ARRAY BEHAVIOR
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * len == 0 is valid for all functions, whatever the array's pointer, NULL
 * too:
 *   algo_lower_bound    → 0
 *   algo_upper_bound    → 0
 *   algo_find_sorted    → None  (not found)
 *   algo_binary_search  → false
 *   algo_equal_range    → writes [0, 0)
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * FUNCTION SUMMARY
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 *   lower_bound   — first index where array[i] >= key; always in [0, len]
 *   upper_bound   — first index where array[i] >  key; always in [0, len]
 *   find_sorted   — first exact match index, or None
 *   binary_search — bool: does an exact match exist?
 *   equal_range   — writes [lower, upper) of all equal elements into out[2]
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * PERFORMANCE
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * All five functions use iterative binary search — no recursion, O(1) stack.
 * The midpoint is always computed as low + (high − low) / 2 to avoid the
 * overflow that arises from (low + high) / 2 when indices approach USIZE_MAX.
 *
 * All five: O(log n) time, O(1) space.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * API SUMMARY
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Generic:
 *   algo_lower_bound(array, len, elem_size, key, cmp, ctx)         → usize
 *   algo_upper_bound(array, len, elem_size, key, cmp, ctx)         → usize
 *   algo_find_sorted(array, len, elem_size, key, cmp, ctx)         → option_usize
 *   algo_binary_search(array, len, elem_size, key, cmp, ctx)       → bool
 *   algo_equal_range(array, len, elem_size, key, cmp, ctx, out[2]) → void
 *
 * Typed macros:
 *   ALGO_LOWER_BOUND_TYPED(array, len, Type, key, cmp, ctx)         → usize
 *   ALGO_UPPER_BOUND_TYPED(array, len, Type, key, cmp, ctx)         → usize
 *   ALGO_FIND_SORTED_TYPED(array, len, Type, key, cmp, ctx)         → option_usize
 *   ALGO_BINARY_SEARCH_TYPED(array, len, Type, key, cmp, ctx)       → bool
 *   ALGO_EQUAL_RANGE_TYPED(array, len, Type, key, cmp, ctx, out[2]) → void
 *
 * Typed instantiation (call DEFINE_ALGO_SEARCH(type) first):
 *   algo_lower_bound_slice_##type(sv, key, cmp, ctx)         → usize
 *   algo_upper_bound_slice_##type(sv, key, cmp, ctx)         → usize
 *   algo_find_sorted_slice_##type(sv, key, cmp, ctx)         → option_usize
 *   algo_binary_search_slice_##type(sv, key, cmp, ctx)       → bool
 *   algo_equal_range_slice_##type(sv, key, cmp, ctx, out[2]) → void
 *
 * @sa search_mangle.h — name customization for slice variants
 * @sa search_decl.h   — forward declarations for separate compilation
 * @sa search_defn.h   — definitions for separate compilation
 * @sa search_impl.h   — pure logic (do not include directly)
 * @sa core/slice.h    — slice_##type used by DEFINE_ALGO_SEARCH
 * @sa core/primitives/compare.h — algo_cmp_fn definition
 * @sa semantics/option/option.h — option_usize, an index or None
 */

#ifndef CANON_ALGO_SEARCH_H
#define CANON_ALGO_SEARCH_H

#include "core/primitives/types.h"
#include "core/primitives/sizes.h"
#include "core/primitives/contract.h"
#include "core/primitives/compare.h"
#include "core/primitives/ptr.h"
#include "core/slice.h"
#include "core/ownership.h"

/*
 * The functions, static inline. After search_decl.h they are another
 * file's, and this header only adds its macros to them.
 */
#ifndef CANON_ALGO_SEARCH_DECL_H
#define ALGO_SEARCH_LINKAGE static inline
#include "search_impl.h"   /* implementation logic — NOT search_defn.h */
#undef ALGO_SEARCH_LINKAGE
#endif

/* ════════════════════════════════════════════════════════════════════════════
   Typed macros — recommended for direct array use

   The compiler checks that the array and the key are of Type.
   ════════════════════════════════════════════════════════════════════════════ */

/* 0u, with a diagnostic from the compiler if p does not point to Type: two
 * pointers that must have one type are compared, and neither is evaluated. A
 * void* passes, as anywhere in C (VERIFY-339).
 * In two pairs of parentheses: in one, Visual C++'s /analyze warns of the
 * operator inside sizeof wherever a macro is used (C6334; VERIFY-342). */
/* NOLINTNEXTLINE(bugprone-sizeof-expression): it only compares two types */
#define ALGO_SEARCH_TYPE_CHECK_(p, Type)  (0u * sizeof(((p) == (Type*)NULL)))

#define ALGO_LOWER_BOUND_TYPED(array, len, Type, key, cmp, ctx) \
    algo_lower_bound((array), (usize)(len), \
        sizeof(Type) + ALGO_SEARCH_TYPE_CHECK_(array, Type) \
            + ALGO_SEARCH_TYPE_CHECK_(key, Type), \
        (key), (cmp), (ctx))

#define ALGO_UPPER_BOUND_TYPED(array, len, Type, key, cmp, ctx) \
    algo_upper_bound((array), (usize)(len), \
        sizeof(Type) + ALGO_SEARCH_TYPE_CHECK_(array, Type) \
            + ALGO_SEARCH_TYPE_CHECK_(key, Type), \
        (key), (cmp), (ctx))

#define ALGO_FIND_SORTED_TYPED(array, len, Type, key, cmp, ctx) \
    algo_find_sorted((array), (usize)(len), \
        sizeof(Type) + ALGO_SEARCH_TYPE_CHECK_(array, Type) \
            + ALGO_SEARCH_TYPE_CHECK_(key, Type), \
        (key), (cmp), (ctx))

#define ALGO_BINARY_SEARCH_TYPED(array, len, Type, key, cmp, ctx) \
    algo_binary_search((array), (usize)(len), \
        sizeof(Type) + ALGO_SEARCH_TYPE_CHECK_(array, Type) \
            + ALGO_SEARCH_TYPE_CHECK_(key, Type), \
        (key), (cmp), (ctx))

#define ALGO_EQUAL_RANGE_TYPED(array, len, Type, key, cmp, ctx, out_range) \
    algo_equal_range((array), (usize)(len), \
        sizeof(Type) + ALGO_SEARCH_TYPE_CHECK_(array, Type) \
            + ALGO_SEARCH_TYPE_CHECK_(key, Type), \
        (key), (cmp), (ctx), (out_range))

/* ════════════════════════════════════════════════════════════════════════════
   DEFINE_ALGO_SEARCH — typed slice variants per element type
   ════════════════════════════════════════════════════════════════════════════
   Requires DEFINE_SLICE(type) to have been called first.
   Generates functions that take a slice_##type and a key of the type; the
   comparator still receives each as a const void*.
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Generates all five search functions operating on slice_##type
 *
 * Prerequisites: DEFINE_SLICE(type) must have been called.
 *
 * All slice wrappers enforce contracts (key, cmp, out_range non-NULL)
 * before delegating to the generic functions, consistent with the
 * contract pattern used by filter, find, fold, and any_all.
 *
 * Empty slice safety: sv.ptr may be NULL when sv.len == 0 (valid per
 * slice.h invariants). All functions short-circuit on len == 0 after
 * contract checks, so a NULL ptr with len == 0 is safe.
 *
 * @param type Element type — must match a prior DEFINE_SLICE(type) call
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define DEFINE_ALGO_SEARCH(type) \
\
/*@ requires algo_span(sv.ptr, sv.len, sizeof(*sv.ptr)) && key != \null; \
    requires sv.len == 0 || \valid_read((char*)sv.ptr + (0 .. sv.len * sizeof(*sv.ptr) - 1)); \
    requires CANON_WP_CMP_IS_(cmp); \
    assigns \nothing; \
    ensures 0 <= \result <= sv.len; \
    ensures \result > 0 ==> algo_order(cmp, algo_at(sv.ptr, \result - 1, sizeof(*sv.ptr)), (char*)key, (char*)ctx) < 0; \
    ensures \result < sv.len ==> algo_order(cmp, algo_at(sv.ptr, \result, sizeof(*sv.ptr)), (char*)key, (char*)ctx) >= 0; \
    behavior sorted: \
      assumes algo_parted(cmp, sv.ptr, sv.len, sizeof(*sv.ptr), key, ctx); \
      ensures \forall integer j; 0 <= j < \result ==> algo_order(cmp, algo_at(sv.ptr, j, sizeof(*sv.ptr)), (char*)key, (char*)ctx) < 0; \
      ensures \forall integer j; \result <= j < sv.len ==> algo_order(cmp, algo_at(sv.ptr, j, sizeof(*sv.ptr)), (char*)key, (char*)ctx) >= 0; */ \
static inline usize ALGO_LOWER_BOUND_SLICE_FN(type)( \
    borrowed(slice_##type)  sv, \
    borrowed(const type*)   key, \
    borrowed(algo_cmp_fn)   cmp, \
    borrowed(void*)         ctx) \
{ \
    require_msg(key != NULL, \
        "algo_lower_bound_slice_" #type ": key cannot be NULL"); \
    require_msg(cmp != NULL, \
        "algo_lower_bound_slice_" #type ": cmp cannot be NULL"); \
    require_msg(sv.len == 0 || sv.ptr != NULL, \
        "algo_lower_bound_slice_" #type ": non-empty slice has NULL ptr"); \
    if (sv.len == 0) { return 0; } \
    return algo_lower_bound(sv.ptr, sv.len, sizeof(type), key, cmp, ctx); \
} \
\
/*@ requires algo_span(sv.ptr, sv.len, sizeof(*sv.ptr)) && key != \null; \
    requires sv.len == 0 || \valid_read((char*)sv.ptr + (0 .. sv.len * sizeof(*sv.ptr) - 1)); \
    requires CANON_WP_CMP_IS_(cmp); \
    assigns \nothing; \
    ensures 0 <= \result <= sv.len; \
    ensures \result > 0 ==> algo_order(cmp, algo_at(sv.ptr, \result - 1, sizeof(*sv.ptr)), (char*)key, (char*)ctx) <= 0; \
    ensures \result < sv.len ==> algo_order(cmp, algo_at(sv.ptr, \result, sizeof(*sv.ptr)), (char*)key, (char*)ctx) > 0; \
    behavior sorted: \
      assumes algo_parted(cmp, sv.ptr, sv.len, sizeof(*sv.ptr), key, ctx); \
      ensures \forall integer j; 0 <= j < \result ==> algo_order(cmp, algo_at(sv.ptr, j, sizeof(*sv.ptr)), (char*)key, (char*)ctx) <= 0; \
      ensures \forall integer j; \result <= j < sv.len ==> algo_order(cmp, algo_at(sv.ptr, j, sizeof(*sv.ptr)), (char*)key, (char*)ctx) > 0; */ \
static inline usize ALGO_UPPER_BOUND_SLICE_FN(type)( \
    borrowed(slice_##type)  sv, \
    borrowed(const type*)   key, \
    borrowed(algo_cmp_fn)   cmp, \
    borrowed(void*)         ctx) \
{ \
    require_msg(key != NULL, \
        "algo_upper_bound_slice_" #type ": key cannot be NULL"); \
    require_msg(cmp != NULL, \
        "algo_upper_bound_slice_" #type ": cmp cannot be NULL"); \
    require_msg(sv.len == 0 || sv.ptr != NULL, \
        "algo_upper_bound_slice_" #type ": non-empty slice has NULL ptr"); \
    if (sv.len == 0) { return 0; } \
    return algo_upper_bound(sv.ptr, sv.len, sizeof(type), key, cmp, ctx); \
} \
\
/*@ requires algo_span(sv.ptr, sv.len, sizeof(*sv.ptr)) && key != \null; \
    requires sv.len == 0 || \valid_read((char*)sv.ptr + (0 .. sv.len * sizeof(*sv.ptr) - 1)); \
    requires CANON_WP_CMP_IS_(cmp); \
    assigns \nothing; \
    ensures \result.has_value ==> 0 <= \result.value < sv.len && algo_order(cmp, algo_at(sv.ptr, \result.value, sizeof(*sv.ptr)), (char*)key, (char*)ctx) == 0; \
    ensures \result.has_value && \result.value > 0 ==> algo_order(cmp, algo_at(sv.ptr, \result.value - 1, sizeof(*sv.ptr)), (char*)key, (char*)ctx) < 0; \
    behavior sorted: \
      assumes algo_parted(cmp, sv.ptr, sv.len, sizeof(*sv.ptr), key, ctx); \
      ensures \result.has_value <==> \exists integer j; 0 <= j < sv.len && algo_order(cmp, algo_at(sv.ptr, j, sizeof(*sv.ptr)), (char*)key, (char*)ctx) == 0; */ \
static inline option_usize ALGO_FIND_SORTED_SLICE_FN(type)( \
    borrowed(slice_##type)  sv, \
    borrowed(const type*)   key, \
    borrowed(algo_cmp_fn)   cmp, \
    borrowed(void*)         ctx) \
{ \
    require_msg(key != NULL, \
        "algo_find_sorted_slice_" #type ": key cannot be NULL"); \
    require_msg(cmp != NULL, \
        "algo_find_sorted_slice_" #type ": cmp cannot be NULL"); \
    require_msg(sv.len == 0 || sv.ptr != NULL, \
        "algo_find_sorted_slice_" #type ": non-empty slice has NULL ptr"); \
    if (sv.len == 0) { return option_usize_none(); } \
    return algo_find_sorted(sv.ptr, sv.len, sizeof(type), key, cmp, ctx); \
} \
\
/*@ requires algo_span(sv.ptr, sv.len, sizeof(*sv.ptr)) && key != \null; \
    requires sv.len == 0 || \valid_read((char*)sv.ptr + (0 .. sv.len * sizeof(*sv.ptr) - 1)); \
    requires CANON_WP_CMP_IS_(cmp); \
    assigns \nothing; \
    ensures \result ==> \exists integer j; 0 <= j < sv.len && algo_order(cmp, algo_at(sv.ptr, j, sizeof(*sv.ptr)), (char*)key, (char*)ctx) == 0; \
    behavior sorted: \
      assumes algo_parted(cmp, sv.ptr, sv.len, sizeof(*sv.ptr), key, ctx); \
      ensures \result <==> \exists integer j; 0 <= j < sv.len && algo_order(cmp, algo_at(sv.ptr, j, sizeof(*sv.ptr)), (char*)key, (char*)ctx) == 0; */ \
static inline bool ALGO_BINARY_SEARCH_SLICE_FN(type)( \
    borrowed(slice_##type)  sv, \
    borrowed(const type*)   key, \
    borrowed(algo_cmp_fn)   cmp, \
    borrowed(void*)         ctx) \
{ \
    require_msg(key != NULL, \
        "algo_binary_search_slice_" #type ": key cannot be NULL"); \
    require_msg(cmp != NULL, \
        "algo_binary_search_slice_" #type ": cmp cannot be NULL"); \
    require_msg(sv.len == 0 || sv.ptr != NULL, \
        "algo_binary_search_slice_" #type ": non-empty slice has NULL ptr"); \
    if (sv.len == 0) { return false; } \
    return algo_binary_search(sv.ptr, sv.len, sizeof(type), key, cmp, ctx); \
} \
\
/*@ requires algo_span(sv.ptr, sv.len, sizeof(*sv.ptr)) && key != \null; \
    requires sv.len == 0 || \valid_read((char*)sv.ptr + (0 .. sv.len * sizeof(*sv.ptr) - 1)); \
    requires CANON_WP_CMP_IS_(cmp); \
    requires \valid(out_range + (0 .. 1)); \
    assigns out_range[0 .. 1]; \
    ensures out_range[0] <= sv.len && out_range[1] <= sv.len; \
    behavior sorted: \
      assumes algo_parted(cmp, sv.ptr, sv.len, sizeof(*sv.ptr), key, ctx); \
      ensures out_range[0] <= out_range[1]; \
      ensures \forall integer j; 0 <= j < sv.len ==> \
              (out_range[0] <= j < out_range[1] <==> algo_order{Pre}(cmp, algo_at(sv.ptr, j, sizeof(*sv.ptr)), (char*)key, (char*)ctx) == 0); */ \
static inline void ALGO_EQUAL_RANGE_SLICE_FN(type)( \
    borrowed(slice_##type)  sv, \
    borrowed(const type*)   key, \
    borrowed(algo_cmp_fn)   cmp, \
    borrowed(void*)         ctx, \
    usize                   out_range[2]) \
{ \
    require_msg(key       != NULL, \
        "algo_equal_range_slice_" #type ": key cannot be NULL"); \
    require_msg(cmp       != NULL, \
        "algo_equal_range_slice_" #type ": cmp cannot be NULL"); \
    require_msg(out_range != NULL, \
        "algo_equal_range_slice_" #type ": out_range cannot be NULL"); \
    require_msg(sv.len == 0 || sv.ptr != NULL, \
        "algo_equal_range_slice_" #type ": non-empty slice has NULL ptr"); \
    if (sv.len == 0) { out_range[0] = 0; out_range[1] = 0; return; } \
    algo_equal_range(sv.ptr, sv.len, sizeof(type), key, cmp, ctx, out_range); \
}

#endif /* CANON_ALGO_SEARCH_H */
