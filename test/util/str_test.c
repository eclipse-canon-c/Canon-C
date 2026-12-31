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
 * @file str_test.c
 * @brief Unit tests (and optional fuzz harness) for util/str/str.h
 *
 * Build modes
 * ───────────────────────────────────────────────────────────────────────────
 *   Unit test  (default)  : int main(void) runs all TEST() groups
 *   Fuzz twin  (CANON_FUZZING defined by CMake):
 *              LLVMFuzzerTestOneInput feeds arbitrary strings to
 *              cstr_len, cstr_compare, cstr_alloc_copy, cstr_alloc_concat,
 *              cstr_alloc_sub, cstr_copy_into, cstr_starts_with,
 *              cstr_ends_with, verifying invariants on every input.
 *
 * Coverage
 * ───────────────────────────────────────────────────────────────────────────
 *   cstr_len          — empty, short, long, NULL
 *   cstr_compare      — equal, less, greater, prefix, empty
 *   cstr_ncompare     — bounded comparison, n==0, partial match
 *   cstr_alloc_copy   — copy + verify, NULL → None, free
 *   cstr_alloc_concat — two strings, empty+nonempty, free
 *   cstr_alloc_sub    — middle, start, clamped, out-of-range, free
 *   the three above   — None where malloc fails
 *   cstr_free         — NULL is no-op
 *   cstr_copy_into    — fits, overflow, exact fit, dest_size==0
 *   cstr_concat_into  — fits, overflow, exact fit
 *   cstr_equal       — equal, not equal, NULL+NULL, NULL+non-NULL
 *   cstr_starts_with — match, no match, empty prefix, full string
 *   cstr_ends_with   — match, no match, longer suffix, exact
 *
 * Contract note
 * ───────────────────────────────────────────────────────────────────────────
 *   NULL input to cstr_compare, cstr_ncompare, cstr_alloc_concat,
 *   cstr_alloc_sub, cstr_copy_into, cstr_concat_into, cstr_starts_with,
 *   cstr_ends_with is a contract violation (require_msg → abort):
 *   contracts_fire. cstr_len(NULL) → 0 and cstr_equal(NULL, NULL) → true
 *   are intentional by design.
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   Loop variables are declared before the loop body (C99).
 */

#define CANON_CONTRACT_IMPL
#include <stdbool.h>
#include <stdlib.h>

/* The library's malloc fails when a test says so: what a function does without
 * memory is part of what it says (VERIFY-372). */
static bool g_no_memory = false;
static void* malloc_or_not(size_t size) { return g_no_memory ? NULL : malloc(size); }
#define malloc(size) malloc_or_not(size)
#include "util/str/str.h"
#undef malloc
#include <stdio.h>
#include <string.h>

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

/* =========================================================================
 * cstr_len
 * ====================================================================== */

TEST(len_null) {
    EXPECT(cstr_len(NULL) == 0);
}

TEST(len_empty) {
    EXPECT(cstr_len("") == 0);
}

TEST(len_short) {
    EXPECT(cstr_len("abc") == 3);
    EXPECT(cstr_len("x") == 1);
}

TEST(len_long) {
    EXPECT(cstr_len("Hello, Canon-C!") == 15);
}

/* =========================================================================
 * cstr_compare
 * ====================================================================== */

TEST(compare_equal) {
    EXPECT(cstr_compare("abc", "abc") == 0);
    EXPECT(cstr_compare("", "") == 0);
    EXPECT(cstr_compare("x", "x") == 0);
}

TEST(compare_less) {
    EXPECT(cstr_compare("abc", "abd") < 0);
    EXPECT(cstr_compare("abc", "abcd") < 0);
    EXPECT(cstr_compare("", "a") < 0);
}

TEST(compare_greater) {
    EXPECT(cstr_compare("abd", "abc") > 0);
    EXPECT(cstr_compare("abcd", "abc") > 0);
    EXPECT(cstr_compare("a", "") > 0);
}

TEST(compare_case_sensitive) {
    /* 'A' (65) < 'a' (97) in ASCII */
    EXPECT(cstr_compare("A", "a") < 0);
    EXPECT(cstr_compare("a", "A") > 0);
}

/* =========================================================================
 * cstr_ncompare
 * ====================================================================== */

TEST(ncompare_zero_n) {
    /* n == 0 → always 0, no characters compared */
    EXPECT(cstr_ncompare("abc", "xyz", 0) == 0);
    EXPECT(cstr_ncompare("", "", 0) == 0);
}

TEST(ncompare_partial) {
    /* First 3 chars of "abcdef" and "abcxyz" are equal */
    EXPECT(cstr_ncompare("abcdef", "abcxyz", 3) == 0);
    EXPECT(cstr_ncompare("abcdef", "abcxyz", 4) < 0);
}

TEST(ncompare_full) {
    EXPECT(cstr_ncompare("abc", "abc", 3) == 0);
    EXPECT(cstr_ncompare("abc", "abc", 100) == 0);
}

TEST(ncompare_one) {
    EXPECT(cstr_ncompare("a", "b", 1) < 0);
    EXPECT(cstr_ncompare("b", "a", 1) > 0);
    EXPECT(cstr_ncompare("x", "x", 1) == 0);
}

/* =========================================================================
 * cstr_alloc_copy
 * ====================================================================== */

TEST(alloc_copy_valid) {
    option_charp r = cstr_alloc_copy("hello");
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_equal(s, "hello"));
    EXPECT(cstr_len(s) == 5);
    cstr_free(s);
}

TEST(alloc_no_memory) {
    g_no_memory = true;
    EXPECT(option_charp_is_none(cstr_alloc_copy("hello")));
    EXPECT(option_charp_is_none(cstr_alloc_concat("a", "b")));
    EXPECT(option_charp_is_none(cstr_alloc_sub("hello", 1u, 2u)));
    g_no_memory = false;
}

TEST(alloc_copy_empty) {
    option_charp r = cstr_alloc_copy("");
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_len(s) == 0);
    EXPECT(s[0] == '\0');
    cstr_free(s);
}

TEST(alloc_copy_null) {
    option_charp r = cstr_alloc_copy(NULL);
    EXPECT(option_charp_is_none(r));
}

TEST(alloc_copy_independence) {
    /* Modifying copy must not affect original */
    const char* original = "test";
    option_charp r = cstr_alloc_copy(original);
    EXPECT(option_charp_is_some(r));
    char* copy = option_charp_unwrap(r);
    copy[0] = 'X';
    EXPECT(original[0] == 't');
    cstr_free(copy);
}

/* =========================================================================
 * cstr_alloc_concat
 * ====================================================================== */

TEST(alloc_concat_basic) {
    option_charp r = cstr_alloc_concat("hello", " world");
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_equal(s, "hello world"));
    cstr_free(s);
}

TEST(alloc_concat_empty_left) {
    option_charp r = cstr_alloc_concat("", "world");
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_equal(s, "world"));
    cstr_free(s);
}

TEST(alloc_concat_empty_right) {
    option_charp r = cstr_alloc_concat("hello", "");
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_equal(s, "hello"));
    cstr_free(s);
}

TEST(alloc_concat_both_empty) {
    option_charp r = cstr_alloc_concat("", "");
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_len(s) == 0);
    cstr_free(s);
}

/* =========================================================================
 * cstr_alloc_sub
 * ====================================================================== */

TEST(alloc_sub_middle) {
    option_charp r = cstr_alloc_sub("hello world", 6, 5);
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_equal(s, "world"));
    cstr_free(s);
}

TEST(alloc_sub_start) {
    option_charp r = cstr_alloc_sub("hello", 0, 3);
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_equal(s, "hel"));
    cstr_free(s);
}

TEST(alloc_sub_clamped) {
    /* Request more than available — clamped to remaining */
    option_charp r = cstr_alloc_sub("hello", 3, 100);
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_equal(s, "lo"));
    cstr_free(s);
}

TEST(alloc_sub_out_of_range) {
    /* start >= length → None; a string returned all the same is freed */
    option_charp r = cstr_alloc_sub("hello", 5, 1);
    EXPECT(option_charp_is_none(r));
    if (option_charp_is_some(r)) { cstr_free(option_charp_unwrap(r)); }

    r = cstr_alloc_sub("hello", 99, 1);
    EXPECT(option_charp_is_none(r));
    if (option_charp_is_some(r)) { cstr_free(option_charp_unwrap(r)); }
}

TEST(alloc_sub_full) {
    option_charp r = cstr_alloc_sub("hello", 0, 5);
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_equal(s, "hello"));
    cstr_free(s);
}

TEST(alloc_sub_single_char) {
    option_charp r = cstr_alloc_sub("abcde", 2, 1);
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_equal(s, "c"));
    cstr_free(s);
}

TEST(alloc_sub_longest) {
    /* start + len passes usize — clamped to remaining too (VERIFY-328) */
    option_charp r = cstr_alloc_sub("hello", 1, CANON_USIZE_MAX);
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_equal(s, "ello"));
    cstr_free(s);
}

/* =========================================================================
 * cstr_free — NULL is no-op
 * ====================================================================== */

TEST(free_null) {
    cstr_free(NULL);
    EXPECT(true); /* didn't crash */
}

/* =========================================================================
 * cstr_copy_into
 * ====================================================================== */

TEST(copy_into_fits) {
    char buf[16] = {0};
    EXPECT(cstr_copy_into(buf, sizeof(buf), "hello") == true);
    EXPECT(cstr_equal(buf, "hello"));
}

TEST(copy_into_overflow) {
    char buf[4] = {0};
    EXPECT(cstr_copy_into(buf, sizeof(buf), "hello") == false);
}

TEST(copy_into_exact) {
    char buf[6] = {0}; /* "hello" + '\0' = 6 */
    EXPECT(cstr_copy_into(buf, sizeof(buf), "hello") == true);
    EXPECT(cstr_equal(buf, "hello"));
}

TEST(copy_into_empty_src) {
    char buf[4] = {0};
    EXPECT(cstr_copy_into(buf, sizeof(buf), "") == true);
    EXPECT(cstr_equal(buf, ""));
}

TEST(copy_into_zero_size) {
    char buf[4] = {0};
    EXPECT(cstr_copy_into(buf, 0, "hello") == false);
}

/* =========================================================================
 * cstr_concat_into
 * ====================================================================== */

TEST(concat_into_fits) {
    char buf[32] = {0};
    EXPECT(cstr_concat_into(buf, sizeof(buf), "hello", " world") == true);
    EXPECT(cstr_equal(buf, "hello world"));
}

TEST(concat_into_overflow) {
    char buf[8] = {0};
    EXPECT(cstr_concat_into(buf, sizeof(buf), "hello", " world") == false);
}

TEST(concat_into_exact) {
    char buf[12] = {0}; /* "hello world" + '\0' = 12 */
    EXPECT(cstr_concat_into(buf, sizeof(buf), "hello ", "world") == true);
    EXPECT(cstr_equal(buf, "hello world"));
}

TEST(concat_into_empty) {
    char buf[16] = {0};
    EXPECT(cstr_concat_into(buf, sizeof(buf), "", "") == true);
    EXPECT(cstr_equal(buf, ""));
}

TEST(concat_into_zero_size) {
    char buf[4] = {0};
    EXPECT(cstr_concat_into(buf, 0, "a", "b") == false);
}

/* =========================================================================
 * cstr_equal
 * ====================================================================== */

TEST(equals_same) {
    EXPECT(cstr_equal("abc", "abc") == true);
    EXPECT(cstr_equal("", "") == true);
}

TEST(equals_different) {
    EXPECT(cstr_equal("abc", "abd") == false);
    EXPECT(cstr_equal("abc", "ab") == false);
    EXPECT(cstr_equal("", "a") == false);
}

TEST(equals_null_null) {
    EXPECT(cstr_equal(NULL, NULL) == true);
}

TEST(equals_null_nonnull) {
    EXPECT(cstr_equal(NULL, "abc") == false);
    EXPECT(cstr_equal("abc", NULL) == false);
}

TEST(equals_same_pointer) {
    const char* s = "test";
    EXPECT(cstr_equal(s, s) == true);
}

/* =========================================================================
 * cstr_starts_with
 * ====================================================================== */

TEST(starts_with_match) {
    EXPECT(cstr_starts_with("hello world", "hello") == true);
    EXPECT(cstr_starts_with("abc", "a") == true);
}

TEST(starts_with_no_match) {
    EXPECT(cstr_starts_with("hello world", "world") == false);
    EXPECT(cstr_starts_with("abc", "x") == false);
}

TEST(starts_with_empty_prefix) {
    EXPECT(cstr_starts_with("hello", "") == true);
    EXPECT(cstr_starts_with("", "") == true);
}

TEST(starts_with_full_string) {
    EXPECT(cstr_starts_with("hello", "hello") == true);
}

TEST(starts_with_longer_prefix) {
    EXPECT(cstr_starts_with("hi", "hello") == false);
}

/* =========================================================================
 * cstr_ends_with
 * ====================================================================== */

TEST(ends_with_match) {
    EXPECT(cstr_ends_with("hello world", "world") == true);
    EXPECT(cstr_ends_with("abc", "c") == true);
}

TEST(ends_with_no_match) {
    EXPECT(cstr_ends_with("hello world", "hello") == false);
    EXPECT(cstr_ends_with("abc", "x") == false);
}

TEST(ends_with_full_string) {
    EXPECT(cstr_ends_with("hello", "hello") == true);
}

TEST(ends_with_longer_suffix) {
    EXPECT(cstr_ends_with("hi", "hello") == false);
}

TEST(ends_with_empty_suffix) {
    EXPECT(cstr_ends_with("hello", "") == true);
}

/* =========================================================================
 * cstr_concat_into: where dest, a and b lie (VERIFY-385)
 * ====================================================================== */

/* a may be dest, as with strcat, and stays as it was where there is no room.
 * Until VERIFY-385 its own '\0' was copied over, and the end was lost. */
TEST(concat_into_appends) {
    char buf[10] = "abc";
    EXPECT(cstr_concat_into(buf, sizeof(buf), buf, "def"));
    EXPECT(cstr_equal(buf, "abcdef"));
    EXPECT(cstr_concat_into(buf, sizeof(buf), buf, ""));
    EXPECT(cstr_equal(buf, "abcdef"));
    EXPECT(!cstr_concat_into(buf, sizeof(buf), buf, "ghij"));   /* 11 bytes */
    EXPECT(cstr_equal(buf, "abcdef"));
    EXPECT(cstr_concat_into(buf, sizeof(buf), buf, "ghi"));     /* 10 */
    EXPECT(cstr_equal(buf, "abcdefghi"));
    EXPECT(!cstr_concat_into(buf, 4, "wxyz", ""));              /* a alone has no room */
    EXPECT(cstr_equal(buf, "abcdefghi"));
}

/* Any other overlap with the bytes written is refused by name. */
TEST(concat_into_overlap_refused) {
    static char buf[32];
    memcpy(buf, "abcdef", 7);
    EXPECT_FIRES((void)cstr_concat_into(buf, sizeof(buf), "x", buf),
                 "cstr_concat_into: b overlaps the result");
    EXPECT_FIRES((void)cstr_concat_into(buf, sizeof(buf), buf, &buf[3]),
                 "cstr_concat_into: b overlaps the result");
    EXPECT_FIRES((void)cstr_concat_into(buf, sizeof(buf), &buf[1], "xyz"),
                 "cstr_concat_into: a overlaps the result");
    EXPECT(cstr_equal(buf, "abcdef"));                          /* nothing written */
    /* in the same buffer, past what is written: no overlap */
    EXPECT(cstr_concat_into(&buf[16], 16, buf, &buf[3]));
    EXPECT(cstr_equal(&buf[16], "abcdefdef"));
    EXPECT(cstr_concat_into(buf, 16, &buf[16], &buf[22]));
    EXPECT(cstr_equal(buf, "abcdefdefdef"));
}

/* =========================================================================
 * Buffers of every size, and what lies behind them (VERIFY-403)
 * ====================================================================== */

/* '#', which each byte held, still in all the size bytes at a but the first used. */
static bool rest_untouched(const char* a, usize size, usize used) {
    usize i;
    for (i = used; i < size; i++) {
        if (a[i] != '#') { return false; }
    }
    return true;
}

TEST(copy_into_each_size) {
    static char text[] = "abcdef";
    usize len;
    usize size;
    for (len = 0; len <= 6u; len++) {
        const char* const src = &text[6u - len];                /* its last len characters */
        for (size = 0; size <= 8u; size++) {
            const bool fits = len < size;
            char buf[10];
            memset(buf, '#', sizeof(buf));
            EXPECT(cstr_copy_into(buf, size, src) == fits);
            EXPECT(!fits || (strncmp(buf, src, sizeof(buf)) == 0));
            EXPECT(rest_untouched(buf, sizeof(buf), fits ? (len + 1u) : 0u));
        }
    }
}

TEST(concat_into_each_size) {
    static const char* const heads[4] = { "", "a", "ab", "abc" };
    static const char* const tails[4] = { "", "d", "de", "def" };
    usize len;
    usize size;
    for (len = 0; len < 16u; len++) {
        const char* const head = heads[len % 4u];
        const char* const tail = tails[len / 4u];
        const usize one = len % 4u;
        const usize all = one + (len / 4u);
        for (size = 0; size <= 8u; size++) {
            const bool fits = all < size;
            char buf[10];
            memset(buf, '#', sizeof(buf));
            EXPECT(cstr_concat_into(buf, size, head, tail) == fits);
            EXPECT(!fits || ((strncmp(buf, head, one) == 0) &&
                             (strncmp(&buf[one], tail, sizeof(buf) - one) == 0)));
            EXPECT(rest_untouched(buf, sizeof(buf), fits ? (all + 1u) : 0u));
        }
    }
}

/* One of the two texts, "p", at each place of a buffer whose bytes 8 to 11 the
 * result takes: refused where the text or its '\0' is one of them, or it is the
 * first text at dest, as with strcat; anywhere else joined. */
TEST(concat_into_anywhere) {
    static char area[24];
    static usize at;
    static bool apart;
    for (at = 0; at <= 22u; at++) {
        apart = (at < 7u) || (at > 11u);
        memset(area, '#', sizeof(area));
        area[at] = 'p';
        area[at + 1u] = '\0';
        if (apart || (at == 8u)) {
            EXPECT(cstr_concat_into(&area[8], 8, &area[at], "qr"));
            EXPECT(memcmp(&area[8], "pqr", 4) == 0);
        } else {
            EXPECT_FIRES((void)cstr_concat_into(&area[8], 8, &area[at], "qr"),
                         "cstr_concat_into: a overlaps the result");
        }
        memset(area, '#', sizeof(area));
        area[at] = 'p';
        area[at + 1u] = '\0';
        if (apart) {
            EXPECT(cstr_concat_into(&area[8], 8, "qr", &area[at]));
            EXPECT(memcmp(&area[8], "qrp", 4) == 0);
        } else {
            EXPECT_FIRES((void)cstr_concat_into(&area[8], 8, "qr", &area[at]),
                         "cstr_concat_into: b overlaps the result");
        }
    }
}

/* What stands before s is no part of it. */
TEST(ends_with_no_more_than_it_has) {
    const char* const text = "xyz";
    EXPECT(cstr_ends_with(text, "xyz"));
    EXPECT(cstr_ends_with(&text[1], "yz"));
    EXPECT(!cstr_ends_with(&text[1], "xyz"));
}

/* =========================================================================
 * Entry points
 * ====================================================================== */

#ifdef CANON_FUZZING

int LLVMFuzzerTestOneInput(const unsigned char *data, size_t size) {
    char buf_a[128];
    char buf_b[128];
    char dest[256];
    usize len_a, len_b, half;

    if (size < 2) return 0;

    /* Split input into two null-terminated strings */
    half = size / 2;
    len_a = half < 127 ? half : 127;
    len_b = (size - half) < 127 ? (size - half) : 127;

    memcpy(buf_a, data, len_a);
    buf_a[len_a] = '\0';
    memcpy(buf_b, data + half, len_b);
    buf_b[len_b] = '\0';

    /* cstr_len invariant: result <= actual strlen */
    {
        usize la = cstr_len(buf_a);
        if (la != strlen(buf_a)) __builtin_trap();
    }

    /* cstr_compare: reflexive */
    if (cstr_compare(buf_a, buf_a) != 0) __builtin_trap();

    /* cstr_ncompare: n==0 always 0 */
    if (cstr_ncompare(buf_a, buf_b, 0) != 0) __builtin_trap();

    /* cstr_equal: reflexive */
    if (!cstr_equal(buf_a, buf_a)) __builtin_trap();

    /* cstr_alloc_copy: copy equals original */
    {
        option_charp r = cstr_alloc_copy(buf_a);
        if (option_charp_is_some(r)) {
            char* copy = option_charp_unwrap(r);
            if (!cstr_equal(copy, buf_a)) __builtin_trap();
            cstr_free(copy);
        }
    }

    /* cstr_alloc_concat: length is sum */
    {
        option_charp r = cstr_alloc_concat(buf_a, buf_b);
        if (option_charp_is_some(r)) {
            char* cat = option_charp_unwrap(r);
            if (cstr_len(cat) != cstr_len(buf_a) + cstr_len(buf_b)) __builtin_trap();
            cstr_free(cat);
        }
    }

    /* cstr_copy_into: if it fits, result equals source */
    if (cstr_copy_into(dest, sizeof(dest), buf_a)) {
        if (!cstr_equal(dest, buf_a)) __builtin_trap();
    }

    /* cstr_starts_with + cstr_ends_with: string starts/ends with itself */
    if (!cstr_starts_with(buf_a, buf_a)) __builtin_trap();
    if (!cstr_ends_with(buf_a, buf_a)) __builtin_trap();

    return 0;
}

#else

/* A NULL for each text that must be there, by its message. */
TEST(contracts_fire) {
    static char out[8];
    #define NO_TEXT FIRES_NULL(char*)
    EXPECT_FIRES((void)cstr_compare(NO_TEXT, "b"),          "cstr_compare: a is NULL");
    EXPECT_FIRES((void)cstr_compare("a", NO_TEXT),          "cstr_compare: b is NULL");
    EXPECT_FIRES((void)cstr_ncompare(NO_TEXT, "b", 1u),     "cstr_ncompare: a is NULL");
    EXPECT_FIRES((void)cstr_ncompare("a", NO_TEXT, 1u),     "cstr_ncompare: b is NULL");
    EXPECT_FIRES((void)cstr_alloc_concat(NO_TEXT, "b"),     "cstr_alloc_concat: a is NULL");
    EXPECT_FIRES((void)cstr_alloc_concat("a", NO_TEXT),     "cstr_alloc_concat: b is NULL");
    EXPECT_FIRES((void)cstr_alloc_sub(NO_TEXT, 0u, 1u),     "cstr_alloc_sub: s is NULL");
    EXPECT_FIRES((void)cstr_copy_into(NO_TEXT, 8u, "a"),    "cstr_copy_into: dest is NULL");
    EXPECT_FIRES((void)cstr_copy_into(out, sizeof(out), NO_TEXT), "cstr_copy_into: src is NULL");
    EXPECT_FIRES((void)cstr_concat_into(NO_TEXT, 8u, "a", "b"), "cstr_concat_into: dest is NULL");
    EXPECT_FIRES((void)cstr_concat_into(out, sizeof(out), NO_TEXT, "b"), "cstr_concat_into: a is NULL");
    EXPECT_FIRES((void)cstr_concat_into(out, sizeof(out), "a", NO_TEXT), "cstr_concat_into: b is NULL");
    EXPECT_FIRES((void)cstr_starts_with(NO_TEXT, "a"),      "cstr_starts_with: s is NULL");
    EXPECT_FIRES((void)cstr_starts_with("a", NO_TEXT),      "cstr_starts_with: prefix is NULL");
    EXPECT_FIRES((void)cstr_ends_with(NO_TEXT, "a"),        "cstr_ends_with: s is NULL");
    EXPECT_FIRES((void)cstr_ends_with("a", NO_TEXT),        "cstr_ends_with: suffix is NULL");
    #undef NO_TEXT
}

int main(void) {
    /* cstr_len */
    RUN(len_null);
    RUN(len_empty);
    RUN(len_short);
    RUN(len_long);

    /* cstr_compare */
    RUN(compare_equal);
    RUN(compare_less);
    RUN(compare_greater);
    RUN(compare_case_sensitive);

    /* cstr_ncompare */
    RUN(ncompare_zero_n);
    RUN(ncompare_partial);
    RUN(ncompare_full);
    RUN(ncompare_one);

    /* cstr_alloc_copy */
    RUN(alloc_copy_valid);
    RUN(alloc_copy_empty);
    RUN(alloc_copy_null);
    RUN(alloc_copy_independence);

    /* cstr_alloc_concat */
    RUN(alloc_concat_basic);
    RUN(alloc_concat_empty_left);
    RUN(alloc_concat_empty_right);
    RUN(alloc_concat_both_empty);

    /* cstr_alloc_sub */
    RUN(alloc_sub_middle);
    RUN(alloc_sub_start);
    RUN(alloc_sub_clamped);
    RUN(alloc_sub_out_of_range);
    RUN(alloc_sub_full);
    RUN(alloc_sub_single_char);
    RUN(alloc_sub_longest);

    /* cstr_free */
    RUN(free_null);

    /* cstr_copy_into */
    RUN(copy_into_fits);
    RUN(copy_into_overflow);
    RUN(copy_into_exact);
    RUN(copy_into_empty_src);
    RUN(copy_into_zero_size);

    /* cstr_concat_into */
    RUN(concat_into_fits);
    RUN(concat_into_overflow);
    RUN(concat_into_exact);
    RUN(concat_into_empty);
    RUN(concat_into_zero_size);
    RUN(concat_into_appends);
    RUN(concat_into_overlap_refused);
    RUN(copy_into_each_size);
    RUN(concat_into_each_size);
    RUN(concat_into_anywhere);
    RUN(ends_with_no_more_than_it_has);

    /* no memory */
    RUN(alloc_no_memory);

    /* cstr_equal */
    RUN(equals_same);
    RUN(equals_different);
    RUN(equals_null_null);
    RUN(equals_null_nonnull);
    RUN(equals_same_pointer);

    /* cstr_starts_with */
    RUN(starts_with_match);
    RUN(starts_with_no_match);
    RUN(starts_with_empty_prefix);
    RUN(starts_with_full_string);
    RUN(starts_with_longer_prefix);

    /* cstr_ends_with */
    RUN(ends_with_match);
    RUN(ends_with_no_match);
    RUN(ends_with_full_string);
    RUN(ends_with_longer_suffix);
    RUN(ends_with_empty_suffix);
    RUN(contracts_fire);

    printf("\nstr_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}

#endif /* CANON_FUZZING */
