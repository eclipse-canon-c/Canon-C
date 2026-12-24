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
 * @file fold_decl.h
 * @brief Forward declarations for Canon-C fold (separate compilation support)
 *
 * fold is architecturally macro-based — there is no single linkage-controlled
 * function at the generic level. This file exists for architectural consistency
 * with the 5-file pattern used across all algo/ modules.
 *
 * It provides result_bool_Error, the type a fallible fold function returns,
 * and its functions, to any translation unit that names them without including
 * the full fold.h: a header that declares such a function, for one.
 *
 * For the macros and the slice functions, include fold.h, which includes this
 * file; the two may stand in one file, in either order.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * fold_decl.h may be included from any layer that uses fold types.
 *
 * @sa fold.h       — header-only entry point (include this for full API)
 * @sa fold_defn.h  — definitions for separate compilation
 * @sa fold_impl.h  — includes this file (for fold.h and defn)
 */
#ifndef CANON_ALGO_FOLD_DECL_H
#define CANON_ALGO_FOLD_DECL_H

#include "fold_mangle.h"

#include "core/primitives/types.h"
#include "semantics/error.h"
#include "semantics/result/result.h"
#include "core/ownership.h"

/*
 * Ensure result_bool_Error is available to any translation unit that
 * includes fold_decl.h. Guarded by CANON_RESULT_BOOL_ERROR_DEFINED so the
 * type is instantiated exactly once per translation unit no matter how
 * many canon headers a user combines — CANON_RESULT declares a struct
 * tag, and a second declaration in the same TU is a redefinition error.
 */
#ifndef CANON_RESULT_BOOL_ERROR_DEFINED
#define CANON_RESULT_BOOL_ERROR_DEFINED
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
CANON_RESULT(_Bool, Error)
#endif /* CANON_RESULT_BOOL_ERROR_DEFINED */

/*
 * result_bool_Error, the name the fold's functions use. CANON_RESULT pastes
 * the word it is given: _Bool in every standard, where bool is a macro for it
 * in C99 to C17 and a word of its own in C23 (VERIFY-044). util/log/log.h has
 * the same names, under the same guard.
 */
#ifndef CANON_RESULT_BOOL_ERROR_COMPAT
#define CANON_RESULT_BOOL_ERROR_COMPAT
typedef result__Bool_Error result_bool_Error;
#define result_bool_Error_ok         result__Bool_Error_ok
#define result_bool_Error_err        result__Bool_Error_err
#define result_bool_Error_is_ok      result__Bool_Error_is_ok
#define result_bool_Error_is_err     result__Bool_Error_is_err
#define result_bool_Error_get_ok     result__Bool_Error_get_ok
#define result_bool_Error_get_err    result__Bool_Error_get_err
#define result_bool_Error_unwrap     result__Bool_Error_unwrap
#define result_bool_Error_unwrap_err result__Bool_Error_unwrap_err
#define result_bool_Error_unwrap_or  result__Bool_Error_unwrap_or
#define result_bool_Error_expect     result__Bool_Error_expect
#define result_bool_Error_map        result__Bool_Error_map
#define result_bool_Error_map_err    result__Bool_Error_map_err
#define result_bool_Error_and_then   result__Bool_Error_and_then
#define result_bool_Error_or_else    result__Bool_Error_or_else
#define result_bool_Error_and        result__Bool_Error_and
#define result_bool_Error_or         result__Bool_Error_or
#define result_bool_Error_eq         result__Bool_Error_eq
#endif /* CANON_RESULT_BOOL_ERROR_COMPAT */

#endif /* CANON_ALGO_FOLD_DECL_H */
