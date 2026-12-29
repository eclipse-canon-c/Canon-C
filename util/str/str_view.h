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
#ifndef CANON_UTIL_STR_VIEW_H
#define CANON_UTIL_STR_VIEW_H

#include <stdbool.h>

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/ownership.h"
#include "core/memory.h"
#include "core/slice.h"
#include "semantics/option/option.h"

/**
 * @file util/str/str_view.h
 * @brief More on str_t: compare, find a character, trim, copy to a C string
 *
 * str_t is core/slice.h's view of a text: a pointer with its length, no
 * null terminator needed, no memory owned. core/slice.h makes, compares and
 * cuts one: str_from, str_from_cstr, str_empty, str_is_empty, str_equal,
 * str_starts_with, str_ends_with, str_slice, str_take, str_skip and
 * str_as_bytes. This header adds what it does not have, and
 * util/str/str_split.h and util/str/str_join.h split a str_t and join
 * several (API-003).
 *
 * Core properties:
 * ────────────────────────────────────────────────────────────────────────────
 * - No allocation; a view given back points into the view given
 * - Binary-safe — a zero byte is a character like another
 * - An empty view may have a NULL pointer, as str_empty()'s
 * - A view is valid only as long as the text it points to
 *
 * Contracts:
 * ────────────────────────────────────────────────────────────────────────────
 * - A str_t with a length has a pointer: str_from() checks it
 * - str_to_cstr: dest must not be NULL, nor the view lie in the bytes written
 *   — violated → contract abort
 *
 * Usage pattern:
 * ────────────────────────────────────────────────────────────────────────────
 *   str_t line = str_from_cstr("  name = value ");
 *   option_usize eq = str_find_char(line, '=');
 *   if (option_usize_is_some(eq)) {
 *       usize at   = option_usize_unwrap(eq);
 *       str_t name  = str_trim_whitespace(str_take(line, at));
 *       str_t value = str_trim_whitespace(str_skip(line, at + 1u));
 *   }
 *
 * @sa core/slice.h         — str_t and its first functions
 * @sa util/str/str.h       — C strings, cstr_*
 * @sa util/str/str_split.h — a str_t split at a delimiter
 * @sa util/str/str_join.h  — several joined into one C string
 */

/* ────────────────────────────────────────────────────────────────────────────
   option_usize — str_find_char's index, or None

   Shared with data/bitset.h, under the guard that header has: a program that
   makes option_usize itself first defines CANON_OPTION_USIZE_DEFINED too.
   ──────────────────────────────────────────────────────────────────────────── */

#ifndef CANON_OPTION_USIZE_DEFINED
#define CANON_OPTION_USIZE_DEFINED
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
CANON_OPTION(usize)
#endif

/* ────────────────────────────────────────────────────────────────────────────
   Comparison
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Lexicographic comparison of two views, by their bytes
 *
 * A view that begins with the whole of another is the greater of the two.
 *
 * @return <0 if a < b, 0 if equal, >0 if a > b
 */
static inline int str_compare(str_t a, str_t b) {
    const usize min_len = (a.len < b.len) ? a.len : b.len;
    if (min_len > 0u) {
        const int cmp = mem_compare(a.ptr, b.ptr, min_len);
        if (cmp != 0) { return cmp; }
    }
    return (a.len < b.len) ? -1 : ((a.len > b.len) ? 1 : 0);
}

/* ────────────────────────────────────────────────────────────────────────────
   Character search
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Finds the first occurrence of a character
 *
 * @param s View to search
 * @param c Character to look for ('\0' too)
 * @return Some(index of the first c), or None if s has none
 */
static inline option_usize str_find_char(str_t s, char c) {
    usize i;
    for (i = 0; i < s.len; i++) {
        if (s.ptr[i] == c) { return option_usize_some(i); }
    }
    return option_usize_none();
}

/* ────────────────────────────────────────────────────────────────────────────
   Trimming
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Checks if a character is ASCII whitespace
 *
 * Avoids <ctype.h> and locale dependency.
 * Recognizes: space, tab, newline, carriage return, form feed, vertical tab.
 *
 * @remark Internal — for str_trim_whitespace() and
 *         cstr_trim_whitespace_inplace().
 */
static inline bool str_is_ws_(char c) {
    switch (c) {
        case ' ': case '\t': case '\n': case '\r':
        case '\f': case '\v':
            return true;
        default:
            return false;
    }
}

/**
 * @brief Returns s without the whitespace at its ends
 *
 * Nothing is moved or changed: the view given back points into s. The same
 * characters as cstr_trim_whitespace_inplace()'s.
 *
 * @return What is left of s; an empty view if s is whitespace only
 */
static inline str_t str_trim_whitespace(str_t s) {
    usize start = 0;
    usize end   = s.len;
    while ((start < end) && str_is_ws_(s.ptr[start]))    { start++; }
    while ((end > start) && str_is_ws_(s.ptr[end - 1u])) { end--; }
    return str_slice(s, start, end);
}

/* ────────────────────────────────────────────────────────────────────────────
   Copy to a C string
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Copies a view into a buffer and ends it with a null terminator
 *
 * All-or-nothing — copies only if the whole view and the terminator fit. A
 * zero byte in s is copied as it is, and the C string then ends there.
 *
 * @param dest      Writable destination buffer (must not be NULL — contract)
 * @param dest_size Size of buffer in bytes (s.len + 1 are needed)
 * @param s         View to copy; it must not overlap the s.len + 1 bytes written
 * @return true if it fit and was copied, false if the buffer is too small,
 *         dest then as it was
 */
static inline bool str_to_cstr(char* dest, usize dest_size, str_t s) {
    require_msg(dest != NULL, "str_to_cstr: dest is NULL");
    if (dest_size <= s.len) { return false; }
    if (s.len > 0u) { mem_copy(dest, s.ptr, s.len); }
    dest[s.len] = '\0';
    return true;
}

#endif /* CANON_UTIL_STR_VIEW_H */
