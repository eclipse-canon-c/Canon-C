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
 * @file search_decl.h
 * @brief Forward declarations for Canon-C search (separate compilation support)
 *
 * Include this in headers that reference any search function without
 * needing full definitions. Pair with search_defn.h in exactly one .c
 * file to generate the actual implementations.
 *
 * Typical separate-compilation workflow:
 * ────────────────────────────────────────────────────────────────────────────
 * In your header (e.g. my_module.h):
 * ```c
 * #include "algo/search/search_decl.h"
 * ```
 *
 * In your implementation unit (e.g. my_module.c):
 * ```c
 * #include "algo/search/search_defn.h"
 * ```
 *
 * For header-only usage with static linkage, use search.h directly. Included
 * after this file, search.h adds its macros to the functions declared here
 * and makes none of its own.
 *
 * Note: algo_lower_bound_ is an internal helper and is NOT declared
 * here. It is always translation-unit-local and never part of the public API.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * search_decl.h may be included from any layer that needs to reference
 * search functions. It generates extern declarations, not definitions.
 *
 * @sa search.h       — header-only entry point (includes everything)
 * @sa search_defn.h  — generates definitions (include in exactly one .c)
 * @sa search_impl.h  — pure logic (included by defn, do not include directly)
 */
#ifndef CANON_ALGO_SEARCH_DECL_H
#define CANON_ALGO_SEARCH_DECL_H

#include "search_mangle.h"

#include "core/primitives/types.h"
#include "core/primitives/sizes.h"
#include "core/primitives/compare.h"
#include "core/ownership.h"
#include "semantics/option/option.h"

/* ============================================================================
 * option_usize — an index, or None (API-004)
 *
 * Shared with data/bitset.h and util/str/str_view.h, under their guard: a
 * program that makes option_usize itself first defines
 * CANON_OPTION_USIZE_DEFINED too.
 * ========================================================================= */
#ifndef CANON_OPTION_USIZE_DEFINED
#define CANON_OPTION_USIZE_DEFINED
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
CANON_OPTION(usize)
#endif

/* ============================================================================
 * External function declarations
 * ========================================================================= */

/* In C++ not after search.h, whose functions are the file's own: C's linkage
 * would contradict them (VERIFY-335). */
#if !defined(__cplusplus) || !defined(CANON_ALGO_SEARCH_H)
CANON_C_BEGIN_

/**
 * @brief Returns the first index where array[i] >= key (insertion point)
 *
 * @sa search.h for full documentation
 */
extern usize algo_lower_bound(
    borrowed(const void*)   array,
    usize                   len,
    usize                   elem_size,
    borrowed(const void*)   key,
    borrowed(algo_cmp_fn)   cmp,
    borrowed(void*)         ctx);

/**
 * @brief Returns the first index where array[i] > key
 *
 * @sa search.h for full documentation
 */
extern usize algo_upper_bound(
    borrowed(const void*)   array,
    usize                   len,
    usize                   elem_size,
    borrowed(const void*)   key,
    borrowed(algo_cmp_fn)   cmp,
    borrowed(void*)         ctx);

/**
 * @brief Returns the index of the first exact match, or None
 *
 * @sa search.h for full documentation
 */
extern option_usize algo_find_sorted(
    borrowed(const void*)   array,
    usize                   len,
    usize                   elem_size,
    borrowed(const void*)   key,
    borrowed(algo_cmp_fn)   cmp,
    borrowed(void*)         ctx);

/**
 * @brief Returns true if an element equal to key exists in the sorted array
 *
 * @sa search.h for full documentation
 */
extern bool algo_binary_search(
    borrowed(const void*)   array,
    usize                   len,
    usize                   elem_size,
    borrowed(const void*)   key,
    borrowed(algo_cmp_fn)   cmp,
    borrowed(void*)         ctx);

/**
 * @brief Writes the range [lower, upper) of all elements equal to key
 *        into out_range[2]
 *
 * @sa search.h for full documentation
 */
extern void algo_equal_range(
    borrowed(const void*)   array,
    usize                   len,
    usize                   elem_size,
    borrowed(const void*)   key,
    borrowed(algo_cmp_fn)   cmp,
    borrowed(void*)         ctx,
    usize                   out_range[2]);

CANON_C_END_
#endif

#endif /* CANON_ALGO_SEARCH_DECL_H */
