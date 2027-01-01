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

#ifndef CANON_UTIL_PARSE_H
#define CANON_UTIL_PARSE_H

#include <stdbool.h>
#include <errno.h>
#include <stdlib.h>

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/ownership.h"
#include "semantics/result/result.h"
#include "semantics/error.h"

/**
 * @file util/parse.h
 * @brief Safe, explicit and composable string-to-value parsing
 *
 * Provides robust string parsing functions for common numeric types with
 * Result-based error handling. Implements zero-allocation, const-correct
 * parsing with explicit error propagation and composable design patterns.
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Requires C99 or later
 * - Depends on Canon-C core modules (types, contract, ownership, result, error)
 * - Uses standard strto* functions (strtoll, strtoull, strtod, strtof) via
 *   <stdlib.h>
 * - errno via <errno.h> — thread-local in C11/POSIX environments
 * - No platform-specific features
 * - Works on any architecture
 *
 * Thread-safety: Functions are reentrant and thread-safe. No shared state.
 * errno is thread-local in modern C (C11/POSIX).
 *
 * Performance:
 * ────────────────────────────────────────────────────────────────────────────
 * - Time complexity: O(n) where n = number of digits/characters parsed
 * - Space complexity: O(1) — zero allocations, stack-only operation
 * - Single pass through input string
 * - Minimal overhead over raw strto* functions (thin wrapper)
 *
 * Core ideas:
 * ────────────────────────────────────────────────────────────────────────────
 * - Explicit over implicit — all errors returned as values (Result pattern)
 * - No errno checking required by caller — failures encoded in Result type
 * - Zero allocations — purely computational, no heap involvement
 * - Const-correct — input strings never modified
 * - Prefix parsing — consume only what's valid, leave rest untouched
 * - Composable design — endptr pattern enables chaining multiple parses
 * - Whitespace explicit — caller controls when/if to skip whitespace
 * - Integers in decimal, or in hex after 0x; never in octal: "010" is ten
 *   (API-003)
 * - Overflow told apart — a number too large is ERR_OVERFLOW
 * - Contracts — NULL input is a programming error (require_msg), not a data error
 *
 * Contracts:
 * ────────────────────────────────────────────────────────────────────────────
 * - s (input string) must not be NULL — violated → contract abort
 * - endptr is optional — NULL endptr is valid (caller does not need remainder)
 * - Empty string ("") is a data error → Err(ERR_PARSE_FAILED)
 *
 * Result-based error handling:
 * ────────────────────────────────────────────────────────────────────────────
 * All functions return Result<T, Error>:
 * - Ok(value):              parsing succeeded, value is valid
 * - Err(ERR_PARSE_FAILED):  empty input, invalid format, or whitespace
 * - Err(ERR_OVERFLOW):      an integer that its type cannot hold
 *
 * Prefix parsing and endptr pattern:
 * ────────────────────────────────────────────────────────────────────────────
 * All parsing functions implement prefix parsing — they consume characters
 * from the beginning until they hit something invalid, then stop.
 *
 * The optional endptr parameter gets updated to point to the first character
 * that was NOT parsed. This enables powerful patterns:
 *
 * 1. CHAINED PARSING:
 * ```c
 * const char* p = "123 456 789";
 * p = parse_skip_ws(p);
 * result_i64_Error r1 = parse_i64(p, &p);
 * p = parse_skip_ws(p);
 * result_i64_Error r2 = parse_i64(p, &p);
 * ```
 *
 * 2. FULL STRING VALIDATION:
 * ```c
 * const char* end;
 * result_i64_Error r = parse_i64(str, &end);
 * if (result_i64_Error_is_ok(r) && *parse_skip_ws(end) == '\0') {
 *     // entire string was a valid number
 * }
 * ```
 *
 * Whitespace handling:
 * ────────────────────────────────────────────────────────────────────────────
 * Functions do NOT automatically skip leading whitespace.
 * Leading whitespace is explicitly rejected as ERR_PARSE_FAILED.
 * Use parse_skip_ws() explicitly when needed.
 *
 * Number format support:
 * ────────────────────────────────────────────────────────────────────────────
 * Integer parsing (parse_i64, parse_u64):
 * - Decimal, or hexadecimal after 0x or 0X. A leading zero is a digit like
 *   another: C's octal is not read, "010" being ten and "08" eight
 * - Signs: + and - accepted for signed; unsigned rejects leading -
 *
 * Floating-point parsing (parse_f64, parse_f32):
 * - Decimal, scientific notation, hex floats (C99)
 * - Special values: inf, -inf, nan
 * - Overflow → ±HUGE_VAL, ±HUGE_VALF of an f32 (still Ok), underflow → ±0.0
 *   (still Ok)
 * - An f32 is read by parse_f32, not by parse_f64 and a conversion, which is
 *   undefined for a number too large for an f32 (C99 6.3.1.5)
 *
 * Narrower integers:
 * ────────────────────────────────────────────────────────────────────────────
 * parse_i64 and parse_u64 read a number for every integer type. The caller
 * compares it with the range it wants, the type's own or a narrower one, and
 * then converts it:
 * ```c
 * result_u64_Error r = parse_u64(text, NULL);
 * if (result_u64_Error_is_ok(r) && result_u64_Error_unwrap(r) <= 65535u) {
 *     port = (u16)result_u64_Error_unwrap(r);
 * }
 * ```
 *
 * Canon-C type aliases used:
 * ────────────────────────────────────────────────────────────────────────────
 * - i64  (int64_t)   — signed 64-bit integer
 * - u64  (uint64_t)  — unsigned 64-bit integer
 * - f64  (double)    — 64-bit floating point
 * - f32  (float)     — 32-bit floating point
 *
 * These aliases are defined in core/primitives/types.h and are used here
 * instead of int64_t/uint64_t/double/float to satisfy CANON_RESULT name mangling
 * requirements — type names must be valid C identifiers.
 *
 * Side effects:
 * ────────────────────────────────────────────────────────────────────────────
 * - errno is set to 0 before each strto* call. parse_i64 and parse_u64
 *   check it afterward: strtoll and strtoull report overflow only through
 *   errno, and overflow is an error. parse_f64 and parse_f32 do not:
 *   strtod's overflow (±HUGE_VAL) and underflow are Ok values, and errno is
 *   left as strtod set it — ERANGE on overflow, and, as the implementation
 *   defines, on underflow (C99 7.20.1.3) — for a caller that needs to tell
 *   them from an input that is itself inf or 0 (VERIFY-068); strtof's alike.
 *   Callers who depend on a prior errno value should save it before calling.
 *
 * NOT suitable for:
 * ────────────────────────────────────────────────────────────────────────────
 * - Text in a fixed format under a locale of the program's own: strtod reads
 *   the decimal point of LC_NUMERIC, the C locale's '.' until the program
 *   calls setlocale()
 * - Arbitrary-precision arithmetic
 * - Signal handlers (strtoll/strtod not async-signal-safe)
 */

/* ────────────────────────────────────────────────────────────────────────────
   Result type instantiations
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * i64, u64, f64, f32 are Canon-C type aliases from core/primitives/types.h.
 * They are used instead of int64_t/uint64_t/double/float because CANON_RESULT
 * uses the type name for name mangling — the names must be valid C identifiers
 * with no spaces or special characters.
 *
 * Each under a guard: a program that makes one itself defines its guard first.
 */
#ifndef CANON_RESULT_I64_ERROR_DEFINED
#define CANON_RESULT_I64_ERROR_DEFINED
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
CANON_RESULT(i64, Error)
#endif
#ifndef CANON_RESULT_U64_ERROR_DEFINED
#define CANON_RESULT_U64_ERROR_DEFINED
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
CANON_RESULT(u64, Error)
#endif
#ifndef CANON_RESULT_F64_ERROR_DEFINED
#define CANON_RESULT_F64_ERROR_DEFINED
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
CANON_RESULT(f64, Error)
#endif
#ifndef CANON_RESULT_F32_ERROR_DEFINED
#define CANON_RESULT_F32_ERROR_DEFINED
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
CANON_RESULT(f32, Error)
#endif

/*@ // c is one of ASCII's six whitespace characters
    predicate parse_white(integer c) = c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
    // a C string: its characters and the 0 that ends them, as many bytes as a usize can count
    predicate parse_text{L}(char* s) = valid_read_string(s) && strlen(s) < CANON_USIZE_MAX;
    // where the digits begin: after a sign, if there is one
    logic integer parse_signed{L}(char* s) = s[0] == '+' || s[0] == '-' ? 1 : 0;
    // what each parser asks: a string, and somewhere to say how far it came, or NULL
    predicate parse_asks{L}(char* s, char** endptr) =
        parse_text(s) && (endptr == \null || (\valid(endptr) && \separated(endptr, s + (0 .. strlen(s)))));
    // and what it leaves there: s where it fails, a place in s where it does not
    predicate parse_leaves{L}(char* s, char** endptr, integer ok) =
        endptr == \null || (\base_addr(*endptr) == \base_addr(s) && *endptr - s >= 0 && (ok == 0 ==> *endptr == s));
 */

/* ────────────────────────────────────────────────────────────────────────────
   Internal helper — whitespace check
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Checks if a character is ASCII whitespace
 *
 * Avoids <ctype.h> and locale dependency.
 * Recognizes: space, tab, newline, carriage return, form feed, vertical tab.
 *
 * @remark Internal — use parse_skip_ws() at call sites.
 */
/*@
    assigns \nothing;
    ensures \result <==> parse_white(c);
 */
static inline bool parse_is_ws_(char c) {
    switch (c) {
        case ' ': case '\t': case '\n': case '\r':
        case '\f': case '\v':
            return true;
        default:
            return false;
    }
}

/* ────────────────────────────────────────────────────────────────────────────
   Internal helper — the base of an integer
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief The base strtoll and strtoull are to read s in: 16 after 0x, else 10
 *
 * Their base 0 would read a leading zero as octal, "010" as eight and "08"
 * as zero with an 8 left over.
 *
 * @remark Internal — for parse_i64() and parse_u64().
 */
/*@
    requires parse_text(s);
    assigns  \nothing;
    ensures  \result == (s[parse_signed(s)] == '0' && (s[parse_signed(s) + 1] == 'x' || s[parse_signed(s) + 1] == 'X') ? 16 : 10);
 */
static inline int parse_base_(borrowed(const char*) s) {
    const char* p = s;
    if ((*p == '+') || (*p == '-')) { p++; }
    return ((p[0] == '0') && ((p[1] == 'x') || (p[1] == 'X'))) ? 16 : 10;
}

/* ────────────────────────────────────────────────────────────────────────────
   Whitespace utility
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Advances pointer past leading whitespace characters
 *
 * Does not modify the string — returns a pointer into the original.
 * NULL-safe — returns NULL if input is NULL.
 *
 * @param s Input string (may be NULL)
 * @return Pointer to first non-whitespace character, or to '\0' at end
 */
/*@
    requires s == \null || parse_text(s);
    assigns  \nothing;
    ensures  of_null: s == \null ==> \result == \null;
    ensures  in_s: s != \null ==> \base_addr(\result) == \base_addr(s) && 0 <= \result - s <= strlen(s) && parse_text(\result);
    ensures  skipped: s != \null ==> \forall integer k; 0 <= k < \result - s ==> parse_white(s[k]);
    ensures  stops: s != \null ==> !parse_white(*\result);
 */
static inline const char* parse_skip_ws(borrowed(const char*) s) {
    if (!s) { return s; }
    const char* p = s;
    /*@ ghost usize k = 0; */
    /*@ loop invariant at: p == s + k && 0 <= k <= strlen(s);
        loop invariant skipped: \forall integer j; 0 <= j < k ==> parse_white(s[j]);
        loop assigns p, k;
        loop variant strlen(s) - k;
     */
    while (*p && parse_is_ws_(*p)) { ++p; /*@ ghost k++; */ }
    return p;
}

/* ────────────────────────────────────────────────────────────────────────────
   Signed 64-bit integer parsing
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Parses a signed 64-bit integer from the start of a string
 *
 * Reads decimal, and hexadecimal after 0x or 0X; not octal, "010" being ten.
 * Does NOT skip leading whitespace — leading whitespace is explicitly
 * rejected. Use parse_skip_ws() first if needed.
 * For an i32, i16 or i8: "Narrower integers", at the top of this file.
 *
 * @param s       Null-terminated input string (must not be NULL — contract)
 * @param endptr  Optional — set to first unparsed character on return;
 *                set to s on failure. NULL is valid (remainder not needed).
 * @return Ok(i64)              on success
 *         Err(ERR_PARSE_FAILED) on empty input, whitespace, or invalid format
 *         Err(ERR_OVERFLOW)     if the number is outside i64
 */
/*@
    requires parse_asks(s, (char**)endptr);
    assigns  errno, *endptr;
    ensures  refused: s[0] == 0 || parse_white(s[0]) ==> !\result.is_ok && \result.val.err == ERR_PARSE_FAILED;
    ensures  why: !\result.is_ok ==> \result.val.err == ERR_PARSE_FAILED || \result.val.err == ERR_OVERFLOW;
    ensures  how_far: parse_leaves(s, (char**)endptr, \result.is_ok);
 */
static inline result_i64_Error parse_i64(
    borrowed(const char*) s,
    const char**          endptr)
{
    require_msg(s != NULL, "parse_i64: input string is NULL");

    if (!*s || parse_is_ws_(*s)) {
        if (endptr != NULL) { *endptr = s; }
        return result_i64_Error_err(ERR_PARSE_FAILED);
    }

    const int base = parse_base_(s);
    char* eptr;
    errno = 0;  /* reset before strto* — overflow detected via errno */
    i64 val = (i64)strtoll(s, &eptr, base);

    if ((eptr == s) || (errno == ERANGE)) {
        if (endptr != NULL) { *endptr = s; }
        return result_i64_Error_err((eptr == s) ? ERR_PARSE_FAILED : ERR_OVERFLOW);
    }

    if (endptr != NULL) { *endptr = eptr; }
    return result_i64_Error_ok(val);
}

/* ────────────────────────────────────────────────────────────────────────────
   Unsigned 64-bit integer parsing
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Parses an unsigned 64-bit integer from the start of a string
 *
 * Reads decimal, and hexadecimal after 0x or 0X; not octal, "010" being ten.
 * Explicitly rejects a leading '-' sign — negative values are never silently
 * wrapped. Does NOT skip leading whitespace.
 * For a u32, u16, u8 or usize: "Narrower integers", at the top of this file.
 *
 * @param s       Null-terminated input string (must not be NULL — contract)
 * @param endptr  Optional — set to first unparsed character on return;
 *                set to s on failure. NULL is valid (remainder not needed).
 * @return Ok(u64)              on success
 *         Err(ERR_PARSE_FAILED) on empty input, whitespace, negative sign, or
 *                               invalid format
 *         Err(ERR_OVERFLOW)     if the number is outside u64
 */
/*@
    requires parse_asks(s, (char**)endptr);
    assigns  errno, *endptr;
    ensures  refused: s[0] == 0 || parse_white(s[0]) || s[0] == '-' ==> !\result.is_ok && \result.val.err == ERR_PARSE_FAILED;
    ensures  why: !\result.is_ok ==> \result.val.err == ERR_PARSE_FAILED || \result.val.err == ERR_OVERFLOW;
    ensures  how_far: parse_leaves(s, (char**)endptr, \result.is_ok);
 */
static inline result_u64_Error parse_u64(
    borrowed(const char*) s,
    const char**          endptr)
{
    require_msg(s != NULL, "parse_u64: input string is NULL");

    if (!*s || parse_is_ws_(*s)) {
        if (endptr != NULL) { *endptr = s; }
        return result_u64_Error_err(ERR_PARSE_FAILED);
    }

    if (*s == '-') {
        if (endptr != NULL) { *endptr = s; }
        return result_u64_Error_err(ERR_PARSE_FAILED);
    }

    const int base = parse_base_(s);
    char* eptr;
    errno = 0;  /* reset before strto* — overflow detected via errno */
    u64 val = (u64)strtoull(s, &eptr, base);

    if ((eptr == s) || (errno == ERANGE)) {
        if (endptr != NULL) { *endptr = s; }
        return result_u64_Error_err((eptr == s) ? ERR_PARSE_FAILED : ERR_OVERFLOW);
    }

    if (endptr != NULL) { *endptr = eptr; }
    return result_u64_Error_ok(val);
}

/* ────────────────────────────────────────────────────────────────────────────
   Double-precision floating-point parsing
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Parses a double-precision float from the start of a string
 *
 * Supports decimal notation, scientific notation (e/E), hex floats (0x, C99),
 * and special values (inf, -inf, nan). Overflow → ±HUGE_VAL (still Ok).
 * Underflow → ±0.0 (still Ok). Only returns Err if no valid prefix found.
 * errno is set to 0 before strtod, so that ERANGE afterward marks an
 * overflow (and an underflow, where the implementation sets it).
 * Does NOT skip leading whitespace.
 *
 * @param s       Null-terminated input string (must not be NULL — contract)
 * @param endptr  Optional — set to first unparsed character on return;
 *                set to s on failure. NULL is valid (remainder not needed).
 * @return Ok(f64)              on success
 *         Err(ERR_PARSE_FAILED) on empty input, whitespace, or no valid prefix
 */
/*@
    requires parse_asks(s, (char**)endptr);
    assigns  errno, *endptr;
    ensures  refused: s[0] == 0 || parse_white(s[0]) ==> !\result.is_ok && \result.val.err == ERR_PARSE_FAILED;
    ensures  why: !\result.is_ok ==> \result.val.err == ERR_PARSE_FAILED;
    ensures  how_far: parse_leaves(s, (char**)endptr, \result.is_ok);
 */
static inline result_f64_Error parse_f64(
    borrowed(const char*) s,
    const char**          endptr)
{
    require_msg(s != NULL, "parse_f64: input string is NULL");

    if (!*s || parse_is_ws_(*s)) {
        if (endptr != NULL) { *endptr = s; }
        return result_f64_Error_err(ERR_PARSE_FAILED);
    }

    char* eptr;
    errno = 0;  /* reset before strto*: ERANGE afterward is strtod's */
    f64 val = (f64)strtod(s, &eptr);

    if (eptr == s) {
        if (endptr != NULL) { *endptr = s; }
        return result_f64_Error_err(ERR_PARSE_FAILED);
    }

    if (endptr != NULL) { *endptr = eptr; }
    return result_f64_Error_ok(val);
}

/* ────────────────────────────────────────────────────────────────────────────
   Single-precision floating-point parsing
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Parses a single-precision float from the start of a string
 *
 * As parse_f64(), by strtof: overflow → ±HUGE_VALF (still Ok), and errno as
 * there. An f64 that is converted to f32 is undefined where it is too large
 * (C99 6.3.1.5), and rounded twice: "1.00000005960464477539063" is 1 by that
 * way, and 1.00000012, which is nearer, where strtof rounds once, as glibc's
 * does and newlib's and picolibc's do not.
 * Does NOT skip leading whitespace.
 *
 * @param s       Null-terminated input string (must not be NULL — contract)
 * @param endptr  Optional — set to first unparsed character on return;
 *                set to s on failure. NULL is valid (remainder not needed).
 * @return Ok(f32)              on success
 *         Err(ERR_PARSE_FAILED) on empty input, whitespace, or no valid prefix
 */
/*@
    requires parse_asks(s, (char**)endptr);
    assigns  errno, *endptr;
    ensures  refused: s[0] == 0 || parse_white(s[0]) ==> !\result.is_ok && \result.val.err == ERR_PARSE_FAILED;
    ensures  why: !\result.is_ok ==> \result.val.err == ERR_PARSE_FAILED;
    ensures  how_far: parse_leaves(s, (char**)endptr, \result.is_ok);
 */
static inline result_f32_Error parse_f32(
    borrowed(const char*) s,
    const char**          endptr)
{
    require_msg(s != NULL, "parse_f32: input string is NULL");

    if (!*s || parse_is_ws_(*s)) {
        if (endptr != NULL) { *endptr = s; }
        return result_f32_Error_err(ERR_PARSE_FAILED);
    }

    char* eptr;
    errno = 0;  /* reset before strto*: ERANGE afterward is strtof's */
    f32 val = (f32)strtof(s, &eptr);

    if (eptr == s) {
        if (endptr != NULL) { *endptr = s; }
        return result_f32_Error_err(ERR_PARSE_FAILED);
    }

    if (endptr != NULL) { *endptr = eptr; }
    return result_f32_Error_ok(val);
}

#endif /* CANON_UTIL_PARSE_H */
