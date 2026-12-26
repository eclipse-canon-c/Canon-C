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
 * @file find_impl.h
 * @brief Pure implementation logic for Canon-C find
 *
 * This file contains the function body for algo_find() only.
 * algo_find() returns bool — it has no dependency on option.h.
 * The option-returning slice variants (DEFINE_ALGO_FIND) live in
 * find.h as a macro and are not part of the linkage-controlled impl.
 *
 * Do NOT include this file directly. Include find.h (header-only) or
 * use find_decl.h + find_defn.h for separate compilation.
 *
 * Algorithm: linear search with short-circuit
 * ────────────────────────────────────────────────────────────────────────────
 * algo_find scans left-to-right and returns on the first element for which
 * pred returns true. Both out_index and out_elem are optional output
 * parameters — pass NULL to ignore either. On no match, neither output
 * parameter is written.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * find_impl.h includes only:
 *   - find_mangle.h
 *   - core/primitives/types.h
 *   - core/primitives/contract.h
 *   - core/primitives/compare.h
 *   - core/primitives/ptr.h
 *   - core/memory.h
 *   - core/ownership.h
 *
 * No semantics/ dependency — option.h is not needed here.
 *
 * @sa find.h       — user-facing entry point (include this)
 * @sa find_mangle.h — name conventions
 * @sa find_decl.h  — forward declarations for separate compilation
 * @sa find_defn.h  — definitions for separate compilation
 */

/* ============================================================================
 * Guard: this file must be included with a linkage specifier set
 * ========================================================================= */
#ifndef ALGO_FIND_LINKAGE
    #error "find_impl.h must not be included directly. Include find.h instead."
#endif

#include "find_mangle.h"

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/primitives/compare.h"
#include "core/primitives/ptr.h"
#include "core/memory.h"
#include "core/ownership.h"

/* ============================================================================
 * algo_find — linear search with short-circuit, optional output params
 * ========================================================================= */

/**
 * @brief Finds the first element in a flat array satisfying the predicate
 *
 * Performs a left-to-right linear scan. Stops immediately on the first
 * element for which pred returns true. Both output parameters are optional
 * — pass NULL for either to ignore that output.
 *
 * On no match, neither out_index nor out_elem is written.
 *
 * @param base      Pointer to first element (borrowed, read-only)
 * @param len       Number of elements (0 is valid — returns false)
 * @param elem_size Size of each element in bytes (must be > 0)
 * @param pred      Predicate — return true on match (borrowed)
 * @param ctx       Optional context passed to pred (borrowed, may be NULL)
 * @param out_index Optional — receives index of first match (borrowed, may be NULL)
 * @param out_elem  Optional — receives const pointer to match (borrowed, may be NULL)
 *
 * @return true if a match was found, false otherwise
 *
 * @pre base != NULL, unless len == 0 — triggers require_msg
 * @pre pred != NULL      — triggers require_msg
 * @pre elem_size > 0     — triggers require_msg
 *
 * Performance:
 * - Time best:  O(1) — len == 0 (immediate false), or first element matches
 *                       (one pred call, immediate return)
 * - Time worst: O(n) — no element matches pred (full scan, n = len)
 * - Time avg:   O(k) where k = index of first match + 1
 * - Space:      O(1) — no heap allocation, no recursion, constant stack frame
 * - Pred calls: 0 (len == 0) to n (no match); stops on first match;
 *                pred is never called with a NULL elem pointer
 * - Outputs:    out_index and out_elem are optional (NULL skips the write);
 *                neither is written on no match — always check the bool return
 */
/*@
    requires algo_span(base, len, elem_size);
    requires len == 0 || \valid_read((char*)base + (0 .. len * elem_size - 1));
    requires CANON_WP_PRED_IS_(pred);
    requires out_index == \null || \valid(out_index);
    requires out_elem == \null || \valid(out_elem);
    requires out_index == \null || out_elem == \null || \separated(out_index, out_elem);
    assigns *out_index, *out_elem;
    behavior found:
      assumes \exists integer j; 0 <= j < len && algo_matches(pred, algo_at(base, j, elem_size), (char*)ctx);
      ensures \result == \true;
      ensures out_index != \null ==> 0 <= *out_index < len;
      ensures out_index != \null ==> algo_matches{Pre}(pred, algo_at(base, *out_index, elem_size), (char*)ctx);
      ensures out_index != \null ==> \forall integer j; 0 <= j < *out_index ==>
              !algo_matches{Pre}(pred, algo_at(base, j, elem_size), (char*)ctx);
    behavior none:
      assumes \forall integer j; 0 <= j < len ==> !algo_matches(pred, algo_at(base, j, elem_size), (char*)ctx);
      assigns \nothing;
      ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
ALGO_FIND_LINKAGE bool algo_find(
    borrowed(const void*)   base,
    usize                   len,
    usize                   elem_size,
    borrowed(algo_pred_fn)  pred,
    borrowed(void*)         ctx,
    borrowed(usize*)        out_index,
    borrowed(const void**)  out_elem)
{
    require_msg((base != NULL) || (len == 0u), "algo_find: base cannot be NULL");
    require_msg(pred      != NULL, "algo_find: pred cannot be NULL");
    require_msg(elem_size >  0u,    "algo_find: elem_size must be > 0");

    if (len == 0u) { return false; }

    /*@ loop invariant 0 <= i <= len;
        loop invariant \forall integer j; 0 <= j < i ==> !algo_matches(pred, algo_at(base, j, elem_size), (char*)ctx);
        loop assigns i;
        loop variant len - i;
     */
    for (usize i = 0; i < len; i++) {
        const void* elem = ptr_elem_const(base, i, elem_size);
        /*@ calls algo_any_pred; */
        if (pred(elem, ctx)) {
            /*@ assert hit: 0 <= i < len && CANON_WP_SAYS_(algo_matches(pred, algo_at(base, i, elem_size), (char*)ctx)); */
            if (out_index != NULL) { *out_index = i; }
            if (out_elem != NULL) {
                /* Copied, not assigned: ALGO_FIND_TYPED gives the address of
                   a const Type*, and C does not let a const void* be stored
                   in one. */
                void* const slot = out_elem;
                mem_copy(slot, &elem, sizeof(elem));
            }
            return true;
        }
    }
    return false;
}
