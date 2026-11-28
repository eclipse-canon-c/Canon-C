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
 * @file sizes_test.c
 * @brief Unit tests for sizes.h. The tests of the integer limits and the
 *        platform information are types_test.c's, those of the tags
 *        ptr_test.c's (VERIFY-141), with the headers that hold them.
 *
 * Coverage
 * ───────────────────────────────────────────────────────────────────────────
 *   Size literals            — CANON_KB, CANON_MB, CANON_GB
 *   Alignment constants      — CANON_DEFAULT_ALIGN, CANON_CACHE_LINE,
 *                              CANON_SIMD_ALIGN, CANON_SIMD_ALIGN_AVX,
 *                              CANON_SIMD_ALIGN_AVX512, CANON_PAGE_SIZE,
 *                              CANON_ATOMIC_ALIGN
 *   CANON_ALIGN_MAX()        — picks the larger of two alignments
 *   Capacity limits          — CANON_VEC_MAX_CAPACITY,
 *                              CANON_STRING_MAX_SIZE, CANON_ARENA_MAX_SIZE
 *   SBO thresholds           — CANON_SSO_THRESHOLD, CANON_SVO_THRESHOLD
 *   Growth factor            — CANON_GROWTH_FACTOR_NUM/DENOM,
 *                              CANON_MIN_ALLOCATION
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   No 0b binary literals. Variables declared before use (C99).
 *   static_require() is used for compile-time invariants; EXPECT() for
 *   runtime assertions.
 */

/* Pull in CANON_CONTRACT_IMPL so static_require() compiles. */
#define CANON_CONTRACT_IMPL
#include "contract.h"   /* for static_require() */
#include "sizes.h"


#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* =========================================================================
 * Minimal test framework
 * ====================================================================== */

static int g_pass = 0;
static int g_fail = 0;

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
 * Compile-time invariants via static_require()
 *
 * These fire at compile time if violated — that is the test.
 * If this file compiles, all static_require() assertions passed.
 * ====================================================================== */

/* Size literals have correct values */
static_require(CANON_KB == (usize)1024,                                kb_is_1024);
static_require(CANON_MB == (usize)1024 * (usize)1024,                  mb_is_1048576);
static_require(CANON_GB == (usize)1024 * (usize)1024 * (usize)1024,    gb_is_correct);

/* Alignment constants are powers of two and at least 1 */
static_require(CANON_DEFAULT_ALIGN    >= 1, default_align_at_least_1);
static_require(CANON_CACHE_LINE       >= 1, cache_line_at_least_1);
static_require(CANON_SIMD_ALIGN       >= 1, simd_align_at_least_1);
static_require(CANON_SIMD_ALIGN_AVX   >= 1, simd_align_avx_at_least_1);
static_require(CANON_SIMD_ALIGN_AVX512 >= 1, simd_align_avx512_at_least_1);
static_require(CANON_PAGE_SIZE        >= 1, page_size_at_least_1);
static_require(CANON_ATOMIC_ALIGN     >= 1, atomic_align_at_least_1);

/* Hierarchy: each wider SIMD alignment >= the narrower one */
static_require(CANON_SIMD_ALIGN_AVX    >= CANON_SIMD_ALIGN,
               avx_align_at_least_simd);
static_require(CANON_SIMD_ALIGN_AVX512 >= CANON_SIMD_ALIGN_AVX,
               avx512_align_at_least_avx);

/* Capacity limits are positive and sensibly ordered */
static_require(CANON_VEC_MAX_CAPACITY  > 0, vec_max_capacity_positive);
static_require(CANON_STRING_MAX_SIZE   > 0, string_max_size_positive);
static_require(CANON_ARENA_MAX_SIZE    > 0, arena_max_size_positive);

/* SBO thresholds are positive */
static_require(CANON_SSO_THRESHOLD > 0, sso_threshold_positive);
static_require(CANON_SVO_THRESHOLD > 0, svo_threshold_positive);

/* Growth factor is > 1 (num > denom) */
static_require(CANON_GROWTH_FACTOR_NUM  > CANON_GROWTH_FACTOR_DENOM,
               growth_factor_greater_than_one);
static_require(CANON_MIN_ALLOCATION > 0, min_allocation_positive);

/* =========================================================================
 * Size literals
 * ====================================================================== */

static void test_size_literals(void) {
    EXPECT(CANON_KB == (usize)1024);
    EXPECT(CANON_MB == (usize)1024 * CANON_KB);
    EXPECT(CANON_GB == (usize)1024 * CANON_MB);

    /* Hierarchy */
    EXPECT(CANON_MB > CANON_KB);
    EXPECT(CANON_GB > CANON_MB);

    /* GB fits in usize on both 32-bit and 64-bit */
    EXPECT(CANON_GB <= CANON_USIZE_MAX);
}

/* =========================================================================
 * Alignment constants
 * ====================================================================== */

/* Helper: returns 1 if n is a power of two, 0 otherwise */
static int is_pow2(usize n) {
    return (n > 0) && ((n & (n - 1)) == 0);
}

static void test_alignment_constants(void) {
    /* Every alignment constant must be a power of two */
    EXPECT(is_pow2(CANON_DEFAULT_ALIGN));
    EXPECT(is_pow2(CANON_CACHE_LINE));
    EXPECT(is_pow2(CANON_SIMD_ALIGN));
    EXPECT(is_pow2(CANON_SIMD_ALIGN_AVX));
    EXPECT(is_pow2(CANON_SIMD_ALIGN_AVX512));
    EXPECT(is_pow2(CANON_PAGE_SIZE));
    EXPECT(is_pow2(CANON_ATOMIC_ALIGN));

    /* Minimum expected values (documented defaults) */
    EXPECT(CANON_DEFAULT_ALIGN    >= (usize)8);
    EXPECT(CANON_CACHE_LINE       >= (usize)32);
    EXPECT(CANON_SIMD_ALIGN       >= (usize)16);
    EXPECT(CANON_SIMD_ALIGN_AVX   >= (usize)32);
    EXPECT(CANON_SIMD_ALIGN_AVX512 >= (usize)64);
    EXPECT(CANON_PAGE_SIZE        >= (usize)4096);
    EXPECT(CANON_ATOMIC_ALIGN     >= (usize)8);

    /* Documented hierarchy */
    EXPECT(CANON_SIMD_ALIGN_AVX    >= CANON_SIMD_ALIGN);
    EXPECT(CANON_SIMD_ALIGN_AVX512 >= CANON_SIMD_ALIGN_AVX);
}

/* =========================================================================
 * CANON_ALIGN_MAX()
 * ====================================================================== */

static void test_align_max(void) {
    EXPECT(CANON_ALIGN_MAX((usize)8,  (usize)16) == (usize)16);
    EXPECT(CANON_ALIGN_MAX((usize)16, (usize)8)  == (usize)16);
    EXPECT(CANON_ALIGN_MAX((usize)32, (usize)32) == (usize)32);
    EXPECT(CANON_ALIGN_MAX((usize)1,  (usize)64) == (usize)64);
    EXPECT(CANON_ALIGN_MAX((usize)64, (usize)1)  == (usize)64);

    /* With named constants */
    EXPECT(CANON_ALIGN_MAX(CANON_SIMD_ALIGN, CANON_SIMD_ALIGN_AVX) ==
           CANON_SIMD_ALIGN_AVX);
    EXPECT(CANON_ALIGN_MAX(CANON_DEFAULT_ALIGN, CANON_CACHE_LINE) >=
           CANON_DEFAULT_ALIGN);
    EXPECT(CANON_ALIGN_MAX(CANON_DEFAULT_ALIGN, CANON_CACHE_LINE) >=
           CANON_CACHE_LINE);
}

/* =========================================================================
 * Capacity limits
 * ====================================================================== */

static void test_capacity_limits(void) {
    /* All positive */
    EXPECT(CANON_VEC_MAX_CAPACITY > (usize)0);
    EXPECT(CANON_STRING_MAX_SIZE  > (usize)0);
    EXPECT(CANON_ARENA_MAX_SIZE   > (usize)0);

    /* All fit in usize */
    EXPECT(CANON_VEC_MAX_CAPACITY  <= CANON_USIZE_MAX);
    EXPECT(CANON_STRING_MAX_SIZE   <= CANON_USIZE_MAX);
    EXPECT(CANON_ARENA_MAX_SIZE    <= CANON_USIZE_MAX);

    /* Default values: vec and arena are 1 GiB, string is 16 MiB */
    EXPECT(CANON_VEC_MAX_CAPACITY  >= CANON_MB);
    EXPECT(CANON_STRING_MAX_SIZE   >= CANON_KB);
    EXPECT(CANON_ARENA_MAX_SIZE    >= CANON_MB);

    /* String max < vec max (string is typically smaller) */
    EXPECT(CANON_STRING_MAX_SIZE <= CANON_VEC_MAX_CAPACITY);
}

/* =========================================================================
 * Small buffer optimization thresholds
 * ====================================================================== */

static void test_sbo_thresholds(void) {
    /* SSO: 23 bytes is the standard "fits in 24-byte struct" value */
    EXPECT(CANON_SSO_THRESHOLD >= (usize)1);
    EXPECT(CANON_SSO_THRESHOLD <= (usize)255);  /* must fit in u8 length field */

    /* SVO: must hold at least one element */
    EXPECT(CANON_SVO_THRESHOLD >= (usize)1);

    /* Both fit comfortably in usize */
    EXPECT(CANON_SSO_THRESHOLD <= CANON_USIZE_MAX);
    EXPECT(CANON_SVO_THRESHOLD <= CANON_USIZE_MAX);
}

/* =========================================================================
 * Growth factor
 * ====================================================================== */

static void test_growth_factor(void) {
    usize old_cap = 16;
    usize new_cap = old_cap * CANON_GROWTH_FACTOR_NUM / CANON_GROWTH_FACTOR_DENOM;

    /* Growth factor > 1 means new_cap > old_cap */
    EXPECT(new_cap > old_cap);

    /* Growth factor denominator is non-zero */
    EXPECT(CANON_GROWTH_FACTOR_DENOM > (usize)0);

    /* Minimum allocation is positive and a reasonable size */
    EXPECT(CANON_MIN_ALLOCATION >= (usize)1);
    EXPECT(CANON_MIN_ALLOCATION <= CANON_VEC_MAX_CAPACITY);

    /* Applying growth repeatedly never stalls (always strictly increases) */
    {
        usize cap = CANON_MIN_ALLOCATION;
        int idx;
        for (idx = 0; idx < 8; idx++) {
            usize next = cap * CANON_GROWTH_FACTOR_NUM / CANON_GROWTH_FACTOR_DENOM;
            EXPECT(next > cap);
            cap = next;
        }
    }
}

/* =========================================================================
 * main
 * ====================================================================== */

int main(void) {
    test_size_literals();
    test_alignment_constants();
    test_align_max();
    test_capacity_limits();
    test_sbo_thresholds();
    test_growth_factor();

    printf("\nsizes_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
