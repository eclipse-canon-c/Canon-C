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

#ifndef CANON_UTIL_RANDOM_H
#define CANON_UTIL_RANDOM_H

#include <float.h>
#include <stdbool.h>

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/ownership.h"

/* ── Finite math (VERIFY-110) ───────────────────────────────────────────────
 * random_f32_range and random_f64_range return min for a NaN or an infinite
 * bound, by comparisons that finite math lets GCC and Clang fold away: an
 * infinite bound is then taken for a finite one, and the range's loop does
 * not end (VERIFY-102, at RX with its FPU). Refused here, as in compare.h;
 * define CANON_ALLOW_FINITE_MATH to build anyway, knowing that the float
 * ranges' bounds must then be finite numbers. As in compare.h, Clang's
 * -fno-honor-infinities alone is not seen: it defines no macro.
 * ──────────────────────────────────────────────────────────────────────── */
#if defined(__FINITE_MATH_ONLY__)
#  if (__FINITE_MATH_ONLY__ != 0) && !defined(CANON_ALLOW_FINITE_MATH)
#    error "Canon-C: random.h's float ranges refuse a NaN or an infinite \
bound, which finite math (__FINITE_MATH_ONLY__: -ffinite-math-only, \
-ffast-math, -Ofast, or GCC's RX port with its FPU) compiles away. Define \
CANON_ALLOW_FINITE_MATH to build anyway (VERIFY-110)."
#  endif
#endif

/**
 * @file util/random.h
 * @brief Fast, high-quality, explicit PCG32 pseudo-random number generator
 *
 * Implements PCG32 (Permuted Congruential Generator) — one of the best small
 * PRNGs for non-cryptographic use. Provides excellent statistical properties,
 * full deterministic control, and independent streams via sequence parameter.
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Pure integer arithmetic — no platform-specific code
 * - Works on any architecture (32/64-bit, big/little endian)
 * - Deterministic across all platforms (same seed/seq → same sequence)
 * - No external dependencies beyond Canon-C core types
 *
 * Thread-safety:
 * ────────────────────────────────────────────────────────────────────────────
 * - Each Random instance is independent
 * - Safe to use different instances from multiple threads
 * - NOT safe to share one instance across threads without external locking
 * - Recommended: per-thread Random or mutex around shared instance
 *
 * Performance:
 * ────────────────────────────────────────────────────────────────────────────
 * - O(1) per random number
 * - 16 bytes per instance (fits in one cache line)
 * - ~2-5 CPU cycles per u32 on modern CPUs
 * - No branches in hot path (except range rejection loop)
 * - No allocations, no syscalls
 *
 * Core ideas:
 * ────────────────────────────────────────────────────────────────────────────
 * - Explicit state — caller owns Random instance
 * - Deterministic — same seed + seq = identical sequence
 * - Multiple streams — 2^63 independent sequences via seq parameter
 * - High quality — passes TestU01 BigCrush, PractRand 16TB+
 * - Unbiased ranges — rejection sampling for perfect uniformity
 * - Contracts — NULL pointer is a programming error (require_msg)
 * - Not cryptographic — use /dev/urandom or libsodium for security
 *
 * Contracts:
 * ────────────────────────────────────────────────────────────────────────────
 * - r (Random pointer) must not be NULL — violated → contract abort
 * - r must have been seeded with random_seed() — violated → contract abort,
 *   told by its inc, which is odd from then on
 * - bound == 0 in random_range returns 0 (defined, not a contract violation)
 * - min >= max in random_i32_range returns min (defined, not a contract violation)
 * - !(min < max) in random_f32_range and random_f64_range, NaN included,
 *   and an infinite bound, return min (defined, not a contract violation);
 *   any finite bounds work, -FLT_MAX to FLT_MAX included (VERIFY-072)
 *
 * What is PCG32?
 * ────────────────────────────────────────────────────────────────────────────
 * - 64-bit state + 64-bit inc → 2^64 period per stream
 * - Permutation: xorshift + rotate-right
 * - Very small, very fast, statistically excellent
 * - Designed by Melissa O'Neill (pcg-random.org)
 *
 * Why PCG32 over others?
 * ────────────────────────────────────────────────────────────────────────────
 * vs rand():             better quality, explicit state, longer period, faster
 * vs Mersenne Twister:   100x smaller state, faster, better stats
 * vs xorshift:           better quality, multiple independent streams
 *
 * Seeding strategies:
 * ────────────────────────────────────────────────────────────────────────────
 * - Reproducible:      fixed seed + fixed seq
 * - Pseudo-random:     time(NULL) ^ getpid() or similar (caller provides)
 * - Multiple streams:  same seed + different seq values
 *
 * Typical use cases:
 * ────────────────────────────────────────────────────────────────────────────
 * - Games (loot, AI, procedural generation)
 * - Simulations (Monte Carlo)
 * - Testing (reproducible random inputs)
 * - Shuffling, sampling
 * - Noise functions
 *
 * NOT suitable for:
 * ────────────────────────────────────────────────────────────────────────────
 * - Cryptography, keys, nonces, or security tokens
 * - Applications requiring a CSPRNG
 */

/**
 * @brief PCG32 generator state (128 bits / 16 bytes)
 *
 * Each instance is fully independent. Initialize with random_seed() before use:
 * a zeroed one draws 0 for ever, and random_range() waited for another number
 * without end, until VERIFY-385 made it a contract violation.
 */
typedef struct {
    u64 state;  ///< Current LCG state
    u64 inc;    ///< Stream/sequence constant (always kept odd)
} Random;

/*@ // seeded: random_seed leaves inc odd, and nothing else writes it
    predicate random_seeded{L}(Random* r) = \valid(r) && (r->inc & 1) != 0;
    // PCG32's step of the state, and the number that it makes of the state before
    logic integer random_step(integer state, integer inc) = (u64)((u64)(state * 6364136223846793005) + inc);
    logic integer random_mix(integer state) = (u32)((u64)((state >> 18) ^ state) >> 27);
    logic integer random_turned(integer x, integer n) = (x >> n) | (u32)(x << ((u32)(-n) & 31));
    logic integer random_out(integer state) = random_turned(random_mix(state), (u32)(state >> 59));
 */

/* ────────────────────────────────────────────────────────────────────────────
   Core generation — defined before random_seed (used inside it)
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Generates the next uniform 32-bit integer
 *
 * Core PCG32 step: LCG advance + output permutation (xorshift + rotate-right).
 * This is the hot path — all other generation functions build on this.
 *
 * @param r Valid Random pointer (must not be NULL, and seeded — contract)
 * @return Uniform u32 in [0, U32_MAX]
 */
/*@
    requires random_seeded(r);
    assigns  r->state;
    ensures  step: r->state == random_step(\old(r->state), r->inc);
    ensures  out: \result == random_out(\old(r->state));
 */
static inline u32 random_u32(borrowed(Random*) r) {
    require_msg(r != NULL, "random_u32: r is NULL");
    require_msg((r->inc & 1u) != 0u, "random_u32: r was not seeded with random_seed()");

    u64 oldstate  = r->state;
    r->state      = (oldstate * 6364136223846793005ULL) + r->inc;

    u32 xorshifted = (u32)(((oldstate >> 18u) ^ oldstate) >> 27u);
    u32 rot        = (u32)(oldstate >> 59u);
    /*@ assert turn: CANON_WP_STEP_(rot == (u32)(oldstate >> 59) && 0 <= rot < 32); */
    /*@ assert back: CANON_WP_STEP_(0 <= ((u32)(-rot) & 31) < 32); */

    /* Branchless rotate-right */
    return (xorshifted >> rot) | (xorshifted << ((-rot) & 31));
}

/* ────────────────────────────────────────────────────────────────────────────
   Initialization
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Seeds or reseeds the generator
 *
 * Same (seed, seq) pair always produces an identical output sequence, the
 * one pcg32_srandom_r(seed, seq) gives in PCG's own C library (VERIFY-328).
 * Two calls with different seq values produce statistically independent streams.
 *
 * @param r    Valid Random pointer (must not be NULL — contract)
 * @param seed 64-bit seed value (starting point in the state space)
 * @param seq  64-bit sequence/stream ID (lowest bit forced to 1 internally)
 */
/*@
    requires \valid(r);
    assigns  *r;
    ensures  random_seeded(r);
    ensures  stream: r->inc == ((u64)(seq << 1) | 1);
    ensures  start: r->state == random_step((u64)(random_step(0, r->inc) + seed), r->inc);
 */
static inline void random_seed(borrowed(Random*) r, u64 seed, u64 seq) {
    require_msg(r != NULL, "random_seed: r is NULL");
    r->state = 0;
    r->inc   = (seq << 1u) | 1u;  /* ensure inc is always odd */
    (void)random_u32(r);              /* the state becomes inc */
    r->state += seed;
    (void)random_u32(r);              /* and one step on */
}

/* ────────────────────────────────────────────────────────────────────────────
   Range generation
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Generates a uniform u32 in [0, bound)
 *
 * Uses rejection sampling to eliminate modulo bias — every value in
 * [0, bound) has exactly equal probability.
 *
 * @param r     Valid Random pointer (must not be NULL — contract)
 * @param bound Upper bound (exclusive) — bound == 0 returns 0
 * @return Uniform value in [0, bound-1], or 0 if bound == 0
 */
/*@
    requires random_seeded(r);
    assigns  r->state;
    ensures  none: bound == 0 ==> \result == 0 && r->state == \old(r->state);
    ensures  below: bound > 0 ==> \result < bound;
 */
static inline u32 random_range(borrowed(Random*) r, u32 bound) {
    require_msg(r != NULL, "random_range: r is NULL");
    if (bound == 0u) { return 0u; }

    /* Rejection threshold eliminates bias from modulo wrap */
    u32 threshold = (u32)(-(u32)bound % bound);
    u32 value;
    /*@ loop assigns value, r->state; */
    do {
        value = random_u32(r);
    } while (value < threshold);

    return value % bound;
}

/**
 * @brief Generates a uniform f64 in [0.0, 1.0)
 *
 * 32 bits of randomness mapped into the mantissa.
 * Sufficient for most simulation and game use cases.
 *
 * @param r Valid Random pointer (must not be NULL — contract)
 * @return f64 in [0.0, 1.0)
 */
/*@
    requires random_seeded(r);
    assigns  r->state;
    ensures  unit: 0.0 <= \result < 1.0;
 */
static inline f64 random_f64(borrowed(Random*) r) {
    return (f64)random_u32(r) / 4294967296.0;  /* divide by exactly 2^32 */
}

/* ────────────────────────────────────────────────────────────────────────────
   Convenience helpers
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Random bool — true or false with equal probability
 *
 * @param r Valid Random pointer (must not be NULL — contract)
 */
/*@
    requires random_seeded(r);
    assigns  r->state;
    ensures  \result <==> (random_out(\old(r->state)) & 1) != 0;
 */
static inline bool random_bool(borrowed(Random*) r) {
    return (random_u32(r) & 1u) != 0u;
}

/**
 * @brief Random signed integer in [min, max] inclusive
 *
 * Any i32 range, the full one included. The span, max - min + 1, is 2 to
 * 2^32, and the full range's 2^32 takes every u32 draw. The draw is added to
 * min in i64, where the sum is at most max, so it converts to i32 exactly
 * (VERIFY-072; before it, a span above 2^31 overflowed int, and the full
 * range returned min every time).
 *
 * @param r   Valid Random pointer (must not be NULL — contract)
 * @param min Lower bound (inclusive)
 * @param max Upper bound (inclusive) — if min >= max, returns min
 * @return Uniform i32 in [min, max]
 */
/*@
    requires random_seeded(r);
    assigns  r->state;
    ensures  none: min >= max ==> \result == min && r->state == \old(r->state);
    ensures  between: min < max ==> min <= \result <= max;
 */
static inline i32 random_i32_range(borrowed(Random*) r, i32 min, i32 max) {
    require_msg(r != NULL, "random_i32_range: r is NULL");
    if (min >= max) { return min; }
    const i64 span = ((i64)max - (i64)min) + 1;
    u32 offset;
    if (span > (i64)UINT32_MAX) {
        offset = random_u32(r);         /* the full range: every u32 */
    } else {
        offset = random_range(r, (u32)span);
    }
    return (i32)((i64)min + (i64)offset);
}

/**
 * @brief Random f32 in [min, max)
 *
 * min + x (max - min), with x from random_f64 converted to f32; where
 * max - min overflows, min + h + h, with h = x (max / 2 - min / 2).
 * Rounding can give max: x rounds to 1.0f for 128 of the 2^32 draws, and
 * the sum rounds up to max when max - min is small beside min. Such a draw
 * is drawn again, so the result is below max (VERIFY-072): 128 draws in
 * 2^32 for [0, 1), and at most half, when min and max are adjacent floats.
 *
 * @param r   Valid Random pointer (must not be NULL — contract)
 * @param min Lower bound (inclusive)
 * @param max Upper bound (exclusive) — if !(min < max), NaN included, or
 *            either bound is infinite, returns min
 * @return f32 in [min, max)
 */
/*@
    requires random_seeded(r);
    assigns  r->state;
 */
static inline f32 random_f32_range(borrowed(Random*) r, f32 min, f32 max) {
    f32 v;
    require_msg(r != NULL, "random_f32_range: r is NULL");
    if (!(min < max) || !(min >= -FLT_MAX) || !(max <= FLT_MAX)) {
        return min;                     /* empty, NaN, or an infinite bound */
    }
    /*@ loop assigns v, r->state; */
    do {
        const f32 x = (f32)random_f64(r);
        if ((max - min) <= FLT_MAX) {
            v = min + (x * (max - min));
        } else {
            /* max - min overflows: add two halves of it */
            const f32 h = x * ((max * 0.5f) - (min * 0.5f));
            v = (min + h) + h;
        }
    } while (!(v < max));
    return v;
}

/**
 * @brief Random f64 in [min, max)
 *
 * min + x (max - min), with x from random_f64; where max - min overflows,
 * min + h + h, with h = x (max / 2 - min / 2). The sum rounds up to max
 * when max - min is small beside min: from 2^60 to 2^60 + 1024, an eighth
 * of the draws. Such a draw is drawn again, so the result is below max
 * (VERIFY-072).
 *
 * @param r   Valid Random pointer (must not be NULL — contract)
 * @param min Lower bound (inclusive)
 * @param max Upper bound (exclusive) — if !(min < max), NaN included, or
 *            either bound is infinite, returns min
 * @return f64 in [min, max)
 */
/*@
    requires random_seeded(r);
    assigns  r->state;
 */
static inline f64 random_f64_range(borrowed(Random*) r, f64 min, f64 max) {
    f64 v;
    require_msg(r != NULL, "random_f64_range: r is NULL");
    if (!(min < max) || !(min >= -DBL_MAX) || !(max <= DBL_MAX)) {
        return min;                     /* empty, NaN, or an infinite bound */
    }
    /*@ loop assigns v, r->state; */
    do {
        const f64 x = random_f64(r);
        if ((max - min) <= DBL_MAX) {
            v = min + (x * (max - min));
        } else {
            /* max - min overflows: add two halves of it */
            const f64 h = x * ((max * 0.5) - (min * 0.5));
            v = (min + h) + h;
        }
    } while (!(v < max));
    return v;
}

#endif /* CANON_UTIL_RANDOM_H */
