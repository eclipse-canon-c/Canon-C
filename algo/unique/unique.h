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
 * @file unique.h
 * @brief Remove consecutive duplicate elements (in-place)
 *
 * This is the entry point for header-only usage. Including this file
 * generates a statically-inlined implementation of algo_unique, plus
 * a typed macro wrapper and the DEFINE_ALGO_UNIQUE instantiation macro.
 *
 * For separate compilation (external linkage), use unique_decl.h in
 * headers and unique_defn.h in exactly one .c file instead. 
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * IMPORTANT: CONSECUTIVE DUPLICATES ONLY
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * algo_unique collapses runs of consecutive equal elements — it does not
 * perform full deduplication across non-adjacent positions. For full
 * deduplication, sort the array first with the same comparator:
 *
 *   // Wrong — non-adjacent duplicates survive:
 *   int arr[] = {3, 1, 2, 1, 2, 3};
 *   usize n = algo_unique(arr, 6, sizeof(int), cmp_int, NULL);
 *   // n == 6 — nothing removed (no consecutive equal pairs)
 *
 *   // Correct — sort first, then unique:
 *   int tmp[6];
 *   algo_sort(arr, 6, sizeof(int), cmp_int, NULL, tmp);
 *   // arr = {1, 1, 2, 2, 3, 3}
 *   usize n = algo_unique(arr, 6, sizeof(int), cmp_int, NULL);
 *   // n == 3, arr[0..2] = {1, 2, 3}
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * QUICK START
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Level 1 — Generic (void* interface, works on any type):
 * ```c
 * i32 arr[] = {1, 1, 2, 2, 3};
 * usize n = algo_unique(arr, 5, sizeof(i32), algo_cmp_i32, NULL);
 * // n == 3, arr[0..2] = {1, 2, 3}
 * ```
 *
 * Level 2 — Typed macro (compile-time sizeof, same fn signature):
 * ```c
 * usize n = ALGO_UNIQUE_TYPED(arr, 5, i32, algo_cmp_i32, NULL);
 * ```
 *
 * Level 3 — Typed slice instantiation (takes a slice_##type):
 * ```c
 * DEFINE_SLICE(i32)
 * DEFINE_ALGO_UNIQUE(i32)
 *
 * i32 buf[] = {1, 1, 2, 2, 3};
 * slice_i32 sv = slice_i32_from(buf, 5);
 * usize n = algo_unique_slice_i32(sv, algo_cmp_i32, NULL);
 * // n == 3, buf[0..2] = {1, 2, 3}
 * // caller must update sv.len = n if they want a valid slice view
 * ```
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * RETURN VALUE AND CALLER RESPONSIBILITY
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * algo_unique returns the new logical length. Elements at [0, return) are
 * valid. Elements at [return, len) contain stale data — do not read them.
 * The slice or container length must be updated by the caller:
 *
 *   sv.len = algo_unique_slice_i32(sv, cmp, NULL);
 *   // or for a vec:
 *   vec.len = algo_unique(vec.items, vec.len, sizeof(T), cmp, NULL);
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * EMPTY AND SINGLE-ELEMENT BEHAVIOR
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * len == 0 → returns 0
 * len == 1 → returns 1 (trivially unique, no comparisons made)
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * PERFORMANCE
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * O(n) time, O(1) space, exactly n-1 comparisons for len >= 2.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * API SUMMARY
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Generic:
 *   algo_unique(array, len, elem_size, cmp, ctx)          → usize
 *
 * Typed macro:
 *   ALGO_UNIQUE_TYPED(array, len, Type, cmp, ctx)         → usize
 *
 * Typed instantiation (call DEFINE_ALGO_UNIQUE(type) first):
 *   algo_unique_slice_##type(sv, cmp, ctx)                → usize
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * COMPARATOR SIGNATURE
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * All three levels use algo_cmp_fn from core/primitives/compare.h:
 *   int cmp(const void* a, const void* b, void* ctx)
 *
 * Return 0 if elements are equal, any nonzero value otherwise.
 *
 * @sa unique_mangle.h — name customization for slice variant
 * @sa unique_decl.h   — forward declaration for separate compilation
 * @sa unique_defn.h   — definition for separate compilation
 * @sa unique_impl.h   — pure logic (do not include directly)
 * @sa core/slice.h    — slice_##type used by DEFINE_ALGO_UNIQUE
 * @sa core/primitives/compare.h — algo_cmp_fn definition
 */

#ifndef CANON_ALGO_UNIQUE_H
#define CANON_ALGO_UNIQUE_H

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/primitives/compare.h"
#include "core/primitives/ptr.h"
#include "core/memory.h"
#include "core/slice.h"
#include "core/ownership.h"

/*
 * The functions, static inline. After unique_decl.h they are another
 * file's, and this header only adds its macros to them.
 */
#ifndef CANON_ALGO_UNIQUE_DECL_H
#define ALGO_UNIQUE_LINKAGE static inline
#include "unique_impl.h"   /* implementation logic — NOT unique_defn.h */
#undef ALGO_UNIQUE_LINKAGE
#endif

/* ════════════════════════════════════════════════════════════════════════════
   Typed macro

   The compiler checks that an array given holds Type.
   ════════════════════════════════════════════════════════════════════════════ */

/* 0u, with a diagnostic from the compiler if p does not point to Type: two
 * pointers that must have one type are compared, and neither is evaluated. A
 * void* passes, as anywhere in C (VERIFY-339).
 * In two pairs of parentheses: in one, Visual C++'s /analyze warns of the
 * operator inside sizeof wherever a macro is used (C6334; VERIFY-342). */
/* NOLINTNEXTLINE(bugprone-sizeof-expression): it only compares two types */
#define ALGO_UNIQUE_TYPE_CHECK_(p, Type)  (0u * sizeof(((p) == (Type*)NULL)))

/* sizeof(Type), with the check that DEFINE_ALGO_UNIQUE makes in C++. It is in
 * a lambda: the macro below is an expression, and a static_assert is not. */
#ifdef __cplusplus
#  define ALGO_UNIQUE_SIZEOF_(Type)  [] { CANON_COPYABLE_(Type) return sizeof(Type); }()
#else
#  define ALGO_UNIQUE_SIZEOF_(Type)  sizeof(Type)
#endif

#define ALGO_UNIQUE_TYPED(array, len, Type, cmp, ctx) \
    algo_unique((array), (usize)(len), \
        ALGO_UNIQUE_SIZEOF_(Type) + ALGO_UNIQUE_TYPE_CHECK_(array, Type), \
        (cmp), (ctx))

/* ════════════════════════════════════════════════════════════════════════════
   DEFINE_ALGO_UNIQUE — typed slice variant per element type
   ════════════════════════════════════════════════════════════════════════════
   Requires DEFINE_SLICE(type) to have been called first.
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Generates a unique function operating directly on slice_##type
 *
 * Slice wrapper enforces contracts (cmp non-NULL, non-empty slice has
 * non-NULL ptr) before delegating, consistent with the contract pattern
 * used across all algo/ modules.
 *
 * @param type Element type — must match a prior DEFINE_SLICE(type) call
 *
 * Example:
 * ```c
 * DEFINE_SLICE(i32)
 * DEFINE_ALGO_UNIQUE(i32)
 *
 * i32 buf[] = {1, 1, 2, 2, 3};
 * slice_i32 sv = slice_i32_from(buf, 5);
 * sv.len = algo_unique_slice_i32(sv, algo_cmp_i32, NULL);
 * // sv.len == 3, buf[0..2] = {1, 2, 3}
 *
 * // Empty slice — no crash, returns 0:
 * slice_i32 empty = slice_i32_empty();
 * usize n = algo_unique_slice_i32(empty, algo_cmp_i32, NULL); // 0
 * ```
 */
#define DEFINE_ALGO_UNIQUE(type) \
CANON_COPYABLE_(type) \
/*@ requires algo_span(sv.ptr, sv.len, sizeof(*sv.ptr)); \
    requires sv.len == 0 || \valid((char*)sv.ptr + (0 .. sv.len * sizeof(*sv.ptr) - 1)); \
    requires CANON_WP_CMP_IS_(cmp); \
    assigns ((char*)sv.ptr)[0 .. sv.len * sizeof(*sv.ptr) - 1]; \
    ensures sv.len > 0 ==> 1 <= \result <= sv.len; \
    ensures sv.len == 0 ==> \result == 0; \
    ensures kept: algo_kept{Pre, Post}((char*)sv.ptr, sv.len, (char*)sv.ptr, \result, sizeof(*sv.ptr)); */ \
static inline usize ALGO_UNIQUE_SLICE_FN(type)( \
    borrowed(slice_##type)  sv, \
    borrowed(algo_cmp_fn)   cmp, \
    borrowed(void*)         ctx) \
{ \
    require_msg(cmp != NULL, \
        "algo_unique_slice_" #type ": cmp cannot be NULL"); \
    require_msg(sv.len == 0 || sv.ptr != NULL, \
        "algo_unique_slice_" #type ": non-empty slice has NULL ptr"); \
    if (sv.len <= 1) { return sv.len; } \
    return algo_unique(sv.ptr, sv.len, sizeof(type), cmp, ctx); \
}

#endif /* CANON_ALGO_UNIQUE_H */
