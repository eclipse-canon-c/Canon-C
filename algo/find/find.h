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
 * @file find.h
 * @brief Locate the first element in a sequence matching a predicate
 *
 * This is the entry point for header-only usage. Including this file
 * generates a statically-inlined implementation of algo_find, plus
 * typed macro wrappers and the DEFINE_ALGO_FIND instantiation macro.
 *
 * For separate compilation (external linkage), use find_decl.h in
 * headers and find_defn.h in exactly one .c file instead.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * QUICK START
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Level 1 — Generic (void* interface, works on any type):
 * ```c
 * static bool is_negative(const void* elem, void* ctx) {
 *     (void)ctx;
 *     return *(const int*)elem < 0;
 * }
 *
 * int arr[] = {5, 3, -2, 7};
 * usize idx;
 * const void* elem;
 * bool found = algo_find(arr, 4, sizeof(int), is_negative, NULL, &idx, &elem);
 * if (found) { ... }
 * ```
 *
 * Level 2 — Typed macro (compile-time sizeof, typed output pointer):
 * ```c
 * const int* p = NULL;
 * bool found = ALGO_FIND_TYPED(arr, 4, int, is_negative, NULL, &idx, &p);
 * ```
 *
 * Level 3 — Typed slice instantiation (returns option_##type):
 * ```c
 * DEFINE_SLICE(int)
 * CANON_OPTION(int)          // must be called before DEFINE_ALGO_FIND
 * DEFINE_ALGO_FIND(int)
 *
 * slice_int sv = slice_int_from(arr, 4);
 *
 * option_int opt = algo_find_slice_int(sv, is_negative, NULL);
 * if (option_int_is_some(opt)) { int val = option_int_unwrap(opt); }
 *
 * option_usize at = algo_find_index_slice_int(sv, is_negative, NULL);
 * if (option_usize_is_some(at)) { usize idx = option_usize_unwrap(at); }
 * ```
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * API SUMMARY
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Generic:
 *   algo_find(base, len, elem_size, pred, ctx, out_index, out_elem) → bool
 *
 * Typed macro:
 *   ALGO_FIND_TYPED(base, len, Type, pred, ctx, out_index, out_elem_ptr) → bool
 *
 * Typed instantiation (call DEFINE_ALGO_FIND(type) first):
 *   algo_find_slice_##type(sv, pred, ctx) → option_##type
 *   algo_find_index_slice_##type(sv, pred, ctx) → option_usize
 *
 * An empty sequence, len == 0, is valid whatever its pointer, NULL too:
 * nothing is found.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * PERFORMANCE
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Time complexity — all three API levels:
 *
 *   algo_find / ALGO_FIND_TYPED / algo_find_slice_##type /
 *   algo_find_index_slice_##type
 *     Best case:  O(1) — first element matches pred (immediate return), or
 *                         len == 0 (immediate false before any iteration)
 *     Worst case: O(n) — no element matches (full scan), n = len
 *     Average:    O(k) where k = index of first match + 1
 *
 * Space complexity — all variants:
 *   O(1) — no heap allocation, no recursion, constant stack frame.
 *
 * Pred calls:
 *   0 (len == 0) to n (no match). Stops on first match.
 *   pred is never called with a NULL elem pointer.
 *
 * Output parameters (generic and typed macro levels):
 *   out_index and out_elem are optional — passing NULL skips the write.
 *   On no match, neither output parameter is written. Checking the bool
 *   return value before reading outputs is required.
 *
 * Level comparison:
 *   Level 1 — Generic: one stride multiply per element (ptr_elem_const).
 *   Level 2 — Typed macro: sizeof(Type) is a compile-time constant,
 *              eliminating the multiply in optimized builds.
 *   Level 3 — Typed slice (algo_find_slice_##type): returns option_##type
 *              by value — no output pointer, no stride multiply.
 *              Preferred when the element value is needed.
 *   Level 3 — Index variant (algo_find_index_slice_##type): returns the
 *              index, an option_usize. Use when position matters more than
 *              the value; no element is copied.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * PREDICATE SIGNATURE
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * All levels use algo_pred_fn from core/primitives/compare.h:
 *   bool pred(const void* elem, void* ctx)
 *
 * Return true to select the element as the match.
 * elem is never NULL — it always points to a valid input element.
 * ctx is the optional caller context passed through unchanged; may be NULL.
 *
 * @sa find_mangle.h  — name customization for slice variants
 * @sa find_decl.h    — forward declaration for separate compilation
 * @sa find_defn.h    — definition for separate compilation
 * @sa find_impl.h    — pure logic (do not include directly)
 * @sa core/primitives/compare.h  — algo_pred_fn definition
 * @sa semantics/option/option.h  — option_##type and option_usize, returned by
 *                                  the slice variants
 */

#ifndef CANON_ALGO_FIND_H
#define CANON_ALGO_FIND_H

#include "core/primitives/types.h"
#include "core/primitives/sizes.h"
#include "core/primitives/contract.h"
#include "core/primitives/compare.h"
#include "core/primitives/ptr.h"
#include "core/memory.h"
#include "core/slice.h"
#include "core/ownership.h"
#include "semantics/option/option.h"

/*
 * The functions, static inline. After find_decl.h they are another
 * file's, and this header only adds its macros to them.
 */
#ifndef CANON_ALGO_FIND_DECL_H
#define ALGO_FIND_LINKAGE static inline
#include "find_impl.h"   /* implementation logic — NOT find_defn.h */
#undef ALGO_FIND_LINKAGE
#endif

/*
 * option_usize, an index or None (API-004): shared with data/bitset.h and
 * util/str/str_view.h, under their guard. A program that makes option_usize
 * itself first defines CANON_OPTION_USIZE_DEFINED too.
 */
#ifndef CANON_OPTION_USIZE_DEFINED
#define CANON_OPTION_USIZE_DEFINED
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
CANON_OPTION(usize)
#endif

/* ════════════════════════════════════════════════════════════════════════════
   Typed macro — recommended for direct array use

   The compiler checks that an array given holds Type.
   ════════════════════════════════════════════════════════════════════════════ */

/* 0u, with a diagnostic from the compiler if p does not point to Type, or,
 * for the output, to a pointer to a const Type: two pointers that must have
 * one type are compared, and neither is evaluated. A void* passes, as
 * anywhere in C (VERIFY-339).
 * In two pairs of parentheses: in one, Visual C++'s /analyze warns of the
 * operator inside sizeof wherever a macro is used (C6334; VERIFY-342). */
/* NOLINTBEGIN(bugprone-sizeof-expression): each only compares two types */
#define ALGO_FIND_TYPE_CHECK_(p, Type)  (0u * sizeof(((p) == (Type*)NULL)))
#define ALGO_FIND_OUT_CHECK_(p, Type)   (0u * sizeof(((p) == (Type const**)NULL)))
/* NOLINTEND(bugprone-sizeof-expression) */

/**
 * @def ALGO_FIND_TYPED(base, len, Type, pred, ctx, out_index, out_elem_ptr)
 * @brief Type-safe find over a C array with optional typed output pointer
 *
 * Wraps algo_find() with automatic sizeof(Type) and avoids the
 * void** cast on the output element pointer at the call site: the macro has
 * it, after the check that the pointer is a const Type**.
 *
 * @param base         Input array of Type (borrowed, read-only)
 * @param len          Number of elements
 * @param Type         Element type of base
 * @param pred         Predicate: bool (*)(const void*, void*) (borrowed)
 * @param ctx          Optional context (borrowed, may be NULL)
 * @param out_index    Optional usize* — receives index of match (may be NULL)
 * @param out_elem_ptr Optional const Type** — receives pointer to match (may be NULL)
 *
 * @return bool — true if found, false otherwise
 */
#define ALGO_FIND_TYPED(base, len, Type, pred, ctx, out_index, out_elem_ptr) \
    algo_find( \
        (base), (len), \
        sizeof(Type) + ALGO_FIND_TYPE_CHECK_(base, Type) \
            + ALGO_FIND_OUT_CHECK_(out_elem_ptr, Type), \
        (pred), (ctx), \
        (out_index), \
        (const void**)(out_elem_ptr))

/* ════════════════════════════════════════════════════════════════════════════
   DEFINE_ALGO_FIND — typed slice + option variants per element type
   ════════════════════════════════════════════════════════════════════════════
   Requires:
   - DEFINE_SLICE(type)   from core/slice.h
   - CANON_OPTION(type)   from semantics/option/option.h
   Both must be called BEFORE DEFINE_ALGO_FIND(type).
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Generates find functions operating directly on slice_##type
 *
 * Prerequisites (must be called before this macro):
 * - DEFINE_SLICE(type)  — provides slice_##type
 * - CANON_OPTION(type)  — provides option_##type, option_##type##_some(),
 *                         option_##type##_none(). For usize this header
 *                         has it already.
 *
 * Generated functions:
 *
 *   algo_find_slice_##type(sv, pred, ctx) → option_##type
 *     Returns Some(value) on first match, None if empty or no match.
 *
 *   algo_find_index_slice_##type(sv, pred, ctx) → option_usize
 *     Returns Some(index) of the first match, None if empty or no match.
 *
 * Empty slice safety: sv.ptr may be NULL when sv.len == 0 (valid per
 * slice.h). The loop never executes when sv.len == 0. Only pred is
 * required to be non-NULL.
 *
 * @param type Element type — must match prior DEFINE_SLICE and CANON_OPTION calls
 *
 * Example:
 * ```c
 * DEFINE_SLICE(int)
 * CANON_OPTION(int)
 * DEFINE_ALGO_FIND(int)
 *
 * static bool is_negative(const void* e, void* ctx) {
 *     (void)ctx; return *(const int*)e < 0;
 * }
 *
 * int buf[] = {5, 3, -2, 7};
 * slice_int sv = slice_int_from(buf, 4);
 *
 * option_int opt = algo_find_slice_int(sv, is_negative, NULL);
 * if (option_int_is_some(opt)) {
 *     int val = option_int_unwrap(opt); // val == -2
 * }
 *
 * option_usize at = algo_find_index_slice_int(sv, is_negative, NULL); // Some(2)
 * ```
 */
#define DEFINE_ALGO_FIND(type) \
\
/** \
 * @brief Returns the first element in slice_##type satisfying pred \
 * \
 * @param sv   Input slice (borrowed, read-only) \
 * @param pred Predicate function (algo_pred_fn) \
 * @param ctx  Optional context (borrowed, may be NULL) \
 * @return option_##type — Some(value) on match, None if not found or empty \
 */ \
/*@ requires sv.len == 0 || (sv.ptr != \null && \valid_read(sv.ptr + (0 .. sv.len - 1))); \
    requires CANON_WP_PRED_IS_(pred); \
    assigns \nothing; \
    ensures \result.has_value <==> \exists integer j; 0 <= j < sv.len && algo_matches(pred, (char*)(sv.ptr + j), (char*)ctx); \
    ensures \result.has_value ==> \exists integer j; 0 <= j < sv.len && algo_matches(pred, (char*)(sv.ptr + j), (char*)ctx) && \
            \result.value == sv.ptr[j] && (\forall integer k; 0 <= k < j ==> !algo_matches(pred, (char*)(sv.ptr + k), (char*)ctx)); */ \
static inline MANGLE_OPTION_TYPE(type) ALGO_FIND_SLICE_FN(type)( \
    borrowed(slice_##type)  sv, \
    borrowed(algo_pred_fn)  pred, \
    borrowed(void*)         ctx) \
{ \
    require_msg(pred != NULL, \
        "algo_find_slice_" #type ": pred cannot be NULL"); \
    require_msg(sv.len == 0 || sv.ptr != NULL, \
        "algo_find_slice_" #type ": non-empty slice has NULL ptr"); \
    /*@ loop invariant 0 <= _i <= sv.len; \
        loop invariant \forall integer j; 0 <= j < _i ==> !algo_matches(pred, (char*)(sv.ptr + j), (char*)ctx); \
        loop assigns _i; \
        loop variant sv.len - _i; */ \
    for (usize _i = 0; _i < sv.len; _i++) { \
        /*@ calls algo_any_pred; */ \
        if (pred(&sv.ptr[_i], ctx)) { \
            return MANGLE_OPTION_SOME(type)(sv.ptr[_i]); \
        } \
    } \
    return MANGLE_OPTION_NONE(type)(); \
} \
\
/** \
 * @brief Returns the index of the first element in slice_##type satisfying pred \
 * \
 * @param sv   Input slice (borrowed, read-only) \
 * @param pred Predicate function (algo_pred_fn) \
 * @param ctx  Optional context (borrowed, may be NULL) \
 * @return option_usize — Some(index) of the first match, None if not found or empty \
 */ \
/*@ requires sv.len == 0 || (sv.ptr != \null && \valid_read(sv.ptr + (0 .. sv.len - 1))); \
    requires CANON_WP_PRED_IS_(pred); \
    assigns \nothing; \
    ensures \result.has_value <==> \exists integer j; 0 <= j < sv.len && algo_matches(pred, (char*)(sv.ptr + j), (char*)ctx); \
    ensures \result.has_value ==> 0 <= \result.value < sv.len && algo_matches(pred, (char*)(sv.ptr + \result.value), (char*)ctx) && \
            (\forall integer j; 0 <= j < \result.value ==> !algo_matches(pred, (char*)(sv.ptr + j), (char*)ctx)); */ \
static inline option_usize ALGO_FIND_INDEX_SLICE_FN(type)( \
    borrowed(slice_##type)  sv, \
    borrowed(algo_pred_fn)  pred, \
    borrowed(void*)         ctx) \
{ \
    require_msg(pred != NULL, \
        "algo_find_index_slice_" #type ": pred cannot be NULL"); \
    require_msg(sv.len == 0 || sv.ptr != NULL, \
        "algo_find_index_slice_" #type ": non-empty slice has NULL ptr"); \
    /*@ loop invariant 0 <= _i <= sv.len; \
        loop invariant \forall integer j; 0 <= j < _i ==> !algo_matches(pred, (char*)(sv.ptr + j), (char*)ctx); \
        loop assigns _i; \
        loop variant sv.len - _i; */ \
    for (usize _i = 0; _i < sv.len; _i++) { \
        /*@ calls algo_any_pred; */ \
        if (pred(&sv.ptr[_i], ctx)) { return option_usize_some(_i); } \
    } \
    return option_usize_none(); \
}

#endif /* CANON_ALGO_FIND_H */
