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
 * @file dynstring_test.c
 * @brief Tests for data/convenience/dynstring.h — auto-growing string builder
 *
 * Covers:
 *   - dynstring_init()           — zero struct, no allocation
 *   - dynstring_with_capacity()  — pre-allocates; data[0]=='\0', len==0
 *   - dynstring_from()           — copies C string; len == strlen(str)
 *   - dynstring_len()            — 0 for NULL; tracks appends
 *   - dynstring_capacity()       — 0 for NULL; grows on overflow
 *   - dynstring_is_empty()       — true on fresh init; false after append
 *   - dynstring_str()            — never NULL; "" before first append
 *   - dynstring_append()         — grows automatically; NULL str is no-op
 *   - dynstring_append_char()    — O(1) amortized; grows on overflow
 *   - dynstring_append_fmt()     — two-pass vsnprintf; grows on overflow
 *   - dynstring_append_n()       — at most n chars; stops at null byte
 *   - dynstring_clear()          — resets len; data[0]=='\0'; keeps capacity
 *   - dynstring_truncate()       — shortens; no-op if new_len >= len
 *   - dynstring_reserve()        — ensures capacity; no-op if already sufficient
 *   - dynstring_shrink_to_fit()  — reduces cap to len+1; frees if empty
 *   - dynstring_free()           — releases heap; resets all fields
 *   - dynstring_to_cstr()        — independent heap copy; caller must free
 *   - Always-null-terminated     — data[len] == '\0' after every mutation
 *   - Growth semantics           — capacity at least doubles on each realloc
 *   - CANON_LIFETIME_DEBUG       — open on init/with_capacity/from, restamp on
 *                                   append-with-relocation, preserve on
 *                                   clear/truncate, restamp on shrink-to-zero
 *                                   (recycle), close on free
 *
 * Fuzz entry point (CANON_FUZZING):
 *   - Single DynString; no arena dependency
 *   - Operations: append_char, append (short), append_fmt, clear, truncate, reserve
 *   - Invariants after every op:
 *       • data[len] == '\0' (when data != NULL)
 *       • len < cap (when data != NULL)
 *       • is_empty() == (len == 0)
 *       • str() != NULL
 */

#define CANON_CONTRACT_IMPL

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The library's malloc, realloc and vsnprintf do as a test says: what a
 * function does when one of them fails is part of what it says (VERIFY-382). */
#include "test/support/memory_failures.h"
#include "test/support/fires.h"

/* vsnprintf's answer, by the pass: the first measures and has no room. */
typedef enum { PRINTS, NO_MEASURE, NO_WRITE, SHORT_WRITE } Prints;
static Prints g_prints = PRINTS;
static int printed(size_t size, int n)
{
    if (size == 0u) { return (g_prints == NO_MEASURE) ? -1 : n; }
    return (g_prints == NO_WRITE) ? -1 : (g_prints == SHORT_WRITE) ? (n - 1) : n;
}

#undef malloc
#undef realloc
#undef vsnprintf
#define malloc(size)                    g_malloc(size)
#define realloc(old, size)              g_realloc(old, size)
#define vsnprintf(out, size, fmt, args) printed((size), vsnprintf(out, size, fmt, args))
#include "core/primitives/types.h"
#include "data/convenience/dynstring.h"
#undef malloc
#undef realloc
#undef vsnprintf

/* ════════════════════════════════════════════════════════════════════════════
   Unit test build
   ════════════════════════════════════════════════════════════════════════════ */

#ifndef CANON_FUZZING

static int g_failed = 0;

#define EXPECT(cond)                                                  \
    do {                                                              \
        if (!(cond)) {                                                \
            fprintf(stderr, "FAIL %s:%d  %s\n",                      \
                    __FILE__, __LINE__, #cond);                       \
            g_failed++;                                               \
        }                                                             \
    } while (0)

/* An expectation whose failure ends the test, for one that the next lines
 * build on: a failing run stops at its FAIL line rather than read through
 * what it found NULL (VERIFY-165). */
#define EXPECT_OR_RETURN(cond)                                        \
    do {                                                              \
        if (!(cond)) {                                                \
            fprintf(stderr, "FAIL %s:%d  %s\n",                      \
                    __FILE__, __LINE__, #cond);                       \
            g_failed++;                                               \
            return;                                                   \
        }                                                             \
    } while (0)

/* ── dynstring_init ──────────────────────────────────────────────────────── */
static void test_init(void)
{
    DynString s = dynstring_init();
    EXPECT(s.data == NULL);
    EXPECT(s.len  == 0);
    EXPECT(s.cap  == 0);
    EXPECT(dynstring_is_empty(&s));
    EXPECT(dynstring_len(&s)      == 0);
    EXPECT(dynstring_capacity(&s) == 0);
    EXPECT(strcmp(dynstring_str(&s), "") == 0);
    /* No free needed — no allocation */
}

/* ── dynstring_with_capacity ─────────────────────────────────────────────── */
static void test_with_capacity(void)
{
    DynString s = dynstring_with_capacity(128);
    EXPECT_OR_RETURN(s.data != NULL);
    EXPECT(s.len  == 0);
    EXPECT(s.cap  == 128);
    EXPECT(s.data[0] == '\0');
    EXPECT(dynstring_is_empty(&s));
    EXPECT(strcmp(dynstring_str(&s), "") == 0);
    dynstring_free(&s);

    /* capacity == 0 is treated as no-alloc */
    DynString z = dynstring_with_capacity(0);
    EXPECT(z.data == NULL);
    EXPECT(z.cap  == 0);
    /* no free needed */
}

/* ── dynstring_from ──────────────────────────────────────────────────────── */
static void test_from(void)
{
    DynString s = dynstring_from("Hello");
    EXPECT_OR_RETURN(s.data != NULL);
    EXPECT(s.len  == 5);
    EXPECT(s.cap  == 6); /* strlen + 1 */
    EXPECT(strcmp(s.data, "Hello") == 0);
    EXPECT(s.data[5] == '\0');
    dynstring_free(&s);

    /* NULL source */
    DynString n = dynstring_from(NULL);
    EXPECT(n.data == NULL);
    EXPECT(n.len  == 0);

    /* empty string */
    DynString e = dynstring_from("");
    EXPECT(e.len == 0);
    dynstring_free(&e);
}

/* ── queries — NULL safety ───────────────────────────────────────────────── */
static void test_queries_null(void)
{
    EXPECT(dynstring_len(NULL)       == 0);
    EXPECT(dynstring_capacity(NULL)  == 0);
    EXPECT(dynstring_is_empty(NULL));
    EXPECT(strcmp(dynstring_str(NULL), "") == 0);
}

/* ── dynstring_append — growth ───────────────────────────────────────────── */
static void test_append(void)
{
    DynString s = dynstring_init();

    /* First append triggers initial allocation */
    EXPECT(dynstring_append(&s, "Hello"));
    EXPECT(s.len  == 5);
    EXPECT(dynstring_capacity(&s) == DYNSTRING_INITIAL_CAPACITY);
    EXPECT_OR_RETURN(s.data != NULL);
    EXPECT(strcmp(s.data, "Hello") == 0);
    EXPECT(s.data[5] == '\0');

    EXPECT(dynstring_append(&s, ", "));
    EXPECT(s.len == 7);

    EXPECT(dynstring_append(&s, "World!"));
    EXPECT(s.len == 13);
    EXPECT(strcmp(s.data, "Hello, World!") == 0);
    EXPECT(s.data[13] == '\0');

    /* NULL str is a no-op */
    EXPECT(dynstring_append(&s, NULL));
    EXPECT(s.len == 13);

    /* empty str is a no-op */
    EXPECT(dynstring_append(&s, ""));
    EXPECT(s.len == 13);

    /* NULL s returns false */
    EXPECT(!dynstring_append(NULL, "x"));

    dynstring_free(&s);
    EXPECT(s.data == NULL);
    EXPECT(s.len  == 0);
    EXPECT(s.cap  == 0);
}

/* ── growth: capacity at least doubles ───────────────────────────────────── */
static void test_growth(void)
{
    DynString s = dynstring_with_capacity(4); /* small start */
    usize old_cap = s.cap;

    /* Append enough to force at least one realloc */
    EXPECT(dynstring_append(&s, "ABCDEFGHIJKLMNOP")); /* 16 chars > 4 */
    EXPECT(s.cap >= old_cap * 2);
    EXPECT(s.data[s.len] == '\0');

    dynstring_free(&s);
}

/* ── dynstring_append_char ───────────────────────────────────────────────── */
static void test_append_char(void)
{
    DynString s = dynstring_init();

    EXPECT(dynstring_append_char(&s, 'A'));
    EXPECT(dynstring_append_char(&s, 'B'));
    EXPECT(dynstring_append_char(&s, 'C'));
    EXPECT(s.len == 3);
    EXPECT(strcmp(s.data, "ABC") == 0);
    EXPECT(s.data[3] == '\0');

    EXPECT(!dynstring_append_char(NULL, 'X'));

    dynstring_free(&s);
}

/* ── dynstring_append_fmt ────────────────────────────────────────────────── */
static void test_append_fmt(void)
{
    DynString s = dynstring_init();

    EXPECT(dynstring_append_fmt(&s, "%d + %d = %d", 1, 2, 3));
    EXPECT(strcmp(s.data, "1 + 2 = 3") == 0);
    EXPECT(s.len == 9);
    EXPECT(s.data[9] == '\0');

    EXPECT(dynstring_append_fmt(&s, " (%s)", "ok"));
    EXPECT(strcmp(s.data, "1 + 2 = 3 (ok)") == 0);

    EXPECT(!dynstring_append_fmt(NULL, "x"));
    EXPECT(!dynstring_append_fmt(&s, NULL));

    dynstring_free(&s);
}

/* ── dynstring_append_n ──────────────────────────────────────────────────── */
static void test_append_n(void)
{
    DynString s = dynstring_init();

    /* n < strlen: only first n chars */
    EXPECT(dynstring_append_n(&s, "Hello, World!", 5));
    EXPECT(s.len == 5);
    EXPECT(strcmp(s.data, "Hello") == 0);

    dynstring_clear(&s);

    /* n > strlen: stops at null byte */
    EXPECT(dynstring_append_n(&s, "Hi", 100));
    EXPECT(s.len == 2);
    EXPECT(strcmp(s.data, "Hi") == 0);

    /* n == 0: no-op */
    EXPECT(dynstring_append_n(&s, "ignored", 0));
    EXPECT(s.len == 2);

    /* NULL str: no-op */
    EXPECT(dynstring_append_n(&s, NULL, 5));
    EXPECT(s.len == 2);

    /* empty str: no-op */
    EXPECT(dynstring_append_n(&s, "", 5));
    EXPECT(s.len == 2);
    EXPECT(!dynstring_is_empty(&s));

    /* NULL s returns false */
    EXPECT(!dynstring_append_n(NULL, "x", 1));

    dynstring_free(&s);
}

/* ── dynstring_clear ─────────────────────────────────────────────────────── */
static void test_clear(void)
{
    DynString s = dynstring_from("something");
    usize old_cap = s.cap;

    dynstring_clear(&s);
    EXPECT(s.len == 0);
    EXPECT(s.data[0] == '\0');
    EXPECT(s.cap == old_cap);  /* buffer retained */
    EXPECT(dynstring_is_empty(&s));
    EXPECT(strcmp(dynstring_str(&s), "") == 0);

    /* Can append again after clear */
    EXPECT(dynstring_append(&s, "fresh"));
    EXPECT(s.len == 5);

    /* Clear on never-appended DynString — no crash */
    DynString z = dynstring_init();
    dynstring_clear(&z);
    EXPECT(z.data == NULL);

    /* NULL safety */
    dynstring_clear(NULL);

    dynstring_free(&s);
}

/* ── dynstring_truncate ──────────────────────────────────────────────────── */
static void test_truncate(void)
{
    DynString s = dynstring_from("Hello, World!");
    EXPECT(s.len == 13);

    dynstring_truncate(&s, 5);
    EXPECT(s.len == 5);
    EXPECT(s.data[5] == '\0');
    EXPECT(strcmp(s.data, "Hello") == 0);

    /* no-op: new_len == len */
    dynstring_truncate(&s, 5);
    EXPECT(s.len == 5);

    /* no-op: new_len > len */
    dynstring_truncate(&s, 100);
    EXPECT(s.len == 5);

    /* truncate to 0 */
    dynstring_truncate(&s, 0);
    EXPECT(s.len == 0);
    EXPECT(s.data[0] == '\0');

    /* NULL safety */
    dynstring_truncate(NULL, 0);

    dynstring_free(&s);
}

/* ── dynstring_reserve ───────────────────────────────────────────────────── */
static void test_reserve(void)
{
    DynString s = dynstring_init();

    EXPECT(dynstring_reserve(&s, 256));
    EXPECT(s.cap >= 256);
    EXPECT(s.len == 0);
    EXPECT(dynstring_str(&s)[0] == '\0');  /* a first allocation ends the string */
    EXPECT(dynstring_append(&s, ""));      /* and so does nothing appended */
    EXPECT(dynstring_len(&s) == 0);

    /* Reserve less than current — no-op */
    usize cap_before = s.cap;
    EXPECT(dynstring_reserve(&s, 10));
    EXPECT(s.cap == cap_before);

    /* NULL */
    EXPECT(!dynstring_reserve(NULL, 10));

    dynstring_free(&s);
}

/* ── dynstring_shrink_to_fit ─────────────────────────────────────────────── */
static void test_shrink_to_fit(void)
{
    DynString s = dynstring_with_capacity(512);
    EXPECT(dynstring_append(&s, "Hi"));
    EXPECT(s.cap == 512);

    EXPECT(dynstring_shrink_to_fit(&s));
    EXPECT(s.cap == 3); /* len + 1 */
    EXPECT(strcmp(s.data, "Hi") == 0);
    EXPECT(s.data[2] == '\0');

    /* Shrink empty string frees the buffer */
    dynstring_clear(&s);
    EXPECT(dynstring_shrink_to_fit(&s));
    EXPECT(s.data == NULL);
    EXPECT(s.cap  == 0);

    /* Shrink already-minimal — no-op */
    DynString m = dynstring_from("ABC");
    EXPECT(m.cap == 4);
    EXPECT(dynstring_shrink_to_fit(&m));
    EXPECT(m.cap == 4);
    dynstring_free(&m);

    /* NULL safety */
    EXPECT(dynstring_shrink_to_fit(NULL));
}

/* ── dynstring_to_cstr ───────────────────────────────────────────────────── */
static void test_to_cstr(void)
{
    DynString s = dynstring_from("test string");

    char* copy = dynstring_to_cstr(&s);
    EXPECT(copy != NULL && strcmp(copy, "test string") == 0);
    EXPECT(copy != s.data); /* independent allocation */
    free(copy);

    /* NULL s — returns copy of "" */
    char* empty = dynstring_to_cstr(NULL);
    EXPECT(empty != NULL && strcmp(empty, "") == 0);
    free(empty);

    dynstring_free(&s);
}

/* Text of each length from nothing to forty, by each way to add it, with room
 * made for more of it and its own copy: it ends where it should. */
static void test_each_length(void)
{
    char want[41];
    for (usize n = 0u; n <= 40u; n++) {
        DynString s    = dynstring_with_capacity(1);
        DynString t    = dynstring_init();
        char*     copy;
        EXPECT(strcmp(dynstring_str(&s), "") == 0);
        for (usize i = 0u; i < n; i++) { want[i] = (char)('a' + (char)(i % 26u)); }
        want[n] = '\0';
        EXPECT(dynstring_append_fmt(&s, "%s", want));
        EXPECT(dynstring_len(&s) == n && strcmp(dynstring_str(&s), want) == 0);
        EXPECT(dynstring_reserve(&s, 200) && strcmp(dynstring_str(&s), want) == 0);
        EXPECT(dynstring_append_n(&t, want, n) && dynstring_len(&t) == n);
        EXPECT(dynstring_append_n(&t, "xyz", 1) && dynstring_len(&t) == n + 1u);
        EXPECT(memcmp(dynstring_str(&t), want, n) == 0 && strcmp(dynstring_str(&t) + n, "x") == 0);
        EXPECT(dynstring_shrink_to_fit(&s) && strcmp(dynstring_str(&s), want) == 0);
        copy = dynstring_to_cstr(&s);
        EXPECT(copy != NULL && strcmp(copy, want) == 0);
        free(copy);
        dynstring_free(&s);
        dynstring_free(&t);
    }
    {
        DynString none = dynstring_init();
        char*     copy = dynstring_to_cstr(&none);
        EXPECT(copy != NULL && strcmp(copy, "") == 0);
        free(copy);
        dynstring_free(&none);
        dynstring_free(NULL);
    }
}

/* ── always null-terminated ──────────────────────────────────────────────── */
static void test_always_null_terminated(void)
{
    DynString s = dynstring_init();

    const char* words[] = {"alpha", "beta", "gamma", "delta", "epsilon"};
    for (usize i = 0; i < 5; i++) {
        EXPECT(dynstring_append(&s, words[i]));
        /* Verify null-termination: strlen == len implies data[len] == '\0' */
        EXPECT(strlen(dynstring_str(&s)) == dynstring_len(&s));
    }

    dynstring_truncate(&s, 3);
    EXPECT(dynstring_len(&s) == 3);
    EXPECT(strlen(dynstring_str(&s)) == 3);

    dynstring_clear(&s);
    EXPECT(dynstring_len(&s) == 0);
    EXPECT(strcmp(dynstring_str(&s), "") == 0);

    EXPECT(dynstring_append_char(&s, 'Z'));
    EXPECT(dynstring_len(&s) == 1);
    EXPECT(strlen(dynstring_str(&s)) == 1);

    dynstring_free(&s);
}

/* ── CANON_LIFETIME_DEBUG: lifetime token semantics ──────────────────────── *
 *
 * These tests exercise the (id, open) lifetime token embedded on each
 * DynString instance when CANON_LIFETIME_DEBUG is defined. They verify
 * state-level invariants directly on s.lt — they do NOT construct borrows
 * or trigger lifetime_assert_valid. The borrow-side validation path
 * (fires require_msg) is covered in test/semantics/borrow_test.c.
 *
 * Contract per the file docblock:
 *   - init / with_capacity / from open the lifetime: lt.open == true,
 *     lt.id set.
 *   - ensure_capacity restamps lt.id ONLY when realloc moves the buffer.
 *   - clear and truncate do NOT touch lt — buffer is unchanged, borrows
 *     are still valid addresses (substrate does not catch
 *     use-of-cleared-characters).
 *   - shrink_to_fit(empty) restamps and stays open — recycle semantics.
 *   - free closes lt: lt.open == false.
 */

#ifdef CANON_LIFETIME_DEBUG

static void test_lifetime_init_opens_token(void)
{
    DynString s = dynstring_init();
    EXPECT(s.lt.open == true);
    EXPECT(s.lt.id != REGION_ID_STATIC);
    dynstring_free(&s);
}

static void test_lifetime_with_capacity_opens_token(void)
{
    DynString s = dynstring_with_capacity(64);
    EXPECT(s.lt.open == true);
    EXPECT(s.lt.id != REGION_ID_STATIC);
    dynstring_free(&s);
}

static void test_lifetime_from_opens_token(void)
{
    DynString s = dynstring_from("hello");
    EXPECT(s.lt.open == true);
    EXPECT(s.lt.id != REGION_ID_STATIC);
    dynstring_free(&s);
}

static void test_lifetime_append_restamps_id_when_relocated(void)
{
    /* First append from empty triggers ensure_capacity from cap=0,
     * which allocates a new buffer. old_data was NULL → relocation. */
    DynString s = dynstring_init();
    region_id_t before = s.lt.id;
    EXPECT(dynstring_append(&s, "hello"));
    EXPECT(s.lt.id != before);
    EXPECT(s.lt.open == true);  /* ensure_capacity recycles, does not close */
    dynstring_free(&s);
}

static void test_lifetime_clear_preserves_id(void)
{
    /* Clear sets len = 0 and writes '\0' at index 0. Buffer address
     * unchanged. Substrate must not restamp.
     * This test documents the substrate's contract — if a future
     * refactor accidentally restamps on clear, this fires. */
    DynString s = dynstring_from("hello");
    region_id_t before = s.lt.id;
    dynstring_clear(&s);
    EXPECT(s.lt.id == before);
    EXPECT(s.lt.open == true);
    dynstring_free(&s);
}

static void test_lifetime_truncate_preserves_id(void)
{
    /* Truncate is a stronger form of clear — same buffer-stable semantics. */
    DynString s = dynstring_from("hello world");
    region_id_t before = s.lt.id;
    dynstring_truncate(&s, 5);
    EXPECT(s.lt.id == before);
    EXPECT(s.lt.open == true);
    dynstring_free(&s);
}

static void test_lifetime_shrink_to_fit_empty_restamps(void)
{
    /* shrink_to_fit when len == 0 frees the buffer and restamps —
     * the container is recycled to empty state, not destroyed.
     * lt.open stays true; subsequent append will grow from zero. */
    DynString s = dynstring_with_capacity(128);
    region_id_t before = s.lt.id;
    EXPECT(dynstring_shrink_to_fit(&s));
    EXPECT(s.lt.id != before);
    EXPECT(s.lt.open == true);   /* recycle, not close */
    EXPECT(s.data == NULL);      /* buffer freed */
    dynstring_free(&s);
}

static void test_lifetime_free_closes_token(void)
{
    DynString s = dynstring_from("hello");
    dynstring_free(&s);
    EXPECT(s.lt.open == false);
    /* lt.id is preserved for post-mortem inspection but the lifetime
     * is closed. lifetime_assert_valid against the captured id would
     * fail the open check. */
}

#endif /* CANON_LIFETIME_DEBUG */

/* ── Suppress unused ─────────────────────────────────────────────────────── */
static void dynstring_suppress_unused(void)
{
    (void)dynstring_ensure_capacity;

    /* Lifetime helpers — exercised under CANON_LIFETIME_DEBUG only.
     * Reference them unconditionally so release builds don't warn
     * about unused inlines either. */
    (void)dynstring_lifetime_open_;
    (void)dynstring_lifetime_restamp_;
    (void)dynstring_lifetime_close_;
}

/* ── Unit test entry point ───────────────────────────────────────────────── */
/* ── VERIFY-053 C6: appending a string's own text, with growth ─────────── */
/* append and append_fmt grew the buffer with realloc, which freed the old
 * one, then read the source from it: a use after free. */
static void test_append_from_self(void)
{
    DynString s = dynstring_from("abcdefg");          /* len 7, cap 8 */
    EXPECT(dynstring_append(&s, dynstring_str(&s)));
    EXPECT(strcmp(dynstring_str(&s), "abcdefgabcdefg") == 0);
    dynstring_free(&s);

    s = dynstring_from("abcdefg");
    EXPECT(dynstring_append_fmt(&s, "[%s]", dynstring_str(&s)));
    EXPECT(strcmp(dynstring_str(&s), "abcdefg[abcdefg]") == 0);
    dynstring_free(&s);

    s = dynstring_from("abcdefg");
    EXPECT_OR_RETURN(dynstring_len(&s) == 7);     /* the + 2 below needs it */
    EXPECT(dynstring_append_n(&s, dynstring_str(&s) + 2, 3));
    EXPECT(strcmp(dynstring_str(&s), "abcdefgcde") == 0);
    dynstring_free(&s);
}

/* ── VERIFY-053 C7: reserve on an empty string leaves it terminated ────── */
static void test_reserve_then_read(void)
{
    DynString s = dynstring_init();
    EXPECT(dynstring_reserve(&s, 64));
    EXPECT(dynstring_len(&s) == 0);
    EXPECT(dynstring_str(&s)[0] == '\0');
    EXPECT(strlen(dynstring_str(&s)) == 0);
    EXPECT(dynstring_append_char(&s, 'x'));
    EXPECT(strcmp(dynstring_str(&s), "x") == 0);
    dynstring_free(&s);
}

/* append_char grows an existing buffer through dynstring_ensure_capacity
 * (realloc), the path the text appends no longer take (VERIFY-053). */
static void test_append_char_grows(void)
{
    DynString s = dynstring_from("abc");              /* cap 4 */
    for (int i = 0; i < 40; i++) {
        EXPECT(dynstring_append_char(&s, (char)('a' + (i % 26))));
    }
    EXPECT_OR_RETURN(dynstring_len(&s) == 43);
    EXPECT(dynstring_str(&s)[43] == '\0');
    EXPECT(strncmp(dynstring_str(&s), "abcabcd", 7) == 0);
    dynstring_free(&s);
}

/* ── VERIFY-382: what each function does without memory ─────────────────── */
/* The string stays as it was, and the answer says that nothing was done. */
static void test_no_memory(void)
{
    DynString s;
    char*     buffer = NULL;

    /* a first allocation */
    g_malloc = no_memory;
    g_realloc = no_block;
    s = dynstring_with_capacity(16);
    EXPECT((s.data == NULL) && (s.len == 0u) && (s.cap == 0u));
    s = dynstring_from("abc");
    EXPECT((s.data == NULL) && (s.len == 0u) && (s.cap == 0u));
    EXPECT(!dynstring_append(&s, "x"));
    EXPECT(!dynstring_append_char(&s, 'x'));
    EXPECT(!dynstring_append_fmt(&s, "%d", 1));
    EXPECT(!dynstring_append_n(&s, "xyz", 2));
    EXPECT(!dynstring_reserve(&s, 8));
    EXPECT(dynstring_to_cstr(&s) == NULL);
    EXPECT((s.data == NULL) && (s.len == 0u) && (s.cap == 0u));

    /* a growth: "abc" fills its buffer of 4 */
    g_malloc = some_memory;
    g_realloc = any_block;
    s = dynstring_from("abc");
    EXPECT_OR_RETURN(dynstring_capacity(&s) == 4u);
    buffer = s.data;
    g_malloc = no_memory;
    g_realloc = no_block;
    EXPECT(!dynstring_append(&s, "x"));
    EXPECT(!dynstring_append_char(&s, 'x'));
    EXPECT(!dynstring_append_fmt(&s, "%d", 1));
    EXPECT(!dynstring_append_n(&s, "xyz", 2));
    EXPECT(!dynstring_reserve(&s, 5));
    EXPECT((s.data == buffer) && (s.len == 3u) && (s.cap == 4u));
    EXPECT(strcmp(dynstring_str(&s), "abc") == 0);

    /* a shrink */
    dynstring_truncate(&s, 1);
    EXPECT(!dynstring_shrink_to_fit(&s));
    EXPECT((s.data == buffer) && (s.len == 1u) && (s.cap == 4u));
    EXPECT(strcmp(dynstring_str(&s), "a") == 0);
    g_malloc = some_memory;
    g_realloc = any_block;
    dynstring_free(&s);
}

/* ── VERIFY-382: a string that never had a buffer ───────────────────────── */
static void test_no_buffer(void)
{
    DynString s    = dynstring_init();
    char*     copy = NULL;

    dynstring_truncate(&s, 0);
    EXPECT(dynstring_shrink_to_fit(&s));
    EXPECT((s.data == NULL) && (s.len == 0u) && (s.cap == 0u));
    copy = dynstring_to_cstr(&s);
    EXPECT((copy != NULL) && (strcmp(copy, "") == 0));
    free(copy);
    dynstring_free(&s);
    EXPECT((s.data == NULL) && (s.len == 0u) && (s.cap == 0u));
    dynstring_free(NULL);
}

/* ── VERIFY-382: vsnprintf fails, at either of its two passes ───────────── */
static void test_append_fmt_fails(void)
{
    static const Prints ways[] = { NO_MEASURE, NO_WRITE, SHORT_WRITE };
    usize i = 0;

    for (i = 0; i < 3u; i++) {
        DynString s = dynstring_with_capacity(16);
        EXPECT(dynstring_append(&s, "abc"));
        g_prints = ways[i];
        EXPECT(!dynstring_append_fmt(&s, "%d", 7));         /* it fits      */
        EXPECT(strcmp(dynstring_str(&s), "abc") == 0);
        EXPECT(!dynstring_append_fmt(&s, "%020d", 7));      /* it must grow */
        EXPECT(strcmp(dynstring_str(&s), "abc") == 0);
        EXPECT(dynstring_len(&s) == 3u);
        g_prints = PRINTS;
        EXPECT(dynstring_append_fmt(&s, "%d", 7));
        EXPECT(strcmp(dynstring_str(&s), "abc7") == 0);
        dynstring_free(&s);
    }
}

/* ── VERIFY-382: a shrink whose realloc gives another block ─────────────── */
static void test_shrink_moves(void)
{
    DynString s = dynstring_with_capacity(64);
#ifdef CANON_LIFETIME_DEBUG
    const region_id_t before = s.lt.id;
#endif
    EXPECT(dynstring_append(&s, "abc"));
    g_realloc = another_block;
    EXPECT(dynstring_shrink_to_fit(&s));
    g_realloc = any_block;
    EXPECT(dynstring_capacity(&s) == 4u);
    EXPECT(strcmp(dynstring_str(&s), "abc") == 0);
#ifdef CANON_LIFETIME_DEBUG
    EXPECT(s.lt.id != before);      /* a borrow of the old block is stale */
    EXPECT(s.lt.open);
#endif
    dynstring_free(&s);
}

/* ── VERIFY-382: a capacity whose double passes usize ───────────────────── */
/* No memory holds such a string, so the helper is asked, which reads the
 * capacity alone; and ensure_capacity refuses NULL where its check is off. */
static void test_growth_bounds(void)
{
    DynString s = dynstring_init();
    s.cap = (CANON_USIZE_MAX / 2u) + 1u;
    EXPECT(dynstring_next_cap_(&s, s.cap + 1u) == s.cap + 1u);
    s.cap = 100u;
    EXPECT(dynstring_next_cap_(&s, 101u) == 200u);
    EXPECT(dynstring_next_cap_(&s, 201u) == 201u);
#if (defined(NDEBUG) || defined(CANON_NO_REQUIRE)) && !defined(CANON_STRICT)
    EXPECT(!dynstring_ensure_capacity(NULL, 1u));
#endif
}

/* ── VERIFY-385: s's own text as an argument, with room and without ─────── */
/* With room, vsnprintf wrote the first byte over the '\0' that "%s" was to
 * stop at: "<%s>" of "abc" gave "abc<abc<>", or nothing and wrong bytes. */
static void test_append_fmt_of_its_own_text(void)
{
    static const usize caps[] = { 0u, 4u, 5u, 8u, 9u, 10u, 64u };
    usize i;
    for (i = 0; i < sizeof caps / sizeof caps[0]; i++) {
        DynString s = dynstring_with_capacity(caps[i]);
        EXPECT(dynstring_append(&s, "abc"));
        EXPECT(dynstring_append_fmt(&s, "<%s>", dynstring_str(&s)));
        EXPECT(strcmp(dynstring_str(&s), "abc<abc>") == 0);
        EXPECT(dynstring_append_fmt(&s, "|%10s|%s", dynstring_str(&s), s.data + 3));
        EXPECT(strcmp(dynstring_str(&s), "abc<abc>|  abc<abc>|<abc>") == 0);
        EXPECT(dynstring_len(&s) == strlen(dynstring_str(&s)));
        EXPECT(dynstring_len(&s) < dynstring_capacity(&s));
        dynstring_free(&s);
    }
}

/* ── VERIFY-385: text that a truncate left past the end ─────────────────── */
static void test_append_of_what_was_cut_off(void)
{
    DynString s = dynstring_with_capacity(32);
    EXPECT(dynstring_append(&s, "abcdefgh"));
    dynstring_truncate(&s, 2);                       /* "ab", and "defgh" behind */
    EXPECT(dynstring_append(&s, &s.data[3]));        /* onto the place before it */
    EXPECT(strcmp(dynstring_str(&s), "abdefgh") == 0);
    dynstring_truncate(&s, 1);
    EXPECT(dynstring_append_n(&s, &s.data[2], 3));
    EXPECT(strcmp(dynstring_str(&s), "adef") == 0);
    dynstring_free(&s);
}

/* ── VERIFY-385: memory for what is asked, and none for the double ──────── */
static size_t g_most = 0u;
static void* at_most(size_t size)               { return (size <= g_most) ? malloc(size) : NULL; }
static void* at_most_block(void* old, size_t size) { return (size <= g_most) ? realloc(old, size) : NULL; }

static void test_growth_takes_what_there_is(void)
{
    DynString s = dynstring_with_capacity(100);
    EXPECT(dynstring_append(&s, "abc"));
    g_malloc  = at_most;
    g_realloc = at_most_block;
    g_most = 110u;                                    /* not 200, the double */
    EXPECT(dynstring_reserve(&s, 110u));
    EXPECT(dynstring_capacity(&s) == 110u);
    g_most = 130u;
    EXPECT(dynstring_append_n(&s,
        "0123456789012345678901234567890123456789012345678901234567890123456789"
        "0123456789012345678901234567890123456789012345678901234567890123456789", 120u));
    EXPECT(dynstring_capacity(&s) == 124u);           /* 3 + 120, and the '\0' */
    EXPECT(dynstring_len(&s) == 123u);
    EXPECT(!dynstring_reserve(&s, 131u));             /* and nothing for this */
    EXPECT(!dynstring_reserve(&s, 300u));             /* more than the double */
    EXPECT(!dynstring_append_n(&s,
        "0123456789012345678901234567890123456789012345678901234567890123456789"
        "0123456789012345678901234567890123456789012345678901234567890123456789", 130u));
    EXPECT(dynstring_capacity(&s) == 124u);
    EXPECT(dynstring_len(&s) == 123u);
    g_malloc  = some_memory;
    g_realloc = any_block;
    dynstring_free(&s);
}

#ifdef CANON_LIFETIME_DEBUG
/* ── VERIFY-385: the other two ways a buffer moves ──────────────────────── */
/* A growth of the block of g_old_size bytes, always into another block. */
static size_t g_old_size = 0u;
static void* grown_elsewhere(void* old, size_t size)
{
    void* moved = malloc(size);
    if ((moved != NULL) && (old != NULL) && (size >= g_old_size)) {
        memcpy(moved, old, g_old_size);
        free(old);
    }
    return moved;
}

static void test_lifetime_reserve_and_append_char_restamp(void)
{
    DynString s = dynstring_from("abc");              /* its buffer of 4 is full */
    region_id_t before = s.lt.id;
    g_realloc = grown_elsewhere;
    g_old_size = dynstring_capacity(&s);
    EXPECT(dynstring_append_char(&s, 'd'));
    EXPECT(s.lt.id != before && s.lt.open);
    before = s.lt.id;
    g_old_size = dynstring_capacity(&s);
    EXPECT(dynstring_reserve(&s, 100));
    EXPECT(s.lt.id != before && s.lt.open);
    g_realloc = any_block;
    EXPECT(strcmp(dynstring_str(&s), "abcd") == 0);
    dynstring_free(&s);
}

/* A shrink gives the tail back: a borrow into it is stale, moved or not. */
static void test_lifetime_shrink_restamps(void)
{
    DynString s = dynstring_with_capacity(64);
    region_id_t before;
    EXPECT(dynstring_append(&s, "abc"));
    before = s.lt.id;
    g_realloc = same_block;                           /* it stays where it is */
    EXPECT(dynstring_shrink_to_fit(&s));
    EXPECT(s.lt.id != before && s.lt.open);
    before = s.lt.id;
    EXPECT(dynstring_shrink_to_fit(&s));              /* nothing to give back */
    EXPECT(s.lt.id == before);
    g_realloc = any_block;
    dynstring_free(&s);
}

/* A growth that finds room behind the buffer moves nothing: a borrow taken
 * before it reads what it read (VERIFY-403). */
static void test_lifetime_growth_in_place(void)
{
    DynString s = dynstring_init();
    region_id_t before;
    g_realloc = same_block;                           /* it stays where it is */
    EXPECT(dynstring_reserve(&s, 8));
    before = s.lt.id;
    EXPECT(dynstring_reserve(&s, 100) && dynstring_capacity(&s) >= 100u);
    EXPECT(s.lt.id == before && s.lt.open);
    g_realloc = any_block;
    dynstring_free(&s);
}

/* A string that never had a buffer is closed by its free as any other is. */
static void test_lifetime_free_without_a_buffer(void)
{
    DynString s = dynstring_init();
    EXPECT(s.lt.open);
    dynstring_free(&s);
    EXPECT(!s.lt.open);
}
#endif

static void test_contracts_fire(void)
{
    EXPECT_ENSURES((void)dynstring_ensure_capacity(FIRES_NULL(DynString*), 1u),
                   "dynstring_ensure_capacity: s cannot be NULL");
}

int main(void)
{
    (void)dynstring_suppress_unused;

    test_init();
    test_with_capacity();
    test_from();
    test_append_from_self();
    test_reserve_then_read();
    test_append_char_grows();
    test_no_memory();
    test_no_buffer();
    test_append_fmt_fails();
    test_shrink_moves();
    test_growth_bounds();
    test_queries_null();
    test_append();
    test_growth();
    test_append_char();
    test_append_fmt();
    test_append_n();
    test_clear();
    test_truncate();
    test_reserve();
    test_shrink_to_fit();
    test_to_cstr();
    test_each_length();
    test_always_null_terminated();

#ifdef CANON_LIFETIME_DEBUG
    test_lifetime_init_opens_token();
    test_lifetime_with_capacity_opens_token();
    test_lifetime_from_opens_token();
    test_lifetime_append_restamps_id_when_relocated();
    test_lifetime_clear_preserves_id();
    test_lifetime_truncate_preserves_id();
    test_lifetime_shrink_to_fit_empty_restamps();
    test_lifetime_free_closes_token();
#endif

    test_append_fmt_of_its_own_text();
    test_append_of_what_was_cut_off();
    test_growth_takes_what_there_is();
#ifdef CANON_LIFETIME_DEBUG
    test_lifetime_reserve_and_append_char_restamp();
    test_lifetime_shrink_restamps();
    test_lifetime_growth_in_place();
    test_lifetime_free_without_a_buffer();
#endif
    test_contracts_fire();

    if (g_failed == 0) {
        printf("OK  dynstring_test  (all assertions passed)\n");
        return 0;
    }
    fprintf(stderr,
            "FAILED  dynstring_test  (%d assertion(s) failed)\n", g_failed);
    return 1;
}

#else /* CANON_FUZZING */

/* ════════════════════════════════════════════════════════════════════════════
   Fuzz entry point
   ════════════════════════════════════════════════════════════════════════════ */

static void dynstring_fuzz_suppress_unused(void)
{
    (void)dynstring_ensure_capacity;
    (void)dynstring_with_capacity;
    (void)dynstring_from;
    (void)dynstring_capacity;
    (void)dynstring_append_n;
    (void)dynstring_reserve;
    (void)dynstring_shrink_to_fit;
    (void)dynstring_to_cstr;
    (void)dynstring_lifetime_open_;
    (void)dynstring_lifetime_restamp_;
    (void)dynstring_lifetime_close_;
}

/*
 * Fuzz a single DynString through all growing operations.
 *
 * Input layout — each byte is one operation:
 *   high nibble: op (0–5)
 *   low  nibble: aux value (0–15)
 *
 * Operations:
 *   0 — append_char(printable[aux % 26])
 *   1 — append(short_strings[aux % 4])
 *   2 — append_fmt("%u", aux)
 *   3 — clear()
 *   4 — truncate(aux * 4)
 *   5 — dynstring_free() + reinit (exercises free path mid-sequence)
 *
 * Invariants after every operation (when data != NULL):
 *   - data[len] == '\0'
 *   - len < cap
 *   - is_empty() == (len == 0)
 *   - str() != NULL
 */

int LLVMFuzzerTestOneInput(const u8* data, usize size)
{
    (void)dynstring_fuzz_suppress_unused;

    DynString s = dynstring_init();

    static const char* const short_strs[] = {
        "abc", "hello", "XY", "12345678"
    };

    #define CHECK_INVARIANTS()                                              \
        do {                                                                \
            /* str() never NULL */                                          \
            if (!dynstring_str(&s)) __builtin_trap();                       \
            if (s.data != NULL) {                                           \
                /* null terminator */                                       \
                if (s.data[s.len] != '\0') __builtin_trap();               \
                /* len < cap */                                             \
                if (s.len >= s.cap)        __builtin_trap();               \
            }                                                               \
            /* is_empty */                                                  \
            if (dynstring_is_empty(&s) != (s.len == 0)) __builtin_trap();  \
        } while (0)

    CHECK_INVARIANTS();

    for (usize i = 0; i < size; i++) {
        u8    byte = data[i];
        u8    op   = (u8)(byte >> 4u) % 6u;
        usize aux  = (usize)(byte & 0x0Fu);

        switch (op) {
            case 0: {
                char c = (char)('a' + (aux % 26));
                dynstring_append_char(&s, c);
                break;
            }
            case 1: {
                dynstring_append(&s, short_strs[aux % 4]);
                break;
            }
            case 2: {
                dynstring_append_fmt(&s, "%u", (unsigned)aux);
                break;
            }
            case 3: {
                dynstring_clear(&s);
                break;
            }
            case 4: {
                dynstring_truncate(&s, aux * 4u);
                break;
            }
            case 5: {
                dynstring_free(&s);
                s = dynstring_init();
                break;
            }
            default:
                break;
        }

        CHECK_INVARIANTS();
    }

    #undef CHECK_INVARIANTS

    dynstring_free(&s);
    return 0;
}

#endif /* CANON_FUZZING */
