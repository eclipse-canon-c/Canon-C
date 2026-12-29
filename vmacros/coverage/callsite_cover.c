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

/* vmacros/coverage/callsite_cover.c                              [MCDC-028]
 *
 * MC/DC for the conditions of the macros that expand where they are used:
 * the loops over an array, a bitset, a range and a hashmap, DEFER, the
 * propagation macros of Option, Result and Diag, the typed arena
 * allocations, checked_min and checked_max, CANON_DROP_IF,
 * ALGO_SORT_TYPED and the checked log macros (VERIFY-382). ALGO_FOLD's and
 * ALGO_FOLD_RESULT's are in fold_cover.c. GCC stamps a macro's conditions to
 * the line of each use, so each is used once, in a function of its own that
 * main calls for each outcome. Not here: require's and ensure's, whose
 * tests are in contract_test.c and which the coverage build compiles out;
 * and the alignment macros', which the compiler decides. The log macros have
 * their condition where NDEBUG is not defined, so it is not. Flags:
 * CANON_NO_REQUIRE.
 */
#define CANON_CONTRACT_IMPL

#include "test/support/cover_check.h"
#include "core/arena.h"
#include "core/ownership.h"
#include "core/primitives/checked.h"
#include "core/scope.h"
#include "semantics/option/option.h"
#include "semantics/result/result.h"
#include "semantics/diag.h"
#include "algo/sort/sort.h"
#include "data/array.h"
#include "data/bitset.h"
#include "data/range.h"
#include "util/log/log.h"
#include "util/log/log_macros.h"

static u64  hash_u64(const u64* k, void* ctx) { (void)ctx; return *k * 0x9E3779B97F4A7C15u; }
static bool eq_u64(const u64* a, const u64* b, void* ctx) { (void)ctx; return *a == *b; }
#define HASHMAP_KEY_TYPE u64
#define HASHMAP_VAL_TYPE int
#define HASHMAP_HASH_FN  hash_u64
#define HASHMAP_EQ_FN    eq_u64
#include "data/hashmap/hashmap.h"
#include "test/support/hashmap_vecs.h"
#include "data/hashmap/hashmap_range.h"

/* TRY_SOME, UNWRAP_OR_DEFAULT, UNWRAP_OR and TRY_UNWRAP are GNU C's
 * statement expressions, which -Wpedantic reports at each use. */
#pragma GCC diagnostic ignored "-Wpedantic"

CANON_RESULT(int, Error)
DEFINE_SLICE(int)
DEFINE_ARRAY(int, 3)

/* ── loops ──────────────────────────────────────────────────────────────── */

static int over_array(const array_int_3* a) {
    int sum = 0;
    ARRAY_FOR(int, 3, a, i) { sum += a->items[i]; }
    return sum;
}

static int over_array_ptr(array_int_3* a) {
    int sum = 0;
    ARRAY_FOR_PTR(int, 3, a, p) { sum += *p; }
    return sum;
}

static usize over_bitset(const Bitset* bs) {
    usize sum = 0;
    BITSET_FOR_EACH(bs, i) { sum += i; }
    return sum;
}

static isize over_range(range r) {
    isize sum = 0;
    isize i = 0;
    RANGE_FOR(i, r) { sum += i; }
    return sum;
}

static int over_map(const hashmap* map) {
    const u64* k = NULL;
    const int* v = NULL;
    int sum = 0;
    HASHMAP_FOR_EACH(map, k, v) { sum += *v; }
    return sum;
}

static int deferred(void) {
    int n = 1;
    DEFER(n *= 10) { n += 1; }
    return n;
}

static void loops(void) {
    array_int_3 a = { { 2, 2, 2 } };
    u64 words[1];
    Bitset bs;
    hashmap_slot slots[8];
    hashmap map;
    const u64 key = 5;
    const int val = 6;

    EXPECT(over_array(&a) == 6);
    EXPECT(over_array(NULL) == 0);
    EXPECT(over_array_ptr(&a) == 6);
    EXPECT(over_array_ptr(NULL) == 0);
    bitset_init(&bs, words, 64);
    EXPECT(over_bitset(&bs) == 0u);
    bitset_set(&bs, 3);
    bitset_set(&bs, 60);
    EXPECT(over_bitset(&bs) == 63u);
    EXPECT(over_range(range_make(0, 4, 1)) == 6);
    EXPECT(result__Bool_Error_is_ok(hashmap_init(&map, bytes_from(slots, sizeof(slots)), 8, NULL)));
    EXPECT(over_map(&map) == 0);
    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&map, &key, &val)));
    EXPECT(result__Bool_Error_is_ok(hashmap_insert(&map, &key, &val)));  /* the key it has */
    EXPECT(over_map(&map) == 6);
    EXPECT(deferred() == 20);
}

/* ── propagation ────────────────────────────────────────────────────────── */

static int half(option_int o) {
    const int n = TRY_SOME(int, o, -1);
    return n / 2;
}

static int or_default(option_int o) { return UNWRAP_OR_DEFAULT(int, o, 7); }

static result_int_Error passed(result_int_Error r) {
    TRY(int, Error, r);
    return result_int_Error_ok(1);
}

static result_int_Error remapped(result_int_Error r) {
    TRY_REMAP(int, Error, r, ERR_IO_FAILED);
    return result_int_Error_ok(2);
}

static int or_fallback(result_int_Error r) { return UNWRAP_OR(int, Error, r, 9); }

static result_int_Error unwrapped(result_int_Error r) {
    const int n = TRY_UNWRAP(int, Error, r);
    return result_int_Error_ok(n + 1);
}

static bool returned_if(bool wrong, Diag* d) {
    DIAG_RETURN_IF(wrong, d, ERR_INVALID_ARG, "wrong", false);
    return true;
}

static bool propagated(bool done, Diag* d) {
    DIAG_PROPAGATE(done, d, ERR_IO_FAILED, "not done", false);
    return true;
}

#define snprintf(...) printed(snprintf(__VA_ARGS__))
static void formatted(Diag* d, char* buf, usize size) {
    DIAG_PUSH_FMT(d, ERR_IO_FAILED, buf, size, "code %d", 4);
}
#undef snprintf

static void propagation(void) {
    const result_int_Error ok  = result_int_Error_ok(3);
    const result_int_Error bad = result_int_Error_err(ERR_INVALID_ARG);
    Diag d = diag_init();
    char buf[16];

    EXPECT(half(option_int_some(8)) == 4);
    EXPECT(half(option_int_none()) == -1);
    EXPECT(or_default(option_int_some(8)) == 8);
    EXPECT(or_default(option_int_none()) == 7);
    EXPECT(result_int_Error_unwrap(passed(ok)) == 1);
    EXPECT(result_int_Error_unwrap_err(passed(bad)) == ERR_INVALID_ARG);
    EXPECT(result_int_Error_unwrap(remapped(ok)) == 2);
    EXPECT(result_int_Error_unwrap_err(remapped(bad)) == ERR_IO_FAILED);
    EXPECT(or_fallback(ok) == 3);
    EXPECT(or_fallback(bad) == 9);
    EXPECT(result_int_Error_unwrap(unwrapped(ok)) == 4);
    EXPECT(result_int_Error_unwrap_err(unwrapped(bad)) == ERR_INVALID_ARG);

    EXPECT(returned_if(false, &d));
    EXPECT(!returned_if(true, &d));
    EXPECT(propagated(true, &d));
    EXPECT(!propagated(false, &d));
    EXPECT(diag_depth(&d) == 2u);
    formatted(&d, buf, sizeof(buf));
    EXPECT(buf[5] == '4');
    g_print_fails = true;
    formatted(&d, buf, sizeof(buf));
    g_print_fails = false;
    EXPECT(buf[0] == '\0');
}

/* ── the others ─────────────────────────────────────────────────────────── */

static const int* ints(Arena* arena, usize n) { return arena_alloc_array(arena, int, n); }
static const int* zeros(Arena* arena, usize n) { return arena_alloc_array_zero(arena, int, n); }
static int smaller(int a, int b) { return checked_min(a, b); }
static int larger(int a, int b)  { return checked_max(a, b); }

static int g_dropped = 0;
static void count_drop(int* p) { g_dropped += *p; }
static void drop_if(int* p) { CANON_DROP_IF(p, count_drop); }

static int order(const void* a, const void* b, void* ctx) {
    (void)ctx;
    return *(const int*)a - *(const int*)b;
}
static void sorted(int* items, usize len) { ALGO_SORT_TYPED(items, len, int, order, NULL); }

/* An argument that no format here reads: with none, GCC takes a format that is
 * no literal for a mistake (-Wformat-security), as it is in a program. */
static void log_info(const char* fmt)  { LOG_INFO_CHECKED(fmt, 0); }
static void log_warn(const char* fmt)  { LOG_WARN_CHECKED(fmt, 0); }
static void log_error(const char* fmt) { LOG_ERROR_CHECKED(fmt, 0); }

static void others(void) {
    static unsigned char memory[256];
    static int many[ALGO_SORT_STACK_TEMP_MAX + 1];
    int two[2] = { 2, 1 };
    int one = 1;
    Arena arena;

    arena_init(&arena, memory, sizeof(memory));
    EXPECT(ints(&arena, 4) != NULL);
    EXPECT(ints(&arena, CANON_USIZE_MAX) == NULL);      /* its bytes pass usize */
    EXPECT(zeros(&arena, 4) != NULL);
    EXPECT(zeros(&arena, CANON_USIZE_MAX) == NULL);
    EXPECT(smaller(1, 2) == 1);
    EXPECT(smaller(2, 1) == 1);
    EXPECT(larger(1, 2) == 2);
    EXPECT(larger(2, 1) == 2);
    drop_if(NULL);
    drop_if(&one);
    EXPECT(g_dropped == 1);

    sorted(two, 2);                                     /* its own space        */
    EXPECT(two[0] == 1);
    many[0] = 3;
    sorted(many, ALGO_SORT_STACK_TEMP_MAX + 1);         /* too many: in place   */
    EXPECT(many[ALGO_SORT_STACK_TEMP_MAX] == 3);

    log_info("written");
    log_warn("written");
    log_error("written");
    log_info(NULL);                                     /* no format: refused   */
    log_warn(NULL);
    log_error(NULL);
}

int main(void) {
    loops();
    propagation();
    others();
    return g_unmet;
}
