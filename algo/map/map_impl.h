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
 * @file map_impl.h
 * @brief Pure implementation logic for Canon-C map (element-wise transformation)
 *
 * This file contains the function bodies for algo_map() and algo_map_inplace().
 * It has zero naming assumptions beyond the fixed function names — every
 * linkage specifier comes from ALGO_MAP_LINKAGE set by the includer.
 * Do NOT include this file directly. Include map.h (header-only) or
 * use map_decl.h + map_defn.h for separate compilation.
 *
 * Algorithm: linear pass with element-wise transformation
 * ────────────────────────────────────────────────────────────────────────────
 * algo_map — reads each element from input, writes transformed result to
 *            output. Input and output may have different element sizes.
 *            No short-circuit — every element is always processed.
 *            Empty input (len == 0) is valid — no iterations, no-op.
 *
 * algo_map_inplace — applies a transformation to each element of a single
 *                    array directly. Original values are overwritten.
 *                    Empty input (len == 0) is valid — no-op.
 *
 * Function pointer types:
 * ────────────────────────────────────────────────────────────────────────────
 * algo_map_fn:
 *   void (*)(void* out, const void* in, void* ctx)
 *   Receives a writable pointer to the output element and a read-only
 *   pointer to the input element. Must write exactly one output element.
 *
 * algo_map_inplace_fn:
 *   void (*)(void* elem, void* ctx)
 *   Receives a writable pointer to the element. Modifies it in place.
 *
 * ctx is the caller's, passed through unchanged, as in every other function
 * of algo/ that takes one (API-004); it may be NULL.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * map_impl.h includes only:
 *   - map_mangle.h
 *   - core/primitives/types.h
 *   - core/primitives/contract.h
 *   - core/primitives/ptr.h
 *   - core/ownership.h
 *
 * @sa map.h        — user-facing entry point (include this)
 * @sa map_mangle.h — name conventions
 * @sa map_decl.h   — forward declarations for separate compilation
 * @sa map_defn.h   — definitions for separate compilation
 */

/* ============================================================================
 * Guard: this file must be included with a linkage specifier set
 * ========================================================================= */
#ifndef ALGO_MAP_LINKAGE
    #error "map_impl.h must not be included directly. Include map.h instead."
#endif

#include "map_mangle.h"

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/primitives/ptr.h"
#include "core/ownership.h"

/* ============================================================================
 * Function pointer types — map_decl.h's too, under the same guard
 * ========================================================================= */
#ifndef CANON_ALGO_MAP_FN_DEFINED
#define CANON_ALGO_MAP_FN_DEFINED

/**
 * @brief Transformation function for algo_map (cross-type)
 *
 * Receives a writable pointer to the output element and a read-only pointer
 * to the input element. The function must write exactly one output element.
 * It must not retain either pointer beyond the call.
 *
 * @param out Writable pointer to the output element slot (borrowed)
 * @param in  Read-only pointer to the input element (borrowed)
 * @param ctx The context given to algo_map (borrowed, may be NULL)
 */
typedef void (*algo_map_fn)(void* out, const void* in, void* ctx);

/**
 * @brief Transformation function for algo_map_inplace (same-type)
 *
 * Receives a writable pointer to the element. Reads the current value,
 * computes the transformed result, and writes it back through the same
 * pointer. Must not retain the pointer beyond the call.
 *
 * @param elem Writable pointer to the element (borrowed)
 * @param ctx  The context given to algo_map_inplace (borrowed, may be NULL)
 */
typedef void (*algo_map_inplace_fn)(void* elem, void* ctx);

#endif /* CANON_ALGO_MAP_FN_DEFINED */

/* ============================================================================
 * algo_map — element-wise cross-type transformation over flat arrays
 * ========================================================================= */

/**
 * @brief Applies a transformation function to each element of an input array,
 *        writing results into a separate output array
 *
 * Iterates left-to-right. Every element is always processed — there is no
 * short-circuit. Input and output element sizes may differ (e.g. int → double).
 * Input is never modified. Output is written sequentially.
 *
 * Empty input (len == 0) is valid — the function returns immediately without
 * calling fn.
 *
 * @param out          Pointer to first output element (borrowed, writable)
 * @param in           Pointer to first input element (borrowed, read-only)
 * @param len          Number of elements to process (0 is valid — no-op)
 * @param out_elem_size Size in bytes of each output element (must be > 0)
 * @param in_elem_size  Size in bytes of each input element (must be > 0)
 * @param fn           Transformation function (borrowed)
 * @param ctx          Optional context passed to fn (borrowed, may be NULL)
 *
 * @pre out != NULL, unless len == 0 — triggers require_msg
 * @pre in  != NULL, unless len == 0 — triggers require_msg
 * @pre fn  != NULL        — triggers require_msg
 * @pre out_elem_size > 0  — triggers require_msg
 * @pre in_elem_size  > 0  — triggers require_msg
 * @pre out and in do not overlap (undefined behavior if they do)
 *
 * @post out[i] = fn(in[i]) for all i in [0, len)
 * @post in is unchanged
 * @post No allocations performed
 *
 * Performance:
 * - Time:  O(n) — exactly n calls to fn
 * - Space: O(1) — no allocation
 */
/* The callbacks the proofs are for (vmacros/vdrivers/map_verify.h): any
 * that write one output element, of algo_any_width bytes, and nothing else,
 * each byte a function of the input element's algo_any_reads bytes and of ctx.
 * Frama-C alone reads the declarations, as compare.h's two. The last axiom
 * says what the reads clause before it says, which WP does not use. */
#if defined(__FRAMAC__)
/*@ axiomatic AlgoAnyMap {
      logic integer algo_any_width;
      axiom algo_any_width_some: algo_any_width > 0;
      logic integer algo_any_reads;
      axiom algo_any_reads_some: algo_any_reads > 0;
      // the k-th byte of what the mapping makes of the element at `from`
      logic char algo_image{L}(char* from, char* ctx, integer k) reads from[0 .. algo_any_reads - 1];
      axiom algo_image_reads{L1, L2}: \forall char* from, char* ctx, integer k;
        algo_copied{L1, L2}(from, from, algo_any_reads) ==>
        algo_image{L1}(from, ctx, k) == algo_image{L2}(from, ctx, k);
    }
    // the element at `to`, in the second state, is made of the one at `from` in the first
    predicate algo_made{L1, L2}(char* from, char* to, char* ctx, integer size) =
      \forall integer k; 0 <= k < size ==> \at(to[k], L2) == algo_image{L1}(from, ctx, k);
    // and so the first n of the elements at out, of those at in
    predicate algo_mapped{L1, L2}(char* in, integer in_size, char* out, integer out_size, char* ctx, integer n) =
      \forall integer j; 0 <= j < n ==>
        algo_made{L1, L2}(in + j * in_size, out + j * out_size, ctx, out_size);
 */
/*@ requires \valid((char*)out + (0 .. algo_any_width - 1));
    requires \valid_read((char*)in + (0 .. algo_any_reads - 1));
    assigns ((char*)out)[0 .. algo_any_width - 1];
    ensures algo_made{Pre, Post}((char*)in, (char*)out, (char*)ctx, algo_any_width); */
extern void algo_any_map(void* out, const void* in, void* ctx);
/*@ requires \valid((char*)elem + (0 .. algo_any_width - 1));
    assigns ((char*)elem)[0 .. algo_any_width - 1];
    ensures algo_made{Pre, Post}((char*)elem, (char*)elem, (char*)ctx, algo_any_width); */
extern void algo_any_map_inplace(void* elem, void* ctx);
#  if defined(CANON_WP_ALGO)
#    define CANON_WP_MAP_IS_(f, n, m)      ((f) == &algo_any_map && (n) == algo_any_width && (m) == algo_any_reads)
#    define CANON_WP_MAP_INPLACE_IS_(f, n) ((f) == &algo_any_map_inplace && (n) == algo_any_width && (n) == algo_any_reads)
#  else
#    define CANON_WP_MAP_IS_(f, n, m)      ((f) != \null)
#    define CANON_WP_MAP_INPLACE_IS_(f, n) ((f) != \null)
#  endif
#endif

/*@
    requires algo_span(out, len, out_elem_size) && algo_span(in, len, in_elem_size);
    requires len == 0 || \valid((char*)out + (0 .. len * out_elem_size - 1));
    requires len == 0 || \valid_read((char*)in + (0 .. len * in_elem_size - 1));
    requires \separated((char*)out + (0 .. len * out_elem_size - 1), (char*)in + (0 .. len * in_elem_size - 1));
    requires CANON_WP_MAP_IS_(fn, out_elem_size, in_elem_size);
    assigns ((char*)out)[0 .. len * out_elem_size - 1];
    ensures mapped: algo_mapped{Pre, Post}((char*)in, in_elem_size, (char*)out, out_elem_size, (char*)ctx, len);
 */
ALGO_MAP_LINKAGE void algo_map(
    borrowed(void*)         out,
    borrowed(const void*)   in,
    usize                   len,
    usize                   out_elem_size,
    usize                   in_elem_size,
    borrowed(algo_map_fn)   fn,
    borrowed(void*)         ctx)
{
    require_msg((out != NULL) || (len == 0u), "algo_map: out cannot be NULL");
    require_msg((in  != NULL) || (len == 0u), "algo_map: in cannot be NULL");
    require_msg(fn            != NULL, "algo_map: fn cannot be NULL");
    require_msg(out_elem_size >  0u,    "algo_map: out_elem_size must be > 0");
    require_msg(in_elem_size  >  0u,    "algo_map: in_elem_size must be > 0");

    /*@ loop invariant 0 <= i <= len;
        loop invariant unread: algo_unchanged{Pre, Here}((char*)in, 0, len * in_elem_size);
        loop invariant mapped: algo_mapped{Pre, Here}((char*)in, in_elem_size, (char*)out, out_elem_size, (char*)ctx, i);
        loop assigns i, ((char*)out)[0 .. len * out_elem_size - 1];
        loop variant len - i;
     */
    for (usize i = 0; i < len; i++) {
        void*       to   = ptr_elem(out, i, out_elem_size);
        const void* from = ptr_elem_const(in, i, in_elem_size);
        /*@ assert slot: 0 <= i * out_elem_size && i * out_elem_size + out_elem_size <= len * out_elem_size; */
        /*@ assert read: 0 <= i * in_elem_size && i * in_elem_size + in_elem_size <= len * in_elem_size; */
        /*@ assert as_first: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)in + i * in_elem_size, (char*)in + i * in_elem_size, in_elem_size)); */
        /*@ ghost Call: ; */
        /*@ calls algo_any_map; */
        fn(to, from, ctx);
        /*@ assert made: CANON_WP_SAYS_(algo_made{Pre, Here}((char*)in + i * in_elem_size, (char*)out + i * out_elem_size, (char*)ctx, out_elem_size)); */
        /*@ assert low: CANON_WP_SAYS_(algo_unchanged{Call, Here}((char*)out, 0 * out_elem_size, i * out_elem_size)); */
        /*@ assert before: CANON_WP_SAYS_(algo_same{Call, Here}((char*)out, 0, i, out_elem_size)); */
        /*@ assert old: CANON_WP_SAYS_(algo_mapped{Pre, Here}((char*)in, in_elem_size, (char*)out, out_elem_size, (char*)ctx, i)); */
    }
}

/* ============================================================================
 * algo_map_inplace — element-wise in-place transformation over a flat array
 * ========================================================================= */

/**
 * @brief Applies a transformation function to each element of an array,
 *        modifying it in place
 *
 * Iterates left-to-right. Every element is always processed — there is no
 * short-circuit. Original values are overwritten; there is no way to recover
 * them after the call. If the original data must be preserved, use algo_map
 * with a separate output buffer instead.
 *
 * Empty input (len == 0) is valid — the function returns immediately without
 * calling fn.
 *
 * @param base      Pointer to first element (borrowed, read-write)
 * @param len       Number of elements to process (0 is valid — no-op)
 * @param elem_size Size in bytes of each element (must be > 0)
 * @param fn        In-place transformation function (borrowed)
 * @param ctx       Optional context passed to fn (borrowed, may be NULL)
 *
 * @pre base      != NULL, unless len == 0 — triggers require_msg
 * @pre fn        != NULL — triggers require_msg
 * @pre elem_size >  0    — triggers require_msg
 *
 * @post base[i] = fn(base[i]) for all i in [0, len)
 * @post Original values are lost (overwritten)
 * @post No allocations performed
 *
 * Performance:
 * - Time:  O(n) — exactly n calls to fn
 * - Space: O(1) — no allocation
 */
/*@
    requires algo_span(base, len, elem_size);
    requires len == 0 || \valid((char*)base + (0 .. len * elem_size - 1));
    requires CANON_WP_MAP_INPLACE_IS_(fn, elem_size);
    assigns ((char*)base)[0 .. len * elem_size - 1];
    ensures mapped: algo_mapped{Pre, Post}((char*)base, elem_size, (char*)base, elem_size, (char*)ctx, len);
 */
ALGO_MAP_LINKAGE void algo_map_inplace(
    borrowed(void*)                 base,
    usize                           len,
    usize                           elem_size,
    borrowed(algo_map_inplace_fn)   fn,
    borrowed(void*)                 ctx)
{
    require_msg((base != NULL) || (len == 0u), "algo_map_inplace: base cannot be NULL");
    require_msg(fn        != NULL, "algo_map_inplace: fn cannot be NULL");
    require_msg(elem_size >  0u,    "algo_map_inplace: elem_size must be > 0");

    /*@ loop invariant 0 <= i <= len;
        loop invariant rest: algo_same{Pre, Here}((char*)base, i, len, elem_size);
        loop invariant mapped: algo_mapped{Pre, Here}((char*)base, elem_size, (char*)base, elem_size, (char*)ctx, i);
        loop assigns i, ((char*)base)[0 .. len * elem_size - 1];
        loop variant len - i;
     */
    for (usize i = 0; i < len; i++) {
        void* elem = ptr_elem(base, i, elem_size);
        /*@ assert slot: 0 <= i * elem_size && i * elem_size + elem_size <= len * elem_size; */
        /*@ assert as_first: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)base + i * elem_size, (char*)base + i * elem_size, elem_size)); */
        /*@ ghost Call: ; */
        /*@ calls algo_any_map_inplace; */
        fn(elem, ctx);
        /*@ assert made: CANON_WP_SAYS_(algo_made{Pre, Here}((char*)base + i * elem_size, (char*)base + i * elem_size, (char*)ctx, elem_size)); */
        /*@ assert low: CANON_WP_SAYS_(algo_unchanged{Call, Here}((char*)base, 0 * elem_size, i * elem_size)); */
        /*@ assert high: CANON_WP_SAYS_(algo_unchanged{Call, Here}((char*)base, (i + 1) * elem_size, len * elem_size)); */
        /*@ assert before: CANON_WP_SAYS_(algo_same{Call, Here}((char*)base, 0, i, elem_size)); */
        /*@ assert after: CANON_WP_SAYS_(algo_same{Call, Here}((char*)base, i + 1, len, elem_size)); */
        /*@ assert old: CANON_WP_SAYS_(algo_mapped{Pre, Here}((char*)base, elem_size, (char*)base, elem_size, (char*)ctx, i)); */
    }
}
