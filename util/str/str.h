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

#ifndef CANON_UTIL_STR_H
#define CANON_UTIL_STR_H

#include <stdbool.h>

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/ownership.h"
#include "core/memory.h"
#include "semantics/option/option.h"

/**
 * @file util/str/str.h
 * @brief Safe, explicit and ownership-aware C string utilities
 *
 * Provides modern string manipulation utilities with clear ownership semantics
 * and explicit allocation boundaries. Implements both heap-allocating and
 * buffer-based operations, along with pure predicate functions for string
 * comparison and checking.
 *
 * Naming convention (API-003):
 * ────────────────────────────────────────────────────────────────────────────
 * cstr_ names a function on a C string, a null-terminated const char*: this
 * module's all do. str_ names one on str_t, core/slice.h's view of a text, a
 * pointer with its length: core/slice.h has the first ones, and
 * util/str/str_view.h, str_split.h and str_join.h the rest.
 * str_from_cstr() makes a str_t of a C string.
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Requires C99 or later
 * - Depends only on Canon-C core modules (types, contract, ownership, memory, option)
 * - No direct standard library string functions used
 * - No platform-specific features
 * - Works on any architecture
 *
 * Thread-safety: Functions are reentrant and thread-safe. No shared state.
 *
 * Contracts:
 * ────────────────────────────────────────────────────────────────────────────
 * Functions that require valid input use require_msg for NULL pointer checks,
 * and for a source that overlaps what is written.
 * cstr_len is the exception — NULL returns 0 by convention (used as a building
 * block everywhere, including places where NULL is a valid sentinel).
 * cstr_equal also accepts NULL — two NULLs compare equal by design.
 *
 * Ownership model:
 * ────────────────────────────────────────────────────────────────────────────
 * 1. OWNED STRINGS (cstr_alloc_* functions):
 *    - Allocates on heap via mem_alloc
 *    - Returns option_charp
 *    - Caller OWNS the result
 *    - Caller MUST free with cstr_free()
 *
 * 2. BORROWED STRINGS (cstr_*_into functions):
 *    - Caller provides buffer
 *    - Returns bool (success/failure)
 *    - Zero allocations
 */

/* ────────────────────────────────────────────────────────────────────────────
   option_charp — canonical owned string Option type
   ──────────────────────────────────────────────────────────────────────────── */

/* Under a guard: a program that makes option_charp itself defines the typedef
   and CANON_OPTION_CHARP_DEFINED first. */
#ifndef CANON_OPTION_CHARP_DEFINED
#define CANON_OPTION_CHARP_DEFINED
typedef char* charp;
CANON_OPTION(charp)
#endif

/* ────────────────────────────────────────────────────────────────────────────
   Primitive string operations — must be defined before use below
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Returns length of null-terminated string (excluding null terminator)
 *
 * NULL-safe by design — NULL returns 0. This is intentional: cstr_len is
 * used as a building block everywhere, including contexts where NULL is
 * a valid sentinel value.
 *
 * @param s Null-terminated string (NULL → 0)
 * @return Number of characters before null terminator
 */
static inline usize cstr_len(borrowed(const char*) s) {
    if (!s) { return 0; }
    usize len = 0;
    while (s[len] != '\0') { len++; }
    return len;
}

/* Whether the np bytes at p and the nq bytes at q, neither count 0, share one:
   mem_regions_overlap (core/memory.h) for two lengths. By address, as there. */
static inline bool cstr_overlap_(const void* p, usize np, const void* q, usize nq) {
    const usize up = (usize)(uintptr_t)p;
    const usize uq = (usize)(uintptr_t)q;
    return (up <= uq) ? ((uq - up) < np) : ((up - uq) < nq);
}

/**
 * @brief Lexicographic comparison of two null-terminated strings
 *
 * @param a First string (must not be NULL — contract)
 * @param b Second string (must not be NULL — contract)
 * @return <0 if a < b, 0 if equal, >0 if a > b
 */
static inline int cstr_compare(
    borrowed(const char*) a,
    borrowed(const char*) b)
{
    require_msg(a != NULL, "cstr_compare: a is NULL");
    require_msg(b != NULL, "cstr_compare: b is NULL");
    const char* pa = a;
    const char* pb = b;
    while (*pa && (*pa == *pb)) { pa++; pb++; }
    return (int)(unsigned char)*pa - (int)(unsigned char)*pb;
}

/**
 * @brief Lexicographic comparison of at most n characters
 *
 * When n == 0, no characters are compared — always returns 0.
 *
 * @param a First string (must not be NULL — contract)
 * @param b Second string (must not be NULL — contract)
 * @param n Maximum number of characters to compare (0 → always equal)
 * @return <0 if a < b, 0 if equal or n == 0, >0 if a > b
 */
static inline int cstr_ncompare(
    borrowed(const char*) a,
    borrowed(const char*) b,
    usize                 n)
{
    if (n == 0u) { return 0u; }
    require_msg(a != NULL, "cstr_ncompare: a is NULL");
    require_msg(b != NULL, "cstr_ncompare: b is NULL");
    const char* pa = a;
    const char* pb = b;
    usize m = n;
    while ((m > 1u) && *pa && (*pa == *pb)) { pa++; pb++; m--; }
    return (int)(unsigned char)*pa - (int)(unsigned char)*pb;
}
#ifndef CANON_FREESTANDING   /* no heap in a freestanding build */
/* ────────────────────────────────────────────────────────────────────────────
   Owned strings — heap allocation (caller must free with cstr_free)
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Allocates a new heap copy of a null-terminated string
 *
 * NULL input returns None (not a contract violation) — this function is
 * frequently used at boundaries where NULL is a valid "no string" sentinel.
 *
 * @param s Source null-terminated string (NULL → None)
 * @return Some(owned heap-allocated copy) on success
 *         None on NULL input or allocation failure
 *
 * @remark Caller MUST free with cstr_free()
 */
static inline option_charp cstr_alloc_copy(borrowed(const char*) s) {
    if (!s) { return option_charp_none(); }
    const usize len = cstr_len(s);
    char* copy = (char*)mem_alloc(len + 1u);
    if (!copy) { return option_charp_none(); }
    mem_copy(copy, s, len + 1u);
    return option_charp_some(copy);
}

/**
 * @brief Allocates concatenation of two null-terminated strings
 *
 * @param a First string (must not be NULL — contract)
 * @param b Second string (must not be NULL — contract)
 * @return Some(owned concatenated string) on success
 *         None on allocation failure, or a length beyond usize
 *
 * @remark Caller MUST free with cstr_free()
 */
static inline option_charp cstr_alloc_concat(
    borrowed(const char*) a,
    borrowed(const char*) b)
{
    require_msg(a != NULL, "cstr_alloc_concat: a is NULL");
    require_msg(b != NULL, "cstr_alloc_concat: b is NULL");
    const usize len_a = cstr_len(a);
    const usize len_b = cstr_len(b);
    usize size;
    if (!checked_add(len_a, len_b + 1u, &size)) { return option_charp_none(); }
    char* result = (char*)mem_alloc(size);
    if (!result) { return option_charp_none(); }
    mem_copy(result, a, len_a);
    mem_copy(result + len_a, b, len_b + 1u);
    return option_charp_some(result);
}

/**
 * @brief Allocates a substring from source string
 *
 * @param s     Source null-terminated string (must not be NULL — contract)
 * @param start Starting index (0-based, inclusive)
 * @param len   Desired length (clamped if exceeds remaining string)
 * @return Some(owned substring) on success
 *         None on invalid range or allocation failure
 *
 * @remark Caller MUST free with cstr_free()
 */
static inline option_charp cstr_alloc_sub(
    borrowed(const char*) s,
    usize                 start,
    usize                 len)
{
    require_msg(s != NULL, "cstr_alloc_sub: s is NULL");
    const usize s_len = cstr_len(s);
    if (start >= s_len) { return option_charp_none(); }
    const usize rest = s_len - start;
    const usize l = (len > rest) ? rest : len;
    char* result = (char*)mem_alloc(l + 1u);
    if (!result) { return option_charp_none(); }
    mem_copy(result, s + start, l);
    result[l] = '\0';
    return option_charp_some(result);
}

/**
 * @brief Frees a string allocated by any cstr_alloc_* function
 *
 * NULL-safe — calling with NULL is a no-op.
 */
static inline void cstr_free(char* s) {
    mem_free(s);
}
#endif /* CANON_FREESTANDING */
/* ────────────────────────────────────────────────────────────────────────────
   Borrowed strings — zero-allocation, caller provides buffer
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Safely copies source string into fixed-size buffer
 *
 * All-or-nothing — copies only if source fits completely.
 *
 * @param dest      Writable destination buffer (must not be NULL — contract)
 * @param dest_size Size of buffer in bytes (must be > 0)
 * @param src       Null-terminated source string (must not be NULL, nor
 *                  overlap the bytes written — contract)
 * @return true on successful full copy, false if would overflow
 */
static inline bool cstr_copy_into(
    char*                 dest,
    usize                 dest_size,
    borrowed(const char*) src)
{
    require_msg(dest != NULL, "cstr_copy_into: dest is NULL");
    require_msg(src  != NULL, "cstr_copy_into: src is NULL");
    if (dest_size == 0u) { return false; }
    const usize src_len = cstr_len(src);
    if ((src_len + 1u) > dest_size) { return false; }
    mem_copy(dest, src, src_len + 1u);
    return true;
}

/**
 * @brief Safely concatenates two strings into fixed-size buffer
 *
 * All-or-nothing — concatenates only if result fits completely.
 *
 * @param dest      Writable destination buffer (must not be NULL — contract)
 * @param dest_size Size of buffer in bytes (must be > 0)
 * @param a         First null-terminated string (must not be NULL — contract).
 *                  It may be dest itself: b is then appended to it. Otherwise
 *                  it does not overlap the bytes written (contract)
 * @param b         Second null-terminated string (must not be NULL, nor
 *                  overlap the bytes written — contract)
 * @return true on successful full concatenation, false if would overflow
 */
static inline bool cstr_concat_into(
    char*                 dest,
    usize                 dest_size,
    borrowed(const char*) a,
    borrowed(const char*) b)
{
    require_msg(dest != NULL, "cstr_concat_into: dest is NULL");
    require_msg(a    != NULL, "cstr_concat_into: a is NULL");
    require_msg(b    != NULL, "cstr_concat_into: b is NULL");
    if (dest_size == 0u) { return false; }
    const usize len_a = cstr_len(a);
    const usize len_b = cstr_len(b);
    /* Written so that no sum passes usize */
    if ((len_a >= dest_size) || (len_b >= (dest_size - len_a))) { return false; }
    require_msg((a == dest) || !cstr_overlap_(dest, len_a + len_b + 1u, a, len_a + 1u),
                "cstr_concat_into: a overlaps the result");
    require_msg(!cstr_overlap_(dest, len_a + len_b + 1u, b, len_b + 1u),
                "cstr_concat_into: b overlaps the result");
    if (a != dest) { mem_copy(dest, a, len_a); }
    mem_copy(dest + len_a, b, len_b + 1u);
    return true;
}

/* ────────────────────────────────────────────────────────────────────────────
   Pure predicates — fast, const-correct string checks
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Checks if two null-terminated strings are equal
 *
 * NULL-safe by design — two NULLs compare equal, NULL vs non-NULL is false.
 * This is intentional: cstr_equal is frequently used in conditionals where
 * one or both sides may be absent.
 */
static inline bool cstr_equal(
    borrowed(const char*) a,
    borrowed(const char*) b)
{
    if (a == b) { return true; }
    if (!a || !b) { return false; }
    return cstr_compare(a, b) == 0;
}

/**
 * @brief Checks if null-terminated string starts with given prefix
 *
 * @param s      String to check (must not be NULL — contract)
 * @param prefix Prefix to look for (must not be NULL — contract)
 * @return true if s begins with prefix (empty prefix → always true)
 */
static inline bool cstr_starts_with(
    borrowed(const char*) s,
    borrowed(const char*) prefix)
{
    require_msg(s      != NULL, "cstr_starts_with: s is NULL");
    require_msg(prefix != NULL, "cstr_starts_with: prefix is NULL");
    const usize prefix_len = cstr_len(prefix);
    if (prefix_len == 0u) { return true; }
    return cstr_ncompare(s, prefix, prefix_len) == 0;
}

/**
 * @brief Checks if null-terminated string ends with given suffix
 *
 * @param s      String to check (must not be NULL — contract)
 * @param suffix Suffix to look for (must not be NULL — contract)
 * @return true if s ends with suffix
 */
static inline bool cstr_ends_with(
    borrowed(const char*) s,
    borrowed(const char*) suffix)
{
    require_msg(s      != NULL, "cstr_ends_with: s is NULL");
    require_msg(suffix != NULL, "cstr_ends_with: suffix is NULL");
    const usize s_len = cstr_len(s);
    const usize suffix_len = cstr_len(suffix);
    if (suffix_len > s_len) { return false; }
    return cstr_compare(s + s_len - suffix_len, suffix) == 0;
}

#endif /* CANON_UTIL_STR_H */
