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
 * @file separate_compilation_test.c
 * @brief The separate-compilation path of vec, stack, deque, queue, Option,
 *        Result and algo/
 *
 * VERIFY-049 S1: DECLARE_VEC and DECLARE_DEQUE did not compile at all
 * (`borrowed((type)*)` expands to `(type)*`), and no test used any DECLARE_*
 * container macro, so the path every container header documents for
 * multi-file programs had never been built. This test is that path: the
 * declarations come from separate_compilation_api.h, the definitions from
 * separate_compilation_defs.c, a second translation unit linked in, and each
 * container is used through the declarations alone.
 *
 * VERIFY-330: algo/'s generic functions the same way. Each module documents
 * the pair X_decl.h and X_defn.h, and no test had built one: map's two gave
 * its function types twice, which C99 does not allow.
 *
 * VERIFY-335: a Result the same way, which no test had built either.
 *
 * VERIFY-339: algo/'s macros and slice functions on those declarations.
 *
 * OWN-004: the lifetime ids of two translation units, which have a counter
 * each. Nothing had compared them.
 */
#define CANON_CONTRACT_IMPL
#include "separate_compilation_api.h"

#include <stdio.h>

static int g_failures = 0;
#define EXPECT(cond) do { if (!(cond)) { \
    printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); g_failures++; } } while (0)

static void test_vec(void) {
    SepTask buf[3];
    vec_SepTask v = vec_SepTask_init(buf, 3);
    SepTask a = {1};
    SepTask b = {2};
    EXPECT(result__Bool_Error_is_ok(vec_SepTask_push(&v, a)));
    EXPECT(vec_SepTask_try_push(&v, b));
    EXPECT(vec_SepTask_len(&v) == 2);
    option_SepTask o = vec_SepTask_pop_option(&v);
    EXPECT(option_SepTask_is_some(o) && o.value.id == 2);   /* option's own definition, linked */
}

static void test_stack(void) {
    SepTask buf[2];
    stack_SepTask s;
    stack_SepTask_init(&s, buf, 2);
    SepTask a = {10};
    SepTask b = {20};
    SepTask c = {30};
    EXPECT(result__Bool_Error_is_ok(stack_SepTask_push(&s, a)));
    EXPECT(stack_SepTask_try_push(&s, b));
    EXPECT(!stack_SepTask_try_push(&s, c));   /* full */
    option_SepTask top = stack_SepTask_peek_option(&s);
    EXPECT(top.has_value && top.value.id == 20);
    SepTask out = {0};
    EXPECT(result__Bool_Error_is_ok(stack_SepTask_pop(&s, &out)) && out.id == 20);
    EXPECT(stack_SepTask_len(&s) == 1);
}

static void test_queue(void) {
    SepTask buf[2];
    queue_SepTask q;
    queue_SepTask_init(&q, buf, 2);
    SepTask a = {7};
    SepTask b = {8};
    EXPECT(result__Bool_Error_is_ok(queue_SepTask_enqueue(&q, a)));
    EXPECT(result__Bool_Error_is_ok(queue_SepTask_enqueue(&q, b)));
    option_SepTask first = queue_SepTask_dequeue_option(&q);
    EXPECT(first.has_value && first.value.id == 7);   /* FIFO */
    EXPECT(queue_SepTask_len(&q) == 1);
}

static int cmp_int(const void* a, const void* b, void* ctx) {
    int x = *(const int*)a;
    int y = *(const int*)b;
    (void)ctx;
    return (x > y) - (x < y);
}

static bool above(const void* elem, void* ctx) {
    return *(const int*)elem > *(const int*)ctx;
}

static void scale(void* out, const void* in, void* ctx) {
    *(long*)out = (long)(*(const int*)in) * (*(const int*)ctx);
}

static void add(void* elem, void* ctx) {
    *(int*)elem += *(const int*)ctx;
}

static void test_algo_order(void) {
    int a[4] = {5, 3, 3, 1};
    int key = 3;
    usize range[2] = {9, 9};
    algo_sort(a, 4, sizeof(int), cmp_int, NULL, NULL);
    EXPECT(algo_is_sorted(a, 4, sizeof(int), cmp_int, NULL));
    EXPECT(algo_lower_bound(a, 4, sizeof(int), &key, cmp_int, NULL) == 1);
    EXPECT(algo_upper_bound(a, 4, sizeof(int), &key, cmp_int, NULL) == 3);
    algo_equal_range(a, 4, sizeof(int), &key, cmp_int, NULL, range);
    EXPECT(range[0] == 1 && range[1] == 3);
    EXPECT(algo_binary_search(a, 4, sizeof(int), &key, cmp_int, NULL));
    option_usize at = algo_find_sorted(a, 4, sizeof(int), &key, cmp_int, NULL);
    EXPECT(option_usize_is_some(at) && at.value == 1);
    EXPECT(!algo_is_palindrome(a, 4, sizeof(int), cmp_int, NULL));
    EXPECT(algo_unique(a, 4, sizeof(int), cmp_int, NULL) == 3);
    algo_reverse(a, 3, sizeof(int));
    EXPECT(a[0] == 5 && a[1] == 3 && a[2] == 1);
}

static void test_algo_elements(void) {
    int  a[3] = {1, 2, 3};
    int  kept[3] = {0, 0, 0};
    long out[3] = {0, 0, 0};
    int  limit = 1;
    usize index = 9;
    const void* elem = NULL;
    EXPECT(algo_any(a, 3, sizeof(int), above, &limit));
    EXPECT(!algo_all(a, 3, sizeof(int), above, &limit));
    EXPECT(algo_find(a, 3, sizeof(int), above, &limit, &index, &elem));
    EXPECT(index == 1 && elem == &a[1]);
    EXPECT(algo_filter(kept, 3, a, 3, sizeof(int), above, &limit) == 2);
    EXPECT(kept[0] == 2 && kept[1] == 3);
    limit = 10;
    algo_map(out, a, 3, sizeof(long), sizeof(int), scale, &limit);
    EXPECT(out[0] == 10L && out[2] == 30L);
    algo_map_inplace(a, 3, sizeof(int), add, &limit);
    EXPECT(a[0] == 11 && a[2] == 13);
}

static bool negative(const void* elem, void* ctx) {
    (void)ctx;
    return *(const int*)elem < 0;
}

static void test_algo_macros(void) {
    int a[6] = {5, 3, 3, 1, 4, 1};
    int key = 3;
    int sum = 0;
    int* sum_p = &sum;
    int limit = 2;
    const int* at = NULL;
    result_bool_Error (*add_positive)(int*, const int*, void*) = sep_add_positive;
    result_bool_Error r;
    slice_int sv = slice_int_from(a, 6);

    ALGO_SORT_TYPED(a, 6, int, cmp_int, NULL);
    EXPECT(ALGO_IS_SORTED_TYPED(a, 6, int, cmp_int, NULL));
    EXPECT(ALGO_LOWER_BOUND_TYPED(a, 6, int, &key, cmp_int, NULL) == 2);
    EXPECT(algo_upper_bound_slice_int(sv, &key, cmp_int, NULL) == 4);
    EXPECT(ALGO_ANY_TYPED(a, 6, int, above, &limit) && !algo_any_slice_int(sv, negative, NULL));
    EXPECT(ALGO_FIND_TYPED(a, 6, int, above, &limit, NULL, &at) && at == &a[2]);
    ALGO_FOLD_RESULT(sum_p, a, 6, int, add_positive, NULL, r);
    EXPECT(result_bool_Error_is_ok(r) && sum == 17);
    sv.len = algo_unique_slice_int(sv, cmp_int, NULL);          /* 1 3 4 5 */
    EXPECT(sv.len == 4 && ALGO_UNIQUE_TYPED(a, 4, int, cmp_int, NULL) == 4);
    sv.len = algo_filter_slice_int(a, 6, sv, above, &limit);    /* 3 4 5, in place */
    EXPECT(sv.len == 3 && ALGO_FILTER_TYPED(a, 3, a, 3, int, above, &limit) == 3);
    ALGO_REVERSE_TYPED(a, 3, int);
    EXPECT(a[0] == 5 && a[1] == 4 && a[2] == 3);
    EXPECT(!algo_is_palindrome_slice_int(sv, cmp_int, NULL));
    ALGO_MAP_INPLACE_TYPED(a, 3, int, add, &limit);
    EXPECT(a[0] == 7 && a[2] == 5);
}

static void test_result(void) {
    SepTask t = {7};
    result_SepTask_SepError ok = result_SepTask_SepError_ok(t);
    result_SepTask_SepError lost = result_SepTask_SepError_err(SEP_LOST);
    EXPECT(result_SepTask_SepError_is_ok(ok) && result_SepTask_SepError_unwrap(ok).id == 7);
    EXPECT(result_SepTask_SepError_is_err(lost) && result_SepTask_SepError_unwrap_err(lost) == SEP_LOST);
    EXPECT(result_SepTask_SepError_unwrap_or(lost, t).id == 7);
}

/* With CANON_LIFETIME_DEBUG no id is given twice, in one unit or in two. Both
 * counters start at 1, and a local Region of either unit may stand where one
 * of the other stood: until OWN-004 such a pair had one id. */
static void own_region_ids(region_id_t* ids, int n) {
    for (int i = 0; i < n; i++) {
        Region r;
        region_begin(&r);
        ids[i] = region_id(&r);
        region_end(&r);
    }
}

static void test_ids_of_two_units(void) {
    enum { N = 32 };
    region_id_t ids[2 * N];
    own_region_ids(ids, N);
    sep_region_ids(ids + N, N);
    for (int i = 0; i < 2 * N; i++) {
        EXPECT(ids[i] != REGION_ID_STATIC);
#ifdef CANON_LIFETIME_DEBUG
        for (int j = i + 1; j < 2 * N; j++) { EXPECT(ids[i] != ids[j]); }
#endif
    }
}

int main(void) {
    test_result();
    test_vec();
    test_stack();
    test_queue();
    test_algo_order();
    test_algo_elements();
    test_algo_macros();
    test_ids_of_two_units();
    if (g_failures) { printf("FAIL  separate_compilation_test  (%d failure(s))\n", g_failures); return 1; }
    printf("OK  separate_compilation_test  (all assertions passed)\n");
    return 0;
}
