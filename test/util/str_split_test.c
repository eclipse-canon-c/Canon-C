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
 * @file str_split_test.c
 * @brief Unit tests (and optional fuzz harness) for util/str/str_split.h
 *
 * Build modes
 * ───────────────────────────────────────────────────────────────────────────
 *   Unit test  (default)  : int main(void) runs all TEST() groups
 *   Fuzz twin  (CANON_FUZZING defined by CMake):
 *              LLVMFuzzerTestOneInput feeds arbitrary bytes to
 *              str_split, str_split_keep_empty, and trim functions,
 *              verifying invariants on every input.
 *
 * Coverage
 * ───────────────────────────────────────────────────────────────────────────
 *   str_split                  — basic, consecutive delims, leading/trailing,
 *                                empty input, all delims, more parts than
 *                                room, single element, no room, part of a
 *                                text, a zero byte
 *   str_split_keep_empty       — basic, consecutive (creates empties),
 *                                leading/trailing, empty input, single
 *                                element, more parts than room, no room
 *   cstr_trim_char_inplace      — both ends, leading only, trailing only,
 *                                no match, all trimmed, empty, single char
 *   cstr_trim_whitespace_inplace — mixed whitespace, no whitespace,
 *                                all whitespace, tabs and newlines
 *
 * Contract note
 * ───────────────────────────────────────────────────────────────────────────
 *   NULL parts with a max_parts, for str_split and str_split_keep_empty, and
 *   NULL input to cstr_trim_char_inplace and cstr_trim_whitespace_inplace are
 *   contract violations (require_msg → abort): contracts_fire.
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   Loop variables declared before loop body (C99). All char buffers
 *   zero-initialized to satisfy static analysis.
 */

#define CANON_CONTRACT_IMPL
#include "util/str/str_split.h"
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
 * Helpers: what a split gave, against what it should
 * ====================================================================== */

#define S(literal) str_from_cstr(literal)

static str_t g_parts[8];     /* a split's parts, where their room is not the test */

static bool is(str_t part, const char* expected) {
    return str_equal(part, str_from_cstr(expected));
}

static bool gives(result_usize_Error r, usize n) {
    return result_usize_Error_is_ok(r) && (result_usize_Error_unwrap(r) == n);
}

static bool is_full(result_usize_Error r) {
    return result_usize_Error_is_err(r) &&
           (result_usize_Error_unwrap_err(r) == ERR_CAPACITY_EXCEEDED);
}

/* =========================================================================
 * str_split — basic
 * ====================================================================== */

TEST(split_basic) {
    EXPECT(gives(str_split(S("alpha,b,gamma"), ',', g_parts, 8), 3));
    EXPECT(is(g_parts[0], "alpha"));
    EXPECT(is(g_parts[1], "b"));
    EXPECT(is(g_parts[2], "gamma"));
}

TEST(split_space_delim) {
    EXPECT(gives(str_split(S("hello world test"), ' ', g_parts, 8), 3));
    EXPECT(is(g_parts[0], "hello"));
    EXPECT(is(g_parts[1], "world"));
    EXPECT(is(g_parts[2], "test"));
}

/* The parts are views into the text given */
TEST(split_zero_copy) {
    const char* text = "ab,cd";
    str_t parts[2] = {{NULL, 0}};
    EXPECT(gives(str_split(S(text), ',', parts, 2), 2));
    EXPECT(parts[0].ptr == text);
    EXPECT(parts[1].ptr == text + 3);
}

/* =========================================================================
 * str_split — consecutive, leading and trailing delimiters (skipped)
 * ====================================================================== */

TEST(split_consecutive) {
    EXPECT(gives(str_split(S("a,,b,,,c"), ',', g_parts, 8), 3));
    EXPECT(is(g_parts[0], "a"));
    EXPECT(is(g_parts[1], "b"));
    EXPECT(is(g_parts[2], "c"));
}

TEST(split_leading_trailing) {
    EXPECT(gives(str_split(S(",a,b,"), ',', g_parts, 8), 2));
    EXPECT(is(g_parts[0], "a"));
    EXPECT(is(g_parts[1], "b"));
}

/* =========================================================================
 * str_split — no part, and one
 * ====================================================================== */

TEST(split_no_part) {
    EXPECT(gives(str_split(S(""), ',', g_parts, 8), 0));
    EXPECT(gives(str_split(str_empty(), ',', g_parts, 8), 0));
    EXPECT(gives(str_split(S(",,,"), ',', g_parts, 8), 0));
}

TEST(split_single) {
    EXPECT(gives(str_split(S("hello"), ',', g_parts, 8), 1));
    EXPECT(is(g_parts[0], "hello"));
}

/* =========================================================================
 * str_split — more parts than room: an error, and the first parts (API-003)
 * ====================================================================== */

TEST(split_room) {
    str_t parts[3] = {{NULL, 0}};
    EXPECT(gives(str_split(S("a,b,c"), ',', parts, 3), 3));
    EXPECT(gives(str_split(S("a,b,c,,"), ',', parts, 3), 3));

    EXPECT(is_full(str_split(S("d,e,f,g"), ',', parts, 3)));
    EXPECT(is(parts[0], "d"));
    EXPECT(is(parts[1], "e"));
    EXPECT(is(parts[2], "f"));
}

TEST(split_no_room) {
    EXPECT(is_full(str_split(S("a,b"), ',', NULL, 0)));
    EXPECT(gives(str_split(S(",,"), ',', NULL, 0), 0));
}

/* =========================================================================
 * str_split — part of a text, whose rest is not read; and a zero byte, as a
 * character and as the delimiter
 * ====================================================================== */

TEST(split_view) {
    EXPECT(gives(str_split(str_take(S("a,b,c,d"), 4), ',', g_parts, 8), 2));
    EXPECT(is(g_parts[0], "a"));
    EXPECT(is(g_parts[1], "b"));
}

TEST(split_zero_byte) {
    static const char bytes[6] = { 'a', '\0', 'b', ',', 'c', '\0' };

    EXPECT(gives(str_split(str_from(bytes, 6), ',', g_parts, 8), 2));
    EXPECT(str_equal(g_parts[0], str_from(bytes, 3)));
    EXPECT(str_equal(g_parts[1], str_from(bytes + 4, 2)));

    EXPECT(gives(str_split(str_from(bytes, 6), '\0', g_parts, 8), 2));
    EXPECT(is(g_parts[0], "a"));
    EXPECT(is(g_parts[1], "b,c"));
}

/* A part split again, and trimmed */
TEST(split_twice) {
    str_t fields[4] = {{NULL, 0}};
    str_t pair[2] = {{NULL, 0}};
    EXPECT(gives(str_split(S("x = 1; y = 2"), ';', fields, 4), 2));
    EXPECT(gives(str_split(fields[1], '=', pair, 2), 2));
    EXPECT(is(str_trim_whitespace(pair[0]), "y"));
    EXPECT(is(str_trim_whitespace(pair[1]), "2"));
}

/* =========================================================================
 * str_split_keep_empty — basic, and one part
 * ====================================================================== */

TEST(keep_empty_basic) {
    EXPECT(gives(str_split_keep_empty(S("alpha,b,gamma"), ',', g_parts, 8), 3));
    EXPECT(is(g_parts[0], "alpha"));
    EXPECT(is(g_parts[1], "b"));
    EXPECT(is(g_parts[2], "gamma"));
}

TEST(keep_empty_single) {
    EXPECT(gives(str_split_keep_empty(S("hello"), ',', g_parts, 8), 1));
    EXPECT(is(g_parts[0], "hello"));
}

/* =========================================================================
 * str_split_keep_empty — each delimiter more makes a part more
 * ====================================================================== */

TEST(keep_empty_consecutive) {
    EXPECT(gives(str_split_keep_empty(S("a,,b"), ',', g_parts, 8), 3));
    EXPECT(is(g_parts[0], "a"));
    EXPECT(is(g_parts[1], ""));
    EXPECT(is(g_parts[2], "b"));
}

TEST(keep_empty_leading) {
    EXPECT(gives(str_split_keep_empty(S(",a,b"), ',', g_parts, 8), 3));
    EXPECT(is(g_parts[0], ""));
    EXPECT(is(g_parts[1], "a"));
    EXPECT(is(g_parts[2], "b"));
}

TEST(keep_empty_trailing) {
    EXPECT(gives(str_split_keep_empty(S("a,b,"), ',', g_parts, 8), 3));
    EXPECT(is(g_parts[0], "a"));
    EXPECT(is(g_parts[1], "b"));
    EXPECT(is(g_parts[2], ""));
}

TEST(keep_empty_delims_only) {
    EXPECT(gives(str_split_keep_empty(S(","), ',', g_parts, 8), 2));
    EXPECT(is(g_parts[0], "") && is(g_parts[1], ""));
}

/* =========================================================================
 * str_split_keep_empty — an empty text has no part
 * ====================================================================== */

TEST(keep_empty_empty_input) {
    EXPECT(gives(str_split_keep_empty(S(""), ',', g_parts, 8), 0));
    EXPECT(gives(str_split_keep_empty(str_empty(), ',', g_parts, 8), 0));
}

/* =========================================================================
 * str_split_keep_empty — more parts than room (API-003)
 * ====================================================================== */

TEST(keep_empty_room) {
    str_t parts[3] = {{NULL, 0}};
    EXPECT(gives(str_split_keep_empty(S("a,,c"), ',', parts, 3), 3));

    EXPECT(is_full(str_split_keep_empty(S("d,,f,"), ',', parts, 3)));
    EXPECT(is(parts[0], "d"));
    EXPECT(is(parts[1], ""));
    EXPECT(is(parts[2], "f"));
    EXPECT(is_full(str_split_keep_empty(S("a,b,c,d,e"), ',', parts, 3)));
}

TEST(keep_empty_no_room) {
    EXPECT(is_full(str_split_keep_empty(S("a"), ',', NULL, 0)));
    EXPECT(gives(str_split_keep_empty(S(""), ',', NULL, 0), 0));
}

/* =========================================================================
 * cstr_trim_char_inplace — both ends
 * ====================================================================== */

TEST(trim_char_both) {
    char buf[32] = {0};
    cstr_copy_into(buf, sizeof(buf), "***hello***");
    cstr_trim_char_inplace(buf, '*');
    EXPECT(cstr_equal(buf, "hello"));
}

/* =========================================================================
 * cstr_trim_char_inplace — leading only
 * ====================================================================== */

TEST(trim_char_leading) {
    char buf[32] = {0};
    cstr_copy_into(buf, sizeof(buf), "---hello");
    cstr_trim_char_inplace(buf, '-');
    EXPECT(cstr_equal(buf, "hello"));
}

/* =========================================================================
 * cstr_trim_char_inplace — trailing only
 * ====================================================================== */

TEST(trim_char_trailing) {
    char buf[32] = {0};
    cstr_copy_into(buf, sizeof(buf), "hello---");
    cstr_trim_char_inplace(buf, '-');
    EXPECT(cstr_equal(buf, "hello"));
}

/* =========================================================================
 * cstr_trim_char_inplace — no match
 * ====================================================================== */

TEST(trim_char_no_match) {
    char buf[32] = {0};
    cstr_copy_into(buf, sizeof(buf), "hello");
    cstr_trim_char_inplace(buf, '*');
    EXPECT(cstr_equal(buf, "hello"));
}

/* =========================================================================
 * cstr_trim_char_inplace — all trimmed
 * ====================================================================== */

TEST(trim_char_all) {
    char buf[32] = {0};
    cstr_copy_into(buf, sizeof(buf), "****");
    cstr_trim_char_inplace(buf, '*');
    EXPECT(cstr_equal(buf, ""));
    EXPECT(cstr_len(buf) == 0);
}

/* =========================================================================
 * cstr_trim_char_inplace — empty input
 * ====================================================================== */

TEST(trim_char_empty) {
    char buf[4] = {0};
    cstr_trim_char_inplace(buf, '*');
    EXPECT(cstr_equal(buf, ""));

    /* '\0' is no character of a text: nothing is taken off, nor looked at behind */
    char past[4] = {'\0', 'x', '\0', 'y'};
    EXPECT(cstr_trim_char_inplace(past, '\0') == past);
    EXPECT(past[0] == '\0' && past[1] == 'x' && past[2] == '\0' && past[3] == 'y');
}

/* =========================================================================
 * cstr_trim_char_inplace — single char match
 * ====================================================================== */

TEST(trim_char_single) {
    char buf[4] = {0};
    cstr_copy_into(buf, sizeof(buf), "*");
    cstr_trim_char_inplace(buf, '*');
    EXPECT(cstr_equal(buf, ""));
}

/* =========================================================================
 * cstr_trim_char_inplace — single char no match
 * ====================================================================== */

TEST(trim_char_single_no_match) {
    char buf[4] = {0};
    cstr_copy_into(buf, sizeof(buf), "x");
    cstr_trim_char_inplace(buf, '*');
    EXPECT(cstr_equal(buf, "x"));
}

/* =========================================================================
 * cstr_trim_char_inplace — char in middle not trimmed
 * ====================================================================== */

TEST(trim_char_middle) {
    char buf[32] = {0};
    cstr_copy_into(buf, sizeof(buf), "*he*llo*");
    cstr_trim_char_inplace(buf, '*');
    EXPECT(cstr_equal(buf, "he*llo"));
}

/* =========================================================================
 * cstr_trim_whitespace_inplace — mixed whitespace
 * ====================================================================== */

TEST(trim_ws_mixed) {
    char buf[32] = {0};
    cstr_copy_into(buf, sizeof(buf), "  \t hello \n ");
    cstr_trim_whitespace_inplace(buf);
    EXPECT(cstr_equal(buf, "hello"));
}

/* =========================================================================
 * cstr_trim_whitespace_inplace — no whitespace
 * ====================================================================== */

TEST(trim_ws_none) {
    char buf[32] = {0};
    cstr_copy_into(buf, sizeof(buf), "hello");
    cstr_trim_whitespace_inplace(buf);
    EXPECT(cstr_equal(buf, "hello"));
}

/* =========================================================================
 * cstr_trim_whitespace_inplace — all whitespace
 * ====================================================================== */

TEST(trim_ws_all) {
    char buf[32] = {0};
    cstr_copy_into(buf, sizeof(buf), "   \t\n\r  ");
    cstr_trim_whitespace_inplace(buf);
    EXPECT(cstr_equal(buf, ""));
}

/* =========================================================================
 * cstr_trim_whitespace_inplace — tabs and newlines
 * ====================================================================== */

TEST(trim_ws_tabs_newlines) {
    char buf[32] = {0};
    cstr_copy_into(buf, sizeof(buf), "\t\ndata\r\n");
    cstr_trim_whitespace_inplace(buf);
    EXPECT(cstr_equal(buf, "data"));
}

/* =========================================================================
 * cstr_trim_whitespace_inplace — empty input
 * ====================================================================== */

TEST(trim_ws_empty) {
    char buf[4] = {0};
    cstr_trim_whitespace_inplace(buf);
    EXPECT(cstr_equal(buf, ""));
}

/* =========================================================================
 * cstr_trim_whitespace_inplace — preserves internal whitespace
 * ====================================================================== */

TEST(trim_ws_internal) {
    char buf[32] = {0};
    cstr_copy_into(buf, sizeof(buf), "  hello world  ");
    cstr_trim_whitespace_inplace(buf);
    EXPECT(cstr_equal(buf, "hello world"));
}

/* =========================================================================
 * Every small text (VERIFY-403)
 * ====================================================================== */

/* What a trim leaves of the len characters at t: a plain loop's answer. */
static bool trims_to(const char* t, usize len, bool space, const char* got) {
    usize from = 0;
    usize to = len;
    while ((from < to) && (t[from] == (space ? ' ' : ','))) { from++; }
    while ((to > from) && (t[to - 1u] == (space ? ' ' : ','))) { to--; }
    return (strlen(got) == (to - from)) && (memcmp(got, &t[from], to - from) == 0);
}

/* Every text of up to five characters, each 'a', ',' or ' ', and a view of it
 * that leaves out one more: the parts are those that a plain loop finds. */
TEST(each_small_text) {
    static const char of[3] = { 'a', ',', ' ' };
    usize texts = 3;
    usize len;
    for (len = 0; len <= 5u; len++) {
        usize n;
        for (n = 0; n < texts; n++) {
            char  t[7] = "";
            char  b[7] = "";
            str_t all[8];
            usize rest = n;
            usize from = 0;
            usize some = 0;                                     /* parts with a character */
            usize each = 0;                                     /* parts */
            usize i;
            memset(all, 0, sizeof(all));
            for (i = 0; i <= len; i++) { t[i] = of[rest % 3u]; rest /= 3u; }
            t[len + 1u] = '\0';
            const result_usize_Error a = str_split(str_from(t, len), ',', g_parts, 8);
            const result_usize_Error e = str_split_keep_empty(str_from(t, len), ',', all, 8);
            for (i = 0; (len > 0u) && (i <= len); i++) {
                if ((i < len) && (t[i] != ',')) { continue; }
                EXPECT(all[each].ptr == &t[from] && all[each].len == (i - from));
                each++;
                if (i > from) {
                    EXPECT(g_parts[some].ptr == &t[from] && g_parts[some].len == (i - from));
                    some++;
                }
                from = i + 1u;
            }
            EXPECT(gives(a, some) && gives(e, each));
            t[len] = '\0';
            memcpy(b, t, len + 1u);
            EXPECT(trims_to(t, len, false, cstr_trim_char_inplace(b, ',')));
            memcpy(b, t, len + 1u);
            EXPECT(trims_to(t, len, true, cstr_trim_whitespace_inplace(b)));
        }
        texts *= 3u;
    }
}

/* =========================================================================
 * Entry points
 * ====================================================================== */

#ifdef CANON_FUZZING

/* Every byte of s is in one part, at its place, or is a delimiter; the parts
 * are in order and hold no delimiter. Where they did not fit, the first ones
 * are there. */
static void check_split(str_t s, char delim, bool keep_empty) {
    str_t parts[16];
    usize n;
    usize i;
    usize at = 0;
    usize delims = 0;
    const result_usize_Error r = keep_empty ? str_split_keep_empty(s, delim, parts, 16)
                                            : str_split(s, delim, parts, 16);

    if (result_usize_Error_is_err(r)) {
        if (result_usize_Error_unwrap_err(r) != ERR_CAPACITY_EXCEEDED) __builtin_trap();
        n = 16;
    } else {
        n = result_usize_Error_unwrap(r);
        if (n > 16) __builtin_trap();
    }

    for (i = 0; i < n; i++) {
        const usize start = (usize)(parts[i].ptr - s.ptr);
        if (option_usize_is_some(str_find_char(parts[i], delim))) __builtin_trap();
        if (!keep_empty && str_is_empty(parts[i])) __builtin_trap();
        if (start < at || start + parts[i].len > s.len) __builtin_trap();
        while (at < start) {        /* the delimiters before it */
            if (s.ptr[at] != delim) __builtin_trap();
            at++;
            delims++;
        }
        at += parts[i].len;
    }

    if (result_usize_Error_is_ok(r)) {      /* nothing but delimiters is left */
        while (at < s.len) {
            if (s.ptr[at] != delim) __builtin_trap();
            at++;
            delims++;
        }
        if (keep_empty && s.len > 0 && n != delims + 1) __builtin_trap();
    }
}

int LLVMFuzzerTestOneInput(const unsigned char *data, size_t size) {
    char buf[128];
    usize len;

    if (size == 0 || size > 126) return 0;

    check_split(str_from((const char*)data, size), ',', false);
    check_split(str_from((const char*)data, size), ',', true);
    check_split(str_from((const char*)data, size), (char)data[0], false);
    check_split(str_from((const char*)data, size), (char)data[0], true);

    memcpy(buf, data, size);
    buf[size] = '\0';

    /* cstr_trim_char_inplace: result must be <= original length */
    len = cstr_len(buf);
    cstr_trim_char_inplace(buf, buf[0]);
    if (cstr_len(buf) > len) __builtin_trap();

    /* cstr_trim_whitespace_inplace: result must be <= original length */
    memcpy(buf, data, size);
    buf[size] = '\0';
    len = cstr_len(buf);
    cstr_trim_whitespace_inplace(buf);
    if (cstr_len(buf) > len) __builtin_trap();

    return 0;
}

#else

/* No place for the parts, and no text to trim, by message. */
TEST(contracts_fire) {
    EXPECT_FIRES((void)str_split(S("a b"), ' ', FIRES_NULL(str_t*), 2u), "str_split: parts is NULL");
    EXPECT_FIRES((void)str_split_keep_empty(S("a b"), ' ', FIRES_NULL(str_t*), 2u), "str_split_keep_empty: parts is NULL");
    EXPECT_FIRES((void)cstr_trim_char_inplace(FIRES_NULL(char*), ' '),   "cstr_trim_char_inplace: s is NULL");
    EXPECT_FIRES((void)cstr_trim_whitespace_inplace(FIRES_NULL(char*)),  "cstr_trim_whitespace_inplace: s is NULL");
}

int main(void) {
    /* str_split */
    RUN(split_basic);
    RUN(split_space_delim);
    RUN(split_zero_copy);
    RUN(split_consecutive);
    RUN(split_leading_trailing);
    RUN(split_no_part);
    RUN(split_single);
    RUN(split_room);
    RUN(split_no_room);
    RUN(split_view);
    RUN(split_zero_byte);
    RUN(split_twice);

    /* str_split_keep_empty */
    RUN(keep_empty_basic);
    RUN(keep_empty_single);
    RUN(keep_empty_consecutive);
    RUN(keep_empty_leading);
    RUN(keep_empty_trailing);
    RUN(keep_empty_delims_only);
    RUN(keep_empty_empty_input);
    RUN(keep_empty_room);
    RUN(keep_empty_no_room);

    /* cstr_trim_char_inplace */
    RUN(trim_char_both);
    RUN(trim_char_leading);
    RUN(trim_char_trailing);
    RUN(trim_char_no_match);
    RUN(trim_char_all);
    RUN(trim_char_empty);
    RUN(trim_char_single);
    RUN(trim_char_single_no_match);
    RUN(trim_char_middle);

    /* cstr_trim_whitespace_inplace */
    RUN(trim_ws_mixed);
    RUN(trim_ws_none);
    RUN(trim_ws_all);
    RUN(trim_ws_tabs_newlines);
    RUN(trim_ws_empty);
    RUN(trim_ws_internal);
    RUN(each_small_text);
    RUN(contracts_fire);

    printf("\nstr_split_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}

#endif /* CANON_FUZZING */
