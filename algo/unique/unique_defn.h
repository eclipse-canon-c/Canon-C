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
 * @file unique_defn.h
 * @brief Generates the unique function definition for separate compilation
 *
 * Include this in exactly ONE .c file to produce an external linkage
 * definition for algo_unique. All other translation units should include
 * unique_decl.h (for the declaration) or unique.h (for header-only
 * static-inline usage).
 *
 * Example (unique.c):
 * ────────────────────────────────────────────────────────────────────────────
 * ```c
 * #include "algo/unique/unique_defn.h"
 * ```
 *
 * That is all that is needed. No macros to set — this file handles linkage.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * unique_defn.h is included from .c files only. It pulls in unique_impl.h
 * with ALGO_UNIQUE_LINKAGE set to external linkage, C's in C++ too.
 *
 * NOTE: This file has no include guard. A second inclusion in one .c file
 * would define the function twice, and the compiler says so.
 *
 * @sa unique_decl.h  — pair this with decl.h in headers
 * @sa unique.h       — use this instead for header-only static-inline usage
 * @sa unique_impl.h  — the actual logic (do not include directly)
 */

#include "unique_decl.h"   /* the definition is checked against it */

/*
 * Set linkage to external (no static, no inline) before impl generates code.
 * unique_impl.h uses ALGO_UNIQUE_LINKAGE as the function specifier.
 */
#define ALGO_UNIQUE_LINKAGE CANON_C_LINKAGE_   /* external linkage */

#include "unique_impl.h"

/*
 * unique_impl.h checks for ALGO_UNIQUE_LINKAGE and errors if absent.
 * We set it here before including, so the check passes.
 * Undefine after so re-includes from other sources are not confused.
 */
#undef ALGO_UNIQUE_LINKAGE
