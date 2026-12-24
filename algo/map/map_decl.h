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
 * @file map_decl.h
 * @brief Forward declarations for Canon-C map (separate compilation support)
 *
 * Include this in headers that reference algo_map or algo_map_inplace without
 * needing full definitions. Pair with map_defn.h in exactly one .c file to
 * generate the actual implementations.
 *
 * Typical separate-compilation workflow:
 * ────────────────────────────────────────────────────────────────────────────
 * In your header (e.g. my_module.h):
 * ```c
 * #include "algo/map/map_decl.h"
 * ```
 *
 * In your implementation unit (e.g. my_module.c):
 * ```c
 * #include "algo/map/map_defn.h"
 * ```
 *
 * For header-only usage with static linkage, use map.h directly. Included
 * after this file, map.h adds its macros to the functions declared here
 * and makes none of its own.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * map_decl.h may be included from any layer that needs to reference
 * algo_map or algo_map_inplace. It generates extern declarations, not
 * definitions. The function pointer types (algo_map_fn, algo_map_inplace_fn)
 * are also declared here so callers can form correct function pointers without
 * including the full implementation.
 *
 * @sa map.h       — header-only entry point (includes everything)
 * @sa map_defn.h  — generates definitions (include in exactly one .c)
 * @sa map_impl.h  — pure logic (included by defn, do not include directly)
 */
#ifndef CANON_ALGO_MAP_DECL_H
#define CANON_ALGO_MAP_DECL_H

#include "map_mangle.h"

#include "core/primitives/types.h"
#include "core/ownership.h"

/* ============================================================================
 * Function pointer types (declared here for consumers of map_decl.h)
 *
 * map_impl.h gives the same two, under the same guard: a module's .c file
 * includes both, its own header's map_decl.h and map_defn.h, and C99 allows
 * a typedef once (API-004).
 * ========================================================================= */
#ifndef CANON_ALGO_MAP_FN_DEFINED
#define CANON_ALGO_MAP_FN_DEFINED

/**
 * @brief Transformation function for algo_map (cross-type)
 *
 * @param out Writable pointer to the output element slot (borrowed)
 * @param in  Read-only pointer to the input element (borrowed)
 * @param ctx The context given to algo_map (borrowed, may be NULL)
 *
 * @sa map_impl.h for full documentation
 */
typedef void (*algo_map_fn)(void* out, const void* in, void* ctx);

/**
 * @brief Transformation function for algo_map_inplace (same-type)
 *
 * @param elem Writable pointer to the element (borrowed)
 * @param ctx  The context given to algo_map_inplace (borrowed, may be NULL)
 *
 * @sa map_impl.h for full documentation
 */
typedef void (*algo_map_inplace_fn)(void* elem, void* ctx);

#endif /* CANON_ALGO_MAP_FN_DEFINED */

/* ============================================================================
 * External function declarations
 * ========================================================================= */

/* In C++ not after map.h, whose functions are the file's own: C's linkage
 * would contradict them (VERIFY-335). */
#if !defined(__cplusplus) || !defined(CANON_ALGO_MAP_H)
CANON_C_BEGIN_

/**
 * @brief Applies a transformation to each element of an input array,
 *        writing results into a separate output array
 *
 * @param out           Pointer to first output element (borrowed, writable)
 * @param in            Pointer to first input element (borrowed, read-only)
 * @param len           Number of elements to process (0 is valid — no-op)
 * @param out_elem_size Size in bytes of each output element (must be > 0)
 * @param in_elem_size  Size in bytes of each input element (must be > 0)
 * @param fn            Transformation function (borrowed)
 * @param ctx           Optional context passed to fn (borrowed, may be NULL)
 *
 * @sa map.h for full documentation
 */
extern void algo_map(
    borrowed(void*)         out,
    borrowed(const void*)   in,
    usize                   len,
    usize                   out_elem_size,
    usize                   in_elem_size,
    borrowed(algo_map_fn)   fn,
    borrowed(void*)         ctx);

/**
 * @brief Applies a transformation to each element of an array in place
 *
 * @param base      Pointer to first element (borrowed, read-write)
 * @param len       Number of elements to process (0 is valid — no-op)
 * @param elem_size Size in bytes of each element (must be > 0)
 * @param fn        In-place transformation function (borrowed)
 * @param ctx       Optional context passed to fn (borrowed, may be NULL)
 *
 * @sa map.h for full documentation
 */
extern void algo_map_inplace(
    borrowed(void*)                 base,
    usize                           len,
    usize                           elem_size,
    borrowed(algo_map_inplace_fn)   fn,
    borrowed(void*)                 ctx);

CANON_C_END_
#endif

#endif /* CANON_ALGO_MAP_DECL_H */
