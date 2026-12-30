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

/*@ // c is one of ASCII's six whitespace characters
    predicate str_white(integer c) = c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
 */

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
/*@
    requires str_valid(a) && str_valid(b);
    requires init_ab: a.len > 0 && b.len > 0 && a.ptr != b.ptr ==>
             \initialized(a.ptr + (0 .. (a.len < b.len ? a.len : b.len) - 1)) &&
             \initialized(b.ptr + (0 .. (a.len < b.len ? a.len : b.len) - 1));
    requires no_dangling_a: a.len > 0 && b.len > 0 && a.ptr != b.ptr ==>
             \forall integer i; 0 <= i < a.len && i < b.len ==> !\dangling(a.ptr + i);
    requires no_dangling_b: a.len > 0 && b.len > 0 && a.ptr != b.ptr ==>
             \forall integer i; 0 <= i < a.len && i < b.len ==> !\dangling(b.ptr + i);
    assigns  \nothing;
    ensures  both_empty: a.len == 0 && b.len == 0 ==> \result == 0;
    ensures  one_empty: (a.len == 0 < b.len ==> \result < 0) && (b.len == 0 < a.len ==> \result > 0);
    ensures  same_start: a.ptr == b.ptr ==> (\result < 0 <==> a.len < b.len) && (\result > 0 <==> a.len > b.len);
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
/*@
    requires str_valid(s);
    assigns  \nothing;
    ensures  some: \result.has_value ==> \result.value < s.len && s.ptr[\result.value] == c;
    ensures  first: \result.has_value ==> \forall integer k; 0 <= k < \result.value ==> s.ptr[k] != c;
    ensures  none: !\result.has_value ==> \forall integer k; 0 <= k < s.len ==> s.ptr[k] != c;
 */
static inline option_usize str_find_char(str_t s, char c) {
    usize i;
    /*@ loop invariant 0 <= i <= s.len;
        loop invariant before: \forall integer k; 0 <= k < i ==> s.ptr[k] != c;
        loop assigns i;
        loop variant s.len - i;
     */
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
/*@
    assigns \nothing;
    ensures \result <==> str_white(c);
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
/*@
    requires str_valid(s);
    assigns  \nothing;
    ensures  str_valid(\result);
    ensures  nothing_left: \result.len == 0 <==> (\forall integer k; 0 <= k < s.len ==> str_white(s.ptr[k]));
    ensures  in_s: \result.len > 0 ==> \base_addr(\result.ptr) == \base_addr(s.ptr) &&
                   0 <= \result.ptr - s.ptr && (\result.ptr - s.ptr) + \result.len <= s.len;
    ensures  no_white_ends: \result.len > 0 ==> !str_white(\result.ptr[0]) && !str_white(\result.ptr[\result.len - 1]);
    ensures  white_before: \result.len > 0 ==> \forall integer k; 0 <= k < \result.ptr - s.ptr ==> str_white(s.ptr[k]);
    ensures  white_after: \result.len > 0 ==>
               \forall integer k; (\result.ptr - s.ptr) + \result.len <= k < s.len ==> str_white(s.ptr[k]);
 */
static inline str_t str_trim_whitespace(str_t s) {
    usize start = 0;
    usize end   = s.len;
    /*@ loop invariant 0 <= start <= end;
        loop invariant before: \forall integer k; 0 <= k < start ==> str_white(s.ptr[k]);
        loop assigns start;
        loop variant end - start;
     */
    while ((start < end) && str_is_ws_(s.ptr[start]))    { start++; }
    /*@ loop invariant start <= end <= s.len;
        loop invariant after: \forall integer k; end <= k < s.len ==> str_white(s.ptr[k]);
        loop assigns end;
        loop variant end;
     */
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
/*@
    requires dest != \null && (dest_size == 0 || \valid(dest + (0 .. dest_size - 1)));
    requires str_valid(s);
    behavior small:
        assumes dest_size <= s.len;
        assigns \nothing;
        ensures \result == \false;
    behavior fits:
        assumes s.len < dest_size;
        requires apart: s.len > 0 ==> \separated(dest + (0 .. s.len), s.ptr + (0 .. s.len - 1));
        assigns dest[0 .. s.len];
        ensures \result == \true;
        ensures copied: \forall integer k; 0 <= k < s.len ==> dest[k] == \old(s.ptr[k]);
        ensures ended: dest[s.len] == 0;
    complete behaviors;
    disjoint behaviors;
 */
static inline bool str_to_cstr(char* dest, usize dest_size, str_t s) {
    require_msg(dest != NULL, "str_to_cstr: dest is NULL");
    if (dest_size <= s.len) { return false; }
    if (s.len > 0u) { mem_copy(dest, s.ptr, s.len); }
    dest[s.len] = '\0';
    return true;
}

#endif /* CANON_UTIL_STR_VIEW_H */
