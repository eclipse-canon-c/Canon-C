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
 * @file checked.h
 * @brief UB-safe arithmetic operations for Canon-C
 *
 * Provides explicit, checked arithmetic that detects undefined behavior
 * in integer operations (overflow, underflow, division by zero, and the
 * INT_MIN / -1 overflow case) instead of silently producing UB. Uses
 * compiler builtins when available (GCC, Clang) for the overflow-detecting
 * operations, with portable fallbacks. Division and modulo have no
 * compiler builtins and are implemented directly.
 *
 * Core ideas:
 * ────────────────────────────────────────────────────────────────────────────
 * - Explicitness: All UB conditions are detected and reported explicitly
 * - Safety: No silent UB from integer overflow or invalid division
 * - Clarity: Boolean return + output parameter pattern is self-documenting
 * - Performance: Compiler builtins compile to single instructions when available
 * - Portability: Fallback implementations work everywhere
 *
 * The result when an operation fails:
 * ────────────────────────────────────────────────────────────────────────────
 * A function that returns false leaves *result UNSPECIFIED. Some keep it as it
 * was, some store the wrapped value, and one function may do either, by the
 * compiler: read *result only after a true. To keep the old value, give the
 * function a variable of its own and copy it on true.
 *
 * Operations covered:
 * ────────────────────────────────────────────────────────────────────────────
 * - Addition, subtraction, multiplication: overflow detection
 *   (unsigned: usize, u8, u16, u32, u64; signed: isize, i64)
 * - No signed variant of a narrower width: an i8, i16 or i32 can be computed
 *   as i64, and its range checked
 * - Division, modulo: division-by-zero detection (all unsigned variants);
 *   division-by-zero AND MIN / -1 detection (isize and i64)
 *
 * Formal verification:
 * ────────────────────────────────────────────────────────────────────────────
 * Every function in this header carries an ACSL contract suitable for
 * Frama-C WP. Contracts specify behaviors (`no_overflow` / `overflow`,
 * or `ok` / `div_by_zero` / `overflow` for div/mod) that are complete
 * and disjoint, enabling `-wp-rte` to prove absence of runtime errors
 * in the fallback path. When Frama-C is running, `__FRAMAC__` is defined
 * automatically and the fallback path is forced for the overflow-detecting
 * functions (builtins cannot be modeled by WP). Division and modulo
 * have no builtin path and are verified directly under all builds.
 *
 * Verification status (as of v1.3.x baseline):
 *   - Overflow-detecting ops: see docs/verification.md, checked.h section
 *   - Division/modulo ops: 100% automatic discharge expected — no nonlinear
 *     reasoning required; only zero check and the single ISIZE_MIN/-1 guard
 *
 * Note that VERIFY-001 (compiler intrinsic path scope deviation) applies
 * only to add/sub/mul. Division and modulo have no builtin path and are
 * therefore verified directly without the `__FRAMAC__` workaround.
 *
 * Performance:
 * ────────────────────────────────────────────────────────────────────────────
 * - All operations: O(1) — constant time arithmetic and bitwise operations
 * - Add/sub/mul with builtins (GCC/Clang): 1-2 CPU instructions
 * - Add/sub/mul without builtins: 3-10 instructions (comparison + branch)
 * - Div/mod: hardware division + one or two branches
 * - All functions are static inline → zero call overhead
 *
 * Thread-safety:
 * ────────────────────────────────────────────────────────────────────────────
 * All functions are fully thread-safe — no shared mutable state.
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Requires C99 or later (inline functions, stdint.h, stdbool.h)
 * - Compiler builtins detected: GCC's from its 5 (__GNUC__), and clang's
 * - Fallback implementations use only standard C arithmetic
 * - No platform-specific assembly or intrinsics
 *
 * Typical use cases:
 * ────────────────────────────────────────────────────────────────────────────
 * - Arena allocation: checked_add(arena->offset, size, &new_offset)
 * - Vector capacity: checked_mul(count, elem_size, &total_bytes)
 * - Pool initialization: checked_mul(num_blocks, block_size, &total)
 * - Index calculations: checked_add(base_index, offset, &final_index)
 * - Safe division: checked_div_isize(numerator, divisor, &quotient)
 * - Modular indexing: checked_mod(value, modulus, &remainder)
 *
 * NOT suitable for:
 * ────────────────────────────────────────────────────────────────────────────
 * - Cryptographic constant-time operations (timing side-channels exist)
 * - Saturating arithmetic (use separate saturation functions)
 * - Modular arithmetic with negative dividends in a mathematical sense
 *   (C99 modulo truncates toward zero; use explicit modulo policy if needed)
 * - Very tight loops where the failure case is impossible (profile first)
 *
 * @note Alignment helpers (align_up, align_down, is_aligned, ptr_is_aligned)
 *       have been removed from this file. They live in core/primitives/ptr.h,
 *       which provides guarded versions with require_msg precondition checks.
 *       Include ptr.h if you need alignment utilities.
 *
 * @sa types.h, contract.h, ptr.h
 */

#ifndef CANON_CORE_PRIMITIVES_CHECKED_H
#define CANON_CORE_PRIMITIVES_CHECKED_H

#include "types.h"
/* Tier 0 since VERIFY-141: its limits are types.h's, and it needs no size of sizes.h. */

/* ============================================================================
 * Compiler Builtin Detection
 *
 * Frama-C cannot model __builtin_add_overflow and friends — WP has no
 * semantics for them. When Frama-C is running (__FRAMAC__ is defined
 * automatically), force the fallback path so every function has real C
 * code to prove. This also applies when a downstream build explicitly
 * wants to verify or measure the fallback path via -DCANON_CHECKED_FORCE_FALLBACK.
 *
 * Division and modulo have no builtin, and are C in every build. And
 * checked_mul and checked_mul_isize use theirs only at a 16-, 32- or 64-bit
 * size_t and ptrdiff_t (VERIFY-141; why, at this file's end).
 * ========================================================================= */

#if defined(__clang__) || (defined(__GNUC__) && (__GNUC__ >= 5))   /* GCC added them in 5; clang gives __GNUC__ as 4 (VERIFY-284) */
    #define CANON_HAS_BUILTIN_OVERFLOW 1
#else
    #define CANON_HAS_BUILTIN_OVERFLOW 0
#endif

#if defined(__FRAMAC__) || defined(CANON_CHECKED_FORCE_FALLBACK)
    #undef  CANON_HAS_BUILTIN_OVERFLOW
    #define CANON_HAS_BUILTIN_OVERFLOW 0
#endif

/* ============================================================================
 * Debug NULL assertion
 *
 * In debug builds (NDEBUG not defined), CHECKED_ASSERT_RESULT fires if the
 * caller passes a NULL output pointer. In release builds it compiles away
 * completely. Uses contract.h's require_msg when contract.h was included
 * first, as ptr.h includes it, so that the failure goes to the contract
 * handler, and in a freestanding build (CANON_FREESTANDING), which has no
 * <assert.h>; falls back to a plain assert so the header stays
 * self-contained. (Until VERIFY-059 the test named CANON_CONTRACT_H, which
 * nothing defines, so the require_msg branch was never taken. The branch
 * is for debug builds only: require_msg itself is on in release builds.)
 *
 * Under Frama-C, the ACSL `requires \valid(result)` clause makes runtime
 * checks unnecessary — WP proves the precondition statically.
 *
 * CANON_NO_REQUIRE handling
 * ─────────────────────────────────────────────────────────────────────────
 * When CANON_NO_REQUIRE is defined (the project-wide opt-out for
 * always-on precondition checks; see contract.h), CHECKED_ASSERT_RESULT
 * collapses to ((void)0) regardless of NDEBUG or whether contract.h is
 * included. This case must be tested FIRST so that downstream builds that
 * disable assertions also disable this one — otherwise the NULL guards
 * remain in the preprocessed source and inflate the branch-coverage
 * denominator with conditions that the ACSL `requires \valid(result)`
 * clause has already proven unreachable. The coverage CI job uses this
 * flag to keep the MC/DC measurement aligned with the WP proof.
 * ========================================================================= */

#if defined(CANON_NO_REQUIRE)
    /* Project-wide opt-out: no NULL branch in the preprocessed source. The
     * ACSL `requires \valid(result)` clause guarantees it under Frama-C. */
    #define CHECKED_ASSERT_RESULT(ptr) ((void)0)
#elif (defined(CANON_CORE_PRIMITIVES_CONTRACT_H) || defined(CANON_FREESTANDING)) && !defined(NDEBUG)
    /* contract.h already included; or a freestanding build: no <assert.h> */
    #include "contract.h"
    #define CHECKED_ASSERT_RESULT(ptr) \
        require_msg((ptr) != (void*)0, "checked: result pointer must not be NULL")
#elif !defined(NDEBUG)
    #include <assert.h>
    #define CHECKED_ASSERT_RESULT(ptr) assert((ptr) != (void*)0)
#else
    #define CHECKED_ASSERT_RESULT(ptr) ((void)0)
#endif

/* ============================================================================
 * Checked Addition (Unsigned)
 * ========================================================================= */

/**
 * @brief Add two unsigned values with overflow detection
 *
 * Performs `a + b` and stores the result in `*result`. On overflow it returns
 * false, and `*result` is unspecified.
 *
 * @param a First operand (any value)
 * @param b Second operand (any value)
 * @param result Output parameter for a + b (must not be NULL)
 *
 * @return true if a + b fits in usize, false if overflow occurred
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @remark Uses __builtin_add_overflow on GCC/Clang (1 instruction)
 * @remark Fallback checks: a + b fits iff a <= CANON_USIZE_MAX - b
 *
 * Example:
 * ```c
 * usize arena_offset = 1024;
 * usize alloc_size   = 512;
 * usize new_offset;
 * if (!checked_add(arena_offset, alloc_size, &new_offset)) {
 *     return result_err(ERROR_OVERFLOW);
 * }
 * arena->offset = new_offset; // safe to use
 * ```
 *
 * @sa checked_sub(), checked_mul()
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior no_overflow:
        assumes a <= CANON_USIZE_MAX - b;
        ensures \result == \true;
        ensures *result == a + b;
    behavior overflow:
        assumes a >  CANON_USIZE_MAX - b;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_add(usize a, usize b, usize* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_add_overflow(a, b, result);
#else
    *result = a + b;                      /* unsigned: where it wraps, that is defined */
    return a <= (CANON_USIZE_MAX - b);
#endif
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior no_overflow:
        assumes (integer)a + (integer)b <= 0xFF;
        ensures \result == \true;
        ensures *result == a + b;
    behavior overflow:
        assumes (integer)a + (integer)b > 0xFF;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_add_u8(u8 a, u8 b, u8* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_add_overflow(a, b, result);
#else
    u16 sum = (u16)a + (u16)b;
    *result = (u8)sum;
    return sum <= 0xFFu;
#endif
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior no_overflow:
        assumes (integer)a + (integer)b <= 0xFFFF;
        ensures \result == \true;
        ensures *result == a + b;
    behavior overflow:
        assumes (integer)a + (integer)b > 0xFFFF;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_add_u16(u16 a, u16 b, u16* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_add_overflow(a, b, result);
#else
    u32 sum = (u32)a + (u32)b;
    *result = (u16)sum;
    return sum <= 0xFFFFu;
#endif
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior no_overflow:
        assumes (integer)a + (integer)b <= 0xFFFFFFFF;
        ensures \result == \true;
        ensures *result == a + b;
    behavior overflow:
        assumes (integer)a + (integer)b > 0xFFFFFFFF;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_add_u32(u32 a, u32 b, u32* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_add_overflow(a, b, result);
#else
    u64 sum = (u64)a + (u64)b;
    *result = (u32)sum;
    return sum <= 0xFFFFFFFFU;
#endif
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior no_overflow:
        assumes a <= 0xFFFFFFFFFFFFFFFF - b;
        ensures \result == \true;
        ensures *result == a + b;
    behavior overflow:
        assumes a >  0xFFFFFFFFFFFFFFFF - b;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_add_u64(u64 a, u64 b, u64* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_add_overflow(a, b, result);
#else
    *result = a + b;                      /* unsigned: where it wraps, that is defined */
    return a <= (CANON_U64_MAX - b);
#endif
}

/* ============================================================================
 * Checked Subtraction (Unsigned)
 * ========================================================================= */

/**
 * @brief Subtract two unsigned values with underflow detection
 *
 * @param a First operand (minuend)
 * @param b Second operand (subtrahend)
 * @param result Output parameter for a - b (must not be NULL)
 *
 * @return true if a >= b (no underflow), false if b > a
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * Example:
 * ```c
 * usize remaining;
 * if (!checked_sub(capacity, used, &remaining)) {
 *     return ERROR_UNDERFLOW;
 * }
 * ```
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior no_underflow:
        assumes a >= b;
        ensures \result == \true;
        ensures *result == a - b;
    behavior underflow:
        assumes a <  b;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_sub(usize a, usize b, usize* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_sub_overflow(a, b, result);
#else
    *result = a - b;
    return b <= a;  /* underflow iff b > a */
#endif
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior no_underflow:
        assumes a >= b;
        ensures \result == \true;
        ensures *result == a - b;
    behavior underflow:
        assumes a <  b;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_sub_u8(u8 a, u8 b, u8* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_sub_overflow(a, b, result);
#else
    *result = a - b;
    return b <= a;
#endif
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior no_underflow:
        assumes a >= b;
        ensures \result == \true;
        ensures *result == a - b;
    behavior underflow:
        assumes a <  b;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_sub_u16(u16 a, u16 b, u16* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_sub_overflow(a, b, result);
#else
    *result = a - b;
    return b <= a;
#endif
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior no_underflow:
        assumes a >= b;
        ensures \result == \true;
        ensures *result == a - b;
    behavior underflow:
        assumes a <  b;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_sub_u32(u32 a, u32 b, u32* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_sub_overflow(a, b, result);
#else
    *result = a - b;
    return b <= a;
#endif
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior no_underflow:
        assumes a >= b;
        ensures \result == \true;
        ensures *result == a - b;
    behavior underflow:
        assumes a <  b;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_sub_u64(u64 a, u64 b, u64* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_sub_overflow(a, b, result);
#else
    *result = a - b;
    return b <= a;
#endif
}

/* ============================================================================
 * Checked Multiplication (Unsigned)
 * ========================================================================= */

/**
 * @brief Multiply two unsigned values with overflow detection
 *
 * Performs `a * b` and stores the result in `*result`. On overflow it returns
 * false, and `*result` is unspecified. Critical for array/buffer size
 * calculations where `count * element_size` could wrap.
 *
 * @param a First operand (multiplicand)
 * @param b Second operand (multiplier)
 * @param result Output parameter for a * b (must not be NULL)
 *
 * @return true if a * b fits in usize, false if overflow occurred
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @remark Uses __builtin_mul_overflow on GCC/Clang (1-2 instructions) where size_t has 16, 32 or 64 bits (VERIFY-141)
 * @remark Fallback: if a == 0 or b == 0, returns true with result = 0;
 *         otherwise checks via division after multiply (unsigned — no UB)
 *
 * Example:
 * ```c
 * usize num_items = 1000;
 * usize item_size = sizeof(struct Item);
 * usize total_bytes;
 * if (!checked_mul(num_items, item_size, &total_bytes)) {
 *     return result_err(ERROR_ALLOCATION_TOO_LARGE);
 * }
 * void* buffer = malloc(total_bytes); // safe size
 * ```
 *
 * @sa checked_add(), checked_sub()
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior zero:
        assumes a == 0 || b == 0;
        ensures \result == \true;
        ensures *result == 0;
    behavior no_overflow:
        assumes a != 0 && b != 0;
        assumes a <= CANON_USIZE_MAX / b;
        ensures \result == \true;
        ensures *result == a * b;
    behavior overflow:
        assumes a != 0 && b != 0;
        assumes a >  CANON_USIZE_MAX / b;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mul(usize a, usize b, usize* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW && !(defined(SIZE_MAX) && (SIZE_MAX != 0xFFFFU) && (SIZE_MAX != 0xFFFFFFFFU) && (SIZE_MAX != 0xFFFFFFFFFFFFFFFFU))   /* VERIFY-141 */
    return !__builtin_mul_overflow(a, b, result);
#else
    if ((a == 0u) || (b == 0u)) {
        *result = 0;
        return true;
    }
    *result = a * b;
    return (*result / a) == b;  /* unsigned — well-defined; overflow iff division doesn't recover b */
#endif
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior no_overflow:
        assumes (integer)a * (integer)b <= 0xFF;
        ensures \result == \true;
        ensures *result == a * b;
    behavior overflow:
        assumes (integer)a * (integer)b > 0xFF;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mul_u8(u8 a, u8 b, u8* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_mul_overflow(a, b, result);
#else
    u16 prod = (u16)a * (u16)b;
    *result = (u8)prod;
    return prod <= 0xFFu;
#endif
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior no_overflow:
        assumes (integer)a * (integer)b <= 0xFFFF;
        ensures \result == \true;
        ensures *result == a * b;
    behavior overflow:
        assumes (integer)a * (integer)b > 0xFFFF;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mul_u16(u16 a, u16 b, u16* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_mul_overflow(a, b, result);
#else
    u32 prod = (u32)a * (u32)b;
    *result = (u16)prod;
    return prod <= 0xFFFFu;
#endif
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior no_overflow:
        assumes (integer)a * (integer)b <= 0xFFFFFFFF;
        ensures \result == \true;
        ensures *result == a * b;
    behavior overflow:
        assumes (integer)a * (integer)b > 0xFFFFFFFF;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mul_u32(u32 a, u32 b, u32* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_mul_overflow(a, b, result);
#else
    u64 prod = (u64)a * (u64)b;
    *result = (u32)prod;
    return prod <= 0xFFFFFFFFU;
#endif
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior zero:
        assumes a == 0 || b == 0;
        ensures \result == \true;
        ensures *result == 0;
    behavior no_overflow:
        assumes a != 0 && b != 0;
        assumes a <= 0xFFFFFFFFFFFFFFFF / b;
        ensures \result == \true;
        ensures *result == a * b;
    behavior overflow:
        assumes a != 0 && b != 0;
        assumes a >  0xFFFFFFFFFFFFFFFF / b;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mul_u64(u64 a, u64 b, u64* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_mul_overflow(a, b, result);
#else
    if ((a == 0u) || (b == 0u)) {
        *result = 0;
        return true;
    }
    *result = a * b;
    return (*result / a) == b;  /* unsigned — well-defined */
#endif
}

/* ============================================================================
 * Signed Arithmetic (add, sub, mul), at isize and at i64
 *
 * The portable code asks whether a result fits before it computes it, by one
 * comparison for each case of signs (VERIFY-399). The contracts say what fits
 * with mathematical integers, a product as one bound on both sides.
 * ========================================================================= */

/**
 * @brief Add two signed isize values with overflow detection
 *
 * @param a First operand
 * @param b Second operand
 * @param result Output parameter for a + b (must not be NULL)
 *
 * @return true if a + b does not overflow isize, false otherwise
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @remark Fallback checks bounds BEFORE adding to avoid signed overflow UB.
 *         Signed integer overflow is undefined behavior in C.
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior pos_overflow:
        assumes a > 0 && b > 0 && b > CANON_ISIZE_MAX - a;
        ensures \result == \false;
    behavior neg_overflow:
        assumes a < 0 && b < 0 && b < CANON_ISIZE_MIN - a;
        ensures \result == \false;
    behavior no_overflow:
        assumes !(a > 0 && b > 0 && b > CANON_ISIZE_MAX - a);
        assumes !(a < 0 && b < 0 && b < CANON_ISIZE_MIN - a);
        ensures \result == \true;
        ensures *result == a + b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_add_isize(isize a, isize b, isize* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_add_overflow(a, b, result);
#else
    /* A b above 0 can pass the top alone, any other the bottom alone: asked
     * BEFORE the addition, since signed overflow is UB. */
    const bool fits = (b > 0) ? (a <= (CANON_ISIZE_MAX - b)) : (a >= (CANON_ISIZE_MIN - b));
    if (fits) { *result = a + b; }
    return fits;
#endif
}

/**
 * @brief Subtract two signed isize values with overflow detection
 *
 * @param a First operand (minuend)
 * @param b Second operand (subtrahend)
 * @param result Output parameter for a - b (must not be NULL)
 *
 * @return true if a - b does not overflow isize, false otherwise
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @remark Fallback checks bounds BEFORE subtracting to avoid signed overflow UB.
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior neg_underflow:
        assumes b > 0 && a < CANON_ISIZE_MIN + b;
        ensures \result == \false;
    behavior pos_overflow:
        assumes b < 0 && a > CANON_ISIZE_MAX + b;
        ensures \result == \false;
    behavior no_overflow:
        assumes !(b > 0 && a < CANON_ISIZE_MIN + b);
        assumes !(b < 0 && a > CANON_ISIZE_MAX + b);
        ensures \result == \true;
        ensures *result == a - b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_sub_isize(isize a, isize b, isize* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_sub_overflow(a, b, result);
#else
    /* A b above 0 can pass the bottom alone, any other the top alone: asked
     * BEFORE the subtraction, since signed overflow is UB. */
    const bool fits = (b > 0) ? (a >= (CANON_ISIZE_MIN + b)) : (a <= (CANON_ISIZE_MAX + b));
    if (fits) { *result = a - b; }
    return fits;
#endif
}

/**
 * @brief Multiply two signed isize values with overflow detection
 *
 * @param a First operand
 * @param b Second operand
 * @param result Output parameter for a * b (must not be NULL)
 *
 * @return true if a * b does not overflow isize, false otherwise
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @remark Fallback checks bounds BEFORE multiplying to avoid signed overflow UB.
 *         Signed integer overflow is undefined behavior in C — `a * b` must
 *         never be evaluated if it would overflow.
 *
 * @note The fallback compares one operand with a limit divided by the other,
 *       which is never 0 there; and where both are below 0 it divides the upper
 *       limit, so that CANON_ISIZE_MIN is never divided by -1.
 *
 * @note The contract bounds the product as a mathematical integer. That the
 *       divisions of the fallback say the same is what WP proves.
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior zero:
        assumes a == 0 || b == 0;
        ensures \result == \true;
        ensures *result == 0;
    behavior no_overflow:
        assumes a != 0 && b != 0;
        assumes (integer)a * (integer)b >= CANON_ISIZE_MIN;
        assumes (integer)a * (integer)b <= CANON_ISIZE_MAX;
        ensures \result == \true;
        ensures *result == a * b;
    behavior overflow:
        assumes a != 0 && b != 0;
        assumes (integer)a * (integer)b < CANON_ISIZE_MIN
             || (integer)a * (integer)b > CANON_ISIZE_MAX;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mul_isize(isize a, isize b, isize* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW && !(defined(PTRDIFF_MAX) && (PTRDIFF_MAX != 0x7FFF) && (PTRDIFF_MAX != 0x7FFFFFFF) && (PTRDIFF_MAX != 0x7FFFFFFFFFFFFFFF))   /* VERIFY-141 */
    return !__builtin_mul_overflow(a, b, result);
#else
    /* Asked BEFORE the multiplication, since signed overflow is UB: a limit
     * divided by an operand that is not 0, and never ISIZE_MIN by -1. */
    bool fits;
    if (a > 0) {
        fits = (b > 0) ? (b <= (CANON_ISIZE_MAX / a)) : (b >= (CANON_ISIZE_MIN / a));
    } else if (b > 0) {
        fits = (a >= (CANON_ISIZE_MIN / b));
    } else {
        fits = (b == 0) || (a >= (CANON_ISIZE_MAX / b));
    }
    if (fits) { *result = a * b; }
    return fits;
#endif
}

/* CANON_I64_MIN, for the code of the five at i64: the MISRA checker has an
 * INT64_MIN of its own, an unsigned constant negated (rule 7.2). */
#define CHECKED_I64_MIN_ (-CANON_I64_MAX - 1)

/**
 * @brief Add two signed 64-bit values with overflow detection
 *
 * @param a First operand
 * @param b Second operand
 * @param result Output parameter for a + b (must not be NULL)
 *
 * @return true if a + b fits i64, false otherwise
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @remark The fallback asks BEFORE it adds, since signed overflow is UB.
 *
 * @sa checked_add_isize()
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior fits:
        assumes CANON_I64_MIN <= (integer)a + (integer)b <= CANON_I64_MAX;
        ensures \result == \true;
        ensures *result == a + b;
    behavior overflow:
        assumes (integer)a + (integer)b < CANON_I64_MIN || (integer)a + (integer)b > CANON_I64_MAX;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_add_i64(i64 a, i64 b, i64* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_add_overflow(a, b, result);
#else
    /* A b above 0 can pass the top alone, any other the bottom alone. */
    const bool fits = (b > 0) ? (a <= (CANON_I64_MAX - b)) : (a >= (CHECKED_I64_MIN_ - b));
    if (fits) { *result = a + b; }
    return fits;
#endif
}

/**
 * @brief Subtract two signed 64-bit values with overflow detection
 *
 * @param a First operand
 * @param b Second operand
 * @param result Output parameter for a - b (must not be NULL)
 *
 * @return true if a - b fits i64, false otherwise
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @remark The fallback asks BEFORE it subtracts, since signed overflow is UB.
 *
 * @sa checked_sub_isize()
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior fits:
        assumes CANON_I64_MIN <= (integer)a - (integer)b <= CANON_I64_MAX;
        ensures \result == \true;
        ensures *result == a - b;
    behavior overflow:
        assumes (integer)a - (integer)b < CANON_I64_MIN || (integer)a - (integer)b > CANON_I64_MAX;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_sub_i64(i64 a, i64 b, i64* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW
    return !__builtin_sub_overflow(a, b, result);
#else
    /* A b above 0 can pass the bottom alone, any other the top alone. */
    const bool fits = (b > 0) ? (a >= (CHECKED_I64_MIN_ + b)) : (a <= (CANON_I64_MAX + b));
    if (fits) { *result = a - b; }
    return fits;
#endif
}

/**
 * @brief Multiply two signed 64-bit values with overflow detection
 *
 * @param a First operand
 * @param b Second operand
 * @param result Output parameter for a * b (must not be NULL)
 *
 * @return true if a * b fits i64, false otherwise
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @remark The fallback asks BEFORE it multiplies, since signed overflow is UB.
 *         It compares with a limit divided by an operand that is not 0, and
 *         never divides CANON_I64_MIN by -1.
 *
 * @sa checked_mul_isize()
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior fits:
        assumes CANON_I64_MIN <= (integer)a * (integer)b <= CANON_I64_MAX;
        ensures \result == \true;
        ensures *result == a * b;
    behavior overflow:
        assumes (integer)a * (integer)b < CANON_I64_MIN || (integer)a * (integer)b > CANON_I64_MAX;
        ensures \result == \false;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mul_i64(i64 a, i64 b, i64* result) {
    CHECKED_ASSERT_RESULT(result);
#if CANON_HAS_BUILTIN_OVERFLOW && (!defined(__clang__) || (defined(UINTPTR_MAX) && (UINTPTR_MAX > 0xFFFFFFFFU)))   /* where pointers have 32 bits, Clang before 14 calls __mulodi4, which GCC's library lacks */
    return !__builtin_mul_overflow(a, b, result);
#else
    bool fits;
    if (a > 0) {
        fits = (b > 0) ? (b <= (CANON_I64_MAX / a)) : (b >= (CHECKED_I64_MIN_ / a));
    } else if (b > 0) {
        fits = (a >= (CHECKED_I64_MIN_ / b));
    } else {
        fits = (b == 0) || (a >= (CANON_I64_MAX / b));
    }
    if (fits) { *result = a * b; }
    return fits;
#endif
}

/* ============================================================================
 * Checked Division and Modulo
 *
 * Division and modulo have no compiler builtin equivalent — they are
 * implemented directly in C under all build configurations. This means
 * VERIFY-001 (compiler intrinsic path scope deviation) does not apply
 * to these functions. The verified code is the executed code, but for one
 * line: on MicroBlaze checked_mod_i64 divides without the signs, for GCC's own
 * remainder there, libgcc's __moddi3, is wrong, and for one dividend never
 * returns (VERIFY-404).
 *
 * Failure modes:
 *   - Unsigned: division by zero only (the sole UB in unsigned div/mod)
 *   - Signed (isize): division by zero, AND the ISIZE_MIN / -1 case
 *     where the mathematical quotient -ISIZE_MIN is unrepresentable
 *
 * Note on signed modulo (C99 §6.5.5¶6):
 *   The standard guarantees `(a/b)*b + a%b == a`, which fixes the sign
 *   of `a % b` to truncation-toward-zero behavior (the sign of a%b
 *   matches the sign of a). However, ISIZE_MIN % -1 is UB because the
 *   intermediate ISIZE_MIN / -1 is itself UB — even though the
 *   mathematical answer is 0. Some compilers (notably MSVC) return 0
 *   anyway as a quality-of-implementation choice, but Canon-C rejects
 *   the operation on the standard's terms, not on de-facto behavior.
 *   This is the correct conservative stance for a verification-targeted
 *   library.
 *
 * The unsigned variants are provided for API symmetry with the rest of
 * checked.h. Their only failure mode is division by zero, which is
 * simple enough that callers could write `if (b == 0) return ERR;`
 * directly. They exist so that consumers who use checked_add(),
 * checked_sub(), checked_mul() do not have to switch idiom for the
 * remaining arithmetic operations.
 * ========================================================================= */

/**
 * @brief Divide two unsigned values with division-by-zero detection
 *
 * @param a Numerator (any value)
 * @param b Denominator (must be non-zero for success)
 * @param result Output parameter for a / b (must not be NULL)
 *
 * @return true if b != 0, false otherwise
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @remark Unsigned division has only one UB case: division by zero.
 *         Provided for API symmetry with checked_add/sub/mul.
 *
 * Example:
 * ```c
 * usize bytes_per_item;
 * if (!checked_div(total_bytes, count, &bytes_per_item)) {
 *     return result_err(ERROR_DIV_BY_ZERO);
 * }
 * ```
 *
 * @sa checked_mod(), checked_div_isize()
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior div_by_zero:
        assumes b == 0;
        ensures \result == \false;
    behavior ok:
        assumes b != 0;
        ensures \result == \true;
        ensures *result == a / b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_div(usize a, usize b, usize* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0u) { return false; }
    *result = a / b;
    return true;
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior div_by_zero:
        assumes b == 0;
        ensures \result == \false;
    behavior ok:
        assumes b != 0;
        ensures \result == \true;
        ensures *result == a / b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_div_u8(u8 a, u8 b, u8* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0u) { return false; }
    *result = (u8)(a / b);
    return true;
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior div_by_zero:
        assumes b == 0;
        ensures \result == \false;
    behavior ok:
        assumes b != 0;
        ensures \result == \true;
        ensures *result == a / b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_div_u16(u16 a, u16 b, u16* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0u) { return false; }
    *result = (u16)(a / b);
    return true;
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior div_by_zero:
        assumes b == 0;
        ensures \result == \false;
    behavior ok:
        assumes b != 0;
        ensures \result == \true;
        ensures *result == a / b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_div_u32(u32 a, u32 b, u32* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0u) { return false; }
    *result = a / b;
    return true;
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior div_by_zero:
        assumes b == 0;
        ensures \result == \false;
    behavior ok:
        assumes b != 0;
        ensures \result == \true;
        ensures *result == a / b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_div_u64(u64 a, u64 b, u64* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0u) { return false; }
    *result = a / b;
    return true;
}

/**
 * @brief Divide two signed isize values with full UB detection
 *
 * Detects both undefined-behavior cases for signed division in C99:
 *   1. Division by zero (b == 0)
 *   2. ISIZE_MIN / -1 — mathematical quotient -ISIZE_MIN is unrepresentable
 *
 * @param a Numerator (any value)
 * @param b Denominator
 * @param result Output parameter for a / b (must not be NULL)
 *
 * @return true if the division is well-defined, false otherwise
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @remark No compiler builtin exists for division — this is the only
 *         implementation, used in all builds (no fallback path).
 *
 * Example:
 * ```c
 * isize quotient;
 * if (!checked_div_isize(numerator, divisor, &quotient)) {
 *     return result_err(ERROR_DIV_INVALID);
 * }
 * ```
 *
 * @sa checked_mod_isize(), checked_div()
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior div_by_zero:
        assumes b == 0;
        ensures \result == \false;
    behavior overflow:
        assumes b != 0 && a == CANON_ISIZE_MIN && b == -1;
        ensures \result == \false;
    behavior ok:
        assumes b != 0;
        assumes !(a == CANON_ISIZE_MIN && b == -1);
        ensures \result == \true;
        ensures *result == a / b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_div_isize(isize a, isize b, isize* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0) { return false; }
    if ((a == CANON_ISIZE_MIN) && (b == -1)) { return false; }
    *result = a / b;
    return true;
}

/**
 * @brief Compute remainder of two unsigned values with division-by-zero detection
 *
 * @param a Numerator (any value)
 * @param b Denominator (must be non-zero for success)
 * @param result Output parameter for a % b (must not be NULL)
 *
 * @return true if b != 0, false otherwise
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @sa checked_div(), checked_mod_isize()
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior div_by_zero:
        assumes b == 0;
        ensures \result == \false;
    behavior ok:
        assumes b != 0;
        ensures \result == \true;
        ensures *result == a % b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mod(usize a, usize b, usize* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0u) { return false; }
    *result = a % b;
    return true;
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior div_by_zero:
        assumes b == 0;
        ensures \result == \false;
    behavior ok:
        assumes b != 0;
        ensures \result == \true;
        ensures *result == a % b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mod_u8(u8 a, u8 b, u8* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0u) { return false; }
    *result = (u8)(a % b);
    return true;
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior div_by_zero:
        assumes b == 0;
        ensures \result == \false;
    behavior ok:
        assumes b != 0;
        ensures \result == \true;
        ensures *result == a % b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mod_u16(u16 a, u16 b, u16* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0u) { return false; }
    *result = (u16)(a % b);
    return true;
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior div_by_zero:
        assumes b == 0;
        ensures \result == \false;
    behavior ok:
        assumes b != 0;
        ensures \result == \true;
        ensures *result == a % b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mod_u32(u32 a, u32 b, u32* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0u) { return false; }
    *result = a % b;
    return true;
}

/*@
    requires \valid(result);
    assigns  *result;
    behavior div_by_zero:
        assumes b == 0;
        ensures \result == \false;
    behavior ok:
        assumes b != 0;
        ensures \result == \true;
        ensures *result == a % b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mod_u64(u64 a, u64 b, u64* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0u) { return false; }
    *result = a % b;
    return true;
}

/**
 * @brief Compute remainder of two signed isize values with full UB detection
 *
 * Detects both undefined-behavior cases for signed modulo in C99:
 *   1. Division by zero (b == 0)
 *   2. ISIZE_MIN % -1 — UB because intermediate ISIZE_MIN / -1 is UB,
 *      even though the mathematical answer is 0 and some compilers
 *      (notably MSVC) return 0 as a quality-of-implementation choice.
 *      Canon-C rejects on the standard's terms, not on de-facto behavior.
 *
 * @param a Numerator (any value)
 * @param b Denominator
 * @param result Output parameter for a % b (must not be NULL)
 *
 * @return true if the modulo is well-defined, false otherwise
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @remark C99 §6.5.5¶6 specifies (a/b)*b + a%b == a, fixing the sign of
 *         a%b to match the sign of a (truncation toward zero). For
 *         negative dividends this differs from mathematical (Euclidean)
 *         modulo. If you need Euclidean modulo semantics, write a separate
 *         helper at the call site — checked_mod_isize implements C99 modulo.
 *
 * @sa checked_div_isize(), checked_mod()
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior div_by_zero:
        assumes b == 0;
        ensures \result == \false;
    behavior overflow:
        assumes b != 0 && a == CANON_ISIZE_MIN && b == -1;
        ensures \result == \false;
    behavior ok:
        assumes b != 0;
        assumes !(a == CANON_ISIZE_MIN && b == -1);
        ensures \result == \true;
        ensures *result == a % b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mod_isize(isize a, isize b, isize* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0) { return false; }
    if ((a == CANON_ISIZE_MIN) && (b == -1)) { return false; }
    *result = a % b;
    return true;
}

/**
 * @brief Divide two signed 64-bit values, truncating toward zero
 *
 * @param a Numerator (any value)
 * @param b Denominator
 * @param result Output parameter for a / b (must not be NULL)
 *
 * @return false if b is 0, or if a is CANON_I64_MIN and b is -1, whose quotient
 *         does not fit i64; true otherwise
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @remark No compiler builtin exists for division: one implementation in every build.
 *
 * @sa checked_div_isize()
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior refused:
        assumes b == 0 || (a == CANON_I64_MIN && b == -1);
        ensures \result == \false;
    behavior ok:
        assumes b != 0 && !(a == CANON_I64_MIN && b == -1);
        ensures \result == \true;
        ensures *result == a / b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_div_i64(i64 a, i64 b, i64* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0) { return false; }
    if ((a == CHECKED_I64_MIN_) && (b == -1)) { return false; }
    *result = a / b;
    return true;
}

/**
 * @brief Remainder of two signed 64-bit values, with the sign of a
 *
 * @param a Numerator (any value)
 * @param b Denominator
 * @param result Output parameter for a % b (must not be NULL)
 *
 * @return false if b is 0, or if a is CANON_I64_MIN and b is -1, whose quotient
 *         does not fit i64; true otherwise
 *
 * @pre result != NULL (asserted in debug builds; UB in release if violated)
 *
 * @remark C99's modulo (6.5.5): (a / b) * b + a % b is a.
 *
 * @sa checked_mod_isize()
 */
/*@
    requires \valid(result);
    assigns  *result;
    behavior refused:
        assumes b == 0 || (a == CANON_I64_MIN && b == -1);
        ensures \result == \false;
    behavior ok:
        assumes b != 0 && !(a == CANON_I64_MIN && b == -1);
        ensures \result == \true;
        ensures *result == a % b;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool checked_mod_i64(i64 a, i64 b, i64* result) {
    CHECKED_ASSERT_RESULT(result);
    if (b == 0) { return false; }
    if ((a == CHECKED_I64_MIN_) && (b == -1)) { return false; }
#if defined(__MICROBLAZE__)   /* GCC's own a % b is wrong there, and that of two u64 right (VERIFY-404) */
    {
        const u64 over = (a < 0) ? ((u64)(-(a + 1)) + 1u) : (u64)a;
        const u64 under = (b < 0) ? ((u64)(-(b + 1)) + 1u) : (u64)b;
        /*@ assert over_is:  over == ((a < 0) ? -a : a); */
        /*@ assert under_is: under == ((b < 0) ? -b : b); */
        const i64 rest = (i64)(over % under);       /* less than under, which is at most 2^63 */
        *result = (a < 0) ? -rest : rest;
    }
#else
    *result = a % b;
#endif
    return true;
}

/* ============================================================================
 * Min / Max / Clamp (macros)
 * ========================================================================= */

/**
 * @brief Returns the smaller of a and b
 * @warning Macro — arguments may be evaluated twice. Do not use with side effects.
 */
#define checked_min(a, b) ((a) < (b) ? (a) : (b))

/**
 * @brief Returns the larger of a and b
 * @warning Macro — arguments may be evaluated twice. Do not use with side effects.
 */
#define checked_max(a, b) ((a) > (b) ? (a) : (b))

/**
 * @brief Clamps x to the inclusive range [lo, hi]
 * @warning Macro — x may be evaluated four times, lo and hi twice. Do not use with side effects.
 */
#define checked_clamp(x, lo, hi) (checked_max((lo), checked_min((x), (hi))))

/* ============================================================================
 * Usage Examples
 * ========================================================================= */

/*
 * // Arena allocation with overflow check
 * usize new_offset;
 * if (!checked_add(arena->offset, size, &new_offset)) {
 *     return result_err(ERROR_OVERFLOW);
 * }
 * if (new_offset > arena->capacity) {
 *     return result_err(ERROR_OUT_OF_MEMORY);
 * }
 * arena->offset = new_offset;
 *
 * // Vector capacity calculation
 * usize total_bytes;
 * if (!checked_mul(count, elem_size, &total_bytes)) {
 *     return result_err(ERROR_OVERFLOW);
 * }
 *
 * // Safe division with full UB detection
 * isize quotient;
 * if (!checked_div_isize(numerator, divisor, &quotient)) {
 *     return result_err(ERROR_DIV_INVALID);
 * }
 *
 * // Modular indexing
 * usize bucket;
 * if (!checked_mod(hash_value, num_buckets, &bucket)) {
 *     return result_err(ERROR_NO_BUCKETS);
 * }
 *
 * // For alignment operations, use ptr.h:
 * #include "core/primitives/ptr.h"
 * usize aligned_offset = align_up(arena->offset, 16);
 */

/* ============================================================================
 * Multiplication at a partial width (VERIFY-141)
 *
 * checked_mul uses __builtin_mul_overflow only where size_t has 16, 32 or
 * 64 bits, and checked_mul_isize only where ptrdiff_t does. At another
 * width the type is of a partial integer mode, as MSP430X's 20-bit size_t
 * and ptrdiff_t (__int20) at its large model, and there GCC's builtin
 * reports no overflow: GCC 9.3's expand_mul_overflow (internal-fn.c) finds
 * for 20 bits no mode of twice the width, no high-part multiply and no mode
 * of half of it, and multiplies unchecked. Each takes its fallback there,
 * the verified path; the msp430 job's probe prints what the builtin reports
 * at each model. Addition and subtraction need no wider mode, at any width,
 * and keep the builtin. The widths are tested only where SIZE_MAX
 * and PTRDIFF_MAX are defined (CONTRIBUTING's rule for guards), so that an
 * analyzer that reads no system header sees CANON_HAS_BUILTIN_OVERFLOW's
 * choice; and on one line each, so that no line below them moves:
 * CHECKED_ASSERT_RESULT passes __LINE__ to the contract handler.
 * ========================================================================= */

#endif /* CANON_CORE_PRIMITIVES_CHECKED_H */
