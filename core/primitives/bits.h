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
 * @file bits.h
 * @brief Portable bit manipulation operations for Canon-C
 *
 * Provides explicit, tested bit operations with compiler builtin support
 * for performance. Eliminates copy-paste bit tricks and provides portable
 * fallbacks for platforms without builtins.
 *
 * Core ideas:
 * ────────────────────────────────────────────────────────────────────────────
 * - Explicitness: Every bit operation is named and self-documenting
 * - Portability: Compiler builtins when available, fallbacks otherwise
 * - Correctness: No undefined behavior from shifts >= width, where a function's
 *   @pre holds: bits_test, bits_set, bits_clear and bits_toggle take a bit's
 *   number below 64, and do not check it (this header includes no contract.h)
 * - Performance: Builtins compile to single instructions (popcnt, bsf, etc.)
 * - One width: every function works on a u64 but bits_bswap16 and bits_bswap32.
 *   A narrower value is rotated, or its leading zeros counted, as 64 bits
 *
 * Formal verification:
 * ────────────────────────────────────────────────────────────────────────────
 * Every function in this header carries an ACSL contract suitable for
 * Frama-C WP. When Frama-C is running, `__FRAMAC__` is defined
 * automatically and the fallback path is forced (builtins cannot be
 * modeled by WP). The same fallback path can be forced in normal builds
 * via `-DCANON_BITS_FORCE_FALLBACK` for coverage measurement.
 *
 * All functions are pure (assigns \nothing) — they take values by copy
 * and return results without modifying any memory.
 *
 * ACSL precedence note: In ACSL (as in C), `==` binds tighter than `&`,
 * `^`, and `|`. All ensures clauses that use bitwise operators on the
 * RHS of `==` wrap the entire RHS in parentheses to avoid the classic
 * `\result == a & b` → `(\result == a) & b` mis-parse.
 *
 * Performance:
 * ────────────────────────────────────────────────────────────────────────────
 * - All operations: O(1) — constant time bitwise operations
 * - With builtins (GCC/Clang): 1 CPU instruction (bsf, bsr, popcnt, etc.)
 * - Without builtins: 3-20 instructions depending on operation
 * - All functions are static inline → zero call overhead
 * - Power-of-2 checks: 2-3 instructions (bitwise AND + comparison)
 *
 * Thread-safety:
 * ────────────────────────────────────────────────────────────────────────────
 * All functions are fully thread-safe — no shared mutable state.
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Requires C99 or later (inline functions, stdint.h)
 * - GCC/Clang builtins: detected via __GNUC__ (covers both compilers)
 * - MSVC intrinsics: at x64 only (_M_X64), from <intrin.h>, but not popcount's; else the fallbacks
 * - Fallback implementations use only standard C bitwise operations
 * - No platform-specific assembly or intrinsics in fallbacks
 * - Undefined behavior avoided (no shifts >= type width where the @pre holds)
 *
 * Typical use cases:
 * ────────────────────────────────────────────────────────────────────────────
 * - Flags and bitsets: bits_set(flags, DIRTY_BIT), the bit's number, not a mask
 * - Allocator metadata: bits_popcount(free_blocks)
 * - Hash tables: bits_next_power_of_two(capacity)
 * - Alignment checks: bits_is_power_of_two(alignment)
 * - Bit packing: bits_extract(value, start, count)
 * - Rotation: bits_rotl(value, shift)
 *
 * NOT suitable for:
 * ────────────────────────────────────────────────────────────────────────────
 * - Cryptographic operations (timing side-channels may exist)
 * - SIMD bit manipulation (use compiler intrinsics directly)
 * - Bit arrays larger than 64 bits (use dedicated bitset library)
 * - Endianness conversion of a byte stream (bits_bswap16, bits_bswap32 and
 *   bits_bswap64 swap a value's bytes; which order the target has, they do not say)
 *
 * @sa types.h
 */

#ifndef CANON_CORE_PRIMITIVES_BITS_H
#define CANON_CORE_PRIMITIVES_BITS_H

#include "types.h"

/* ============================================================================
 * Compiler Builtin Detection
 *
 * Two independent guards — one per compiler family.
 * Usage sites branch directly on these macros, so there is no combined
 * CANON_HAS_BUILTIN_BITS umbrella that would obscure which builtin is used.
 * ========================================================================= */

#if defined(__GNUC__) || defined(__clang__)
    /* Clang also defines __GNUC__, so this covers both. */
    #define CANON_BITS_GNUC 1
#else
    #define CANON_BITS_GNUC 0
#endif

#if defined(_MSC_VER) && defined(_M_X64)  /* x86: no _BitScan*64; ARM64: no __popcnt64 */
    #define CANON_BITS_MSVC 1
    #if !defined(__FRAMAC__)
        /* Frama-C models no MSVC intrinsic, its libc has no <intrin.h>, and
         * under it the fallback is forced below. Without this guard bits.h
         * could not be analysed at an MSVC machine model (VERIFY-047 W2). */
        #include <intrin.h>
    #endif
#else
    #define CANON_BITS_MSVC 0
#endif

/* ============================================================================
 * Frama-C / Fallback Override
 *
 * Frama-C cannot model compiler builtins (__builtin_popcountll,
 * __builtin_clzll, __builtin_ctzll, __builtin_bswap*, etc.) — WP has
 * no semantics for them. When Frama-C is running (__FRAMAC__ is defined
 * automatically), force the fallback path so every function has real C
 * code to prove. This also applies when a downstream build explicitly
 * wants to verify or measure the fallback path via -DCANON_BITS_FORCE_FALLBACK.
 * The coverage CI job uses this flag to keep MC/DC measurement aligned
 * with the WP proof, same as CANON_CHECKED_FORCE_FALLBACK for checked.h.
 * ========================================================================= */

#if defined(__FRAMAC__) || defined(CANON_BITS_FORCE_FALLBACK)
    #undef  CANON_BITS_GNUC
    #define CANON_BITS_GNUC 0
    #undef  CANON_BITS_MSVC
    #define CANON_BITS_MSVC 0
#endif

/* ============================================================================
 * Basic Bit Operations (Single Bit)
 * ========================================================================= */

/**
 * @brief Test if a specific bit is set
 *
 * @param value Value to test
 * @param bit Bit position (0 = LSB, 63 = MSB for u64)
 *
 * @return true if bit is set (1), false if clear (0)
 *
 * @pre bit must be < 64
 *
 * @remark Compiles to: (value >> bit) & 1
 *
 * Example:
 * ```c
 * u32 flags = 0b1010;
 * bool dirty = bits_test(flags, 1);  // → true
 * bool clean = bits_test(flags, 2);  // → false
 * ```
 *
 * @sa bits_set(), bits_clear()
 */
/*@
    requires bit < 64;
    assigns  \nothing;
    ensures  \result <==> (((value >> bit) & 1) == 1);
 */
static inline bool bits_test(u64 value, u32 bit) {
    return (value >> bit) & 1u;
}

/**
 * @brief Set a specific bit to 1
 *
 * @param value Original value
 * @param bit Bit position to set (0 = LSB, 63 = MSB for u64)
 *
 * @return Value with bit set
 *
 * @pre bit must be < 64
 *
 * @remark Compiles to: value | (1ULL << bit)
 *
 * Example:
 * ```c
 * u32 flags = 0b0000;
 * flags = bits_set(flags, 3);  // → 0b1000
 * ```
 *
 * @sa bits_clear(), bits_toggle()
 */
/*@
    requires bit < 64;
    assigns  \nothing;
    ensures  \result == (value | ((u64)1 << bit));
 */
static inline u64 bits_set(u64 value, u32 bit) {
    return value | (1ULL << bit);
}

/**
 * @brief Clear a specific bit to 0
 *
 * @param value Original value
 * @param bit Bit position to clear (0 = LSB, 63 = MSB for u64)
 *
 * @return Value with bit cleared
 *
 * @pre bit must be < 64
 *
 * @remark Compiles to: value & ~(1ULL << bit)
 *
 * Example:
 * ```c
 * u32 flags = 0b1111;
 * flags = bits_clear(flags, 2);  // → 0b1011
 * ```
 *
 * @sa bits_set(), bits_toggle()
 */
/*@
    requires bit < 64;
    assigns  \nothing;
    ensures  \result == (value & (0xFFFFFFFFFFFFFFFFULL ^ ((u64)1 << bit)));
 */
static inline u64 bits_clear(u64 value, u32 bit) {
    return value & ~(1ULL << bit);
}

/**
 * @brief Toggle a specific bit (0→1, 1→0)
 *
 * @param value Original value
 * @param bit Bit position to toggle
 *
 * @return Value with bit flipped
 *
 * @pre bit must be < 64
 *
 * @remark Compiles to: value ^ (1ULL << bit)
 *
 * Example:
 * ```c
 * u32 flags = 0b1010;
 * flags = bits_toggle(flags, 0);  // → 0b1011
 * flags = bits_toggle(flags, 0);  // → 0b1010
 * ```
 */
/*@
    requires bit < 64;
    assigns  \nothing;
    ensures  \result == (value ^ ((u64)1 << bit));
 */
static inline u64 bits_toggle(u64 value, u32 bit) {
    return value ^ (1ULL << bit);
}

/* ============================================================================
 * Multi-Bit Operations
 * ========================================================================= */

/**
 * @brief Extract a range of bits
 *
 * Extracts `count` bits starting at position `start`, returns them
 * right-justified (shifted down to bit 0).
 *
 * @param value Value to extract from
 * @param start Starting bit position (0 = LSB)
 * @param count Number of bits to extract (1-64)
 *
 * @return Extracted bits, right-justified
 *
 * @pre start must be < 64
 *
 * Example:
 * ```c
 * u32 packed = 0b11010110;
 * u32 middle = bits_extract(packed, 2, 4);  // → 0b0101
 * ```
 *
 * @sa bits_insert()
 */
/*@
    requires start < 64;
    assigns  \nothing;
    behavior zero_count:
        assumes count == 0;
        ensures \result == 0;
    behavior full_width:
        assumes count >= 64;
        ensures \result == value >> start;
    behavior normal:
        assumes 0 < count < 64;
        ensures \result == ((value >> start) & (((u64)1 << count) - 1));
    complete behaviors;
    disjoint behaviors;
 */
static inline u64 bits_extract(u64 value, u32 start, u32 count) {
    if (count == 0u) { return 0u; }
    if (count >= 64u) { return value >> start; }
    u64 mask = (1ULL << count) - 1u;
    return (value >> start) & mask;
}

/**
 * @brief Insert bits into a value at a specific position
 *
 * Inserts the low `count` bits of `src` into `dst` at position `start`.
 * Other bits in `dst` are preserved, except when `count` >= 64 (below).
 *
 * Bits that would land past bit 63 are dropped: the field is bits `start`
 * to min(`start` + `count`, 64) - 1. When `count` >= 64 the result is
 * `src << start`, and no bit of `dst` is kept, not even those below
 * `start`. The postconditions state each shift as C computes it, cast to
 * u64, since ACSL's `<<` does not wrap (VERIFY-039 G15).
 *
 * @param dst Destination value
 * @param src Source bits (only low `count` bits are used)
 * @param start Starting bit position in dst
 * @param count Number of bits to insert
 *
 * @return dst with the specified bits replaced by the low `count` bits of
 *         src; for `count` >= 64, `src << start` (above)
 *
 * @pre start must be < 64
 *
 * Example:
 * ```c
 * u32 dst = 0b11110000;
 * u32 src = 0b0101;
 * u32 result = bits_insert(dst, src, 2, 4);  // → 0b11010100
 * ```
 *
 * @sa bits_extract()
 */
/*@
    requires start < 64;
    assigns  \nothing;
    behavior zero_count:
        assumes count == 0;
        ensures \result == dst;
    behavior full_width:
        assumes count >= 64;
        ensures \result == (u64)(src << start);
    behavior normal:
        assumes 0 < count < 64;
        ensures \let m = ((u64)1 << count) - 1;
                \let shifted_mask = (u64)(m << start);
                \result == ((dst & (0xFFFFFFFFFFFFFFFFULL ^ shifted_mask)) |
                           ((u64)(src << start) & shifted_mask));
    complete behaviors;
    disjoint behaviors;
 */
static inline u64 bits_insert(u64 dst, u64 src, u32 start, u32 count) {
    if (count == 0u) { return dst; }
    if (count >= 64u) {
        /* All 64 bits are replaced; shift src into position.
         * dst is fully overwritten — no bits of dst are preserved. */
        return src << start;
    }
    u64 mask = ((1ULL << count) - 1u) << start;
    return (dst & ~mask) | ((src << start) & mask);
}

/* ============================================================================
 * Bit Counting Operations
 * ========================================================================= */

/*@ // Bit i of a value is set.
    predicate bits_is_set(u64 value, integer i) = (value & ((u64)1 << i)) != 0;

    // A search for the lowest set bit has passed the first n bits, all clear,
    // and v has the rest, one set at the least.
    predicate bits_passed_low(u64 value, u64 v, integer n) =
        0 <= n <= 63 && v == (value >> n) && v != 0 &&
        \forall integer k; 0 <= k < n ==> !bits_is_set(value, k);

    // And one for the highest: the last n bits, and v has the rest at its upper end.
    predicate bits_passed_high(u64 value, u64 v, integer n) =
        0 <= n <= 63 && v == (u64)(value << n) && v != 0 &&
        \forall integer k; 64 - n <= k < 64 ==> !bits_is_set(value, k);

    // How many bits of a value are set: of bit i, of the eight from it on, of all.
    logic integer bits_one(u64 value, integer i) = (value & ((u64)1 << i)) != 0 ? 1 : 0;
    logic integer bits_eight(u64 value, integer i) =
        bits_one(value, i) + bits_one(value, i + 1) + bits_one(value, i + 2) + bits_one(value, i + 3) +
        bits_one(value, i + 4) + bits_one(value, i + 5) + bits_one(value, i + 6) + bits_one(value, i + 7);
    logic integer bits_count(u64 value) =
        bits_eight(value, 0) + bits_eight(value, 8) + bits_eight(value, 16) + bits_eight(value, 24) +
        bits_eight(value, 32) + bits_eight(value, 40) + bits_eight(value, 48) + bits_eight(value, 56);
*/

/**
 * @brief Count the number of set bits (population count)
 *
 * Returns the number of 1 bits in the value.
 *
 * @param value Value to count bits in
 *
 * @return Number of set bits (0-64)
 *
 * @remark With GCC/Clang builtins: 1 instruction (popcnt)
 * @remark With MSVC: the fallback; __popcnt64 is unpredictable without POPCNT
 * @remark Without builtins: ~20 instructions (parallel bit counting)
 *
 * @note The fallback uses the SWAR (SIMD Within A Register) parallel
 *       bit-counting algorithm. The contract says that the result is how
 *       many bits are set, as a sum that is written out (bits_count). Coq
 *       proves it of the fallback (`12 · Coq`, VERIFY-455); of GCC's builtin
 *       CBMC checks the same for every value, and the tests for many.
 *
 * Example:
 * ```c
 * u32 bits = 0b10110101;
 * u32 count = bits_popcount(bits);  // → 5
 * ```
 *
 * @sa bits_clz(), bits_ctz()
 */
/*@
    assigns \nothing;
    ensures 0 <= \result <= 64;
    ensures exact: \result == bits_count(value);
 */
static inline u32 bits_popcount(u64 value) {
#if CANON_BITS_GNUC
    return (u32)__builtin_popcountll(value);
#else
    /* MSVC too, since VERIFY-182: its __popcnt64 is "unpredictable" on a CPU
     * without POPCNT, which x86-64 does not guarantee; GCC's builtin calls
     * libgcc's helper there. Parallel bit counting (SWAR algorithm). */
    u64 v = value - ((value >> 1) & 0x5555555555555555ULL);
    v = (v & 0x3333333333333333ULL) + ((v >> 2) & 0x3333333333333333ULL);
    v = (v + (v >> 4)) & 0x0F0F0F0F0F0F0F0FULL;
    return (u32)((v * 0x0101010101010101ULL) >> 56);
#endif
}

/**
 * @brief Count leading zeros (CLZ)
 *
 * Returns the number of zero bits before the first set bit,
 * counting from the MSB.
 *
 * @param value Value to count leading zeros in
 *
 * @return Number of leading zeros (0-63), or 64 if value == 0
 *
 * @remark With GCC/Clang builtins: 1 instruction (lzcnt/bsr)
 * @remark With MSVC builtins: 1 instruction (_BitScanReverse64)
 * @remark Returns 64 for value == 0 (differs from raw builtin behavior,
 *         which is undefined for 0 on some platforms)
 *
 * @note The fallback passes clear bits by sixteens, then by fours, then one
 *       by one, each at most three times. The contract says which bit the
 *       result stands for: one that is set, with none set above it. Each
 *       loop says what it keeps: the bits that it has passed are clear, and
 *       one of those that are left is set. Coq proves that of the loops, and
 *       the automatic provers the rest (`12 · Coq`, VERIFY-455); of GCC's
 *       builtin CBMC checks the same for every value, and the tests (100%
 *       MC/DC) for many.
 *
 * Example:
 * ```c
 * u64 val = 0b00001010;
 * u32 lz = bits_clz(val);  // → 60
 * ```
 *
 * @sa bits_ctz(), bits_fls()
 */
/*@
    assigns \nothing;
    behavior zero:
        assumes value == 0;
        ensures \result == 64;
    behavior nonzero:
        assumes value != 0;
        ensures 0 <= \result <= 63;
        ensures found: bits_is_set(value, 63 - \result);
        ensures highest: \forall integer k; 63 - \result < k < 64 ==> !bits_is_set(value, k);
    complete behaviors;
    disjoint behaviors;
 */
static inline u32 bits_clz(u64 value) {
    if (value == 0u) { return 64u; }
#if CANON_BITS_GNUC
    return (u32)__builtin_clzll(value);
#elif CANON_BITS_MSVC
    unsigned long index;
    _BitScanReverse64(&index, value);
    return 63u - (u32)index;
#else
    /* By sixteens, by fours, then one by one: each loop ends within three
     * passes, for a bit is set. About as fast as a binary search of six
     * steps, and smaller (VERIFY-455). */
    u32 count = 0;
    u64 v = value;
    /*@ loop invariant at16: bits_passed_high(value, v, count);
        loop assigns count, v; loop variant 64 - count; */
    while ((v & 0xFFFF000000000000ULL) == 0u) { count += 16u; v <<= 16u; }
    /*@ loop invariant at4: bits_passed_high(value, v, count);
        loop assigns count, v; loop variant 64 - count; */
    while ((v & 0xF000000000000000ULL) == 0u) { count += 4u; v <<= 4u; }
    /*@ loop invariant at1: bits_passed_high(value, v, count);
        loop assigns count, v; loop variant 64 - count; */
    while ((v & 0x8000000000000000ULL) == 0u) { count += 1u; v <<= 1u; }
    return count;
#endif
}

/**
 * @brief Count trailing zeros (CTZ)
 *
 * Returns the number of zero bits after the last set bit,
 * counting from the LSB.
 *
 * @param value Value to count trailing zeros in
 *
 * @return Number of trailing zeros (0-63), or 64 if value == 0
 *
 * @remark With GCC/Clang builtins: 1 instruction (tzcnt/bsf)
 * @remark With MSVC builtins: 1 instruction (_BitScanForward64)
 * @remark Returns 64 for value == 0 (differs from raw builtin behavior,
 *         which is undefined for 0 on some platforms)
 *
 * @note The fallback passes clear bits as bits_clz's does, from the other
 *       end. The contract says that the bit is set, and that none below it
 *       is: see bits_clz for what proves it.
 *
 * Example:
 * ```c
 * u64 val = 0b10100000;
 * u32 tz = bits_ctz(val);  // → 5
 * ```
 *
 * @sa bits_clz(), bits_ffs()
 */
/*@
    assigns \nothing;
    behavior zero:
        assumes value == 0;
        ensures \result == 64;
    behavior nonzero:
        assumes value != 0;
        ensures 0 <= \result <= 63;
        ensures found: bits_is_set(value, \result);
        ensures lowest: \forall integer k; 0 <= k < \result ==> !bits_is_set(value, k);
    complete behaviors;
    disjoint behaviors;
 */
static inline u32 bits_ctz(u64 value) {
    if (value == 0u) { return 64u; }
#if CANON_BITS_GNUC
    return (u32)__builtin_ctzll(value);
#elif CANON_BITS_MSVC
    unsigned long index;
    _BitScanForward64(&index, value);
    return (u32)index;
#else
    /* As in bits_clz, from the other end. */
    u32 count = 0;
    u64 v = value;
    /*@ loop invariant at16: bits_passed_low(value, v, count);
        loop assigns count, v; loop variant 64 - count; */
    while ((v & 0x000000000000FFFFULL) == 0u) { count += 16u; v >>= 16u; }
    /*@ loop invariant at4: bits_passed_low(value, v, count);
        loop assigns count, v; loop variant 64 - count; */
    while ((v & 0x000000000000000FULL) == 0u) { count += 4u; v >>= 4u; }
    /*@ loop invariant at1: bits_passed_low(value, v, count);
        loop assigns count, v; loop variant 64 - count; */
    while ((v & 0x0000000000000001ULL) == 0u) { count += 1u; v >>= 1u; }
    return count;
#endif
}

/**
 * @brief Find first set bit (FFS) — 1-indexed
 *
 * Returns the position of the lowest set bit, 1-indexed.
 * Returns 0 if no bits are set.
 *
 * @param value Value to search
 *
 * @return Bit position (1-64), or 0 if value == 0
 *
 * Example:
 * ```c
 * u64 val = 0b10100000;
 * u32 first = bits_ffs(val);  // → 6  (bit 5 zero-indexed, +1)
 * ```
 *
 * @sa bits_ctz(), bits_fls()
 */
/*@
    assigns \nothing;
    behavior zero:
        assumes value == 0;
        ensures \result == 0;
    behavior nonzero:
        assumes value != 0;
        ensures 1 <= \result <= 64;
        ensures found: bits_is_set(value, \result - 1);
        ensures lowest: \forall integer k; 0 <= k < \result - 1 ==> !bits_is_set(value, k);
    complete behaviors;
    disjoint behaviors;
 */
static inline u32 bits_ffs(u64 value) {
    if (value == 0u) { return 0u; }
    return bits_ctz(value) + 1u;
}

/**
 * @brief Find last set bit (FLS) — 1-indexed
 *
 * Returns the position of the highest set bit, 1-indexed.
 * Returns 0 if no bits are set.
 *
 * @param value Value to search
 *
 * @return Bit position (1-64), or 0 if value == 0
 *
 * Example:
 * ```c
 * u64 val = 0b10100000;
 * u32 last = bits_fls(val);  // → 8  (bit 7 zero-indexed, +1)
 * ```
 *
 * @sa bits_clz(), bits_ffs()
 */
/*@
    assigns \nothing;
    behavior zero:
        assumes value == 0;
        ensures \result == 0;
    behavior nonzero:
        assumes value != 0;
        ensures 1 <= \result <= 64;
        ensures found: bits_is_set(value, \result - 1);
        ensures highest: \forall integer k; \result - 1 < k < 64 ==> !bits_is_set(value, k);
    complete behaviors;
    disjoint behaviors;
 */
static inline u32 bits_fls(u64 value) {
    if (value == 0u) { return 0u; }
    return 64u - bits_clz(value);
}

/* ============================================================================
 * Rotation Operations
 * ========================================================================= */

/**
 * @brief Rotate left (circular shift) on a full u64 value
 *
 * Rotates all 64 bits to the left by `shift` positions. Bits that fall off
 * the left (MSB) end wrap around to the right (LSB) end.
 *
 * @param value u64 value to rotate
 * @param shift Number of positions to rotate (automatically masked to 0-63)
 *
 * @return Rotated u64 value
 *
 * @remark shift >= 64 is automatically masked: effective shift = shift & 63
 * @remark These functions always operate on the full 64-bit width.
 *         For narrower rotations (e.g. 8-bit), mask the result yourself:
 *         bits_rotl(val, 2) & 0xFF  — but note this is not a true 8-bit
 *         rotation (high bits from the upper 56 bits may bleed in).
 *         Use a dedicated narrow helper for correct narrow rotations.
 *
 * Example (full u64):
 * ```c
 * u64 val = 0x8000000000000001ULL;  // MSB and LSB set
 * u64 rot = bits_rotl(val, 1);
 * // → 0x0000000000000003ULL  (MSB wraps to bit 0, bit 0 shifts to bit 1)
 * ```
 *
 * Example (illustrative: masking is not an 8-bit rotation):
 * ```c
 * u64 val = 0b10110001;
 * u64 rot = bits_rotl(val, 2) & 0xFF;  // → 0b11000100
 * //   the high bits 10 move to bits 8-9, outside the mask, and nothing
 * //   wraps to the low end; an 8-bit rotation would give 0b11000110
 * ```
 *
 * @sa bits_rotr()
 */
/*@
    assigns \nothing;
    behavior zero_shift:
        assumes (shift & 63) == 0;
        ensures \result == value;
    behavior nonzero_shift:
        assumes (shift & 63) != 0;
        ensures \let s = shift & 63;
                \result == ((u64)(value << s) | (value >> (u64)(64 - s)));
    complete behaviors;
    disjoint behaviors;
 */
static inline u64 bits_rotl(u64 value, u32 shift) {
    const u64 sh = (u64)shift & 63u;
    if (sh == 0u) { return value; }
    return (value << sh) | (value >> (64u - sh));
}

/**
 * @brief Rotate right (circular shift) on a full u64 value
 *
 * Rotates all 64 bits to the right by `shift` positions. Bits that fall off
 * the right (LSB) end wrap around to the left (MSB) end.
 *
 * @param value u64 value to rotate
 * @param shift Number of positions to rotate (automatically masked to 0-63)
 *
 * @return Rotated u64 value
 *
 * @remark shift >= 64 is automatically masked: effective shift = shift & 63
 * @remark These functions always operate on the full 64-bit width.
 *         For a true narrow rotation (e.g. 8-bit rotr by 2):
 *         ((narrow >> 2) | (narrow << 6)) & 0xFF
 *
 * Example (full u64):
 * ```c
 * u64 val = 0x8000000000000001ULL;  // MSB and LSB set
 * u64 rot = bits_rotr(val, 1);
 * // → 0xC000000000000000ULL  (LSB wraps to MSB, MSB shifts to bit 62)
 * ```
 *
 * Example (illustrative 8-bit behavior — use narrow formula above for
 * correct results):
 * ```c
 * u8 narrow = 0b10110001;
 * u8 rot = ((narrow >> 2) | (narrow << 6)) & 0xFF;  // → 0b01101100
 * ```
 *
 * @sa bits_rotl()
 */
/*@
    assigns \nothing;
    behavior zero_shift:
        assumes (shift & 63) == 0;
        ensures \result == value;
    behavior nonzero_shift:
        assumes (shift & 63) != 0;
        ensures \let s = shift & 63;
                \result == ((value >> s) | (u64)(value << (u64)(64 - s)));
    complete behaviors;
    disjoint behaviors;
 */
static inline u64 bits_rotr(u64 value, u32 shift) {
    const u64 sh = (u64)shift & 63u;
    if (sh == 0u) { return value; }
    return (value >> sh) | (value << (64u - sh));
}

/* ============================================================================
 * Power-of-Two Operations
 * ========================================================================= */

/**
 * @brief Check if value is a power of two
 *
 * Returns true if value is 1, 2, 4, 8, 16, ..., false otherwise.
 *
 * @param value Value to check
 *
 * @return true if value is a power of 2, false otherwise
 *
 * @remark Returns false for 0
 * @remark Compiles to: (value != 0) && ((value & (value - 1)) == 0)
 *
 * Example:
 * ```c
 * bits_is_power_of_two(16)  // → true
 * bits_is_power_of_two(15)  // → false
 * bits_is_power_of_two(0)   // → false
 * ```
 *
 * @sa bits_next_power_of_two()
 */
/*@
    assigns \nothing;
    ensures \result <==> (value != 0 && (value & (value - 1)) == 0);
 */
static inline bool bits_is_power_of_two(u64 value) {
    return (value != 0u) && ((value & (value - 1u)) == 0u);
}

/**
 * @brief Round up to next power of two
 *
 * Returns the smallest power of 2 that is >= value.
 * Returns 0 if value == 0, or on overflow (value > 2^63).
 *
 * @param value Value to round up
 *
 * @return Next power of 2 >= value, or 0 if value == 0 or would overflow u64
 *
 * @remark Useful for hash table sizing, buffer allocation
 * @remark Values that are already a power of two are returned unchanged
 *
 * Example:
 * ```c
 * bits_next_power_of_two(17)   // → 32
 * bits_next_power_of_two(32)   // → 32
 * bits_next_power_of_two(1000) // → 1024
 * bits_next_power_of_two(0)    // → 0
 * ```
 *
 * @sa bits_is_power_of_two()
 */
/*@
    assigns \nothing;
    behavior zero:
        assumes value == 0;
        ensures \result == 0;
    behavior overflow:
        assumes value > ((u64)1 << 63);
        ensures \result == 0;
    behavior normal:
        assumes 0 < value <= ((u64)1 << 63);
        ensures \result >= value;
        ensures \result != 0;
        ensures (\result & (\result - 1)) == 0;
        ensures \result / 2 < value;
    complete behaviors;
    disjoint behaviors;
 */
static inline u64 bits_next_power_of_two(u64 value) {
    if (value == 0u) { return 0u; }
    if (value > (1ULL << 63)) { return 0; }  /* Would overflow */

    u64 v = value - 1u;
    v |= v >> 1;
    v |= v >> 2;
    v |= v >> 4;
    v |= v >> 8;
    v |= v >> 16;
    v |= v >> 32;
    return v + 1u;
}

/* ============================================================================
 * Byte Reversal
 * ========================================================================= */

/**
 * @brief Reverse bytes in a 16-bit value
 *
 * @param value Value to byte-swap
 *
 * @return Value with bytes swapped
 *
 * @remark With GCC/Clang builtins: 1 instruction (__builtin_bswap16)
 * @remark With MSVC builtins: 1 instruction (_byteswap_ushort)
 *
 * Example:
 * ```c
 * u16 val = 0x1234;
 * u16 rev = bits_bswap16(val);  // → 0x3412
 * ```
 */
/*@
    assigns \nothing;
    ensures \result == (u16)((value >> 8) | (value << 8));
 */
static inline u16 bits_bswap16(u16 value) {
#if CANON_BITS_GNUC
    return __builtin_bswap16(value);
#elif CANON_BITS_MSVC
    return _byteswap_ushort(value);
#else
    return (u16)((value >> 8) | (value << 8));
#endif
}

/**
 * @brief Reverse bytes in a 32-bit value
 *
 * @param value Value to byte-swap
 *
 * @return Value with bytes reversed
 *
 * @remark With GCC/Clang builtins: 1 instruction (__builtin_bswap32)
 * @remark With MSVC builtins: 1 instruction (_byteswap_ulong)
 *
 * Example:
 * ```c
 * u32 val = 0x12345678;
 * u32 rev = bits_bswap32(val);  // → 0x78563412
 * ```
 */
/*@
    assigns \nothing;
    ensures \result == (((value & 0x000000FFu) << 24) |
                        ((value & 0x0000FF00u) <<  8) |
                        ((value & 0x00FF0000u) >>  8) |
                        ((value & 0xFF000000u) >> 24));
 */
static inline u32 bits_bswap32(u32 value) {
#if CANON_BITS_GNUC
    return __builtin_bswap32(value);
#elif CANON_BITS_MSVC
    return _byteswap_ulong(value);
#else
    return ((value & 0x000000FFU) << 24) |
           ((value & 0x0000FF00U) <<  8) |
           ((value & 0x00FF0000U) >>  8) |
           ((value & 0xFF000000U) >> 24);
#endif
}

/**
 * @brief Reverse bytes in a 64-bit value
 *
 * @param value Value to byte-swap
 *
 * @return Value with bytes reversed
 *
 * @remark With GCC/Clang builtins: 1 instruction (__builtin_bswap64)
 * @remark With MSVC builtins: 1 instruction (_byteswap_uint64)
 *
 * Example:
 * ```c
 * u64 val = 0x0102030405060708ULL;
 * u64 rev = bits_bswap64(val);  // → 0x0807060504030201ULL
 * ```
 */
/*@
    assigns \nothing;
    ensures \result == (((value & 0x00000000000000FFULL) << 56) |
                        ((value & 0x000000000000FF00ULL) << 40) |
                        ((value & 0x0000000000FF0000ULL) << 24) |
                        ((value & 0x00000000FF000000ULL) <<  8) |
                        ((value & 0x000000FF00000000ULL) >>  8) |
                        ((value & 0x0000FF0000000000ULL) >> 24) |
                        ((value & 0x00FF000000000000ULL) >> 40) |
                        ((value & 0xFF00000000000000ULL) >> 56));
 */
static inline u64 bits_bswap64(u64 value) {
#if CANON_BITS_GNUC
    return __builtin_bswap64(value);
#elif CANON_BITS_MSVC
    return _byteswap_uint64(value);
#else
    return ((value & 0x00000000000000FFULL) << 56) |
           ((value & 0x000000000000FF00ULL) << 40) |
           ((value & 0x0000000000FF0000ULL) << 24) |
           ((value & 0x00000000FF000000ULL) <<  8) |
           ((value & 0x000000FF00000000ULL) >>  8) |
           ((value & 0x0000FF0000000000ULL) >> 24) |
           ((value & 0x00FF000000000000ULL) >> 40) |
           ((value & 0xFF00000000000000ULL) >> 56);
#endif
}

/* ============================================================================
 * Usage Examples (documentation only)
 * ========================================================================= */

/*
// Flags management
enum { DIRTY_BIT = 0, LOADED_BIT = 1, SYNCED_BIT = 2 };   // numbers, not masks

void cache_mark_dirty(Cache* cache) {
    cache->flags = bits_set(cache->flags, DIRTY_BIT);
}

bool cache_is_dirty(Cache* cache) {
    return bits_test(cache->flags, DIRTY_BIT);
}

// Allocator metadata
u64 free_blocks = 0xFFFFFFFF00000000;  // Upper 32 blocks free
usize num_free = bits_popcount(free_blocks);  // → 32

// Hash table sizing
usize capacity = 17;
capacity = bits_next_power_of_two(capacity);  // → 32

// Bit field extraction (network packet parsing)
u32 packet_header = 0b10110101001100110000111100001111;
u32 version = bits_extract(packet_header, 28, 4);    // Top 4 bits
u32 flags   = bits_extract(packet_header, 24, 4);    // Next 4 bits
u32 length  = bits_extract(packet_header, 0, 24);    // Bottom 24 bits

// Alignment verification
if (!bits_is_power_of_two(alignment)) {
    return ERROR_INVALID_ALIGNMENT;
}
*/

#endif /* CANON_CORE_PRIMITIVES_BITS_H */
