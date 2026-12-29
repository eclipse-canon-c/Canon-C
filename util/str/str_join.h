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

#ifndef CANON_UTIL_STR_JOIN_H
#define CANON_UTIL_STR_JOIN_H

#include <stdbool.h>

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/ownership.h"
#include "core/memory.h"
#include "core/slice.h"
#include "semantics/option/option.h"
#include "util/str/str.h"

/**
 * @file util/str/str_join.h
 * @brief Safe, explicit and flexible string joining utilities
 *
 * Joins several texts into one C string, with a separator between them:
 * str_join() takes str_t views, such as str_split()'s parts, and cstr_join()
 * an array of C strings (API-003). Both write into the caller's buffer;
 * cstr_alloc_join() allocates one.
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Requires C99 or later
 * - Depends only on Canon-C core, semantic and util modules
 * - No direct standard library string functions used
 * - No platform-specific features
 * - Works on any architecture
 *
 * Thread-safety: Functions are reentrant and thread-safe. No shared state.
 *
 * Contracts:
 * ────────────────────────────────────────────────────────────────────────────
 * - dest must not be NULL — violated → contract abort
 * - dest_size must be > 0 — violated → contract abort
 * - parts array must not be NULL, unless count is 0 — violated → contract abort
 * - no part, nor the separator, may lie in dest — violated → contract abort
 *   (until VERIFY-385 the result was wrong, and could lack its '\0')
 * - NULL element inside cstr_join's parts[] is a data error → returns false/None
 * - NULL separator, or an empty view, is valid → no separator
 * - count == 0 is valid → produces empty string ""
 * - Buffer too small is a data error → returns false/None
 *
 * Joining behavior:
 * ────────────────────────────────────────────────────────────────────────────
 * Pattern: parts[0] + sep + parts[1] + sep + ... + parts[n-1]
 *
 * - Separator appears BETWEEN elements only
 * - Empty strings in parts[] → preserved
 * - Zero count → produces empty string ""
 *
 * Buffer sizing:
 * ────────────────────────────────────────────────────────────────────────────
 * Required size = sum of the parts' lengths + (count-1) * sep's length + 1
 *
 * Usage pattern — one delimiter for another:
 * ────────────────────────────────────────────────────────────────────────────
 *   str_t parts[8];
 *   result_usize_Error r = str_split(str_from_cstr("a,b,c"), ',', parts, 8u);
 *   if (result_usize_Error_is_ok(r)) {
 *       ok = str_join(buf, sizeof buf, parts, result_usize_Error_unwrap(r),
 *                     str_from_cstr("; "));                 // "a; b; c"
 *   }
 *
 * @sa util/str/str.h       — C strings, option_charp, cstr_free
 * @sa util/str/str_split.h — splitting utilities (borrowed views)
 */

/* ────────────────────────────────────────────────────────────────────────────
   Zero-allocation join — caller provides buffer
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Joins an array of views into a C string, in the caller's buffer
 *
 * All-or-nothing — on failure sets dest[0] = '\0' and returns false.
 *
 * @param dest      Writable destination buffer (must not be NULL — contract)
 * @param dest_size Size of dest buffer in bytes (must be > 0 — contract)
 * @param parts     Array of views (must not be NULL unless count is 0, and no
 *                  view may lie in dest — contract)
 * @param count     Number of views in parts (0 → empty string)
 * @param sep       Separator (an empty view → none; not in dest — contract)
 * @return true if join succeeded, false if buffer too small
 */
static inline bool str_join(
    char*                    dest,
    usize                    dest_size,
    borrowed(const str_t*)   parts,
    usize                    count,
    str_t                    sep)
{
    usize i;
    usize pos = 0;

    require_msg(dest      != NULL, "str_join: dest is NULL");
    require_msg(dest_size  > 0u,    "str_join: dest_size is 0");
    require_msg((parts != NULL) || (count == 0u), "str_join: parts is NULL");

    for (i = 0; i < count; ++i) {
        const usize gap  = (i > 0u) ? sep.len : 0u;
        const usize room = dest_size - pos;     /* 1 at least, the '\0' */

        /* Written so that no sum passes usize */
        if ((gap >= room) || (parts[i].len >= (room - gap))) {
            dest[0] = '\0';
            return false;
        }

        if (gap > 0u) {
            require_msg(!cstr_overlap_(dest, dest_size, sep.ptr, gap), "str_join: sep lies in dest");
            mem_copy(dest + pos, sep.ptr, gap);
            pos += gap;
        }
        if (parts[i].len > 0u) {
            require_msg(!cstr_overlap_(dest, dest_size, parts[i].ptr, parts[i].len),
                        "str_join: a part lies in dest");
            mem_copy(dest + pos, parts[i].ptr, parts[i].len);
            pos += parts[i].len;
        }
    }

    dest[pos] = '\0';
    return true;
}

/**
 * @brief Joins array of null-terminated strings into caller-provided buffer
 *
 * All-or-nothing — on failure sets dest[0] = '\0' and returns false.
 *
 * @param dest      Writable destination buffer (must not be NULL — contract)
 * @param dest_size Size of dest buffer in bytes (must be > 0 — contract)
 * @param parts     Array of null-terminated strings (must not be NULL, and no
 *                  string may lie in dest — contract)
 * @param count     Number of strings in parts (0 → empty string)
 * @param sep       Separator string (NULL treated as empty ""; not in dest —
 *                  contract)
 * @return true if join succeeded, false if buffer too small or NULL element
 */
static inline bool cstr_join(
    char*                          dest,
    usize                          dest_size,
    borrowed(const char* const*)   parts,
    usize                          count,
    borrowed(const char*)          sep)
{
    usize i;
    usize pos;
    usize sep_len;

    require_msg(dest      != NULL, "cstr_join: dest is NULL");
    require_msg(dest_size  > 0u,    "cstr_join: dest_size is 0");

    if (count == 0u) {
        dest[0] = '\0';
        return true;
    }

    require_msg(parts != NULL, "cstr_join: parts is NULL");

    const char* sp = (sep == NULL) ? "" : sep;
    sep_len = cstr_len(sp);
    pos = 0;

    require_msg(!cstr_overlap_(dest, dest_size, sp, sep_len + 1u), "cstr_join: sep lies in dest");
    for (i = 0; i < count; ++i) {
        require_msg((parts[i] == NULL)
                    || !cstr_overlap_(dest, dest_size, parts[i], cstr_len(parts[i]) + 1u),
                    "cstr_join: a part lies in dest");
    }

    for (i = 0; i < count; ++i) {
        const usize room = dest_size - pos;                 /* 1 at least, the '\0' */
        const usize gap  = ((i + 1u) < count) ? sep_len : 0u;
        usize part_len;

        if (!parts[i]) {
            dest[0] = '\0';
            return false;
        }

        /* Written so that no sum passes usize, as str_join's: a sum that wrapped
         * on a target of 32 bits let a long part through (VERIFY-385) */
        part_len = cstr_len(parts[i]);
        if ((part_len >= room) || (gap >= (room - part_len))) {
            dest[0] = '\0';
            return false;
        }

        mem_copy(dest + pos, parts[i], part_len);
        pos += part_len;
        mem_copy(dest + pos, sp, gap);
        pos += gap;
    }

    dest[pos] = '\0';
    return true;
}
#ifndef CANON_FREESTANDING   /* no heap in a freestanding build */
/* ────────────────────────────────────────────────────────────────────────────
   Allocating join — heap allocated result
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Allocates and joins null-terminated strings — caller owns the result
 *
 * Caller MUST free the result with cstr_free().
 *
 * @param parts Array of null-terminated strings (must not be NULL — contract)
 * @param count Number of strings to join (0 → allocated empty string)
 * @param sep   Separator string (NULL treated as empty "")
 * @return Some(heap-allocated joined string) on success
 *         None on NULL element in parts, allocation failure, or a length
 *         beyond usize
 */
static inline option_charp cstr_alloc_join(
    borrowed(const char* const*)  parts,
    usize                         count,
    borrowed(const char*)         sep)
{
    usize i;
    usize total_len;
    usize sep_len;
    char* buffer;

    if (count == 0u) { return cstr_alloc_copy(""); }

    require_msg(parts != NULL, "cstr_alloc_join: parts is NULL");

    const char* sp = (sep == NULL) ? "" : sep;
    sep_len = cstr_len(sp);

    total_len = 1; /* null terminator */
    for (i = 0; i < count; ++i) {
        const usize gap = ((i + 1u) < count) ? sep_len : 0u;
        if (!parts[i]) { return option_charp_none(); }
        if (!checked_add(total_len, cstr_len(parts[i]), &total_len) ||
            !checked_add(total_len, gap, &total_len)) { return option_charp_none(); }
    }

    buffer = (char*)mem_alloc(total_len);
    if (!buffer) { return option_charp_none(); }

    if (cstr_join(buffer, total_len, parts, count, sp)) {
        return option_charp_some(buffer);
    }

    mem_free(buffer);
    return option_charp_none();
}
#endif /* CANON_FREESTANDING */

#endif /* CANON_UTIL_STR_JOIN_H */
