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
 * @file random_test.c
 * @brief Unit tests (and optional fuzz harness) for random.h
 *
 * Build modes
 * ───────────────────────────────────────────────────────────────────────────
 *   Unit test  (default)  : int main(void) runs all TEST() groups
 *   Fuzz twin  (CANON_FUZZING defined by CMake):
 *              LLVMFuzzerTestOneInput exercises random_range,
 *              random_i32_range, and random_f64_range with arbitrary
 *              parameters, letting libFuzzer explore rejection sampling
 *              edge cases and boundary conditions.
 *
 * Coverage
 * ───────────────────────────────────────────────────────────────────────────
 *   random_seed         — seeding, reseeding, inc always odd
 *   random_u32          — core generation, determinism, non-degeneracy
 *   random_range        — bounded [0, bound), bound==0, bound==1, bias check
 *   random_f64          — [0.0, 1.0) range
 *   random_bool         — produces both true and false
 *   random_i32_range    — [min, max], min==max, min>max, negative ranges,
 *                         spans above 2^31 and the full range (VERIFY-072)
 *   random_f32_range    — [min, max) float range; max never returned, where
 *                         rounding reaches it (VERIFY-072)
 *   random_f64_range    — [min, max) double range; the same
 *   float range edges   — !(min < max) returns min, NaN included, and an
 *                         infinite bound; a span that overflows works
 *   struct size         — 16 bytes (two u64)
 *   determinism         — same seed+seq → identical sequence
 *   independent streams — different seq → different sequence
 *
 * Contract note
 * ───────────────────────────────────────────────────────────────────────────
 *   NULL input to all random_* functions is a contract violation
 *   (require_msg → abort): contracts_fire; so is an unseeded one:
 *   unseeded_refused.
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   Loop variables are declared before the loop body (C99). No binary
 *   literals (C23/GNU extension). Statistical tests use large sample
 *   counts with generous tolerances to avoid CI flakiness.
 */

#define CANON_CONTRACT_IMPL
#include "util/random.h"
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test/support/fires.h"

/* =========================================================================
 * Portability: unused-function suppression
 * ====================================================================== */

#if defined(__GNUC__) || defined(__clang__)
    #define CANON_MAYBE_UNUSED __attribute__((unused))
#else
    #define CANON_MAYBE_UNUSED
#endif

/* =========================================================================
 * Minimal test framework
 * ====================================================================== */

static int g_pass = 0;
static int g_fail = 0;

#define TEST(name) static CANON_MAYBE_UNUSED void test_##name(void)
#define RUN(name)  do { test_##name(); } while (0)

#define EXPECT(expr)                                                \
    do {                                                            \
        if (expr) {                                                 \
            g_pass++;                                               \
        } else {                                                    \
            g_fail++;                                               \
            fprintf(stderr, "FAIL  %s:%d  %s\n",                   \
                    __FILE__, __LINE__, #expr);                     \
        }                                                           \
    } while (0)

/* =========================================================================
 * Struct layout
 * ====================================================================== */

/* A generator that nobody seeded: all zeros, it gave 0 for ever, and so did
 * every function that draws from it (VERIFY-385). */
TEST(unseeded_refused) {
    static Random zeroed;
    static Random r;
    (void)zeroed;                                    /* where nothing is checked */
    EXPECT_FIRES((void)random_u32(&zeroed),          "random_u32: r was not seeded with random_seed()");
    EXPECT_FIRES((void)random_range(&zeroed, 6u),    "random_u32: r was not seeded with random_seed()");
    EXPECT_FIRES((void)random_f64(&zeroed),          "random_u32: r was not seeded with random_seed()");
    EXPECT_FIRES((void)random_bool(&zeroed),         "random_u32: r was not seeded with random_seed()");
    random_seed(&r, 0u, 0u);                          /* any seed is one */
    EXPECT_SILENT((void)random_u32(&r));
}

TEST(struct_size) {
    EXPECT(sizeof(Random) == 2 * sizeof(u64));
    EXPECT(sizeof(Random) == 16u);
}

/* =========================================================================
 * Determinism — same seed+seq produces identical sequence
 * ====================================================================== */

TEST(determinism) {
    Random a, b;
    int i;

    random_seed(&a, 12345, 67890);
    random_seed(&b, 12345, 67890);

    for (i = 0; i < 1000; i++) {
        EXPECT(random_u32(&a) == random_u32(&b));
    }
}

/* =========================================================================
 * Reseed — reseeding with same values restarts identical sequence
 * ====================================================================== */

TEST(reseed_restarts) {
    Random r;
    u32 first_run[10];
    int i;

    random_seed(&r, 42, 1);
    for (i = 0; i < 10; i++) {
        first_run[i] = random_u32(&r);
    }

    /* Reseed with same values */
    random_seed(&r, 42, 1);
    for (i = 0; i < 10; i++) {
        EXPECT(random_u32(&r) == first_run[i]);
    }
}

/* =========================================================================
 * Different seeds → different sequences
 * ====================================================================== */

TEST(different_seeds) {
    Random a, b;
    int differ = 0;
    int i;

    random_seed(&a, 111, 1);
    random_seed(&b, 222, 1);

    for (i = 0; i < 100; i++) {
        if (random_u32(&a) != random_u32(&b)) {
            differ++;
        }
    }

    /* Overwhelmingly likely to differ on most outputs */
    EXPECT(differ > 90);
}

/* =========================================================================
 * Independent streams — same seed, different seq → different sequences
 * ====================================================================== */

TEST(independent_streams) {
    Random a, b;
    int differ = 0;
    int i;

    random_seed(&a, 42, 1);
    random_seed(&b, 42, 2);

    for (i = 0; i < 100; i++) {
        if (random_u32(&a) != random_u32(&b)) {
            differ++;
        }
    }

    EXPECT(differ > 90);
}

/* =========================================================================
 * Seeding — inc is always odd (seq << 1 | 1)
 * ====================================================================== */

TEST(inc_always_odd) {
    Random r;
    u64 seqs[5];
    int i;

    seqs[0] = 0;
    seqs[1] = 1;
    seqs[2] = 0x7FFFFFFFFFFFFFFFULL;
    seqs[3] = 0xFFFFFFFFFFFFFFFFULL;
    seqs[4] = 42;

    for (i = 0; i < 5; i++) {
        random_seed(&r, 0, seqs[i]);
        EXPECT((r.inc & 1) == 1);
    }
}

/* =========================================================================
 * random_u32 — produces non-degenerate output
 * ====================================================================== */

TEST(u32_non_degenerate) {
    Random r;
    u32 prev, curr;
    int changes = 0;
    int i;

    random_seed(&r, 1, 1);
    prev = random_u32(&r);

    for (i = 0; i < 1000; i++) {
        curr = random_u32(&r);
        if (curr != prev) changes++;
        prev = curr;
    }

    /* Should almost never produce the same value twice in a row */
    EXPECT(changes > 990);
}

/* =========================================================================
 * random_range — basic bounds
 * ====================================================================== */

TEST(range_bounds) {
    Random r;
    int i;

    random_seed(&r, 42, 1);

    /* bound == 0 → 0 */
    EXPECT(random_range(&r, 0) == 0);

    /* bound == 1 → always 0 */
    for (i = 0; i < 100; i++) {
        EXPECT(random_range(&r, 1) == 0);
    }

    /* bound == 2 → always 0 or 1 */
    for (i = 0; i < 100; i++) {
        u32 v = random_range(&r, 2);
        EXPECT(v < 2);
    }

    /* General bounds */
    for (i = 0; i < 10000; i++) {
        u32 v = random_range(&r, 100);
        EXPECT(v < 100);
    }
}

/* =========================================================================
 * random_range — large bound (exercises rejection sampling)
 * ====================================================================== */

TEST(range_large_bound) {
    Random r;
    int i;
    u32 bound = 0xFFFFFFFFu;  /* U32_MAX — maximum rejection threshold */

    random_seed(&r, 77, 1);

    for (i = 0; i < 1000; i++) {
        u32 v = random_range(&r, bound);
        EXPECT(v < bound);
    }
}

/* =========================================================================
 * random_range — power-of-two bounds (zero bias threshold)
 * ====================================================================== */

TEST(range_power_of_two) {
    Random r;
    int i;
    u32 bounds[4];
    int b;

    bounds[0] = 2;
    bounds[1] = 16;
    bounds[2] = 256;
    bounds[3] = 1024;

    random_seed(&r, 99, 1);

    for (b = 0; b < 4; b++) {
        for (i = 0; i < 1000; i++) {
            EXPECT(random_range(&r, bounds[b]) < bounds[b]);
        }
    }
}

/* =========================================================================
 * random_range — rough uniformity check
 * ====================================================================== */

TEST(range_uniformity) {
    Random r;
    u32 buckets[10];
    int i;
    u32 k;
    u32 n = 100000u;

    random_seed(&r, 42, 1);
    memset(buckets, 0, sizeof(buckets));

    /* k, not i: (int)n is negative where int has 16 bits (MSP430), and
     * the loop would draw nothing (VERIFY-097). */
    for (k = 0; k < n; k++) {
        u32 v = random_range(&r, 10);
        buckets[v]++;
    }

    /* Each bucket should get ~10000 hits. Allow 8000-12000 (generous). */
    for (i = 0; i < 10; i++) {
        EXPECT(buckets[i] > 8000);
        EXPECT(buckets[i] < 12000);
    }
}

/* =========================================================================
 * random_f64 — range [0.0, 1.0)
 * ====================================================================== */

TEST(f64_range) {
    Random r;
    int i;

    random_seed(&r, 42, 1);

    for (i = 0; i < 10000; i++) {
        f64 v = random_f64(&r);
        EXPECT(v >= 0.0);
        EXPECT(v < 1.0);
    }
}

/* =========================================================================
 * random_bool — produces both values
 * ====================================================================== */

TEST(bool_both_values) {
    Random r;
    int trues  = 0;
    int falses = 0;
    int i;

    random_seed(&r, 42, 1);

    for (i = 0; i < 10000; i++) {
        if (random_bool(&r)) {
            trues++;
        } else {
            falses++;
        }
    }

    /* Both must appear, and should be roughly balanced */
    EXPECT(trues  > 4000);
    EXPECT(falses > 4000);
}

/* =========================================================================
 * random_i32_range — basic bounds and edge cases
 * ====================================================================== */

TEST(i32_range_bounds) {
    Random r;
    int i;

    random_seed(&r, 42, 1);

    /* Normal range */
    for (i = 0; i < 10000; i++) {
        i32 v = random_i32_range(&r, 10, 20);
        EXPECT(v >= 10);
        EXPECT(v <= 20);
    }

    /* Negative range */
    for (i = 0; i < 10000; i++) {
        i32 v = random_i32_range(&r, -100, -50);
        EXPECT(v >= -100);
        EXPECT(v <= -50);
    }

    /* Crossing zero */
    for (i = 0; i < 10000; i++) {
        i32 v = random_i32_range(&r, -10, 10);
        EXPECT(v >= -10);
        EXPECT(v <= 10);
    }
}

TEST(i32_range_edge_cases) {
    Random r;
    int i;

    random_seed(&r, 42, 1);

    /* min == max → always returns min */
    for (i = 0; i < 100; i++) {
        EXPECT(random_i32_range(&r, 42, 42) == 42);
    }

    /* min > max → returns min */
    for (i = 0; i < 100; i++) {
        EXPECT(random_i32_range(&r, 10, 5) == 10);
    }

    /* Single-element range */
    for (i = 0; i < 100; i++) {
        i32 v = random_i32_range(&r, 7, 8);
        EXPECT(v == 7 || v == 8);
    }
}

/* =========================================================================
 * random_f32_range — bounds
 * ====================================================================== */

TEST(f32_range_bounds) {
    Random r;
    int i;

    random_seed(&r, 42, 1);

    for (i = 0; i < 10000; i++) {
        f32 v = random_f32_range(&r, -5.0f, 5.0f);
        EXPECT(v >= -5.0f);
        EXPECT(v < 5.0f);
    }
}

/* =========================================================================
 * random_f64_range — bounds
 * ====================================================================== */

TEST(f64_range_bounds) {
    Random r;
    int i;

    random_seed(&r, 42, 1);

    for (i = 0; i < 10000; i++) {
        f64 v = random_f64_range(&r, -100.0, 100.0);
        EXPECT(v >= -100.0);
        EXPECT(v < 100.0);
    }

    /* Tiny range */
    for (i = 0; i < 10000; i++) {
        f64 v = random_f64_range(&r, 1.0, 1.001);
        EXPECT(v >= 1.0);
        EXPECT(v < 1.001);
    }
}

/* =========================================================================
 * Spans above 2^31, and the full i32 range (VERIFY-072)
 * ====================================================================== */

TEST(i32_range_wide_spans) {
    Random r;
    int i;
    int negative = 0;
    int high = 0;

    random_seed(&r, 42, 1);

    /* The full range: before VERIFY-072, every call returned INT32_MIN. */
    for (i = 0; i < 1000; i++) {
        i32 v = random_i32_range(&r, INT32_MIN, INT32_MAX);
        if (v < 0) { negative++; }
    }
    EXPECT(negative > 400);
    EXPECT(negative < 600);

    /* Above 2^31: before VERIFY-072, a draw above INT32_MAX overflowed int
       when added to min, which UBSan reported. */
    for (i = 0; i < 1000; i++) {
        i32 v = random_i32_range(&r, INT32_MIN + 1, INT32_MAX);
        EXPECT(v > INT32_MIN);
        if (v > 1073741824) { high++; }
    }
    EXPECT(high > 100);

    for (i = 0; i < 1000; i++) {
        i32 v = random_i32_range(&r, -10, INT32_MAX);
        EXPECT(v >= -10);
    }
}

/* =========================================================================
 * The float ranges never return max (VERIFY-072)
 * ====================================================================== */

TEST(float_ranges_exclude_max) {
    Random r;
    int i;
    int below_top = 0;
    const f64 lo = 1152921504606846976.0;   /* 2^60 */

    /* Seed 90327985, stream 1: the first draw is 0xFFFFFF97, whose
       random_f64 rounds to 1.0f. Before VERIFY-072, random_f32_range
       returned 1.0f for such a draw. */
    random_seed(&r, 90327985u, 1u);
    EXPECT(random_u32(&r) == 0xFFFFFF97u);
    random_seed(&r, 90327985u, 1u);
    EXPECT(random_f32_range(&r, 0.0f, 1.0f) < 1.0f);

    /* From 2^60 to 2^60 + 1024, doubles are 256 apart, and an eighth of
       the draws round to max. Before VERIFY-072 they were returned. */
    random_seed(&r, 42, 1);
    for (i = 0; i < 1000; i++) {
        f64 v = random_f64_range(&r, lo, lo + 1024.0);
        EXPECT(v >= lo);
        EXPECT(v < (lo + 1024.0));
        if (v < (lo + 768.0)) { below_top++; }
    }
    EXPECT(below_top > 0);
}

/* =========================================================================
 * The float ranges' edges: empty, NaN, infinite, and spans that overflow
 * ====================================================================== */

TEST(float_ranges_edges) {
    Random r;
    int i;
    int negative = 0;
    volatile f64 zero  = 0.0;
    volatile f32 big32 = FLT_MAX;
    volatile f64 big64 = DBL_MAX;
    const f64 nan64 = zero / zero;
    const f32 nan32 = (f32)nan64;
    const f32 inf32 = big32 * 2.0f;
    const f64 inf64 = big64 * 2.0;

    random_seed(&r, 42, 1);

    /* !(min < max): min. */
    EXPECT(random_f32_range(&r, 1.0f, 1.0f) == 1.0f);
    EXPECT(random_f32_range(&r, 2.0f, 1.0f) == 2.0f);
    EXPECT(random_f64_range(&r, 1.0, 1.0) == 1.0);
    EXPECT(random_f64_range(&r, 2.0, 1.0) == 2.0);
    {
        const f32 v32 = random_f32_range(&r, nan32, 1.0f);
        const f64 v64 = random_f64_range(&r, nan64, 1.0);
        EXPECT(v32 != v32);
        EXPECT(v64 != v64);
    }

    /* An infinite bound: min. */
    EXPECT(random_f32_range(&r, -inf32, 1.0f) == -inf32);
    EXPECT(random_f32_range(&r, 0.0f, inf32) == 0.0f);
    EXPECT(random_f64_range(&r, -inf64, 1.0) == -inf64);
    EXPECT(random_f64_range(&r, 0.0, inf64) == 0.0);

    /* A span that overflows, the widest there is: the two halves keep
       every value finite and in range. */
    for (i = 0; i < 1000; i++) {
        const f32 v32 = random_f32_range(&r, -big32, big32);
        const f64 v64 = random_f64_range(&r, -big64, big64);
        EXPECT((v32 >= -big32) && (v32 < big32));
        EXPECT((v64 >= -big64) && (v64 < big64));
        if (v64 < 0.0) { negative++; }
    }
    EXPECT(negative > 400);
    EXPECT(negative < 600);
}

/* =========================================================================
 * Seed zero — defined behaviour (not degenerate)
 * ====================================================================== */

TEST(seed_zero) {
    Random r;
    int changes = 0;
    u32 prev, curr;
    int i;

    random_seed(&r, 0, 0);

    /* inc should still be odd */
    EXPECT((r.inc & 1) == 1);

    prev = random_u32(&r);
    for (i = 0; i < 100; i++) {
        curr = random_u32(&r);
        if (curr != prev) changes++;
        prev = curr;
    }

    /* Should still produce varied output */
    EXPECT(changes > 90);
}

/* =========================================================================
 * Known values — PCG32 as its author publishes it (VERIFY-328)
 *
 * The first round of pcg32-demo, PCG's own C program, seeded with 42 and 54
 * (pcg-random.org, "Using the Minimal C Implementation"): six numbers, then
 * 65 coins, random_range of 2, and 33 rolls of a die, random_range of 6 and
 * one more. Before VERIFY-328 random_seed started elsewhere in the sequence.
 * ====================================================================== */

TEST(known_values) {
    static const u32 numbers[6] = {
        0xA15C02B7u, 0x7B47F409u, 0xBA1D3330u, 0x83D2F293u, 0xBFA4784Bu, 0xCBED606Eu
    };
    static const char coins[] =
        "HHTTTHTHHHTHTTTHHHHHTTTHHHTHTHTHTTHTTTHHHHHHTTTTHHTTTTTHTTTTTTTHT";
    static const char rolls[] = "341122324324335231315141564662633";
    Random r;
    int i;

    random_seed(&r, 42, 54);
    for (i = 0; i < 6; i++) {
        EXPECT(random_u32(&r) == numbers[i]);
    }
    for (i = 0; coins[i] != '\0'; i++) {
        EXPECT((random_range(&r, 2) != 0u) == (coins[i] == 'H'));
    }
    for (i = 0; rolls[i] != '\0'; i++) {
        EXPECT(random_range(&r, 6) == (u32)(rolls[i] - '1'));
    }
}

/* =========================================================================
 * What is made of a given number (VERIFY-403)
 * ====================================================================== */

/* The state whose next number is n: PCG32's output undone, for no rotation. */
static Random next_is(u32 n) {
    const u64 high = (u64)n << 27u;
    Random r;
    random_seed(&r, 42, 54);
    r.state = high ^ ((high >> 18u) & 0x1FFF8000000u);      /* its bits 27 to 40 */
    return r;
}

/* The numbers that r has drawn since next_is(n) gave it, up to 9. */
static int drawn(const Random* r, u32 n) {
    Random q = next_is(n);
    int k = 0;
    while ((q.state != r->state) && (k < 9)) { (void)random_u32(&q); k++; }
    return k;
}

TEST(next_is_undoes_the_output) {
    static const u32 some[6] = { 0u, 1u, 0x3FFFu, 0x40000u, 0xDEADBEEFu, 0xFFFFFFFFu };
    int i;
    for (i = 0; i < 6; i++) {
        Random r = next_is(some[i]);
        EXPECT(random_u32(&r) == some[i]);
        EXPECT(drawn(&r, some[i]) == 1);
    }
}

/* A bound of 3 leaves one number over, 2^32 being 3 * 1431655765 + 1: 0 is
 * drawn again, 1 is the first that counts. */
TEST(range_leaves_out_what_is_over) {
    Random r = next_is(0);
    EXPECT(random_range(&r, 3) < 3u && drawn(&r, 0) > 1);
    r = next_is(1);
    EXPECT(random_range(&r, 3) == 1u && drawn(&r, 1) == 1);
    r = next_is(0xFFFFFFFFu);
    EXPECT(random_range(&r, 3) == 0u && drawn(&r, 0xFFFFFFFFu) == 1);
}

TEST(bool_is_the_lowest_bit) {
    u32 n;
    for (n = 0; n < 4u; n++) {
        Random r = next_is(n);
        EXPECT(random_bool(&r) == ((n == 1u) || (n == 3u)));
    }
}

/* Both ends of a range are in it, and nothing beyond, whatever its width. */
TEST(i32_range_has_both_ends) {
    Random r = next_is(1);
    EXPECT(random_i32_range(&r, 10, 12) == 11);
    r = next_is(2);
    EXPECT(random_i32_range(&r, 10, 12) == 12);
    r = next_is(3);
    EXPECT(random_i32_range(&r, 10, 12) == 10);
    r = next_is(0);
    EXPECT(random_i32_range(&r, INT32_MIN, INT32_MAX) == INT32_MIN);
    r = next_is(0xFFFFFFFFu);
    EXPECT(random_i32_range(&r, INT32_MIN, INT32_MAX) == INT32_MAX);
    r = next_is(0xFFFFFFFEu);                               /* one value less: */
    EXPECT(random_i32_range(&r, INT32_MIN, INT32_MAX - 1) == INT32_MAX - 1);
    r = next_is(0xFFFFFFFFu);                               /* 2^32 - 1 counts as 0 */
    EXPECT(random_i32_range(&r, INT32_MIN, INT32_MAX - 1) == INT32_MIN);
}

/* The start of a range, a quarter of the way, half and three quarters: of one
 * from 2 to 6, and of the widest, where the sum may be rounded once. */
TEST(float_ranges_in_between) {
    static const u32 part[4] = { 0u, 0x40000000u, 0x80000000u, 0xC0000000u };
    static const f32 narrow[4] = { 2.0f, 3.0f, 4.0f, 5.0f };
    static const f32 wide[4] = { -FLT_MAX, -0.5f * FLT_MAX, 0.0f, 0.5f * FLT_MAX };
    static const f64 broad[4] = { -DBL_MAX, -0.5 * DBL_MAX, 0.0, 0.5 * DBL_MAX };
    int i;
    for (i = 0; i < 4; i++) {
        f32 v;
        f64 w;
        Random r = next_is(part[i]);
        v = random_f32_range(&r, 2.0f, 6.0f);
        EXPECT((v >= narrow[i]) && (v <= narrow[i]));
        r = next_is(part[i]);
        v = random_f32_range(&r, -FLT_MAX, FLT_MAX);
        EXPECT(((v - wide[i]) <= (FLT_MAX * FLT_EPSILON)) && ((wide[i] - v) <= (FLT_MAX * FLT_EPSILON)));
        r = next_is(part[i]);
        w = random_f64_range(&r, 2.0, 6.0);
        EXPECT((w >= (f64)narrow[i]) && (w <= (f64)narrow[i]));
        r = next_is(part[i]);
        w = random_f64_range(&r, -DBL_MAX, DBL_MAX);
        EXPECT(((w - broad[i]) <= (DBL_MAX * DBL_EPSILON)) && ((broad[i] - w) <= (DBL_MAX * DBL_EPSILON)));
    }
}

/* =========================================================================
 * Entry points
 * ====================================================================== */

#ifdef CANON_FUZZING

int LLVMFuzzerTestOneInput(const unsigned char *data, size_t size) {
    Random r;
    u32 bound;
    i32 min_val, max_val;

    if (size < 16) return 0;

    /* Use first 8 bytes as seed, next 8 as seq */
    {
        u64 seed = 0, seq = 0;
        memcpy(&seed, data,     8);
        memcpy(&seq,  data + 8, 8);
        random_seed(&r, seed, seq);
    }

    /* inc must always be odd */
    if ((r.inc & 1) != 1) __builtin_trap();

    /* Exercise core generation */
    (void)random_u32(&r);
    (void)random_bool(&r);

    /* f64 must be in [0.0, 1.0) */
    {
        f64 v = random_f64(&r);
        if (v < 0.0 || v >= 1.0) __builtin_trap();
    }

    /* random_range with fuzzed bound */
    if (size >= 20) {
        memcpy(&bound, data + 16, 4);
        if (bound > 0) {
            u32 v = random_range(&r, bound);
            if (v >= bound) __builtin_trap();
        }
    }

    /* random_i32_range with fuzzed min/max */
    if (size >= 28) {
        memcpy(&min_val, data + 20, 4);
        memcpy(&max_val, data + 24, 4);
        if (min_val < max_val) {
            i32 v = random_i32_range(&r, min_val, max_val);
            if (v < min_val || v > max_val) __builtin_trap();
        }
    }

    /* random_f64_range */
    {
        f64 v = random_f64_range(&r, -1000.0, 1000.0);
        if (v < -1000.0 || v >= 1000.0) __builtin_trap();
    }

    return 0;
}

#else

/* No generator, for each function that asks, by its message. */
TEST(contracts_fire) {
    #define NO_RANDOM FIRES_NULL(Random*)
    EXPECT_FIRES((void)random_u32(NO_RANDOM),                   "random_u32: r is NULL");
    EXPECT_FIRES(random_seed(NO_RANDOM, 1u, 1u),                "random_seed: r is NULL");
    EXPECT_FIRES((void)random_range(NO_RANDOM, 6u),             "random_range: r is NULL");
    EXPECT_FIRES((void)random_i32_range(NO_RANDOM, 1, 6),       "random_i32_range: r is NULL");
    EXPECT_FIRES((void)random_f32_range(NO_RANDOM, 0.0f, 1.0f), "random_f32_range: r is NULL");
    EXPECT_FIRES((void)random_f64_range(NO_RANDOM, 0.0, 1.0),   "random_f64_range: r is NULL");
    #undef NO_RANDOM
}

int main(void) {
    RUN(unseeded_refused);
    RUN(struct_size);
    RUN(determinism);
    RUN(reseed_restarts);
    RUN(different_seeds);
    RUN(independent_streams);
    RUN(inc_always_odd);
    RUN(u32_non_degenerate);
    RUN(range_bounds);
    RUN(range_large_bound);
    RUN(range_power_of_two);
    RUN(range_uniformity);
    RUN(f64_range);
    RUN(bool_both_values);
    RUN(i32_range_bounds);
    RUN(i32_range_edge_cases);
    RUN(f32_range_bounds);
    RUN(f64_range_bounds);
    RUN(i32_range_wide_spans);
    RUN(float_ranges_exclude_max);
    RUN(float_ranges_edges);
    RUN(seed_zero);
    RUN(known_values);
    RUN(next_is_undoes_the_output);
    RUN(range_leaves_out_what_is_over);
    RUN(bool_is_the_lowest_bit);
    RUN(i32_range_has_both_ends);
    RUN(float_ranges_in_between);
    RUN(contracts_fire);

    printf("\nrandom_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}

#endif /* CANON_FUZZING */
