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
 * @file reverse_impl.h
 * @brief Pure implementation logic for Canon-C reverse (in-place reversal and palindrome check)
 *
 * This file contains the function bodies for algo_reverse() and
 * algo_is_palindrome(). It has zero naming assumptions beyond the fixed
 * function names — every linkage specifier comes from ALGO_REVERSE_LINKAGE
 * set by the includer. Do NOT include this file directly. Include reverse.h
 * (header-only) or use reverse_decl.h + reverse_defn.h for separate compilation.
 *
 * Algorithm: two-pointer in-place swap
 * ────────────────────────────────────────────────────────────────────────────
 * algo_reverse — maintains a left pointer (starts at element 0) and a right
 *               pointer (starts at element len-1). Swaps the elements at each
 *               pointer with core/memory.h's mem_swap, then advances left
 *               forward and right backward until they meet. Performs exactly
 *               ⌊n/2⌋ swaps. Empty and single-element inputs are no-ops.
 *
 * algo_is_palindrome — performs the same two-pointer traversal but compares
 *                      elements instead of swapping them. Short-circuits on
 *                      the first mismatch. Empty and single-element inputs
 *                      return true (vacuous palindrome — no pair can mismatch).
 *
 * The two operations are structurally dual:
 *   algo_reverse   mutates — swap at every pair
 *   algo_is_palindrome reads — compare at every pair, return false on mismatch
 *
 * Contract convention:
 * ────────────────────────────────────────────────────────────────────────────
 * Both functions enforce array != NULL, unless len is 0, via require_msg, as
 * every generic function of algo/ does (API-004): an empty sequence may have
 * no storage. The len < 2 early return is a separate check AFTER the
 * contract.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * reverse_impl.h includes only:
 *   - reverse_mangle.h
 *   - core/primitives/types.h
 *   - core/primitives/contract.h
 *   - core/primitives/compare.h
 *   - core/primitives/ptr.h
 *   - core/memory.h
 *   - core/ownership.h
 *
 * @sa reverse.h        — user-facing entry point (include this)
 * @sa reverse_mangle.h — name conventions
 * @sa reverse_decl.h   — forward declarations for separate compilation
 * @sa reverse_defn.h   — definitions for separate compilation
 */

/* ============================================================================
 * Guard: this file must be included with a linkage specifier set
 * ========================================================================= */
#ifndef ALGO_REVERSE_LINKAGE
    #error "reverse_impl.h must not be included directly. Include reverse.h instead."
#endif

#include "reverse_mangle.h"

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/primitives/compare.h"
#include "core/primitives/ptr.h"
#include "core/memory.h"
#include "core/ownership.h"

/* ============================================================================
 * algo_reverse — in-place reversal of a flat array
 * ========================================================================= */

/**
 * @brief Reverses the elements of a flat array in place
 *
 * Uses the two-pointer technique: left starts at element 0, right starts at
 * element len-1. Each iteration swaps the two elements, then advances the
 * pointers toward the center. The loop ends when left meets or passes right.
 *
 * An element may have any size: mem_swap takes CANON_MEM_SWAP_MAX bytes at
 * most, and a larger element is swapped in pieces of that size.
 *
 * Empty input (len == 0) and single-element input (len == 1) are no-ops —
 * the function returns immediately after the contract checks.
 *
 * @param array     Pointer to first element (borrowed, modified in place)
 * @param len       Number of elements (0 and 1 are valid — no-op)
 * @param elem_size Size in bytes of each element (any but 0)
 *
 * @pre array     != NULL, unless len == 0 — triggers require_msg
 * @pre elem_size >  0    — triggers require_msg
 *
 * @post array[i] and array[len-1-i] are swapped for all i in [0, ⌊len/2⌋)
 * @post Original element order is lost
 * @post No allocations performed
 *
 * Performance:
 * - Time:  O(n) — exactly ⌊n/2⌋ swaps, each copying 3 × elem_size bytes
 * - Space: O(1) — mem_swap's stack buffer, CANON_MEM_SWAP_MAX bytes
 */
/*@
    requires algo_span(array, len, elem_size);
    requires len == 0 || \valid((char*)array + (0 .. len * elem_size - 1));
    assigns ((char*)array)[0 .. len * elem_size - 1];
    ensures turned: algo_reversed{Pre, Post}((char*)array, 0, len, len, elem_size);
 */
ALGO_REVERSE_LINKAGE void algo_reverse(
    borrowed(void*) array,
    usize           len,
    usize           elem_size)
{
    require_msg((array != NULL) || (len == 0u),
        "algo_reverse: array cannot be NULL");
    require_msg(elem_size > 0u,
        "algo_reverse: elem_size must be > 0");

    if (len < 2u) { return; }

    /*@ assert fits: (len - 1) * elem_size + elem_size <= len * elem_size && len * elem_size <= CANON_USIZE_MAX; */
    u8* left  = (u8*)array;
    u8* right = (u8*)array + (len - 1u) * elem_size;

    /*@ ghost usize lo = 0; */
    /*@ ghost usize hi = len - 1; */
    /*@ loop invariant ends: lo + hi == len - 1 && 0 <= lo && 0 <= hi;
        loop invariant at_left: left == (u8*)array + lo * elem_size;
        loop invariant at_right: right == (u8*)array + hi * elem_size;
        loop invariant low: algo_reversed{Pre, Here}((char*)array, 0, lo, len, elem_size);
        loop invariant high: algo_reversed{Pre, Here}((char*)array, hi + 1, len, len, elem_size);
        loop invariant between: algo_same{Pre, Here}((char*)array, lo, hi + 1, elem_size);
        loop assigns lo, hi, left, right, ((char*)array)[0 .. len * elem_size - 1];
        loop variant hi;
     */
    while (left < right) {
        usize done = 0;
        /*@ assert order: lo * elem_size < hi * elem_size; */
        /*@ assert apart: lo < hi; */
        /*@ assert first: 0 <= lo * elem_size; */
        /*@ assert slots: lo * elem_size + elem_size <= hi * elem_size; */
        /*@ assert last: hi * elem_size + elem_size <= len * elem_size; */
        /*@ assert ahead: (lo + 1) * elem_size == lo * elem_size + elem_size && (hi + 1) * elem_size == hi * elem_size + elem_size; */
        /*@ assert unread: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)array + hi * elem_size, (char*)array + hi * elem_size, elem_size)); */
        /*@ ghost Swap: ; */
        /*@ loop invariant 0 <= done <= elem_size;
            loop invariant went_left: algo_copied{Swap, Here}((char*)right, (char*)left, done);
            loop invariant went_right: algo_copied{Swap, Here}((char*)left, (char*)right, done);
            loop invariant left_rest: algo_unchanged{Swap, Here}((char*)left, done, elem_size);
            loop invariant right_rest: algo_unchanged{Swap, Here}((char*)right, done, elem_size);
            loop assigns done, ((char*)left)[0 .. elem_size - 1], ((char*)right)[0 .. elem_size - 1];
            loop variant elem_size - done;
         */
        while (done < elem_size) {
            usize rest  = elem_size - done;
            usize piece = (rest < CANON_MEM_SWAP_MAX) ? rest : CANON_MEM_SWAP_MAX;
            /*@ assert real: left + done != \null && right + done != \null; */
            /*@ assert places: CANON_WP_SAYS_(algo_place((char*)(left + done), (char*)left, done) && algo_place((char*)(right + done), (char*)right, done)); */
            /*@ assert left_was: CANON_WP_SAYS_(algo_copied{Swap, Here}((char*)(left + done), (char*)(left + done), piece)); */
            /*@ assert right_was: CANON_WP_SAYS_(algo_copied{Swap, Here}((char*)(right + done), (char*)(right + done), piece)); */
            /*@ ghost Piece: ; */
            mem_swap(&left[done], &right[done], piece);
            /*@ assert left_ahead: CANON_WP_SAYS_(\forall integer at, n; done + piece <= at && at + n <= elem_size ==> algo_copied{Piece, Here}((char*)left + at, (char*)left + at, n)); */
            /*@ assert left_kept: CANON_WP_SAYS_(algo_unchanged{Piece, Here}((char*)left, done + piece, elem_size)); */
            /*@ assert right_ahead: CANON_WP_SAYS_(\forall integer at, n; done + piece <= at && at + n <= elem_size ==> algo_copied{Piece, Here}((char*)right + at, (char*)right + at, n)); */
            /*@ assert right_kept: CANON_WP_SAYS_(algo_unchanged{Piece, Here}((char*)right, done + piece, elem_size)); */
            /*@ assert left_got: CANON_WP_SAYS_(algo_copied{Piece, Here}((char*)(right + done), (char*)(left + done), piece)); */
            /*@ assert right_got: CANON_WP_SAYS_(algo_copied{Piece, Here}((char*)(left + done), (char*)(right + done), piece)); */
            /*@ assert left_new: CANON_WP_SAYS_(algo_copied{Swap, Here}((char*)(right + done), (char*)(left + done), piece)); */
            /*@ assert right_new: CANON_WP_SAYS_(algo_copied{Swap, Here}((char*)(left + done), (char*)(right + done), piece)); */
            /*@ assert left_old: CANON_WP_SAYS_(algo_copied{Piece, Here}((char*)left, (char*)left, done)); */
            /*@ assert right_old: CANON_WP_SAYS_(algo_copied{Piece, Here}((char*)right, (char*)right, done)); */
            /*@ assert left_done: CANON_WP_SAYS_(algo_copied{Swap, Here}((char*)right, (char*)left, done)); */
            /*@ assert right_done: CANON_WP_SAYS_(algo_copied{Swap, Here}((char*)left, (char*)right, done)); */
            /*@ assert left_now: CANON_WP_SAYS_(algo_copied{Swap, Here}((char*)right, (char*)left, done + piece)); */
            /*@ assert right_now: CANON_WP_SAYS_(algo_copied{Swap, Here}((char*)left, (char*)right, done + piece)); */
            done += piece;
        }
        /*@ assert to_left: CANON_WP_SAYS_(algo_copied{Swap, Here}((char*)right, (char*)left, elem_size)); */
        /*@ assert to_right: CANON_WP_SAYS_(algo_copied{Swap, Here}((char*)left, (char*)right, elem_size)); */
        /*@ assert below: CANON_WP_SAYS_(algo_unchanged{Swap, Here}((char*)array, 0 * elem_size, lo * elem_size)); */
        /*@ assert inner: CANON_WP_SAYS_(algo_unchanged{Swap, Here}((char*)array, (lo + 1) * elem_size, hi * elem_size)); */
        /*@ assert above: CANON_WP_SAYS_(algo_unchanged{Swap, Here}((char*)array, (hi + 1) * elem_size, len * elem_size)); */
        /*@ assert new_left: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)array + hi * elem_size, (char*)array + lo * elem_size, elem_size)); */
        /*@ assert new_right: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)array + lo * elem_size, (char*)array + hi * elem_size, elem_size)); */
        /*@ assert low_same: CANON_WP_SAYS_(algo_same{Swap, Here}((char*)array, 0, lo, elem_size)); */
        /*@ assert mid_same: CANON_WP_SAYS_(algo_same{Swap, Here}((char*)array, lo + 1, hi, elem_size)); */
        /*@ assert mid_next: CANON_WP_SAYS_(algo_same{Pre, Here}((char*)array, lo + 1, hi, elem_size)); */
        /*@ assert high_same: CANON_WP_SAYS_(algo_same{Swap, Here}((char*)array, hi + 1, len, elem_size)); */
        /*@ assert low_next: CANON_WP_SAYS_(algo_reversed{Pre, Here}((char*)array, 0, lo + 1, len, elem_size)); */
        /*@ assert high_next: CANON_WP_SAYS_(algo_reversed{Pre, Here}((char*)array, hi, len, len, elem_size)); */
        left  += elem_size;
        right -= elem_size;
        /*@ ghost lo++; */
        /*@ ghost hi--; */
    }
    /*@ assert met: hi <= lo; */
    /*@ assert middle: CANON_WP_SAYS_(lo == hi ==> algo_reversed{Pre, Here}((char*)array, lo, lo + 1, len, elem_size)); */
    /*@ assert upper: CANON_WP_SAYS_(algo_reversed{Pre, Here}((char*)array, lo, len, len, elem_size)); */
}

/* ============================================================================
 * algo_is_palindrome — element-wise palindrome check over a flat array
 * ========================================================================= */

/**
 * @brief Returns true if a flat array reads the same forwards and backwards
 *
 * Uses the same two-pointer traversal as algo_reverse but compares instead
 * of swapping. Short-circuits on the first mismatched pair — the comparator
 * is called at most ⌊n/2⌋ times and may be called fewer times.
 *
 * Empty input (len == 0) and single-element input (len == 1) return true —
 * vacuous palindrome: no pair exists that could fail the check.
 *
 * The array is never modified.
 *
 * @param array     Pointer to first element (borrowed, read-only)
 * @param len       Number of elements (0 and 1 are valid — returns true)
 * @param elem_size Size in bytes of each element (must be > 0)
 * @param cmp       Comparator returning 0 if elements are equal (borrowed)
 * @param ctx       Optional context passed through to cmp (borrowed, may be NULL)
 *
 * @pre array     != NULL, unless len == 0 — triggers require_msg
 * @pre elem_size > 0     — triggers require_msg
 * @pre cmp       != NULL — triggers require_msg
 *
 * @return true if all symmetric pairs compare equal, or len < 2
 *
 * Performance:
 * - Time:  O(n/2) comparisons in the worst case; O(1) on first mismatch
 * - Space: O(1) — no allocation
 */
/*@
    requires algo_span(array, len, elem_size);
    requires len == 0 || \valid_read((char*)array + (0 .. len * elem_size - 1));
    requires CANON_WP_CMP_IS_(cmp);
    assigns \nothing;
    ensures \result <==> \forall integer j; 0 <= j < len - 1 - j ==> algo_order(cmp, algo_at(array, j, elem_size), algo_at(array, len - 1 - j, elem_size), (char*)ctx) == 0;
 */
ALGO_REVERSE_LINKAGE bool algo_is_palindrome(
    borrowed(const void*)   array,
    usize                   len,
    usize                   elem_size,
    borrowed(algo_cmp_fn)   cmp,
    borrowed(void*)         ctx)
{
    require_msg((array != NULL) || (len == 0u), "algo_is_palindrome: array cannot be NULL");
    require_msg(elem_size > 0u,     "algo_is_palindrome: elem_size must be > 0");
    require_msg(cmp       != NULL, "algo_is_palindrome: cmp cannot be NULL");

    if (len < 2u) { return true; }

    usize left_idx  = 0;
    usize right_idx = len - 1u;

    /*@ loop invariant 0 <= left_idx < len && right_idx == len - 1 - left_idx;
        loop invariant \forall integer j; 0 <= j < left_idx ==> algo_order(cmp, algo_at(array, j, elem_size), algo_at(array, len - 1 - j, elem_size), (char*)ctx) == 0;
        loop assigns left_idx, right_idx;
        loop variant right_idx;
     */
    while (left_idx < right_idx) {
        const void* left  = ptr_elem_const(array, left_idx,  elem_size);
        const void* right = ptr_elem_const(array, right_idx, elem_size);
        /*@ calls algo_any_cmp; */
        if (cmp(left, right, ctx) != 0) {
            /*@ assert differs: 0 <= left_idx < len - 1 - left_idx && CANON_WP_SAYS_(algo_order(cmp, algo_at(array, left_idx, elem_size), algo_at(array, len - 1 - left_idx, elem_size), (char*)ctx) != 0); */
            return false;
        }
        ++left_idx;
        --right_idx;
    }

    return true;
}
