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

/* ────────────────────────────────────────────────────────────────────────────
   Splitting — returns borrowed views (zero-copy, non-owning)
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Adds a part to parts, if there is room
 *
 * @remark Internal — for str_split() and str_split_keep_empty().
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
static inline result_usize_Error str_split(
    str_t   s,
    char    delim,
    str_t*  parts,
    usize   max_parts)
{
    usize count = 0;
    usize i     = 0;

    require_msg((parts != NULL) || (max_parts == 0u), "str_split: parts is NULL");

    while (i < s.len) {
        if (s.ptr[i] == delim) {
            i++;
        } else {
            const usize start = i;
            while ((i < s.len) && (s.ptr[i] != delim)) { i++; }
            if (!split_add_(parts, max_parts, &count, str_from(s.ptr + start, i - start))) {
                return result_usize_Error_err(ERR_CAPACITY_EXCEEDED);
            }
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

    for (i = 0; i < s.len; i++) {
        if (s.ptr[i] == delim) {
            if (!split_add_(parts, max_parts, &count, str_from(s.ptr + start, i - start))) {
                return result_usize_Error_err(ERR_CAPACITY_EXCEEDED);
            }
            start = i + 1u;
        }
    }

    /* The last part, from the last delimiter to the end */
    if (!split_add_(parts, max_parts, &count, str_from(s.ptr + start, s.len - start))) {
        return result_usize_Error_err(ERR_CAPACITY_EXCEEDED);
    }
    return result_usize_Error_ok(count);
}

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
static inline char* cstr_trim_char_inplace(char* s, char trim_ch) {
    char* start;
    char* end;

    require_msg(s != NULL, "cstr_trim_char_inplace: s is NULL");

    if (!*s) { return s; }

    /* Trim leading */
    start = s;
    while (*start == trim_ch) { ++start; }

    /* All trimmed → empty string */
    if (!*start) {
        s[0] = '\0';
        return s;
    }

    /* Move content left if needed */
    if (start > s) {
        mem_move(s, start, cstr_len(start) + 1u);
    }

    /* Trim trailing */
    end = s + cstr_len(s);
    while ((end > s) && (*(end - 1) == trim_ch)) { --end; }
    *end = '\0';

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
static inline char* cstr_trim_whitespace_inplace(char* s) {
    char* start;
    char* end;

    require_msg(s != NULL, "cstr_trim_whitespace_inplace: s is NULL");

    if (!*s) { return s; }

    /* Trim leading whitespace */
    start = s;
    while (*start && str_is_ws_(*start)) { ++start; }

    /* All whitespace → empty string */
    if (!*start) {
        s[0] = '\0';
        return s;
    }

    /* Move content left if needed */
    if (start > s) {
        mem_move(s, start, cstr_len(start) + 1u);
    }

    /* Trim trailing whitespace */
    end = s + cstr_len(s);
    while ((end > s) && str_is_ws_(*(end - 1))) { --end; }
    *end = '\0';

    return s;
}

#endif /* CANON_UTIL_STR_SPLIT_H */
