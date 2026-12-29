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

/* vmacros/coverage/typed_cover.c                                 [MCDC-027]
 *
 * MC/DC for the conditions of five macros that make functions at a type and
 * had no measure before VERIFY-382: DEFINE_SLICE (core/slice.h),
 * DEFINE_BORROWED_SLICE (semantics/borrow.h), DEFINE_OWNED and
 * DEFINE_BORROWED (core/ownership.h) and DEFINE_PRIORITY_QUEUE
 * (data/priority_queue.h). GCC stamps a macro's conditions to the line that
 * uses it, here one line each. DEFINE_VEC_SLICE's are in vec_cover.c's row,
 * and DEFINE_QUEUE's functions have none. A slice of NULL with a length, and
 * one longer than any array, are made here by hand: _from refuses the first
 * where its check is on. Flags: CANON_NO_REQUIRE, NDEBUG, and
 * CANON_LIFETIME_DEBUG, for the two conditions that a borrow has with it.
 */
#define CANON_CONTRACT_IMPL
#define CANON_LIFETIME_DEBUG

#include "test/support/cover_check.h"
#include "core/slice.h"
#include "core/ownership.h"
#include "semantics/borrow.h"
#include "semantics/option/option.h"
#include "data/priority_queue.h"

CANON_OPTION(int)
DEFINE_SLICE(int)
DEFINE_BORROWED_SLICE(int)
DEFINE_OWNED(int)
DEFINE_BORROWED(int)
DEFINE_PRIORITY_QUEUE(int)

static int g_three[3] = { 1, 2, 3 };

static void slices(void) {
    const slice_int s     = slice_int_from(g_three, 3);
    const slice_int none  = slice_int_empty();
    const slice_int short_ = slice_int_from(g_three, 0);
    int out = 0;

    EXPECT(slice_int_len(s) == 3u);
    EXPECT(slice_int_is_empty(none));
    EXPECT(!slice_int_get(none, 0, &out));
    EXPECT(!slice_int_get(s, 0, NULL));
    EXPECT(!slice_int_get(s, 3, &out));
    EXPECT(slice_int_get(s, 2, &out));
    EXPECT(out == 3);
    EXPECT(slice_int_get_unchecked(s, 1) == 2);
    EXPECT(slice_int_at(none, 0) == NULL);
    EXPECT(slice_int_at(s, 3) == NULL);
    EXPECT(slice_int_at(s, 0) == g_three);
    EXPECT(slice_int_first(none) == NULL);
    EXPECT(slice_int_first(short_) == NULL);
    EXPECT(slice_int_first(s) == g_three);
    EXPECT(slice_int_last(none) == NULL);
    EXPECT(slice_int_last(short_) == NULL);
    EXPECT(slice_int_last(s) == &g_three[2]);

    EXPECT(slice_int_len(slice_int_slice(none, 0, 1)) == 0u);
    EXPECT(slice_int_len(slice_int_slice(s, 3, 4)) == 0u);
    EXPECT(slice_int_len(slice_int_slice(s, 1, 9)) == 2u);      /* cut at 3 */
    EXPECT(slice_int_len(slice_int_slice(s, 2, 1)) == 0u);
    EXPECT(slice_int_len(slice_int_take(s, 2)) == 2u);
    EXPECT(slice_int_len(slice_int_skip(none, 0)) == 0u);
    EXPECT(slice_int_len(slice_int_skip(s, 3)) == 0u);
    EXPECT(slice_int_len(slice_int_skip(s, 1)) == 2u);
    EXPECT(slice_int_as_bytes(none).len == 0u);
    EXPECT(slice_int_as_bytes(s).len == 3u * sizeof(int));
    EXPECT(slice_int_as_cbytes(none).len == 0u);
    EXPECT(slice_int_as_cbytes(s).len == 3u * sizeof(int));
}

static void borrows(void) {
    const slice_int s = slice_int_from(g_three, 3);
    const lifetime_t alive = { 7u, true };
    const borrowed_slice_int none  = borrowed_slice_int_empty();
    const borrowed_slice_int plain = borrowed_slice_int_from(s, g_three);
    const borrowed_slice_int no_lt = borrowed_slice_int_from_lifetime(s, NULL, g_three);
    const borrowed_slice_int lt    = borrowed_slice_int_from_lifetime(s, &alive, g_three);
    const borrowed_slice_int wide  = borrowed_slice_int_from(slice_int_from(g_three, CANON_USIZE_MAX), NULL);

    EXPECT(borrowed_slice_int_get(NULL).len == 0u);
    EXPECT(borrowed_slice_int_get(&plain).len == 3u);           /* no token */
    EXPECT(borrowed_slice_int_get(&no_lt).len == 3u);
    EXPECT(borrowed_slice_int_get(&lt).len == 3u);              /* a token  */
    EXPECT(borrowed_slice_int_len(NULL) == 0u);
    EXPECT(borrowed_slice_int_len(&lt) == 3u);
    EXPECT(!borrowed_slice_int_is_valid(NULL));
    EXPECT(!borrowed_slice_int_is_valid(&none));
    EXPECT(borrowed_slice_int_is_valid(&lt));
    EXPECT(borrowed_slice_int_at(NULL, 0) == NULL);
    EXPECT(borrowed_slice_int_at(&none, 0) == NULL);
    EXPECT(borrowed_slice_int_at(&lt, 3) == NULL);
    EXPECT(borrowed_slice_int_at(&lt, 2) == &g_three[2]);
    EXPECT(borrowed_slice_int_at(&no_lt, 2) == &g_three[2]);    /* no token */
    EXPECT(borrowed_slice_int_slice(lt, 1, 3).slice.len == 2u);
    EXPECT(borrowed_slice_int_as_bytes(NULL).bytes.len == 0u);
    EXPECT(borrowed_slice_int_as_bytes(&none).bytes.len == 0u);
    EXPECT(borrowed_slice_int_as_bytes(&wide).bytes.len == 0u); /* its bytes pass usize */
    EXPECT(borrowed_slice_int_as_bytes(&lt).bytes.len == 3u * sizeof(int));
}

static void given_back(int* p) { *p = 0; }

static void owners(void) {
    int value = 5;
    owned_int o = owned_int_wrap(&value);
    borrowed_int b = borrowed_int_from(&value);

    EXPECT(!owned_int_is_valid(NULL));
    EXPECT(owned_int_is_valid(&o));
    EXPECT(owned_int_borrow(&o) == &value);
    owned_int_drop(&o, given_back);
    EXPECT(value == 0);
    EXPECT(!owned_int_is_valid(&o));
    owned_int_drop(&o, given_back);                 /* nothing left to drop */
    o = owned_int_wrap(&value);
    EXPECT(owned_int_unwrap(&o) == &value);

    EXPECT(!borrowed_int_is_valid(NULL));
    EXPECT(borrowed_int_is_valid(&b));
    EXPECT(borrowed_int_get(&b) == &value);
    b = borrowed_int_from(NULL);
    EXPECT(!borrowed_int_is_valid(&b));
}

static int order(const void* a, const void* b, void* ctx) {
    (void)ctx;
    return *(const int*)a - *(const int*)b;
}

static void queues(void) {
    int buf[2];
    pq_int q;

    pq_int_init(&q, buf, 2, order, NULL);
    EXPECT(!pq_int_peek_option(&q).has_value);      /* empty                */
    EXPECT(!pq_int_pop_option(&q).has_value);
    EXPECT(pq_int_push(&q, 4));
    EXPECT(pq_int_push(&q, 3));
    EXPECT(pq_int_peek_option(&q).value == 3);      /* the first in order   */
    EXPECT(pq_int_pop_option(&q).value == 3);
}

int main(void) {
    slices();
    borrows();
    owners();
    queues();
    return g_unmet;
}
