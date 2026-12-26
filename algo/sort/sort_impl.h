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
 * @file sort_impl.h
 * @brief Pure implementation logic for Canon-C sort (stable hybrid sort)
 *
 * This file contains the function bodies for algo_sort() and
 * algo_is_sorted(), plus the four internal helpers they depend on.
 * It has zero naming assumptions beyond the fixed function names —
 * every linkage specifier for public functions comes from ALGO_SORT_LINKAGE
 * set by the includer. Do NOT include this file directly. Include sort.h
 * (header-only) or use sort_decl.h + sort_defn.h for separate compilation.
 *
 * Internal helpers:
 * ────────────────────────────────────────────────────────────────────────────
 * All four helpers are always static inline regardless of ALGO_SORT_LINKAGE.
 * They are translation-unit-local implementation details, never externally
 * visible, and not declared in sort_decl.h:
 *
 *   algo_sort_swap_             — swaps two elements, of any size
 *   algo_insertion_sort_range_  — insertion sort over index range [left, right)
 *   algo_merge_                 — merges [left, mid) and [mid, right) via temp
 *   algo_merge_sort_range_      — bottom-up merge sort over [left, right)
 *
 * ALGO_SORT_LINKAGE applies only to the two public functions: algo_sort
 * and algo_is_sorted.
 *
 * Internal helpers omit borrowed() annotations — ownership is enforced
 * at the public API boundary only.
 *
 * Algorithm: stable hybrid insertion/merge sort
 * ────────────────────────────────────────────────────────────────────────────
 * algo_sort selects between two strategies based on len and temp availability:
 *   len < 2           → no-op
 *   len < 16          → insertion sort (O(n²) worst, O(n) best, cache-friendly)
 *   len >= 16 + temp  → merge sort (O(n log n) guaranteed, stable)
 *   len >= 16, !temp  → insertion sort fallback (O(n²))
 *
 * Merge sort is bottom-up: runs of 8 elements sorted by insertion, then
 * merged in pairs, the width doubling each pass; no recursion (VERIFY-068).
 * The <= comparator in the merge step ensures stability — equal elements
 * from the left half always precede those from the right half.
 *
 * algo_is_sorted performs a single left-to-right pass, returning false on
 * the first adjacent pair that is out of order.
 *
 * Contract convention:
 * ────────────────────────────────────────────────────────────────────────────
 * Both public functions enforce base != NULL, unless len is 0, via
 * require_msg, as every generic function of algo/ does (API-004): an empty
 * sequence may have no storage, a dynvec before its first push for one. The
 * len < 2 early return is a separate check AFTER the contract.
 *
 * No size of an element is refused. Until VERIFY-339 one over 256 bytes
 * was, and only at the first swap: data that came in order hid it.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * sort_impl.h includes only:
 *   - sort_mangle.h
 *   - core/primitives/types.h
 *   - core/primitives/contract.h
 *   - core/primitives/compare.h
 *   - core/primitives/ptr.h
 *   - core/memory.h
 *   - core/ownership.h
 *
 * @sa sort.h        — user-facing entry point (include this)
 * @sa sort_mangle.h — name conventions and size constants
 * @sa sort_decl.h   — forward declarations for separate compilation
 * @sa sort_defn.h   — definitions for separate compilation
 */

/* ============================================================================
 * Guard: this file must be included with a linkage specifier set
 * ========================================================================= */
#ifndef ALGO_SORT_LINKAGE
    #error "sort_impl.h must not be included directly. Include sort.h instead."
#endif

#include "sort_mangle.h"

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/primitives/compare.h"
#include "core/primitives/ptr.h"
#include "core/memory.h"
#include "core/ownership.h"

/* ============================================================================
 * Internal helpers — always static inline, never externally visible
 * ========================================================================= */

/**
 * @brief Swaps two elements of elem_size bytes
 *
 * With core/memory.h's mem_swap, which takes CANON_MEM_SWAP_MAX bytes at
 * most: a larger element is swapped in pieces of that size.
 *
 * @param a         Pointer to first element (borrowed, modified in place)
 * @param b         Pointer to second element (borrowed, modified in place)
 * @param elem_size Size in bytes of each element (any)
 */
/*@
    requires elem_size > 0;
    requires \valid((char*)a + (0 .. elem_size - 1)) && \valid((char*)b + (0 .. elem_size - 1));
    requires \separated((char*)a + (0 .. elem_size - 1), (char*)b + (0 .. elem_size - 1));
    assigns ((char*)a)[0 .. elem_size - 1], ((char*)b)[0 .. elem_size - 1];
 */
static inline void algo_sort_swap_(void* a, void* b, usize elem_size) {
    u8*   x    = (u8*)a;
    u8*   y    = (u8*)b;
    usize done = 0;

    /*@ loop invariant 0 <= done <= elem_size;
        loop assigns done, ((char*)a)[0 .. elem_size - 1], ((char*)b)[0 .. elem_size - 1];
        loop variant elem_size - done;
     */
    while (done < elem_size) {
        usize rest  = elem_size - done;
        usize piece = (rest < CANON_MEM_SWAP_MAX) ? rest : CANON_MEM_SWAP_MAX;
        mem_swap(&x[done], &y[done], piece);
        done += piece;
    }
}

/**
 * @brief Insertion sort over index range [left, right) within base
 *
 * O(n²) worst case, O(n) best case on nearly-sorted input. Cache-friendly
 * for small ranges. Stable — equal elements preserve original relative order.
 * Used directly by algo_sort for len < 16, and by algo_merge_sort_range_ for
 * its runs of 8 elements (the last may be shorter).
 *
 * @param base      Pointer to array start (borrowed, modified in place)
 * @param left      Inclusive start index
 * @param right     Exclusive end index
 * @param elem_size Size in bytes of each element
 * @param cmp       Comparator (borrowed)
 * @param ctx       Optional context (borrowed, may be NULL)
 */
/*@
    requires algo_span(base, right, elem_size) && left < right;
    requires \valid((char*)base + (left * elem_size .. right * elem_size - 1));
    requires CANON_WP_CMP_IS_(cmp);
    assigns ((char*)base)[left * elem_size .. right * elem_size - 1];
 */
static inline void algo_insertion_sort_range_(
    void*       base,
    usize       left,
    usize       right,
    usize       elem_size,
    algo_cmp_fn cmp,
    void*       ctx)
{
    /*@ loop invariant left + 1 <= i <= right;
        loop assigns i, ((char*)base)[left * elem_size .. right * elem_size - 1];
        loop variant right - i;
     */
    for (usize i = left + 1u; i < right; i++) {
        /*@ loop invariant left <= j <= i;
            loop assigns j, ((char*)base)[left * elem_size .. right * elem_size - 1];
            loop variant j;
         */
        for (usize j = i; j > left; j--) {
            void* a = ptr_elem(base, j - 1u, elem_size);
            void* b = ptr_elem(base, j,     elem_size);
            /*@ assert first: 0 <= left * elem_size <= (j - 1) * elem_size; */
            /*@ assert next: (j - 1) * elem_size + elem_size == j * elem_size; */
            /*@ assert last: j * elem_size + elem_size <= right * elem_size; */
            /*@ calls algo_any_cmp; */
            if (cmp(a, b, ctx) <= 0) { break; }
            algo_sort_swap_(a, b, elem_size);
        }
    }
}

/**
 * @brief Merges two sorted adjacent sub-ranges [left, mid) and [mid, right)
 *        using temp as scratch space
 *
 * Copies the merged result into temp, then writes it back into base at
 * [left, right). The <= comparator ensures stability: equal elements from
 * the left half are placed before those from the right half.
 *
 * @param base      Pointer to array start (borrowed, modified in place)
 * @param left      Inclusive start index of left half
 * @param mid       Exclusive end of left half / inclusive start of right half
 * @param right     Exclusive end index of right half
 * @param elem_size Size in bytes of each element
 * @param cmp       Comparator (borrowed)
 * @param ctx       Optional context (borrowed, may be NULL)
 * @param temp      Scratch buffer with capacity for at least (right-left) elements
 */
/*@
    requires algo_span(base, right, elem_size) && left < right;
    requires \valid((char*)base + (left * elem_size .. right * elem_size - 1));
    requires CANON_WP_CMP_IS_(cmp);
    requires left <= mid <= right;
    requires \valid((char*)temp + (0 .. (right - left) * elem_size - 1));
    requires \separated((char*)temp + (0 .. (right - left) * elem_size - 1), (char*)base + (left * elem_size .. right * elem_size - 1));
    assigns ((char*)temp)[0 .. (right - left) * elem_size - 1], ((char*)base)[left * elem_size .. right * elem_size - 1];
 */
static inline void algo_merge_(
    void*       base,
    usize       left,
    usize       mid,
    usize       right,
    usize       elem_size,
    algo_cmp_fn cmp,
    void*       ctx,
    void*       temp)
{
    usize i = left;
    usize j = mid;
    usize k = 0;

    /*@ loop invariant left <= i <= mid && mid <= j <= right;
        loop invariant k == (i - left) + (j - mid);
        loop assigns i, j, k, ((char*)temp)[0 .. (right - left) * elem_size - 1];
        loop variant (mid - i) + (right - j);
     */
    while ((i < mid) && (j < right)) {
        const void* le = ptr_elem_const(base, i, elem_size);
        const void* re = ptr_elem_const(base, j, elem_size);
        /*@ assert left_in: left * elem_size <= i * elem_size && i * elem_size + elem_size <= right * elem_size; */
        /*@ assert right_in: left * elem_size <= j * elem_size && j * elem_size + elem_size <= right * elem_size; */
        /*@ assert temp_in: 0 <= k * elem_size && k * elem_size + elem_size <= (right - left) * elem_size; */
        /*@ calls algo_any_cmp; */
        /* <= for stability: equal elements from left half come first */
        if (cmp(le, re, ctx) <= 0) {
            mem_copy(ptr_elem(temp, k, elem_size), le, elem_size);
            i++;
        } else {
            mem_copy(ptr_elem(temp, k, elem_size), re, elem_size);
            j++;
        }
        k++;
    }
    /*@ loop invariant left <= i <= mid && mid <= j <= right;
        loop invariant k == (i - left) + (j - mid);
        loop assigns i, k, ((char*)temp)[0 .. (right - left) * elem_size - 1];
        loop variant mid - i;
     */
    while (i < mid) {
        /*@ assert left_rest: left * elem_size <= i * elem_size && i * elem_size + elem_size <= right * elem_size; */
        /*@ assert temp_left: 0 <= k * elem_size && k * elem_size + elem_size <= (right - left) * elem_size; */
        mem_copy(ptr_elem(temp, k, elem_size),
                 ptr_elem_const(base, i, elem_size), elem_size);
        i++; k++;
    }
    /*@ loop invariant i == mid && mid <= j <= right;
        loop invariant k == (i - left) + (j - mid);
        loop assigns j, k, ((char*)temp)[0 .. (right - left) * elem_size - 1];
        loop variant right - j;
     */
    while (j < right) {
        /*@ assert right_rest: left * elem_size <= j * elem_size && j * elem_size + elem_size <= right * elem_size; */
        /*@ assert temp_right: 0 <= k * elem_size && k * elem_size + elem_size <= (right - left) * elem_size; */
        mem_copy(ptr_elem(temp, k, elem_size),
                 ptr_elem_const(base, j, elem_size), elem_size);
        j++; k++;
    }

    /*@ assert whole: left * elem_size + (right - left) * elem_size == right * elem_size; */
    mem_copy(ptr_elem(base, left, elem_size), temp, (right - left) * elem_size);
}

/**
 * @brief Bottom-up merge sort over index range [left, right)
 *
 * Sorts [left, right) in runs of 8 elements by insertion sort (the last
 * run may be shorter), then merges adjacent runs in pairs via algo_merge_,
 * the run width doubling each pass, until one run covers the range. The
 * hybrid is faster in practice, insertion sort outperforming merge sort at
 * small sizes. Runs of 8 keep the comparisons of the recursive form this
 * replaces, whose insertion-sorted pieces had 8 to 15 elements: the same
 * count at power-of-two lengths, and about as many elsewhere (VERIFY-068).
 * The passes are loops: no recursion (MISRA C:2012 rule 17.2), and a fixed
 * stack, whatever the length.
 *
 * Each pass leaves [left, right) in sorted runs of the pass's width, the
 * last one possibly shorter; a last run without a partner stays as it is
 * until a wider pass merges it. Merging adjacent runs with algo_merge_'s <=
 * keeps the sort stable, as the recursive form it replaces was.
 *
 * @param base      Pointer to array start (borrowed, modified in place)
 * @param left      Inclusive start index
 * @param right     Exclusive end index (right - left >= 1)
 * @param elem_size Size in bytes of each element
 * @param cmp       Comparator (borrowed)
 * @param ctx       Optional context (borrowed, may be NULL)
 * @param temp      Scratch buffer with capacity for at least (right-left) elements
 */
/*@
    requires algo_span(base, right, elem_size) && left < right;
    requires \valid((char*)base + (left * elem_size .. right * elem_size - 1));
    requires CANON_WP_CMP_IS_(cmp);
    requires \valid((char*)temp + (0 .. (right - left) * elem_size - 1));
    requires \separated((char*)temp + (0 .. (right - left) * elem_size - 1), (char*)base + (left * elem_size .. right * elem_size - 1));
    assigns ((char*)temp)[0 .. (right - left) * elem_size - 1], ((char*)base)[left * elem_size .. right * elem_size - 1];
 */
static inline void algo_merge_sort_range_(
    void*       base,
    usize       left,
    usize       right,
    usize       elem_size,
    algo_cmp_fn cmp,
    void*       ctx,
    void*       temp)
{
    usize n     = right - left;
    usize start = left;
    usize width = 8u;

    /* Runs of 8 elements, sorted by insertion; the last may be shorter. */
    /*@ loop invariant left <= start < right;
        loop assigns start, ((char*)base)[left * elem_size .. right * elem_size - 1];
        loop variant right - start;
     */
    while ((right - start) > 8u) {
        /*@ assert run: left * elem_size <= start * elem_size && (start + 8) * elem_size <= right * elem_size; */
        algo_insertion_sort_range_(base, start, start + 8u, elem_size, cmp, ctx);
        start += 8u;
    }
    /*@ assert last_run: left * elem_size <= start * elem_size; */
    algo_insertion_sort_range_(base, start, right, elem_size, cmp, ctx);

    /* Adjacent runs of `width` elements merged in pairs, the width doubling
       each pass. No sum below overflows: each stays below right. */
    /*@ loop invariant 8 <= width && (width == 8 || width <= n);
        loop assigns width, ((char*)temp)[0 .. (right - left) * elem_size - 1], ((char*)base)[left * elem_size .. right * elem_size - 1];
        loop variant n - width;
     */
    while (width < n) {
        usize lo = left;
        /*@ loop invariant left <= lo <= right;
            loop assigns lo, ((char*)temp)[0 .. (right - left) * elem_size - 1], ((char*)base)[left * elem_size .. right * elem_size - 1];
            loop variant right - lo;
         */
        while ((right - lo) > width) {
            usize mid = lo + width;
            usize hi  = ((right - mid) > width) ? (mid + width) : right;
            /*@ assert pair: left * elem_size <= lo * elem_size && hi * elem_size <= right * elem_size; */
            /*@ assert room: 0 <= (hi - lo) * elem_size <= (right - left) * elem_size; */
            algo_merge_(base, lo, mid, hi, elem_size, cmp, ctx, temp);
            lo = hi;
        }
        /* Past half the length, this pass made one run of [left, right). */
        width = (width > (n / 2u)) ? n : (2u * width);
    }
}

/* ============================================================================
 * algo_sort — stable hybrid sort of a flat array
 * ========================================================================= */

/**
 * @brief Sorts a flat array in place using a stable hybrid insertion/merge sort
 *
 * Selects the sort strategy based on len and temp_buffer availability:
 *   len < 2                         → no-op, returns immediately
 *   len < 16                        → insertion sort
 *   len >= 16 and temp_buffer valid → merge sort (O(n log n), stable)
 *   len >= 16 and temp_buffer NULL  → insertion sort fallback (O(n²))
 *
 * temp_buffer must hold at least len * elem_size bytes. Its contents are
 * undefined after the call. It must not overlap with base.
 *
 * @param base        Pointer to first element (borrowed, modified in place)
 * @param len         Number of elements (0 and 1 are valid — no-op)
 * @param elem_size   Size in bytes of each element (any but 0)
 * @param cmp         Three-way comparator (borrowed)
 * @param ctx         Optional context passed to cmp (borrowed, may be NULL)
 * @param temp_buffer Caller-provided scratch buffer of len * elem_size bytes,
 *                    or NULL to force insertion sort (borrowed)
 *
 * @pre base      != NULL, unless len == 0 — triggers require_msg
 * @pre elem_size > 0     — triggers require_msg
 * @pre cmp       != NULL — triggers require_msg
 *
 * @post Array elements are in non-decreasing order according to cmp
 * @post Equal elements preserve their original relative order (stable)
 * @post temp_buffer contents are undefined after return
 * @post No allocations performed
 *
 * Performance:
 * - Time:  O(n log n) with temp_buffer; O(n²) without
 * - Space: O(n) temp_buffer (caller-provided); O(1) stack, the
 *          CANON_MEM_SWAP_MAX bytes of mem_swap; no recursion
 */
/*@
    requires algo_span(base, len, elem_size);
    requires len == 0 || \valid((char*)base + (0 .. len * elem_size - 1));
    requires CANON_WP_CMP_IS_(cmp);
    requires len < 16 || temp_buffer == \null ||
             (\valid((char*)temp_buffer + (0 .. len * elem_size - 1)) &&
              \separated((char*)temp_buffer + (0 .. len * elem_size - 1), (char*)base + (0 .. len * elem_size - 1)));
    behavior buffer:
      assumes len >= 16 && temp_buffer != \null;
      assigns ((char*)base)[0 .. len * elem_size - 1], ((char*)temp_buffer)[0 .. len * elem_size - 1];
    behavior in_place:
      assumes len < 16 || temp_buffer == \null;
      assigns ((char*)base)[0 .. len * elem_size - 1];
    complete behaviors;
    disjoint behaviors;
 */
ALGO_SORT_LINKAGE void algo_sort(
    borrowed(void*)         base,
    usize                   len,
    usize                   elem_size,
    borrowed(algo_cmp_fn)   cmp,
    borrowed(void*)         ctx,
    borrowed(void*)         temp_buffer)
{
    require_msg((base != NULL) || (len == 0u), "algo_sort: base cannot be NULL");
    require_msg(elem_size > 0u,     "algo_sort: elem_size must be > 0");
    require_msg(cmp       != NULL, "algo_sort: cmp cannot be NULL");

    if (len < 2u) { return; }

    if ((len < 16u) || !temp_buffer) {
        algo_insertion_sort_range_(base, 0, len, elem_size, cmp, ctx);
    } else {
        algo_merge_sort_range_(base, 0, len, elem_size, cmp, ctx, temp_buffer);
    }
}

/* ============================================================================
 * algo_is_sorted — non-destructive sorted check over a flat array
 * ========================================================================= */

/**
 * @brief Returns true if a flat array is sorted according to cmp
 *
 * Performs a single left-to-right pass, comparing each adjacent pair.
 * Short-circuits on the first out-of-order pair. The array is never modified.
 *
 * Empty and single-element arrays return true — vacuously sorted.
 *
 * @param base      Pointer to first element (borrowed, read-only)
 * @param len       Number of elements (0 and 1 are valid — returns true)
 * @param elem_size Size in bytes of each element (must be > 0)
 * @param cmp       Comparator (borrowed)
 * @param ctx       Optional context passed to cmp (borrowed, may be NULL)
 *
 * @pre base      != NULL, unless len == 0 — triggers require_msg
 * @pre elem_size > 0     — triggers require_msg
 * @pre cmp       != NULL — triggers require_msg
 *
 * @return true if sorted or len < 2, false on first out-of-order pair
 *
 * Performance:
 * - Time:  O(n) worst case; O(1) on first out-of-order pair
 * - Space: O(1)
 */
/*@
    requires algo_span(base, len, elem_size);
    requires len == 0 || \valid_read((char*)base + (0 .. len * elem_size - 1));
    requires CANON_WP_CMP_IS_(cmp);
    assigns \nothing;
    ensures \result <==> \forall integer j; 0 < j < len ==> algo_order(cmp, algo_at(base, j - 1, elem_size), algo_at(base, j, elem_size), (char*)ctx) <= 0;
 */
ALGO_SORT_LINKAGE bool algo_is_sorted(
    borrowed(const void*)   base,
    usize                   len,
    usize                   elem_size,
    borrowed(algo_cmp_fn)   cmp,
    borrowed(void*)         ctx)
{
    require_msg((base != NULL) || (len == 0u), "algo_is_sorted: base cannot be NULL");
    require_msg(elem_size > 0u,     "algo_is_sorted: elem_size must be > 0");
    require_msg(cmp       != NULL, "algo_is_sorted: cmp cannot be NULL");

    if (len < 2u) { return true; }

    /*@ loop invariant 1 <= i <= len;
        loop invariant \forall integer j; 0 < j < i ==> algo_order(cmp, algo_at(base, j - 1, elem_size), algo_at(base, j, elem_size), (char*)ctx) <= 0;
        loop assigns i;
        loop variant len - i;
     */
    for (usize i = 1; i < len; i++) {
        const void* before = ptr_elem_const(base, i - 1u, elem_size);
        const void* elem   = ptr_elem_const(base, i,     elem_size);
        /*@ calls algo_any_cmp; */
        if (cmp(before, elem, ctx) > 0) {
            /*@ assert out_of_order: 0 < i < len && CANON_WP_SAYS_(!(algo_order(cmp, algo_at(base, i - 1, elem_size), algo_at(base, i, elem_size), (char*)ctx) <= 0)); */
            return false;
        }
    }
    return true;
}
