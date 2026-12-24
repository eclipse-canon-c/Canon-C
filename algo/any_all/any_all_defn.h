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
 * @file any_all_defn.h
 * @brief Generates any_all function definitions for separate compilation
 *
 * Include this in exactly ONE .c file to produce external linkage
 * definitions for algo_any and algo_all. All other translation units
 * should include any_all_decl.h (for declarations) or any_all.h
 * (for header-only static-inline usage).
 *
 * Example (any_all.c):
 * ────────────────────────────────────────────────────────────────────────────
 * ```c
 * #include "algo/any_all/any_all_defn.h"
 * ```
 *
 * That is all that is needed. No macros to set — this file handles linkage.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * any_all_defn.h is included from .c files only. It pulls in any_all_impl.h
 * with ALGO_ANY_ALL_LINKAGE set to external linkage, C's in C++ too.
 *
 * NOTE: This file has no include guard. A second inclusion in one .c file
 * would define the functions twice, and the compiler says so.
 *
 * @sa any_all_decl.h  — pair this with decl.h in headers
 * @sa any_all.h       — use this instead for header-only static-inline usage
 * @sa any_all_impl.h  — the actual logic (do not include directly)
 */

#include "any_all_decl.h"   /* the definitions are checked against it */

/*
 * Set linkage to external (no static, no inline) before impl generates code.
 * any_all_impl.h uses ALGO_ANY_ALL_LINKAGE as the function specifier.
 */
#define ALGO_ANY_ALL_LINKAGE CANON_C_LINKAGE_   /* external linkage */
#include "any_all_impl.h"
/*
 * any_all_impl.h checks for ALGO_ANY_ALL_LINKAGE and errors if absent.
 * We set it here before including, so the check passes.
 * Undefine after so re-includes from other sources are not confused.
 */
#undef ALGO_ANY_ALL_LINKAGE
