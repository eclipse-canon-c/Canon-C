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
 * @file str_view_test.c
 * @brief Unit tests (and optional fuzz harness) for util/str/str_view.h
 *
 * Build modes
 * ───────────────────────────────────────────────────────────────────────────
 *   Unit test  (default)  : int main(void) runs all TEST() groups
 *   Fuzz twin  (CANON_FUZZING defined by CMake):
 *              LLVMFuzzerTestOneInput makes a view of arbitrary bytes and
 *              checks what each function gives for it.
 *
 * Coverage
 * ───────────────────────────────────────────────────────────────────────────
 *   str_compare         — equal, less, greater, one the start of the other,
 *                         empty views, bytes above 127, a zero byte
 *   str_find_char       — found (first, middle, last), not found, empty,
 *                         a zero byte
 *   str_trim_whitespace — both ends, one end, inside kept, nothing to trim,
 *                         whitespace only, empty; a view into the original
 *   str_to_cstr         — fits, exact, too small (dest unchanged), empty,
 *                         size 0
 *   str_t               — its size
 *
 * str_t's other functions are core/slice.h's: test/core/slice_test.c.
 *
 * Contract note
 * ───────────────────────────────────────────────────────────────────────────
 *   str_to_cstr with NULL dest is a contract violation (require_msg →
 *   abort): contracts_fire.
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   Loop variables declared before loop body (C99). All char buffers
 *   zero-initialized to satisfy static analysis.
 */

#define CANON_CONTRACT_IMPL
#include "util/str/str_view.h"
#include <stdio.h>
#include <stdlib.h>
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
 * Helper: a view of a literal
 * ====================================================================== */

#define S(literal) str_from_cstr(literal)

/* =========================================================================
 * str_compare
 * ====================================================================== */

TEST(compare_equal) {
    EXPECT(str_compare(S("abc"), S("abc")) == 0);
}

TEST(compare_less) {
    EXPECT(str_compare(S("abc"), S("abd")) < 0);
}

TEST(compare_greater) {
    EXPECT(str_compare(S("abd"), S("abc")) > 0);
}

TEST(compare_start_of_the_other) {
    EXPECT(str_compare(S("abc"), S("abcd")) < 0);
    EXPECT(str_compare(S("abcd"), S("abc")) > 0);
}

TEST(compare_empty) {
    EXPECT(str_compare(S(""), S("")) == 0);
    EXPECT(str_compare(str_empty(), S("")) == 0);
    EXPECT(str_compare(str_empty(), S("a")) < 0);
    EXPECT(str_compare(S("a"), str_empty()) > 0);
}

/* By unsigned bytes, and past a zero byte */
TEST(compare_bytes) {
    static const char low[3]  = { 'a', '\0', 'b' };
    static const char high[3] = { 'a', '\0', 'c' };
    EXPECT(str_compare(S("\x80"), S("a")) > 0);
    EXPECT(str_compare(str_from(low, 3), str_from(high, 3)) < 0);
}

/* =========================================================================
 * str_find_char
 * ====================================================================== */

static bool found_at(option_usize o, usize at) {
    return option_usize_is_some(o) && (option_usize_unwrap(o) == at);
}

TEST(find_char_found) {
    str_t s = S("hello world");
    EXPECT(found_at(str_find_char(s, 'h'), 0));
    EXPECT(found_at(str_find_char(s, 'o'), 4));     /* the first of two */
    EXPECT(found_at(str_find_char(s, ' '), 5));
    EXPECT(found_at(str_find_char(s, 'd'), 10));
}

TEST(find_char_not_found) {
    EXPECT(option_usize_is_none(str_find_char(S("hello"), 'x')));
    EXPECT(option_usize_is_none(str_find_char(S("hello"), '\0')));
    /* the view's end, not the text's */
    EXPECT(option_usize_is_none(str_find_char(str_take(S("hello"), 4), 'o')));
}

TEST(find_char_empty) {
    EXPECT(option_usize_is_none(str_find_char(S(""), 'x')));
    EXPECT(option_usize_is_none(str_find_char(str_empty(), 'x')));
}

TEST(find_char_zero_byte) {
    static const char zero[3] = { 'a', '\0', 'b' };
    EXPECT(found_at(str_find_char(str_from(zero, 3), '\0'), 1));
    EXPECT(found_at(str_find_char(str_from(zero, 3), 'b'), 2));
}

/* =========================================================================
 * str_trim_whitespace
 * ====================================================================== */

TEST(trim_both_ends) {
    EXPECT(str_equal(str_trim_whitespace(S("  hello  ")), S("hello")));
    EXPECT(str_equal(str_trim_whitespace(S(" \t\n\r\f\vhello\v\f\r\n\t ")), S("hello")));
}

TEST(trim_one_end) {
    EXPECT(str_equal(str_trim_whitespace(S("  hello")), S("hello")));
    EXPECT(str_equal(str_trim_whitespace(S("hello  ")), S("hello")));
}

TEST(trim_inside_kept) {
    EXPECT(str_equal(str_trim_whitespace(S(" hello  world ")), S("hello  world")));
}

TEST(trim_nothing) {
    EXPECT(str_equal(str_trim_whitespace(S("hello")), S("hello")));
    EXPECT(str_equal(str_trim_whitespace(S("x")), S("x")));
}

TEST(trim_to_empty) {
    EXPECT(str_is_empty(str_trim_whitespace(S("   \t  "))));
    EXPECT(str_is_empty(str_trim_whitespace(S(" "))));
    EXPECT(str_is_empty(str_trim_whitespace(S(""))));
    EXPECT(str_is_empty(str_trim_whitespace(str_empty())));
}

/* A view into the text given, which stays as it is; and of part of one */
TEST(trim_is_a_view) {
    char buf[16] = "  a b  ";
    str_t t = str_trim_whitespace(S(buf));
    EXPECT((t.ptr == buf + 2) && (t.len == 3u));
    EXPECT(strcmp(buf, "  a b  ") == 0);
    EXPECT(str_equal(str_trim_whitespace(str_slice(S("a, b ,c"), 2, 5)), S("b")));
}

/* =========================================================================
 * str_to_cstr
 * ====================================================================== */

TEST(to_cstr_fits) {
    char buf[16] = {0};
    EXPECT(str_to_cstr(buf, sizeof(buf), S("hello")) == true);
    EXPECT(strcmp(buf, "hello") == 0);
}

TEST(to_cstr_exact) {
    char buf[6] = {0}; /* "hello" + '\0' */
    EXPECT(str_to_cstr(buf, sizeof(buf), S("hello")) == true);
    EXPECT(strcmp(buf, "hello") == 0);
}

TEST(to_cstr_part) {
    char buf[6] = "xxxxx";
    EXPECT(str_to_cstr(buf, sizeof(buf), str_take(S("hello world"), 4)) == true);
    EXPECT(strcmp(buf, "hell") == 0);
}

TEST(to_cstr_too_small) {
    char buf[6] = "as is";
    EXPECT(str_to_cstr(buf, 5, S("hello")) == false);
    EXPECT(strcmp(buf, "as is") == 0);
    EXPECT(str_to_cstr(buf, 0, str_empty()) == false);
    EXPECT(strcmp(buf, "as is") == 0);
}

TEST(to_cstr_empty) {
    char buf[4] = "abc";
    EXPECT(str_to_cstr(buf, sizeof(buf), S("")) == true);
    EXPECT(strcmp(buf, "") == 0);
    buf[0] = 'a';
    EXPECT(str_to_cstr(buf, 1, str_empty()) == true);
    EXPECT(strcmp(buf, "") == 0);
}

TEST(to_cstr_each_size) {
    static const char text[] = "abcd";
    usize len;
    usize size;
    for (len = 0; len <= 4u; len++) {
        for (size = 0; size <= 6u; size++) {
            char buf[8] = "#######";
            const bool fits = len < size;
            EXPECT(str_to_cstr(buf, size, str_take(S(text), len)) == fits);
            EXPECT(memcmp(buf, fits ? text : "#######", len) == 0);
            EXPECT(buf[len] == (fits ? '\0' : '#'));
            EXPECT(strcmp(&buf[len + 1u], &"#######"[len + 1u]) == 0);
        }
    }
}

/* =========================================================================
 * Struct size
 * ====================================================================== */

TEST(struct_size) {
#if defined(__CHERI_PURE_CAPABILITY__)
    /* CheriABI: the pointer, a capability, is aligned to its own size, so
       the view is padded to two of them (VERIFY-302) */
    EXPECT(sizeof(str_t) == 2u * sizeof(const char*));
#else
    EXPECT(sizeof(str_t) == sizeof(const char*) + sizeof(usize));
#endif
}

/* =========================================================================
 * Entry points
 * ====================================================================== */

#ifdef CANON_FUZZING

int LLVMFuzzerTestOneInput(const unsigned char *data, size_t size) {
    const str_t s = str_from((const char*)data, size);
    char buf[256] = {0};
    option_usize at;
    str_t t;

    if (size == 0) return 0;

    /* Equal to itself, and greater than its own start */
    if (str_compare(s, s) != 0) __builtin_trap();
    if (str_compare(s, str_take(s, size - 1)) <= 0) __builtin_trap();
    if (str_compare(str_take(s, size - 1), s) >= 0) __builtin_trap();

    /* The last byte is in it, at its first place */
    at = str_find_char(s, s.ptr[size - 1]);
    if (option_usize_is_none(at)) __builtin_trap();
    if (option_usize_unwrap(at) >= size) __builtin_trap();
    if (s.ptr[option_usize_unwrap(at)] != s.ptr[size - 1]) __builtin_trap();
    if (option_usize_is_some(str_find_char(str_take(s, option_usize_unwrap(at)),
                                           s.ptr[size - 1]))) __builtin_trap();

    /* A trim is inside s, trims nothing the second time, and leaves only
     * whitespace out */
    t = str_trim_whitespace(s);
    if (t.len > size) __builtin_trap();
    if (!str_equal(str_trim_whitespace(t), t)) __builtin_trap();
    if (t.len > 0) {
        const usize before = (usize)(t.ptr - s.ptr);
        if (before + t.len > size) __builtin_trap();
        if (!str_is_empty(str_trim_whitespace(str_take(s, before)))) __builtin_trap();
        if (!str_is_empty(str_trim_whitespace(str_skip(s, before + t.len)))) __builtin_trap();
    } else {
        usize i;
        for (i = 0; i < size; i++) { if (!str_is_ws_(s.ptr[i])) __builtin_trap(); }
    }

    /* A copy: where it fits and only there, byte for byte, zero bytes too */
    if (str_to_cstr(buf, sizeof(buf), s) != (size < sizeof(buf))) __builtin_trap();
    if (size < sizeof(buf)) {
        if (!str_equal(str_from(buf, size), s)) __builtin_trap();
        if (buf[size] != '\0') __builtin_trap();
    }

    return 0;
}

#else

TEST(contracts_fire) {
    EXPECT_FIRES((void)str_to_cstr(FIRES_NULL(char*), 4u, S("a")), "str_to_cstr: dest is NULL");
}

int main(void) {
    /* str_compare */
    RUN(compare_equal);
    RUN(compare_less);
    RUN(compare_greater);
    RUN(compare_start_of_the_other);
    RUN(compare_empty);
    RUN(compare_bytes);

    /* str_find_char */
    RUN(find_char_found);
    RUN(find_char_not_found);
    RUN(find_char_empty);
    RUN(find_char_zero_byte);

    /* str_trim_whitespace */
    RUN(trim_both_ends);
    RUN(trim_one_end);
    RUN(trim_inside_kept);
    RUN(trim_nothing);
    RUN(trim_to_empty);
    RUN(trim_is_a_view);

    /* str_to_cstr */
    RUN(to_cstr_fits);
    RUN(to_cstr_exact);
    RUN(to_cstr_part);
    RUN(to_cstr_too_small);
    RUN(to_cstr_empty);
    RUN(to_cstr_each_size);

    /* str_t */
    RUN(struct_size);
    RUN(contracts_fire);

    printf("\nstr_view_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}

#endif /* CANON_FUZZING */
