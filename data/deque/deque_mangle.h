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

#ifndef CANON_DATA_DEQUE_MANGLE_H
#define CANON_DATA_DEQUE_MANGLE_H

/**
 * @file deque_mangle.h
 * @brief Name mangling conventions for the Canon-C deque module
 *
 * Defines all identifier-generation macros used by deque_decl.h and deque_defn.h.
 * Every generated name in the deque module derives from exactly one macro here,
 * making the entire naming scheme overridable in one place.
 *
 * Core ideas:
 * ────────────────────────────────────────────────────────────────────────────
 * - Single source of truth for all deque identifiers
 * - Every macro is individually overridable via #ifndef guards
 * - Override before including this file to rename types or functions
 * - No logic here — pure token generation only
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Requires C99 or later (token pasting via ##)
 * - No includes required — pure preprocessor
 *
 * Override example — another name for the type (each function has a macro of its
 * own, and keeps its name until that is defined too):
 * ```c
 * #define MANGLE_DEQUE_TYPE(type)  myproject_deque_##type
 * #include "semantics/option/option.h"
 * #include "data/deque/deque_defn.h"
 * CANON_OPTION(int)
 * DEFINE_DEQUE(static inline, int)
 * // myproject_deque_int d; deque_int_init(&d, buf, 64);
 * ```
 *
 * @sa deque_decl.h, deque_defn.h, deque.h
 */

/* ════════════════════════════════════════════════════════════════
   Type and struct tag names
   ════════════════════════════════════════════════════════════════ */

/**
 * @brief Name of the deque type for a given element type
 *
 * Default: deque_##type
 * Example: MANGLE_DEQUE_TYPE(int) → deque_int
 */
#ifndef MANGLE_DEQUE_TYPE
    #define MANGLE_DEQUE_TYPE(type)                 deque_##type
#endif

/**
 * @brief Struct tag for the deque type
 *
 * Default: deque_##type##_s
 */
#ifndef MANGLE_DEQUE_STRUCT_TAG
    #define MANGLE_DEQUE_STRUCT_TAG(type)           deque_##type##_s
#endif

/* ════════════════════════════════════════════════════════════════
   Option integration names
   ════════════════════════════════════════════════════════════════ */

/**
 * @brief Name of the Option type for a given element type
 *
 * Default: the name option.h gives it, MANGLE_OPTION_TYPE(type)
 * Example: MANGLE_DEQUE_OPTION_TYPE(int) → option_int
 *
 * Used by: IMPL_DEQUE_POP_FRONT_OPTION, IMPL_DEQUE_POP_BACK_OPTION,
 *          IMPL_DEQUE_PEEK_FRONT_OPTION, IMPL_DEQUE_PEEK_BACK_OPTION,
 *          and DECLARE_DEQUE extern signatures.
 */
#ifndef MANGLE_DEQUE_OPTION_TYPE
    #define MANGLE_DEQUE_OPTION_TYPE(type)          MANGLE_OPTION_TYPE(type)
#endif

/**
 * @brief Name of the Option Some constructor for a given element type
 *
 * Default: the name option.h gives it, MANGLE_OPTION_SOME(type)
 * Example: MANGLE_DEQUE_OPTION_SOME(int) → option_int_some
 *
 * Used by: IMPL_DEQUE_POP_FRONT_OPTION, IMPL_DEQUE_POP_BACK_OPTION,
 *          IMPL_DEQUE_PEEK_FRONT_OPTION, IMPL_DEQUE_PEEK_BACK_OPTION
 */
#ifndef MANGLE_DEQUE_OPTION_SOME
    #define MANGLE_DEQUE_OPTION_SOME(type)          MANGLE_OPTION_SOME(type)
#endif

/**
 * @brief Name of the Option None constructor for a given element type
 *
 * Default: the name option.h gives it, MANGLE_OPTION_NONE(type)
 * Example: MANGLE_DEQUE_OPTION_NONE(int) → option_int_none
 *
 * Used by: IMPL_DEQUE_POP_FRONT_OPTION, IMPL_DEQUE_POP_BACK_OPTION,
 *          IMPL_DEQUE_PEEK_FRONT_OPTION, IMPL_DEQUE_PEEK_BACK_OPTION
 */
#ifndef MANGLE_DEQUE_OPTION_NONE
    #define MANGLE_DEQUE_OPTION_NONE(type)          MANGLE_OPTION_NONE(type)
#endif

/* ════════════════════════════════════════════════════════════════
   Result integration names
   ════════════════════════════════════════════════════════════════ */

/**
 * @brief Name of the result__Bool_Error is_ok checker
 *
 * Default: result__Bool_Error_is_ok
 *
 * Note: CANON_RESULT(_Bool, Error) generates result__Bool_Error (not
 * result_bool_Error) in every standard: _Bool is pasted as written.
 * This macro uses the correct generated name.
 *
 * The type parameter is accepted for macro uniformity but ignored in the
 * default expansion — the result type is fixed as result__Bool_Error across
 * all deque instantiations (see CANON_RESULT_BOOL_ERROR_DEFINED in deque_impl.h).
 *
 * Override only if you have replaced the result type used by push/pop.
 *
 * Used by: IMPL_DEQUE_POP_FRONT_OPTION, IMPL_DEQUE_POP_BACK_OPTION
 */
#ifndef MANGLE_DEQUE_RESULT_IS_OK
    #define MANGLE_DEQUE_RESULT_IS_OK(type)         result__Bool_Error_is_ok
#endif

/* ════════════════════════════════════════════════════════════════
   Constructor names
   ════════════════════════════════════════════════════════════════ */

/**
 * @brief Name of the init function (caller-owned buffer constructor)
 *
 * Default: deque_##type##_init
 */
#ifndef MANGLE_DEQUE_INIT
    #define MANGLE_DEQUE_INIT(type)                 deque_##type##_init
#endif

/**
 * @brief Name of the empty constructor (null/zero state)
 *
 * Default: deque_##type##_empty
 */
#ifndef MANGLE_DEQUE_EMPTY
    #define MANGLE_DEQUE_EMPTY(type)                deque_##type##_empty
#endif

/* ════════════════════════════════════════════════════════════════
   Lifetime helper name (internal — used by lifetime tracking)
   ════════════════════════════════════════════════════════════════
   This name is passed to IMPL_DEQUE_STRUCT, IMPL_DEQUE_INIT, and
   IMPL_DEQUE_EMPTY so that token-pasting happens here (where the
   argument is a bare identifier `type`) rather than inside the
   IMPL_* macros (where the equivalent token sequence would be
   MANGLE_DEQUE_TYPE(type) — a parenthesized form that cannot be
   re-pasted in C99 because macro arguments are not rescanned before
   participating in ##).

   The helper is emitted unconditionally (so the name always exists),
   but its body is empty without CANON_LIFETIME_DEBUG.

   Deque has only an open helper — no close. The deque module has no
   destructor (the buffer is caller-owned, the struct is caller-allocated),
   so there is no hook on which to call close. */

/**
 * @brief Name of the per-instantiation lifetime-open helper
 *
 * Default: deque_##type##_lifetime_open_ (trailing underscore — internal)
 */
#ifndef MANGLE_DEQUE_LIFETIME_OPEN
    #define MANGLE_DEQUE_LIFETIME_OPEN(type)        deque_##type##_lifetime_open_
#endif

/* ════════════════════════════════════════════════════════════════
   Query names
   ════════════════════════════════════════════════════════════════ */

/**
 * @brief Name of the length query function
 *
 * Default: deque_##type##_len
 */
#ifndef MANGLE_DEQUE_LEN
    #define MANGLE_DEQUE_LEN(type)                  deque_##type##_len
#endif

/**
 * @brief Name of the capacity query function
 *
 * Default: deque_##type##_capacity
 */
#ifndef MANGLE_DEQUE_CAPACITY
    #define MANGLE_DEQUE_CAPACITY(type)             deque_##type##_capacity
#endif

/**
 * @brief Name of the remaining-space query function
 *
 * Default: deque_##type##_remaining
 */
#ifndef MANGLE_DEQUE_REMAINING
    #define MANGLE_DEQUE_REMAINING(type)            deque_##type##_remaining
#endif

/**
 * @brief Name of the is-empty predicate
 *
 * Default: deque_##type##_is_empty
 */
#ifndef MANGLE_DEQUE_IS_EMPTY
    #define MANGLE_DEQUE_IS_EMPTY(type)             deque_##type##_is_empty
#endif

/**
 * @brief Name of the is-full predicate
 *
 * Default: deque_##type##_is_full
 */
#ifndef MANGLE_DEQUE_IS_FULL
    #define MANGLE_DEQUE_IS_FULL(type)              deque_##type##_is_full
#endif

/* ════════════════════════════════════════════════════════════════
   Push names
   ════════════════════════════════════════════════════════════════ */

/**
 * @brief Name of the Result-returning push-to-front function
 *
 * Default: deque_##type##_push_front
 */
#ifndef MANGLE_DEQUE_PUSH_FRONT
    #define MANGLE_DEQUE_PUSH_FRONT(type)           deque_##type##_push_front
#endif

/**
 * @brief Name of the Result-returning push-to-back function
 *
 * Default: deque_##type##_push_back
 */
#ifndef MANGLE_DEQUE_PUSH_BACK
    #define MANGLE_DEQUE_PUSH_BACK(type)            deque_##type##_push_back
#endif

/**
 * @brief Name of the bool-returning push-to-front function (no Result overhead)
 *
 * Default: deque_##type##_try_push_front
 */
#ifndef MANGLE_DEQUE_TRY_PUSH_FRONT
    #define MANGLE_DEQUE_TRY_PUSH_FRONT(type)       deque_##type##_try_push_front
#endif

/**
 * @brief Name of the bool-returning push-to-back function (no Result overhead)
 *
 * Default: deque_##type##_try_push_back
 */
#ifndef MANGLE_DEQUE_TRY_PUSH_BACK
    #define MANGLE_DEQUE_TRY_PUSH_BACK(type)        deque_##type##_try_push_back
#endif

/**
 * @brief Name of the unchecked push-to-front function (no bounds check, fast path)
 *
 * Default: deque_##type##_push_front_unchecked
 */
#ifndef MANGLE_DEQUE_PUSH_FRONT_UNCHECKED
    #define MANGLE_DEQUE_PUSH_FRONT_UNCHECKED(type) deque_##type##_push_front_unchecked
#endif

/**
 * @brief Name of the unchecked push-to-back function (no bounds check, fast path)
 *
 * Default: deque_##type##_push_back_unchecked
 */
#ifndef MANGLE_DEQUE_PUSH_BACK_UNCHECKED
    #define MANGLE_DEQUE_PUSH_BACK_UNCHECKED(type)  deque_##type##_push_back_unchecked
#endif

/* ════════════════════════════════════════════════════════════════
   Pop names
   ════════════════════════════════════════════════════════════════ */

/**
 * @brief Name of the pop-from-front function
 *
 * Default: deque_##type##_pop_front
 */
#ifndef MANGLE_DEQUE_POP_FRONT
    #define MANGLE_DEQUE_POP_FRONT(type)            deque_##type##_pop_front
#endif

/**
 * @brief Name of the pop-from-back function
 *
 * Default: deque_##type##_pop_back
 */
#ifndef MANGLE_DEQUE_POP_BACK
    #define MANGLE_DEQUE_POP_BACK(type)             deque_##type##_pop_back
#endif

/**
 * @brief Name of the Option-returning pop-from-front function
 *
 * Default: deque_##type##_pop_front_option
 */
#ifndef MANGLE_DEQUE_POP_FRONT_OPTION
    #define MANGLE_DEQUE_POP_FRONT_OPTION(type)     deque_##type##_pop_front_option
#endif

/**
 * @brief Name of the Option-returning pop-from-back function
 *
 * Default: deque_##type##_pop_back_option
 */
#ifndef MANGLE_DEQUE_POP_BACK_OPTION
    #define MANGLE_DEQUE_POP_BACK_OPTION(type)      deque_##type##_pop_back_option
#endif

/* ════════════════════════════════════════════════════════════════
   Peek names
   ════════════════════════════════════════════════════════════════ */

/**
 * @brief Name of the peek-at-front function (non-mutating)
 *
 * Default: deque_##type##_peek_front
 */
#ifndef MANGLE_DEQUE_PEEK_FRONT
    #define MANGLE_DEQUE_PEEK_FRONT(type)           deque_##type##_peek_front
#endif

/**
 * @brief Name of the peek-at-back function (non-mutating)
 *
 * Default: deque_##type##_peek_back
 */
#ifndef MANGLE_DEQUE_PEEK_BACK
    #define MANGLE_DEQUE_PEEK_BACK(type)            deque_##type##_peek_back
#endif

/**
 * @brief Name of the Option-returning peek-at-front function
 *
 * Default: deque_##type##_peek_front_option
 */
#ifndef MANGLE_DEQUE_PEEK_FRONT_OPTION
    #define MANGLE_DEQUE_PEEK_FRONT_OPTION(type)    deque_##type##_peek_front_option
#endif

/**
 * @brief Name of the Option-returning peek-at-back function
 *
 * Default: deque_##type##_peek_back_option
 */
#ifndef MANGLE_DEQUE_PEEK_BACK_OPTION
    #define MANGLE_DEQUE_PEEK_BACK_OPTION(type)     deque_##type##_peek_back_option
#endif

/* ════════════════════════════════════════════════════════════════
   Misc operation names
   ════════════════════════════════════════════════════════════════ */

/**
 * @brief Name of the clear function (reset size/head/tail to 0)
 *
 * Default: deque_##type##_clear
 */
#ifndef MANGLE_DEQUE_CLEAR
    #define MANGLE_DEQUE_CLEAR(type)                deque_##type##_clear
#endif

/**
 * @brief Name of the swap function (O(1) exchange of two deques)
 *
 * Default: deque_##type##_swap
 */
#ifndef MANGLE_DEQUE_SWAP
    #define MANGLE_DEQUE_SWAP(type)                 deque_##type##_swap
#endif

#endif /* CANON_DATA_DEQUE_MANGLE_H */
