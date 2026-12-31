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
 * @file slice_test.c
 * @brief Tests for slice.h — non-owning views into contiguous memory
 *
 * Covers:
 *   - bytes_t: from, empty, is_empty, at, equal, slice, take, skip
 *   - cbytes_t: from, empty, bytes_as_const, is_empty, at, slice, take, skip
 *   - str_t: from, from_cstr, empty, is_empty, equal,
 *            starts_with, ends_with, slice, take, skip, as_bytes
 *   - DEFINE_SLICE(T): from, empty, len, is_empty, get, get_unchecked,
 *                      at, first, last, slice, take, skip,
 *                      as_bytes, as_cbytes
 *
 * MC/DC discipline:
 *   Tests that target a specific subcondition of a compound boolean
 *   (`!ptr || cond`, `ptr && cond`, etc.) are named and commented to
 *   make clear which branch they isolate. Branches reachable only
 *   through direct struct construction that bypasses the constructor
 *   contract are documented in MCDC-002 in docs/deviations.md.
 *
 * Fuzz entry point (CANON_FUZZING):
 *   - Feeds random offsets and lengths into bytes_t / str_t / slice_i32
 *     operations. Verifies no crash and returned pointers stay within
 *     backing buffers.
 */

#define CANON_CONTRACT_IMPL
#include "core/slice.h"

#include <stdio.h>
#include <string.h>

#include "test/support/fires.h"

/* ── Generate typed slice for i32 (used by both unit and fuzz builds) ────── */

DEFINE_SLICE(i32)

/* ══════════════════════════════════════════════════════════════════════════
   Unit test build
   ══════════════════════════════════════════════════════════════════════════ */

#ifndef CANON_FUZZING

static int g_failed = 0;

#define EXPECT(cond)                                             \
    do {                                                         \
        if (!(cond)) {                                           \
            fprintf(stderr, "FAIL %s:%d  %s\n",                 \
                    __FILE__, __LINE__, #cond);                  \
            g_failed++;                                          \
        }                                                        \
    } while (0)

#define EXPECT_NOT_NULL(ptr)                                     \
    do {                                                         \
        if ((ptr) == NULL) {                                     \
            fprintf(stderr, "FAIL %s:%d  %s != NULL\n",         \
                    __FILE__, __LINE__, #ptr);                   \
            g_failed++;                                          \
            return;                                              \
        }                                                        \
    } while (0)

/* ── bytes_t — construction ──────────────────────────────────────────────── */

static void test_bytes_from_basic(void)
{
    u8      buf[8] = {1,2,3,4,5,6,7,8};
    bytes_t b      = bytes_from(buf, 8);
    EXPECT(b.ptr == buf);
    EXPECT(b.len == 8);
}

static void test_bytes_from_zero_len(void)
{
    u8      buf[4] = {0};
    bytes_t b      = bytes_from(buf, 0);
    EXPECT(b.ptr == buf);
    EXPECT(b.len == 0);
}

static void test_bytes_from_null_zero_len(void)
{
    bytes_t b = bytes_from(NULL, 0);
    EXPECT(b.ptr == NULL);
    EXPECT(b.len == 0);
}

static void test_bytes_empty(void)
{
    bytes_t b = bytes_empty();
    EXPECT(b.ptr == NULL);
    EXPECT(b.len == 0);
}

/* ── bytes_t — queries ───────────────────────────────────────────────────── */

static void test_bytes_is_empty_true(void)
{
    bytes_t b = bytes_empty();
    EXPECT(bytes_is_empty(b));
}

static void test_bytes_is_empty_false(void)
{
    u8      buf[4] = {0};
    bytes_t b      = bytes_from(buf, 4);
    EXPECT(!bytes_is_empty(b));
}

static void test_bytes_at_valid(void)
{
    u8      buf[4] = {10,20,30,40};
    bytes_t b      = bytes_from(buf, 4);
    u8*     p      = bytes_at(b, 2);
    EXPECT_NOT_NULL(p);
    EXPECT(*p == 30);
}

static void test_bytes_at_oob(void)
{
    u8      buf[4] = {0};
    bytes_t b      = bytes_from(buf, 4);
    EXPECT(bytes_at(b, 4)  == NULL);
    EXPECT(bytes_at(b, 99) == NULL);
}

static void test_bytes_at_empty_slice(void)
{
    /* bytes_empty() has ptr==NULL AND len==0 — both subconditions of
     * the early return are simultaneously true. The non-NULL OOB case
     * is independently exercised by test_bytes_at_oob above. */
    bytes_t b = bytes_empty();
    EXPECT(bytes_at(b, 0) == NULL);
}

static void test_bytes_equal_identical(void)
{
    u8      a[4] = {1,2,3,4};
    u8      b[4] = {1,2,3,4};
    bytes_t ba   = bytes_from(a, 4);
    bytes_t bb   = bytes_from(b, 4);
    EXPECT(bytes_equal(ba, bb));
}

static void test_bytes_equal_different(void)
{
    u8      a[4] = {1,2,3,4};
    u8      b[4] = {1,2,3,5};
    bytes_t ba   = bytes_from(a, 4);
    bytes_t bb   = bytes_from(b, 4);
    EXPECT(!bytes_equal(ba, bb));
}

static void test_bytes_equal_different_lengths(void)
{
    u8      a[4] = {1,2,3,4};
    u8      b[3] = {1,2,3};
    bytes_t ba   = bytes_from(a, 4);
    bytes_t bb   = bytes_from(b, 3);
    EXPECT(!bytes_equal(ba, bb));
}

static void test_bytes_equal_same_pointer(void)
{
    u8      buf[4] = {1,2,3,4};
    bytes_t b      = bytes_from(buf, 4);
    EXPECT(bytes_equal(b, b));
}

static void test_bytes_equal_same_null_pointer(void)
{
    /* Both slices have ptr==NULL, so the a.ptr==b.ptr fast path fires
     * before the length comparison ever runs. This test exercises the
     * same-pointer branch with NULL specifically.
     * For zero-length equality through distinct pointers, see
     * test_bytes_equal_zero_len_distinct_ptrs below. */
    bytes_t a = bytes_empty();
    bytes_t b = bytes_empty();
    EXPECT(bytes_equal(a, b));
}

static void test_bytes_equal_zero_len_distinct_ptrs(void)
{
    /* Two zero-length slices over different non-NULL backing buffers.
     * Same-pointer fast path does not fire (different ptrs).
     * Length-mismatch path does not fire (both 0).
     * `!a.ptr || !b.ptr` is false (both non-NULL).
     * Returns at the zero-length check, before memcmp (VERIFY-039 G17). */
    u8      buf_a[1] = {0};
    u8      buf_b[1] = {0};
    bytes_t a        = bytes_from(buf_a, 0);
    bytes_t b        = bytes_from(buf_b, 0);
    EXPECT(a.ptr != b.ptr);   /* precondition of the test */
    EXPECT(bytes_equal(a, b));
}

static void test_bytes_equal_one_null_distinct_ptrs(void)
{
    /* Equal lengths (both 0), distinct ptrs (one NULL, one non-NULL).
     * Same-pointer fast path does not fire (NULL != buf).
     * Length check does not fire (both 0).
     * `!a.ptr || !b.ptr` IS true (one side is NULL), each side in turn.
     * bytes_empty() and bytes_from(buf, 0) are both empty views, and two
     * empty views are equal wherever they point (VERIFY-225). */
    u8      buf[1] = {0};
    bytes_t a      = bytes_empty();          /* {NULL, 0} */
    bytes_t b      = bytes_from(buf, 0);     /* {buf,  0} */
    EXPECT(bytes_equal(a, b));
    EXPECT(bytes_equal(b, a));                /* commutative across the OR */
}

static void test_bytes_equal_null_with_length(void)
{
    /* A NULL pointer with a length is no view (bytes_invariant), built
     * here by hand as no constructor builds it: it equals no view of the
     * same length at another pointer, in either order, and the guard
     * returns before memcmp (VERIFY-225). */
    u8      buf[3]    = {0, 0, 0};
    bytes_t malformed = { NULL, 3u };
    bytes_t b         = bytes_from(buf, 3);
    EXPECT(!bytes_equal(malformed, b));
    EXPECT(!bytes_equal(b, malformed));
}

/* ── bytes_t — slicing ───────────────────────────────────────────────────── */

static void test_bytes_slice_basic(void)
{
    u8      buf[8] = {0,1,2,3,4,5,6,7};
    bytes_t b      = bytes_from(buf, 8);
    bytes_t s      = bytes_slice(b, 2, 5);
    EXPECT(s.len == 3);
    EXPECT(s.ptr == buf + 2);
}

static void test_bytes_slice_clamp_end(void)
{
    u8      buf[4] = {0,1,2,3};
    bytes_t b      = bytes_from(buf, 4);
    bytes_t s      = bytes_slice(b, 1, 100);
    EXPECT(s.len == 3);
}

static void test_bytes_slice_empty_range(void)
{
    u8      buf[4] = {0};
    bytes_t b      = bytes_from(buf, 4);
    bytes_t s      = bytes_slice(b, 2, 2);
    EXPECT(bytes_is_empty(s));
}

static void test_bytes_slice_oob_start(void)
{
    u8      buf[4] = {0};
    bytes_t b      = bytes_from(buf, 4);
    bytes_t s      = bytes_slice(b, 10, 20);
    EXPECT(bytes_is_empty(s));
}

static void test_bytes_take(void)
{
    u8      buf[8] = {0,1,2,3,4,5,6,7};
    bytes_t b      = bytes_from(buf, 8);
    bytes_t t      = bytes_take(b, 3);
    EXPECT(t.len == 3);
    EXPECT(t.ptr == buf);
}

static void test_bytes_skip(void)
{
    u8      buf[8] = {0,1,2,3,4,5,6,7};
    bytes_t b      = bytes_from(buf, 8);
    bytes_t s      = bytes_skip(b, 3);
    EXPECT(s.len == 5);
    EXPECT(s.ptr == buf + 3);
}

static void test_bytes_skip_all(void)
{
    u8      buf[4] = {0};
    bytes_t b      = bytes_from(buf, 4);
    bytes_t s      = bytes_skip(b, 4);
    EXPECT(bytes_is_empty(s));
}

/* ── cbytes_t ────────────────────────────────────────────────────────────── */

static void test_cbytes_from_basic(void)
{
    u8       buf[4] = {1,2,3,4};
    cbytes_t c      = cbytes_from(buf, 4);
    EXPECT(c.ptr == buf);
    EXPECT(c.len == 4);
}

static void test_cbytes_from_null_zero_len(void)
{
    /* Branch parity with test_bytes_from_null_zero_len.
     * Exercises the `ptr != NULL` false, `len == 0` true side of the
     * cbytes_from contract. */
    cbytes_t c = cbytes_from(NULL, 0);
    EXPECT(c.ptr == NULL);
    EXPECT(c.len == 0);
}

static void test_cbytes_empty(void)
{
    cbytes_t c = cbytes_empty();
    EXPECT(c.ptr == NULL);
    EXPECT(c.len == 0);
}

static void test_bytes_as_const(void)
{
    u8       buf[4] = {1,2,3,4};
    bytes_t  b      = bytes_from(buf, 4);
    cbytes_t c      = bytes_as_const(b);
    EXPECT(c.ptr == buf);
    EXPECT(c.len == 4);
}

/* ── cbytes_t — queries and slicing (VERIFY-400) ─────────────────────────── */

static void test_cbytes_is_empty_true(void)
{
    cbytes_t b = cbytes_empty();
    EXPECT(cbytes_is_empty(b));
}

static void test_cbytes_is_empty_false(void)
{
    const u8     buf[4] = {0};
    cbytes_t b      = cbytes_from(buf, 4);
    EXPECT(!cbytes_is_empty(b));
}

static void test_cbytes_at_valid(void)
{
    const u8     buf[4] = {10,20,30,40};
    cbytes_t b      = cbytes_from(buf, 4);
    const u8* p    = cbytes_at(b, 2);
    EXPECT_NOT_NULL(p);
    EXPECT(*p == 30);
}

static void test_cbytes_at_oob(void)
{
    const u8     buf[4] = {0};
    cbytes_t b      = cbytes_from(buf, 4);
    EXPECT(cbytes_at(b, 4)  == NULL);
    EXPECT(cbytes_at(b, 99) == NULL);
}

static void test_cbytes_at_empty_slice(void)
{
    /* cbytes_empty() has ptr==NULL AND len==0 — both subconditions of
     * the early return are simultaneously true. The non-NULL OOB case
     * is independently exercised by test_cbytes_at_oob above. */
    cbytes_t b = cbytes_empty();
    EXPECT(cbytes_at(b, 0) == NULL);
}

static void test_cbytes_slice_basic(void)
{
    const u8     buf[8] = {0,1,2,3,4,5,6,7};
    cbytes_t b      = cbytes_from(buf, 8);
    cbytes_t s      = cbytes_slice(b, 2, 5);
    EXPECT(s.len == 3);
    EXPECT(s.ptr == buf + 2);
}

static void test_cbytes_slice_clamp_end(void)
{
    const u8     buf[4] = {0,1,2,3};
    cbytes_t b      = cbytes_from(buf, 4);
    cbytes_t s      = cbytes_slice(b, 1, 100);
    EXPECT(s.len == 3);
}

static void test_cbytes_slice_empty_range(void)
{
    const u8     buf[4] = {0};
    cbytes_t b      = cbytes_from(buf, 4);
    cbytes_t s      = cbytes_slice(b, 2, 2);
    EXPECT(cbytes_is_empty(s));
}

static void test_cbytes_slice_oob_start(void)
{
    const u8     buf[4] = {0};
    cbytes_t b      = cbytes_from(buf, 4);
    cbytes_t s      = cbytes_slice(b, 10, 20);
    EXPECT(cbytes_is_empty(s));
}

static void test_cbytes_take(void)
{
    const u8     buf[8] = {0,1,2,3,4,5,6,7};
    cbytes_t b      = cbytes_from(buf, 8);
    cbytes_t t      = cbytes_take(b, 3);
    EXPECT(t.len == 3);
    EXPECT(t.ptr == buf);
}

static void test_cbytes_skip(void)
{
    const u8     buf[8] = {0,1,2,3,4,5,6,7};
    cbytes_t b      = cbytes_from(buf, 8);
    cbytes_t s      = cbytes_skip(b, 3);
    EXPECT(s.len == 5);
    EXPECT(s.ptr == buf + 3);
}

static void test_cbytes_skip_all(void)
{
    const u8     buf[4] = {0};
    cbytes_t b      = cbytes_from(buf, 4);
    cbytes_t s      = cbytes_skip(b, 4);
    EXPECT(cbytes_is_empty(s));
}

/* More than there is, nothing, and of a view with no buffer */
static void test_cbytes_take_limits(void)
{
    const u8 buf[4] = {0,1,2,3};
    cbytes_t b      = cbytes_from(buf, 4);
    EXPECT(cbytes_take(b, 4).len == 4);
    EXPECT(cbytes_take(b, 99).len == 4);
    EXPECT(cbytes_take(b, 99).ptr == buf);
    EXPECT(cbytes_is_empty(cbytes_take(b, 0)));
    EXPECT(cbytes_is_empty(cbytes_take(cbytes_empty(), 3)));
    EXPECT(cbytes_is_empty(cbytes_skip(cbytes_empty(), 0)));
    EXPECT(cbytes_skip(b, 0).len == 4);
}

/* A view of a constant, cut in two and put together: no byte lost */
static void test_cbytes_halves(void)
{
    static const char text[] = "header:body";
    cbytes_t whole = cbytes_from(text, sizeof text - 1u);
    cbytes_t head  = cbytes_take(whole, 7u);
    cbytes_t rest  = cbytes_skip(whole, 7u);
    EXPECT(head.len + rest.len == whole.len);
    EXPECT(head.ptr + head.len == rest.ptr);
    EXPECT(memcmp(rest.ptr, "body", rest.len) == 0);
    EXPECT_NOT_NULL(cbytes_at(rest, 3u));
    EXPECT(*cbytes_at(rest, 3u) == (u8)'y');
}

/* A view of nothing, {NULL, 0}, gives a view of nothing however it is cut:
 * the check of the pointer that MCDC-002 had taken for unreachable */
static void test_empty_views_cut(void)
{
    EXPECT(bytes_is_empty(bytes_slice(bytes_empty(), 0, 1)));
    EXPECT(bytes_is_empty(bytes_skip(bytes_empty(), 0)));
    EXPECT(cbytes_is_empty(cbytes_slice(cbytes_empty(), 0, 1)));
    EXPECT(str_is_empty(str_slice(str_empty(), 0, 1)));
    EXPECT(str_is_empty(str_skip(str_empty(), 0)));
}

/* A cut whose end is before its start, and a skip of more than there is: a view
 * of nothing, {NULL, 0}, as each contract says, and not one of a length that
 * wrapped. So does a cut that starts where the view ends. */
static void test_cut_past_the_end(void)
{
    u8              buf[4]  = {0, 1, 2, 3};
    i32             arr[4]  = {0, 1, 2, 3};
    const bytes_t   b       = bytes_from(buf, 4);
    const cbytes_t  c       = cbytes_from(buf, 4);
    const str_t     s       = str_from("abcd", 4);
    const slice_i32 v       = slice_i32_from(arr, 4);
    EXPECT(bytes_slice(b, 3, 1).ptr      == NULL && bytes_slice(b, 3, 1).len      == 0u);
    EXPECT(bytes_slice(b, 2, 2).ptr      == NULL && bytes_slice(b, 4, 9).ptr      == NULL);
    EXPECT(bytes_skip(b, 9).ptr          == NULL && bytes_skip(b, 9).len          == 0u);
    EXPECT(bytes_skip(b, 4).ptr          == NULL);
    EXPECT(cbytes_slice(c, 3, 1).ptr     == NULL && cbytes_slice(c, 3, 1).len     == 0u);
    EXPECT(cbytes_slice(c, 2, 2).ptr     == NULL && cbytes_slice(c, 4, 9).ptr     == NULL);
    EXPECT(cbytes_skip(c, 9).ptr         == NULL && cbytes_skip(c, 9).len         == 0u);
    EXPECT(cbytes_skip(c, 4).ptr         == NULL);
    EXPECT(str_slice(s, 3, 1).ptr        == NULL && str_slice(s, 3, 1).len        == 0u);
    EXPECT(str_slice(s, 2, 2).ptr        == NULL && str_slice(s, 4, 9).ptr        == NULL);
    EXPECT(str_skip(s, 9).ptr            == NULL && str_skip(s, 9).len            == 0u);
    EXPECT(str_skip(s, 4).ptr            == NULL);
    EXPECT(slice_i32_slice(v, 3, 1).ptr  == NULL && slice_i32_slice(v, 3, 1).len  == 0u);
    EXPECT(slice_i32_slice(v, 2, 2).ptr  == NULL && slice_i32_slice(v, 4, 9).ptr  == NULL);
    EXPECT(slice_i32_skip(v, 9).ptr      == NULL && slice_i32_skip(v, 9).len      == 0u);
    EXPECT(slice_i32_skip(v, 4).ptr      == NULL);
}

/* One byte, or one item, is compared, given and tested as many are. */
static void test_views_of_one(void)
{
    u8              x[1] = {1};
    u8              y[1] = {2};
    i32             n[1] = {7};
    i32             got  = 0;
    const slice_i32 v    = slice_i32_from(n, 1);
    EXPECT(!bytes_equal(bytes_from(x, 1), bytes_from(y, 1)));
    EXPECT(!str_equal(str_from("a", 1), str_from("b", 1)));
    EXPECT(!str_starts_with(str_from("abc", 3), str_from("b", 1)));
    EXPECT(!str_ends_with(str_from("abc", 3), str_from("b", 1)));
    EXPECT(slice_i32_first(v) == n && slice_i32_last(v) == n);
    EXPECT(slice_i32_get(v, 0, &got) && got == 7);
    EXPECT(!slice_i32_get(v, 1, &got));
}

/* A prefix or a suffix longer than the text, which goes on in memory as the
 * longer one does: the view ends where its length says. The whole text is its
 * own prefix and suffix, and a text with no address has no byte to compare. */
static void test_longer_than_the_view(void)
{
    static const char hello[] = "hello";
    const str_t       whole   = str_from(hello, 5);
    const str_t       nothing = str_from(hello, 0);
    u8                b       = 0;
    EXPECT(!str_starts_with(str_from(hello, 3), whole));
    EXPECT(!str_ends_with(str_from(hello + 2, 3), whole));
    EXPECT(str_starts_with(whole, whole) && str_ends_with(whole, whole));
    EXPECT(str_starts_with(str_empty(), nothing) && str_ends_with(str_empty(), nothing));
    EXPECT(!bytes_equal(bytes_empty(), bytes_from(&b, 1)));
}

/* ── str_t — construction ────────────────────────────────────────────────── */

static void test_str_from_basic(void)
{
    str_t s = str_from("hello", 5);
    EXPECT(s.len == 5);
    EXPECT(s.ptr[0] == 'h');
}

static void test_str_from_null_zero_len(void)
{
    /* Branch parity with test_bytes_from_null_zero_len.
     * Exercises `ptr != NULL` false, `len == 0` true side of str_from. */
    str_t s = str_from(NULL, 0);
    EXPECT(s.ptr == NULL);
    EXPECT(s.len == 0);
}

static void test_str_from_cstr(void)
{
    str_t s = str_from_cstr("hello");
    EXPECT(s.len == 5);
    EXPECT(s.ptr != NULL);
}

static void test_str_from_cstr_null(void)
{
    str_t s = str_from_cstr(NULL);
    EXPECT(s.ptr == NULL);
    EXPECT(s.len == 0);
}

static void test_str_empty(void)
{
    str_t s = str_empty();
    EXPECT(s.ptr == NULL);
    EXPECT(s.len == 0);
}

/* ── str_t — queries ─────────────────────────────────────────────────────── */

static void test_str_is_empty_true(void)
{
    str_t s = str_empty();
    EXPECT(str_is_empty(s));
}

static void test_str_is_empty_false(void)
{
    str_t s = str_from_cstr("hi");
    EXPECT(!str_is_empty(s));
}

static void test_str_equal_identical(void)
{
    str_t a = str_from_cstr("hello");
    str_t b = str_from_cstr("hello");
    EXPECT(str_equal(a, b));
}

static void test_str_equal_same_pointer(void)
{
    /* Aliased ptr ensures a.ptr == b.ptr regardless of literal-dedup
     * behavior. Isolates the same-pointer fast path with non-NULL ptr. */
    static const char buf[] = "hello";
    str_t a = str_from(buf, 5);
    str_t b = str_from(buf, 5);
    EXPECT(a.ptr == b.ptr);
    EXPECT(str_equal(a, b));
}

static void test_str_equal_different(void)
{
    str_t a = str_from_cstr("hello");
    str_t b = str_from_cstr("world");
    EXPECT(!str_equal(a, b));
}

static void test_str_equal_different_lengths(void)
{
    str_t a = str_from_cstr("hi");
    str_t b = str_from_cstr("hi!");
    EXPECT(!str_equal(a, b));
}

static void test_str_equal_both_empty(void)
{
    /* Both NULL — same-pointer fast path. See bytes_equal_same_null_pointer
     * for the corresponding bytes_t case. */
    str_t a = str_empty();
    str_t b = str_empty();
    EXPECT(str_equal(a, b));
}

static void test_str_equal_zero_len_distinct_ptrs(void)
{
    /* Two zero-length views over different non-NULL buffers: equal
     * lengths, distinct non-NULL pointers, so str_equal returns at its
     * zero-length check, before memcmp (VERIFY-039 G17). The str_t
     * counterpart of test_bytes_equal_zero_len_distinct_ptrs. */
    static const char buf_a[] = "a";
    static const char buf_b[] = "b";
    str_t a = str_from(buf_a, 0);
    str_t b = str_from(buf_b, 0);
    EXPECT(a.ptr != b.ptr);   /* precondition of the test */
    EXPECT(str_equal(a, b));
}

static void test_str_equal_one_null(void)
{
    /* Equal lengths (0), one NULL ptr, one non-NULL ptr.
     * Same-pointer fast path does not fire.
     * `!a.ptr || !b.ptr` IS true, each side in turn.
     * Two empty views, equal wherever they point (VERIFY-225); the
     * str_t counterpart of test_bytes_equal_one_null_distinct_ptrs. */
    static const char buf[] = "x";
    str_t a = str_empty();
    str_t b = str_from(buf, 0);
    EXPECT(str_equal(a, b));
    EXPECT(str_equal(b, a));
    EXPECT(str_equal(str_empty(), str_from_cstr("")));
}

static void test_str_equal_null_with_length(void)
{
    /* A NULL pointer with a length is no view (str_invariant), built here
     * by hand: it equals no view of the same length at another pointer,
     * in either order, before memcmp (VERIFY-225). The str_t counterpart
     * of test_bytes_equal_null_with_length. */
    static const char buf[] = "abc";
    str_t malformed = { NULL, 3u };
    str_t b         = str_from(buf, 3);
    EXPECT(!str_equal(malformed, b));
    EXPECT(!str_equal(b, malformed));
}

static void test_str_starts_with_true(void)
{
    str_t s      = str_from_cstr("hello world");
    str_t prefix = str_from_cstr("hello");
    EXPECT(str_starts_with(s, prefix));
}

static void test_str_starts_with_false(void)
{
    str_t s      = str_from_cstr("hello world");
    str_t prefix = str_from_cstr("world");
    EXPECT(!str_starts_with(s, prefix));
}

static void test_str_starts_with_empty_prefix(void)
{
    /* Empty via str_empty() — both !ptr and len==0 are true.
     * For the len==0 branch isolated from !ptr (non-NULL prefix with
     * zero len), see test_str_starts_with_zero_len_nonnull_prefix. */
    str_t s      = str_from_cstr("hello");
    str_t prefix = str_empty();
    EXPECT(str_starts_with(s, prefix));
}

static void test_str_starts_with_zero_len_nonnull_prefix(void)
{
    /* Isolates `prefix.len == 0` true with `!prefix.ptr` false.
     * Reached via str_from(buf, 0) where buf is a real address.
     * Without this test the OR's right-hand side is never independently
     * varied — both subconditions fire together when using str_empty(). */
    static const char buf[] = "x";
    str_t s      = str_from_cstr("hello");
    str_t prefix = str_from(buf, 0);
    EXPECT(prefix.ptr != NULL);
    EXPECT(prefix.len == 0);
    EXPECT(str_starts_with(s, prefix));
}

static void test_str_starts_with_too_long(void)
{
    str_t s      = str_from_cstr("hi");
    str_t prefix = str_from_cstr("hello");
    EXPECT(!str_starts_with(s, prefix));
}

static void test_str_ends_with_true(void)
{
    str_t s      = str_from_cstr("hello world");
    str_t suffix = str_from_cstr("world");
    EXPECT(str_ends_with(s, suffix));
}

static void test_str_ends_with_false(void)
{
    str_t s      = str_from_cstr("hello world");
    str_t suffix = str_from_cstr("hello");
    EXPECT(!str_ends_with(s, suffix));
}

static void test_str_ends_with_too_long(void)
{
    /* Parity with test_str_starts_with_too_long. Exercises the
     * `suffix.len > s.len` true branch of str_ends_with — confirmed
     * uncovered in CI gcov output before this test was added. */
    str_t s      = str_from_cstr("hi");
    str_t suffix = str_from_cstr("hello");
    EXPECT(!str_ends_with(s, suffix));
}

static void test_str_ends_with_empty_suffix(void)
{
    str_t s      = str_from_cstr("hello");
    str_t suffix = str_empty();
    EXPECT(str_ends_with(s, suffix));
}

static void test_str_ends_with_zero_len_nonnull_suffix(void)
{
    /* Symmetric to test_str_starts_with_zero_len_nonnull_prefix.
     * Isolates `suffix.len == 0` true with `!suffix.ptr` false. */
    static const char buf[] = "x";
    str_t s      = str_from_cstr("hello");
    str_t suffix = str_from(buf, 0);
    EXPECT(suffix.ptr != NULL);
    EXPECT(suffix.len == 0);
    EXPECT(str_ends_with(s, suffix));
}

/* ── str_t — slicing ─────────────────────────────────────────────────────── */

static void test_str_slice_basic(void)
{
    str_t s = str_from_cstr("hello");
    str_t r = str_slice(s, 1, 4);
    EXPECT(r.len == 3);
    /* Guard ptr before dereferencing — clang-tidy NullDereference */
    EXPECT_NOT_NULL(r.ptr);
    EXPECT(r.ptr[0] == 'e');
}

static void test_str_slice_oob_start(void)
{
    /* Parity with test_bytes_slice_oob_start — exercises the
     * `start >= s.len` early-return branch in str_slice. */
    str_t s = str_from_cstr("hello");
    str_t r = str_slice(s, 10, 20);
    EXPECT(str_is_empty(r));
}

static void test_str_slice_clamp_end(void)
{
    /* Parity with test_bytes_slice_clamp_end — exercises the
     * `end > s.len` true branch (the end-clamp path) of str_slice.
     * Confirmed uncovered in CI gcov output before this test was added. */
    str_t s = str_from_cstr("hello");
    str_t r = str_slice(s, 1, 100);
    EXPECT(r.len == 4);
}

static void test_str_slice_empty_range(void)
{
    /* Parity with test_bytes_slice_empty_range — exercises the
     * `start >= end` true branch of str_slice with start == end.
     * Confirmed uncovered in CI gcov output before this test was added. */
    str_t s = str_from_cstr("hello");
    str_t r = str_slice(s, 2, 2);
    EXPECT(str_is_empty(r));
}

static void test_str_take(void)
{
    str_t s = str_from_cstr("hello");
    str_t t = str_take(s, 3);
    EXPECT(t.len == 3);
    EXPECT_NOT_NULL(t.ptr);
    EXPECT(t.ptr[0] == 'h');
}

static void test_str_skip(void)
{
    str_t s = str_from_cstr("hello");
    str_t r = str_skip(s, 2);
    EXPECT(r.len == 3);
    EXPECT_NOT_NULL(r.ptr);
    EXPECT(r.ptr[0] == 'l');
}

static void test_str_skip_all(void)
{
    /* Parity with test_bytes_skip_all. Exercises `n >= s.len` true with
     * non-NULL ptr — the right-hand subcondition of the OR isolated from
     * the !s.ptr left-hand side. */
    str_t s = str_from_cstr("hello");
    str_t r = str_skip(s, 5);
    EXPECT(str_is_empty(r));
}

static void test_str_as_bytes(void)
{
    str_t    s = str_from_cstr("hi");
    cbytes_t c = str_as_bytes(s);
    EXPECT(c.len    == 2);
    EXPECT(c.ptr[0] == 'h');
}

/* ── DEFINE_SLICE(i32) ───────────────────────────────────────────────────── */

static void test_slice_i32_from(void)
{
    i32       arr[4] = {1,2,3,4};
    slice_i32 s      = slice_i32_from(arr, 4);
    EXPECT(s.ptr == arr);
    EXPECT(s.len == 4);
}

static void test_slice_i32_from_null_zero_len(void)
{
    /* Branch parity with bytes_from / str_from null-zero tests. */
    slice_i32 s = slice_i32_from(NULL, 0);
    EXPECT(s.ptr == NULL);
    EXPECT(s.len == 0);
}

static void test_slice_i32_empty(void)
{
    slice_i32 s = slice_i32_empty();
    EXPECT(s.ptr == NULL);
    EXPECT(s.len == 0);
}

static void test_slice_i32_len(void)
{
    i32       arr[3] = {1,2,3};
    slice_i32 s      = slice_i32_from(arr, 3);
    EXPECT(slice_i32_len(s) == 3);
}

static void test_slice_i32_is_empty_true(void)
{
    slice_i32 s = slice_i32_empty();
    EXPECT(slice_i32_is_empty(s));
}

static void test_slice_i32_is_empty_false(void)
{
    i32       arr[2] = {1,2};
    slice_i32 s      = slice_i32_from(arr, 2);
    EXPECT(!slice_i32_is_empty(s));
}

static void test_slice_i32_get_valid(void)
{
    i32       arr[4] = {10,20,30,40};
    slice_i32 s      = slice_i32_from(arr, 4);
    i32       val    = 0;
    bool      ok     = slice_i32_get(s, 2, &val);
    EXPECT(ok);
    EXPECT(val == 30);
}

static void test_slice_i32_get_oob(void)
{
    i32       arr[2] = {1,2};
    slice_i32 s      = slice_i32_from(arr, 2);
    i32       val    = 0;
    bool      ok     = slice_i32_get(s, 5, &val);
    EXPECT(!ok);
}

static void test_slice_i32_get_null_out(void)
{
    i32       arr[2] = {1,2};
    slice_i32 s      = slice_i32_from(arr, 2);
    bool      ok     = slice_i32_get(s, 0, NULL);
    EXPECT(!ok);
}

static void test_slice_i32_get_unchecked_valid(void)
{
    i32       arr[4] = {10,20,30,40};
    slice_i32 s      = slice_i32_from(arr, 4);
    i32       val    = slice_i32_get_unchecked(s, 2);
    EXPECT(val == 30);
}

static void test_slice_i32_at_valid(void)
{
    i32       arr[4] = {10,20,30,40};
    slice_i32 s      = slice_i32_from(arr, 4);
    i32*      p      = slice_i32_at(s, 1);
    EXPECT_NOT_NULL(p);
    EXPECT(*p == 20);
}

static void test_slice_i32_at_oob(void)
{
    i32       arr[2] = {1,2};
    slice_i32 s      = slice_i32_from(arr, 2);
    EXPECT(slice_i32_at(s, 2)  == NULL);
    EXPECT(slice_i32_at(s, 99) == NULL);
}

static void test_slice_i32_first(void)
{
    i32       arr[3] = {10,20,30};
    slice_i32 s      = slice_i32_from(arr, 3);
    i32*      p      = slice_i32_first(s);
    EXPECT_NOT_NULL(p);
    EXPECT(*p == 10);
}

static void test_slice_i32_first_empty(void)
{
    /* slice_i32_empty() — both `s.ptr` false AND `s.len > 0` false. */
    slice_i32 s = slice_i32_empty();
    EXPECT(slice_i32_first(s) == NULL);
}

static void test_slice_i32_first_zero_len_nonnull(void)
{
    /* Isolates the right-hand AND subcondition: `s.ptr` true, `s.len > 0`
     * false. Reached by slice_i32_from(arr, 0) — non-NULL backing with
     * zero length. Without this test the AND is only flipped when both
     * sides flip together (via slice_i32_empty()). */
    i32       arr[1] = {0};
    slice_i32 s      = slice_i32_from(arr, 0);
    EXPECT(s.ptr != NULL);
    EXPECT(s.len == 0);
    EXPECT(slice_i32_first(s) == NULL);
}

static void test_slice_i32_last(void)
{
    i32       arr[3] = {10,20,30};
    slice_i32 s      = slice_i32_from(arr, 3);
    i32*      p      = slice_i32_last(s);
    EXPECT_NOT_NULL(p);
    EXPECT(*p == 30);
}

static void test_slice_i32_last_empty(void)
{
    slice_i32 s = slice_i32_empty();
    EXPECT(slice_i32_last(s) == NULL);
}

static void test_slice_i32_last_zero_len_nonnull(void)
{
    /* Symmetric to first_zero_len_nonnull. */
    i32       arr[1] = {0};
    slice_i32 s      = slice_i32_from(arr, 0);
    EXPECT(slice_i32_last(s) == NULL);
}

static void test_slice_i32_slice_basic(void)
{
    i32       arr[6] = {0,1,2,3,4,5};
    slice_i32 s      = slice_i32_from(arr, 6);
    slice_i32 r      = slice_i32_slice(s, 2, 5);
    EXPECT(r.len    == 3);
    EXPECT(r.ptr[0] == 2);
    EXPECT(r.ptr[2] == 4);
}

static void test_slice_i32_slice_clamp(void)
{
    i32       arr[4] = {0,1,2,3};
    slice_i32 s      = slice_i32_from(arr, 4);
    slice_i32 r      = slice_i32_slice(s, 1, 100);
    EXPECT(r.len == 3);
}

static void test_slice_i32_slice_empty_range(void)
{
    i32       arr[4] = {0};
    slice_i32 s      = slice_i32_from(arr, 4);
    slice_i32 r      = slice_i32_slice(s, 2, 2);
    EXPECT(slice_i32_is_empty(r));
}

static void test_slice_i32_take(void)
{
    i32       arr[5] = {0,1,2,3,4};
    slice_i32 s      = slice_i32_from(arr, 5);
    slice_i32 t      = slice_i32_take(s, 3);
    EXPECT(t.len == 3);
    EXPECT(t.ptr == arr);
}

static void test_slice_i32_skip(void)
{
    i32       arr[5] = {0,1,2,3,4};
    slice_i32 s      = slice_i32_from(arr, 5);
    slice_i32 r      = slice_i32_skip(s, 2);
    EXPECT(r.len    == 3);
    EXPECT(r.ptr[0] == 2);
}

static void test_slice_i32_skip_all(void)
{
    i32       arr[3] = {0,1,2};
    slice_i32 s      = slice_i32_from(arr, 3);
    slice_i32 r      = slice_i32_skip(s, 3);
    EXPECT(slice_i32_is_empty(r));
}

static void test_slice_i32_as_bytes(void)
{
    i32       arr[2] = {1,2};
    slice_i32 s      = slice_i32_from(arr, 2);
    bytes_t   b      = slice_i32_as_bytes(s);
    EXPECT(b.len == 2 * sizeof(i32));
    EXPECT(b.ptr == (u8*)arr);
}

static void test_slice_i32_as_cbytes(void)
{
    i32       arr[2] = {1,2};
    slice_i32 s      = slice_i32_from(arr, 2);
    cbytes_t  c      = slice_i32_as_cbytes(s);
    EXPECT(c.len == 2 * sizeof(i32));
    EXPECT(c.ptr == (const u8*)arr);
}

static void test_slice_i32_as_bytes_empty(void)
{
    slice_i32 s = slice_i32_empty();
    bytes_t   b = slice_i32_as_bytes(s);
    EXPECT(b.ptr == NULL);
    EXPECT(b.len == 0);
}

static void test_slice_i32_as_cbytes_empty(void)
{
    /* Parity with test_slice_i32_as_bytes_empty. */
    slice_i32 s = slice_i32_empty();
    cbytes_t  c = slice_i32_as_cbytes(s);
    EXPECT(c.ptr == NULL);
    EXPECT(c.len == 0);
}

static void test_slice_i32_write_through_at(void)
{
    i32       arr[4] = {0,0,0,0};
    slice_i32 s      = slice_i32_from(arr, 4);
    i32*      p      = slice_i32_at(s, 2);
    EXPECT_NOT_NULL(p);
    *p = 99;
    EXPECT(arr[2] == 99);
}

/* ── Entry point ─────────────────────────────────────────────────────────── */

/* A length without a pointer, and an index past the end, by their messages. */
static void test_contracts_fire(void)
{
    static i32       items[2];
    static slice_i32 two;
    static slice_i32 none;
    two  = slice_i32_from(items, 2u);
    none = slice_i32_empty();
    EXPECT_FIRES((void)bytes_from(FIRES_NULL(u8*), 1u),          "bytes_from: NULL ptr with non-zero len");
    EXPECT_FIRES((void)cbytes_from(FIRES_NULL(u8*), 1u),         "cbytes_from: NULL ptr with non-zero len");
    EXPECT_FIRES((void)str_from(FIRES_NULL(char*), 1u),          "str_from: NULL ptr with non-zero len");
    EXPECT_FIRES((void)slice_i32_from(FIRES_NULL(i32*), 1u),     "slice_i32_from: NULL ptr with non-zero len");
    EXPECT_ENSURES((void)slice_i32_get_unchecked(none, 0u),      "slice_i32_get_unchecked: NULL ptr");
    EXPECT_ENSURES((void)slice_i32_get_unchecked(two, 2u),       "slice_i32_get_unchecked: index out of bounds");
    EXPECT_SILENT((void)bytes_from(FIRES_NULL(u8*), FIRES_ZERO));
}

int main(void)
{
    /* bytes_t — construction */
    test_bytes_from_basic();
    test_bytes_from_zero_len();
    test_bytes_from_null_zero_len();
    test_bytes_empty();

    /* bytes_t — queries */
    test_bytes_is_empty_true();
    test_bytes_is_empty_false();
    test_bytes_at_valid();
    test_bytes_at_oob();
    test_bytes_at_empty_slice();
    test_bytes_equal_identical();
    test_bytes_equal_different();
    test_bytes_equal_different_lengths();
    test_bytes_equal_same_pointer();
    test_bytes_equal_same_null_pointer();
    test_bytes_equal_zero_len_distinct_ptrs();
    test_bytes_equal_one_null_distinct_ptrs();
    test_bytes_equal_null_with_length();

    /* bytes_t — slicing */
    test_bytes_slice_basic();
    test_bytes_slice_clamp_end();
    test_bytes_slice_empty_range();
    test_bytes_slice_oob_start();
    test_bytes_take();
    test_bytes_skip();
    test_bytes_skip_all();

    /* cbytes_t */
    test_cbytes_from_basic();
    test_cbytes_from_null_zero_len();
    test_cbytes_empty();
    test_bytes_as_const();
    test_cbytes_is_empty_true();
    test_cbytes_is_empty_false();
    test_cbytes_at_valid();
    test_cbytes_at_oob();
    test_cbytes_at_empty_slice();
    test_cbytes_slice_basic();
    test_cbytes_slice_clamp_end();
    test_cbytes_slice_empty_range();
    test_cbytes_slice_oob_start();
    test_cbytes_take();
    test_cbytes_skip();
    test_cbytes_skip_all();
    test_cbytes_take_limits();
    test_cbytes_halves();
    test_empty_views_cut();
    test_cut_past_the_end();
    test_views_of_one();
    test_longer_than_the_view();

    /* str_t — construction */
    test_str_from_basic();
    test_str_from_null_zero_len();
    test_str_from_cstr();
    test_str_from_cstr_null();
    test_str_empty();

    /* str_t — queries */
    test_str_is_empty_true();
    test_str_is_empty_false();
    test_str_equal_identical();
    test_str_equal_same_pointer();
    test_str_equal_different();
    test_str_equal_different_lengths();
    test_str_equal_both_empty();
    test_str_equal_zero_len_distinct_ptrs();
    test_str_equal_one_null();
    test_str_equal_null_with_length();
    test_str_starts_with_true();
    test_str_starts_with_false();
    test_str_starts_with_empty_prefix();
    test_str_starts_with_zero_len_nonnull_prefix();
    test_str_starts_with_too_long();
    test_str_ends_with_true();
    test_str_ends_with_false();
    test_str_ends_with_too_long();
    test_str_ends_with_empty_suffix();
    test_str_ends_with_zero_len_nonnull_suffix();

    /* str_t — slicing */
    test_str_slice_basic();
    test_str_slice_oob_start();
    test_str_slice_clamp_end();
    test_str_slice_empty_range();
    test_str_take();
    test_str_skip();
    test_str_skip_all();
    test_str_as_bytes();

    /* DEFINE_SLICE(i32) */
    test_slice_i32_from();
    test_slice_i32_from_null_zero_len();
    test_slice_i32_empty();
    test_slice_i32_len();
    test_slice_i32_is_empty_true();
    test_slice_i32_is_empty_false();
    test_slice_i32_get_valid();
    test_slice_i32_get_oob();
    test_slice_i32_get_null_out();
    test_slice_i32_get_unchecked_valid();
    test_slice_i32_at_valid();
    test_slice_i32_at_oob();
    test_slice_i32_first();
    test_slice_i32_first_empty();
    test_slice_i32_first_zero_len_nonnull();
    test_slice_i32_last();
    test_slice_i32_last_empty();
    test_slice_i32_last_zero_len_nonnull();
    test_slice_i32_slice_basic();
    test_slice_i32_slice_clamp();
    test_slice_i32_slice_empty_range();
    test_slice_i32_take();
    test_slice_i32_skip();
    test_slice_i32_skip_all();
    test_slice_i32_as_bytes();
    test_slice_i32_as_cbytes();
    test_slice_i32_as_bytes_empty();
    test_slice_i32_as_cbytes_empty();
    test_slice_i32_write_through_at();
    test_contracts_fire();

    if (g_failed == 0) {
        printf("OK  slice_test  (all assertions passed)\n");
        return 0;
    }
    fprintf(stderr, "FAILED  slice_test  (%d assertion(s) failed)\n",
            g_failed);
    return 1;
}

#else /* CANON_FUZZING */

/* ── Fuzz entry point ────────────────────────────────────────────────────── */
/*
 * Input layout:
 *   [0]  u8  buf_fill  — byte value to fill backing buffers
 *   [1]  u8  start_raw — start index (modulo buffer length + 1)
 *   [2]  u8  end_raw   — end index   (modulo buffer length + 1)
 *   [3]  u8  op        — operation selector (modulo 10)
 *
 * All generated slice_i32_* functions are exercised here so the fuzz
 * build does not produce unused-function errors.
 */

#define FUZZ_BUF_LEN  ((usize)32)
#define FUZZ_I32_LEN  ((usize)8)

int LLVMFuzzerTestOneInput(const u8* data, usize size)
{
    static u8  byte_buf[FUZZ_BUF_LEN];
    static i32 i32_buf[FUZZ_I32_LEN];

    u8    raw[4];
    usize start;
    usize end;
    u8    op;
    usize i;

    memset(raw, 0, sizeof(raw));
    if (size > sizeof(raw)) size = sizeof(raw);
    memcpy(raw, data, size);

    memset(byte_buf, raw[0], FUZZ_BUF_LEN);
    for (i = 0; i < FUZZ_I32_LEN; i++) i32_buf[i] = (i32)i;

    start = (usize)(raw[1] % (u8)(FUZZ_BUF_LEN + 1));
    end   = (usize)(raw[2] % (u8)(FUZZ_BUF_LEN + 1));
    op    = raw[3] % 11u;

    switch (op) {
        /* ── bytes_t operations ─────────────────────────────────────────── */
        case 0: {
            bytes_t b = bytes_from(byte_buf, FUZZ_BUF_LEN);
            bytes_t s = bytes_slice(b, start, end);
            if (s.ptr != NULL) {
                if (s.ptr < byte_buf)                          __builtin_trap();
                if (s.ptr + s.len > byte_buf + FUZZ_BUF_LEN)  __builtin_trap();
            }
            break;
        }
        case 1: {
            bytes_t b = bytes_from(byte_buf, FUZZ_BUF_LEN);
            bytes_t t = bytes_take(b, start);
            bytes_t k = bytes_skip(b, start);
            if (t.ptr != NULL && t.ptr + t.len > byte_buf + FUZZ_BUF_LEN)
                __builtin_trap();
            if (k.ptr != NULL && k.ptr + k.len > byte_buf + FUZZ_BUF_LEN)
                __builtin_trap();
            break;
        }
        case 2: {
            bytes_t b = bytes_from(byte_buf, FUZZ_BUF_LEN);
            u8*     p = bytes_at(b, start);
            if (p != NULL) {
                if (p < byte_buf || p >= byte_buf + FUZZ_BUF_LEN)
                    __builtin_trap();
                (void)*p;
            }
            break;
        }
        /* ── cbytes_t operations ────────────────────────────────────────── */
        case 10: {
            cbytes_t  b = cbytes_from(byte_buf, FUZZ_BUF_LEN);
            cbytes_t  v = cbytes_slice(b, start, end);
            cbytes_t  t = cbytes_take(b, start);
            cbytes_t  k = cbytes_skip(b, start);
            const u8* p = cbytes_at(b, start);
            if (v.len != ((start < end) ? end - start : 0u)) __builtin_trap();
            if (v.len > 0u && v.ptr != byte_buf + start)     __builtin_trap();
            if (t.len + k.len != FUZZ_BUF_LEN)               __builtin_trap();
            if ((p == NULL) != (start >= FUZZ_BUF_LEN))      __builtin_trap();
            if (p != NULL) (void)*p;
            break;
        }
        /* ── str_t operations ───────────────────────────────────────────── */
        case 3: {
            str_t s = str_from((const char*)byte_buf, FUZZ_BUF_LEN);
            str_t r = str_slice(s, start, end);
            str_t t = str_take(s, start);
            str_t k = str_skip(s, start);
            if (r.ptr != NULL &&
                (const u8*)r.ptr + r.len > byte_buf + FUZZ_BUF_LEN)
                __builtin_trap();
            if (t.ptr != NULL &&
                (const u8*)t.ptr + t.len > byte_buf + FUZZ_BUF_LEN)
                __builtin_trap();
            if (k.ptr != NULL &&
                (const u8*)k.ptr + k.len > byte_buf + FUZZ_BUF_LEN)
                __builtin_trap();
            break;
        }
        /* ── slice_i32 — slice, take, skip ──────────────────────────────── */
        case 4: {
            usize     s_start = start % (FUZZ_I32_LEN + 1);
            usize     s_end   = end   % (FUZZ_I32_LEN + 1);
            slice_i32 s       = slice_i32_from(i32_buf, FUZZ_I32_LEN);
            slice_i32 r       = slice_i32_slice(s, s_start, s_end);
            slice_i32 t       = slice_i32_take(s, s_start);
            slice_i32 k       = slice_i32_skip(s, s_start);
            if (r.ptr != NULL && r.ptr + r.len > i32_buf + FUZZ_I32_LEN)
                __builtin_trap();
            if (t.ptr != NULL && t.ptr + t.len > i32_buf + FUZZ_I32_LEN)
                __builtin_trap();
            if (k.ptr != NULL && k.ptr + k.len > i32_buf + FUZZ_I32_LEN)
                __builtin_trap();
            break;
        }
        /* ── slice_i32 — at, get, get_unchecked ─────────────────────────── */
        case 5: {
            usize     idx = start % (FUZZ_I32_LEN + 1);
            slice_i32 s   = slice_i32_from(i32_buf, FUZZ_I32_LEN);
            i32*      p   = slice_i32_at(s, idx);
            if (p != NULL) {
                if (p < i32_buf || p >= i32_buf + FUZZ_I32_LEN)
                    __builtin_trap();
                (void)*p;
            }
            break;
        }
        case 6: {
            usize     idx = start % (FUZZ_I32_LEN + 1);
            slice_i32 s   = slice_i32_from(i32_buf, FUZZ_I32_LEN);
            i32       val = 0;
            bool      ok  = slice_i32_get(s, idx, &val);
            if ( ok && idx >= FUZZ_I32_LEN) __builtin_trap();
            if (!ok && idx <  FUZZ_I32_LEN) __builtin_trap();
            break;
        }
        case 7: {
            /* get_unchecked — only call with valid index */
            usize     idx = start % FUZZ_I32_LEN;
            slice_i32 s   = slice_i32_from(i32_buf, FUZZ_I32_LEN);
            i32       val = slice_i32_get_unchecked(s, idx);
            if (val != (i32)idx) __builtin_trap();
            break;
        }
        /* ── slice_i32 — len, is_empty, first, last, as_bytes, as_cbytes ── */
        case 8: {
            slice_i32 s = slice_i32_from(i32_buf, FUZZ_I32_LEN);
            if (slice_i32_len(s)      != FUZZ_I32_LEN) __builtin_trap();
            if (slice_i32_is_empty(s) != false)         __builtin_trap();
            {
                i32* f = slice_i32_first(s);
                i32* l = slice_i32_last(s);
                if (f == NULL || l == NULL)              __builtin_trap();
                if (f != &i32_buf[0])                    __builtin_trap();
                if (l != &i32_buf[FUZZ_I32_LEN - 1])    __builtin_trap();
            }
            break;
        }
        case 9: {
            slice_i32 s = slice_i32_from(i32_buf, FUZZ_I32_LEN);
            bytes_t   b = slice_i32_as_bytes(s);
            cbytes_t  c = slice_i32_as_cbytes(s);
            if (b.len != FUZZ_I32_LEN * sizeof(i32)) __builtin_trap();
            if (c.len != FUZZ_I32_LEN * sizeof(i32)) __builtin_trap();
            if (b.ptr != (u8*)i32_buf)               __builtin_trap();
            if (c.ptr != (const u8*)i32_buf)         __builtin_trap();
            break;
        }
        default:
            break;
    }

    return 0;
}

#endif /* CANON_FUZZING */
