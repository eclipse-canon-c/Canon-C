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

#ifndef CANON_UTIL_STR_SPLIT_H
#define CANON_UTIL_STR_SPLIT_H

#include <stdbool.h>

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/ownership.h"
#include "core/memory.h"
#include "core/slice.h"
#include "semantics/result/result.h"
#include "semantics/error.h"
#include "util/str/str.h"
#include "util/str/str_view.h"

/**
 * @file util/str/str_split.h
 * @brief Zero-allocation, non-destructive string splitting, and in-place trimming
 *
 * Splits a str_t at a delimiter into the views of its parts, each a pointer
 * into the original with the part's length (API-003): nothing is copied or
 * changed. And trims a C string where it stands.
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Requires C99 or later
 * - Depends only on Canon-C core, semantics and util/str modules
 * - No direct standard library usage
 * - No platform-specific features
 * - Works on any architecture
 *
 * Thread-safety: Functions are reentrant and thread-safe. No shared state.
 *
 * Contracts:
 * ────────────────────────────────────────────────────────────────────────────
 * - parts must not be NULL, unless max_parts is 0 — violated → contract abort
 * - More parts than parts can hold is a data error → Err(ERR_CAPACITY_EXCEEDED)
 * - In-place trim: s must not be NULL — violated → contract abort
 *
 * The parts:
 * ────────────────────────────────────────────────────────────────────────────
 * Each part is a str_t into the original text: not null-terminated, valid
 * only as long as that text is. str_to_cstr() (util/str/str_view.h) copies
 * one out as a C string; str_trim_whitespace() trims one.
 *
 * Split modes:
 * ────────────────────────────────────────────────────────────────────────────
 * - str_split: skip empties — consecutive delimiters treated as one
 * - str_split_keep_empty: keep empties — preserves field structure (CSV)
 *
 * Usage pattern:
 * ────────────────────────────────────────────────────────────────────────────
 *   str_t parts[8];
 *   result_usize_Error r = str_split(str_from_cstr(line), ',', parts, 8u);
 *   if (result_usize_Error_is_err(r)) { ... }      // more than 8 parts
 *   usize n = result_usize_Error_unwrap(r);
 *
 * @sa util/str/str_join.h — joining utilities
 * @sa util/str/str_view.h — more on str_t
 */

/* ────────────────────────────────────────────────────────────────────────────
   result_usize_Error — how many parts, or that they did not fit

   Shared with util/file.h, under a guard: a program that makes
   result_usize_Error itself first defines CANON_RESULT_USIZE_ERROR_DEFINED
   too.
   ──────────────────────────────────────────────────────────────────────────── */

#ifndef CANON_RESULT_USIZE_ERROR_DEFINED
#define CANON_RESULT_USIZE_ERROR_DEFINED
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
CANON_RESULT(usize, Error)
#endif

/*@ // the view p is s's characters at to at + n - 1
    predicate str_part(str_t s, str_t p, integer at, integer n) =
        p.ptr == s.ptr + at && p.len == n && 0 <= at && 0 <= n && at + n <= s.len;
    // characters at to at + n - 1 of s are a run: no delimiter among them, and one after them or s's end
    predicate str_run{L}(str_t s, integer at, integer n, char delim) =
        (\forall integer k; at <= k < at + n ==> s.ptr[k] != delim) && (at + n == s.len || s.ptr[at + n] == delim);
    // characters from to to - 1 are delimiters, all of them
    predicate str_delims{L}(str_t s, integer from, integer to, char delim) = \forall integer k; from <= k < to ==> s.ptr[k] == delim;
    // where a part begins in s
    logic integer str_at(str_t s, str_t p) = p.ptr - s.ptr;
    // where the parts so far end: at 0 before the first
    logic integer str_past{L}(str_t s, str_t* parts, integer n) = n == 0 ? 0 : str_at(s, parts[n - 1]) + parts[n - 1].len;
    // the j-th part of a text whose empty parts are left out: a run of one character or more, and only delimiters before it
    predicate str_nth_run{L}(str_t s, str_t* parts, integer j, char delim) =
        str_part(s, parts[j], str_at(s, parts[j]), parts[j].len) && parts[j].len > 0 &&
        str_run(s, str_at(s, parts[j]), parts[j].len, delim) &&
        0 <= str_past(s, parts, j) <= str_at(s, parts[j]) && str_delims(s, str_past(s, parts, j), str_at(s, parts[j]), delim);
    predicate str_runs{L}(str_t s, str_t* parts, integer n, char delim) =
        \forall integer j; 0 <= j < n ==> str_nth_run(s, parts, j, delim);
    // and of one whose empty parts are kept: a run of none or more, from right after the delimiter that ends the one before
    logic integer str_next{L}(str_t s, str_t* parts, integer j) = j == 0 ? 0 : str_past(s, parts, j) + 1;
    predicate str_nth_field{L}(str_t s, str_t* parts, integer j, char delim) =
        str_part(s, parts[j], str_next(s, parts, j), parts[j].len) && str_run(s, str_next(s, parts, j), parts[j].len, delim);
    predicate str_fields{L}(str_t s, str_t* parts, integer n, char delim) =
        \forall integer j; 0 <= j < n ==> str_nth_field(s, parts, j, delim);
    // s's characters, and the first n parts, are what they were
    predicate str_text_kept{L1, L2}(str_t s) = \forall integer k; 0 <= k < s.len ==> \at(s.ptr[k], L2) == \at(s.ptr[k], L1);
    predicate str_parts_kept{L1, L2}(str_t* parts, integer n) =
        \forall integer j; 0 <= j < n ==> \at(parts[j].ptr, L2) == \at(parts[j].ptr, L1) && \at(parts[j].len, L2) == \at(parts[j].len, L1);
 */

/* ────────────────────────────────────────────────────────────────────────────
   Splitting — returns borrowed views (zero-copy, non-owning)
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Adds a part to parts, if there is room
 *
 * @remark Internal — for str_split() and str_split_keep_empty().
 */
/*@
    requires \valid(count) && (*count < max_parts ==> \valid(parts + *count) && \separated(count, parts + *count));
    assigns  *count, parts[*count .. (*count < max_parts ? *count : *count - 1)];
    ensures  full: \old(*count) >= max_parts ==> \result == \false && *count == \old(*count);
    ensures  room: \old(*count) < max_parts ==> \result == \true && *count == \old(*count) + 1;
    ensures  added: \old(*count) < max_parts ==> parts[\old(*count)].ptr == part.ptr && parts[\old(*count)].len == part.len;
 */
static inline bool split_add_(
    str_t*  parts,
    usize   max_parts,
    usize*  count,
    str_t   part)
{
    if (*count >= max_parts) { return false; }
    parts[*count] = part;
    *count += 1u;
    return true;
}

/**
 * @brief Splits a view by a single character delimiter, skipping empty parts
 *
 * Consecutive delimiters are treated as one. Leading and trailing
 * delimiters are skipped. An empty view, or one of delimiters only, has no
 * part.
 *
 * @param s         Text to split
 * @param delim     Single character delimiter
 * @param parts     Receives the parts, in order (must not be NULL unless
 *                  max_parts is 0 — contract)
 * @param max_parts How many parts it can hold
 * @return Ok(number of parts), all of them in parts, or
 *         Err(ERR_CAPACITY_EXCEEDED) if s has more than max_parts: parts then
 *         holds the first max_parts
 */
/*@
    requires str_valid(s);
    requires max_parts == 0 || (\valid(parts + (0 .. max_parts - 1)) &&
             (s.len > 0 ==> \separated(parts + (0 .. max_parts - 1), s.ptr + (0 .. s.len - 1))));
    assigns  parts[0 .. max_parts - 1];
    ensures  fits: \result.is_ok ==> \result.val.ok <= max_parts && str_runs(s, parts, \result.val.ok, delim);
    ensures  all_of_s: \result.is_ok ==> str_delims(s, str_past(s, parts, \result.val.ok), s.len, delim);
    ensures  too_many: !\result.is_ok ==> \result.val.err == ERR_CAPACITY_EXCEEDED && str_runs(s, parts, max_parts, delim) &&
               \exists integer k; str_past(s, parts, max_parts) <= k < s.len && s.ptr[k] != delim;
 */
static inline result_usize_Error str_split(
    str_t   s,
    char    delim,
    str_t*  parts,
    usize   max_parts)
{
    usize count = 0;
    usize i     = 0;

    require_msg((parts != NULL) || (max_parts == 0u), "str_split: parts is NULL");

    /*@ loop invariant 0 <= i <= s.len && 0 <= count <= max_parts;
        loop invariant runs: str_runs(s, parts, count, delim);
        loop invariant past: 0 <= str_past(s, parts, count) <= i;
        loop invariant since: str_delims(s, str_past(s, parts, count), i, delim);
        loop assigns i, count, parts[0 .. max_parts - 1];
        loop variant s.len - i;
     */
    while (i < s.len) {
        if (s.ptr[i] == delim) {
            i++;
        } else {
            const usize start = i;
            /*@ loop invariant start <= i <= s.len;
                loop invariant run: \forall integer k; start <= k < i ==> s.ptr[k] != delim;
                loop assigns i;
                loop variant s.len - i;
             */
            while ((i < s.len) && (s.ptr[i] != delim)) { i++; }
            /*@ assert a_run: CANON_WP_STEP_(start < i && str_run(s, start, i - start, delim)); */
            /*@ ghost Add: ; */
            if (!split_add_(parts, max_parts, &count, str_from(s.ptr + start, i - start))) {
                /*@ assert no_room: CANON_WP_STEP_(count == \at(count, Add) && str_parts_kept{Add, Here}(parts, count) && str_text_kept{Add, Here}(s)); */
                return result_usize_Error_err(ERR_CAPACITY_EXCEEDED);
            }
            /*@ assert one_more: CANON_WP_STEP_(count == \at(count, Add) + 1); */
            /*@ assert before: CANON_WP_STEP_(str_parts_kept{Add, Here}(parts, \at(count, Add))); */
            /*@ assert put: CANON_WP_STEP_(str_part(s, parts[\at(count, Add)], start, i - start) && str_at(s, parts[\at(count, Add)]) == start); */
            /*@ assert past_kept: CANON_WP_STEP_(str_past(s, parts, \at(count, Add)) == str_past{Add}(s, parts, \at(count, Add))); */
            /*@ assert text_kept: CANON_WP_STEP_(str_text_kept{Add, Here}(s)); */
            /*@ assert runs_kept: CANON_WP_STEP_(str_runs(s, parts, \at(count, Add), delim)); */
            /*@ assert the_new: CANON_WP_STEP_(str_nth_run(s, parts, \at(count, Add), delim)); */
            /*@ assert past_it: CANON_WP_STEP_(str_past(s, parts, count) == i); */
        }
    }

    return result_usize_Error_ok(count);
}

/**
 * @brief Splits a view by a single character delimiter, keeping empty parts
 *
 * Consecutive delimiters, a leading one and a trailing one each make an
 * empty part: n delimiters give n + 1 parts. Preserves the structure of
 * delimited data. An empty view has no part.
 *
 * @param s         Text to split
 * @param delim     Single character delimiter
 * @param parts     Receives the parts, in order (must not be NULL unless
 *                  max_parts is 0 — contract)
 * @param max_parts How many parts it can hold
 * @return Ok(number of parts), all of them in parts, or
 *         Err(ERR_CAPACITY_EXCEEDED) if s has more than max_parts: parts then
 *         holds the first max_parts
 */
/*@
    requires str_valid(s);
    requires max_parts == 0 || (\valid(parts + (0 .. max_parts - 1)) &&
             (s.len > 0 ==> \separated(parts + (0 .. max_parts - 1), s.ptr + (0 .. s.len - 1))));
    assigns  parts[0 .. max_parts - 1];
    ensures  empty: s.len == 0 ==> \result.is_ok && \result.val.ok == 0;
    ensures  fits: \result.is_ok ==> \result.val.ok <= max_parts && str_fields(s, parts, \result.val.ok, delim);
    ensures  all_of_s: \result.is_ok && s.len > 0 ==> \result.val.ok > 0 && str_past(s, parts, \result.val.ok) == s.len;
    ensures  too_many: !\result.is_ok ==> \result.val.err == ERR_CAPACITY_EXCEEDED && str_fields(s, parts, max_parts, delim) &&
               (max_parts > 0 ==> str_past(s, parts, max_parts) < s.len);
 */
static inline result_usize_Error str_split_keep_empty(
    str_t   s,
    char    delim,
    str_t*  parts,
    usize   max_parts)
{
    usize count = 0;
    usize start = 0;
    usize i;

    require_msg((parts != NULL) || (max_parts == 0u), "str_split_keep_empty: parts is NULL");

    if (s.len == 0u) { return result_usize_Error_ok(0u); }

    /*@ loop invariant 0 <= start <= i <= s.len && 0 <= count <= max_parts;
        loop invariant fields: str_fields(s, parts, count, delim);
        loop invariant from: start == str_next(s, parts, count);
        loop invariant run: \forall integer k; start <= k < i ==> s.ptr[k] != delim;
        loop assigns i, start, count, parts[0 .. max_parts - 1];
        loop variant s.len - i;
     */
    for (i = 0; i < s.len; i++) {
        if (s.ptr[i] == delim) {
            /*@ assert a_run: CANON_WP_STEP_(str_run(s, start, i - start, delim)); */
            /*@ ghost Add: ; */
            if (!split_add_(parts, max_parts, &count, str_from(s.ptr + start, i - start))) {
                /*@ assert no_room: CANON_WP_STEP_(count == \at(count, Add) && str_parts_kept{Add, Here}(parts, count) && str_text_kept{Add, Here}(s)); */
                return result_usize_Error_err(ERR_CAPACITY_EXCEEDED);
            }
            /*@ assert one_more: CANON_WP_STEP_(count == \at(count, Add) + 1); */
            /*@ assert before: CANON_WP_STEP_(str_parts_kept{Add, Here}(parts, \at(count, Add))); */
            /*@ assert put: CANON_WP_STEP_(str_part(s, parts[\at(count, Add)], start, i - start) && str_at(s, parts[\at(count, Add)]) == start); */
            /*@ assert past_kept: CANON_WP_STEP_(str_past(s, parts, \at(count, Add)) == str_past{Add}(s, parts, \at(count, Add))); */
            /*@ assert text_kept: CANON_WP_STEP_(str_text_kept{Add, Here}(s)); */
            /*@ assert fields_kept: CANON_WP_STEP_(str_fields(s, parts, \at(count, Add), delim)); */
            /*@ assert the_new: CANON_WP_STEP_(str_nth_field(s, parts, \at(count, Add), delim)); */
            /*@ assert past_it: CANON_WP_STEP_(str_past(s, parts, count) == i); */
            start = i + 1u;
        }
    }

    /* The last part, from the last delimiter to the end */
    /*@ assert last_run: CANON_WP_STEP_(str_run(s, start, s.len - start, delim)); */
    /*@ ghost Last: ; */
    if (!split_add_(parts, max_parts, &count, str_from(s.ptr + start, s.len - start))) {
        /*@ assert no_room: CANON_WP_STEP_(count == \at(count, Last) && str_parts_kept{Last, Here}(parts, count) && str_text_kept{Last, Here}(s)); */
        return result_usize_Error_err(ERR_CAPACITY_EXCEEDED);
    }
    /*@ assert one_last: CANON_WP_STEP_(count == \at(count, Last) + 1); */
    /*@ assert all_before: CANON_WP_STEP_(str_parts_kept{Last, Here}(parts, \at(count, Last))); */
    /*@ assert last_put: CANON_WP_STEP_(str_part(s, parts[\at(count, Last)], start, s.len - start) && str_at(s, parts[\at(count, Last)]) == start); */
    /*@ assert last_past: CANON_WP_STEP_(str_past(s, parts, \at(count, Last)) == str_past{Last}(s, parts, \at(count, Last))); */
    /*@ assert all_text: CANON_WP_STEP_(str_text_kept{Last, Here}(s)); */
    /*@ assert all_kept: CANON_WP_STEP_(str_fields(s, parts, \at(count, Last), delim)); */
    /*@ assert the_last: CANON_WP_STEP_(str_nth_field(s, parts, \at(count, Last), delim)); */
    return result_usize_Error_ok(count);
}

/*@ // the text at s was, in another state, m characters of it from a on: a text of n characters, those before and after them gone
    predicate cstr_cut{L1, L2}(char* s, integer a, integer m) =
        0 <= a && 0 <= m && a + m <= \at(strlen(s), L1) && \at(strlen(s), L2) == m &&
        \forall integer k; 0 <= k < m ==> \at(s[k], L2) == \at(s[a + k], L1);
    // characters x to y - 1 are c, all of them, or whitespace
    predicate cstr_all{L}(char* s, integer x, integer y, integer c) = \forall integer k; x <= k < y ==> s[k] == c;
    predicate cstr_all_white{L}(char* s, integer x, integer y) = \forall integer k; x <= k < y ==> str_white(s[k]);
 */

/* ────────────────────────────────────────────────────────────────────────────
   In-place trimming — modifies caller-owned buffer
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Trims specific character from both ends of string (in-place)
 *
 * Removes all occurrences of a specific character from the beginning and
 * end of a string, modifying the buffer in-place.
 *
 * @param s        Writable null-terminated string (must not be NULL — contract)
 * @param trim_ch  Character to remove from both ends
 * @return Pointer to trimmed string (same as input s)
 */
/*@
    requires cstr_valid(s) && \valid(s + (0 .. strlen(s)));
    assigns  s[0 .. strlen(s)];
    ensures  \result == s && cstr_valid(s);
    ensures  no_ends: strlen(s) > 0 ==> !(s[0] == trim_ch) && !(s[strlen(s) - 1] == trim_ch);
    ensures  cut: \exists integer a; cstr_cut{Pre, Post}(s, a, strlen(s)) &&
               cstr_all{Pre}(s, 0, a, trim_ch) && cstr_all{Pre}(s, a + strlen(s), \old(strlen(s)), trim_ch);
 */
static inline char* cstr_trim_char_inplace(char* s, char trim_ch) {
    char* start;
    char* end;

    require_msg(s != NULL, "cstr_trim_char_inplace: s is NULL");

    if (!*s) {
        /*@ assert empty: CANON_WP_STEP_(strlen(s) == 0 && cstr_cut{Pre, Here}(s, 0, strlen(s))); */
        /*@ assert none: CANON_WP_STEP_(cstr_all{Pre}(s, 0, 0, trim_ch) && cstr_all{Pre}(s, 0 + strlen(s), \at(strlen(s), Pre), trim_ch)); */
        return s;
    }

    /* Trim leading */
    start = s;
    /*@ ghost usize from = 0; */
    /*@ loop invariant at: start == s + from && 0 <= from <= strlen(s);
        loop invariant before: cstr_all(s, 0, from, trim_ch);
        loop assigns start, from;
        loop variant strlen(s) - from;
     */
    while (*start == trim_ch) { ++start; /*@ ghost from++; */ }

    /* All trimmed → empty string */
    if (!*start) {
        /*@ assert whole: CANON_WP_STEP_(from == strlen(s)); */
        s[0] = '\0';
        /*@ assert nothing: CANON_WP_STEP_(strlen(s) == 0 && cstr_cut{Pre, Here}(s, from, strlen(s))); */
        /*@ assert none_after: CANON_WP_STEP_(cstr_all{Pre}(s, from + strlen(s), \at(strlen(s), Pre), trim_ch)); */
        return s;
    }

    /* Move content left if needed */
    /*@ assert rest: CANON_WP_STEP_(strlen(start) == strlen(s) - from); */
    if (start > s) {
        mem_move(s, start, cstr_len(start) + 1u);
    }
    /*@ assert moved: CANON_WP_STEP_(\forall integer k; 0 <= k <= \at(strlen(s), Pre) - from ==> s[k] == \at(s[\at(from + k, Here)], Pre)); */
    /*@ assert moved_from: CANON_WP_STEP_(\forall integer k; from <= k <= \at(strlen(s), Pre) ==> \at(s[k], Pre) == s[k - from]); */
    /*@ assert ends: CANON_WP_STEP_(strlen(s) == \at(strlen(s), Pre) - from); */

    /* Trim trailing */
    end = s + cstr_len(s);
    /*@ ghost usize kept = (usize)(end - s); */
    /*@ loop invariant to: end == s + kept && 0 <= kept <= strlen(s);
        loop invariant after: cstr_all(s, kept, strlen(s), trim_ch);
        loop assigns end, kept;
        loop variant kept;
     */
    while ((end > s) && (*(end - 1) == trim_ch)) { --end; /*@ ghost kept--; */ }
    /*@ assert some: CANON_WP_STEP_(kept > 0); */
    /*@ ghost End: ; */
    *end = '\0';
    /*@ assert still: CANON_WP_STEP_(\forall integer k; 0 <= k < kept ==> s[k] == \at(s[k], End)); */
    /*@ assert cut_it: CANON_WP_STEP_(strlen(s) == kept && cstr_cut{Pre, Here}(s, from, strlen(s))); */
    /*@ assert gone: CANON_WP_STEP_(cstr_all{Pre}(s, from + strlen(s), \at(strlen(s), Pre), trim_ch)); */

    return s;
}

/**
 * @brief Trims all whitespace characters from both ends (in-place)
 *
 * Removes leading and trailing whitespace (space, tab, newline,
 * carriage return, form feed, vertical tab).
 *
 * @param s Writable null-terminated string (must not be NULL — contract)
 * @return Pointer to trimmed string (same as input s)
 */
/*@
    requires cstr_valid(s) && \valid(s + (0 .. strlen(s)));
    assigns  s[0 .. strlen(s)];
    ensures  \result == s && cstr_valid(s);
    ensures  no_ends: strlen(s) > 0 ==> !(str_white(s[0])) && !(str_white(s[strlen(s) - 1]));
    ensures  cut: \exists integer a; cstr_cut{Pre, Post}(s, a, strlen(s)) &&
               cstr_all_white{Pre}(s, 0, a) && cstr_all_white{Pre}(s, a + strlen(s), \old(strlen(s)));
 */
static inline char* cstr_trim_whitespace_inplace(char* s) {
    char* start;
    char* end;

    require_msg(s != NULL, "cstr_trim_whitespace_inplace: s is NULL");

    if (!*s) {
        /*@ assert empty: CANON_WP_STEP_(strlen(s) == 0 && cstr_cut{Pre, Here}(s, 0, strlen(s))); */
        /*@ assert none: CANON_WP_STEP_(cstr_all_white{Pre}(s, 0, 0) && cstr_all_white{Pre}(s, 0 + strlen(s), \at(strlen(s), Pre))); */
        return s;
    }

    /* Trim leading whitespace */
    start = s;
    /*@ ghost usize from = 0; */
    /*@ loop invariant at: start == s + from && 0 <= from <= strlen(s);
        loop invariant before: cstr_all_white(s, 0, from);
        loop assigns start, from;
        loop variant strlen(s) - from;
     */
    while (*start && str_is_ws_(*start)) { ++start; /*@ ghost from++; */ }

    /* All whitespace → empty string */
    if (!*start) {
        /*@ assert whole: CANON_WP_STEP_(from == strlen(s)); */
        s[0] = '\0';
        /*@ assert nothing: CANON_WP_STEP_(strlen(s) == 0 && cstr_cut{Pre, Here}(s, from, strlen(s))); */
        /*@ assert none_after: CANON_WP_STEP_(cstr_all_white{Pre}(s, from + strlen(s), \at(strlen(s), Pre))); */
        return s;
    }

    /* Move content left if needed */
    /*@ assert rest: CANON_WP_STEP_(strlen(start) == strlen(s) - from); */
    if (start > s) {
        mem_move(s, start, cstr_len(start) + 1u);
    }
    /*@ assert moved: CANON_WP_STEP_(\forall integer k; 0 <= k <= \at(strlen(s), Pre) - from ==> s[k] == \at(s[\at(from + k, Here)], Pre)); */
    /*@ assert moved_from: CANON_WP_STEP_(\forall integer k; from <= k <= \at(strlen(s), Pre) ==> \at(s[k], Pre) == s[k - from]); */
    /*@ assert ends: CANON_WP_STEP_(strlen(s) == \at(strlen(s), Pre) - from); */

    /* Trim trailing whitespace */
    end = s + cstr_len(s);
    /*@ ghost usize kept = (usize)(end - s); */
    /*@ loop invariant to: end == s + kept && 0 <= kept <= strlen(s);
        loop invariant after: cstr_all_white(s, kept, strlen(s));
        loop assigns end, kept;
        loop variant kept;
     */
    while ((end > s) && str_is_ws_(*(end - 1))) { --end; /*@ ghost kept--; */ }
    /*@ assert some: CANON_WP_STEP_(kept > 0); */
    /*@ ghost End: ; */
    *end = '\0';
    /*@ assert still: CANON_WP_STEP_(\forall integer k; 0 <= k < kept ==> s[k] == \at(s[k], End)); */
    /*@ assert cut_it: CANON_WP_STEP_(strlen(s) == kept && cstr_cut{Pre, Here}(s, from, strlen(s))); */
    /*@ assert gone: CANON_WP_STEP_(cstr_all_white{Pre}(s, from + strlen(s), \at(strlen(s), Pre))); */

    return s;
}

#endif /* CANON_UTIL_STR_SPLIT_H */
