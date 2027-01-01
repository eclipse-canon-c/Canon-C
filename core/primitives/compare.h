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

#ifndef CANON_CORE_PRIMITIVES_COMPARE_H
#define CANON_CORE_PRIMITIVES_COMPARE_H

#include "core/primitives/types.h"
#include <stdbool.h>   /* bool — explicit, even though types.h pulls it in transitively */

/* ── Finite math (VERIFY-110) ───────────────────────────────────────────────
 * The float comparators below order NaN by x != x, IEEE 754's test for it.
 * Under finite math GCC and Clang assume there is no NaN and fold that test
 * to false: a NaN is then ordered as a number, without a diagnostic. Finite
 * math is -ffinite-math-only, and -ffast-math and -Ofast, which turn it on;
 * and GCC's RX port with its FPU, whatever the command line says
 * (VERIFY-102). Refused here, at the property's origin (types.h's platform
 * contract); define CANON_ALLOW_FINITE_MATH to build anyway, knowing that
 * the comparators' NaN order does not hold. The defined() gate leaves
 * compilers that do not define the macro (MSVC, CompCert) and static
 * analyzers an error-free configuration, as sizes.h's does.
 *
 * What it cannot see: Clang sets the macro only where it assumes neither a
 * NaN nor an infinity. Of -fno-honor-nans alone, or of -ffast-math with
 * -fhonor-infinities, it tells no macro, and folds the test all the same. Do
 * not build the comparators with either (VERIFY-385).
 * ──────────────────────────────────────────────────────────────────────── */
#if defined(__FINITE_MATH_ONLY__)
#  if (__FINITE_MATH_ONLY__ != 0) && !defined(CANON_ALLOW_FINITE_MATH)
#    error "Canon-C: compare.h's float comparators order NaN, which finite \
math (__FINITE_MATH_ONLY__: -ffinite-math-only, -ffast-math, -Ofast, or \
GCC's RX port with its FPU) compiles away. Define CANON_ALLOW_FINITE_MATH \
to build anyway (VERIFY-110)."
#  endif
#endif

/**
 * @file core/primitives/compare.h
 * @brief Three-way comparator type and built-in comparators
 *
 * Defines algo_cmp_fn — the canonical comparator type used across data/,
 * algo/, and util/. Lives in core/primitives/ so that data/ containers
 * (priority_queue.h, sort-aware structures) can use it without depending
 * on algo/, which would violate the layer rule.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * core/primitives/compare.h depends only on core/primitives/types.h.
 * It may be included by any layer: core/, data/, algo/, util/.
 *
 * Comparator coverage:
 * ────────────────────────────────────────────────────────────────────────────
 * Built-in comparators are provided for all Canon primitive types defined
 * in types.h. Bare C types (int, double) are intentionally omitted —
 * use i32/f64 instead for explicit-width consistency.
 *
 * Each type has an ascending comparator, algo_cmp_<type>, and a descending
 * one, algo_cmp_<type>_desc.
 *
 * Formal verification:
 * ────────────────────────────────────────────────────────────────────────────
 * Every comparator carries an ACSL contract specifying:
 *   - Memory safety: \valid_read on char-level byte ranges
 *   - The result's range: -1 <= \result <= 1
 *   - The result itself (VERIFY-362, VERIFY-365): below 0 exactly where *a
 *     comes before *b in the comparator's order, above 0 exactly where *b
 *     comes before *a, so 0 where neither does; at f32 and f64 a NaN comes
 *     after every number, and equals a NaN (cmp_before_f32, cmp_before_f64)
 *   - Side-effect bounding: assigns \nothing (pure functions)
 * The job frama-c-compare proves the 24 against them (VERIFY-005).
 *
 * The (x > y) - (x < y) pattern always produces exactly -1, 0, or +1.
 * This is a branchless three-way comparison that WP can reason about
 * as simple integer arithmetic on boolean-to-int conversions.
 *
 * That each comparator is a total order (algo_cmp_fn, below) relates two
 * or three calls, which no contract states: the driver
 * vmacros/vdrivers/compare_order_verify.h asserts it of calls to each,
 * and the job frama-c-compare-order proves it of the comparators' code,
 * NaNs included (VERIFY-084).
 *
 * ACSL note on void* parameters: Frama-C WP treats void* as char*
 * (sint8*) internally. The requires clauses use char-level \valid_read on
 * the raw bytes; the ensures clauses read the two values through a cast, as
 * the code does, which WP's Typed+Cast model follows.
 *
 * Performance:
 * ────────────────────────────────────────────────────────────────────────────
 * - All integer comparators: O(1) — branchless (x > y) - (x < y) pattern
 * - Floating-point comparators: O(1) — 1-2 branches for NaN detection
 * - Descending variants: O(1) — delegate to ascending with swapped args
 * - All functions are static inline → zero call overhead
 * - No heap allocation, no loops, no recursion
 *
 * Thread-safety:
 * ────────────────────────────────────────────────────────────────────────────
 * All functions are fully thread-safe — no shared mutable state.
 * The ctx parameter is caller-owned and not written to.
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Requires C99 or later
 * - No platform-specific code
 * - NaN detection via x != x — IEEE 754 compliant, works on all
 *   conforming platforms
 *
 * Usage:
 * ────────────────────────────────────────────────────────────────────────────
 * algo/sort/sort.h, algo/find/find.h, algo/any_all/any_all.h and
 * algo/filter/filter.h include this header instead of redefining their own
 * comparator/predicate typedefs.
 *
 * data/priority_queue.h — includes this to get algo_cmp_fn without
 * depending on algo/sort/sort.h, which would violate the layer rule.
 *
 * @sa algo/sort/sort.h       — uses algo_cmp_fn for sorting
 * @sa algo/any_all/any_all.h — uses algo_pred_fn for predicate testing
 */

/* ════════════════════════════════════════════════════════════════════════════
   Three-way comparator
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Three-way comparison function type
 *
 * Used by sort, priority_queue, binary search, and any ordered container.
 *
 * @param a   Pointer to first element (never NULL)
 * @param b   Pointer to second element (never NULL)
 * @param ctx Optional caller context (may be NULL)
 * @return < 0 if a < b, 0 if a == b, > 0 if a > b
 *
 * Must satisfy total order:
 * - cmp(a, a) == 0                              (reflexive)
 * - cmp(a, b) < 0  implies  cmp(b, a) > 0      (antisymmetric)
 * - cmp(a, b) < 0 && cmp(b, c) < 0
 *     implies cmp(a, c) < 0                     (transitive)
 *
 * The 24 comparators below do, each proved of its code (VERIFY-084), with
 * antisymmetry as cmp(b, a) == -cmp(a, b), and with cmp(a, b) == 0 and
 * cmp(b, c) == 0 implying cmp(a, c) == 0.
 */
typedef int (*algo_cmp_fn)(const void* a, const void* b, void* ctx);

/* ════════════════════════════════════════════════════════════════════════════
   Predicate function type
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Unary predicate function type
 *
 * Used by any_all, filter, find, and any operation that tests elements.
 *
 * @param elem Pointer to element being tested (never NULL)
 * @param ctx  Optional caller context (may be NULL)
 * @return true if element satisfies the condition, false otherwise
 */
typedef bool (*algo_pred_fn)(const void* elem, void* ctx);

/* What a callback answers, for the contracts of algo/: a predicate and a
 * comparator that write nothing, each a function of the bytes of the elements
 * it is given and of its context, which nothing here writes. */
/*@ axiomatic AlgoCallbacks {
      // the size of the elements that a callback reads: its answer is of their bytes as they are then
      logic integer algo_any_size;
      predicate algo_matches{L}(algo_pred_fn pred, char* elem, char* ctx) reads elem[0 .. algo_any_size - 1];
      logic integer algo_order{L}(algo_cmp_fn cmp, char* a, char* b, char* ctx) reads a[0 .. algo_any_size - 1], b[0 .. algo_any_size - 1];
    }
    // the i-th of the elements of size bytes at base
    logic char* algo_at(void* base, integer i, integer size) = (char*)base + i * size;
    // the size bytes at b, in the second state, are those at a in the first
    predicate algo_copied{L1, L2}(char* a, char* b, integer size) =
      \forall integer k; 0 <= k < size ==> \at(b[k], L2) == \at(a[k], L1);
    // bytes from to to - 1 are the same in both states
    predicate algo_unchanged{L1, L2}(char* base, integer from, integer to) =
      \forall integer at, size; from <= at && at + size <= to ==>
        algo_copied{L1, L2}(base + at, base + at, size);
    // elements lo to hi - 1 are the same in both states
    predicate algo_same{L1, L2}(char* base, integer lo, integer hi, integer size) =
      \forall integer j; lo <= j < hi ==>
        algo_copied{L1, L2}(base + j * size, base + j * size, size);
    // each of the n elements at out, in the second state, is a copy of one of
    // the first len at base in the first, at its own index or a later one
    predicate algo_kept{L1, L2}(char* base, integer len, char* out, integer n, integer size) =
      \forall integer w; 0 <= w < n ==>
        \exists integer j; w <= j < len &&
          algo_copied{L1, L2}(base + j * size, out + w * size, size);
    // q is x bytes on from b
    predicate algo_place(char* q, char* b, integer x) = q == b + x;
    // elements lo to hi - 1, in the second state, are those of the first in
    // the opposite order, counted in the whole of len
    predicate algo_reversed{L1, L2}(char* base, integer lo, integer hi, integer len, integer size) =
      \forall integer j; lo <= j < hi ==>
        algo_copied{L1, L2}(base + (len - 1 - j) * size, base + j * size, size);
    // len elements of size bytes at base, or none
    predicate algo_span(void* base, integer len, integer size) =
      size > 0 && (len == 0 || (base != \null && len <= CANON_USIZE_MAX / size));
    // no element after one that does not come before key comes before it: what a
    // sorted array gives for every key
    predicate algo_parted{L}(algo_cmp_fn cmp, void* base, integer len, integer size, void* key, void* ctx) =
      (\forall integer i, j; 0 <= i <= j < len &&
         algo_order(cmp, algo_at(base, j, size), (char*)key, (char*)ctx) < 0 ==>
         algo_order(cmp, algo_at(base, i, size), (char*)key, (char*)ctx) < 0) &&
      (\forall integer i, j; 0 <= i <= j < len &&
         algo_order(cmp, algo_at(base, j, size), (char*)key, (char*)ctx) <= 0 ==>
         algo_order(cmp, algo_at(base, i, size), (char*)key, (char*)ctx) <= 0);
 */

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
    // they are those of the first state, each as many times, in any order
    predicate algo_shuffled{L1, L2}(char* base, integer lo, integer hi, integer size) =
      \forall algo_elem v; algo_count{L2}(base, lo, hi, size, v) == algo_count{L1}(base, lo, hi, size, v);
    // what an order asks of a comparator: where one element does not come before another, the other does not
    // come after it; and of three, the first does not come after the last where neither step goes back
    predicate algo_orders(algo_cmp_fn cmp, char* ctx) =
      (\forall algo_elem a, b; algo_rank(cmp, a, b, ctx) >= 0 ==> algo_rank(cmp, b, a, ctx) <= 0) &&
      (\forall algo_elem a, b, c; algo_rank(cmp, a, b, ctx) <= 0 && algo_rank(cmp, b, c, ctx) <= 0 ==> algo_rank(cmp, a, c, ctx) <= 0);
 */

/* The callbacks the proofs of algo/ are for (the nine drivers of its modules,
 * VERIFY-370): any that write nothing and answer what algo_matches and
 * algo_order say. Frama-C alone reads these two declarations; no code calls
 * them, and nothing defines them. The driver makes them the callbacks passed;
 * without it a contract asks of a callback only that it is not null, and an
 * assertion on what one answered, CANON_WP_SAYS_, says nothing: Eva, which
 * runs the callback, has no value for algo_matches or algo_order. Nor does it
 * decide the steps of WP's proofs on copied elements (filter, unique, reverse),
 * which are said the same way (VERIFY-379). */
#if defined(__FRAMAC__)
/*@ assigns \nothing;
    ensures \result <==> algo_matches{Here}(&algo_any_pred, (char*)elem, (char*)ctx); */
extern bool algo_any_pred(const void* elem, void* ctx);
/*@ assigns \nothing;
    ensures \result == algo_order{Here}(&algo_any_cmp, (char*)a, (char*)b, (char*)ctx); */
extern int algo_any_cmp(const void* a, const void* b, void* ctx);
#  if defined(CANON_WP_ALGO)
#    define CANON_WP_PRED_IS_(p) ((p) == &algo_any_pred)
#    define CANON_WP_CMP_IS_(c)  ((c) == &algo_any_cmp)
#    define CANON_WP_SAYS_(...)  (__VA_ARGS__)
#  else
#    define CANON_WP_PRED_IS_(p) ((p) != \null)
#    define CANON_WP_CMP_IS_(c)  ((c) != \null)
#    define CANON_WP_SAYS_(...)  (0 == 0)
#  endif
#endif

/* ════════════════════════════════════════════════════════════════════════════
   Unsigned integer comparators
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Ascending u8 comparator
 *
 * @param a   Pointer to first u8 value (must not be NULL)
 * @param b   Pointer to second u8 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return -1 if *a < *b, 0 if *a == *b, 1 if *a > *b
 *
 * @remark O(1) time, O(1) space — branchless (x > y) - (x < y)
 * @remark Compiles to 2-3 instructions on most architectures
 *
 * Example:
 * ```c
 * u8 lo = 10, hi = 20;
 * int cmp = algo_cmp_u8(&lo, &hi, NULL);  // → -1
 * ```
 *
 * @sa algo_cmp_u8_desc()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(u8) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(u8) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(u8 *)a < *(u8 *)b;
    ensures  \result > 0 <==> *(u8 *)b < *(u8 *)a;
 */
static inline int algo_cmp_u8(const void* a, const void* b, void* ctx) {
    (void)ctx;
    u8 x = *(const u8*)a;
    u8 y = *(const u8*)b;
    return (x > y) - (x < y);
}

/**
 * @brief Descending u8 comparator
 *
 * @param a   Pointer to first u8 value (must not be NULL)
 * @param b   Pointer to second u8 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return 1 if *a < *b, 0 if *a == *b, -1 if *a > *b
 *
 * @remark O(1) time, O(1) space — delegates to algo_cmp_u8 with swapped args
 *
 * @sa algo_cmp_u8()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(u8) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(u8) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(u8 *)b < *(u8 *)a;
    ensures  \result > 0 <==> *(u8 *)a < *(u8 *)b;
 */
static inline int algo_cmp_u8_desc(const void* a, const void* b, void* ctx) {
    return algo_cmp_u8(b, a, ctx);
}

/** @brief Ascending u16 comparator
 *
 * @param a   Pointer to first u16 value (must not be NULL)
 * @param b   Pointer to second u16 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return -1 if *a < *b, 0 if *a == *b, 1 if *a > *b
 *
 * @remark O(1) time, O(1) space — branchless (x > y) - (x < y)
 *
 * @sa algo_cmp_u16_desc()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(u16) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(u16) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(u16 *)a < *(u16 *)b;
    ensures  \result > 0 <==> *(u16 *)b < *(u16 *)a;
 */
static inline int algo_cmp_u16(const void* a, const void* b, void* ctx) {
    (void)ctx;
    u16 x = *(const u16*)a;
    u16 y = *(const u16*)b;
    return (x > y) - (x < y);
}

/**
 * @brief Descending u16 comparator
 *
 * @param a   Pointer to first u16 value (must not be NULL)
 * @param b   Pointer to second u16 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return 1 if *a < *b, 0 if *a == *b, -1 if *a > *b
 *
 * @remark O(1) time, O(1) space — delegates to algo_cmp_u16 with swapped args
 *
 * @sa algo_cmp_u16()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(u16) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(u16) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(u16 *)b < *(u16 *)a;
    ensures  \result > 0 <==> *(u16 *)a < *(u16 *)b;
 */
static inline int algo_cmp_u16_desc(const void* a, const void* b, void* ctx) {
    return algo_cmp_u16(b, a, ctx);
}

/**
 * @brief Ascending u32 comparator
 *
 * @param a   Pointer to first u32 value (must not be NULL)
 * @param b   Pointer to second u32 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return -1 if *a < *b, 0 if *a == *b, 1 if *a > *b
 *
 * @remark O(1) time, O(1) space — branchless (x > y) - (x < y)
 *
 * @sa algo_cmp_u32_desc()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(u32) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(u32) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(u32 *)a < *(u32 *)b;
    ensures  \result > 0 <==> *(u32 *)b < *(u32 *)a;
 */
static inline int algo_cmp_u32(const void* a, const void* b, void* ctx) {
    (void)ctx;
    u32 x = *(const u32*)a;
    u32 y = *(const u32*)b;
    return (x > y) - (x < y);
}

/**
 * @brief Descending u32 comparator
 *
 * @param a   Pointer to first u32 value (must not be NULL)
 * @param b   Pointer to second u32 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return 1 if *a < *b, 0 if *a == *b, -1 if *a > *b
 *
 * @remark O(1) time, O(1) space — delegates to algo_cmp_u32 with swapped args
 *
 * @sa algo_cmp_u32()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(u32) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(u32) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(u32 *)b < *(u32 *)a;
    ensures  \result > 0 <==> *(u32 *)a < *(u32 *)b;
 */
static inline int algo_cmp_u32_desc(const void* a, const void* b, void* ctx) {
    return algo_cmp_u32(b, a, ctx);
}

/**
 * @brief Ascending u64 comparator
 *
 * @param a   Pointer to first u64 value (must not be NULL)
 * @param b   Pointer to second u64 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return -1 if *a < *b, 0 if *a == *b, 1 if *a > *b
 *
 * @remark O(1) time, O(1) space — branchless (x > y) - (x < y)
 *
 * @sa algo_cmp_u64_desc()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(u64) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(u64) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(u64 *)a < *(u64 *)b;
    ensures  \result > 0 <==> *(u64 *)b < *(u64 *)a;
 */
static inline int algo_cmp_u64(const void* a, const void* b, void* ctx) {
    (void)ctx;
    u64 x = *(const u64*)a;
    u64 y = *(const u64*)b;
    return (x > y) - (x < y);
}

/**
 * @brief Descending u64 comparator
 *
 * @param a   Pointer to first u64 value (must not be NULL)
 * @param b   Pointer to second u64 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return 1 if *a < *b, 0 if *a == *b, -1 if *a > *b
 *
 * @remark O(1) time, O(1) space — delegates to algo_cmp_u64 with swapped args
 *
 * @sa algo_cmp_u64()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(u64) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(u64) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(u64 *)b < *(u64 *)a;
    ensures  \result > 0 <==> *(u64 *)a < *(u64 *)b;
 */
static inline int algo_cmp_u64_desc(const void* a, const void* b, void* ctx) {
    return algo_cmp_u64(b, a, ctx);
}

/* ════════════════════════════════════════════════════════════════════════════
   Signed integer comparators
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Ascending i8 comparator
 *
 * @param a   Pointer to first i8 value (must not be NULL)
 * @param b   Pointer to second i8 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return -1 if *a < *b, 0 if *a == *b, 1 if *a > *b
 *
 * @remark O(1) time, O(1) space — branchless (x > y) - (x < y)
 * @remark No signed overflow: comparison operators on i8 yield 0 or 1,
 *         subtraction of two values in {0,1} is always in [-1, +1]
 *
 * @sa algo_cmp_i8_desc()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(i8) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(i8) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(i8 *)a < *(i8 *)b;
    ensures  \result > 0 <==> *(i8 *)b < *(i8 *)a;
 */
static inline int algo_cmp_i8(const void* a, const void* b, void* ctx) {
    (void)ctx;
    i8 x = *(const i8*)a;
    i8 y = *(const i8*)b;
    return (x > y) - (x < y);
}

/**
 * @brief Descending i8 comparator
 *
 * @param a   Pointer to first i8 value (must not be NULL)
 * @param b   Pointer to second i8 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return 1 if *a < *b, 0 if *a == *b, -1 if *a > *b
 *
 * @remark O(1) time, O(1) space — delegates to algo_cmp_i8 with swapped args
 *
 * @sa algo_cmp_i8()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(i8) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(i8) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(i8 *)b < *(i8 *)a;
    ensures  \result > 0 <==> *(i8 *)a < *(i8 *)b;
 */
static inline int algo_cmp_i8_desc(const void* a, const void* b, void* ctx) {
    return algo_cmp_i8(b, a, ctx);
}

/**
 * @brief Ascending i16 comparator
 *
 * @param a   Pointer to first i16 value (must not be NULL)
 * @param b   Pointer to second i16 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return -1 if *a < *b, 0 if *a == *b, 1 if *a > *b
 *
 * @remark O(1) time, O(1) space — branchless (x > y) - (x < y)
 *
 * @sa algo_cmp_i16_desc()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(i16) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(i16) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(i16 *)a < *(i16 *)b;
    ensures  \result > 0 <==> *(i16 *)b < *(i16 *)a;
 */
static inline int algo_cmp_i16(const void* a, const void* b, void* ctx) {
    (void)ctx;
    i16 x = *(const i16*)a;
    i16 y = *(const i16*)b;
    return (x > y) - (x < y);
}

/**
 * @brief Descending i16 comparator
 *
 * @param a   Pointer to first i16 value (must not be NULL)
 * @param b   Pointer to second i16 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return 1 if *a < *b, 0 if *a == *b, -1 if *a > *b
 *
 * @remark O(1) time, O(1) space — delegates to algo_cmp_i16 with swapped args
 *
 * @sa algo_cmp_i16()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(i16) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(i16) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(i16 *)b < *(i16 *)a;
    ensures  \result > 0 <==> *(i16 *)a < *(i16 *)b;
 */
static inline int algo_cmp_i16_desc(const void* a, const void* b, void* ctx) {
    return algo_cmp_i16(b, a, ctx);
}

/**
 * @brief Ascending i32 comparator
 *
 * @param a   Pointer to first i32 value (must not be NULL)
 * @param b   Pointer to second i32 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return -1 if *a < *b, 0 if *a == *b, 1 if *a > *b
 *
 * @remark O(1) time, O(1) space — branchless (x > y) - (x < y)
 * @remark Does NOT use (a - b) which would overflow for extreme values.
 *         The comparison-subtraction pattern is safe for all i32 inputs.
 *
 * @sa algo_cmp_i32_desc()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(i32) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(i32) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(i32 *)a < *(i32 *)b;
    ensures  \result > 0 <==> *(i32 *)b < *(i32 *)a;
 */
static inline int algo_cmp_i32(const void* a, const void* b, void* ctx) {
    (void)ctx;
    i32 x = *(const i32*)a;
    i32 y = *(const i32*)b;
    return (x > y) - (x < y);
}

/**
 * @brief Descending i32 comparator
 *
 * @param a   Pointer to first i32 value (must not be NULL)
 * @param b   Pointer to second i32 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return 1 if *a < *b, 0 if *a == *b, -1 if *a > *b
 *
 * @remark O(1) time, O(1) space — delegates to algo_cmp_i32 with swapped args
 *
 * @sa algo_cmp_i32()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(i32) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(i32) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(i32 *)b < *(i32 *)a;
    ensures  \result > 0 <==> *(i32 *)a < *(i32 *)b;
 */
static inline int algo_cmp_i32_desc(const void* a, const void* b, void* ctx) {
    return algo_cmp_i32(b, a, ctx);
}

/**
 * @brief Ascending i64 comparator
 *
 * @param a   Pointer to first i64 value (must not be NULL)
 * @param b   Pointer to second i64 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return -1 if *a < *b, 0 if *a == *b, 1 if *a > *b
 *
 * @remark O(1) time, O(1) space — branchless (x > y) - (x < y)
 * @remark Does NOT use (a - b) which would overflow for extreme values.
 *         The comparison-subtraction pattern is safe for all i64 inputs.
 *
 * @sa algo_cmp_i64_desc()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(i64) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(i64) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(i64 *)a < *(i64 *)b;
    ensures  \result > 0 <==> *(i64 *)b < *(i64 *)a;
 */
static inline int algo_cmp_i64(const void* a, const void* b, void* ctx) {
    (void)ctx;
    i64 x = *(const i64*)a;
    i64 y = *(const i64*)b;
    return (x > y) - (x < y);
}

/**
 * @brief Descending i64 comparator
 *
 * @param a   Pointer to first i64 value (must not be NULL)
 * @param b   Pointer to second i64 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return 1 if *a < *b, 0 if *a == *b, -1 if *a > *b
 *
 * @remark O(1) time, O(1) space — delegates to algo_cmp_i64 with swapped args
 *
 * @sa algo_cmp_i64()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(i64) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(i64) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(i64 *)b < *(i64 *)a;
    ensures  \result > 0 <==> *(i64 *)a < *(i64 *)b;
 */
static inline int algo_cmp_i64_desc(const void* a, const void* b, void* ctx) {
    return algo_cmp_i64(b, a, ctx);
}

/* ════════════════════════════════════════════════════════════════════════════
   Size and pointer-difference comparators
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Ascending usize comparator
 *
 * @param a   Pointer to first usize value (must not be NULL)
 * @param b   Pointer to second usize value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return -1 if *a < *b, 0 if *a == *b, 1 if *a > *b
 *
 * @remark O(1) time, O(1) space — branchless (x > y) - (x < y)
 *
 * @sa algo_cmp_usize_desc()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(usize) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(usize) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(usize *)a < *(usize *)b;
    ensures  \result > 0 <==> *(usize *)b < *(usize *)a;
 */
static inline int algo_cmp_usize(const void* a, const void* b, void* ctx) {
    (void)ctx;
    usize x = *(const usize*)a;
    usize y = *(const usize*)b;
    return (x > y) - (x < y);
}

/**
 * @brief Descending usize comparator
 *
 * @param a   Pointer to first usize value (must not be NULL)
 * @param b   Pointer to second usize value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return 1 if *a < *b, 0 if *a == *b, -1 if *a > *b
 *
 * @remark O(1) time, O(1) space — delegates to algo_cmp_usize with swapped args
 *
 * @sa algo_cmp_usize()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(usize) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(usize) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(usize *)b < *(usize *)a;
    ensures  \result > 0 <==> *(usize *)a < *(usize *)b;
 */
static inline int algo_cmp_usize_desc(const void* a, const void* b, void* ctx) {
    return algo_cmp_usize(b, a, ctx);
}

/**
 * @brief Ascending isize comparator
 *
 * @param a   Pointer to first isize value (must not be NULL)
 * @param b   Pointer to second isize value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return -1 if *a < *b, 0 if *a == *b, 1 if *a > *b
 *
 * @remark O(1) time, O(1) space — branchless (x > y) - (x < y)
 *
 * @sa algo_cmp_isize_desc()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(isize) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(isize) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(isize *)a < *(isize *)b;
    ensures  \result > 0 <==> *(isize *)b < *(isize *)a;
 */
static inline int algo_cmp_isize(const void* a, const void* b, void* ctx) {
    (void)ctx;
    isize x = *(const isize*)a;
    isize y = *(const isize*)b;
    return (x > y) - (x < y);
}

/**
 * @brief Descending isize comparator
 *
 * @param a   Pointer to first isize value (must not be NULL)
 * @param b   Pointer to second isize value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return 1 if *a < *b, 0 if *a == *b, -1 if *a > *b
 *
 * @remark O(1) time, O(1) space — delegates to algo_cmp_isize with swapped args
 *
 * @sa algo_cmp_isize()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(isize) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(isize) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> *(isize *)b < *(isize *)a;
    ensures  \result > 0 <==> *(isize *)a < *(isize *)b;
 */
static inline int algo_cmp_isize_desc(const void* a, const void* b, void* ctx) {
    return algo_cmp_isize(b, a, ctx);
}

/* ════════════════════════════════════════════════════════════════════════════
   Floating-point comparators
   ════════════════════════════════════════════════════════════════════════════ */

/* *p before *q in the comparators' ascending order: a number before a greater
   one, and before a NaN */
/*@ predicate cmp_before_f32{L}(void* p, void* q) =
      !\is_NaN(*(f32 *)p) &&
      (\is_NaN(*(f32 *)q) || \lt_float(*(f32 *)p, *(f32 *)q)); */

/**
 * @brief Ascending f32 comparator — NaN sorted last
 *
 * NaN is not less than, equal to, or greater than any value including itself.
 * This comparator imposes a total order by sorting all NaN values after all
 * non-NaN values. Two NaN values compare equal to each other.
 *
 * @param a   Pointer to first f32 value (must not be NULL)
 * @param b   Pointer to second f32 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return -1 if *a < *b, 0 if equal (or both NaN), 1 if *a > *b (or *a is NaN)
 *
 * @remark O(1) time, O(1) space — 1-2 branches for NaN, then branchless compare
 * @remark NaN detection via x != x — IEEE 754 compliant
 * @remark INFINITY is handled correctly by normal float comparison
 *
 * Example:
 * ```c
 * f32 a = 1.0f, b = 2.0f, nan = NAN;
 * algo_cmp_f32(&a, &b, NULL);     // → -1 (1.0 < 2.0)
 * algo_cmp_f32(&nan, &b, NULL);   // → 1  (NaN sorts last)
 * algo_cmp_f32(&nan, &nan, NULL); // → 0  (NaN == NaN in this ordering)
 * ```
 *
 * @sa algo_cmp_f32_desc()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(f32) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(f32) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> cmp_before_f32((void *)a, (void *)b);
    ensures  \result > 0 <==> cmp_before_f32((void *)b, (void *)a);
 */
static inline int algo_cmp_f32(const void* a, const void* b, void* ctx) {
    (void)ctx;
    f32 x = *(const f32*)a;
    f32 y = *(const f32*)b;
    if (x != x) { return (y != y) ? 0 : 1; }  /* x is NaN */
    if (y != y) { return -1; }                 /* y is NaN, x is not */
    return (x > y) - (x < y);
}

/**
 * @brief Descending f32 comparator — NaN sorted first
 *
 * Reverses the numeric order of algo_cmp_f32. Because NaN sorts last in
 * ascending order, it sorts first in descending order (argument swap moves
 * NaN to the front). Two NaN values compare equal to each other.
 *
 * @param a   Pointer to first f32 value (must not be NULL)
 * @param b   Pointer to second f32 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return 1 if *a < *b, 0 if equal (or both NaN), -1 if *a > *b (or *a is NaN)
 *
 * @remark O(1) time, O(1) space — delegates to algo_cmp_f32 with swapped args
 *
 * @sa algo_cmp_f32()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(f32) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(f32) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> cmp_before_f32((void *)b, (void *)a);
    ensures  \result > 0 <==> cmp_before_f32((void *)a, (void *)b);
 */
static inline int algo_cmp_f32_desc(const void* a, const void* b, void* ctx) {
    return algo_cmp_f32(b, a, ctx);
}

/* *p before *q in the comparators' ascending order: a number before a greater
   one, and before a NaN */
/*@ predicate cmp_before_f64{L}(void* p, void* q) =
      !\is_NaN(*(f64 *)p) &&
      (\is_NaN(*(f64 *)q) || \lt_double(*(f64 *)p, *(f64 *)q)); */

/**
 * @brief Ascending f64 comparator — NaN sorted last
 *
 * NaN is not less than, equal to, or greater than any value including itself.
 * This comparator imposes a total order by sorting all NaN values after all
 * non-NaN values. Two NaN values compare equal to each other.
 *
 * @param a   Pointer to first f64 value (must not be NULL)
 * @param b   Pointer to second f64 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return -1 if *a < *b, 0 if equal (or both NaN), 1 if *a > *b (or *a is NaN)
 *
 * @remark O(1) time, O(1) space — 1-2 branches for NaN, then branchless compare
 * @remark NaN detection via x != x — IEEE 754 compliant
 * @remark INFINITY is handled correctly by normal double comparison
 *
 * Example:
 * ```c
 * f64 a = 1.0, b = 2.0, nan = NAN;
 * algo_cmp_f64(&a, &b, NULL);     // → -1 (1.0 < 2.0)
 * algo_cmp_f64(&nan, &b, NULL);   // → 1  (NaN sorts last)
 * algo_cmp_f64(&nan, &nan, NULL); // → 0  (NaN == NaN in this ordering)
 * ```
 *
 * @sa algo_cmp_f64_desc()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(f64) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(f64) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> cmp_before_f64((void *)a, (void *)b);
    ensures  \result > 0 <==> cmp_before_f64((void *)b, (void *)a);
 */
static inline int algo_cmp_f64(const void* a, const void* b, void* ctx) {
    (void)ctx;
    f64 x = *(const f64*)a;
    f64 y = *(const f64*)b;
    if (x != x) { return (y != y) ? 0 : 1; }  /* x is NaN */
    if (y != y) { return -1; }                 /* y is NaN, x is not */
    return (x > y) - (x < y);
}

/**
 * @brief Descending f64 comparator — NaN sorted first
 *
 * Reverses the numeric order of algo_cmp_f64. Because NaN sorts last in
 * ascending order, it sorts first in descending order (argument swap moves
 * NaN to the front). Two NaN values compare equal to each other.
 *
 * @param a   Pointer to first f64 value (must not be NULL)
 * @param b   Pointer to second f64 value (must not be NULL)
 * @param ctx Unused caller context (ignored)
 *
 * @return 1 if *a < *b, 0 if equal (or both NaN), -1 if *a > *b (or *a is NaN)
 *
 * @remark O(1) time, O(1) space — delegates to algo_cmp_f64 with swapped args
 *
 * @sa algo_cmp_f64()
 */
/*@
    requires \valid_read((char *)a + (0 .. sizeof(f64) - 1));
    requires \valid_read((char *)b + (0 .. sizeof(f64) - 1));
    assigns  \nothing;
    ensures  -1 <= \result <= 1;
    ensures  \result < 0 <==> cmp_before_f64((void *)b, (void *)a);
    ensures  \result > 0 <==> cmp_before_f64((void *)a, (void *)b);
 */
static inline int algo_cmp_f64_desc(const void* a, const void* b, void* ctx) {
    return algo_cmp_f64(b, a, ctx);
}

#endif /* CANON_CORE_PRIMITIVES_COMPARE_H */
