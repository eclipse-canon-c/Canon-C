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
 * @file fold_impl.h
 * @brief Implementation support for Canon-C fold
 *
 * fold is architecturally different from any_all, filter, and find.
 * The core fold operation is macro-based at all three levels — there is
 * no single linkage-controlled function that covers all types. The typed
 * accumulator and element types are caller-determined at the macro call site.
 *
 * fold_impl.h therefore has nothing of its own: it includes fold_decl.h,
 * for result_bool_Error, which the fallible fold needs. The macro interfaces
 * (ALGO_FOLD, ALGO_FOLD_RESULT, DEFINE_ALGO_FOLD) live entirely in fold.h.
 *
 * ALGO_FOLD_RESULT is a do-while macro with an explicit out-result parameter
 * rather than a helper function with unsafe function pointer casts. This
 * avoids undefined behavior from casting typed fold functions (e.g.
 * result_bool_Error (*)(int*, const int*, void*)) to untyped void* function
 * pointers.
 *
 * Do NOT include this file directly. Include fold.h (header-only) or
 * use fold_decl.h + fold_defn.h for separate compilation.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * fold_impl.h includes only:
 *   - fold_mangle.h
 *   - fold_decl.h
 *   - core/primitives/types.h
 *   - core/primitives/contract.h
 *   - core/ownership.h
 *
 * @sa fold.h       — user-facing entry point (include this)
 * @sa fold_mangle.h — name conventions
 * @sa fold_decl.h  — forward declarations for separate compilation
 * @sa fold_defn.h  — definitions for separate compilation
 */

/* ============================================================================
 * Guard: this file must be included with a linkage specifier set
 * ========================================================================= */
#ifndef ALGO_FOLD_LINKAGE
    #error "fold_impl.h must not be included directly. Include fold.h instead."
#endif

#include "fold_mangle.h"
#include "fold_decl.h"

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/ownership.h"
