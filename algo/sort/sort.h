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
 * @file sort.h
 * @brief Stable in-place sort — hybrid insertion/merge sort 
 *
 * This is the entry point for header-only usage. Including this file
 * generates statically-inlined implementations of algo_sort and
 * algo_is_sorted, plus typed macro wrappers and the DEFINE_ALGO_SORT
 * instantiation macro.
 *
 * For separate compilation (external linkage), use sort_decl.h in
 * headers and sort_defn.h in exactly one .c file instead. 
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * QUICK START
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Level 1 — Generic (void* interface, works on any type):
 * ```c
 * i32 arr[] = {64, 34, 25, 12, 22, 11, 90};
 * i32 tmp[7];
 * algo_sort(arr, 7, sizeof(i32), algo_cmp_i32, NULL, tmp);
 * // arr = {11, 12, 22, 25, 34, 64, 90}
 *
 * bool ok = algo_is_sorted(arr, 7, sizeof(i32), algo_cmp_i32, NULL); // true
 * ```
 *
 * Level 2 — Typed macro (compile-time sizeof, automatic stack temp):
 * ```c
 * ALGO_SORT_TYPED(arr, 7, i32, algo_cmp_i32, NULL);
 * bool ok = ALGO_IS_SORTED_TYPED(arr, 7, i32, algo_cmp_i32, NULL);
 * ```
 *
 * Level 3 — Typed slice instantiation (takes a slice_##type):
 * ```c
 * DEFINE_SLICE(i32)
 * DEFINE_ALGO_SORT(i32)
 *
 * i32 buf[] = {64, 34, 25, 12, 22, 11, 90};
 * i32 tmp[7];
 * slice_i32 sv = slice_i32_from(buf, 7);
 *
 * algo_sort_slice_i32(sv, algo_cmp_i32, NULL, tmp, 7);
 * // buf = {11, 12, 22, 25, 34, 64, 90}
 *
 * bool ok = algo_is_sorted_slice_i32(sv, algo_cmp_i32, NULL); // true
 * ```
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * ALGORITHM SELECTION
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * algo_sort selects the strategy at runtime:
 *   len < 2           → no-op
 *   len < 16          → insertion sort (O(n²) worst, O(n) best)
 *   len >= 16 + temp  → merge sort (O(n log n) guaranteed, stable)
 *   len >= 16, !temp  → insertion sort fallback (O(n²))
 *
 * Both insertion sort and merge sort are stable — equal elements preserve
 * their original relative order.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * TEMP BUFFER
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * algo_sort requires a scratch buffer of at least len * elem_size bytes for
 * merge sort. Contents are undefined after the call. The buffer must not
 * overlap with the array being sorted. Pass NULL to force insertion sort.
 *
 * ALGO_SORT_TYPED's is an array of its own on the stack,
 * Type[ALGO_SORT_STACK_TEMP_MAX] (default 128) for any len: 512 bytes where
 * Type has 4, 4 KB where it has 32. A longer array is sorted without a
 * buffer, by insertion, O(n²): give algo_sort() one of the heap's or an
 * arena's instead.
 *
 * algo_sort_slice_##type sorts by insertion too where its temp is NULL, or
 * holds fewer elements (temp_cap) than the slice.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * ELEMENT SIZE
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * An element may have any size. Two are swapped by core/memory.h's mem_swap,
 * through a buffer of CANON_MEM_SWAP_MAX bytes on the stack, 64 by default. A
 * larger element is swapped byte by byte, which is slower: define more, or sort
 * an array of pointers or indices to the elements.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * EMPTY AND SINGLE-ELEMENT BEHAVIOR
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * algo_sort()      — len == 0 or len == 1: returns immediately, no-op.
 * algo_is_sorted() — len == 0 or len == 1: returns true (vacuously sorted).
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * PERFORMANCE
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * algo_sort: O(n log n) with temp, O(n²) without. Stable.
 * algo_is_sorted: O(n) worst, O(1) best, O(1) space.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * API SUMMARY
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Generic:
 *   algo_sort(base, len, elem_size, cmp, ctx, temp_buffer)  → void
 *   algo_is_sorted(base, len, elem_size, cmp, ctx)          → bool
 *
 * Typed macros:
 *   ALGO_SORT_TYPED(base, len, Type, cmp, ctx)              → void
 *   ALGO_IS_SORTED_TYPED(base, len, Type, cmp, ctx)         → bool
 *
 * Typed instantiation (call DEFINE_ALGO_SORT(type) first):
 *   algo_sort_slice_##type(sv, cmp, ctx, temp, temp_cap)    → void
 *   algo_is_sorted_slice_##type(sv, cmp, ctx)               → bool
 *
 * @sa sort_mangle.h — name and stack buffer customization
 * @sa sort_decl.h   — forward declarations for separate compilation
 * @sa sort_defn.h   — definitions for separate compilation
 * @sa sort_impl.h   — pure logic (do not include directly)
 * @sa core/slice.h  — slice_##type used by DEFINE_ALGO_SORT
 * @sa core/memory.h — mem_swap, CANON_MEM_SWAP_MAX
 * @sa core/primitives/compare.h — algo_cmp_fn and built-in comparators
 */

#ifndef CANON_ALGO_SORT_H
#define CANON_ALGO_SORT_H

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/primitives/compare.h"
#include "core/primitives/ptr.h"
#include "core/memory.h"
#include "core/slice.h"
#include "core/ownership.h"

/*
 * The functions, static inline. After sort_decl.h they are another
 * file's, and this header only adds its macros to them.
 */
#ifndef CANON_ALGO_SORT_DECL_H
#define ALGO_SORT_LINKAGE static inline
#include "sort_impl.h"   /* implementation logic — NOT sort_defn.h */
#undef ALGO_SORT_LINKAGE
#endif

/* ════════════════════════════════════════════════════════════════════════════
   Typed macros — recommended for direct array use

   The compiler checks that an array given holds Type.
   ════════════════════════════════════════════════════════════════════════════ */

/* 0u, with a diagnostic from the compiler if p does not point to Type: two
 * pointers that must have one type are compared, and neither is evaluated. A
 * void* passes, as anywhere in C (VERIFY-339).
 * In two pairs of parentheses: in one, Visual C++'s /analyze warns of the
 * operator inside sizeof wherever a macro is used (C6334; VERIFY-342). */
/* NOLINTNEXTLINE(bugprone-sizeof-expression): it only compares two types */
#define ALGO_SORT_TYPE_CHECK_(p, Type)  (0u * sizeof(((p) == (Type*)NULL)))

/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define ALGO_SORT_TYPED(base, len, Type, cmp, ctx) \
    do { \
        CANON_COPYABLE_(Type) \
        usize _asl_len  = (usize)(len); \
        usize _asl_size = sizeof(Type) + ALGO_SORT_TYPE_CHECK_(base, Type); \
        if (_asl_len <= (usize)ALGO_SORT_STACK_TEMP_MAX) { \
            Type _asl_tmp[ALGO_SORT_STACK_TEMP_MAX]; \
            algo_sort((base), _asl_len, _asl_size, \
                      (cmp), (ctx), _asl_tmp); \
        } else { \
            algo_sort((base), _asl_len, _asl_size, \
                      (cmp), (ctx), NULL); \
        } \
    } while (0)

#define ALGO_IS_SORTED_TYPED(base, len, Type, cmp, ctx) \
    algo_is_sorted((base), (usize)(len), \
        sizeof(Type) + ALGO_SORT_TYPE_CHECK_(base, Type), \
        (cmp), (ctx))

/* ════════════════════════════════════════════════════════════════════════════
   DEFINE_ALGO_SORT — typed slice variants per element type
   ════════════════════════════════════════════════════════════════════════════
   Requires DEFINE_SLICE(type) to have been called first.
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Generates sort and sorted-check functions operating on slice_##type
 *
 * Prerequisites: DEFINE_SLICE(type) must have been called.
 *
 * Generated functions:
 *   algo_sort_slice_##type(sv, cmp, ctx, temp, temp_cap) → void
 *     Merge sort where temp holds temp_cap elements, sv.len or more;
 *     insertion sort, O(n²), where it is NULL or holds fewer.
 *
 *   algo_is_sorted_slice_##type(sv, cmp, ctx) → bool
 *
 * Slice wrappers enforce contracts (cmp non-NULL, non-empty slice has
 * non-NULL ptr) before delegating, consistent with the contract pattern
 * used by filter, find, fold, any_all, reverse, and search.
 *
 * @param type Element type — must match a prior DEFINE_SLICE(type) call
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define DEFINE_ALGO_SORT(type) \
CANON_COPYABLE_(type) \
/*@ requires algo_span(sv.ptr, sv.len, sizeof(*sv.ptr)); \
    requires sv.len == 0 || \valid((char*)sv.ptr + (0 .. sv.len * sizeof(*sv.ptr) - 1)); \
    requires CANON_WP_CMP_IS_(cmp) && CANON_WP_SAYS_(sizeof(*sv.ptr) == algo_any_size); \
    requires temp == \null || temp_cap < sv.len || sv.len == 0 || (\valid((char*)temp + (0 .. sv.len * sizeof(*sv.ptr) - 1)) && \separated((char*)temp + (0 .. sv.len * sizeof(*sv.ptr) - 1), (char*)sv.ptr + (0 .. sv.len * sizeof(*sv.ptr) - 1))); \
    assigns ((char*)sv.ptr)[0 .. sv.len * sizeof(*sv.ptr) - 1], \
            ((char*)temp)[0 .. (temp == \null || temp_cap < sv.len || sv.len < 16 ? 0 : sv.len * sizeof(*sv.ptr)) - 1]; \
    ensures ordered: \forall integer j; 0 < j < sv.len ==> algo_order(cmp, algo_at(sv.ptr, j - 1, sizeof(*sv.ptr)), algo_at(sv.ptr, j, sizeof(*sv.ptr)), (char*)ctx) <= 0; \
    ensures shuffled: CANON_WP_SAYS_(algo_shuffled{Pre, Post}((char*)sv.ptr, 0, sv.len, sizeof(*sv.ptr))); */ \
static inline void ALGO_SORT_SLICE_FN(type)( \
    borrowed(slice_##type)  sv, \
    borrowed(algo_cmp_fn)   cmp, \
    borrowed(void*)         ctx, \
    borrowed(type*)         temp, \
    usize                   temp_cap) \
{ \
    require_msg(cmp != NULL, \
        "algo_sort_slice_" #type ": cmp cannot be NULL"); \
    require_msg(sv.len == 0 || sv.ptr != NULL, \
        "algo_sort_slice_" #type ": non-empty slice has NULL ptr"); \
    if (sv.len < 2) { return; } \
    void* tmp = (temp && temp_cap >= sv.len) ? (void*)temp : NULL; \
    algo_sort(sv.ptr, sv.len, sizeof(type), cmp, ctx, tmp); \
} \
\
/*@ requires algo_span(sv.ptr, sv.len, sizeof(*sv.ptr)); \
    requires sv.len == 0 || \valid_read((char*)sv.ptr + (0 .. sv.len * sizeof(*sv.ptr) - 1)); \
    requires CANON_WP_CMP_IS_(cmp); \
    assigns \nothing; \
    ensures \result <==> \forall integer j; 0 < j < sv.len ==> algo_order(cmp, algo_at(sv.ptr, j - 1, sizeof(*sv.ptr)), algo_at(sv.ptr, j, sizeof(*sv.ptr)), (char*)ctx) <= 0; */ \
static inline bool ALGO_IS_SORTED_SLICE_FN(type)( \
    borrowed(slice_##type)  sv, \
    borrowed(algo_cmp_fn)   cmp, \
    borrowed(void*)         ctx) \
{ \
    require_msg(cmp != NULL, \
        "algo_is_sorted_slice_" #type ": cmp cannot be NULL"); \
    require_msg(sv.len == 0 || sv.ptr != NULL, \
        "algo_is_sorted_slice_" #type ": non-empty slice has NULL ptr"); \
    if (sv.len < 2) { return true; } \
    return algo_is_sorted(sv.ptr, sv.len, sizeof(type), cmp, ctx); \
}

#endif /* CANON_ALGO_SORT_H */
