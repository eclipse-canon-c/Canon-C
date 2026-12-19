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
 * @file saturating_test.c
 * @brief Unit tests (and optional fuzz harness) for saturating.h
 *
 * Build modes
 * ───────────────────────────────────────────────────────────────────────────
 *   Unit test  (default)  : int main(void) runs all TEST() groups
 *   Fuzz twin  (CANON_FUZZING defined by CMake):
 *              LLVMFuzzerTestOneInput checks the 64-bit, usize and isize
 *              functions on arbitrary operands against the same reference
 *
 * The reference
 * ───────────────────────────────────────────────────────────────────────────
 *   Each function is checked against its exact result, clamped, computed
 *   independently of saturating.h: the operands widened to 128 bits, as a
 *   pair of u64 words in two's complement, where no sum, difference or
 *   product of two 64-bit operands can wrap (an unsigned product, which
 *   can reach 2^128 - 2^65 + 1, is compared as unsigned); for a type of 32
 *   bits or fewer, in u64 or i64, which hold its exact results. Every conversion it makes is
 *   to an unsigned type, and so defined; a signed result is compared
 *   through its u64 image. The 8-bit functions are also checked for every
 *   pair of operands, against int arithmetic.
 *
 * Values
 * ───────────────────────────────────────────────────────────────────────────
 *   For each type: every pair of its edge values (0, 1, 2, the bounds and
 *   their neighbours, the halves of the bounds, and the values around the
 *   square root of the bound, where a product starts to saturate), then
 *   pairs from a fixed pseudo-random sequence (xorshift64), the same on
 *   every platform. usize and isize take their bounds from <stdint.h>, at
 *   whatever width the platform gives them.
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   C99; correct at a 16-bit int (every narrow operand is widened before
 *   arithmetic) and at any width of size_t up to 64 bits. One line of
 *   output at the end, so that it runs as fast under a simulator.
 */

#include "saturating.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

/* A mismatch found in a loop: counted, and its first operands printed. */
static unsigned long g_mismatch = 0;

static CANON_MAYBE_UNUSED void mismatch(const char *fn, u64 a, u64 b) {
    if (g_mismatch == 0u) {
        fprintf(stderr, "FAIL  %s(0x%08lx%08lx, 0x%08lx%08lx)\n", fn,
                (unsigned long)(a >> 32), (unsigned long)(a & 0xFFFFFFFFu),
                (unsigned long)(b >> 32), (unsigned long)(b & 0xFFFFFFFFu));
    }
    g_mismatch++;
}

/* =========================================================================
 * The reference: 128-bit two's complement in two u64 words
 * ====================================================================== */

typedef struct { u64 hi; u64 lo; } w128;

static CANON_MAYBE_UNUSED w128 w_from_u64(u64 v) { w128 r; r.hi = 0u; r.lo = v; return r; }

static CANON_MAYBE_UNUSED w128 w_from_i64(i64 v) {
    w128 r;
    r.lo = (u64)v;                          /* defined: modulo 2^64 */
    r.hi = (v < 0) ? ~(u64)0u : (u64)0u;
    return r;
}

static CANON_MAYBE_UNUSED w128 w_add(w128 a, w128 b) {
    w128 r;
    r.lo = a.lo + b.lo;
    r.hi = a.hi + b.hi + ((r.lo < a.lo) ? 1u : 0u);
    return r;
}

static CANON_MAYBE_UNUSED w128 w_neg(w128 a) {
    w128 r;
    r.lo = ~a.lo + 1u;
    r.hi = ~a.hi + ((r.lo == 0u) ? 1u : 0u);
    return r;
}

static CANON_MAYBE_UNUSED w128 w_sub(w128 a, w128 b) { return w_add(a, w_neg(b)); }

/* The unsigned product of two 64-bit values, in 32-bit halves. */
static CANON_MAYBE_UNUSED w128 w_mul_u64(u64 a, u64 b) {
    u64 a0 = a & 0xFFFFFFFFu, a1 = a >> 32;
    u64 b0 = b & 0xFFFFFFFFu, b1 = b >> 32;
    u64 p00 = a0 * b0, p01 = a0 * b1, p10 = a1 * b0, p11 = a1 * b1;
    u64 mid = (p00 >> 32) + (p01 & 0xFFFFFFFFu) + (p10 & 0xFFFFFFFFu);
    w128 r;
    r.lo = (mid << 32) | (p00 & 0xFFFFFFFFu);
    r.hi = p11 + (p01 >> 32) + (p10 >> 32) + (mid >> 32);
    return r;
}

static CANON_MAYBE_UNUSED int w_is_neg(w128 a) { return (a.hi >> 63) != 0u; }

/* a < b, signed */
static CANON_MAYBE_UNUSED int w_lt(w128 a, w128 b) {
    int na = w_is_neg(a), nb = w_is_neg(b);
    if (na != nb) { return na; }
    if (a.hi != b.hi) { return a.hi < b.hi; }
    return a.lo < b.lo;
}

/* The signed product of two 64-bit values. */
static CANON_MAYBE_UNUSED w128 w_mul_i64(i64 a, i64 b) {
    u64 ma = (a < 0) ? (u64)0u - (u64)a : (u64)a;    /* |a|, even at the minimum */
    u64 mb = (b < 0) ? (u64)0u - (u64)b : (u64)b;
    w128 p = w_mul_u64(ma, mb);
    return ((a < 0) != (b < 0)) ? w_neg(p) : p;
}

/* The exact value x, clamped to [lo, hi], as the u64 image of the result. */
static CANON_MAYBE_UNUSED u64 w_clamp(w128 x, w128 lo, w128 hi) {
    if (w_lt(x, lo)) { return lo.lo; }
    if (w_lt(hi, x)) { return hi.lo; }
    return x.lo;
}

/* Each reference first takes the types of 32 bits or fewer, whose exact
 * results fit in 64: cheaper on a 16-bit core under a simulator. */
#define NARROW(max) ((u64)(max) <= 0xFFFFFFFFu)

static CANON_MAYBE_UNUSED u64 ref_uadd(u64 a, u64 b, u64 max) {
    if (NARROW(max)) { return (a + b > max) ? max : a + b; }
    return w_clamp(w_add(w_from_u64(a), w_from_u64(b)), w_from_u64(0u), w_from_u64(max));
}
static CANON_MAYBE_UNUSED u64 ref_usub(u64 a, u64 b, u64 max) {
    if (NARROW(max)) { return (a < b) ? 0u : a - b; }
    return w_clamp(w_sub(w_from_u64(a), w_from_u64(b)), w_from_u64(0u), w_from_u64(max));
}
/* An unsigned product reaches 2^128 - 2^65 + 1, past the signed range of
 * 128 bits that w_clamp reads: it is compared as unsigned. */
static CANON_MAYBE_UNUSED u64 ref_umul(u64 a, u64 b, u64 max) {
    w128 p;
    if (NARROW(max)) { return (a * b > max) ? max : a * b; }
    p = w_mul_u64(a, b);
    return ((p.hi != 0u) || (p.lo > max)) ? max : p.lo;
}
static CANON_MAYBE_UNUSED u64 ref_sclamp64(i64 x, i64 min, i64 max) {
    return (u64)((x < min) ? min : ((x > max) ? max : x));
}
static CANON_MAYBE_UNUSED u64 ref_sadd(i64 a, i64 b, i64 min, i64 max) {
    if (NARROW(max)) { return ref_sclamp64(a + b, min, max); }
    return w_clamp(w_add(w_from_i64(a), w_from_i64(b)), w_from_i64(min), w_from_i64(max));
}
static CANON_MAYBE_UNUSED u64 ref_ssub(i64 a, i64 b, i64 min, i64 max) {
    if (NARROW(max)) { return ref_sclamp64(a - b, min, max); }
    return w_clamp(w_sub(w_from_i64(a), w_from_i64(b)), w_from_i64(min), w_from_i64(max));
}
static CANON_MAYBE_UNUSED u64 ref_smul(i64 a, i64 b, i64 min, i64 max) {
    if (NARROW(max)) { return ref_sclamp64(a * b, min, max); }
    return w_clamp(w_mul_i64(a, b), w_from_i64(min), w_from_i64(max));
}

/* =========================================================================
 * The values: each type's edges, and a pseudo-random sequence
 * ====================================================================== */

#define NEDGE 24

/* The unsigned edges of a type whose maximum is max, and whose product
 * saturates from about s * s, s the square root of max, rounded down. */
static CANON_MAYBE_UNUSED void u_edges(u64 max, u64 s, u64 *v) {
    v[0] = 0u;  v[1] = 1u;  v[2] = 2u;  v[3] = 3u;
    v[4] = max; v[5] = max - 1u; v[6] = max - 2u;
    v[7] = max / 2u; v[8] = max / 2u + 1u; v[9] = max / 2u - 1u;
    v[10] = max / 3u; v[11] = max / 3u + 1u;
    v[12] = s; v[13] = s + 1u; v[14] = s - 1u; v[15] = s + 2u;
    v[16] = max / s; v[17] = max / s + 1u; v[18] = max / (s + 1u);
    v[19] = 16u; v[20] = 255u & max; v[21] = (max >> 4);
    v[22] = (max >> 1) ^ (max >> 3); v[23] = max - (max >> 2);
}

/* The signed edges of a type of bounds [min, max], s as above. */
static CANON_MAYBE_UNUSED void s_edges(i64 min, i64 max, i64 s, i64 *v) {
    v[0] = 0; v[1] = 1; v[2] = -1; v[3] = 2; v[4] = -2;
    v[5] = max; v[6] = max - 1; v[7] = min; v[8] = min + 1;
    v[9] = max / 2; v[10] = max / 2 + 1; v[11] = min / 2; v[12] = min / 2 - 1;
    v[13] = s; v[14] = s + 1; v[15] = -s; v[16] = -s - 1;
    v[17] = max / s; v[18] = max / s + 1; v[19] = min / s; v[20] = min / s - 1;
    v[21] = max / 3; v[22] = min / 3; v[23] = -max;
}

static u64 g_rng = 0x9E3779B97F4A7C15u;

static CANON_MAYBE_UNUSED u64 next_u64(void) {
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 7;
    g_rng ^= g_rng << 17;
    return g_rng;
}

#define NRANDOM 200

/* A value in [0, max], max one less than a power of two: the sequence's
 * low bits, shifted down by 0 to the width less 1, so that values of every
 * magnitude come. */
static CANON_MAYBE_UNUSED u64 u_random(u64 max) {
    unsigned width = 1u;              /* at least 1: no remainder by 0 */
    u64 m = max >> 1;
    while (m != 0u) { width++; m >>= 1; }
    return (next_u64() & max) >> (unsigned)(next_u64() % width);
}

/* A value in [min, max]: a magnitude up to max, then a sign; now and then
 * the minimum, which no magnitude up to max reaches. */
static CANON_MAYBE_UNUSED i64 s_random(i64 min, i64 max) {
    i64 v = (i64)u_random((u64)max);
    if ((next_u64() & 1u) != 0u) { v = -v; }
    if ((next_u64() & 63u) == 0u) { v = min; }
    return v;
}

/* =========================================================================
 * The 8-bit functions: every pair of operands
 * ====================================================================== */

TEST(u8_every_pair) {
    unsigned a, b;
    unsigned long bad = 0u;
    for (a = 0u; a <= 255u; a++) {
        for (b = 0u; b <= 255u; b++) {
            unsigned long s = (unsigned long)a + b, p = (unsigned long)a * b;
            u8 ws = (u8)((s > 255u) ? 255u : s);
            u8 wd = (u8)((a >= b) ? a - b : 0u);
            u8 wp = (u8)((p > 255u) ? 255u : p);
            if (saturating_add_u8((u8)a, (u8)b) != ws) { bad++; mismatch("saturating_add_u8", a, b); }
            if (saturating_sub_u8((u8)a, (u8)b) != wd) { bad++; mismatch("saturating_sub_u8", a, b); }
            if (saturating_mul_u8((u8)a, (u8)b) != wp) { bad++; mismatch("saturating_mul_u8", a, b); }
        }
    }
    EXPECT(bad == 0u);
}

static CANON_MAYBE_UNUSED long clamp8(long v) { return (v > 127) ? 127 : ((v < -128) ? -128 : v); }

TEST(i8_every_pair) {
    int a, b;
    unsigned long bad = 0u;
    for (a = -128; a <= 127; a++) {
        for (b = -128; b <= 127; b++) {
            long s = clamp8((long)a + b), d = clamp8((long)a - b), p = clamp8((long)a * b);
            if ((long)saturating_add_i8((i8)a, (i8)b) != s) { bad++; mismatch("saturating_add_i8", (u64)(i64)a, (u64)(i64)b); }
            if ((long)saturating_sub_i8((i8)a, (i8)b) != d) { bad++; mismatch("saturating_sub_i8", (u64)(i64)a, (u64)(i64)b); }
            if ((long)saturating_mul_i8((i8)a, (i8)b) != p) { bad++; mismatch("saturating_mul_i8", (u64)(i64)a, (u64)(i64)b); }
        }
    }
    EXPECT(bad == 0u);
}

/* =========================================================================
 * Every width: the edges, pair by pair, and the pseudo-random pairs
 *
 * Each function is reached through an adapter that takes and returns
 * 64-bit values, the result as its u64 image (that of a negative value is
 * defined), so that one loop checks every width: small, where a 16-bit
 * target's memory is.
 * ====================================================================== */

typedef u64 (*u_op)(u64, u64);
typedef u64 (*s_op)(i64, i64);

#define U_ADAPTER(OP, T) \
    static CANON_MAYBE_UNUSED u64 u_##OP##_##T(u64 a, u64 b) { return (u64)saturating_##OP##_##T((T)a, (T)b); }
#define S_ADAPTER(OP, T) \
    static CANON_MAYBE_UNUSED u64 s_##OP##_##T(i64 a, i64 b) { return (u64)(i64)saturating_##OP##_##T((T)a, (T)b); }
#define ADAPTERS(T, ADAPT) ADAPT(add, T) ADAPT(sub, T) ADAPT(mul, T)

ADAPTERS(u8, U_ADAPTER)
ADAPTERS(u16, U_ADAPTER)
ADAPTERS(u32, U_ADAPTER)
ADAPTERS(u64, U_ADAPTER)
ADAPTERS(usize, U_ADAPTER)
ADAPTERS(i8, S_ADAPTER)
ADAPTERS(i16, S_ADAPTER)
ADAPTERS(i32, S_ADAPTER)
ADAPTERS(i64, S_ADAPTER)
ADAPTERS(isize, S_ADAPTER)

/* Checks one unsigned type's three functions, of maximum max, square root
 * s; name the type's, for a mismatch's line. */
static CANON_MAYBE_UNUSED void check_unsigned(const char *name, u_op add, u_op sub, u_op mul,
                                              u64 max, u64 s) {
    u64 v[NEDGE];
    unsigned i, j;
    unsigned long bad = 0u;
    u_edges(max, s, v);
    for (i = 0u; i < (unsigned)(NEDGE + NRANDOM); i++) {
        for (j = 0u; j < ((i < (unsigned)NEDGE) ? (unsigned)NEDGE : 1u); j++) {
            u64 a = (i < (unsigned)NEDGE) ? v[i] : u_random(max);
            u64 b = (i < (unsigned)NEDGE) ? v[j] : u_random(max);
            if (add(a, b) != ref_uadd(a, b, max)) { bad++; mismatch(name, a, b); }
            if (sub(a, b) != ref_usub(a, b, max)) { bad++; mismatch(name, a, b); }
            if (mul(a, b) != ref_umul(a, b, max)) { bad++; mismatch(name, a, b); }
        }
    }
    EXPECT(bad == 0u);
}

/* Checks one signed type's three functions, of bounds [min, max]. */
static CANON_MAYBE_UNUSED void check_signed(const char *name, s_op add, s_op sub, s_op mul,
                                            i64 min, i64 max, i64 s) {
    i64 v[NEDGE];
    unsigned i, j;
    unsigned long bad = 0u;
    s_edges(min, max, s, v);
    for (i = 0u; i < (unsigned)(NEDGE + NRANDOM); i++) {
        for (j = 0u; j < ((i < (unsigned)NEDGE) ? (unsigned)NEDGE : 1u); j++) {
            i64 a = (i < (unsigned)NEDGE) ? v[i] : s_random(min, max);
            i64 b = (i < (unsigned)NEDGE) ? v[j] : s_random(min, max);
            if (add(a, b) != ref_sadd(a, b, min, max)) { bad++; mismatch(name, (u64)a, (u64)b); }
            if (sub(a, b) != ref_ssub(a, b, min, max)) { bad++; mismatch(name, (u64)a, (u64)b); }
            if (mul(a, b) != ref_smul(a, b, min, max)) { bad++; mismatch(name, (u64)a, (u64)b); }
        }
    }
    EXPECT(bad == 0u);
}

/* The square root of a maximum, rounded down: a few steps of Newton's. */
static CANON_MAYBE_UNUSED u64 isqrt(u64 m) {
    u64 x = (m >> 32) ? 0xFFFFFFFFu : ((m >> 16) ? 0xFFFFu : 0xFFu);
    unsigned k;
    for (k = 0u; k < 64u; k++) {
        u64 y = (x + m / x) / 2u;
        if (y >= x) { break; }
        x = y;
    }
    while (x * x > m) { x--; }
    return x;
}

TEST(unsigned_widths) {
    check_unsigned("u8", u_add_u8, u_sub_u8, u_mul_u8, CANON_U8_MAX, 15u);
    check_unsigned("u16", u_add_u16, u_sub_u16, u_mul_u16, CANON_U16_MAX, 255u);
    check_unsigned("u32", u_add_u32, u_sub_u32, u_mul_u32, CANON_U32_MAX, 65535u);
    check_unsigned("u64", u_add_u64, u_sub_u64, u_mul_u64, CANON_U64_MAX, 4294967295u);
    check_unsigned("usize", u_add_usize, u_sub_usize, u_mul_usize, CANON_USIZE_MAX,
                   isqrt((u64)CANON_USIZE_MAX));
}

TEST(signed_widths) {
    check_signed("i8", s_add_i8, s_sub_i8, s_mul_i8, CANON_I8_MIN, CANON_I8_MAX, 11);
    check_signed("i16", s_add_i16, s_sub_i16, s_mul_i16, CANON_I16_MIN, CANON_I16_MAX, 181);
    check_signed("i32", s_add_i32, s_sub_i32, s_mul_i32, CANON_I32_MIN, CANON_I32_MAX, 46340);
    check_signed("i64", s_add_i64, s_sub_i64, s_mul_i64, CANON_I64_MIN, CANON_I64_MAX, 3037000499);
    check_signed("isize", s_add_isize, s_sub_isize, s_mul_isize, CANON_ISIZE_MIN, CANON_ISIZE_MAX,
                 (i64)isqrt((u64)CANON_ISIZE_MAX));
}

/* =========================================================================
 * Named cases: what the header's comment shows, and each bound reached
 * ====================================================================== */

TEST(examples) {
    /* the header's own */
    EXPECT(saturating_add_u8(200, 100) == 255);
    EXPECT(saturating_sub_u8(10, 20) == 0);
    EXPECT(saturating_mul_i16(-300, 200) == CANON_I16_MIN);
    EXPECT(saturating_sub_i32(CANON_I32_MIN, 1) == CANON_I32_MIN);
    /* each special case of the 64-bit signed product */
    EXPECT(saturating_mul_i64(CANON_I64_MIN, -1) == CANON_I64_MAX);
    EXPECT(saturating_mul_i64(CANON_I64_MIN, 1) == CANON_I64_MIN);
    EXPECT(saturating_mul_i64(-1, CANON_I64_MIN) == CANON_I64_MAX);
    EXPECT(saturating_mul_i64(CANON_I64_MIN, 2) == CANON_I64_MIN);
    EXPECT(saturating_mul_i64((i64)1 << 32, (i64)1 << 31) == CANON_I64_MAX);
    EXPECT(saturating_mul_i64(-((i64)1 << 32), (i64)1 << 31) == CANON_I64_MIN);
    EXPECT(saturating_mul_i64(-((i64)1 << 32), -((i64)1 << 31)) == CANON_I64_MAX);
    EXPECT(saturating_mul_i64((i64)1 << 31, -((i64)1 << 32)) == CANON_I64_MIN);
    /* at the platform's widths of size_t and ptrdiff_t */
    EXPECT(saturating_sub_usize(0u, 1u) == 0u);
    EXPECT(saturating_mul_usize(CANON_USIZE_MAX, 2u) == CANON_USIZE_MAX);
    EXPECT(saturating_mul_isize(CANON_ISIZE_MIN, -1) == CANON_ISIZE_MAX);
    EXPECT(saturating_sub_isize(0, CANON_ISIZE_MIN) == CANON_ISIZE_MAX);
}

/* The reference itself, at values whose results are known. */
TEST(reference) {
    EXPECT(ref_umul(CANON_U64_MAX, CANON_U64_MAX, CANON_U64_MAX) == CANON_U64_MAX);
    EXPECT(ref_umul(4294967296u, 4294967295u, CANON_U64_MAX) == 18446744069414584320u);
    EXPECT(ref_smul(CANON_I64_MIN, -1, CANON_I64_MIN, CANON_I64_MAX) == (u64)CANON_I64_MAX);
    EXPECT(ref_sadd(CANON_I64_MIN, -1, CANON_I64_MIN, CANON_I64_MAX) == (u64)CANON_I64_MIN);
}

/* =========================================================================
 * Entry points
 * ====================================================================== */

#ifdef CANON_FUZZING

int LLVMFuzzerTestOneInput(const unsigned char *data, size_t size) {
    u64 a = 0u, b = 0u;
    i64 sa, sb;
    if (size < 16u) { return 0; }
    memcpy(&a, data, sizeof a);
    memcpy(&b, data + 8, sizeof b);
    /* The operands' two's complement values, by defined conversions only. */
    sa = (a > (u64)CANON_I64_MAX) ? (i64)(a - (u64)CANON_I64_MAX - 1u) + CANON_I64_MIN : (i64)a;
    sb = (b > (u64)CANON_I64_MAX) ? (i64)(b - (u64)CANON_I64_MAX - 1u) + CANON_I64_MIN : (i64)b;

    if (saturating_add_u64(a, b) != ref_uadd(a, b, CANON_U64_MAX)) { __builtin_trap(); }
    if (saturating_sub_u64(a, b) != ref_usub(a, b, CANON_U64_MAX)) { __builtin_trap(); }
    if (saturating_mul_u64(a, b) != ref_umul(a, b, CANON_U64_MAX)) { __builtin_trap(); }
    if ((u64)saturating_add_i64(sa, sb) != ref_sadd(sa, sb, CANON_I64_MIN, CANON_I64_MAX)) { __builtin_trap(); }
    if ((u64)saturating_sub_i64(sa, sb) != ref_ssub(sa, sb, CANON_I64_MIN, CANON_I64_MAX)) { __builtin_trap(); }
    if ((u64)saturating_mul_i64(sa, sb) != ref_smul(sa, sb, CANON_I64_MIN, CANON_I64_MAX)) { __builtin_trap(); }
    {
        usize ua = (usize)a, ub = (usize)b;
        isize ia = (ua > (usize)CANON_ISIZE_MAX) ? (isize)(ua - (usize)CANON_ISIZE_MAX - 1u) + CANON_ISIZE_MIN : (isize)ua;
        isize ib = (ub > (usize)CANON_ISIZE_MAX) ? (isize)(ub - (usize)CANON_ISIZE_MAX - 1u) + CANON_ISIZE_MIN : (isize)ub;
        if ((u64)saturating_add_usize(ua, ub) != ref_uadd((u64)ua, (u64)ub, (u64)CANON_USIZE_MAX)) { __builtin_trap(); }
        if ((u64)saturating_sub_usize(ua, ub) != ref_usub((u64)ua, (u64)ub, (u64)CANON_USIZE_MAX)) { __builtin_trap(); }
        if ((u64)saturating_mul_usize(ua, ub) != ref_umul((u64)ua, (u64)ub, (u64)CANON_USIZE_MAX)) { __builtin_trap(); }
        if ((u64)(i64)saturating_add_isize(ia, ib) != ref_sadd((i64)ia, (i64)ib, CANON_ISIZE_MIN, CANON_ISIZE_MAX)) { __builtin_trap(); }
        if ((u64)(i64)saturating_sub_isize(ia, ib) != ref_ssub((i64)ia, (i64)ib, CANON_ISIZE_MIN, CANON_ISIZE_MAX)) { __builtin_trap(); }
        if ((u64)(i64)saturating_mul_isize(ia, ib) != ref_smul((i64)ia, (i64)ib, CANON_ISIZE_MIN, CANON_ISIZE_MAX)) { __builtin_trap(); }
    }
    return 0;
}

#else

int main(void) {
    RUN(reference);
    RUN(examples);
    RUN(u8_every_pair);
    RUN(i8_every_pair);
    RUN(unsigned_widths);
    RUN(signed_widths);

    printf("\nsaturating_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}

#endif /* CANON_FUZZING */
