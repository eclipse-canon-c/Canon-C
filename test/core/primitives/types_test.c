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
 * @file types_test.c
 * @brief Tests for types.h — portable integer and size type aliases
 *
 * Verifies:
 *   - Exact byte widths for all aliases (u8..u64, i8..i64, f32, f64)
 *   - usize / isize platform-width correctness
 *   - Signedness: signed types accept negative values, unsigned wrap
 *   - bool / true / false behave correctly
 *   - The integer type limits (CANON_U8_MAX .. CANON_I64_MAX), the size
 *     type limits (CANON_USIZE_MAX, CANON_ISIZE_MAX, CANON_ISIZE_MIN) and
 *     the platform information (CANON_POINTER_SIZE, CANON_BITS_PER_BYTE,
 *     CANON_POINTER_BITS), true at 16 bits too: limits_test.c's, then
 *     sizes_test.c's, until VERIFY-141
 *
 * MSVC suppressions (declared in CMakeLists.txt):
 *   /wd4146 — unary minus applied to unsigned type (deliberate wrap-around test)
 *   /wd4308 — negative integral constant converted to unsigned (same)
 */

#include "types.h"
#include <stddef.h>
#include <stdio.h>

/* ── Minimal test harness ────────────────────────────────────────────────── */

static int g_failed = 0;

#define EXPECT(cond)                                                \
    do {                                                            \
        if (!(cond)) {                                              \
            fprintf(stderr, "FAIL %s:%d  %s\n",                    \
                    __FILE__, __LINE__, #cond);                     \
            g_failed++;                                             \
        }                                                           \
    } while (0)

/* ── Compile-time checks: the limits are <stdint.h>'s ─────────────────────── */
/* A negative array size stops the build where a check fails, as types.h's
 * own checks do; no header beyond types.h is needed (VERIFY-141). */
#define TYPES_TEST_STATIC(cond, name) typedef char types_test_##name##_[(cond) ? 1 : -1]

/* Integer limits match standard header values */
TYPES_TEST_STATIC(CANON_U8_MAX  == UINT8_MAX,  u8_max_matches_uint8_max);
TYPES_TEST_STATIC(CANON_U16_MAX == UINT16_MAX, u16_max_matches_uint16_max);
TYPES_TEST_STATIC(CANON_U32_MAX == UINT32_MAX, u32_max_matches_uint32_max);
TYPES_TEST_STATIC(CANON_U64_MAX == UINT64_MAX, u64_max_matches_uint64_max);

TYPES_TEST_STATIC(CANON_I8_MIN  == INT8_MIN,   i8_min_matches_int8_min);
TYPES_TEST_STATIC(CANON_I8_MAX  == INT8_MAX,   i8_max_matches_int8_max);
TYPES_TEST_STATIC(CANON_I16_MIN == INT16_MIN,  i16_min_matches_int16_min);
TYPES_TEST_STATIC(CANON_I16_MAX == INT16_MAX,  i16_max_matches_int16_max);
TYPES_TEST_STATIC(CANON_I32_MIN == INT32_MIN,  i32_min_matches_int32_min);
TYPES_TEST_STATIC(CANON_I32_MAX == INT32_MAX,  i32_max_matches_int32_max);
TYPES_TEST_STATIC(CANON_I64_MIN == INT64_MIN,  i64_min_matches_int64_min);
TYPES_TEST_STATIC(CANON_I64_MAX == INT64_MAX,  i64_max_matches_int64_max);

/* Size type limits match standard header values */
TYPES_TEST_STATIC(CANON_USIZE_MAX == SIZE_MAX,    usize_max_matches_size_max);
TYPES_TEST_STATIC(CANON_ISIZE_MAX == PTRDIFF_MAX, isize_max_matches_ptrdiff_max);
TYPES_TEST_STATIC(CANON_ISIZE_MIN == PTRDIFF_MIN, isize_min_matches_ptrdiff_min);

/* Platform info */
TYPES_TEST_STATIC(CANON_BITS_PER_BYTE == 8, bits_per_byte_is_8);
TYPES_TEST_STATIC(CANON_POINTER_SIZE  == sizeof(void*),
                  pointer_size_matches_sizeof_voidptr);
TYPES_TEST_STATIC(CANON_POINTER_BITS  == sizeof(void*) * 8,
                  pointer_bits_is_pointer_size_times_8);

/* ── Size tests ──────────────────────────────────────────────────────────── */

static void test_unsigned_sizes(void)
{
    EXPECT(sizeof(u8)  == 1);
    EXPECT(sizeof(u16) == 2);
    EXPECT(sizeof(u32) == 4);
    EXPECT(sizeof(u64) == 8);
}

static void test_signed_sizes(void)
{
    EXPECT(sizeof(i8)  == 1);
    EXPECT(sizeof(i16) == 2);
    EXPECT(sizeof(i32) == 4);
    EXPECT(sizeof(i64) == 8);
}

static void test_float_sizes(void)
{
    EXPECT(sizeof(f32) == 4);
    EXPECT(sizeof(f64) == 8);
}

static void test_platform_sizes(void)
{
    EXPECT(sizeof(usize) == sizeof(size_t));
    EXPECT(sizeof(isize) == sizeof(ptrdiff_t));
#if defined(__CHERI_PURE_CAPABILITY__)
    /* CheriABI: a pointer is a capability, twice an address's width, and
       usize and isize are an address's (VERIFY-302) */
    EXPECT(sizeof(void *) * CANON_BITS_PER_BYTE == (usize)__CHERI_CAPABILITY_WIDTH__);
    EXPECT(sizeof(usize) * 2u == sizeof(void *));
    EXPECT(sizeof(isize) * 2u == sizeof(void *));
#else
    EXPECT(sizeof(usize) == sizeof(void *));
    EXPECT(sizeof(isize) == sizeof(void *));
#endif
}

/* ── Signedness tests ────────────────────────────────────────────────────── */

static void test_signed_accepts_negative(void)
{
    i8  a = -1;
    i16 b = -1;
    i32 c = -1;
    i64 d = -1;

    EXPECT(a < 0);
    EXPECT(b < 0);
    EXPECT(c < 0);
    EXPECT(d < 0);
}

static void test_unsigned_wraps(void)
{
    /* Deliberate unsigned negation — triggers /wd4146, /wd4308 on MSVC */
    u8  a = (u8) -1;
    u16 b = (u16)-1;
    u32 c = (u32)-1;
    u64 d = (u64)-1;

    EXPECT(a == 0xFF);
    EXPECT(b == 0xFFFF);
    EXPECT(c == 0xFFFFFFFFU);
    EXPECT(d == 0xFFFFFFFFFFFFFFFFULL);
}

/* ── Boundary value tests ────────────────────────────────────────────────── */

static void test_unsigned_boundaries(void)
{
    u8  u8_max  = (u8) 0xFF;
    u16 u16_max = (u16)0xFFFF;
    u32 u32_max = (u32)0xFFFFFFFFU;
    u64 u64_max = (u64)0xFFFFFFFFFFFFFFFFULL;

    EXPECT(u8_max  == 255U);
    EXPECT(u16_max == 65535U);
    EXPECT(u32_max == 4294967295U);
    EXPECT(u64_max == 18446744073709551615ULL);

    EXPECT((u8) (u8_max  + 1U) == 0U);
    EXPECT((u16)(u16_max + 1U) == 0U);
    EXPECT((u32)(u32_max + 1U) == 0U);
    EXPECT((u64)(u64_max + 1U) == 0U);
}

static void test_signed_boundaries(void)
{
    /* Avoid implementation-defined or UB forms for MIN constants.      */
    /* Pattern: -(MAX) - 1, kept within the signed type at each step.  */
    i8  i8_max  = (i8) 127;
    i8  i8_min  = (i8) ((i8) -127 - (i8) 1);
    i16 i16_max = (i16) 32767;
    i16 i16_min = (i16)((i16)-32767 - (i16)1);
    i32 i32_max = (i32) 2147483647;
    i32 i32_min = (i32)(-2147483647 - 1);
    i64 i64_max = (i64) 9223372036854775807LL;
    i64 i64_min = (i64)(-9223372036854775807LL - 1LL);

    EXPECT(i8_max  ==  127);
    EXPECT(i8_min  == -128);
    EXPECT(i16_max ==  32767);
    EXPECT(i16_min == -32768);
    EXPECT(i32_max ==  2147483647);
    EXPECT(i32_min == -2147483647 - 1);
    EXPECT(i64_max ==  9223372036854775807LL);
    EXPECT(i64_min == -9223372036854775807LL - 1LL);
}

/* ── Float sanity tests ──────────────────────────────────────────────────── */

static void test_float_arithmetic(void)
{
    f32 a = 1.0f;
    f32 b = 2.0f;
    f32 c = a + b;
    EXPECT(c == 3.0f);

    f64 x = 1.0;
    f64 y = 2.0;
    f64 z = x + y;
    EXPECT(z == 3.0);
}

/* ── Boolean tests ───────────────────────────────────────────────────────── */

static void test_bool(void)
{
    bool t = true;
    bool f = false;

    EXPECT(t  == true);
    EXPECT(f  == false);
    EXPECT(!t == false);
    EXPECT(!f == true);
    EXPECT(sizeof(bool) >= 1);
}

/* ── usize / isize semantic tests ────────────────────────────────────────── */

static void test_usize_isize_semantics(void)
{
    usize zero = 0;
    usize one  = 1;
    EXPECT(one > zero);

    isize neg = -1;
    isize pos =  1;
    EXPECT(neg < pos);
    EXPECT(neg <  0);
    EXPECT(pos >  0);

    /* Round-trip through pointer arithmetic */
    int   arr[4] = {0, 1, 2, 3};
    usize idx    = 2;
    EXPECT(arr[idx] == 2);

    isize diff = (isize)(&arr[3] - &arr[0]);
    EXPECT(diff == 3);
}

/* ── Integer type limit values ───────────────────────────────────────────── */

static void test_integer_limits(void)
{
    /* Unsigned: check known exact values */
    EXPECT(CANON_U8_MAX  == 255U);
    EXPECT(CANON_U16_MAX == 65535U);
    EXPECT(CANON_U32_MAX == 4294967295UL);
    EXPECT(CANON_U64_MAX == 18446744073709551615ULL);

    /* Signed minimums and maximums */
    EXPECT(CANON_I8_MIN  == -128);
    EXPECT(CANON_I8_MAX  ==  127);
    EXPECT(CANON_I16_MIN == -32768);
    EXPECT(CANON_I16_MAX ==  32767);
    EXPECT(CANON_I32_MIN == (-2147483647 - 1));
    EXPECT(CANON_I32_MAX ==   2147483647);
    EXPECT(CANON_I64_MIN == (-9223372036854775807LL - 1));
    EXPECT(CANON_I64_MAX ==   9223372036854775807LL);

    /* MAX + 1 wraps to 0: load into a typed variable first so the increment
     * is a runtime operation — avoids MSVC C4310 "cast truncates constant". */
    {
        u8  v8  = CANON_U8_MAX;  v8++;  EXPECT(v8  == 0U);
        u16 v16 = CANON_U16_MAX; v16++; EXPECT(v16 == 0U);
        u32 v32 = CANON_U32_MAX; v32++; EXPECT(v32 == 0U);
        u64 v64 = CANON_U64_MAX; v64++; EXPECT(v64 == 0ULL);
    }

    /* Signed: MAX - MIN == -1 as unsigned difference */
    EXPECT((u8) ((u8) CANON_I8_MAX  - (u8) CANON_I8_MIN)  == 0xFFU);
    EXPECT((u16)((u16)CANON_I16_MAX - (u16)CANON_I16_MIN) == 0xFFFFU);
    EXPECT((u32)((u32)CANON_I32_MAX - (u32)CANON_I32_MIN) == 0xFFFFFFFFU);
    EXPECT((u64)((u64)CANON_I64_MAX - (u64)CANON_I64_MIN) == 0xFFFFFFFFFFFFFFFFULL);
}

/* ── Size type limits ────────────────────────────────────────────────────── */

static void test_size_limits(void)
{
    /* USIZE_MAX is at least 2^16-1 (C99 guarantees SIZE_MAX >= 65535) */
    EXPECT(CANON_USIZE_MAX >= 65535U);

    /* ISIZE_MAX is positive, ISIZE_MIN is negative */
    EXPECT(CANON_ISIZE_MAX > (isize)0);
    EXPECT(CANON_ISIZE_MIN < (isize)0);

    /* ISIZE_MAX + 1 as usize == high bit of platform word */
    {
        usize one_past_max = (usize)CANON_ISIZE_MAX + (usize)1;
        EXPECT(one_past_max > (usize)CANON_ISIZE_MAX);
    }

    /* USIZE_MAX >= ISIZE_MAX (the unsigned range covers the signed range) */
    EXPECT(CANON_USIZE_MAX >= (usize)CANON_ISIZE_MAX);
}

/* ── Platform info constants ─────────────────────────────────────────────── */

static void test_platform_info(void)
{
    EXPECT(CANON_BITS_PER_BYTE == (usize)8);
    EXPECT(CANON_POINTER_SIZE  == sizeof(void*));
    EXPECT(CANON_POINTER_BITS  == sizeof(void*) * 8);

    /* Pointer size is 2 or 4 at 16 bits (MSP430X's large model keeps its
     * 20-bit pointers in 4), 4 at 32 and 8 at 64; under CHERI's
     * pure-capability ABI a capability's, 16 at a 64-bit address
     * (VERIFY-302) */
#if defined(__CHERI_PURE_CAPABILITY__)
    EXPECT(CANON_POINTER_SIZE == (usize)(__CHERI_CAPABILITY_WIDTH__ / 8));
#else
    EXPECT(CANON_POINTER_SIZE == (usize)2 || CANON_POINTER_SIZE == (usize)4 ||
           CANON_POINTER_SIZE == (usize)8);
#endif

    /* Pointer bits matches */
    EXPECT(CANON_POINTER_BITS == CANON_POINTER_SIZE * CANON_BITS_PER_BYTE);
}

/* ── Entry point ─────────────────────────────────────────────────────────── */

int main(void)
{
    test_unsigned_sizes();
    test_signed_sizes();
    test_float_sizes();
    test_platform_sizes();

    test_signed_accepts_negative();
    test_unsigned_wraps();

    test_unsigned_boundaries();
    test_signed_boundaries();

    test_float_arithmetic();
    test_bool();
    test_usize_isize_semantics();

    test_integer_limits();
    test_size_limits();
    test_platform_info();

    if (g_failed == 0) {
        printf("OK  types_test  (all assertions passed)\n");
        return 0;
    }

    fprintf(stderr, "FAILED  types_test  (%d assertion(s) failed)\n", g_failed);
    return 1;
}
