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
 * @file saturating.h
 * @brief Saturating arithmetic for Canon-C: add, subtract and multiply,
 *        clamped to the type's range
 *
 * Where checked.h reports that a result does not fit (a bool, and the
 * result through a pointer), these functions return the nearest value that
 * does: the type's maximum when the exact result is above it, its minimum
 * (0 for an unsigned type) when it is below. The exact result is the
 * mathematical one, as if computed with integers of unbounded width; no
 * function wraps, and none has undefined behavior for any argument.
 *
 *   saturating_add_u8(200, 100)          == 255
 *   saturating_sub_u8(10, 20)            == 0
 *   saturating_mul_i16(-300, 200)        == -32768
 *   saturating_sub_i32(CANON_I32_MIN, 1) == CANON_I32_MIN
 *
 * Core ideas:
 * ────────────────────────────────────────────────────────────────────────────
 * - Total: every argument has a defined result; there is nothing to check
 * - Explicit: the type is in the name, as in checked.h (saturating_add_u8
 *   beside checked_add_u8)
 * - One path: portable C only, no compiler builtin, so the code WP proves
 *   and CBMC checks is the code every compiler compiles
 *
 * Operations covered:
 * ────────────────────────────────────────────────────────────────────────────
 * saturating_add_T, saturating_sub_T and saturating_mul_T, for each T of
 * u8, u16, u32, u64, usize, i8, i16, i32, i64 and isize: thirty functions.
 *
 * Formal verification:
 * ────────────────────────────────────────────────────────────────────────────
 * Every function carries an ACSL contract stating its result for every
 * argument, by behaviors that are complete and disjoint: in_range, where
 * the exact result fits and is returned; saturated (unsigned), or
 * saturated_max and saturated_min (signed), where it does not. All are
 * pure (assigns \nothing). WP proves every goal, at x86-64 and at twelve
 * other machine models. CBMC checks each function against the exact result
 * for every input, but the four products of 64 bits, which it does not
 * decide (tools/cbmc/saturating.c; docs/verification.md).
 *
 * How each is computed:
 * ────────────────────────────────────────────────────────────────────────────
 * - Addition and subtraction compare an operand with the distance to the
 *   bound before computing, so no operation can leave the type's range
 * - Multiplication at 8, 16 and 32 bits computes the exact product in the
 *   type twice as wide and clamps it; at 64 bits and at usize and isize,
 *   which have no wider type, it compares an operand with the bound divided
 *   by the other, before multiplying, as checked.h's fallback does
 *
 * Performance:
 * ────────────────────────────────────────────────────────────────────────────
 * - All operations: O(1)
 * - Add, sub: a comparison and a selection, which compilers turn into
 *   branch-free code on most targets
 * - Mul at 8 to 32 bits: one widening multiply and a comparison
 * - Mul at 64 bits, usize and isize: one division where neither operand is
 *   0 (or 1, for the signed ones); a library call on a target without a
 *   hardware divide. checked.h's checked_mul_u64 uses GCC's and Clang's
 *   builtin instead, where its speed matters
 * - All functions are static inline: no call overhead
 *
 * Thread-safety:
 * ────────────────────────────────────────────────────────────────────────────
 * All functions are pure and fully thread-safe.
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Requires C99 or later; includes types.h alone (Tier 0)
 * - Correct at any width of int (16 bits included) and of size_t and
 *   ptrdiff_t (MSP430X's 20 included): every constant is unsigned where its
 *   operand is, and every narrow product is computed in a type twice as
 *   wide, the pointer width's too where it has 32 bits or fewer
 *
 * Typical use cases:
 * ────────────────────────────────────────────────────────────────────────────
 * - Counters and statistics that must stop at their maximum, not wrap
 * - Sensor readings and control outputs clamped to their actuator's range
 * - Signal processing in 16- and 32-bit integers (Q15, Q31), where a wrap
 *   inverts the signal and saturation only clips it
 * - Sizes and budgets that must not go below 0: saturating_sub_usize
 *
 * NOT suitable for:
 * ────────────────────────────────────────────────────────────────────────────
 * - Detecting overflow: a saturated result is a value, and says nothing of
 *   whether saturation happened (use checked.h)
 * - Fixed-point multiplication (Q15 * Q15), which shifts the product: these
 *   are integer operations
 *
 * @sa checked.h, types.h
 */

#ifndef CANON_CORE_PRIMITIVES_SATURATING_H
#define CANON_CORE_PRIMITIVES_SATURATING_H

#include "types.h"

/* ============================================================================
 * Saturating Addition (Unsigned)
 *
 * a + b, or the type's maximum when a + b is above it. At 8 and 16 bits the
 * sum is computed in the type twice as wide, as checked.h's fallback does,
 * and clamped; at 32 and 64 bits and usize the sum is computed only when a
 * is at most the maximum minus b, so it never wraps. (Not the second form
 * at 8 bits: GCC before 10, avr-gcc 7 and MSP430's GCC 9 among them, folds
 * 0xFFu - b into ~b and then warns, with -Wsign-compare, of comparing a
 * promoted ~unsigned with an unsigned; -Werror makes it an error.)
 *
 * The constants are unsigned where their operand is: 0xFFu, not
 * CANON_U8_MAX, whose <stdint.h> value is an int; and CANON_U64_MAX is cast
 * to u64 where it is an operand, for cppcheck, whose MISRA addon otherwise
 * reads the operation as mixing an unsigned operand with a signed one
 * (rule 10.4).
 * ========================================================================= */

/** @brief a + b, or CANON_U8_MAX when a + b > CANON_U8_MAX */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a + (integer)b <= CANON_U8_MAX;
        ensures \result == a + b;
    behavior saturated:
        assumes (integer)a + (integer)b > CANON_U8_MAX;
        ensures \result == CANON_U8_MAX;
    complete behaviors;
    disjoint behaviors;
 */
static inline u8 saturating_add_u8(u8 a, u8 b) {
    u16 sum = (u16)((u16)a + (u16)b);   /* at most 510 */
    u8 r = (u8)0xFFu;
    if (sum <= 0xFFu) {
        r = (u8)sum;
    }
    return r;
}

/** @brief a + b, or CANON_U16_MAX when a + b > CANON_U16_MAX */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a + (integer)b <= CANON_U16_MAX;
        ensures \result == a + b;
    behavior saturated:
        assumes (integer)a + (integer)b > CANON_U16_MAX;
        ensures \result == CANON_U16_MAX;
    complete behaviors;
    disjoint behaviors;
 */
static inline u16 saturating_add_u16(u16 a, u16 b) {
    u32 sum = (u32)a + (u32)b;           /* at most 131070 */
    u16 r = (u16)0xFFFFu;
    if (sum <= 0xFFFFu) {
        r = (u16)sum;
    }
    return r;
}

/** @brief a + b, or CANON_U32_MAX when a + b > CANON_U32_MAX */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a + (integer)b <= CANON_U32_MAX;
        ensures \result == a + b;
    behavior saturated:
        assumes (integer)a + (integer)b > CANON_U32_MAX;
        ensures \result == CANON_U32_MAX;
    complete behaviors;
    disjoint behaviors;
 */
static inline u32 saturating_add_u32(u32 a, u32 b) {
    u32 r = (u32)0xFFFFFFFFu;
    if (a <= (u32)(0xFFFFFFFFu - b)) {
        r = (u32)(a + b);
    }
    return r;
}

/** @brief a + b, or CANON_U64_MAX when a + b > CANON_U64_MAX */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a + (integer)b <= CANON_U64_MAX;
        ensures \result == a + b;
    behavior saturated:
        assumes (integer)a + (integer)b > CANON_U64_MAX;
        ensures \result == CANON_U64_MAX;
    complete behaviors;
    disjoint behaviors;
 */
static inline u64 saturating_add_u64(u64 a, u64 b) {
    u64 r = CANON_U64_MAX;
    if (a <= ((u64)CANON_U64_MAX - b)) {
        r = a + b;
    }
    return r;
}

/** @brief a + b, or CANON_USIZE_MAX when a + b > CANON_USIZE_MAX */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a + (integer)b <= CANON_USIZE_MAX;
        ensures \result == a + b;
    behavior saturated:
        assumes (integer)a + (integer)b > CANON_USIZE_MAX;
        ensures \result == CANON_USIZE_MAX;
    complete behaviors;
    disjoint behaviors;
 */
static inline usize saturating_add_usize(usize a, usize b) {
    usize r = CANON_USIZE_MAX;
    if (a <= (CANON_USIZE_MAX - b)) {
        r = a + b;
    }
    return r;
}

/* ============================================================================
 * Saturating Addition (Signed)
 *
 * a + b, or the type's maximum or minimum when a + b is above or below it.
 * Only operands of one sign can leave the range: a positive b can take the
 * sum above the maximum, a negative b below the minimum. Each bound minus b
 * is computed only on the side where it cannot overflow.
 *
 * In the code, the minimum of i32 and of i64 is written as the maximum
 * negated, minus 1, which is the value of INT32_MIN and INT64_MIN: cppcheck
 * defines those two as literals that do not fit their type (-2147483648,
 * -9223372036854775808), which its MISRA addon reads as rules 10.3 and 7.2
 * broken. The contracts name the minima.
 * ========================================================================= */

/** @brief a + b, clamped to [CANON_I8_MIN, CANON_I8_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a + (integer)b >= CANON_I8_MIN;
        assumes (integer)a + (integer)b <= CANON_I8_MAX;
        ensures \result == a + b;
    behavior saturated_max:
        assumes (integer)a + (integer)b > CANON_I8_MAX;
        ensures \result == CANON_I8_MAX;
    behavior saturated_min:
        assumes (integer)a + (integer)b < CANON_I8_MIN;
        ensures \result == CANON_I8_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline i8 saturating_add_i8(i8 a, i8 b) {
    i8 r;
    if ((b > 0) && (a > (i8)(CANON_I8_MAX - b))) {
        r = CANON_I8_MAX;
    } else if ((b < 0) && (a < (i8)(CANON_I8_MIN - b))) {
        r = CANON_I8_MIN;
    } else {
        r = (i8)(a + b);
    }
    return r;
}

/** @brief a + b, clamped to [CANON_I16_MIN, CANON_I16_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a + (integer)b >= CANON_I16_MIN;
        assumes (integer)a + (integer)b <= CANON_I16_MAX;
        ensures \result == a + b;
    behavior saturated_max:
        assumes (integer)a + (integer)b > CANON_I16_MAX;
        ensures \result == CANON_I16_MAX;
    behavior saturated_min:
        assumes (integer)a + (integer)b < CANON_I16_MIN;
        ensures \result == CANON_I16_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline i16 saturating_add_i16(i16 a, i16 b) {
    i16 r;
    if ((b > 0) && (a > (i16)(CANON_I16_MAX - b))) {
        r = CANON_I16_MAX;
    } else if ((b < 0) && (a < (i16)(CANON_I16_MIN - b))) {
        r = CANON_I16_MIN;
    } else {
        r = (i16)(a + b);
    }
    return r;
}

/** @brief a + b, clamped to [CANON_I32_MIN, CANON_I32_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a + (integer)b >= CANON_I32_MIN;
        assumes (integer)a + (integer)b <= CANON_I32_MAX;
        ensures \result == a + b;
    behavior saturated_max:
        assumes (integer)a + (integer)b > CANON_I32_MAX;
        ensures \result == CANON_I32_MAX;
    behavior saturated_min:
        assumes (integer)a + (integer)b < CANON_I32_MIN;
        ensures \result == CANON_I32_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline i32 saturating_add_i32(i32 a, i32 b) {
    i32 r;
    if ((b > 0) && (a > (CANON_I32_MAX - b))) {
        r = CANON_I32_MAX;
    } else if ((b < 0) && (a < ((-CANON_I32_MAX - 1) - b))) {
        r = -CANON_I32_MAX - 1;
    } else {
        r = a + b;
    }
    return r;
}

/** @brief a + b, clamped to [CANON_I64_MIN, CANON_I64_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a + (integer)b >= CANON_I64_MIN;
        assumes (integer)a + (integer)b <= CANON_I64_MAX;
        ensures \result == a + b;
    behavior saturated_max:
        assumes (integer)a + (integer)b > CANON_I64_MAX;
        ensures \result == CANON_I64_MAX;
    behavior saturated_min:
        assumes (integer)a + (integer)b < CANON_I64_MIN;
        ensures \result == CANON_I64_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline i64 saturating_add_i64(i64 a, i64 b) {
    i64 r;
    if ((b > 0) && (a > (CANON_I64_MAX - b))) {
        r = CANON_I64_MAX;
    } else if ((b < 0) && (a < ((-CANON_I64_MAX - 1) - b))) {
        r = -CANON_I64_MAX - 1;
    } else {
        r = a + b;
    }
    return r;
}

/** @brief a + b, clamped to [CANON_ISIZE_MIN, CANON_ISIZE_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a + (integer)b >= CANON_ISIZE_MIN;
        assumes (integer)a + (integer)b <= CANON_ISIZE_MAX;
        ensures \result == a + b;
    behavior saturated_max:
        assumes (integer)a + (integer)b > CANON_ISIZE_MAX;
        ensures \result == CANON_ISIZE_MAX;
    behavior saturated_min:
        assumes (integer)a + (integer)b < CANON_ISIZE_MIN;
        ensures \result == CANON_ISIZE_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline isize saturating_add_isize(isize a, isize b) {
    isize r;
    if ((b > 0) && (a > (CANON_ISIZE_MAX - b))) {
        r = CANON_ISIZE_MAX;
    } else if ((b < 0) && (a < (CANON_ISIZE_MIN - b))) {
        r = CANON_ISIZE_MIN;
    } else {
        r = a + b;
    }
    return r;
}

/* ============================================================================
 * Saturating Subtraction (Unsigned)
 *
 * a - b, or 0 when b is greater than a.
 * ========================================================================= */

/** @brief a - b, or 0 when b > a */
/*@
    assigns \nothing;
    behavior in_range:
        assumes a >= b;
        ensures \result == a - b;
    behavior saturated:
        assumes a < b;
        ensures \result == 0;
    complete behaviors;
    disjoint behaviors;
 */
static inline u8 saturating_sub_u8(u8 a, u8 b) {
    u8 r = (u8)0u;
    if (a >= b) {
        r = (u8)(a - b);
    }
    return r;
}

/** @brief a - b, or 0 when b > a */
/*@
    assigns \nothing;
    behavior in_range:
        assumes a >= b;
        ensures \result == a - b;
    behavior saturated:
        assumes a < b;
        ensures \result == 0;
    complete behaviors;
    disjoint behaviors;
 */
static inline u16 saturating_sub_u16(u16 a, u16 b) {
    u16 r = (u16)0u;
    if (a >= b) {
        r = (u16)(a - b);
    }
    return r;
}

/** @brief a - b, or 0 when b > a */
/*@
    assigns \nothing;
    behavior in_range:
        assumes a >= b;
        ensures \result == a - b;
    behavior saturated:
        assumes a < b;
        ensures \result == 0;
    complete behaviors;
    disjoint behaviors;
 */
static inline u32 saturating_sub_u32(u32 a, u32 b) {
    u32 r = (u32)0u;
    if (a >= b) {
        r = (u32)(a - b);
    }
    return r;
}

/** @brief a - b, or 0 when b > a */
/*@
    assigns \nothing;
    behavior in_range:
        assumes a >= b;
        ensures \result == a - b;
    behavior saturated:
        assumes a < b;
        ensures \result == 0;
    complete behaviors;
    disjoint behaviors;
 */
static inline u64 saturating_sub_u64(u64 a, u64 b) {
    u64 r = (u64)0u;
    if (a >= b) {
        r = a - b;
    }
    return r;
}

/** @brief a - b, or 0 when b > a */
/*@
    assigns \nothing;
    behavior in_range:
        assumes a >= b;
        ensures \result == a - b;
    behavior saturated:
        assumes a < b;
        ensures \result == 0;
    complete behaviors;
    disjoint behaviors;
 */
static inline usize saturating_sub_usize(usize a, usize b) {
    usize r = (usize)0u;
    if (a >= b) {
        r = a - b;
    }
    return r;
}

/* ============================================================================
 * Saturating Subtraction (Signed)
 *
 * a - b, or the type's maximum or minimum when a - b is above or below it.
 * A negative b can take the difference above the maximum, a positive b
 * below the minimum; each bound plus b is computed only on the side where
 * it cannot overflow.
 * ========================================================================= */

/** @brief a - b, clamped to [CANON_I8_MIN, CANON_I8_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a - (integer)b >= CANON_I8_MIN;
        assumes (integer)a - (integer)b <= CANON_I8_MAX;
        ensures \result == a - b;
    behavior saturated_max:
        assumes (integer)a - (integer)b > CANON_I8_MAX;
        ensures \result == CANON_I8_MAX;
    behavior saturated_min:
        assumes (integer)a - (integer)b < CANON_I8_MIN;
        ensures \result == CANON_I8_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline i8 saturating_sub_i8(i8 a, i8 b) {
    i8 r;
    if ((b < 0) && (a > (i8)(CANON_I8_MAX + b))) {
        r = CANON_I8_MAX;
    } else if ((b > 0) && (a < (i8)(CANON_I8_MIN + b))) {
        r = CANON_I8_MIN;
    } else {
        r = (i8)(a - b);
    }
    return r;
}

/** @brief a - b, clamped to [CANON_I16_MIN, CANON_I16_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a - (integer)b >= CANON_I16_MIN;
        assumes (integer)a - (integer)b <= CANON_I16_MAX;
        ensures \result == a - b;
    behavior saturated_max:
        assumes (integer)a - (integer)b > CANON_I16_MAX;
        ensures \result == CANON_I16_MAX;
    behavior saturated_min:
        assumes (integer)a - (integer)b < CANON_I16_MIN;
        ensures \result == CANON_I16_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline i16 saturating_sub_i16(i16 a, i16 b) {
    i16 r;
    if ((b < 0) && (a > (i16)(CANON_I16_MAX + b))) {
        r = CANON_I16_MAX;
    } else if ((b > 0) && (a < (i16)(CANON_I16_MIN + b))) {
        r = CANON_I16_MIN;
    } else {
        r = (i16)(a - b);
    }
    return r;
}

/** @brief a - b, clamped to [CANON_I32_MIN, CANON_I32_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a - (integer)b >= CANON_I32_MIN;
        assumes (integer)a - (integer)b <= CANON_I32_MAX;
        ensures \result == a - b;
    behavior saturated_max:
        assumes (integer)a - (integer)b > CANON_I32_MAX;
        ensures \result == CANON_I32_MAX;
    behavior saturated_min:
        assumes (integer)a - (integer)b < CANON_I32_MIN;
        ensures \result == CANON_I32_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline i32 saturating_sub_i32(i32 a, i32 b) {
    i32 r;
    if ((b < 0) && (a > (CANON_I32_MAX + b))) {
        r = CANON_I32_MAX;
    } else if ((b > 0) && (a < ((-CANON_I32_MAX - 1) + b))) {
        r = -CANON_I32_MAX - 1;
    } else {
        r = a - b;
    }
    return r;
}

/** @brief a - b, clamped to [CANON_I64_MIN, CANON_I64_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a - (integer)b >= CANON_I64_MIN;
        assumes (integer)a - (integer)b <= CANON_I64_MAX;
        ensures \result == a - b;
    behavior saturated_max:
        assumes (integer)a - (integer)b > CANON_I64_MAX;
        ensures \result == CANON_I64_MAX;
    behavior saturated_min:
        assumes (integer)a - (integer)b < CANON_I64_MIN;
        ensures \result == CANON_I64_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline i64 saturating_sub_i64(i64 a, i64 b) {
    i64 r;
    if ((b < 0) && (a > (CANON_I64_MAX + b))) {
        r = CANON_I64_MAX;
    } else if ((b > 0) && (a < ((-CANON_I64_MAX - 1) + b))) {
        r = -CANON_I64_MAX - 1;
    } else {
        r = a - b;
    }
    return r;
}

/** @brief a - b, clamped to [CANON_ISIZE_MIN, CANON_ISIZE_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a - (integer)b >= CANON_ISIZE_MIN;
        assumes (integer)a - (integer)b <= CANON_ISIZE_MAX;
        ensures \result == a - b;
    behavior saturated_max:
        assumes (integer)a - (integer)b > CANON_ISIZE_MAX;
        ensures \result == CANON_ISIZE_MAX;
    behavior saturated_min:
        assumes (integer)a - (integer)b < CANON_ISIZE_MIN;
        ensures \result == CANON_ISIZE_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline isize saturating_sub_isize(isize a, isize b) {
    isize r;
    if ((b < 0) && (a > (CANON_ISIZE_MAX + b))) {
        r = CANON_ISIZE_MAX;
    } else if ((b > 0) && (a < (CANON_ISIZE_MIN + b))) {
        r = CANON_ISIZE_MIN;
    } else {
        r = a - b;
    }
    return r;
}

/* ============================================================================
 * Saturating Multiplication (Unsigned)
 *
 * a * b, or the type's maximum when a * b is above it. At 8, 16 and 32 bits
 * the exact product is computed in the type twice as wide, and so is usize's
 * where it has 32 bits or fewer (VERIFY-314); at 64 bits, b is compared with
 * the maximum divided by a, before multiplying. That comparison is the one
 * TI's GCC 9.3.1 got wrong at the MSP430's 20-bit usize, -O0: it folds
 * b <= CANON_USIZE_MAX / a into a multiplication-overflow check whose code
 * never sets its flag, so that no product saturated (VERIFY-313); the
 * wider product divides nothing. The width is read from SIZE_MAX, under
 * defined() and negated, the 64-bit form first, as checked.h's VERIFY-141
 * test reads it: cppcheck, which does not read <stdint.h>, then reads the
 * 64-bit form, as before, takes no unknown name for 0 (MISRA C:2012 rule
 * 20.9), and adds no configuration of its own that defines SIZE_MAX as a
 * signed 1.
 * ========================================================================= */

/** @brief a * b, or CANON_U8_MAX when a * b > CANON_U8_MAX */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a * (integer)b <= CANON_U8_MAX;
        ensures \result == a * b;
    behavior saturated:
        assumes (integer)a * (integer)b > CANON_U8_MAX;
        ensures \result == CANON_U8_MAX;
    complete behaviors;
    disjoint behaviors;
 */
static inline u8 saturating_mul_u8(u8 a, u8 b) {
    u16 prod = (u16)((u16)a * (u16)b);   /* at most 255 * 255 = 65025 */
    u8 r = (u8)0xFFu;
    if (prod <= 0xFFu) {
        r = (u8)prod;
    }
    return r;
}

/** @brief a * b, or CANON_U16_MAX when a * b > CANON_U16_MAX */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a * (integer)b <= CANON_U16_MAX;
        ensures \result == a * b;
    behavior saturated:
        assumes (integer)a * (integer)b > CANON_U16_MAX;
        ensures \result == CANON_U16_MAX;
    complete behaviors;
    disjoint behaviors;
 */
static inline u16 saturating_mul_u16(u16 a, u16 b) {
    u32 prod = (u32)a * (u32)b;          /* at most 65535 * 65535 < 2^32 */
    u16 r = (u16)0xFFFFu;
    if (prod <= 0xFFFFu) {
        r = (u16)prod;
    }
    return r;
}

/** @brief a * b, or CANON_U32_MAX when a * b > CANON_U32_MAX */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a * (integer)b <= CANON_U32_MAX;
        ensures \result == a * b;
    behavior saturated:
        assumes (integer)a * (integer)b > CANON_U32_MAX;
        ensures \result == CANON_U32_MAX;
    complete behaviors;
    disjoint behaviors;
 */
static inline u32 saturating_mul_u32(u32 a, u32 b) {
    u64 prod = (u64)a * (u64)b;          /* at most (2^32 - 1)^2 < 2^64 */
    u32 r = (u32)0xFFFFFFFFu;
    if (prod <= 0xFFFFFFFFu) {
        r = (u32)prod;
    }
    return r;
}

/** @brief a * b, or CANON_U64_MAX when a * b > CANON_U64_MAX */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a * (integer)b <= CANON_U64_MAX;
        ensures \result == a * b;
    behavior saturated:
        assumes (integer)a * (integer)b > CANON_U64_MAX;
        ensures \result == CANON_U64_MAX;
    complete behaviors;
    disjoint behaviors;
 */
static inline u64 saturating_mul_u64(u64 a, u64 b) {
    u64 r = CANON_U64_MAX;
    if ((a == 0u) || (b <= ((u64)CANON_U64_MAX / a))) {
        r = a * b;
    }
    return r;
}

/** @brief a * b, or CANON_USIZE_MAX when a * b > CANON_USIZE_MAX */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a * (integer)b <= CANON_USIZE_MAX;
        ensures \result == a * b;
    behavior saturated:
        assumes (integer)a * (integer)b > CANON_USIZE_MAX;
        ensures \result == CANON_USIZE_MAX;
    complete behaviors;
    disjoint behaviors;
 */
static inline usize saturating_mul_usize(usize a, usize b) {
    usize r = CANON_USIZE_MAX;
#if !(defined(SIZE_MAX) && (SIZE_MAX <= 0xFFFFFFFFU))
    if ((a == 0u) || (b <= (CANON_USIZE_MAX / a))) {
        r = a * b;
    }
#elif !(defined(SIZE_MAX) && (SIZE_MAX <= 0xFFFFU))
    u64 prod = (u64)a * (u64)b;          /* at most (2^32 - 1)^2 < 2^64 */
    if (prod <= CANON_USIZE_MAX) {
        r = (usize)prod;
    }
#else
    u32 prod = (u32)a * (u32)b;          /* at most (2^16 - 1)^2 < 2^32 */
    if (prod <= CANON_USIZE_MAX) {
        r = (usize)prod;
    }
#endif
    return r;
}

/* ============================================================================
 * Saturating Multiplication (Signed)
 *
 * a * b, or the type's maximum or minimum when a * b is above or below it:
 * the product's sign, that of a times that of b, says which. At 8, 16 and
 * 32 bits the exact product is computed in the type twice as wide, and so
 * is isize's where it has 32 bits or fewer (VERIFY-314). At 64 bits, as in
 * checked.h's checked_mul_isize: 0 and 1 first; then the minimum, whose
 * every other product overflows; then, by the operands' signs, a
 * comparison with a bound divided by an operand, before multiplying. The
 * divisions cannot overflow: neither operand is the minimum, and neither
 * is 0. Two negative operands are compared by their magnitudes, -a with
 * the maximum divided by -b; GCC folds that quotient, at -O0 as at -O2,
 * -O3 and -Os, into the negated maximum divided by b, a division by a
 * negative divisor, which C defines. Ubuntu's QEMU 8.2.2 divides by a
 * negative SDIV divisor as if it were unsigned (its issue 2319, fixed in
 * 8.2.6): at LEON3, whose isize has 32 bits, every product of two negative
 * operands saturated there (VERIFY-312), which the wider product, dividing
 * nothing, does not reach; saturating_mul_i64's division there is libgcc's
 * __divdi3, which divides magnitudes. The width is read from PTRDIFF_MAX
 * as usize's is from SIZE_MAX.
 * ========================================================================= */

/** @brief a * b, clamped to [CANON_I8_MIN, CANON_I8_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a * (integer)b >= CANON_I8_MIN;
        assumes (integer)a * (integer)b <= CANON_I8_MAX;
        ensures \result == a * b;
    behavior saturated_max:
        assumes (integer)a * (integer)b > CANON_I8_MAX;
        ensures \result == CANON_I8_MAX;
    behavior saturated_min:
        assumes (integer)a * (integer)b < CANON_I8_MIN;
        ensures \result == CANON_I8_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline i8 saturating_mul_i8(i8 a, i8 b) {
    i16 prod = (i16)((i16)a * (i16)b);   /* within [-16256, 16384] */
    i8 r;
    if (prod > CANON_I8_MAX) {
        r = CANON_I8_MAX;
    } else if (prod < CANON_I8_MIN) {
        r = CANON_I8_MIN;
    } else {
        r = (i8)prod;
    }
    return r;
}

/** @brief a * b, clamped to [CANON_I16_MIN, CANON_I16_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a * (integer)b >= CANON_I16_MIN;
        assumes (integer)a * (integer)b <= CANON_I16_MAX;
        ensures \result == a * b;
    behavior saturated_max:
        assumes (integer)a * (integer)b > CANON_I16_MAX;
        ensures \result == CANON_I16_MAX;
    behavior saturated_min:
        assumes (integer)a * (integer)b < CANON_I16_MIN;
        ensures \result == CANON_I16_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline i16 saturating_mul_i16(i16 a, i16 b) {
    i32 prod = (i32)a * (i32)b;          /* within [-2^30 + 2^15, 2^30] */
    i16 r;
    if (prod > CANON_I16_MAX) {
        r = CANON_I16_MAX;
    } else if (prod < CANON_I16_MIN) {
        r = CANON_I16_MIN;
    } else {
        r = (i16)prod;
    }
    return r;
}

/** @brief a * b, clamped to [CANON_I32_MIN, CANON_I32_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a * (integer)b >= CANON_I32_MIN;
        assumes (integer)a * (integer)b <= CANON_I32_MAX;
        ensures \result == a * b;
    behavior saturated_max:
        assumes (integer)a * (integer)b > CANON_I32_MAX;
        ensures \result == CANON_I32_MAX;
    behavior saturated_min:
        assumes (integer)a * (integer)b < CANON_I32_MIN;
        ensures \result == CANON_I32_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline i32 saturating_mul_i32(i32 a, i32 b) {
    i64 prod = (i64)a * (i64)b;          /* within [-2^62 + 2^31, 2^62] */
    i32 r;
    if (prod > CANON_I32_MAX) {
        r = CANON_I32_MAX;
    } else if (prod < (-CANON_I32_MAX - 1)) {
        r = -CANON_I32_MAX - 1;
    } else {
        r = (i32)prod;
    }
    return r;
}

/** @brief a * b, clamped to [CANON_I64_MIN, CANON_I64_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a * (integer)b >= CANON_I64_MIN;
        assumes (integer)a * (integer)b <= CANON_I64_MAX;
        ensures \result == a * b;
    behavior saturated_max:
        assumes (integer)a * (integer)b > CANON_I64_MAX;
        ensures \result == CANON_I64_MAX;
    behavior saturated_min:
        assumes (integer)a * (integer)b < CANON_I64_MIN;
        ensures \result == CANON_I64_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline i64 saturating_mul_i64(i64 a, i64 b) {
    const i64 lo = -CANON_I64_MAX - 1;   /* CANON_I64_MIN */
    i64 r = CANON_I64_MAX;               /* the product's sign decides below */
    if ((a == 0) || (b == 0)) {
        r = 0;
    } else if (a == 1) {
        r = b;
    } else if (b == 1) {
        r = a;
    } else if ((a == lo) || (b == lo)) {
        /* Every other product with the minimum leaves the range. */
        if ((a < 0) != (b < 0)) {
            r = lo;
        }
    } else if ((a > 0) && (b > 0)) {
        if (a <= (CANON_I64_MAX / b)) {
            r = a * b;
        }
    } else if ((a < 0) && (b < 0)) {     /* -a and -b: neither is the minimum */
        if ((-a) <= (CANON_I64_MAX / (-b))) {
            r = a * b;
        }
    } else if (a > 0) {                  /* and b < 0: the product is negative */
        r = lo;
        if (b >= (lo / a)) {
            r = a * b;
        }
    } else {                             /* a < 0 and b > 0: the product is negative */
        r = lo;
        if (a >= (lo / b)) {
            r = a * b;
        }
    }
    return r;
}

/** @brief a * b, clamped to [CANON_ISIZE_MIN, CANON_ISIZE_MAX] */
/*@
    assigns \nothing;
    behavior in_range:
        assumes (integer)a * (integer)b >= CANON_ISIZE_MIN;
        assumes (integer)a * (integer)b <= CANON_ISIZE_MAX;
        ensures \result == a * b;
    behavior saturated_max:
        assumes (integer)a * (integer)b > CANON_ISIZE_MAX;
        ensures \result == CANON_ISIZE_MAX;
    behavior saturated_min:
        assumes (integer)a * (integer)b < CANON_ISIZE_MIN;
        ensures \result == CANON_ISIZE_MIN;
    complete behaviors;
    disjoint behaviors;
 */
static inline isize saturating_mul_isize(isize a, isize b) {
#if !(defined(PTRDIFF_MAX) && (PTRDIFF_MAX <= 0x7FFFFFFF))
    isize r = CANON_ISIZE_MAX;           /* the product's sign decides below */
    if ((a == 0) || (b == 0)) {
        r = 0;
    } else if (a == 1) {
        r = b;
    } else if (b == 1) {
        r = a;
    } else if ((a == CANON_ISIZE_MIN) || (b == CANON_ISIZE_MIN)) {
        /* Every other product with the minimum leaves the range. */
        if ((a < 0) != (b < 0)) {
            r = CANON_ISIZE_MIN;
        }
    } else if ((a > 0) && (b > 0)) {
        if (a <= (CANON_ISIZE_MAX / b)) {
            r = a * b;
        }
    } else if ((a < 0) && (b < 0)) {     /* -a and -b: neither is the minimum */
        if ((-a) <= (CANON_ISIZE_MAX / (-b))) {
            r = a * b;
        }
    } else if (a > 0) {                  /* and b < 0: the product is negative */
        r = CANON_ISIZE_MIN;
        if (b >= (CANON_ISIZE_MIN / a)) {
            r = a * b;
        }
    } else {                             /* a < 0 and b > 0: the product is negative */
        r = CANON_ISIZE_MIN;
        if (a >= (CANON_ISIZE_MIN / b)) {
            r = a * b;
        }
    }
#elif !(defined(PTRDIFF_MAX) && (PTRDIFF_MAX <= 0x7FFF))
    i64 prod = (i64)a * (i64)b;          /* within [-2^62 + 2^31, 2^62] */
    isize r;
    if (prod > CANON_ISIZE_MAX) {
        r = CANON_ISIZE_MAX;
    } else if (prod < CANON_ISIZE_MIN) {
        r = CANON_ISIZE_MIN;
    } else {
        r = (isize)prod;
    }
#else
    i32 prod = (i32)a * (i32)b;          /* within [-2^30 + 2^15, 2^30] */
    isize r;
    if (prod > CANON_ISIZE_MAX) {
        r = CANON_ISIZE_MAX;
    } else if (prod < CANON_ISIZE_MIN) {
        r = CANON_ISIZE_MIN;
    } else {
        r = (isize)prod;
    }
#endif
    return r;
}

#endif /* CANON_CORE_PRIMITIVES_SATURATING_H */
