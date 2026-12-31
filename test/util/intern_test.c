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
 * @file intern_test.c
 * @brief Unit tests for util/str/intern.h
 *
 * Coverage
 * ───────────────────────────────────────────────────────────────────────────
 *   intern_pool_init   — basic init, pre-interned empty string, arena exhaustion
 *   intern_string      — deduplication, pointer equality, an empty view
 *                        whatever its pointer, part of a text, a zero byte,
 *                        multiple distinct strings, pool full, arena full
 *   intern_equals      — same string, different strings, empty strings
 *   intern_count       — tracks insertions correctly
 *   intern_load_factor — increases with insertions, stays in [0, 1], 0 where
 *                        there are no slots
 *   intern_hash_       — a hash of 0 becomes 1
 *
 * Contract note
 * ───────────────────────────────────────────────────────────────────────────
 *   NULL pool, NULL arena, capacity==0 in intern_pool_init, and NULL pool
 *   in intern_string/intern_count/intern_load_factor are contract violations
 *   (require_msg → abort): contracts_fire.
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   Loop variables declared before the loop body (C99). All buffers
 *   zero-initialized to satisfy static analysis.
 */

#define CANON_CONTRACT_IMPL
#include "util/str/intern.h"
#include "util/str/str.h"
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
 * Helper: create a fresh arena + pool for each test
 * ====================================================================== */

typedef struct {
    u8          backing[16384];
    Arena       arena;
    InternPool  pool;
} TestFixture;

static bool fixture_init(TestFixture* f, usize capacity) {
    /* Zero first: most tests ignore the result, and a failed init leaves
       pool fields unset. mingw GCC -O3 flagged the read as
       -Wmaybe-uninitialized once VERIFY-036 F3 changed arena_alloc. */
    memset(f, 0, sizeof *f);
    arena_init(&f->arena, f->backing, sizeof(f->backing));
    return intern_pool_init(&f->pool, &f->arena, capacity);
}

/* What intern_string gives for a C string; a view with a NULL pointer, which
   no interned one has, where it gives an error. */
static str_t interned(InternPool* pool, const char* s) {
    str_t v = str_empty();
    (void)result_str_t_Error_get_ok(intern_string(pool, str_from_cstr(s)), &v);
    return v;
}

/* =========================================================================
 * intern_pool_init — basic
 * ====================================================================== */

TEST(init_basic) {
    TestFixture f;
    EXPECT(fixture_init(&f, 64) == true);
    /* Empty string is pre-interned */
    EXPECT(intern_count(&f.pool) == 1);
    EXPECT(f.pool.capacity == 64);
}

/* =========================================================================
 * intern_pool_init — pre-interned empty string
 * ====================================================================== */

TEST(init_preinterns_empty) {
    TestFixture f;
    fixture_init(&f, 64);

    /* Interning "" should return the pre-interned view, not add a new one */
    usize before = intern_count(&f.pool);
    str_t v = interned(&f.pool, "");
    EXPECT(intern_count(&f.pool) == before);
    EXPECT(v.ptr != NULL);
    EXPECT(str_is_empty(v));
}

/* =========================================================================
 * intern_pool_init — arena exhaustion
 * ====================================================================== */

TEST(init_arena_exhaustion) {
    u8 tiny[32];
    Arena arena;
    InternPool pool;

    arena_init(&arena, tiny, sizeof(tiny));
    /* Capacity * sizeof(str_t) exceeds arena — should fail, and leave no table */
    memset(&pool, 0xAA, sizeof pool);
    EXPECT(intern_pool_init(&pool, &arena, 1000) == false);
    EXPECT(pool.entries == NULL && pool.capacity == 0u && intern_count(&pool) == 0u);
}

/* =========================================================================
 * intern_pool_init — a capacity whose table's size passes usize (VERIFY-328):
 * the product wrapped to the size of one entry, and the pool read past it
 * ====================================================================== */

TEST(init_capacity_overflow) {
    static u8 buf[256];
    Arena arena;
    InternPool pool;

    arena_init(&arena, buf, sizeof(buf));
    EXPECT(intern_pool_init(&pool, &arena, (CANON_USIZE_MAX / sizeof(str_t)) + 2u) == false);
    EXPECT(intern_pool_init(&pool, &arena, CANON_USIZE_MAX) == false);
    EXPECT(arena_used(&arena) == 0u);
}

/* =========================================================================
 * intern_pool_init — true only with the empty string in (VERIFY-328):
 * where the table left no byte for its '\0', init said true without it
 * ====================================================================== */

TEST(init_room_for_empty) {
    static u8 buf[(8u * sizeof(str_t)) + 64u];
    Arena arena;
    InternPool pool;
    usize size;
    int ready = 0;
    int refused = 0;

    for (size = 1; size <= sizeof(buf); size++) {
        arena_init(&arena, buf, size);
        if (intern_pool_init(&pool, &arena, 8)) {
            EXPECT(interned(&pool, "").ptr != NULL);
            EXPECT(intern_count(&pool) == 1u);
            ready++;
        } else {
            EXPECT(arena_used(&arena) == 0u);
            EXPECT(pool.entries == NULL && pool.capacity == 0u && intern_count(&pool) == 0u);
            refused++;
        }
    }
    EXPECT(ready > 0);
    EXPECT(refused >= (int)(8u * sizeof(str_t)));    /* the table alone is not enough */
}

/* =========================================================================
 * intern_pool_init — in memory that was used before, and just enough of it:
 * every slot but that of the empty text is empty, and nothing is written
 * behind them (VERIFY-406)
 * ====================================================================== */

TEST(init_in_used_memory) {
    static str_t used[8];
    u8* const    bytes = (u8*)used + ptr_align_padding(used, CANON_DEFAULT_ALIGN);
    const usize  room  = (4u * sizeof(str_t)) + 1u;     /* the table, and "" */
    Arena        arena;
    InternPool   pool;
    usize        texts = 0;
    usize        i;
    memset(used, 0xAA, sizeof used);
    arena_init(&arena, bytes, room);
    if (!intern_pool_init(&pool, &arena, 4u)) { EXPECT(false); return; }
    EXPECT(intern_count(&pool) == 1u);
    for (i = 0; i < 4u; i++) { if (pool.entries[i].ptr != NULL) { texts++; } }
    EXPECT(texts == 1u);
    for (i = room; i < (room + sizeof(str_t)); i++) { EXPECT(bytes[i] == 0xAAu); }
    EXPECT(interned(&pool, "").ptr != NULL && interned(&pool, "a").ptr == NULL);
}

/* =========================================================================
 * intern_string — deduplication (same content → same pointer)
 * ====================================================================== */

TEST(dedup_same_content) {
    TestFixture f;
    fixture_init(&f, 64);

    str_t s1 = interned(&f.pool, "hello");
    str_t s2 = interned(&f.pool, "hello");

    EXPECT(s1.ptr != NULL);
    EXPECT(s2.ptr != NULL);
    EXPECT(intern_equals(s1, s2));
    EXPECT(s1.ptr == s2.ptr);
    EXPECT(s1.len == s2.len);
}

/* =========================================================================
 * intern_string — distinct strings get distinct pointers
 * ====================================================================== */

TEST(distinct_strings) {
    TestFixture f;
    fixture_init(&f, 64);

    str_t s1 = interned(&f.pool, "hello");
    str_t s2 = interned(&f.pool, "world");

    EXPECT(s1.ptr != NULL);
    EXPECT(s2.ptr != NULL);
    EXPECT(!intern_equals(s1, s2));
    EXPECT(s1.ptr != s2.ptr);
}

/* =========================================================================
 * intern_string — an empty view, whatever its pointer: the pre-interned ""
 * ====================================================================== */

TEST(null_is_empty) {
    TestFixture f;
    fixture_init(&f, 64);

    str_t from_null  = interned(&f.pool, NULL);     /* str_from_cstr: NULL, 0 */
    str_t from_empty = interned(&f.pool, "");

    EXPECT(from_null.ptr != NULL);
    EXPECT(from_empty.ptr != NULL);
    EXPECT(intern_equals(from_null, from_empty));
    EXPECT(intern_count(&f.pool) == 1);
}

/* =========================================================================
 * intern_string — content is correct
 * ====================================================================== */

TEST(content_correct) {
    TestFixture f;
    fixture_init(&f, 64);
    memset(f.backing + arena_used(&f.arena), 0xAA, sizeof f.backing - arena_used(&f.arena));  /* used before */

    str_t v = interned(&f.pool, "Canon-C");
    EXPECT(str_equal(v, str_from_cstr("Canon-C")));
    EXPECT(v.len == 7);
    EXPECT(v.ptr != NULL && v.ptr[7] == '\0');    /* a C string too */
}

/* =========================================================================
 * intern_string — many distinct strings
 * ====================================================================== */

TEST(many_strings) {
    TestFixture f;
    int i;
    char buf[16] = {0};

    fixture_init(&f, 128);

    for (i = 0; i < 50; i++) {
        buf[0] = 'A' + (char)(i / 26);
        buf[1] = 'a' + (char)(i % 26);
        buf[2] = '\0';
        str_t v = interned(&f.pool, buf);
        EXPECT(v.ptr != NULL);
    }

    /* 50 distinct + 1 pre-interned empty */
    EXPECT(intern_count(&f.pool) == 51);

    /* Re-intern all — count should not change */
    for (i = 0; i < 50; i++) {
        buf[0] = 'A' + (char)(i / 26);
        buf[1] = 'a' + (char)(i % 26);
        buf[2] = '\0';
        (void)interned(&f.pool, buf);
    }
    EXPECT(intern_count(&f.pool) == 51);
}

/* =========================================================================
 * intern_string — pool full: ERR_CAPACITY_EXCEEDED for a new text, and the
 * texts in it still found
 * ====================================================================== */

TEST(pool_full) {
    TestFixture f;
    int i;
    char buf[16] = {0};
    int full = 0;

    /* Capacity 8 — pre-interned empty takes 1 slot, 7 remain */
    fixture_init(&f, 8);

    for (i = 0; i < 20; i++) {
        buf[0] = 'a' + (char)(i % 26);
        buf[1] = (char)('0' + i);
        buf[2] = '\0';
        result_str_t_Error r = intern_string(&f.pool, str_from_cstr(buf));
        if (result_str_t_Error_is_err(r)) {
            EXPECT(result_str_t_Error_unwrap_err(r) == ERR_CAPACITY_EXCEEDED);
            full++;
        }
    }

    EXPECT(full == 13);
    EXPECT(intern_count(&f.pool) == 8);
    EXPECT(interned(&f.pool, "a0").ptr != NULL);
    EXPECT(interned(&f.pool, "").ptr != NULL);
}

/* =========================================================================
 * intern_string — forty small pools, each filled to its last slot, wherever
 * the search for that slot begins; every text is found again, and one more
 * is refused (VERIFY-403)
 * ====================================================================== */

TEST(pools_filled_to_the_last_slot) {
    static TestFixture f;
    int pool;
    for (pool = 0; pool < 40; pool++) {
        const char* first[5] = { NULL, NULL, NULL, NULL, NULL };
        char text[3] = "..";
        int i;
        EXPECT(fixture_init(&f, 5));
        text[0] = (char)('0' + pool);
        for (i = 0; i < 4; i++) {
            text[1] = (char)('a' + i);
            first[i] = interned(&f.pool, text).ptr;
            EXPECT(first[i] != NULL);
        }
        EXPECT(intern_count(&f.pool) == 5u && intern_load_factor(&f.pool) >= 1.0);
        for (i = 0; i < 5; i++) {
            text[1] = (char)('a' + i);                  /* the fifth: no slot */
            EXPECT(interned(&f.pool, text).ptr == first[i]);
        }
        EXPECT(interned(&f.pool, "").ptr != NULL && intern_count(&f.pool) == 5u);
    }
    EXPECT(fixture_init(&f, 1));                        /* one slot, for "" */
    EXPECT(intern_count(&f.pool) == 1u && intern_load_factor(&f.pool) >= 1.0);
    EXPECT(interned(&f.pool, "").ptr != NULL && interned(&f.pool, "a").ptr == NULL);
}

/* =========================================================================
 * intern_string — arena full: ERR_OUT_OF_MEMORY, nothing added, and a text
 * that fits still goes in (API-003)
 * ====================================================================== */

TEST(arena_full) {
    static u8 buf[(8u * sizeof(str_t)) + 64u];
    static const char longer[] =
        "a text of more than sixty-four bytes, more than the arena has left for it";
    Arena arena;
    InternPool pool;
    result_str_t_Error r;

    arena_init(&arena, buf, sizeof(buf));
    EXPECT(intern_pool_init(&pool, &arena, 8));

    r = intern_string(&pool, str_from_cstr(longer));
    EXPECT(result_str_t_Error_is_err(r) &&
           (result_str_t_Error_unwrap_err(r) == ERR_OUT_OF_MEMORY));
    EXPECT(intern_count(&pool) == 1u);

    EXPECT(interned(&pool, "b").ptr != NULL);
    EXPECT(intern_count(&pool) == 2u);
}

/* =========================================================================
 * intern_string — part of a larger text, and a text with a zero byte
 * (API-003)
 * ====================================================================== */

TEST(any_view) {
    static u8 buf[1024];
    static const char zero[3] = { 'a', '\0', 'b' };
    const str_t line = str_from_cstr("host=alpha host");
    Arena arena;
    InternPool pool;
    str_t first = str_empty();
    str_t last  = str_empty();
    str_t with_zero = str_empty();

    arena_init(&arena, buf, sizeof(buf));
    EXPECT(intern_pool_init(&pool, &arena, 8));

    EXPECT(result_str_t_Error_get_ok(intern_string(&pool, str_take(line, 4)), &first));
    EXPECT(result_str_t_Error_get_ok(intern_string(&pool, str_skip(line, 11)), &last));
    EXPECT(intern_equals(first, last));
    EXPECT(intern_equals(first, interned(&pool, "host")));
    EXPECT((first.len == 4u) && (first.ptr[4] == '\0'));   /* a C string too */

    EXPECT(result_str_t_Error_get_ok(intern_string(&pool, str_from(zero, 3)), &with_zero));
    EXPECT((with_zero.len == 3u) && (with_zero.ptr[2] == 'b'));
    EXPECT(!intern_equals(with_zero, interned(&pool, "a")));
}

/* =========================================================================
 * intern_equals — basic
 * ====================================================================== */

TEST(equals_same) {
    TestFixture f;
    fixture_init(&f, 64);

    str_t a = interned(&f.pool, "test");
    str_t b = interned(&f.pool, "test");
    EXPECT(intern_equals(a, b));
}

TEST(equals_different) {
    TestFixture f;
    fixture_init(&f, 64);

    str_t a = interned(&f.pool, "foo");
    str_t b = interned(&f.pool, "bar");
    EXPECT(!intern_equals(a, b));
}

/* =========================================================================
 * intern_count — tracks correctly
 * ====================================================================== */

TEST(count_tracking) {
    TestFixture f;
    fixture_init(&f, 64);

    /* 1 for pre-interned "" */
    EXPECT(intern_count(&f.pool) == 1);

    (void)interned(&f.pool, "a");
    EXPECT(intern_count(&f.pool) == 2);

    (void)interned(&f.pool, "b");
    EXPECT(intern_count(&f.pool) == 3);

    /* Duplicate — no change */
    (void)interned(&f.pool, "a");
    EXPECT(intern_count(&f.pool) == 3);
}

/* =========================================================================
 * intern_load_factor — increases with insertions
 * ====================================================================== */

TEST(load_factor) {
    TestFixture f;
    f64 lf;

    fixture_init(&f, 64);

    lf = intern_load_factor(&f.pool);
    EXPECT(lf > 0.0);   /* pre-interned empty */
    EXPECT(lf < 1.0);

    (void)interned(&f.pool, "x");
    (void)interned(&f.pool, "y");
    (void)interned(&f.pool, "z");

    lf = intern_load_factor(&f.pool);
    /* 4 strings in 64 slots → ~0.0625 */
    EXPECT(lf > 0.0);
    EXPECT(lf < 1.0);
    EXPECT(intern_count(&f.pool) == 4);
}

/* =========================================================================
 * Interned views survive across later intern calls
 * ====================================================================== */

/* A pool of no slots, which intern_pool_init does not make, has no load. */
TEST(load_factor_no_slots) {
    InternPool none;
    memset(&none, 0, sizeof none);
    EXPECT((intern_load_factor(&none) >= 0.0) && (intern_load_factor(&none) <= 0.0));   /* 0, and no NaN */
}

/* What an error leaves in the caller's view: what it held. */
TEST(error_leaves_the_view) {
    str_t v = str_from_cstr("before");
    EXPECT(!result_str_t_Error_get_ok(result_str_t_Error_err(ERR_CAPACITY_EXCEEDED), &v));
    EXPECT(str_equal(v, str_from_cstr("before")));
}

/* A text whose FNV-1a hash is 0, the mark of an empty slot, is given 1, and
 * interned as any other. These 8 bytes are the shortest such text. */
TEST(hash_of_zero) {
    static const char zero[8] = { '\xd5', '\x6b', '\xb9', '\x53', '\x42', '\x87', '\x08', '\x36' };
    static TestFixture f;     /* 17 KB: not on the stack */
    str_t one = str_empty();
    str_t two = str_empty();
    fixture_init(&f, 16);
    EXPECT(intern_hash_(zero, sizeof zero) == 1u);
    EXPECT(result_str_t_Error_get_ok(intern_string(&f.pool, str_from(zero, sizeof zero)), &one));
    EXPECT(result_str_t_Error_get_ok(intern_string(&f.pool, str_from(zero, sizeof zero)), &two));
    EXPECT(one.ptr == two.ptr && one.len == sizeof zero);
    EXPECT(intern_count(&f.pool) == 2);
}

TEST(views_stable) {
    TestFixture f;
    fixture_init(&f, 64);

    str_t first = interned(&f.pool, "stable");

    /* Intern many more strings */
    (void)interned(&f.pool, "a");
    (void)interned(&f.pool, "b");
    (void)interned(&f.pool, "c");
    (void)interned(&f.pool, "d");
    (void)interned(&f.pool, "e");

    /* Original view still valid and still points to same data */
    str_t again = interned(&f.pool, "stable");
    EXPECT(intern_equals(first, again));
    EXPECT(str_equal(first, str_from_cstr("stable")));
}

/* =========================================================================
 * Interned copy is independent of input buffer
 * ====================================================================== */

TEST(copy_independence) {
    TestFixture f;
    char buf[16] = {0};

    fixture_init(&f, 64);

    cstr_copy_into(buf, sizeof(buf), "mutable");
    str_t v = interned(&f.pool, buf);

    /* Mutate the original buffer */
    buf[0] = 'X';

    /* Interned view must be unaffected */
    EXPECT(str_equal(v, str_from_cstr("mutable")));
}

/* =========================================================================
 * Entry point
 * ====================================================================== */

#ifdef CANON_FUZZING

/* True if both strings have the same length and the same bytes */
static bool same_text(str_t a, str_t b) {
    if (a.len != b.len) return false;
    if (a.len == 0) return true;
    return memcmp(a.ptr, b.ptr, a.len) == 0;
}

int LLVMFuzzerTestOneInput(const unsigned char *data, size_t size) {
    static u8 backing[8 * sizeof(str_t) + 255];
    Arena arena;
    InternPool pool;
    str_t text[8];      /* strings that went in */
    str_t view[8];      /* what the pool gave back */
    usize count = 1;    /* how many we have so far */
    usize at = 1;       /* where we are in data; byte 0 is the arena size */
    usize i;

    if (size == 0) return 0;

    /* The first byte picks the arena size, so it sometimes runs out */
    arena_init(&arena, backing, 8 * sizeof(str_t) + data[0]);
    if (!intern_pool_init(&pool, &arena, 8)) {
        /* A failed init must give all its memory back */
        if (arena_used(&arena) != 0) __builtin_trap();
        return 0;
    }

    /* The empty string is already in the pool, so it goes in our list first */
    text[0] = str_empty();
    if (!result_str_t_Error_get_ok(intern_string(&pool, text[0]), &view[0])) __builtin_trap();
    if (view[0].ptr == NULL) __builtin_trap();
    if (intern_count(&pool) != count) __builtin_trap();

    while (at < size) {
        str_t s;
        result_str_t_Error r;

        /* Cut the next string: one length byte, then its letters */
        usize len = data[at] % 16;
        at++;
        if (len > size - at) len = size - at;
        s = str_from((const char*)data + at, len);
        at += len;

        /* Look for it in our list; i == count means it is new */
        for (i = 0; i < count; i++) {
            if (same_text(text[i], s)) break;
        }

        r = intern_string(&pool, s);

        if (result_str_t_Error_is_ok(r)) {
            str_t v = result_str_t_Error_unwrap(r);

            /* Same letters, with a '\0' after them */
            if (!same_text(v, s)) __builtin_trap();
            if (v.ptr[v.len] != '\0') __builtin_trap();

            /* That '\0' must be inside the memory the arena gave out */
            if ((const u8*)v.ptr + v.len >= backing + arena_used(&arena)) __builtin_trap();

            if (i < count) {
                /* Seen before: must be the same pointer */
                if (v.ptr != view[i].ptr) __builtin_trap();
            } else {
                /* New: there must be a free slot, and a pointer of its own */
                if (count == 8) __builtin_trap();
                for (i = 0; i < count; i++) {
                    if (v.ptr == view[i].ptr) __builtin_trap();
                }
                text[count] = s;
                view[count] = v;
                count++;
            }
        } else {
            Error why = result_str_t_Error_unwrap_err(r);

            /* Only a new string may fail */
            if (i < count) __builtin_trap();

            if (count == 8) {
                if (why != ERR_CAPACITY_EXCEEDED) __builtin_trap();
            } else {
                if (why != ERR_OUT_OF_MEMORY) __builtin_trap();
                /* The arena must really have no room for it */
                if (arena_alloc(&arena, len + 1) != NULL) __builtin_trap();
            }
        }

        /* The pool's count must match ours, and never pass 8 */
        if (intern_count(&pool) != count) __builtin_trap();
        if (intern_count(&pool) > 8) __builtin_trap();
    }

    /* Intern everything again: same pointers, same letters, same count */
    for (i = 0; i < count; i++) {
        str_t v;
        if (!result_str_t_Error_get_ok(intern_string(&pool, text[i]), &v)) __builtin_trap();
        if (v.ptr != view[i].ptr) __builtin_trap();
        if (!same_text(v, text[i])) __builtin_trap();
    }
    if (intern_count(&pool) != count) __builtin_trap();

    return 0;
}

#else

/* A wrong use of each function: its contract fires, by its message. */
TEST(contracts_fire) {
    static u8         buf[512];
    static Arena      arena;
    static InternPool pool;
    static InternPool part;
    #define NO_POOL FIRES_NULL(InternPool*)
    arena_init(&arena, buf, sizeof(buf));
    EXPECT_FIRES((void)intern_pool_init(NO_POOL, &arena, 8u),   "intern_pool_init: pool is NULL");
    EXPECT_FIRES((void)intern_pool_init(&pool, FIRES_NULL(Arena*), 8u), "intern_pool_init: arena is NULL");
    EXPECT_FIRES((void)intern_pool_init(&pool, &arena, FIRES_ZERO), "intern_pool_init: capacity is 0");
    EXPECT(intern_pool_init(&pool, &arena, 8u));
    EXPECT_FIRES((void)intern_string(NO_POOL, str_from_cstr("x")), "intern_string: pool is NULL");
    part       = pool;
    part.arena = NULL;
    EXPECT_FIRES((void)intern_string(&part, str_from_cstr("x")), "intern_string: pool->arena is NULL");
    part         = pool;
    part.entries = NULL;
    EXPECT_FIRES((void)intern_string(&part, str_from_cstr("x")), "intern_string: pool->entries is NULL");
    EXPECT_FIRES((void)intern_count(NO_POOL),                   "intern_count: pool is NULL");
    EXPECT_FIRES((void)intern_load_factor(NO_POOL),             "intern_load_factor: pool is NULL");
    EXPECT(intern_count(&pool) == 1u);              /* the empty text, there from the start */
    #undef NO_POOL
}

int main(void) {
    /* intern_pool_init */
    RUN(init_basic);
    RUN(init_preinterns_empty);
    RUN(init_arena_exhaustion);
    RUN(init_capacity_overflow);
    RUN(init_room_for_empty);
    RUN(init_in_used_memory);

    /* intern_string */
    RUN(dedup_same_content);
    RUN(distinct_strings);
    RUN(null_is_empty);
    RUN(content_correct);
    RUN(many_strings);
    RUN(pool_full);
    RUN(pools_filled_to_the_last_slot);
    RUN(arena_full);
    RUN(any_view);

    /* intern_equals */
    RUN(equals_same);
    RUN(equals_different);

    /* intern_count */
    RUN(count_tracking);

    /* intern_load_factor */
    RUN(load_factor);
    RUN(load_factor_no_slots);
    RUN(hash_of_zero);
    RUN(error_leaves_the_view);

    /* Stability */
    RUN(views_stable);
    RUN(copy_independence);
    RUN(contracts_fire);

    printf("\nintern_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}

#endif /* CANON_FUZZING */
