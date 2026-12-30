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
 * @file hashmap_fmt.h
 * @brief Optional formatting extension: serialize a hashmap to a StringBuf
 *
 * Provides hashmap_to_stringbuf() — a diagnostic helper that writes a
 * human-readable representation of the hashmap into a caller-provided
 * StringBuf. Intended for debugging and logging, not serialization.
 *
 * This is an OPTIONAL extension. It is NOT included by hashmap.h by default.
 * Include it explicitly only when you need formatted output.
 *
 * Dependency:
 * ────────────────────────────────────────────────────────────────────────────
 * Requires data/stringbuf.h. hashmap_fmt.h sits at the data/ layer boundary
 * and may include other data/ headers. It must not include algo/ or util/.
 *
 * Required user definitions:
 * ────────────────────────────────────────────────────────────────────────────
 * Before including this file, define:
 *
 *   HASHMAP_FMT_KEY_FN  — formats a key into a StringBuf
 *     Signature: bool fn(StringBuf* sb, const HASHMAP_KEY_TYPE* key)
 *     Returns true on success, false if the buffer is full.
 *
 *   HASHMAP_FMT_VAL_FN  — formats a value into a StringBuf
 *     Signature: bool fn(StringBuf* sb, const HASHMAP_VAL_TYPE* val)
 *     Returns true on success, false if the buffer is full.
 *
 * Both functions must be defined BEFORE including this header.
 *
 * Usage example:
 * ────────────────────────────────────────────────────────────────────────────
 * ```c
 * #include "data/stringbuf.h"
 *
 * static bool fmt_u64_key(StringBuf* sb, const u64* k) {
 *     char tmp[24];
 *     snprintf(tmp, sizeof(tmp), "%llu", (unsigned long long)*k);
 *     return stringbuf_append(sb, tmp);
 * }
 *
 * static bool fmt_int_val(StringBuf* sb, const int* v) {
 *     char tmp[16];
 *     snprintf(tmp, sizeof(tmp), "%d", *v);
 *     return stringbuf_append(sb, tmp);
 * }
 *
 * #define HASHMAP_KEY_TYPE  u64
 * #define HASHMAP_VAL_TYPE  int
 * #define HASHMAP_HASH_FN   hash_u64
 * #define HASHMAP_EQ_FN     eq_u64
 * #define HASHMAP_FMT_KEY_FN fmt_u64_key
 * #define HASHMAP_FMT_VAL_FN fmt_int_val
 * #include "data/hashmap/hashmap.h"
 * #include "data/hashmap/hashmap_fmt.h"
 *
 * // Later:
 * char strbuf_mem[4096];
 * StringBuf sb;
 * stringbuf_init_buffer(&sb, strbuf_mem, sizeof(strbuf_mem));
 * if (hashmap_to_stringbuf(&sb, &my_map)) { printf("%s\n", stringbuf_str(&sb)); }
 * ```
 *
 * Output format:
 * ────────────────────────────────────────────────────────────────────────────
 * hashmap { len=3, cap=8, load=0.375 } {
 *   [key0] => value0
 *   [key1] => value1
 *   [key2] => value2
 * }
 *
 * @sa hashmap.h        — main entry point, must be included before this
 * @sa data/stringbuf.h — required dependency
 */

/* Re-includable, one to_stringbuf per map configuration, like hashmap.h and
   hashmap_range.h: a guard around the whole file dropped every map's but the
   first's without a word (VERIFY-385). */

#if defined(CANON_FREESTANDING) && !defined(__FRAMAC__)
    #error "hashmap_fmt.h: it formats with stringbuf_append_fmt(), which a build without a C library does not have"
#endif

#include "hashmap_mangle.h"
#include "data/stringbuf.h"
#include "core/primitives/contract.h"
#include "core/ownership.h"

/* ============================================================================
 * Required user-defined formatter functions
 * ========================================================================= */
#ifndef HASHMAP_FMT_KEY_FN
    #error "hashmap_fmt.h: define HASHMAP_FMT_KEY_FN (bool fn(StringBuf*, const K*)) before including"
#endif
#ifndef HASHMAP_FMT_VAL_FN
    #error "hashmap_fmt.h: define HASHMAP_FMT_VAL_FN (bool fn(StringBuf*, const V*)) before including"
#endif

/* The header line's len and cap are usize, printed without C99's %zu
 * (VERIFY-091), as semantics/diag.h prints a frame's index and line: %lu
 * with a cast to unsigned long where size_t has 32 bits or fewer, %llu
 * with a cast to unsigned long long where it is wider. */
#ifndef HASHMAP_USIZE_FMT_   /* once a file */
#if defined(SIZE_MAX) && (SIZE_MAX > 0xFFFFFFFF)
typedef unsigned long long hashmap_usize_fmt_;
#define HASHMAP_USIZE_FMT_ "llu"
#else
typedef unsigned long hashmap_usize_fmt_;
#define HASHMAP_USIZE_FMT_ "lu"
#endif
#endif

/* ============================================================================
 * HASHMAP_FN(to_stringbuf) — serialize hashmap to StringBuf
 * ========================================================================= */

/**
 * @brief Writes a human-readable representation of the hashmap into sb
 *
 * Iterates all occupied slots and formats each key–value pair using
 * the caller-supplied HASHMAP_FMT_KEY_FN and HASHMAP_FMT_VAL_FN functions.
 *
 * Output is appended to sb's current contents. If the StringBuf fills up
 * before all entries are written, the function returns false and sb contains
 * a partial result — no entries are lost from the map itself.
 *
 * @param sb   Pointer to an initialized StringBuf (must not be NULL)
 * @param map  Pointer to initialized hashmap (must not be NULL)
 * @return     true if all output fit into sb, false if sb was too small
 *
 * Performance:
 * - Time:  O(capacity) — iterates all slots regardless of occupancy
 * - Space: O(1) — no allocation
 */
static inline bool HASHMAP_FN(to_stringbuf)(
    borrowed(StringBuf*)         sb,
    const HASHMAP_TYPE_NAME*     map
) {
    require_msg(sb != NULL,  "hashmap_to_stringbuf: sb cannot be NULL");
    require_msg(map != NULL, "hashmap_to_stringbuf: map cannot be NULL");

    /* The first line: the length, the capacity and the load factor */
    f64 load = (map->capacity > 0)
        ? (f64)map->len / (f64)map->capacity
        : 0.0;

    if (!stringbuf_append_fmt(sb,
            "hashmap { len=%" HASHMAP_USIZE_FMT_ ", cap=%" HASHMAP_USIZE_FMT_
            ", load=%.3f } {\n",
            (hashmap_usize_fmt_)map->len, (hashmap_usize_fmt_)map->capacity,
            load)) {
        return false;
    }

    /* Entries */
    usize iter = 0;
    const HASHMAP_KEY_TYPE* k;
    const HASHMAP_VAL_TYPE* v;

    while (HASHMAP_FN(iter_next)(map, &iter, &k, &v)) {
        if (!stringbuf_append(sb, "  ["))   { return false; }
        if (!HASHMAP_FMT_KEY_FN(sb, k))     { return false; }
        if (!stringbuf_append(sb, "] => ")) { return false; }
        if (!HASHMAP_FMT_VAL_FN(sb, v))     { return false; }
        if (!stringbuf_append(sb, "\n"))    { return false; }
    }

    if (!stringbuf_append(sb, "}\n")) { return false; }

    return true;
}

/* (no include guard: see the top of the file) */
