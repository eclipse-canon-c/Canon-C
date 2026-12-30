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

/* What the contracts of the sorts say, for WP; Frama-C alone reads it.
 *
 * An element's bytes are one value: algo_value is any function of them, and so
 * also the one that tells every two apart. A comparator's answer, algo_order,
 * is a function of two values, algo_rank: it reads algo_any_size bytes of each
 * element, and ctx, and nothing that a sort writes. If it puts one element
 * after another, it does not put the other after the one. compare.h asks that
 * and more of a comparator; no more is used here.
 *
 * algo_ordered: no element comes after the next, which is what algo_is_sorted
 * asks. algo_shuffled: each value is there as many times as before. algo_tally
 * counts a value in the first n elements, algo_count in a run of them. */
#if defined(__FRAMAC__)
/*@ axiomatic AlgoSorting {
      type algo_elem;
      logic algo_elem algo_value{L}(char* at, integer size) reads at[0 .. size - 1];
      axiom algo_value_reads{L1, L2}: \forall char* a, char* b, integer size;
        algo_copied{L1, L2}(a, b, size) ==> algo_value{L2}(b, size) == algo_value{L1}(a, size);
      axiom algo_any_size_some: algo_any_size > 0;
      logic integer algo_rank(algo_cmp_fn cmp, algo_elem a, algo_elem b, char* ctx);
      axiom algo_order_rank{L}: \forall algo_cmp_fn cmp, char* a, char* b, char* ctx;
        algo_order{L}(cmp, a, b, ctx) ==
        algo_rank(cmp, algo_value{L}(a, algo_any_size), algo_value{L}(b, algo_any_size), ctx);
      axiom algo_rank_turned: \forall algo_cmp_fn cmp, algo_elem a, algo_elem b, char* ctx;
        algo_rank(cmp, a, b, ctx) > 0 ==> algo_rank(cmp, b, a, ctx) <= 0;
    }
    // the value of the j-th element
    logic algo_elem algo_nth{L}(char* base, integer j, integer size) = algo_value{L}(algo_at(base, j, size), size);
    // 1 where an element has the value, 0 where it has not
    logic integer algo_one(algo_elem a, algo_elem v) = a == v ? 1 : 0;
    axiomatic AlgoCounting {
      // how many of the first n elements have the value
      logic integer algo_tally{L}(char* base, integer n, integer size, algo_elem v) reads base[0 .. n * size - 1];
      axiom algo_tally_none{L}: \forall char* base, integer size, algo_elem v; algo_tally{L}(base, 0, size, v) == 0;
      axiom algo_tally_next{L}: \forall char* base, integer n, size, algo_elem v; 0 <= n ==>
        algo_tally{L}(base, n + 1, size, v) == algo_tally{L}(base, n, size, v) + algo_one(algo_nth{L}(base, n, size), v);
    }
    // and of elements lo to hi - 1
    logic integer algo_count{L}(char* base, integer lo, integer hi, integer size, algo_elem v) =
      algo_tally{L}(base, hi, size, v) - algo_tally{L}(base, lo, size, v);
    // elements lo to hi - 1 have the values they had in the first state
    predicate algo_held{L1, L2}(char* base, integer lo, integer hi, integer size) =
      \forall integer j; lo <= j < hi ==> algo_nth{L2}(base, j, size) == algo_nth{L1}(base, j, size);
    // j is the index after i
    predicate algo_after(integer i, integer j) = j == i + 1;
    // they are in order: none comes after the next
    predicate algo_ordered{L}(algo_cmp_fn cmp, char* base, integer lo, integer hi, integer size, char* ctx) =
      \forall integer i, j; lo <= i && algo_after(i, j) && j < hi ==>
        algo_rank(cmp, algo_nth{L}(base, i, size), algo_nth{L}(base, j, size), ctx) <= 0;
    // they are those of the first state, each as many times, in any order
    predicate algo_shuffled{L1, L2}(char* base, integer lo, integer hi, integer size) =
      \forall algo_elem v; algo_count{L2}(base, lo, hi, size, v) == algo_count{L1}(base, lo, hi, size, v);
    // a count taken in four: the elements before j - 1, it, j, and those after j
    predicate algo_count_parts{L}(char* base, integer lo, integer j, integer hi, integer size, algo_elem v) =
      algo_count{L}(base, lo, hi, size, v) ==
      algo_count{L}(base, lo, j - 1, size, v) + algo_one(algo_nth{L}(base, j - 1, size), v) +
      algo_one(algo_nth{L}(base, j, size), v) + algo_count{L}(base, j + 1, hi, size, v);
    // element k of p, in the second state, is element x of q in the first
    predicate algo_put{L1, L2}(char* q, integer x, char* p, integer k, integer size) =
      \forall integer j; k <= j && j < k + 1 ==> algo_nth{L2}(p, j, size) == algo_nth{L1}(q, x, size);
    // element x of q does not come after element y of r
    predicate algo_leads{L}(algo_cmp_fn cmp, char* q, integer x, char* r, integer y, integer size, char* ctx) =
      \forall integer j; y <= j && j < y + 1 ==>
        algo_rank(cmp, algo_nth{L}(q, x, size), algo_nth{L}(r, j, size), ctx) <= 0;
    // where a has elements from lo to x - 1, and b one at y, before hi: the last of a's does not come after it
    predicate algo_meets{L1, L2}(algo_cmp_fn cmp, char* a, integer lo, integer x, char* b, integer y, integer hi, integer size, char* ctx) =
      \forall integer i, j; lo <= i && x <= i + 1 && i < x && y <= j && j < y + 1 && j < hi ==>
        algo_rank(cmp, algo_nth{L1}(a, i, size), algo_nth{L2}(b, j, size), ctx) <= 0;
    // bytes from to to - 1 are the same in both states, one by one: algo_unchanged says it of runs of them
    predicate algo_still{L1, L2}(char* base, integer from, integer to) =
      \forall integer k; from <= k < to ==> \at(base[k], L2) == \at(base[k], L1);
    // element i's bytes are among those of elements lo to hi - 1
    predicate algo_within(integer lo, integer i, integer hi, integer size) = lo * size <= i * size && i * size + size <= hi * size;
    // elements i to j - 1 are, all of them
    predicate algo_between(integer lo, integer i, integer j, integer hi, integer size) = lo * size <= i * size && j * size <= hi * size;
    // n bytes at b + y, in the second state, are those at a in the first, in runs of any size
    predicate algo_carried{L1, L2}(char* a, char* b, integer y, integer n) =
      \forall char* p, char* q, integer s, t, m;
        algo_place(p, a, s) && algo_place(q, b, t) && y <= t && t + m <= y + n && s == t - y ==> algo_copied{L1, L2}(p, q, m);
    // and so elements lo to hi - 1 of b, each from its bytes
    predicate algo_slots{L1, L2}(char* a, char* b, integer lo, integer hi, integer size) =
      \forall integer j; lo <= j < hi ==> algo_copied{L1, L2}(algo_at(a, j - lo, size), algo_at(b, j, size), size);
    // m steps of w on from lo, and where x is some number of them
    logic integer algo_from(integer lo, integer w, integer m) = lo + m * w;
    predicate algo_step(integer lo, integer w, integer x) = \exists integer m; 0 <= m && x == algo_from(lo, w, m);
    // a count taken in three, at m and at n
    predicate algo_count_split{L}(char* base, integer lo, integer m, integer n, integer hi, integer size) =
      \forall algo_elem v; algo_count{L}(base, lo, hi, size, v) ==
        algo_count{L}(base, lo, m, size, v) + algo_count{L}(base, m, n, size, v) + algo_count{L}(base, n, hi, size, v);
    // the runs of w elements, counted from the one at `from`, that start before end are each in order; none goes past hi
    predicate algo_runs{L}(algo_cmp_fn cmp, char* base, integer from, integer w, integer end, integer hi, integer size, char* ctx) =
      \forall integer x, y; algo_step(from, w, x) && x < end && y <= x + w && y <= hi ==>
        algo_ordered{L}(cmp, base, x, y, size, ctx);
    // elements lo to hi - 1 of b, in the second state, are the first of a in the first
    predicate algo_brought{L1, L2}(char* a, char* b, integer lo, integer hi, integer size) =
      \forall integer j; lo <= j < hi ==> algo_nth{L2}(b, j, size) == algo_nth{L1}(a, j - lo, size);
 */
#endif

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
    ensures to_a: algo_copied{Pre, Post}((char*)b, (char*)a, elem_size);
    ensures to_b: algo_copied{Pre, Post}((char*)a, (char*)b, elem_size);
 */
static inline void algo_sort_swap_(void* a, void* b, usize elem_size) {
    u8*   x    = (u8*)a;
    u8*   y    = (u8*)b;
    usize done = 0;

    /*@ loop invariant 0 <= done <= elem_size;
        loop invariant went_x: algo_copied{Pre, Here}((char*)b, (char*)a, done);
        loop invariant went_y: algo_copied{Pre, Here}((char*)a, (char*)b, done);
        loop invariant x_rest: algo_unchanged{Pre, Here}((char*)a, done, elem_size);
        loop invariant y_rest: algo_unchanged{Pre, Here}((char*)b, done, elem_size);
        loop assigns done, ((char*)a)[0 .. elem_size - 1], ((char*)b)[0 .. elem_size - 1];
        loop variant elem_size - done;
     */
    while (done < elem_size) {
        usize rest  = elem_size - done;
        usize piece = (rest < CANON_MEM_SWAP_MAX) ? rest : CANON_MEM_SWAP_MAX;
        /*@ assert real: x + done != \null && y + done != \null; */
        /*@ assert places: CANON_WP_SAYS_(algo_place((char*)(x + done), (char*)a, done) && algo_place((char*)(y + done), (char*)b, done)); */
        /*@ assert x_was: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)(x + done), (char*)(x + done), piece)); */
        /*@ assert y_was: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)(y + done), (char*)(y + done), piece)); */
        /*@ ghost Piece: ; */
        mem_swap(&x[done], &y[done], piece);
        /*@ assert x_ahead: CANON_WP_SAYS_(\forall integer at, n; done + piece <= at && at + n <= elem_size ==> algo_copied{Piece, Here}((char*)a + at, (char*)a + at, n)); */
        /*@ assert x_kept: CANON_WP_SAYS_(algo_unchanged{Piece, Here}((char*)a, done + piece, elem_size)); */
        /*@ assert y_ahead: CANON_WP_SAYS_(\forall integer at, n; done + piece <= at && at + n <= elem_size ==> algo_copied{Piece, Here}((char*)b + at, (char*)b + at, n)); */
        /*@ assert y_kept: CANON_WP_SAYS_(algo_unchanged{Piece, Here}((char*)b, done + piece, elem_size)); */
        /*@ assert x_got: CANON_WP_SAYS_(algo_copied{Piece, Here}((char*)(y + done), (char*)(x + done), piece)); */
        /*@ assert y_got: CANON_WP_SAYS_(algo_copied{Piece, Here}((char*)(x + done), (char*)(y + done), piece)); */
        /*@ assert x_new: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)(y + done), (char*)(x + done), piece)); */
        /*@ assert y_new: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)(x + done), (char*)(y + done), piece)); */
        /*@ assert x_old: CANON_WP_SAYS_(algo_copied{Piece, Here}((char*)a, (char*)a, done)); */
        /*@ assert y_old: CANON_WP_SAYS_(algo_copied{Piece, Here}((char*)b, (char*)b, done)); */
        /*@ assert x_done: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)b, (char*)a, done)); */
        /*@ assert y_done: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)a, (char*)b, done)); */
        /*@ assert x_now: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)b, (char*)a, done + piece)); */
        /*@ assert y_now: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)a, (char*)b, done + piece)); */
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
    requires CANON_WP_CMP_IS_(cmp) && CANON_WP_SAYS_(elem_size == algo_any_size);
    assigns ((char*)base)[left * elem_size .. right * elem_size - 1];
    ensures ordered: algo_ordered{Post}(cmp, (char*)base, left, right, elem_size, (char*)ctx);
    ensures shuffled: algo_shuffled{Pre, Post}((char*)base, left, right, elem_size);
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
        loop invariant ordered: algo_ordered{Here}(cmp, (char*)base, left, i, elem_size, (char*)ctx);
        loop invariant shuffled: algo_shuffled{Pre, Here}((char*)base, left, right, elem_size);
        loop assigns i, ((char*)base)[left * elem_size .. right * elem_size - 1];
        loop variant right - i;
     */
    for (usize i = left + 1u; i < right; i++) {
        /*@ loop invariant left <= j <= i;
            loop invariant before: algo_ordered{Here}(cmp, (char*)base, left, j, elem_size, (char*)ctx);
            loop invariant after: algo_ordered{Here}(cmp, (char*)base, j, i + 1, elem_size, (char*)ctx);
            loop invariant around: \forall integer x, y; left <= x && algo_after(x, j) && algo_after(j, y) && y <= i ==>
              algo_rank(cmp, algo_nth{Here}((char*)base, x, elem_size), algo_nth{Here}((char*)base, y, elem_size), (char*)ctx) <= 0;
            loop invariant shuffled: algo_shuffled{Pre, Here}((char*)base, left, right, elem_size);
            loop assigns j, ((char*)base)[left * elem_size .. right * elem_size - 1];
            loop variant j;
         */
        for (usize j = i; j > left; j--) {
            void* a = ptr_elem(base, j - 1u, elem_size);
            void* b = ptr_elem(base, j,     elem_size);
            /*@ assert first: 0 <= left * elem_size <= (j - 1) * elem_size; */
            /*@ assert next: (j - 1) * elem_size + elem_size == j * elem_size; */
            /*@ assert last: j * elem_size + elem_size <= right * elem_size; */
            /*@ ghost Turn: ; */
            /*@ calls algo_any_cmp; */
            if (cmp(a, b, ctx) <= 0) { break; }
            /*@ assert after_it: CANON_WP_SAYS_(algo_rank(cmp, algo_nth{Here}((char*)base, j - 1, elem_size), algo_nth{Here}((char*)base, j, elem_size), (char*)ctx) > 0); */
            algo_sort_swap_(a, b, elem_size);
            /*@ assert named: (char*)a == (char*)base + (j - 1) * elem_size && (char*)b == (char*)base + j * elem_size; */
            /*@ assert first_got: CANON_WP_SAYS_(algo_copied{Turn, Here}((char*)b, (char*)a, elem_size)); */
            /*@ assert second_got: CANON_WP_SAYS_(algo_copied{Turn, Here}((char*)a, (char*)b, elem_size)); */
            /*@ assert first_has: CANON_WP_SAYS_(algo_value{Here}((char*)a, elem_size) == algo_value{Turn}((char*)b, elem_size)); */
            /*@ assert second_has: CANON_WP_SAYS_(algo_value{Here}((char*)b, elem_size) == algo_value{Turn}((char*)a, elem_size)); */
            /*@ assert first_new: CANON_WP_SAYS_(algo_nth{Here}((char*)base, j - 1, elem_size) == algo_nth{Turn}((char*)base, j, elem_size)); */
            /*@ assert second_new: CANON_WP_SAYS_(algo_nth{Here}((char*)base, j, elem_size) == algo_nth{Turn}((char*)base, j - 1, elem_size)); */
            /*@ assert below: CANON_WP_SAYS_(algo_unchanged{Turn, Here}((char*)base, left * elem_size, (j - 1) * elem_size)); */
            /*@ assert above: CANON_WP_SAYS_(algo_unchanged{Turn, Here}((char*)base, (j + 1) * elem_size, right * elem_size)); */
            /*@ assert below_held: CANON_WP_SAYS_(algo_held{Turn, Here}((char*)base, left, j - 1, elem_size)); */
            /*@ assert above_held: CANON_WP_SAYS_(algo_held{Turn, Here}((char*)base, j + 1, right, elem_size)); */
            /*@ assert parts: CANON_WP_SAYS_(\forall algo_elem v; algo_count_parts{Turn}((char*)base, left, j, right, elem_size, v) && algo_count_parts{Here}((char*)base, left, j, right, elem_size, v)); */
            /*@ assert counted: CANON_WP_SAYS_(algo_shuffled{Turn, Here}((char*)base, left, right, elem_size)); */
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
    requires CANON_WP_CMP_IS_(cmp) && CANON_WP_SAYS_(elem_size == algo_any_size);
    requires left <= mid <= right;
    requires runs: CANON_WP_SAYS_(algo_ordered{Here}(cmp, (char*)base, left, mid, elem_size, (char*)ctx) && algo_ordered{Here}(cmp, (char*)base, mid, right, elem_size, (char*)ctx));
    requires \valid((char*)temp + (0 .. (right - left) * elem_size - 1));
    requires \separated((char*)temp + (0 .. (right - left) * elem_size - 1), (char*)base + (left * elem_size .. right * elem_size - 1));
    assigns ((char*)temp)[0 .. (right - left) * elem_size - 1], ((char*)base)[left * elem_size .. right * elem_size - 1];
    ensures ordered: algo_ordered{Post}(cmp, (char*)base, left, right, elem_size, (char*)ctx);
    ensures shuffled: algo_shuffled{Pre, Post}((char*)base, left, right, elem_size);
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
        loop invariant held: algo_held{Pre, Here}((char*)base, left, right, elem_size);
        loop invariant ordered: algo_ordered{Here}(cmp, (char*)temp, 0, k, elem_size, (char*)ctx);
        loop invariant to_left: algo_meets{Here, Pre}(cmp, (char*)temp, 0, k, (char*)base, i, mid, elem_size, (char*)ctx);
        loop invariant to_right: algo_meets{Here, Pre}(cmp, (char*)temp, 0, k, (char*)base, j, right, elem_size, (char*)ctx);
        loop invariant counted: \forall algo_elem v; algo_count{Here}((char*)temp, 0, k, elem_size, v) == algo_count{Pre}((char*)base, left, i, elem_size, v) + algo_count{Pre}((char*)base, mid, j, elem_size, v);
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
            /*@ assert le_now: CANON_WP_SAYS_(algo_rank(cmp, algo_nth{Here}((char*)base, i, elem_size), algo_nth{Here}((char*)base, j, elem_size), (char*)ctx) <= 0); */
            /*@ assert le_first: CANON_WP_SAYS_(algo_rank(cmp, algo_nth{Pre}((char*)base, i, elem_size), algo_nth{Pre}((char*)base, j, elem_size), (char*)ctx) <= 0); */
            /*@ assert le_leads: CANON_WP_SAYS_(algo_leads{Pre}(cmp, (char*)base, i, (char*)base, j, elem_size, (char*)ctx)); */
            /*@ assert l_off: CANON_WP_SAYS_(\forall integer x; left * elem_size <= x < right * elem_size ==> \separated((char*)base + x, (char*)temp + k * elem_size + (0 .. elem_size - 1))); */
            /*@ ghost Left: ; */
            mem_copy(ptr_elem(temp, k, elem_size), le, elem_size);
            /*@ assert l_copied: CANON_WP_SAYS_(algo_copied{Left, Here}((char*)base + i * elem_size, (char*)temp + k * elem_size, elem_size)); */
            /*@ assert l_value: CANON_WP_SAYS_(algo_nth{Here}((char*)temp, k, elem_size) == algo_nth{Left}((char*)base, i, elem_size)); */
            /*@ assert l_was: CANON_WP_SAYS_(algo_nth{Left}((char*)base, i, elem_size) == algo_nth{Pre}((char*)base, i, elem_size)); */
            /*@ assert l_put: CANON_WP_SAYS_(algo_put{Pre, Here}((char*)base, i, (char*)temp, k, elem_size)); */
            /*@ assert l_low: CANON_WP_SAYS_(algo_unchanged{Left, Here}((char*)temp, 0 * elem_size, k * elem_size)); */
            /*@ assert l_held: CANON_WP_SAYS_(algo_held{Left, Here}((char*)temp, 0, k, elem_size)); */
            /*@ assert l_ordered: CANON_WP_SAYS_(algo_ordered{Here}(cmp, (char*)temp, 0, k + 1, elem_size, (char*)ctx)); */
            /*@ assert l_own: CANON_WP_SAYS_(algo_meets{Here, Pre}(cmp, (char*)temp, 0, k + 1, (char*)base, i + 1, mid, elem_size, (char*)ctx)); */
            /*@ assert l_other: CANON_WP_SAYS_(algo_meets{Here, Pre}(cmp, (char*)temp, 0, k + 1, (char*)base, j, right, elem_size, (char*)ctx)); */
            /*@ assert l_still: CANON_WP_SAYS_(algo_still{Left, Here}((char*)base, left * elem_size, right * elem_size)); */
            /*@ assert l_base: CANON_WP_SAYS_(algo_unchanged{Left, Here}((char*)base, left * elem_size, right * elem_size)); */
            /*@ assert l_same: CANON_WP_SAYS_(algo_held{Left, Here}((char*)base, left, right, elem_size)); */
            /*@ assert l_sum: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Here}((char*)temp, 0, k + 1, elem_size, v) == algo_count{Left}((char*)temp, 0, k, elem_size, v) + algo_one(algo_nth{Here}((char*)temp, k, elem_size), v)); */
            /*@ assert l_more: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Pre}((char*)base, left, i + 1, elem_size, v) == algo_count{Pre}((char*)base, left, i, elem_size, v) + algo_one(algo_nth{Pre}((char*)base, i, elem_size), v)); */
            /*@ assert l_counted: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Here}((char*)temp, 0, k + 1, elem_size, v) == algo_count{Pre}((char*)base, left, i + 1, elem_size, v) + algo_count{Pre}((char*)base, mid, j, elem_size, v)); */
            /*@ assert l_steps: CANON_WP_SAYS_((usize)(i + 1) == i + 1 && (usize)(k + 1) == k + 1); */
            i++;
        } else {
            /*@ assert re_now: CANON_WP_SAYS_(algo_rank(cmp, algo_nth{Here}((char*)base, i, elem_size), algo_nth{Here}((char*)base, j, elem_size), (char*)ctx) > 0); */
            /*@ assert re_turned: CANON_WP_SAYS_(algo_rank(cmp, algo_nth{Here}((char*)base, j, elem_size), algo_nth{Here}((char*)base, i, elem_size), (char*)ctx) <= 0); */
            /*@ assert re_first: CANON_WP_SAYS_(algo_rank(cmp, algo_nth{Pre}((char*)base, j, elem_size), algo_nth{Pre}((char*)base, i, elem_size), (char*)ctx) <= 0); */
            /*@ assert re_leads: CANON_WP_SAYS_(algo_leads{Pre}(cmp, (char*)base, j, (char*)base, i, elem_size, (char*)ctx)); */
            /*@ assert r_off: CANON_WP_SAYS_(\forall integer x; left * elem_size <= x < right * elem_size ==> \separated((char*)base + x, (char*)temp + k * elem_size + (0 .. elem_size - 1))); */
            /*@ ghost Right: ; */
            mem_copy(ptr_elem(temp, k, elem_size), re, elem_size);
            /*@ assert r_copied: CANON_WP_SAYS_(algo_copied{Right, Here}((char*)base + j * elem_size, (char*)temp + k * elem_size, elem_size)); */
            /*@ assert r_value: CANON_WP_SAYS_(algo_nth{Here}((char*)temp, k, elem_size) == algo_nth{Right}((char*)base, j, elem_size)); */
            /*@ assert r_was: CANON_WP_SAYS_(algo_nth{Right}((char*)base, j, elem_size) == algo_nth{Pre}((char*)base, j, elem_size)); */
            /*@ assert r_put: CANON_WP_SAYS_(algo_put{Pre, Here}((char*)base, j, (char*)temp, k, elem_size)); */
            /*@ assert r_low: CANON_WP_SAYS_(algo_unchanged{Right, Here}((char*)temp, 0 * elem_size, k * elem_size)); */
            /*@ assert r_held: CANON_WP_SAYS_(algo_held{Right, Here}((char*)temp, 0, k, elem_size)); */
            /*@ assert r_ordered: CANON_WP_SAYS_(algo_ordered{Here}(cmp, (char*)temp, 0, k + 1, elem_size, (char*)ctx)); */
            /*@ assert r_own: CANON_WP_SAYS_(algo_meets{Here, Pre}(cmp, (char*)temp, 0, k + 1, (char*)base, j + 1, right, elem_size, (char*)ctx)); */
            /*@ assert r_other: CANON_WP_SAYS_(algo_meets{Here, Pre}(cmp, (char*)temp, 0, k + 1, (char*)base, i, mid, elem_size, (char*)ctx)); */
            /*@ assert r_still: CANON_WP_SAYS_(algo_still{Right, Here}((char*)base, left * elem_size, right * elem_size)); */
            /*@ assert r_base: CANON_WP_SAYS_(algo_unchanged{Right, Here}((char*)base, left * elem_size, right * elem_size)); */
            /*@ assert r_same: CANON_WP_SAYS_(algo_held{Right, Here}((char*)base, left, right, elem_size)); */
            /*@ assert r_sum: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Here}((char*)temp, 0, k + 1, elem_size, v) == algo_count{Right}((char*)temp, 0, k, elem_size, v) + algo_one(algo_nth{Here}((char*)temp, k, elem_size), v)); */
            /*@ assert r_more: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Pre}((char*)base, mid, j + 1, elem_size, v) == algo_count{Pre}((char*)base, mid, j, elem_size, v) + algo_one(algo_nth{Pre}((char*)base, j, elem_size), v)); */
            /*@ assert r_counted: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Here}((char*)temp, 0, k + 1, elem_size, v) == algo_count{Pre}((char*)base, left, i, elem_size, v) + algo_count{Pre}((char*)base, mid, j + 1, elem_size, v)); */
            /*@ assert r_steps: CANON_WP_SAYS_((usize)(j + 1) == j + 1 && (usize)(k + 1) == k + 1); */
            j++;
        }
        k++;
    }
    /*@ loop invariant left <= i <= mid && mid <= j <= right;
        loop invariant k == (i - left) + (j - mid);
        loop invariant one_left: i < mid ==> right <= j;
        loop invariant held: algo_held{Pre, Here}((char*)base, left, right, elem_size);
        loop invariant ordered: algo_ordered{Here}(cmp, (char*)temp, 0, k, elem_size, (char*)ctx);
        loop invariant to_left: algo_meets{Here, Pre}(cmp, (char*)temp, 0, k, (char*)base, i, mid, elem_size, (char*)ctx);
        loop invariant to_right: algo_meets{Here, Pre}(cmp, (char*)temp, 0, k, (char*)base, j, right, elem_size, (char*)ctx);
        loop invariant counted: \forall algo_elem v; algo_count{Here}((char*)temp, 0, k, elem_size, v) == algo_count{Pre}((char*)base, left, i, elem_size, v) + algo_count{Pre}((char*)base, mid, j, elem_size, v);
        loop assigns i, k, ((char*)temp)[0 .. (right - left) * elem_size - 1];
        loop variant mid - i;
     */
    while (i < mid) {
        /*@ assert left_in: CANON_WP_SAYS_(algo_within(left, i, right, elem_size) && algo_within(0, k, right - left, elem_size)); */
        /*@ assert left_rest: left * elem_size <= i * elem_size && i * elem_size + elem_size <= right * elem_size; */
        /*@ assert temp_left: 0 <= k * elem_size && k * elem_size + elem_size <= (right - left) * elem_size; */
        /*@ assert m_off: CANON_WP_SAYS_(\forall integer x; left * elem_size <= x < right * elem_size ==> \separated((char*)base + x, (char*)temp + k * elem_size + (0 .. elem_size - 1))); */
        /*@ ghost Rest_left: ; */
        mem_copy(ptr_elem(temp, k, elem_size),
                 ptr_elem_const(base, i, elem_size), elem_size);
        /*@ assert m_copied: CANON_WP_SAYS_(algo_copied{Rest_left, Here}((char*)base + i * elem_size, (char*)temp + k * elem_size, elem_size)); */
        /*@ assert m_value: CANON_WP_SAYS_(algo_nth{Here}((char*)temp, k, elem_size) == algo_nth{Rest_left}((char*)base, i, elem_size)); */
        /*@ assert m_was: CANON_WP_SAYS_(algo_nth{Rest_left}((char*)base, i, elem_size) == algo_nth{Pre}((char*)base, i, elem_size)); */
        /*@ assert m_put: CANON_WP_SAYS_(algo_put{Pre, Here}((char*)base, i, (char*)temp, k, elem_size)); */
        /*@ assert m_low: CANON_WP_SAYS_(algo_unchanged{Rest_left, Here}((char*)temp, 0 * elem_size, k * elem_size)); */
        /*@ assert m_held: CANON_WP_SAYS_(algo_held{Rest_left, Here}((char*)temp, 0, k, elem_size)); */
        /*@ assert m_ordered: CANON_WP_SAYS_(algo_ordered{Here}(cmp, (char*)temp, 0, k + 1, elem_size, (char*)ctx)); */
        /*@ assert m_own: CANON_WP_SAYS_(algo_meets{Here, Pre}(cmp, (char*)temp, 0, k + 1, (char*)base, i + 1, mid, elem_size, (char*)ctx)); */
        /*@ assert m_other: CANON_WP_SAYS_(algo_meets{Here, Pre}(cmp, (char*)temp, 0, k + 1, (char*)base, j, right, elem_size, (char*)ctx)); */
        /*@ assert m_still: CANON_WP_SAYS_(algo_still{Rest_left, Here}((char*)base, left * elem_size, right * elem_size)); */
        /*@ assert m_base: CANON_WP_SAYS_(algo_unchanged{Rest_left, Here}((char*)base, left * elem_size, right * elem_size)); */
        /*@ assert m_same: CANON_WP_SAYS_(algo_held{Rest_left, Here}((char*)base, left, right, elem_size)); */
        /*@ assert m_sum: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Here}((char*)temp, 0, k + 1, elem_size, v) == algo_count{Rest_left}((char*)temp, 0, k, elem_size, v) + algo_one(algo_nth{Here}((char*)temp, k, elem_size), v)); */
        /*@ assert m_more: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Pre}((char*)base, left, i + 1, elem_size, v) == algo_count{Pre}((char*)base, left, i, elem_size, v) + algo_one(algo_nth{Pre}((char*)base, i, elem_size), v)); */
        /*@ assert m_counted: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Here}((char*)temp, 0, k + 1, elem_size, v) == algo_count{Pre}((char*)base, left, i + 1, elem_size, v) + algo_count{Pre}((char*)base, mid, j, elem_size, v)); */
        /*@ assert m_steps: CANON_WP_SAYS_((usize)(i + 1) == i + 1 && (usize)(k + 1) == k + 1); */
        i++; k++;
    }
    /*@ loop invariant i == mid && mid <= j <= right;
        loop invariant k == (i - left) + (j - mid);
        loop invariant held: algo_held{Pre, Here}((char*)base, left, right, elem_size);
        loop invariant ordered: algo_ordered{Here}(cmp, (char*)temp, 0, k, elem_size, (char*)ctx);
        loop invariant to_left: algo_meets{Here, Pre}(cmp, (char*)temp, 0, k, (char*)base, i, mid, elem_size, (char*)ctx);
        loop invariant to_right: algo_meets{Here, Pre}(cmp, (char*)temp, 0, k, (char*)base, j, right, elem_size, (char*)ctx);
        loop invariant counted: \forall algo_elem v; algo_count{Here}((char*)temp, 0, k, elem_size, v) == algo_count{Pre}((char*)base, left, i, elem_size, v) + algo_count{Pre}((char*)base, mid, j, elem_size, v);
        loop assigns j, k, ((char*)temp)[0 .. (right - left) * elem_size - 1];
        loop variant right - j;
     */
    while (j < right) {
        /*@ assert right_in: CANON_WP_SAYS_(algo_within(left, j, right, elem_size) && algo_within(0, k, right - left, elem_size)); */
        /*@ assert right_rest: left * elem_size <= j * elem_size && j * elem_size + elem_size <= right * elem_size; */
        /*@ assert temp_right: 0 <= k * elem_size && k * elem_size + elem_size <= (right - left) * elem_size; */
        /*@ assert n_off: CANON_WP_SAYS_(\forall integer x; left * elem_size <= x < right * elem_size ==> \separated((char*)base + x, (char*)temp + k * elem_size + (0 .. elem_size - 1))); */
        /*@ ghost Rest_right: ; */
        mem_copy(ptr_elem(temp, k, elem_size),
                 ptr_elem_const(base, j, elem_size), elem_size);
        /*@ assert n_copied: CANON_WP_SAYS_(algo_copied{Rest_right, Here}((char*)base + j * elem_size, (char*)temp + k * elem_size, elem_size)); */
        /*@ assert n_value: CANON_WP_SAYS_(algo_nth{Here}((char*)temp, k, elem_size) == algo_nth{Rest_right}((char*)base, j, elem_size)); */
        /*@ assert n_was: CANON_WP_SAYS_(algo_nth{Rest_right}((char*)base, j, elem_size) == algo_nth{Pre}((char*)base, j, elem_size)); */
        /*@ assert n_put: CANON_WP_SAYS_(algo_put{Pre, Here}((char*)base, j, (char*)temp, k, elem_size)); */
        /*@ assert n_low: CANON_WP_SAYS_(algo_unchanged{Rest_right, Here}((char*)temp, 0 * elem_size, k * elem_size)); */
        /*@ assert n_held: CANON_WP_SAYS_(algo_held{Rest_right, Here}((char*)temp, 0, k, elem_size)); */
        /*@ assert n_ordered: CANON_WP_SAYS_(algo_ordered{Here}(cmp, (char*)temp, 0, k + 1, elem_size, (char*)ctx)); */
        /*@ assert n_own: CANON_WP_SAYS_(algo_meets{Here, Pre}(cmp, (char*)temp, 0, k + 1, (char*)base, j + 1, right, elem_size, (char*)ctx)); */
        /*@ assert n_other: CANON_WP_SAYS_(algo_meets{Here, Pre}(cmp, (char*)temp, 0, k + 1, (char*)base, i, mid, elem_size, (char*)ctx)); */
        /*@ assert n_still: CANON_WP_SAYS_(algo_still{Rest_right, Here}((char*)base, left * elem_size, right * elem_size)); */
        /*@ assert n_base: CANON_WP_SAYS_(algo_unchanged{Rest_right, Here}((char*)base, left * elem_size, right * elem_size)); */
        /*@ assert n_same: CANON_WP_SAYS_(algo_held{Rest_right, Here}((char*)base, left, right, elem_size)); */
        /*@ assert n_sum: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Here}((char*)temp, 0, k + 1, elem_size, v) == algo_count{Rest_right}((char*)temp, 0, k, elem_size, v) + algo_one(algo_nth{Here}((char*)temp, k, elem_size), v)); */
        /*@ assert n_more: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Pre}((char*)base, mid, j + 1, elem_size, v) == algo_count{Pre}((char*)base, mid, j, elem_size, v) + algo_one(algo_nth{Pre}((char*)base, j, elem_size), v)); */
        /*@ assert n_counted: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Here}((char*)temp, 0, k + 1, elem_size, v) == algo_count{Pre}((char*)base, left, i, elem_size, v) + algo_count{Pre}((char*)base, mid, j + 1, elem_size, v)); */
        /*@ assert n_steps: CANON_WP_SAYS_((usize)(j + 1) == j + 1 && (usize)(k + 1) == k + 1); */
        j++; k++;
    }

    /*@ assert whole: left * elem_size + (right - left) * elem_size == right * elem_size; */
    /*@ assert all: CANON_WP_SAYS_(k == right - left && algo_ordered{Here}(cmp, (char*)temp, 0, right - left, elem_size, (char*)ctx)); */
    /*@ assert all_counted: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Here}((char*)temp, 0, right - left, elem_size, v) == algo_count{Pre}((char*)base, left, right, elem_size, v)); */
    /*@ assert parts: CANON_WP_SAYS_(0 <= left * elem_size && 0 <= (right - left) * elem_size); */
    /*@ assert bytes: CANON_WP_SAYS_((usize)((right - left) * elem_size) == (right - left) * elem_size); */
    /*@ assert place: CANON_WP_SAYS_(algo_place((char*)base + left * elem_size, (char*)base, left * elem_size)); */
    /*@ ghost Back: ; */
    mem_copy(ptr_elem(base, left, elem_size), temp, (right - left) * elem_size);
    /*@ assert back: CANON_WP_SAYS_(algo_copied{Back, Here}((char*)temp, (char*)base + left * elem_size, (right - left) * elem_size)); */
    /*@ assert carried: CANON_WP_SAYS_(algo_carried{Back, Here}((char*)temp, (char*)base, left * elem_size, (right - left) * elem_size)); */
    /*@ assert slots: CANON_WP_SAYS_(algo_slots{Back, Here}((char*)temp, (char*)base, left, right, elem_size)); */
    /*@ assert brought: CANON_WP_SAYS_(algo_brought{Back, Here}((char*)temp, (char*)base, left, right, elem_size)); */
    /*@ assert recounted: CANON_WP_SAYS_(\forall algo_elem v; algo_count{Here}((char*)base, left, right, elem_size, v) == algo_count{Back}((char*)temp, 0, right - left, elem_size, v)); */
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
    requires CANON_WP_CMP_IS_(cmp) && CANON_WP_SAYS_(elem_size == algo_any_size);
    requires \valid((char*)temp + (0 .. (right - left) * elem_size - 1));
    requires \separated((char*)temp + (0 .. (right - left) * elem_size - 1), (char*)base + (left * elem_size .. right * elem_size - 1));
    assigns ((char*)temp)[0 .. (right - left) * elem_size - 1], ((char*)base)[left * elem_size .. right * elem_size - 1];
    ensures ordered: algo_ordered{Post}(cmp, (char*)base, left, right, elem_size, (char*)ctx);
    ensures shuffled: algo_shuffled{Pre, Post}((char*)base, left, right, elem_size);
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
        loop invariant whole_runs: algo_step(left, 8, start);
        loop invariant sorted_runs: algo_runs{Here}(cmp, (char*)base, left, 8, start, right, elem_size, (char*)ctx);
        loop invariant shuffled: algo_shuffled{Pre, Here}((char*)base, left, right, elem_size);
        loop assigns start, ((char*)base)[left * elem_size .. right * elem_size - 1];
        loop variant right - start;
     */
    while ((right - start) > 8u) {
        /*@ ghost usize next = start + 8u; */
        /*@ assert run_fits: start < next < right; */
        /*@ assert run_in: CANON_WP_SAYS_(algo_between(left, start, next, right, elem_size)); */
        /*@ assert run: left * elem_size <= start * elem_size && next * elem_size <= right * elem_size; */
        /*@ ghost Run: ; */
        algo_insertion_sort_range_(base, start, start + 8u, elem_size, cmp, ctx);
        /*@ assert run_low: CANON_WP_SAYS_(algo_unchanged{Run, Here}((char*)base, left * elem_size, start * elem_size)); */
        /*@ assert run_high: CANON_WP_SAYS_(algo_unchanged{Run, Here}((char*)base, next * elem_size, right * elem_size)); */
        /*@ assert run_low_held: CANON_WP_SAYS_(algo_held{Run, Here}((char*)base, left, start, elem_size)); */
        /*@ assert run_high_held: CANON_WP_SAYS_(algo_held{Run, Here}((char*)base, next, right, elem_size)); */
        /*@ assert run_split: CANON_WP_SAYS_(algo_count_split{Run}((char*)base, left, start, next, right, elem_size) && algo_count_split{Here}((char*)base, left, start, next, right, elem_size)); */
        /*@ assert run_shuffled: CANON_WP_SAYS_(algo_shuffled{Run, Here}((char*)base, left, right, elem_size)); */
        /*@ assert run_next: CANON_WP_SAYS_(algo_step(left, 8, next)); */
        /*@ assert run_sorted: CANON_WP_SAYS_(algo_runs{Here}(cmp, (char*)base, left, 8, next, right, elem_size, (char*)ctx)); */
        start += 8u;
    }
    /*@ assert last_in: CANON_WP_SAYS_(algo_between(left, start, right, right, elem_size)); */
    /*@ assert last_run: left * elem_size <= start * elem_size; */
    /*@ ghost Last: ; */
    algo_insertion_sort_range_(base, start, right, elem_size, cmp, ctx);
    /*@ assert last_low: CANON_WP_SAYS_(algo_unchanged{Last, Here}((char*)base, left * elem_size, start * elem_size)); */
    /*@ assert last_low_held: CANON_WP_SAYS_(algo_held{Last, Here}((char*)base, left, start, elem_size)); */
    /*@ assert last_high_held: CANON_WP_SAYS_(algo_held{Last, Here}((char*)base, right, right, elem_size)); */
    /*@ assert last_split: CANON_WP_SAYS_(algo_count_split{Last}((char*)base, left, start, right, right, elem_size) && algo_count_split{Here}((char*)base, left, start, right, right, elem_size)); */
    /*@ assert last_shuffled: CANON_WP_SAYS_(algo_shuffled{Last, Here}((char*)base, left, right, elem_size)); */
    /*@ assert last_sorted: CANON_WP_SAYS_(algo_runs{Here}(cmp, (char*)base, left, 8, right, right, elem_size, (char*)ctx)); */

    /* Adjacent runs of `width` elements merged in pairs, the width doubling
       each pass. No sum below overflows: each stays below right. */
    /*@ loop invariant 8 <= width && (width == 8 || width <= n);
        loop invariant sorted_runs: algo_runs{Here}(cmp, (char*)base, left, width, right, right, elem_size, (char*)ctx);
        loop invariant shuffled: algo_shuffled{Pre, Here}((char*)base, left, right, elem_size);
        loop assigns width, ((char*)temp)[0 .. (right - left) * elem_size - 1], ((char*)base)[left * elem_size .. right * elem_size - 1];
        loop variant n - width;
     */
    while (width < n) {
        usize lo = left;
        /*@ loop invariant left <= lo <= right;
            loop invariant whole_runs: lo == right || algo_step(left, 2 * width, lo);
            loop invariant merged: algo_runs{Here}(cmp, (char*)base, left, 2 * width, lo, right, elem_size, (char*)ctx);
            loop invariant rest: algo_runs{Here}(cmp, (char*)base, lo, width, right, right, elem_size, (char*)ctx);
            loop invariant shuffled: algo_shuffled{Pre, Here}((char*)base, left, right, elem_size);
            loop assigns lo, ((char*)temp)[0 .. (right - left) * elem_size - 1], ((char*)base)[left * elem_size .. right * elem_size - 1];
            loop variant right - lo;
         */
        while ((right - lo) > width) {
            usize mid = lo + width;
            usize hi  = ((right - mid) > width) ? (mid + width) : right;
            /*@ assert pair_fits: lo < mid < hi <= right; */
            /*@ assert pair_in: CANON_WP_SAYS_(algo_between(left, lo, hi, right, elem_size)); */
            /*@ assert pair: left * elem_size <= lo * elem_size && hi * elem_size <= right * elem_size; */
            /*@ assert room_in: CANON_WP_SAYS_(algo_between(0, hi - lo, hi - lo, right - left, elem_size)); */
            /*@ assert room: 0 <= (hi - lo) * elem_size <= (right - left) * elem_size; */
            /*@ assert starts: CANON_WP_SAYS_(algo_step(lo, width, lo) && algo_step(lo, width, mid)); */
            /*@ assert next_start: CANON_WP_SAYS_(algo_step(lo, width, mid + width)); */
            /*@ assert its_end: CANON_WP_SAYS_(hi == right || hi == mid + width); */
            /*@ assert a_start: CANON_WP_SAYS_(hi == right || algo_step(lo, width, hi)); */
            /*@ assert first_run: CANON_WP_SAYS_(algo_ordered{Here}(cmp, (char*)base, lo, mid, elem_size, (char*)ctx)); */
            /*@ assert second_run: CANON_WP_SAYS_(algo_ordered{Here}(cmp, (char*)base, mid, hi, elem_size, (char*)ctx)); */
            /*@ assert pair_off_temp: CANON_WP_SAYS_(\forall integer k; left * elem_size <= k < right * elem_size ==> \separated((char*)base + k, (char*)temp + (0 .. (hi - lo) * elem_size - 1))); */
            /*@ assert pair_off_base: CANON_WP_SAYS_(\forall integer k; k < lo * elem_size || hi * elem_size <= k ==> \separated((char*)base + k, (char*)base + (lo * elem_size .. hi * elem_size - 1))); */
            /*@ ghost Pair: ; */
            algo_merge_(base, lo, mid, hi, elem_size, cmp, ctx, temp);
            /*@ assert pair_low_still: CANON_WP_SAYS_(algo_still{Pair, Here}((char*)base, left * elem_size, lo * elem_size)); */
            /*@ assert pair_high_still: CANON_WP_SAYS_(algo_still{Pair, Here}((char*)base, hi * elem_size, right * elem_size)); */
            /*@ assert pair_low: CANON_WP_SAYS_(algo_unchanged{Pair, Here}((char*)base, left * elem_size, lo * elem_size)); */
            /*@ assert pair_high: CANON_WP_SAYS_(algo_unchanged{Pair, Here}((char*)base, hi * elem_size, right * elem_size)); */
            /*@ assert pair_low_held: CANON_WP_SAYS_(algo_held{Pair, Here}((char*)base, left, lo, elem_size)); */
            /*@ assert pair_high_held: CANON_WP_SAYS_(algo_held{Pair, Here}((char*)base, hi, right, elem_size)); */
            /*@ assert pair_split: CANON_WP_SAYS_(algo_count_split{Pair}((char*)base, left, lo, hi, right, elem_size) && algo_count_split{Here}((char*)base, left, lo, hi, right, elem_size)); */
            /*@ assert pair_shuffled: CANON_WP_SAYS_(algo_shuffled{Pair, Here}((char*)base, left, right, elem_size)); */
            /*@ assert pair_step: CANON_WP_SAYS_(hi == right || (hi == lo + 2 * width && algo_step(left, 2 * width, hi))); */
            /*@ assert pair_merged: CANON_WP_SAYS_(algo_runs{Here}(cmp, (char*)base, left, 2 * width, hi, right, elem_size, (char*)ctx)); */
            /*@ assert pair_rest: CANON_WP_SAYS_(algo_runs{Here}(cmp, (char*)base, hi, width, right, right, elem_size, (char*)ctx)); */
            lo = hi;
        }
        /*@ assert pass: CANON_WP_SAYS_(algo_runs{Here}(cmp, (char*)base, left, 2 * width, right, right, elem_size, (char*)ctx)); */
        /*@ assert one_run: CANON_WP_SAYS_(width > n / 2 ==> algo_ordered{Here}(cmp, (char*)base, left, right, elem_size, (char*)ctx)); */
        /*@ assert whole_run: CANON_WP_SAYS_(width > n / 2 ==> algo_runs{Here}(cmp, (char*)base, left, n, right, right, elem_size, (char*)ctx)); */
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
    requires CANON_WP_CMP_IS_(cmp) && CANON_WP_SAYS_(elem_size == algo_any_size);
    requires len < 16 || temp_buffer == \null ||
             (\valid((char*)temp_buffer + (0 .. len * elem_size - 1)) &&
              \separated((char*)temp_buffer + (0 .. len * elem_size - 1), (char*)base + (0 .. len * elem_size - 1)));
    assigns ((char*)base)[0 .. len * elem_size - 1],
            ((char*)temp_buffer)[0 .. (len < 16 || temp_buffer == \null ? 0 : len * elem_size) - 1];
    ensures ordered: \forall integer j; 0 < j < len ==> algo_order(cmp, algo_at(base, j - 1, elem_size), algo_at(base, j, elem_size), (char*)ctx) <= 0;
    ensures shuffled: algo_shuffled{Pre, Post}((char*)base, 0, len, elem_size);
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
