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

/* vmacros/coverage/dynvec_cover.c                                [MCDC-025]
 *
 * MC/DC for dynvec.h's conditions. They are in DEFINE_DYNVEC's body, which
 * GCC stamps to the line that uses the macro, so they are measured here and
 * not in test/data/convenience/dynvec_test.c, whose rows the coverage table
 * leaves out. Each outcome of each condition is reached: without memory,
 * with a block that moves and one that does not, with a source below, in
 * and above the buffer, and at counts whose bytes pass usize. grow is a
 * helper, and refuses NULL only where its check is compiled out, as here:
 * CANON_NO_REQUIRE, NDEBUG. What is expected is checked, and what the
 * checks test is in test/support/cover_check.h, so that this file's row
 * holds dynvec.h's conditions alone (VERIFY-382).
 */
#define CANON_CONTRACT_IMPL

#include "test/support/cover_check.h"
#include "test/support/memory_failures.h"
#include "data/convenience/dynvec.h"

#undef malloc
#undef realloc
#define malloc(size)       g_malloc(size)
#define realloc(old, size) g_realloc(old, size)
DEFINE_DYNVEC(int)
#undef malloc
#undef realloc

static const int g_below[4] = { 1, 2, 3, 4 };       /* read only data: below the heap */

static void queries(void) {
    dynvec_int v = dynvec_int_init();
    int out = 0;

    EXPECT(dynvec_int_len(NULL) == 0u);
    EXPECT(dynvec_int_capacity(NULL) == 0u);
    EXPECT(dynvec_int_is_empty(NULL));
    EXPECT(dynvec_int_is_empty(&v));
    EXPECT(dynvec_int_data(NULL) == NULL);
    EXPECT(dynvec_int_first(NULL) == NULL);
    EXPECT(dynvec_int_first(&v) == NULL);
    EXPECT(dynvec_int_last(NULL) == NULL);
    EXPECT(dynvec_int_last(&v) == NULL);

    EXPECT(dynvec_int_push(&v, 7));
    EXPECT(dynvec_int_len(&v) == 1u);
    EXPECT(dynvec_int_capacity(&v) == 8u);
    EXPECT(!dynvec_int_is_empty(&v));
    EXPECT(dynvec_int_data(&v) == v.data);
    EXPECT(dynvec_int_first(&v) == v.data);
    EXPECT(dynvec_int_last(&v) == v.data);

    EXPECT(!dynvec_int_get(NULL, 0, &out));
    EXPECT(!dynvec_int_get(&v, 0, NULL));
    EXPECT(!dynvec_int_get(&v, 1, &out));
    EXPECT(dynvec_int_get(&v, 0, &out));
    EXPECT(out == 7);
    EXPECT(dynvec_int_get_unchecked(&v, 0) == 7);
    EXPECT(!dynvec_int_set(NULL, 0, 8));
    EXPECT(!dynvec_int_set(&v, 1, 8));
    EXPECT(dynvec_int_set(&v, 0, 8));
    EXPECT(v.data[0] == 8);
    dynvec_int_free(&v);
    dynvec_int_free(NULL);
}

static void elements(void) {
    dynvec_int v = dynvec_int_with_capacity(2);
    int out = 0;

    EXPECT(!dynvec_int_push(NULL, 1));
    EXPECT(dynvec_int_push(&v, 1));
    EXPECT(!dynvec_int_insert(NULL, 0, 2));
    EXPECT(!dynvec_int_insert(&v, 2, 2));
    EXPECT(dynvec_int_insert(&v, 1, 3));            /* at the end           */
    EXPECT(dynvec_int_insert(&v, 1, 2));            /* full, in the middle  */
    EXPECT(v.data[1] == 2);
    EXPECT(v.data[2] == 3);

    EXPECT(!dynvec_int_remove(NULL, 0, &out));
    EXPECT(!dynvec_int_remove(&v, 0, NULL));
    EXPECT(!dynvec_int_remove(&v, 3, &out));
    EXPECT(dynvec_int_remove(&v, 0, &out));         /* the rest moves       */
    EXPECT(out == 1);
    EXPECT(dynvec_int_remove(&v, 1, &out));         /* the last: none does  */
    EXPECT(out == 3);
    EXPECT(!dynvec_int_pop(NULL, &out));
    EXPECT(!dynvec_int_pop(&v, NULL));
    EXPECT(dynvec_int_pop(&v, &out));
    EXPECT(out == 2);
    EXPECT(!dynvec_int_pop(&v, &out));              /* empty                */
    dynvec_int_clear(NULL);
    dynvec_int_clear(&v);
    dynvec_int_free(&v);
}

static void extends(void) {
    dynvec_int v = dynvec_int_init();
    int above[4] = { 5, 6, 7, 8 };                  /* the stack: above the heap */

    EXPECT(!dynvec_int_extend(NULL, above, 1));
    EXPECT(!dynvec_int_extend(&v, NULL, 1));
    EXPECT(dynvec_int_extend(&v, above, 0));
    EXPECT(dynvec_int_extend(&v, above, 4));        /* no buffer yet        */
    EXPECT(dynvec_int_extend(&v, above, 4));        /* fits its eight       */
    EXPECT((uintptr_t)g_below < (uintptr_t)v.data);
    EXPECT((uintptr_t)above > (uintptr_t)v.data);
    EXPECT(dynvec_int_extend(&v, g_below, 4));      /* grows, from below    */
    EXPECT(dynvec_int_extend(&v, above, 4));
    EXPECT(dynvec_int_extend(&v, above, 4));        /* grows, from above    */
    EXPECT(dynvec_int_extend(&v, v.data, 12));      /* fits its 32          */
    EXPECT(v.len == v.cap);
    EXPECT(dynvec_int_extend(&v, v.data + 8, 4));   /* grows, from itself   */
    EXPECT(v.data[32] == 1);
    EXPECT(v.data[35] == 4);
    EXPECT(!dynvec_int_extend(&v, above, CANON_USIZE_MAX));   /* len + count */
    EXPECT(v.len == 36u);
    dynvec_int_free(&v);
}

static void capacity(void) {
    dynvec_int v = dynvec_int_with_capacity(0);
    EXPECT(v.data == NULL);
    v = dynvec_int_with_capacity(CANON_USIZE_MAX);  /* its bytes pass usize */
    EXPECT(v.data == NULL);

    EXPECT(!dynvec_int_grow(NULL, 1));              /* its check is off     */
    EXPECT(!dynvec_int_reserve(NULL, 1));
    EXPECT(!dynvec_int_reserve(&v, CANON_USIZE_MAX));
    v.cap = CANON_USIZE_MAX - 1u;                   /* no memory holds one: */
    EXPECT(!dynvec_int_grow(&v, CANON_USIZE_MAX));  /* its double passes it */
    v.cap = 0;

    g_realloc = same_block;
    EXPECT(dynvec_int_reserve(&v, 9));              /* a first block        */
    EXPECT(v.cap == 9u);
    EXPECT(dynvec_int_reserve(&v, 9));              /* enough               */
    EXPECT(dynvec_int_reserve(&v, 10));             /* the same one, longer */
    EXPECT(v.cap == 18u);
    EXPECT(dynvec_int_push(&v, 1));

    EXPECT(dynvec_int_shrink_to_fit(NULL));
    EXPECT(dynvec_int_shrink_to_fit(&v));           /* the same one, shorter */
    EXPECT(v.cap == 1u);
    EXPECT(dynvec_int_shrink_to_fit(&v));           /* nothing to give back */
    EXPECT(dynvec_int_reserve(&v, 4));
    g_realloc = another_block;
    EXPECT(dynvec_int_shrink_to_fit(&v));           /* another one          */
    EXPECT(v.data[0] == 1);
    g_realloc = any_block;
    EXPECT(dynvec_int_reserve(&v, 4));
    dynvec_int_clear(&v);
    EXPECT(dynvec_int_shrink_to_fit(&v));           /* empty: given back    */
    EXPECT(v.data == NULL);
}

static void without_memory(void) {
    dynvec_int v;
    int* buffer = NULL;

    g_malloc = no_memory;
    v = dynvec_int_with_capacity(2);
    EXPECT(v.cap == 0u);
    g_malloc = some_memory;
    v = dynvec_int_with_capacity(2);
    EXPECT(dynvec_int_push(&v, 1));
    buffer = v.data;

    g_realloc = no_block;
    EXPECT(!dynvec_int_shrink_to_fit(&v));
    EXPECT(dynvec_int_push(&v, 2));
    EXPECT(!dynvec_int_push(&v, 3));
    EXPECT(!dynvec_int_insert(&v, 0, 3));
    EXPECT(!dynvec_int_extend(&v, g_below, 4));
    EXPECT(!dynvec_int_reserve(&v, 3));
    g_realloc = any_block;
    EXPECT(v.data == buffer);                       /* as it was            */
    EXPECT(v.len == 2u);
    EXPECT(v.cap == 2u);
    EXPECT(v.data[1] == 2);
    dynvec_int_free(&v);
}

int main(void) {
    queries();
    elements();
    extends();
    capacity();
    without_memory();
    return g_unmet;
}
