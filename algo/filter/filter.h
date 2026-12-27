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
 * @file filter.h
 * @brief Select elements from a sequence matching a predicate
 *
 * This is the entry point for header-only usage. Including this file
 * generates a statically-inlined implementation of algo_filter, plus
 * typed macro wrappers and the DEFINE_ALGO_FILTER instantiation macro.
 *
 * For separate compilation (external linkage), use filter_decl.h in
 * headers and filter_defn.h in exactly one .c file instead.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * QUICK START
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Level 1 — Generic (void* interface, works on any type):
 * ```c
 * static bool is_positive(const void* elem, void* ctx) {
 *     (void)ctx;
 *     return *(const int*)elem > 0;
 * }
 *
 * int in[]  = {-1, 2, -3, 4, 0, 5};
 * int out[6];
 * usize n = algo_filter(out, 6, in, 6, sizeof(int), is_positive, NULL);
 * // n == 3, out == {2, 4, 5}
 * ```
 *
 * Level 2 — Typed macro (compile-time sizeof):
 * ```c
 * usize n = ALGO_FILTER_TYPED(out, 6, in, 6, int, is_positive, NULL);
 * // n == 3, out == {2, 4, 5}
 * ```
 *
 * Level 3 — Typed slice instantiation (takes a slice_##type):
 * ```c
 * DEFINE_SLICE(int)
 * DEFINE_ALGO_FILTER(int)
 *
 * slice_int sv = slice_int_from(in, 6);
 * usize n = algo_filter_slice_int(out, 6, sv, is_positive, NULL);
 * // n == 3, out == {2, 4, 5}
 * ```
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * PARAMETER ORDERING
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * algo_filter follows the C standard library destination-first convention
 * (memcpy, algo_map): output buffer and capacity first, then input buffer
 * and length. This is consistent across all Canon-C algo/ functions that
 * produce output into a separate buffer.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * IN PLACE
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * The output may be the input itself, at each level: an element kept moves
 * towards the front, or stays (VERIFY-339). It may not overlap the input in
 * any other way.
 * ```c
 * usize n = algo_filter(in, 6, in, 6, sizeof(int), is_positive, NULL);
 * // n == 3, in == {2, 4, 5, ...}: read no element from index n on
 * ```
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * TRUNCATION BEHAVIOR
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * When the output buffer fills before all input is consumed, the function
 * stops immediately and returns out_cap. To detect truncation, compare
 * the return value to out_cap — if equal, more matches may exist beyond
 * what was written. To guarantee no truncation, provide out_cap >= len.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * API SUMMARY
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Generic:
 *   algo_filter(out, out_cap, base, len, elem_size, pred, ctx) → usize
 *
 * Typed macro:
 *   ALGO_FILTER_TYPED(out, out_cap, in, in_len, Type, pred, ctx) → usize
 *
 * Typed instantiation (call DEFINE_ALGO_FILTER(type) first):
 *   algo_filter_slice_##type(out, out_cap, sv, pred, ctx) → usize
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * PERFORMANCE
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Time complexity:
 *   Best case:  O(1) — len == 0 or out_cap == 0 (immediate return)
 *   Worst case: O(n) — all elements checked, n = len
 *               Stops scanning as soon as out_cap elements are written,
 *               so fewer than n pred calls when output fills early.
 *
 * Space complexity:
 *   O(1) — no heap allocation, no recursion, constant stack frame.
 *   Output is written directly into the caller-provided buffer.
 *
 * Copies:
 *   At most min(matching_elements, out_cap) element copies.
 *   Each copy is elem_size bytes via mem_copy, or an assignment at
 *   Level 3; in place, an element that stays where it is is not copied.
 *
 * Pred calls:
 *   0 (empty input or out_cap == 0) to n (all elements checked).
 *   Stops calling pred once out_cap matches are found.
 *   pred is never called with a NULL elem pointer.
 *
 * Level comparison:
 *   Level 1 — Generic: one stride multiply per element (ptr_elem_const).
 *   Level 2 — Typed macro: sizeof(Type) is a compile-time constant,
 *              eliminating the multiply in optimized builds.
 *   Level 3 — Typed slice: a loop of its own, with direct pointer indexing
 *              and no stride multiply. Preferred for hot paths.
 *
 * Stability:
 *   Relative order of matching elements is always preserved (stable filter).
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * PREDICATE SIGNATURE
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * All three levels use algo_pred_fn from core/primitives/compare.h:
 *   bool pred(const void* elem, void* ctx)
 *
 * Return true to keep the element, false to discard it.
 * elem is never NULL — it always points to a valid input element.
 * ctx is the optional caller context passed through unchanged; may be NULL.
 *
 * @sa filter_mangle.h  — name customization for slice variants
 * @sa filter_decl.h    — forward declaration for separate compilation
 * @sa filter_defn.h    — definition for separate compilation
 * @sa filter_impl.h    — pure logic (do not include directly)
 * @sa core/primitives/compare.h — algo_pred_fn definition
 */

#ifndef CANON_ALGO_FILTER_H
#define CANON_ALGO_FILTER_H

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/primitives/compare.h"
#include "core/primitives/ptr.h"
#include "core/memory.h"
#include "core/slice.h"
#include "core/ownership.h"

/*
 * The functions, static inline. After filter_decl.h they are another
 * file's, and this header only adds its macros to them.
 */
#ifndef CANON_ALGO_FILTER_DECL_H
#define ALGO_FILTER_LINKAGE static inline
#include "filter_impl.h"   /* implementation logic — NOT filter_defn.h */
#undef ALGO_FILTER_LINKAGE
#endif

/* ════════════════════════════════════════════════════════════════════════════
   Typed macro — recommended for direct array use

   The compiler checks that an array given holds Type.
   ════════════════════════════════════════════════════════════════════════════ */

/* 0u, with a diagnostic from the compiler if p does not point to Type: two
 * pointers that must have one type are compared, and neither is evaluated. A
 * void* passes, as anywhere in C (VERIFY-339).
 * In two pairs of parentheses: in one, Visual C++'s /analyze warns of the
 * operator inside sizeof wherever a macro is used (C6334; VERIFY-342). */
/* NOLINTNEXTLINE(bugprone-sizeof-expression): it only compares two types */
#define ALGO_FILTER_TYPE_CHECK_(p, Type)  (0u * sizeof(((p) == (Type*)NULL)))

/* sizeof(Type), with the check that DEFINE_ALGO_FILTER makes in C++. It is in
 * a lambda: the macro below is an expression, and a static_assert is not. */
#ifdef __cplusplus
#  define ALGO_FILTER_SIZEOF_(Type)  [] { CANON_COPYABLE_(Type) return sizeof(Type); }()
#else
#  define ALGO_FILTER_SIZEOF_(Type)  sizeof(Type)
#endif

/**
 * @def ALGO_FILTER_TYPED(out, out_cap, in, in_len, Type, pred, ctx)
 * @brief Type-safe filter from one C array into another
 *
 * Wraps algo_filter() with automatic sizeof(Type). Follows the
 * destination-first parameter convention (same as memcpy, algo_map).
 *
 * @param out     Output array of Type (borrowed, writable; may be in)
 * @param out_cap Maximum elements out can hold
 * @param in      Input array of Type (borrowed, read-only)
 * @param in_len  Number of input elements
 * @param Type    Element type of both arrays
 * @param pred    Predicate: bool (*)(const void*, void*) (borrowed)
 * @param ctx     Optional context (borrowed, may be NULL)
 *
 * @return usize — number of elements written to out
 */
#define ALGO_FILTER_TYPED(out, out_cap, in, in_len, Type, pred, ctx) \
    algo_filter( \
        (out), (out_cap), \
        (in), (in_len), \
        ALGO_FILTER_SIZEOF_(Type) + ALGO_FILTER_TYPE_CHECK_(out, Type) \
            + ALGO_FILTER_TYPE_CHECK_(in, Type), \
        (pred), (ctx))

/* ════════════════════════════════════════════════════════════════════════════
   DEFINE_ALGO_FILTER — typed slice variants per element type
   ════════════════════════════════════════════════════════════════════════════
   Requires DEFINE_SLICE(type) to have been called first.
   Generates a function that takes a slice_##type; the predicate still
   receives each element as a const void*.
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Generates a filter function operating directly on slice_##type
 *
 * Prerequisites: DEFINE_SLICE(type) must have been called.
 *
 * Generated function:
 *   algo_filter_slice_##type(out, out_cap, sv, pred, ctx) → usize
 *
 * Parameter order: output first (destination-first convention), then
 * input slice, then predicate and context.
 *
 * Empty slice safety: sv.ptr may be NULL when sv.len == 0. The loop
 * never executes when sv.len == 0, so a NULL ptr is safe. out may be NULL
 * when out_cap == 0, and nothing is kept; pred never may. out may be sv.ptr,
 * and may not overlap the slice otherwise.
 *
 * @param type Element type — must match a prior DEFINE_SLICE(type) call
 *
 * Example:
 * ```c
 * DEFINE_SLICE(int)
 * DEFINE_ALGO_FILTER(int)
 *
 * static bool is_even(const void* elem, void* ctx) {
 *     (void)ctx;
 *     return (*(const int*)elem % 2) == 0;
 * }
 *
 * int in[]  = {1, 2, 3, 4, 5, 6};
 * int out[6];
 * slice_int sv = slice_int_from(in, 6);
 * usize n = algo_filter_slice_int(out, 6, sv, is_even, NULL);
 * // n == 3, out == {2, 4, 6}
 *
 * // Empty slice — no crash, returns 0
 * slice_int empty = slice_int_empty();
 * usize m = algo_filter_slice_int(out, 6, empty, is_even, NULL); // 0
 * ```
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define DEFINE_ALGO_FILTER(type) \
CANON_COPYABLE_(type) \
/** \
 * @brief Filters slice_##type elements into a caller-provided output array \
 * \
 * Copies elements for which pred returns true into out, up to out_cap. \
 * Stops when out_cap elements are written. Relative order is preserved. \
 * \
 * @param out     Output array of type (borrowed, writable; may be sv.ptr) \
 * @param out_cap Maximum elements out can hold \
 * @param sv      Input slice (borrowed, read-only) \
 * @param pred    Predicate function (algo_pred_fn) \
 * @param ctx     Optional context (borrowed, may be NULL) \
 * @return usize — number of elements written to out \
 */ \
/*@ requires sv.len == 0 || (sv.ptr != \null && \valid_read(sv.ptr + (0 .. sv.len - 1))); \
    requires CANON_WP_PRED_IS_(pred); \
    requires out_cap == 0 || (out != \null && \valid(out + (0 .. out_cap - 1))); \
    requires out == sv.ptr || sv.len == 0 || out_cap == 0 || \separated(out + (0 .. out_cap - 1), sv.ptr + (0 .. sv.len - 1)); \
    assigns out[0 .. out_cap - 1]; \
    ensures \result <= out_cap && \result <= sv.len; \
    ensures kept: \forall integer w; 0 <= w < \result ==> \
      \exists integer j; w <= j < sv.len && out[w] == \old(sv.ptr[j]); */ \
static inline usize ALGO_FILTER_SLICE_FN(type)( \
    borrowed(type*)         out, \
    usize                   out_cap, \
    borrowed(slice_##type)  sv, \
    borrowed(algo_pred_fn)  pred, \
    borrowed(void*)         ctx) \
{ \
    require_msg(pred != NULL, "algo_filter_slice_" #type ": pred cannot be NULL"); \
    require_msg((out != NULL) || (out_cap == 0u), \
        "algo_filter_slice_" #type ": out cannot be NULL"); \
    require_msg(sv.len == 0 || sv.ptr != NULL, \
        "algo_filter_slice_" #type ": non-empty slice has NULL ptr"); \
    if (sv.len == 0 || out_cap == 0) { return 0; } \
    usize _written = 0; \
    /*@ loop invariant 0 <= _i <= sv.len; \
        loop invariant 0 <= _written <= _i && _written < out_cap; \
        loop invariant rest: \forall integer j; _i <= j < sv.len ==> sv.ptr[j] == \at(sv.ptr[j], Pre); \
        loop invariant kept: \forall integer w; 0 <= w < _written ==> \
          \exists integer j; w <= j < _i && out[w] == \at(sv.ptr[j], Pre); \
        loop assigns _i, _written, out[0 .. out_cap - 1]; \
        loop variant sv.len - _i; */ \
    for (usize _i = 0; _i < sv.len; _i++) { \
        /*@ calls algo_any_pred; */ \
        if (pred(&sv.ptr[_i], ctx)) { \
            out[_written++] = sv.ptr[_i]; \
            if (_written >= out_cap) { break; } \
        } \
    } \
    return _written; \
}

#endif /* CANON_ALGO_FILTER_H */
