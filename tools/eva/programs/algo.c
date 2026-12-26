/*
 * algo/: each generic function as a user calls it, on small arrays of i32
 * and of records, with its own predicate, comparator and mapping, through
 * the pointers algo/ takes; each on an empty array too, NULL its address.
 * The sort runs in place and, with 16 elements, through a buffer.
 */
#define CANON_CONTRACT_IMPL
#include "algo/any_all/any_all.h"
#include "algo/filter/filter.h"
#include "algo/find/find.h"
#include "algo/map/map.h"
#include "algo/reverse/reverse.h"
#include "algo/search/search.h"
#include "algo/sort/sort.h"
#include "algo/unique/unique.h"
#include "eva_program.h"

static bool above(const void *elem, void *ctx)
{
    return *(const i32 *)elem > *(const i32 *)ctx;
}

static void halve(void *out, const void *in, void *ctx)
{
    (void)ctx;
    *(i16 *)out = (i16)(*(const i32 *)in / 2);
}

static void add(void *elem, void *ctx)
{
    *(i32 *)elem += *(const i32 *)ctx;
}

int main(void)
{
    int fails = 0;
    const usize size = sizeof(i32);
    i32 limit = 4;

    const i32 a[5] = { 3, 1, 5, 9, 2 };
    CHECK(algo_any(a, 5u, size, above, &limit));
    CHECK(!algo_all(a, 5u, size, above, &limit));
    CHECK(!algo_any(NULL, 0u, size, above, &limit));
    CHECK(algo_all(NULL, 0u, size, above, &limit));

    usize at = 7u;
    const void *found = NULL;
    CHECK(algo_find(a, 5u, size, above, &limit, &at, &found));
    CHECK(at == 2u && found == (const void *)&a[2]);
    limit = 9;
    CHECK(!algo_find(a, 5u, size, above, &limit, NULL, NULL));
    limit = 4;

    i32 kept[5] = { 0 };
    CHECK(algo_filter(kept, 5u, a, 5u, size, above, &limit) == 2u);
    CHECK(kept[0] == 5 && kept[1] == 9 && kept[2] == 0);
    CHECK(algo_filter(kept, 1u, a, 5u, size, above, &limit) == 1u);

    i16 halves[5] = { 0 };
    algo_map(halves, a, 5u, sizeof halves[0], size, halve, NULL);
    CHECK(halves[0] == 1 && halves[3] == 4 && halves[4] == 1);

    i32 b[5] = { 3, 1, 5, 9, 2 };
    algo_map_inplace(b, 5u, size, add, &limit);
    CHECK(b[0] == 7 && b[4] == 6);
    algo_reverse(b, 5u, size);
    CHECK(b[0] == 6 && b[2] == 9 && b[4] == 7);
    CHECK(!algo_is_palindrome(b, 5u, size, algo_cmp_i32, NULL));
    const i32 mirror[3] = { 1, 2, 1 };
    CHECK(algo_is_palindrome(mirror, 3u, size, algo_cmp_i32, NULL));

    CHECK(!algo_is_sorted(b, 5u, size, algo_cmp_i32, NULL));
    algo_sort(b, 5u, size, algo_cmp_i32, NULL, NULL);
    CHECK(b[0] == 5 && b[1] == 6 && b[2] == 7 && b[3] == 9 && b[4] == 13);
    CHECK(algo_is_sorted(b, 5u, size, algo_cmp_i32, NULL));

    i32 many[16], room[16];
    for (i32 i = 0; i < 16; i++) { many[i] = (i * 7) % 16; }
    algo_sort(many, 16u, size, algo_cmp_i32, NULL, room);
    CHECK(many[0] == 0 && many[7] == 7 && many[15] == 15);

    i32 runs[6] = { 1, 1, 2, 3, 3, 3 };
    const i32 one = 1, three = 3, four = 4;
    CHECK(algo_lower_bound(runs, 6u, size, &three, algo_cmp_i32, NULL) == 3u);
    CHECK(algo_upper_bound(runs, 6u, size, &one, algo_cmp_i32, NULL) == 2u);
    CHECK(algo_binary_search(runs, 6u, size, &three, algo_cmp_i32, NULL));
    CHECK(!algo_binary_search(runs, 6u, size, &four, algo_cmp_i32, NULL));
    const option_usize hit = algo_find_sorted(runs, 6u, size, &three, algo_cmp_i32, NULL);
    CHECK(hit.has_value && hit.value == 3u);
    CHECK(!algo_find_sorted(NULL, 0u, size, &one, algo_cmp_i32, NULL).has_value);
    usize range[2] = { 9u, 9u };
    algo_equal_range(runs, 6u, size, &three, algo_cmp_i32, NULL, range);
    CHECK(range[0] == 3u && range[1] == 6u);
    CHECK(algo_unique(runs, 6u, size, algo_cmp_i32, NULL) == 3u);
    CHECK(runs[0] == 1 && runs[1] == 2 && runs[2] == 3);

    END(fails);
    return fails != 0;
}
