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
 * @file filter_impl.h
 * @brief Pure implementation logic for Canon-C filter
 *
 * This file contains the function body for algo_filter().
 * It has zero naming assumptions — the linkage specifier comes from
 * ALGO_FILTER_LINKAGE set by the includer.
 * Do NOT include this file directly. Include filter.h (header-only) or
 * use filter_decl.h + filter_defn.h for separate compilation.
 *
 * Algorithm: linear scan with selective copy
 * ────────────────────────────────────────────────────────────────────────────
 * algo_filter iterates all input elements left-to-right. For each element
 * where pred returns true, it copies the element into the output buffer.
 * Stops writing when the output buffer is full (but also stops scanning —
 * there is no benefit to continuing once the output is saturated).
 * Relative order of matching elements is always preserved.
 *
 * In place:
 * ────────────────────────────────────────────────────────────────────────────
 * out may be base itself: written is never above i, so that an element is
 * written where it was read, or before it. Where it was read it is not
 * copied: mem_copy refuses a region that overlaps itself.
 *
 * Truncation behavior:
 * ────────────────────────────────────────────────────────────────────────────
 * When the output buffer fills before all input is consumed, the function
 * stops immediately and returns out_cap. The caller can detect truncation
 * by comparing the return value to out_cap — if equal, more elements may
 * have matched beyond the buffer. If a full count of matching elements is
 * needed without truncation, provide an output buffer at least as large as
 * the input.
 *
 * Parameter ordering:
 * ────────────────────────────────────────────────────────────────────────────
 * algo_filter follows the C standard library convention of destination-first
 * (same as memcpy, algo_map, and memmove). The output buffer and its capacity
 * precede the input buffer and its length. This is consistent across all
 * Canon-C algo/ functions that produce output into a separate buffer.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * filter_impl.h includes only:
 *   - filter_mangle.h
 *   - core/primitives/types.h
 *   - core/primitives/contract.h
 *   - core/primitives/compare.h
 *   - core/primitives/ptr.h
 *   - core/memory.h
 *   - core/ownership.h
 *
 * @sa filter.h       — user-facing entry point (include this)
 * @sa filter_mangle.h — name conventions
 * @sa filter_decl.h  — forward declarations for separate compilation
 * @sa filter_defn.h  — definitions for separate compilation
 */

/* ============================================================================
 * Guard: this file must be included with a linkage specifier set
 * ========================================================================= */
#ifndef ALGO_FILTER_LINKAGE
    #error "filter_impl.h must not be included directly. Include filter.h instead."
#endif

#include "filter_mangle.h"

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/primitives/compare.h"
#include "core/primitives/ptr.h"
#include "core/memory.h"
#include "core/ownership.h"

/* ============================================================================
 * algo_filter — selective copy into caller-provided output buffer
 * ========================================================================= */

/**
 * @brief Filters a flat array into a caller-provided output buffer
 *
 * Iterates all input elements left-to-right. Copies each element for which
 * pred returns true into out. Stops as soon as out_cap elements have been
 * written — does not continue scanning after the output is full.
 *
 * Relative order of matching elements is preserved (stable).
 *
 * Truncation detection: if the return value equals out_cap, the output
 * may be truncated — additional matching elements may exist beyond what
 * was written. To guarantee no truncation, provide out_cap >= in_len.
 *
 * Parameter order follows the C standard library destination-first convention
 * (memcpy, algo_map): output buffer first, then input buffer.
 *
 * @param out       Caller-provided output buffer (borrowed, writable; may be
 *                  base)
 * @param out_cap   Maximum elements out can hold (0 is valid — returns 0)
 * @param base      Pointer to first input element (borrowed, read-only)
 * @param len       Number of input elements (0 is valid — returns 0)
 * @param elem_size Size of each element in bytes (must be > 0)
 * @param pred      Predicate — return true to keep element (borrowed)
 * @param ctx       Optional context passed to pred (borrowed, may be NULL)
 *
 * @return Number of elements written to out (0 .. out_cap)
 *
 * @pre out  != NULL, unless out_cap == 0 — triggers require_msg
 * @pre base != NULL, unless len == 0     — triggers require_msg
 * @pre pred != NULL      — triggers require_msg
 * @pre elem_size > 0     — triggers require_msg
 * @pre out is base, or does not overlap it: another overlap loses elements
 *      not yet read
 *
 * Performance:
 * - Time best:  O(1) — len == 0 or out_cap == 0 (immediate return before
 *                       any iteration)
 * - Time worst: O(n) — all n elements checked, where the output does not
 *                       fill before the last; stops where it does
 * - Space:      O(1) — no heap allocation, no recursion, constant stack
 *                       frame regardless of len or out_cap
 * - Pred calls: 0 (len == 0 or out_cap == 0) to n (all elements checked);
 *                       stops calling pred once out_cap matches are written;
 *                       pred is never called with a NULL elem pointer
 * - Copies:     at most min(matching_elements, out_cap) element copies;
 *                       each copy is elem_size bytes via mem_copy; none
 *                       for an element that stays in its place
 * - Stability:  relative order of matching elements is always preserved
 */
/*@
    requires algo_span(base, len, elem_size) && algo_span(out, out_cap, elem_size);
    requires len == 0 || \valid_read((char*)base + (0 .. len * elem_size - 1));
    requires out_cap == 0 || \valid((char*)out + (0 .. out_cap * elem_size - 1));
    requires out == base ||
             \separated((char*)out + (0 .. out_cap * elem_size - 1), (char*)base + (0 .. len * elem_size - 1));
    requires CANON_WP_PRED_IS_(pred);
    assigns ((char*)out)[0 .. out_cap * elem_size - 1];
    ensures \result <= len && \result <= out_cap;
    ensures kept: algo_kept{Pre, Post}((char*)base, len, (char*)out, \result, elem_size);
 */
ALGO_FILTER_LINKAGE usize algo_filter(
    borrowed(void*)        out,
    usize                  out_cap,
    borrowed(const void*)  base,
    usize                  len,
    usize                  elem_size,
    borrowed(algo_pred_fn) pred,
    borrowed(void*)        ctx)
{
    require_msg((out  != NULL) || (out_cap == 0u), "algo_filter: out cannot be NULL");
    require_msg((base != NULL) || (len == 0u), "algo_filter: base cannot be NULL");
    require_msg(pred      != NULL, "algo_filter: pred cannot be NULL");
    require_msg(elem_size >  0u,    "algo_filter: elem_size must be > 0");

    if ((len == 0u) || (out_cap == 0u)) { return 0u; }

    usize written = 0;
    /*@ loop invariant 0 <= written <= i <= len && written < out_cap;
        loop invariant rest: algo_same{Pre, Here}((char*)base, i, len, elem_size);
        loop invariant kept: algo_kept{Pre, Here}((char*)base, i, (char*)out, written, elem_size);
        loop assigns i, written, ((char*)out)[0 .. out_cap * elem_size - 1];
        loop variant len - i;
     */
    for (usize i = 0; i < len; i++) {
        const void* elem = ptr_elem_const(base, i, elem_size);
        /*@ calls algo_any_pred; */
        if (pred(elem, ctx)) {
            void* slot = ptr_elem(out, written, elem_size);
            /*@ assert in_out: 0 <= written * elem_size && written * elem_size + elem_size <= out_cap * elem_size; */
            /*@ assert in_base: i * elem_size + elem_size <= len * elem_size; */
            /*@ assert apart: written < i ==> written * elem_size + elem_size <= i * elem_size; */
            /*@ assert elem_at: (char*)elem == (char*)base + i * elem_size; */
            /*@ assert slot_at: (char*)slot == (char*)out + written * elem_size; */
            /*@ assert unread: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)base + i * elem_size, (char*)base + i * elem_size, elem_size)); */
            /*@ assert past: written * elem_size + elem_size <= (i + 1) * elem_size; */
            /*@ assert there: slot != \null && elem != \null; */
            /*@ ghost Copy: ; */
            if (slot != elem) { mem_copy(slot, elem, elem_size); }
            /*@ assert moved: CANON_WP_SAYS_(algo_copied{Copy, Here}((char*)base + i * elem_size, (char*)out + written * elem_size, elem_size)); */
            /*@ assert this_one: CANON_WP_SAYS_(algo_copied{Pre, Here}((char*)base + i * elem_size, (char*)out + written * elem_size, elem_size)); */
            /*@ assert low: CANON_WP_SAYS_(algo_unchanged{Copy, Here}((char*)out, 0 * elem_size, written * elem_size)); */
            /*@ assert high: CANON_WP_SAYS_(algo_unchanged{Copy, Here}((char*)base, (i + 1) * elem_size, len * elem_size)); */
            /*@ assert before: CANON_WP_SAYS_(algo_same{Copy, Here}((char*)out, 0, written, elem_size)); */
            /*@ assert after: CANON_WP_SAYS_(algo_same{Copy, Here}((char*)base, i + 1, len, elem_size)); */
            /*@ assert old: CANON_WP_SAYS_(algo_kept{Pre, Here}((char*)base, i, (char*)out, written, elem_size)); */
            /*@ assert now: CANON_WP_SAYS_(algo_kept{Pre, Here}((char*)base, i + 1, (char*)out, written + 1, elem_size)); */
            /*@ assert full: CANON_WP_SAYS_(algo_kept{Pre, Here}((char*)base, len, (char*)out, written + 1, elem_size)); */
            written++;
            if (written >= out_cap) { break; } /* output full — stop */
        }
    }
    return written;
}
