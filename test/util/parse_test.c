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
 * @file parse_test.c
 * @brief Unit tests (and optional fuzz harness) for parse.h
 *
 * Build modes
 * ───────────────────────────────────────────────────────────────────────────
 *   Unit test  (default)  : int main(void) runs all TEST() groups
 *   Fuzz twin  (CANON_FUZZING defined by CMake):
 *              LLVMFuzzerTestOneInput feeds arbitrary strings to all
 *              four parsers, verifying Result invariants and endptr
 *              consistency on every input.
 *
 * Coverage
 * ───────────────────────────────────────────────────────────────────────────
 *   parse_skip_ws  — NULL, empty, all whitespace types, mixed, no whitespace
 *   parse_i64      — decimal, hex, no octal, signs, overflow, empty,
 *                    endptr positioning, prefix parsing, whitespace rejection
 *   parse_u64      — decimal, hex, no octal, rejects negative, overflow,
 *                    empty, endptr positioning, whitespace rejection
 *   parse_f64      — decimal, scientific notation, hex float, inf, nan,
 *                    overflow/underflow still Ok, empty, endptr,
 *                    whitespace rejection
 *   parse_f32      — as parse_f64, and one too large for an f32 alone
 *   chained parsing — multi-value parse with skip_ws between values
 *
 * Contract note
 * ───────────────────────────────────────────────────────────────────────────
 *   NULL input to parse_i64, parse_u64, parse_f64, parse_f32 is a contract
 *   violation (require_msg → abort): contracts_fire.
 *   Empty string is a data error → Err(ERR_PARSE_FAILED).
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   Loop variables are declared before the loop body (C99). No binary
 *   literals. Float comparisons use explicit epsilon where needed.
 */

#define CANON_CONTRACT_IMPL
#include "util/parse.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <errno.h>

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

/* An expectation whose failure ends the test, for one that the next lines
 * build on: a failing run stops at its FAIL line rather than read through
 * what it found wrong (VERIFY-165). */
#define EXPECT_OR_RETURN(expr)                                      \
    do {                                                            \
        if (expr) {                                                 \
            g_pass++;                                               \
        } else {                                                    \
            g_fail++;                                               \
            fprintf(stderr, "FAIL  %s:%d  %s\n",                   \
                    __FILE__, __LINE__, #expr);                     \
            return;                                                 \
        }                                                           \
    } while (0)

/* =========================================================================
 * Helper: approximate float equality
 * ====================================================================== */

static inline bool approx_eq(f64 a, f64 b, f64 eps) {
    f64 diff = a - b;
    if (diff < 0) diff = -diff;
    return diff < eps;
}

/* =========================================================================
 * parse_skip_ws
 * ====================================================================== */

TEST(skip_ws_null) {
    EXPECT(parse_skip_ws(NULL) == NULL);
}

TEST(skip_ws_empty) {
    const char* s = "";
    const char* r = parse_skip_ws(s);
    EXPECT_OR_RETURN(r != NULL);   /* what the read below needs (VERIFY-166) */
    EXPECT(r == s);
    EXPECT(*r == '\0');
}

TEST(skip_ws_no_whitespace) {
    const char* s = "hello";
    EXPECT(parse_skip_ws(s) == s);
}

TEST(skip_ws_all_types) {
    /* space, tab, newline, carriage return, form feed, vertical tab */
    const char* s = " \t\n\r\f\vX";
    const char* r = parse_skip_ws(s);
    EXPECT(*r == 'X');
}

TEST(skip_ws_only_whitespace) {
    const char* s = "   \t\n";
    const char* r = parse_skip_ws(s);
    EXPECT(*r == '\0');
}

TEST(skip_ws_mixed) {
    const char* s = "  \t 42";
    const char* r = parse_skip_ws(s);
    EXPECT(*r == '4');
}

/* =========================================================================
 * parse_i64 — basic valid inputs
 * ====================================================================== */

TEST(i64_decimal) {
    const char* end;
    result_i64_Error r;

    r = parse_i64("42", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 42);
    EXPECT(*end == '\0');

    r = parse_i64("0", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 0);

    r = parse_i64("-1", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == -1);

    r = parse_i64("+99", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 99);
}

TEST(i64_hex) {
    const char* end;
    result_i64_Error r;

    r = parse_i64("0xFF", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 255);

    r = parse_i64("0XAB", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 0xAB);
}

/* A leading zero is a digit, not C's octal (API-003): "010" was eight, and
 * "08" was zero with an 8 left over. */
TEST(i64_leading_zero) {
    const char* end;
    result_i64_Error r;

    r = parse_i64("077", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 77);
    EXPECT(*end == '\0');

    r = parse_i64("08", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 8);
    EXPECT(*end == '\0');

    r = parse_i64("-010", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == -10);

    r = parse_i64("0", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 0);
    EXPECT(*end == '\0');

    /* 0x is still hex, after a sign too */
    r = parse_i64("-0x10", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == -16);

    r = parse_i64("+0Xf", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 15);
}

/* =========================================================================
 * parse_i64 — boundary values
 * ====================================================================== */

TEST(i64_boundaries) {
    const char* end;
    result_i64_Error r;

    /* INT64_MAX = 9223372036854775807 */
    r = parse_i64("9223372036854775807", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == (i64)9223372036854775807LL);

    /* INT64_MIN = -9223372036854775808 */
    r = parse_i64("-9223372036854775808", &end);
    EXPECT(result_i64_Error_is_ok(r));
    /* Avoid -9223372036854775808 literal — some compilers warn.
     * INT64_MIN == -INT64_MAX - 1 */
    EXPECT(result_i64_Error_unwrap(r) == (i64)(-9223372036854775807LL - 1));
}

TEST(i64_overflow) {
    const char* end;
    result_i64_Error r;

    /* INT64_MAX + 1: told apart from text that is no number (API-003) */
    r = parse_i64("9223372036854775808", &end);
    EXPECT(!result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap_err(r) == ERR_OVERFLOW);
    EXPECT(end != NULL);

    /* INT64_MIN - 1 */
    r = parse_i64("-9223372036854775809", &end);
    EXPECT(!result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap_err(r) == ERR_OVERFLOW);

    r = parse_i64("0x8000000000000000", &end);
    EXPECT(!result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap_err(r) == ERR_OVERFLOW);
}

/* =========================================================================
 * parse_i64 — error cases (data errors, not contract violations)
 * ====================================================================== */

TEST(i64_errors) {
    const char* end;
    result_i64_Error r;

    /* Empty string → Err */
    r = parse_i64("", &end);
    EXPECT(!result_i64_Error_is_ok(r));
    EXPECT(end != NULL);

    /* No valid digits */
    r = parse_i64("abc", &end);
    EXPECT(!result_i64_Error_is_ok(r));

    /* Just a sign */
    r = parse_i64("+", &end);
    EXPECT(!result_i64_Error_is_ok(r));

    r = parse_i64("-", &end);
    EXPECT(!result_i64_Error_is_ok(r));
}

TEST(i64_null_endptr) {
    /* endptr == NULL must not crash (endptr is optional) */
    result_i64_Error r = parse_i64("42", NULL);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 42);

    /* Err case with NULL endptr */
    r = parse_i64("", NULL);
    EXPECT(!result_i64_Error_is_ok(r));
}

/* =========================================================================
 * parse_i64 — whitespace rejection
 * ====================================================================== */

/* Nor is it needed where there is no number, for each kind of failure */
TEST(i64_null_endptr_on_failure) {
    EXPECT(result_i64_Error_is_err(parse_i64(" 1", NULL)));
    EXPECT(result_i64_Error_is_err(parse_i64("abc", NULL)));
    EXPECT(result_i64_Error_is_err(parse_i64("9223372036854775808", NULL)));
}

TEST(u64_null_endptr_on_failure) {
    EXPECT(result_u64_Error_is_err(parse_u64(" 1", NULL)));
    EXPECT(result_u64_Error_is_err(parse_u64("-1", NULL)));
    EXPECT(result_u64_Error_is_err(parse_u64("abc", NULL)));
}

TEST(f64_null_endptr_on_failure) {
    EXPECT(result_f64_Error_is_err(parse_f64(" 1", NULL)));
    EXPECT(result_f64_Error_is_err(parse_f64("abc", NULL)));
}

TEST(f32_null_endptr_on_failure) {
    EXPECT(result_f32_Error_is_err(parse_f32(" 1", NULL)));
    EXPECT(result_f32_Error_is_err(parse_f32("abc", NULL)));
}

TEST(i64_rejects_whitespace) {
    const char* end;
    result_i64_Error r;

    /* Leading whitespace is rejected — caller must use parse_skip_ws() */
    r = parse_i64("  42", &end);
    EXPECT(!result_i64_Error_is_ok(r));
    EXPECT(end != NULL);

    r = parse_i64("\t42", &end);
    EXPECT(!result_i64_Error_is_ok(r));

    r = parse_i64("\n42", &end);
    EXPECT(!result_i64_Error_is_ok(r));

    /* parse_skip_ws + parse_i64 is the correct pattern */
    {
        const char* s = "  42";
        s = parse_skip_ws(s);
        r = parse_i64(s, &end);
        EXPECT(result_i64_Error_is_ok(r));
        EXPECT(result_i64_Error_unwrap(r) == 42);
    }
}

/* =========================================================================
 * parse_i64 — prefix parsing and endptr
 * ====================================================================== */

TEST(i64_prefix_parsing) {
    const char* end;
    result_i64_Error r;

    /* Trailing non-digits */
    r = parse_i64("123abc", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 123);
    EXPECT(*end == 'a');

    /* Trailing whitespace */
    r = parse_i64("456  ", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 456);
    EXPECT(*end == ' ');
}

/* =========================================================================
 * parse_u64 — basic valid inputs
 * ====================================================================== */

TEST(u64_decimal) {
    const char* end;
    result_u64_Error r;

    r = parse_u64("42", &end);
    EXPECT(result_u64_Error_is_ok(r));
    EXPECT(result_u64_Error_unwrap(r) == 42u);

    r = parse_u64("0", &end);
    EXPECT(result_u64_Error_is_ok(r));
    EXPECT(result_u64_Error_unwrap(r) == 0u);
}

TEST(u64_hex_leading_zero) {
    const char* end;
    result_u64_Error r;

    r = parse_u64("0xFF", &end);
    EXPECT(result_u64_Error_is_ok(r));
    EXPECT(result_u64_Error_unwrap(r) == 255u);

    r = parse_u64("077", &end);
    EXPECT(result_u64_Error_is_ok(r));
    EXPECT(result_u64_Error_unwrap(r) == 77u);
    EXPECT(*end == '\0');
}

/* =========================================================================
 * parse_u64 — rejects negative
 * ====================================================================== */

TEST(u64_rejects_negative) {
    const char* end;
    result_u64_Error r;

    r = parse_u64("-1", &end);
    EXPECT(!result_u64_Error_is_ok(r));
    EXPECT(result_u64_Error_unwrap_err(r) == ERR_PARSE_FAILED);

    r = parse_u64("-0", &end);
    EXPECT(!result_u64_Error_is_ok(r));
}

/* =========================================================================
 * parse_u64 — boundary values
 * ====================================================================== */

TEST(u64_boundaries) {
    const char* end;
    result_u64_Error r;

    /* UINT64_MAX = 18446744073709551615 */
    r = parse_u64("18446744073709551615", &end);
    EXPECT(result_u64_Error_is_ok(r));
    EXPECT(result_u64_Error_unwrap(r) == 18446744073709551615ULL);

    /* UINT64_MAX + 1 → overflow */
    r = parse_u64("18446744073709551616", &end);
    EXPECT(!result_u64_Error_is_ok(r));
    EXPECT(result_u64_Error_unwrap_err(r) == ERR_OVERFLOW);
}

/* =========================================================================
 * parse_u64 — error cases
 * ====================================================================== */

TEST(u64_errors) {
    const char* end;
    result_u64_Error r;

    /* Empty string → Err */
    r = parse_u64("", &end);
    EXPECT(!result_u64_Error_is_ok(r));

    /* No valid digits */
    r = parse_u64("xyz", &end);
    EXPECT(!result_u64_Error_is_ok(r));

    /* NULL endptr must not crash */
    r = parse_u64("42", NULL);
    EXPECT(result_u64_Error_is_ok(r));
}

TEST(u64_rejects_whitespace) {
    const char* end;
    result_u64_Error r;

    r = parse_u64("  42", &end);
    EXPECT(!result_u64_Error_is_ok(r));

    r = parse_u64("\t42", &end);
    EXPECT(!result_u64_Error_is_ok(r));

    /* parse_skip_ws + parse_u64 works */
    {
        const char* s = "  42";
        s = parse_skip_ws(s);
        r = parse_u64(s, &end);
        EXPECT(result_u64_Error_is_ok(r));
        EXPECT(result_u64_Error_unwrap(r) == 42u);
    }
}

/* =========================================================================
 * parse_u64 — prefix parsing
 * ====================================================================== */

TEST(u64_prefix_parsing) {
    const char* end;
    result_u64_Error r;

    r = parse_u64("100xyz", &end);
    EXPECT(result_u64_Error_is_ok(r));
    EXPECT(result_u64_Error_unwrap(r) == 100u);
    EXPECT(*end == 'x');
}

/* =========================================================================
 * parse_f64 — basic valid inputs
 * ====================================================================== */

TEST(f64_decimal) {
    const char* end;
    result_f64_Error r;

    r = parse_f64("3.14", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(approx_eq(result_f64_Error_unwrap(r), 3.14, 1e-12));

    r = parse_f64("0.0", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(result_f64_Error_unwrap(r) == 0.0);

    r = parse_f64("-2.5", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(approx_eq(result_f64_Error_unwrap(r), -2.5, 1e-12));

    /* Integer without decimal point */
    r = parse_f64("42", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(result_f64_Error_unwrap(r) == 42.0);
}

TEST(f64_scientific) {
    const char* end;
    result_f64_Error r;

    r = parse_f64("1.5e3", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(result_f64_Error_unwrap(r) == 1500.0);

    r = parse_f64("2.0E-4", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(approx_eq(result_f64_Error_unwrap(r), 0.0002, 1e-12));
}

TEST(f64_special_values) {
    const char* end;
    result_f64_Error r;

    r = parse_f64("inf", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(isinf(result_f64_Error_unwrap(r)));

    r = parse_f64("-inf", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(isinf(result_f64_Error_unwrap(r)));
    EXPECT(result_f64_Error_unwrap(r) < 0.0);

    r = parse_f64("nan", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(isnan(result_f64_Error_unwrap(r)));
}

/* =========================================================================
 * parse_f64 — overflow/underflow are still Ok
 * ====================================================================== */

TEST(f64_overflow_underflow) {
    const char* end;
    result_f64_Error r;

    /* Very large number — overflows to HUGE_VAL, still Ok */
    r = parse_f64("1e9999", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(isinf(result_f64_Error_unwrap(r)));

    /* Very small number — underflows to 0.0, still Ok */
    r = parse_f64("1e-9999", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(result_f64_Error_unwrap(r) == 0.0);
}

/* =========================================================================
 * parse_f64 — errno is set to 0 before strtod (VERIFY-068), so that ERANGE
 * afterward marks an overflow, which an input that is itself inf does not
 * ====================================================================== */

TEST(f64_errno_marks_overflow) {
    const char* end;
    result_f64_Error r;

    errno = EDOM;                     /* a value left from before the call */
    r = parse_f64("1e9999", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(isinf(result_f64_Error_unwrap(r)));
    EXPECT(errno == ERANGE);

    errno = EDOM;
    r = parse_f64("inf", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(isinf(result_f64_Error_unwrap(r)));
    EXPECT(errno == 0);

    errno = EDOM;
    r = parse_f64("2.5", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(errno == 0);
}

/* =========================================================================
 * parse_f64 — error cases
 * ====================================================================== */

TEST(f64_errors) {
    const char* end;
    result_f64_Error r;

    /* Empty string → Err */
    r = parse_f64("", &end);
    EXPECT(!result_f64_Error_is_ok(r));

    /* No valid prefix */
    r = parse_f64("abc", &end);
    EXPECT(!result_f64_Error_is_ok(r));

    /* NULL endptr must not crash */
    r = parse_f64("3.14", NULL);
    EXPECT(result_f64_Error_is_ok(r));
}

TEST(f64_rejects_whitespace) {
    const char* end;
    result_f64_Error r;

    r = parse_f64("  3.14", &end);
    EXPECT(!result_f64_Error_is_ok(r));

    r = parse_f64("\t3.14", &end);
    EXPECT(!result_f64_Error_is_ok(r));

    /* parse_skip_ws + parse_f64 works */
    {
        const char* s = "  3.14";
        s = parse_skip_ws(s);
        r = parse_f64(s, &end);
        EXPECT(result_f64_Error_is_ok(r));
        EXPECT(approx_eq(result_f64_Error_unwrap(r), 3.14, 1e-12));
    }
}

/* =========================================================================
 * parse_f64 — prefix parsing
 * ====================================================================== */

TEST(f64_prefix_parsing) {
    const char* end;
    result_f64_Error r;

    r = parse_f64("1.5xyz", &end);
    EXPECT(result_f64_Error_is_ok(r));
    EXPECT(approx_eq(result_f64_Error_unwrap(r), 1.5, 1e-12));
    EXPECT(*end == 'x');
}

/* =========================================================================
 * parse_f32 — the same forms as parse_f64, by strtof
 * ====================================================================== */

/* The f32 that parse_f32 reads from s, all of it. */
static f32 read_f32(const char* s) {
    const char* end = NULL;
    result_f32_Error r = parse_f32(s, &end);
    EXPECT(result_f32_Error_is_ok(r));
    EXPECT(end == s + strlen(s));
    return result_f32_Error_unwrap(r);
}

TEST(f32_forms) {
    EXPECT(read_f32("3.5") == 3.5f);
    EXPECT(read_f32("-2.25") == -2.25f);
    EXPECT(read_f32("0.0") == 0.0f);
    EXPECT(read_f32("42") == 42.0f);
    EXPECT(read_f32("1.5e3") == 1500.0f);
    EXPECT(read_f32("25E-2") == 0.25f);
    EXPECT(read_f32("0x1.8p1") == 3.0f);
    EXPECT(isinf(read_f32("inf")));
    EXPECT(isinf(read_f32("-inf")));
    EXPECT(read_f32("-inf") < 0.0f);
    EXPECT(isnan(read_f32("nan")));
}

/* What strtof gives. This number is a little above the middle between 1 and the
 * f32 after it, which is the nearest. As an f64 it is the middle itself, which
 * as an f32 is the even one of the two, 1: what glibc's strtof avoids, and
 * newlib's and picolibc's, which read an f64 and convert it, do not. */
TEST(f32_is_strtof_s) {
    const char* above = "1.00000005960464477539063";
    EXPECT(read_f32(above) == strtof(above, NULL));
#ifdef __GLIBC__
    /* to the bit: a machine that computes wider than an f32 (x87, the 68881)
       takes 1.00000012f for the number as it is written */
    EXPECT(read_f32(above) == 0x1.000002p0f);
    EXPECT((f32)result_f64_Error_unwrap(parse_f64(above, NULL)) == 1.0f);
#endif
}

/* Too large for an f32, not for an f64; too small; errno as for parse_f64. */
TEST(f32_overflow_underflow) {
    errno = EDOM;
    EXPECT(isinf(read_f32("1e39")));
    EXPECT(errno == ERANGE);
    EXPECT(read_f32("1e-60") == 0.0f);
    errno = EDOM;
    EXPECT(isinf(read_f32("inf")));
    EXPECT(errno == 0);
    errno = EDOM;
    EXPECT(read_f32("2.5") == 2.5f);
    EXPECT(errno == 0);
}

TEST(f32_errors) {
    const char* end;
    const char* s;

    s = "";
    end = NULL;
    EXPECT(result_f32_Error_is_err(parse_f32(s, &end)));
    EXPECT(end == s);
    s = " 3.5";
    end = NULL;
    EXPECT(result_f32_Error_is_err(parse_f32(s, &end)));
    EXPECT(end == s);
    s = "abc";
    end = NULL;
    EXPECT(result_f32_Error_unwrap_err(parse_f32(s, &end)) == ERR_PARSE_FAILED);
    EXPECT(end == s);
    EXPECT(result_f32_Error_is_ok(parse_f32("3.5", NULL)));

    s = "1.5xyz";
    EXPECT(result_f32_Error_unwrap(parse_f32(s, &end)) == 1.5f);
    EXPECT(end == s + 3);
}

/* A narrower integer, as the header says: a u16 by parse_u64 and a range. */
TEST(narrower_integer) {
    static const char* const text[] = { "0", "65535", "65536", "-1", "x" };
    static const bool        fits[] = { true, true, false, false, false };
    usize i;
    for (i = 0; i < 5; i++) {
        result_u64_Error r = parse_u64(text[i], NULL);
        EXPECT((result_u64_Error_is_ok(r) && result_u64_Error_unwrap(r) <= 65535u) == fits[i]);
    }
}

/* =========================================================================
 * Chained parsing — multi-value parse
 * ====================================================================== */

TEST(chained_parsing) {
    const char* p = "  123  456  789  ";
    result_i64_Error r;

    p = parse_skip_ws(p);
    r = parse_i64(p, &p);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 123);

    p = parse_skip_ws(p);
    r = parse_i64(p, &p);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 456);

    p = parse_skip_ws(p);
    r = parse_i64(p, &p);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(result_i64_Error_unwrap(r) == 789);

    /* After last value, remaining is whitespace */
    p = parse_skip_ws(p);
    EXPECT(*p == '\0');
}

/* =========================================================================
 * Full string validation pattern
 * ====================================================================== */

TEST(full_string_validation) {
    const char* end;
    result_i64_Error r;

    /* Valid: entire string is a number */
    r = parse_i64("42", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(*parse_skip_ws(end) == '\0');

    /* Valid: number + trailing whitespace */
    r = parse_i64("42", &end);
    EXPECT(result_i64_Error_is_ok(r));
    EXPECT(*end == '\0');

    /* Invalid: trailing non-whitespace */
    r = parse_i64("42abc", &end);
    EXPECT(result_i64_Error_is_ok(r));  /* parse itself succeeds */
    EXPECT(*end != '\0');               /* but string not fully consumed */
}

/* =========================================================================
 * Mixed-type chained parsing
 * ====================================================================== */

TEST(mixed_type_chaining) {
    const char* p = "42 3.14 0xFF";
    result_i64_Error ri;
    result_f64_Error rf;
    result_u64_Error ru;

    p = parse_skip_ws(p);
    ri = parse_i64(p, &p);
    EXPECT(result_i64_Error_is_ok(ri));
    EXPECT(result_i64_Error_unwrap(ri) == 42);

    p = parse_skip_ws(p);
    rf = parse_f64(p, &p);
    EXPECT(result_f64_Error_is_ok(rf));
    EXPECT(approx_eq(result_f64_Error_unwrap(rf), 3.14, 1e-12));

    p = parse_skip_ws(p);
    ru = parse_u64(p, &p);
    EXPECT(result_u64_Error_is_ok(ru));
    EXPECT(result_u64_Error_unwrap(ru) == 255u);
}

/* =========================================================================
 * endptr points to s on failure
 * ====================================================================== */

TEST(endptr_on_failure) {
    const char* s;
    const char* end;

    s = "abc";
    (void)parse_i64(s, &end);
    EXPECT(end == s);

    s = "-1";
    (void)parse_u64(s, &end);
    EXPECT(end == s);

    s = "xyz";
    (void)parse_f64(s, &end);
    EXPECT(end == s);

    /* A number too large is one that failed: end at its start, not behind its
     * digits, whatever end was (VERIFY-385: only "abc" and "-1" were asked). */
    s = "99999999999999999999999x";
    end = NULL;
    EXPECT(result_i64_Error_is_err(parse_i64(s, &end)));
    EXPECT(end == s);
    end = NULL;
    EXPECT(result_u64_Error_is_err(parse_u64(s, &end)));
    EXPECT(end == s);
    s = "0xffffffffffffffffff";
    end = NULL;
    EXPECT(result_u64_Error_is_err(parse_u64(s, &end)));
    EXPECT(end == s);
    s = "";
    end = NULL;
    EXPECT(result_i64_Error_is_err(parse_i64(s, &end)));
    EXPECT(end == s);
    end = NULL;
    EXPECT(result_u64_Error_is_err(parse_u64(s, &end)));
    EXPECT(end == s);
    end = NULL;
    EXPECT(result_f64_Error_is_err(parse_f64(s, &end)));
    EXPECT(end == s);
}

/* =========================================================================
 * Entry points
 * ====================================================================== */

#ifdef CANON_FUZZING

int LLVMFuzzerTestOneInput(const unsigned char *data, size_t size) {
    const char* end;
    char buf[256];

    /* Ensure null-terminated string, cap at 255 chars */
    size_t len = size < 255 ? size : 255;
    memcpy(buf, data, len);
    buf[len] = '\0';

    /* Skip empty input — contract requires s != NULL, and we always
     * pass buf which is non-NULL, but empty string is a valid data error */

    /* Exercise all four parsers — verify Result invariants. end is reset
     * before each: what one leaves must not stand in for the next's. */

    end = NULL;
    {
        result_i64_Error r = parse_i64(buf, &end);
        if (result_i64_Error_is_ok(r)) {
            /* endptr must have advanced past s */
            if (end == buf && buf[0] != '\0') __builtin_trap();
        } else {
            /* endptr must equal s on failure */
            if (end != buf) __builtin_trap();
        }
    }

    end = NULL;
    {
        result_u64_Error r = parse_u64(buf, &end);
        if (result_u64_Error_is_ok(r)) {
            if (end == buf && buf[0] != '\0') __builtin_trap();
        } else {
            if (end != buf) __builtin_trap();
        }
    }

    end = NULL;
    {
        result_f64_Error r = parse_f64(buf, &end);
        if (result_f64_Error_is_ok(r)) {
            f64 v = result_f64_Error_unwrap(r);
            (void)v;
            if (end == buf && buf[0] != '\0') __builtin_trap();
        } else {
            if (end != buf) __builtin_trap();
        }
    }

    /* what strtod reads strtof does, and as far */
    {
        const char* end32 = NULL;
        result_f32_Error r = parse_f32(buf, &end32);
        if (end32 != end) __builtin_trap();
        if (result_f32_Error_is_ok(r) != (end32 != buf)) __builtin_trap();
    }

    /* Exercise skip_ws — must never go backward */
    {
        const char* skipped = parse_skip_ws(buf);
        if (skipped < buf) __builtin_trap();
    }

    return 0;
}

#else

/* No text, for each function that reads one, by its message. */
TEST(contracts_fire) {
    #define NO_TEXT FIRES_NULL(const char*)
    EXPECT_FIRES((void)parse_i64(NO_TEXT, NULL), "parse_i64: input string is NULL");
    EXPECT_FIRES((void)parse_u64(NO_TEXT, NULL), "parse_u64: input string is NULL");
    EXPECT_FIRES((void)parse_f64(NO_TEXT, NULL), "parse_f64: input string is NULL");
    EXPECT_FIRES((void)parse_f32(NO_TEXT, NULL), "parse_f32: input string is NULL");
    #undef NO_TEXT
}

int main(void) {
    /* parse_skip_ws */
    RUN(skip_ws_null);
    RUN(skip_ws_empty);
    RUN(skip_ws_no_whitespace);
    RUN(skip_ws_all_types);
    RUN(skip_ws_only_whitespace);
    RUN(skip_ws_mixed);

    /* parse_i64 */
    RUN(i64_decimal);
    RUN(i64_hex);
    RUN(i64_leading_zero);
    RUN(i64_boundaries);
    RUN(i64_overflow);
    RUN(i64_errors);
    RUN(i64_null_endptr);
    RUN(i64_null_endptr_on_failure);
    RUN(u64_null_endptr_on_failure);
    RUN(f64_null_endptr_on_failure);
    RUN(f32_null_endptr_on_failure);
    RUN(i64_rejects_whitespace);
    RUN(i64_prefix_parsing);

    /* parse_u64 */
    RUN(u64_decimal);
    RUN(u64_hex_leading_zero);
    RUN(u64_rejects_negative);
    RUN(u64_boundaries);
    RUN(u64_errors);
    RUN(u64_rejects_whitespace);
    RUN(u64_prefix_parsing);

    /* parse_f64 */
    RUN(f64_decimal);
    RUN(f64_scientific);
    RUN(f64_special_values);
    RUN(f64_overflow_underflow);
    RUN(f64_errno_marks_overflow);
    RUN(f64_errors);
    RUN(f64_rejects_whitespace);
    RUN(f64_prefix_parsing);

    /* parse_f32 */
    RUN(f32_forms);
    RUN(f32_is_strtof_s);
    RUN(f32_overflow_underflow);
    RUN(f32_errors);
    RUN(narrower_integer);

    /* Composition patterns */
    RUN(chained_parsing);
    RUN(full_string_validation);
    RUN(mixed_type_chaining);
    RUN(endptr_on_failure);
    RUN(contracts_fire);

    printf("\nparse_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}

#endif /* CANON_FUZZING */
