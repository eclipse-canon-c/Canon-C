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

/* vmacros/coverage/smallvec_cover.c                              [MCDC-026]
 *
 * MC/DC for smallvec.h's conditions. They are in DEFINE_SMALLVEC's body, so
 * they are measured here, as dynvec.h's are in dynvec_cover.c, which says
 * how: each outcome is reached, inline, spilled to the heap and to an arena,
 * and without memory. spill is a helper, and refuses NULL, or a smallvec
 * that has spilled, only where its checks are compiled out, as here:
 * CANON_NO_REQUIRE, NDEBUG. as_vec needs a vec's type and init alone
 * (VERIFY-382).
 */
#define CANON_CONTRACT_IMPL

#include "test/support/cover_check.h"
#include "test/support/memory_failures.h"
#include "data/convenience/smallvec.h"

typedef struct { int* data; usize len; usize cap; } vec_int;
static inline vec_int vec_int_init(int* data, usize cap) {
    vec_int v;
    v.data = data;
    v.len  = 0;
    v.cap  = cap;
    return v;
}

#undef malloc
#define malloc(size) g_malloc(size)
DEFINE_SMALLVEC(int, 4)
#undef malloc

static const int g_more[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };

static void queries(void) {
    smallvec_int v = smallvec_int_init();
    int out = 0;

    EXPECT(smallvec_int_len(NULL) == 0u);
    EXPECT(smallvec_int_capacity(NULL) == 0u);
    EXPECT(smallvec_int_is_empty(NULL));
    EXPECT(smallvec_int_is_empty(&v));
    EXPECT(!smallvec_int_using_inline(NULL));
    EXPECT(smallvec_int_using_inline(&v));
    EXPECT(smallvec_int_data(NULL) == NULL);
    EXPECT(smallvec_int_first(NULL) == NULL);
    EXPECT(smallvec_int_first(&v) == NULL);
    EXPECT(smallvec_int_last(NULL) == NULL);
    EXPECT(smallvec_int_last(&v) == NULL);

    EXPECT(smallvec_int_push(&v, 7));
    EXPECT(smallvec_int_len(&v) == 1u);
    EXPECT(smallvec_int_capacity(&v) == 4u);
    EXPECT(!smallvec_int_is_empty(&v));
    EXPECT(smallvec_int_data(&v) == v.inline_buf);
    EXPECT(smallvec_int_first(&v) == v.inline_buf);
    EXPECT(smallvec_int_last(&v) == v.inline_buf);
    EXPECT(!smallvec_int_get(NULL, 0, &out));
    EXPECT(!smallvec_int_get(&v, 0, NULL));
    EXPECT(!smallvec_int_get(&v, 1, &out));
    EXPECT(smallvec_int_get(&v, 0, &out));
    EXPECT(out == 7);
    EXPECT(smallvec_int_get_unchecked(&v, 0) == 7);
    EXPECT(smallvec_int_as_vec(&v).len == 1u);
    smallvec_int_free(NULL);
    smallvec_int_free(&v);                          /* inline: nothing to free */
}

static void elements(void) {
    smallvec_int v = smallvec_int_init();
    int out = 0;

    EXPECT(!smallvec_int_push(NULL, 1));
    EXPECT(smallvec_int_extend(&v, g_more, 3));     /* 1 2 3                */
    EXPECT(!smallvec_int_insert(NULL, 0, 9));
    EXPECT(!smallvec_int_insert(&v, 4, 9));
    EXPECT(smallvec_int_insert(&v, 3, 4));          /* at the end           */
    EXPECT(smallvec_int_insert(&v, 0, 9));          /* full: it spills      */
    EXPECT(!smallvec_int_using_inline(&v));
    EXPECT(smallvec_int_capacity(&v) == 8u);
    EXPECT(smallvec_int_get_unchecked(&v, 4) == 4);

    EXPECT(!smallvec_int_remove(NULL, 0, &out));
    EXPECT(!smallvec_int_remove(&v, 0, NULL));
    EXPECT(!smallvec_int_remove(&v, 5, &out));
    EXPECT(smallvec_int_remove(&v, 0, &out));       /* the rest moves       */
    EXPECT(out == 9);
    EXPECT(smallvec_int_remove(&v, 3, &out));       /* the last: none does  */
    EXPECT(out == 4);
    EXPECT(!smallvec_int_pop(NULL, &out));
    EXPECT(!smallvec_int_pop(&v, NULL));
    EXPECT(smallvec_int_pop(&v, &out));
    EXPECT(out == 3);
    smallvec_int_clear(NULL);
    smallvec_int_clear(&v);
    EXPECT(!smallvec_int_pop(&v, &out));            /* empty                */
    smallvec_int_free(&v);
}

static void capacity(void) {
    smallvec_int v = smallvec_int_init();
    int i = 0;

    EXPECT(!smallvec_int_extend(NULL, g_more, 1));
    EXPECT(!smallvec_int_extend(&v, NULL, 1));
    EXPECT(smallvec_int_extend(&v, g_more, 0));
    EXPECT(smallvec_int_extend(&v, g_more, 1));
    EXPECT(!smallvec_int_extend(&v, g_more, CANON_USIZE_MAX));       /* no array's */
    EXPECT(!smallvec_int_extend(&v, g_more, CANON_USIZE_MAX / sizeof(int)));
    EXPECT(smallvec_int_using_inline(&v));
    EXPECT(smallvec_int_len(&v) == 1u);
    EXPECT(smallvec_int_extend(&v, g_more, 8));     /* spills: twice 4 is less */
    EXPECT(smallvec_int_capacity(&v) == 9u);
    EXPECT(!smallvec_int_push(&v, 9));              /* full, and spilled    */
    EXPECT(!smallvec_int_insert(&v, 0, 9));
    EXPECT(!smallvec_int_extend(&v, g_more, 1));
    EXPECT(!smallvec_int_spill(&v, 16));            /* once only            */
    EXPECT(!smallvec_int_spill(NULL, 16));
    EXPECT(smallvec_int_get(&v, 8, &i));
    EXPECT(i == 8);
    smallvec_int_free(&v);
    EXPECT(smallvec_int_using_inline(&v));
}

static void in_an_arena(void) {
    static unsigned char memory[256];
    Arena arena;
    smallvec_int v;

    arena_init(&arena, memory, sizeof(memory));
    v = smallvec_int_init_arena(&arena);
    EXPECT(smallvec_int_extend(&v, g_more, 4));
    EXPECT(smallvec_int_push(&v, 5));               /* full: into the arena */
    EXPECT(!smallvec_int_using_inline(&v));
    EXPECT(smallvec_int_get_unchecked(&v, 4) == 5);
    smallvec_int_free(&v);                          /* the arena's: not freed */
    v = smallvec_int_init_arena(&arena);
    EXPECT(!smallvec_int_spill(&v, CANON_USIZE_MAX));   /* its bytes pass usize */
    EXPECT(smallvec_int_using_inline(&v));
}

static void without_memory(void) {
    smallvec_int v = smallvec_int_init();

    EXPECT(smallvec_int_extend(&v, g_more, 4));
    g_malloc = no_memory;
    EXPECT(!smallvec_int_push(&v, 5));
    EXPECT(!smallvec_int_insert(&v, 0, 5));
    EXPECT(!smallvec_int_extend(&v, g_more, 1));
    g_malloc = some_memory;
    EXPECT(smallvec_int_using_inline(&v));          /* as it was            */
    EXPECT(smallvec_int_len(&v) == 4u);
    EXPECT(smallvec_int_get_unchecked(&v, 3) == 4);
    (void)g_realloc;                                /* smallvec has none    */
}

int main(void) {
    queries();
    elements();
    capacity();
    in_an_arena();
    without_memory();
    return g_unmet;
}
