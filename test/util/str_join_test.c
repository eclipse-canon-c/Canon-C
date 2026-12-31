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
 * @file str_join_test.c
 * @brief Unit tests (and optional fuzz harness) for util/str/str_join.h
 *
 * Build modes
 * ───────────────────────────────────────────────────────────────────────────
 *   Unit test  (default)  : int main(void) runs all TEST() groups
 *   Fuzz twin  (CANON_FUZZING defined by CMake):
 *              LLVMFuzzerTestOneInput splits and joins arbitrary bytes
 *              again, and joins C strings, verifying invariants.
 *
 * Coverage
 * ───────────────────────────────────────────────────────────────────────────
 *   str_join             — basic, no separator, empty parts, zero count, one
 *                          part, a zero byte, exact fit, a byte short in a
 *                          part and in the separator, lengths near usize's
 *                          largest; a delimiter replaced, with str_split
 *   cstr_join            — basic, separator, empty parts, zero count,
 *                          buffer overflow, exact fit, NULL element,
 *                          NULL separator, single element
 *   cstr_alloc_join      — basic, zero count, NULL element, free
 *
 * Contract note
 * ───────────────────────────────────────────────────────────────────────────
 *   NULL dest, and NULL parts with a count, are contract violations
 *   (require_msg → abort): contracts_fire. NULL element inside cstr_join's
 *   parts[] is a data error (returns false/None).
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   Loop variables are declared before the loop body (C99).
 *   All char buffers are zero-initialized to satisfy static analysis.
 */

#define CANON_CONTRACT_IMPL
#include <stdbool.h>
#include <stdlib.h>

/* The library's malloc fails when a test says so: what a function does without
 * memory is part of what it says (VERIFY-372). */
static bool g_no_memory = false;
static void* malloc_or_not(size_t size) { return g_no_memory ? NULL : malloc(size); }
#define malloc(size) malloc_or_not(size)
#include "util/str/str_join.h"
#include "util/str/str_split.h"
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
 * cstr_join — basic
 * ====================================================================== */

TEST(join_basic) {
    char buf[64] = {0};
    const char* parts[] = {"hello", "world"};
    EXPECT(cstr_join(buf, sizeof(buf), parts, 2, " ") == true);
    EXPECT(cstr_equal(buf, "hello world"));
}

TEST(join_comma_sep) {
    char buf[64] = {0};
    const char* parts[] = {"a", "b", "c"};
    EXPECT(cstr_join(buf, sizeof(buf), parts, 3, ", ") == true);
    EXPECT(cstr_equal(buf, "a, b, c"));
}

TEST(join_no_sep) {
    char buf[64] = {0};
    const char* parts[] = {"foo", "bar"};
    EXPECT(cstr_join(buf, sizeof(buf), parts, 2, "") == true);
    EXPECT(cstr_equal(buf, "foobar"));
}

TEST(join_null_sep) {
    char buf[64] = {0};
    const char* parts[] = {"foo", "bar"};
    EXPECT(cstr_join(buf, sizeof(buf), parts, 2, NULL) == true);
    EXPECT(cstr_equal(buf, "foobar"));
}

/* =========================================================================
 * cstr_join — single element
 * ====================================================================== */

TEST(join_single) {
    char buf[64] = {0};
    const char* parts[] = {"only"};
    EXPECT(cstr_join(buf, sizeof(buf), parts, 1, ",") == true);
    EXPECT(cstr_equal(buf, "only"));
}

/* =========================================================================
 * cstr_join — zero count
 * ====================================================================== */

TEST(join_zero_count) {
    char buf[64] = {0};
    const char* parts[] = {"ignored"};
    buf[0] = 'X';
    EXPECT(cstr_join(buf, sizeof(buf), parts, 0, ",") == true);
    EXPECT(cstr_equal(buf, ""));
}

/* =========================================================================
 * cstr_join — empty strings in parts
 * ====================================================================== */

TEST(join_empty_parts) {
    char buf[64] = {0};
    const char* parts[] = {"", "b", ""};
    EXPECT(cstr_join(buf, sizeof(buf), parts, 3, "-") == true);
    EXPECT(cstr_equal(buf, "-b-"));
}

TEST(join_all_empty) {
    char buf[64] = {0};
    const char* parts[] = {"", "", ""};
    EXPECT(cstr_join(buf, sizeof(buf), parts, 3, ",") == true);
    EXPECT(cstr_equal(buf, ",,"));
}

/* =========================================================================
 * cstr_join — buffer overflow
 * ====================================================================== */

TEST(join_overflow) {
    char buf[8] = {0};
    const char* parts[] = {"hello", "world"};
    EXPECT(cstr_join(buf, sizeof(buf), parts, 2, " ") == false);
    EXPECT(buf[0] == '\0'); /* dest cleared on failure */
}

/* =========================================================================
 * cstr_join — exact fit
 * ====================================================================== */

TEST(join_exact_fit) {
    /* "a-b" = 3 chars + '\0' = 4 bytes */
    char buf[4] = {0};
    const char* parts[] = {"a", "b"};
    EXPECT(cstr_join(buf, sizeof(buf), parts, 2, "-") == true);
    EXPECT(cstr_equal(buf, "a-b"));
}

TEST(join_one_byte_short) {
    char buf[3] = {0};
    const char* parts[] = {"a", "b"};
    EXPECT(cstr_join(buf, sizeof(buf), parts, 2, "-") == false);
    EXPECT(buf[0] == '\0');
}

/* =========================================================================
 * cstr_join — NULL element in parts
 * ====================================================================== */

TEST(join_null_element) {
    char buf[64] = {0};
    const char* parts[] = {"a", NULL, "c"};
    EXPECT(cstr_join(buf, sizeof(buf), parts, 3, ",") == false);
    EXPECT(buf[0] == '\0');
}

/* =========================================================================
 * cstr_alloc_join — basic
 * ====================================================================== */

TEST(alloc_join_basic) {
    const char* parts[] = {"hello", "world"};
    option_charp r = cstr_alloc_join(parts, 2, " ");
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_equal(s, "hello world"));
    cstr_free(s);
}

TEST(alloc_join_multi_sep) {
    const char* parts[] = {"x", "y", "z"};
    option_charp r = cstr_alloc_join(parts, 3, "---");
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_equal(s, "x---y---z"));
    cstr_free(s);
}

/* =========================================================================
 * cstr_alloc_join — zero count
 * ====================================================================== */

TEST(alloc_join_zero) {
    const char* parts[] = {"ignored"};
    option_charp r = cstr_alloc_join(parts, 0, ",");
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_len(s) == 0);
    cstr_free(s);
}

/* =========================================================================
 * cstr_alloc_join — NULL element
 * ====================================================================== */

TEST(alloc_join_null_element) {
    const char* parts[] = {"a", NULL};
    option_charp r = cstr_alloc_join(parts, 2, ",");
    EXPECT(option_charp_is_none(r));
}

/* =========================================================================
 * cstr_alloc_join — NULL separator
 * ====================================================================== */

TEST(alloc_join_null_sep) {
    const char* parts[] = {"ab", "cd"};
    option_charp r = cstr_alloc_join(parts, 2, NULL);
    EXPECT(option_charp_is_some(r));
    char* s = option_charp_unwrap(r);
    EXPECT(cstr_equal(s, "abcd"));
    cstr_free(s);
}

/* =========================================================================
 * str_join — views (API-003)
 * ====================================================================== */

#define S(literal) str_from_cstr(literal)

TEST(alloc_no_memory) {
    const char* parts[2] = { "a", "b" };
    g_no_memory = true;
    EXPECT(option_charp_is_none(cstr_alloc_join(parts, 2u, "-")));
    g_no_memory = false;
}

TEST(views_basic) {
    char buf[64] = {0};
    str_t parts[3];
    parts[0] = S("alpha");
    parts[1] = str_take(S("beta and more"), 4);     /* part of a text */
    parts[2] = S("c");
    EXPECT(str_join(buf, sizeof(buf), parts, 3, S(", ")) == true);
    EXPECT(cstr_equal(buf, "alpha, beta, c"));
}

TEST(views_no_separator) {
    char buf[64] = {0};
    str_t parts[2];
    parts[0] = S("foo");
    parts[1] = S("bar");
    EXPECT(str_join(buf, sizeof(buf), parts, 2, S("")) == true);
    EXPECT(cstr_equal(buf, "foobar"));
    EXPECT(str_join(buf, sizeof(buf), parts, 2, str_empty()) == true);
    EXPECT(cstr_equal(buf, "foobar"));
}

TEST(views_empty_parts) {
    char buf[64] = {0};
    str_t parts[3];
    parts[0] = str_empty();
    parts[1] = S("b");
    parts[2] = S("");
    EXPECT(str_join(buf, sizeof(buf), parts, 3, S("-")) == true);
    EXPECT(cstr_equal(buf, "-b-"));
}

TEST(views_zero_and_one) {
    char buf[64] = "X";
    str_t one[1];
    one[0] = S("only");
    EXPECT(str_join(buf, sizeof(buf), NULL, 0, S(",")) == true);
    EXPECT(cstr_equal(buf, ""));
    EXPECT(str_join(buf, sizeof(buf), one, 1, S(",")) == true);
    EXPECT(cstr_equal(buf, "only"));
}

TEST(views_zero_byte) {
    static const char zero[3] = { 'a', '\0', 'b' };
    char buf[8] = "xxxxxxx";
    str_t parts[2];
    parts[0] = str_from(zero, 3);
    parts[1] = S("c");
    EXPECT(str_join(buf, sizeof(buf), parts, 2, S(",")) == true);
    EXPECT(str_equal(str_from(buf, 6), str_from("a\0b,c", 6)));
}

TEST(views_room) {
    char buf[8] = {0};
    str_t parts[2];
    parts[0] = S("ab");
    parts[1] = S("cd");
    EXPECT(str_join(buf, 6, parts, 2, S("-")) == true);     /* "ab-cd" + '\0' */
    EXPECT(cstr_equal(buf, "ab-cd"));

    EXPECT(str_join(buf, 5, parts, 2, S("-")) == false);    /* a byte short */
    EXPECT(buf[0] == '\0');
    EXPECT(str_join(buf, 3, parts, 2, S("-")) == false);    /* the separator */
    EXPECT(str_join(buf, 2, parts, 2, S("-")) == false);    /* the first part */
    EXPECT(str_join(buf, 1, parts, 0, S("-")) == true);
}

/* Lengths whose sum passes usize: refused before a byte is read, so the
 * views can lie about theirs here. */
TEST(views_no_wrap) {
    char buf[8] = {0};
    str_t parts[2];
    parts[0] = S("ab");
    parts[1] = S("c");
    parts[1].len = CANON_USIZE_MAX - 1u;
    EXPECT(str_join(buf, sizeof(buf), parts, 2, S("-")) == false);
    EXPECT(buf[0] == '\0');
    parts[1].len = CANON_USIZE_MAX;
    EXPECT(str_join(buf, sizeof(buf), parts, 2, str_empty()) == false);
}

/* What str_rejoin did, with nine parameters: one delimiter for another */
TEST(split_then_join) {
    static str_t parts[8];
    char buf[32] = {0};
    result_usize_Error r = str_split(S(",a,,bc,d,"), ',', parts, 8);
    EXPECT(result_usize_Error_is_ok(r));
    EXPECT(str_join(buf, sizeof(buf), parts, result_usize_Error_unwrap(r), S(" -> ")) == true);
    EXPECT(cstr_equal(buf, "a -> bc -> d"));

    r = str_split_keep_empty(S(",a,,bc,"), ',', parts, 8);
    EXPECT(result_usize_Error_is_ok(r));
    EXPECT(str_join(buf, sizeof(buf), parts, result_usize_Error_unwrap(r), S(";")) == true);
    EXPECT(cstr_equal(buf, ";a;;bc;"));
}

/* =========================================================================
 * Separators longer than the room, and what lies in dest (VERIFY-385)
 * ====================================================================== */

/* A separator that does not fit where a part before it did: refused, and no
 * byte past the size written. */
TEST(join_long_separator) {
    char buf[16];
    str_t views[2];
    const char* texts[2];
    usize size;

    views[0] = S("abcd");  views[1] = S("c");
    texts[0] = "abcd";     texts[1] = "c";
    for (size = 1; size <= 12u; size++) {               /* 4 + 6 + 1 and '\0' */
        memset(buf, '#', sizeof(buf));
        EXPECT(str_join(buf, size, views, 2, S("<sep->")) == (size == 12u));
        EXPECT(cstr_equal(buf, (size == 12u) ? "abcd<sep->c" : ""));
        EXPECT(buf[size] == '#' && buf[15] == '#');
        memset(buf, '#', sizeof(buf));
        EXPECT(cstr_join(buf, size, texts, 2, "<sep->") == (size == 12u));
        EXPECT(cstr_equal(buf, (size == 12u) ? "abcd<sep->c" : ""));
        EXPECT(buf[size] == '#' && buf[15] == '#');
    }

    /* with an empty part after it, which needs no room of its own */
    texts[0] = "ab";  texts[1] = "";
    memset(buf, '#', sizeof(buf));
    EXPECT(!cstr_join(buf, 4, texts, 2, "<sep->"));
    EXPECT(buf[0] == '\0' && buf[4] == '#');
}

/* A part or a separator in dest would be read after it was written over. */
TEST(join_from_dest_refused) {
    static char buf[32];
    static str_t views[2];
    static const char* texts[2];
    memcpy(buf, "abcdef", 7);
    views[0] = S("x");  views[1] = str_from(&buf[2], 3);
    texts[0] = "x";     texts[1] = &buf[2];
    EXPECT_FIRES((void)str_join(buf, sizeof(buf), views, 2, S("-")), "str_join: a part lies in dest");
    EXPECT_FIRES((void)cstr_join(buf, sizeof(buf), texts, 2, "-"),   "cstr_join: a part lies in dest");
    views[1] = S("y");  texts[1] = "y";
    EXPECT_FIRES((void)str_join(buf, sizeof(buf), views, 2, str_from(&buf[4], 2)), "str_join: sep lies in dest");
    EXPECT_FIRES((void)cstr_join(buf, sizeof(buf), texts, 2, &buf[4]),             "cstr_join: sep lies in dest");

    /* beside dest, in the same array: joined */
    memcpy(&buf[16], "pq", 3);
    views[0] = str_from(&buf[16], 2);  texts[0] = &buf[16];
    EXPECT(str_join(buf, 16, views, 2, S("-")) && cstr_equal(buf, "pq-y"));
    EXPECT(cstr_join(buf, 16, texts, 2, "-") && cstr_equal(buf, "pq-y"));
}

/* Lengths whose sum passes usize, where a program can have them, at 32 bits:
 * one text of 65536 bytes 65536 times is 4 GB, 0 and the '\0' in a u32.
 * Refused; before VERIFY-385 a block of a few bytes was allocated for it. */
#if (CANON_USIZE_MAX == 0xFFFFFFFFu) && (defined(__linux__) || defined(_WIN32))
#define LENGTHS_CAN_WRAP
TEST(alloc_join_lengths_that_wrap) {
    static char text[65537];
    static const char* parts[65537];
    usize i;
    memset(text, 'x', 65536);
    for (i = 0; i < 65537u; i++) { parts[i] = (i < 65536u) ? text : ""; }
    EXPECT(!option_charp_is_some(cstr_alloc_join(parts, 65537u, NULL)));    /* the parts      */
    for (i = 0; i < 65537u; i++) { parts[i] = ""; }
    EXPECT(!option_charp_is_some(cstr_alloc_join(parts, 65537u, text)));    /* the separators */
}
#endif

/* =========================================================================
 * Buffers of every size, and texts at every place (VERIFY-403)
 * ====================================================================== */

TEST(join_each_size) {
    static const char* const texts[3] = { "ab", "", "c" };
    str_t views[3];
    usize i;
    usize size;
    for (i = 0; i < 3u; i++) { views[i] = str_from_cstr(texts[i]); }
    for (size = 1; size <= 12u; size++) {
        const char* const want = (size > 7u) ? "ab, , c" : "";
        char one[14];
        char two[14];
        memset(one, '#', sizeof(one));
        memset(two, '#', sizeof(two));
        EXPECT(cstr_join(one, size, texts, 3, ", ") == (size > 7u));
        EXPECT(str_join(two, size, views, 3, str_from_cstr(", ")) == (size > 7u));
        EXPECT(strcmp(one, want) == 0 && strcmp(two, want) == 0);
        for (i = size; i < sizeof(one); i++) { EXPECT(one[i] == '#' && two[i] == '#'); }
    }
}

/* No parts: "", and no array is asked for. */
TEST(join_no_array) {
    char buf[4] = "xyz";
    option_charp made;
    EXPECT(cstr_join(buf, sizeof(buf), NULL, 0, ",") && buf[0] == '\0');
    buf[0] = 'x';
    EXPECT(str_join(buf, sizeof(buf), NULL, 0, str_from_cstr(",")) && buf[0] == '\0');
    made = cstr_alloc_join(NULL, 0, ",");
    EXPECT(option_charp_is_some(made) && cstr_equal(option_charp_unwrap_or(made, NULL), ""));
    cstr_free(option_charp_unwrap_or(made, NULL));
}

/* A part or the separator, "p", at each place of a buffer whose bytes 8 to 11
 * are dest: refused where it or its '\0' is one of them, a view where its two
 * bytes are; anywhere else joined. */
TEST(join_anywhere) {
    static char area[24];
    static const char* texts[2];
    static str_t views[2];
    static const char* sep;
    static usize at;
    static int part;
    static bool apart;
    for (at = 0; at <= 22u; at++) {
        apart = (at < 7u) || (at > 11u);
        for (part = 0; part < 3; part++) {                      /* 2: the separator */
            sep = (part == 2) ? &area[at] : "s";
            memset(area, '#', sizeof(area));
            area[at] = 'p';
            area[at + 1u] = '\0';
            texts[0] = (part == 0) ? &area[at] : "q";
            texts[1] = (part == 1) ? &area[at] : "r";
            if (apart) {
                EXPECT(cstr_join(&area[8], 4, texts, 2, sep));
                EXPECT(memcmp(&area[8], (part == 0) ? "psr" : ((part == 1) ? "qsp" : "qpr"), 4) == 0);
            } else {
                EXPECT_FIRES((void)cstr_join(&area[8], 4, texts, 2, sep),
                             (part == 2) ? "cstr_join: sep lies in dest" : "cstr_join: a part lies in dest");
            }
        }
        memset(area, '#', sizeof(area));
        area[at] = 'p';
        views[0] = str_from(&area[at], 2);
        views[1] = str_from_cstr("");
        if (apart) {
            EXPECT(str_join(&area[8], 4, views, 1, str_empty()));
            EXPECT(memcmp(&area[8], "p#", 3) == 0);
        } else {
            EXPECT_FIRES((void)str_join(&area[8], 4, views, 1, str_empty()), "str_join: a part lies in dest");
        }
        memset(area, '#', sizeof(area));
        area[at] = 'p';
        views[0] = str_from_cstr("");
        if (apart) {
            EXPECT(str_join(&area[8], 4, views, 2, str_from(&area[at], 2)));
            EXPECT(memcmp(&area[8], "p#", 3) == 0);
        } else {
            EXPECT_FIRES((void)str_join(&area[8], 4, views, 2, str_from(&area[at], 2)), "str_join: sep lies in dest");
        }
    }
}

/* =========================================================================
 * Entry points
 * ====================================================================== */

#ifdef CANON_FUZZING

int LLVMFuzzerTestOneInput(const unsigned char *data, size_t size) {
    static str_t parts[256];
    char joined[256];
    char again[256];
    const str_t s = str_from((const char*)data, size);
    result_usize_Error r;

    if (size == 0 || size > 250) return 0;

    /* Split with every part kept and joined with the same delimiter: the
     * bytes given, if there is room for them and only then */
    r = str_split_keep_empty(s, ',', parts, 256);
    if (result_usize_Error_is_err(r)) __builtin_trap();
    if (!str_join(joined, sizeof(joined), parts, result_usize_Error_unwrap(r),
                  str_from_cstr(","))) __builtin_trap();
    if (!str_equal(str_from(joined, size), s)) __builtin_trap();
    if (joined[size] != '\0') __builtin_trap();
    if (str_join(joined, size, parts, result_usize_Error_unwrap(r),
                 str_from_cstr(","))) __builtin_trap();
    if (joined[0] != '\0') __builtin_trap();

    /* C strings: the first bytes, up to a zero, twice */
    {
        const char* two[2];
        usize len;
        memcpy(joined, data, size);
        joined[size] = '\0';
        len = cstr_len(joined);
        two[0] = joined;
        two[1] = joined;
        if (cstr_join(again, sizeof(again), two, 2, "::") != ((2u * len) + 3u <= sizeof(again))) {
            __builtin_trap();
        }
        if ((2u * len) + 3u <= sizeof(again)) {
            if (cstr_len(again) != (2u * len) + 2u) __builtin_trap();
            if (!cstr_ends_with(again, joined)) __builtin_trap();
        } else if (again[0] != '\0') {
            __builtin_trap();
        }
    }

    return 0;
}

#else

/* No place, no room or no parts, for each function that joins, by message. */
TEST(contracts_fire) {
    static char              out[8];
    static str_t             parts[1];
    static const char*       texts[1];
    static const char* const* no_texts;
    parts[0] = S("a");
    texts[0] = "a";
    no_texts = FIRES_NULL(const char* const*);
    EXPECT_FIRES((void)str_join(FIRES_NULL(char*), 8u, parts, 1u, S("-")), "str_join: dest is NULL");
    EXPECT_FIRES((void)str_join(out, FIRES_ZERO, parts, 1u, S("-")),       "str_join: dest_size is 0");
    EXPECT_FIRES((void)str_join(out, sizeof(out), FIRES_NULL(str_t*), 1u, S("-")), "str_join: parts is NULL");
    EXPECT_FIRES((void)cstr_join(FIRES_NULL(char*), 8u, texts, 1u, "-"),   "cstr_join: dest is NULL");
    EXPECT_FIRES((void)cstr_join(out, FIRES_ZERO, texts, 1u, "-"),         "cstr_join: dest_size is 0");
    EXPECT_FIRES((void)cstr_join(out, sizeof(out), no_texts, 1u, "-"),     "cstr_join: parts is NULL");
    EXPECT_FIRES((void)cstr_alloc_join(no_texts, 1u, "-"),                 "cstr_alloc_join: parts is NULL");
}

int main(void) {
    /* cstr_join */
    RUN(join_basic);
    RUN(join_comma_sep);
    RUN(join_no_sep);
    RUN(join_null_sep);
    RUN(join_single);
    RUN(join_zero_count);
    RUN(join_empty_parts);
    RUN(join_all_empty);
    RUN(join_overflow);
    RUN(join_exact_fit);
    RUN(join_one_byte_short);
    RUN(join_null_element);

    /* cstr_alloc_join */
    RUN(alloc_join_basic);
    RUN(alloc_join_multi_sep);
    RUN(alloc_join_zero);
    RUN(alloc_join_null_element);
    RUN(alloc_join_null_sep);

    RUN(alloc_no_memory);

    /* str_join */
    RUN(views_basic);
    RUN(views_no_separator);
    RUN(views_empty_parts);
    RUN(views_zero_and_one);
    RUN(views_zero_byte);
    RUN(views_room);
    RUN(views_no_wrap);
    RUN(join_long_separator);
    RUN(join_from_dest_refused);
    RUN(join_each_size);
    RUN(join_no_array);
    RUN(join_anywhere);
#ifdef LENGTHS_CAN_WRAP
    RUN(alloc_join_lengths_that_wrap);
#endif
    RUN(split_then_join);
    RUN(contracts_fire);

    printf("\nstr_join_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}

#endif /* CANON_FUZZING */
