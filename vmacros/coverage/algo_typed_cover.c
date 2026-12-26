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

/* vmacros/coverage/algo_typed_cover.c                            [MCDC-022]
 *
 * MC/DC for the seventeen typed functions that algo/'s macros make beside
 * fold's two: any, all, filter, find, find_index, map, map_inplace, reverse,
 * is_palindrome, the five searches, sort, is_sorted and unique. Their
 * conditions are in the macros' bodies, which GCC stamps to the line that
 * uses the macro, so they are measured here and not in test/algo/
 * (filtered). The generic functions they call have rows of their own, at
 * their *_impl.h. Flags as the proofs': CANON_NO_REQUIRE, NDEBUG.
 */
#define CANON_CONTRACT_IMPL

#include "semantics/option/option_defn.h"
DEFINE_OPTION_STRUCT(int)
DEFINE_OPTION_FUNCTIONS(static inline, int)

#include "core/slice.h"
#include "algo/any_all/any_all.h"
#include "algo/filter/filter.h"
#include "algo/find/find.h"
#include "algo/map/map.h"
#include "algo/reverse/reverse.h"
#include "algo/search/search.h"
#include "algo/sort/sort.h"
#include "algo/unique/unique.h"

DEFINE_SLICE(int)
DEFINE_ALGO_ANY_ALL(int)
DEFINE_ALGO_FILTER(int)
DEFINE_ALGO_FIND(int)
DEFINE_ALGO_MAP(int, int)
DEFINE_ALGO_MAP_INPLACE(int)
DEFINE_ALGO_REVERSE(int)
DEFINE_ALGO_SEARCH(int)
DEFINE_ALGO_SORT(int)
DEFINE_ALGO_UNIQUE(int)

static volatile int g_sink;

static bool odd(const void* elem, void* ctx) { (void)ctx; return (*(const int*)elem % 2) != 0; }
static int order(const void* a, const void* b, void* ctx)
{
    (void)ctx;
    return *(const int*)a - *(const int*)b;
}
static void twice(int* out, const int* in, void* ctx) { (void)ctx; *out = 2 * *in; }
static void add_one(int* elem, void* ctx) { (void)ctx; *elem += 1; }

int main(void)
{
    int mixed[3] = { 2, 3, 5 };
    int odds[2]  = { 1, 3 };
    int evens[2] = { 2, 4 };
    int to[3]    = { 0, 0, 0 };
    int many[3]  = { 3, 1, 2 };
    const int key = 3;
    usize range[2];
    const slice_int none = { NULL, 0u };
    const slice_int mix  = { mixed, 3u };
    const slice_int odd2 = { odds, 2u };
    const slice_int even = { evens, 2u };
    const slice_int out  = { to, 3u };
    const slice_int one  = { to, 1u };
    const slice_int sorted = { many, 3u };

    g_sink = (int)algo_any_slice_int(mix, odd, NULL);              /* no, then yes      */
    g_sink = (int)algo_any_slice_int(even, odd, NULL);             /* the loop's end    */
    g_sink = (int)algo_all_slice_int(mix, odd, NULL);
    g_sink = (int)algo_all_slice_int(odd2, odd, NULL);

    g_sink = (int)algo_filter_slice_int(to, 3u, none, odd, NULL);  /* nothing to read   */
    g_sink = (int)algo_filter_slice_int(to, 0u, mix, odd, NULL);   /* nowhere to write  */
    g_sink = (int)algo_filter_slice_int(to, 1u, mix, odd, NULL);   /* full              */
    g_sink = (int)algo_filter_slice_int(to, 3u, mix, odd, NULL);   /* room left         */

    g_sink = (int)algo_find_slice_int(mix, odd, NULL).has_value;
    g_sink = (int)algo_find_slice_int(even, odd, NULL).has_value;
    g_sink = (int)algo_find_index_slice_int(mix, odd, NULL).has_value;
    g_sink = (int)algo_find_index_slice_int(even, odd, NULL).has_value;

    algo_map_slice_int_int(out, mix, twice, NULL);
    algo_map_slice_int_int(one, mix, twice, NULL);                 /* out too short     */
    algo_map_inplace_slice_int(out, add_one, NULL);

    algo_reverse_slice_int(one);
    algo_reverse_slice_int(out);
    g_sink = (int)algo_is_palindrome_slice_int(one, order, NULL);
    g_sink = (int)algo_is_palindrome_slice_int(out, order, NULL);

    algo_sort_slice_int(one, order, NULL, NULL, 0u);
    algo_sort_slice_int(sorted, order, NULL, NULL, 0u);     /* no buffer         */
    algo_sort_slice_int(sorted, order, NULL, to, 1u);       /* one too small     */
    algo_sort_slice_int(sorted, order, NULL, to, 3u);       /* one that does     */
    g_sink = (int)algo_is_sorted_slice_int(one, order, NULL);
    g_sink = (int)algo_is_sorted_slice_int(sorted, order, NULL);

    g_sink = (int)algo_lower_bound_slice_int(none, &key, order, NULL);
    g_sink = (int)algo_lower_bound_slice_int(sorted, &key, order, NULL);
    g_sink = (int)algo_upper_bound_slice_int(none, &key, order, NULL);
    g_sink = (int)algo_upper_bound_slice_int(sorted, &key, order, NULL);
    g_sink = (int)algo_find_sorted_slice_int(none, &key, order, NULL).has_value;
    g_sink = (int)algo_find_sorted_slice_int(sorted, &key, order, NULL).has_value;
    g_sink = (int)algo_binary_search_slice_int(none, &key, order, NULL);
    g_sink = (int)algo_binary_search_slice_int(sorted, &key, order, NULL);
    algo_equal_range_slice_int(none, &key, order, NULL, range);
    algo_equal_range_slice_int(sorted, &key, order, NULL, range);
    g_sink = (int)range[0];

    g_sink = (int)algo_unique_slice_int(one, order, NULL);
    g_sink = (int)algo_unique_slice_int(sorted, order, NULL);
    return 0;
}
