/* algo.c -- algo/'s functions under CBMC, each against what its header says
 * it does (tools/cbmc/cbmc.py, VERIFY-370).
 *
 * The twenty-one functions of algo/'s eight *_impl.h files, one harness
 * each: any, all, find, the searches, is_sorted, is_palindrome, filter,
 * unique, map, map_inplace, reverse and sort, and the five they are built
 * of. fold is macros alone, and has none.
 *
 * An array has up to 5 elements of 2 bytes, a key and a tag, the tag the
 * element's place at first; the sorts have more, below. The callbacks are any:
 *   - a predicate says whether a key is odd, and every key may be any;
 *   - a comparator orders keys, and returns any int of the right sign;
 *   - a mapping writes one element of 1 byte, any function of the key that
 *     a table of 4 entries gives.
 * Each asserts that it is given the ctx passed.
 *
 * The sorts are checked whole: the keys in order, an element after its equals
 * that came before it, and each element there once, which the tags show.
 *   - algo_merge_: the middle 3 of 5 elements, the first run of 0 to 3 of them,
 *     each run in order;
 *   - algo_merge_sort_range_: 10 elements, keys 0 and 1: two runs, one merge;
 *   - algo_sort: up to 5 elements, with a buffer or none; and 16 with one,
 *     keys 0 and 1.
 * Each size is a constant in its call: CBMC 5.95.1 misjudges a memcpy of a
 * size it keeps symbolic into an object it types as other than bytes
 * (VERIFY-259 measured).
 *
 * One path, "default": the contract handler checks that no contract fails.
 * CANON_MEM_SWAP_MAX is 4 here, so that a swap byte by byte is reached. The
 * control: a false claim, which CBMC must refute.
 */
#define CANON_CONTRACT_IMPL
#define CANON_MEM_SWAP_MAX ((usize)4)
#include "algo/any_all/any_all.h"
#include "algo/filter/filter.h"
#include "algo/find/find.h"
#include "algo/map/map.h"
#include "algo/reverse/reverse.h"
#include "algo/search/search.h"
#include "algo/sort/sort.h"
#include "algo/unique/unique.h"

usize nondet_usize(void);
int nondet_int(void);
_Bool nondet_bool(void);
unsigned char nondet_uchar(void);

#define N    ((usize)5)     /* an array's elements, at most */
#define MOST ((usize)17)    /* the longest array's room */

typedef struct { u8 key; u8 tag; } elem;
typedef char elem_has_no_padding[(sizeof(elem) == 2u) ? 1 : -1];

static elem a[MOST], was[MOST], out[MOST];
static usize len;
static int token;           /* the ctx each callback must be given */

/* ── The handler, as in memory.c ─────────────────────────────────────── */

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(0, "no contract fails");
    __CPROVER_assume(0);
}

/* ── The callbacks ───────────────────────────────────────────────────── */

static _Bool holds(elem e) { return (e.key & 1u) != 0u; }

static bool pred(const void *e, void *ctx)
{
    __CPROVER_assert(ctx == &token, "the ctx passed");
    return holds(*(const elem *)e);
}

static int cmp(const void *x, const void *y, void *ctx)
{
    const u8 p = ((const elem *)x)->key, q = ((const elem *)y)->key;
    const int r = nondet_int();
    __CPROVER_assert(ctx == &token, "the ctx passed");
    __CPROVER_assume((p < q && r < 0) || (p == q && r == 0) || (p > q && r > 0));
    return r;
}

static u8 table[4];

static void map_fn(void *to, const void *from, void *ctx)
{
    __CPROVER_assert(ctx == &token, "the ctx passed");
    *(u8 *)to = table[((const elem *)from)->key & 3u];
}

static void map_in(void *e, void *ctx)
{
    __CPROVER_assert(ctx == &token, "the ctx passed");
    ((elem *)e)->key = table[((elem *)e)->key & 3u];
}

/* ── The arrays ──────────────────────────────────────────────────────── */

/* n elements of any key, each tagged with its place; len is n. */
static void any_array(usize n)
{
    contract_set_handler(contract_fails);
    len = n;
    for (usize i = 0; i < n; i++) {
        a[i].key = nondet_uchar();
        a[i].tag = (u8)i;
        was[i] = a[i];
    }
    for (usize i = 0; i < 4u; i++) { table[i] = nondet_uchar(); }
}

static usize up_to(usize most)
{
    const usize n = nondet_usize();
    __CPROVER_assume(n <= most);
    return n;
}

static void in_order(usize from, usize to)
{
    for (usize i = from + 1u; i < to; i++) { __CPROVER_assume(a[i - 1u].key <= a[i].key); }
}

static _Bool same(elem x, elem y) { return x.key == y.key && x.tag == y.tag; }

static void unchanged(void)
{
    for (usize i = 0; i < len; i++) { __CPROVER_assert(same(a[i], was[i]), "the array as it was"); }
}

/* An array, NULL where it has no element, as every function admits. */
static elem *arr(void) { return (len == 0u && nondet_bool()) ? NULL : a; }

/* Keys below n alone, for the longer sorts. */
static void few_keys(u8 n)
{
    for (usize i = 0; i < len; i++) { __CPROVER_assume(a[i].key < n); }
}

/* [from, to) sorted, stably, of its own elements; the others as they were. */
static void sorted_stably(usize from, usize to)
{
    for (usize i = 0; i < len; i++) {
        if (i < from || i >= to) {
            __CPROVER_assert(same(a[i], was[i]), "an element outside the range as it was");
            continue;
        }
        __CPROVER_assert(a[i].tag >= from && a[i].tag < to && a[i].key == was[a[i].tag].key,
                         "an element of the range");
        if (i > from) {
            __CPROVER_assert(a[i - 1u].key < a[i].key
                             || (a[i - 1u].key == a[i].key && a[i - 1u].tag < a[i].tag),
                             "in order, equals as they came, none twice");
        }
    }
}

/* ── any, all, find ──────────────────────────────────────────────────── */

/* The first element that satisfies the predicate, or len. */
static usize first_match(void)
{
    for (usize i = 0; i < len; i++) { if (holds(was[i])) { return i; } }
    return len;
}

void harness_algo_any(void)
{
    any_array(up_to(N));
    __CPROVER_assert(algo_any(arr(), len, sizeof(elem), pred, &token) == (first_match() < len),
                     "whether an element satisfies it");
    unchanged();
}

void harness_algo_all(void)
{
    any_array(up_to(N));
    _Bool each = 1;
    for (usize i = 0; i < len; i++) { each = each && holds(was[i]); }
    __CPROVER_assert(algo_all(arr(), len, sizeof(elem), pred, &token) == each,
                     "whether each element satisfies it");
    unchanged();
}

void harness_algo_find(void)
{
    any_array(up_to(N));
    const usize first = first_match(), index_was = nondet_usize();
    usize index = index_was;
    const void *at = &token;
    const _Bool want_index = nondet_bool(), want_elem = nondet_bool();
    const bool r = algo_find(arr(), len, sizeof(elem), pred, &token,
                             want_index ? &index : NULL, want_elem ? &at : NULL);
    __CPROVER_assert(r == (first < len), "whether one was found");
    __CPROVER_assert(index == ((r && want_index) ? first : index_was), "the first one's index");
    __CPROVER_assert(at == ((r && want_elem) ? (const void *)&a[first] : (const void *)&token),
                     "the first one's address");
    unchanged();
}

/* ── The searches ────────────────────────────────────────────────────── */

static elem key;

/* The elements before the key, and those not after it, of a sorted array. */
static usize below(void) { usize n = 0; for (usize i = 0; i < len; i++) { n += was[i].key < key.key; } return n; }
static usize up_to_key(void) { usize n = 0; for (usize i = 0; i < len; i++) { n += was[i].key <= key.key; } return n; }

static void sorted_array(usize least)
{
    any_array(up_to(N));
    __CPROVER_assume(len >= least);
    in_order(0, len);
    key.key = nondet_uchar();
    key.tag = nondet_uchar();
}

void harness_algo_lower_bound_(void)
{
    sorted_array(1);
    __CPROVER_assert(algo_lower_bound_(a, len, sizeof(elem), &key, cmp, &token) == below(),
                     "the first element not before the key");
    unchanged();
}

void harness_algo_lower_bound(void)
{
    sorted_array(0);
    __CPROVER_assert(algo_lower_bound(arr(), len, sizeof(elem), &key, cmp, &token) == below(),
                     "the first element not before the key");
    unchanged();
}

void harness_algo_upper_bound(void)
{
    sorted_array(0);
    __CPROVER_assert(algo_upper_bound(arr(), len, sizeof(elem), &key, cmp, &token) == up_to_key(),
                     "the first element after the key");
    unchanged();
}

void harness_algo_find_sorted(void)
{
    sorted_array(0);
    const option_usize r = algo_find_sorted(arr(), len, sizeof(elem), &key, cmp, &token);
    __CPROVER_assert(r.has_value == (below() < up_to_key()), "whether one equals the key");
    __CPROVER_assert(!r.has_value || r.value == below(), "the first that does");
    unchanged();
}

void harness_algo_binary_search(void)
{
    sorted_array(0);
    __CPROVER_assert(algo_binary_search(arr(), len, sizeof(elem), &key, cmp, &token)
                     == (below() < up_to_key()), "whether one equals the key");
    unchanged();
}

void harness_algo_equal_range(void)
{
    sorted_array(0);
    usize range[2];
    algo_equal_range(arr(), len, sizeof(elem), &key, cmp, &token, range);
    __CPROVER_assert(range[0] == below() && range[1] == up_to_key(), "the elements equal to the key");
    unchanged();
}

/* ── is_sorted, is_palindrome ────────────────────────────────────────── */

void harness_algo_is_sorted(void)
{
    any_array(up_to(N));
    _Bool ordered = 1;
    for (usize i = 1; i < len; i++) { ordered = ordered && was[i - 1u].key <= was[i].key; }
    __CPROVER_assert(algo_is_sorted(arr(), len, sizeof(elem), cmp, &token) == ordered,
                     "whether each is not after the next");
    unchanged();
}

void harness_algo_is_palindrome(void)
{
    any_array(up_to(N));
    _Bool mirrored = 1;
    for (usize i = 0; i < len; i++) { mirrored = mirrored && was[i].key == was[len - 1u - i].key; }
    __CPROVER_assert(algo_is_palindrome(arr(), len, sizeof(elem), cmp, &token) == mirrored,
                     "whether it reads the same from its end");
    unchanged();
}

/* ── filter, unique, map, reverse ────────────────────────────────────── */

void harness_algo_filter(void)
{
    any_array(up_to(N));
    const _Bool in_place = nondet_bool();
    const usize cap = in_place ? len : up_to(N);
    elem *const to = in_place ? a : out;
    const elem spare = {nondet_uchar(), nondet_uchar()};
    for (usize i = 0; i < N; i++) { out[i] = spare; }
    const usize r = algo_filter(to, cap, a, len, sizeof(elem), pred, &token);
    usize n = 0;
    for (usize i = 0; i < len && n < cap; i++) {
        if (holds(was[i])) {
            __CPROVER_assert(same(to[n], was[i]), "the elements that satisfy it, in their order");
            n++;
        }
    }
    __CPROVER_assert(r == n, "how many were written");
    if (!in_place) {
        unchanged();
        for (usize i = r; i < N; i++) { __CPROVER_assert(same(out[i], spare), "the rest of out as it was"); }
    }
}

void harness_algo_unique(void)
{
    any_array(up_to(N));
    const usize r = algo_unique(arr(), len, sizeof(elem), cmp, &token);
    usize n = 0;
    for (usize i = 0; i < len; i++) {
        if (i == 0u || was[i].key != was[i - 1u].key) {
            __CPROVER_assert(same(a[n], was[i]), "the first of each run of equals, in their order");
            n++;
        }
    }
    __CPROVER_assert(r == n, "how many runs");
}

void harness_algo_map(void)
{
    any_array(up_to(N));
    u8 to[N];
    const u8 spare = nondet_uchar();
    for (usize i = 0; i < N; i++) { to[i] = spare; }
    algo_map(to, arr(), len, sizeof(u8), sizeof(elem), map_fn, &token);
    for (usize i = 0; i < N; i++) {
        __CPROVER_assert(to[i] == (i < len ? table[was[i].key & 3u] : spare), "each element mapped, no more");
    }
    unchanged();
}

void harness_algo_map_inplace(void)
{
    any_array(up_to(N));
    algo_map_inplace(arr(), len, sizeof(elem), map_in, &token);
    for (usize i = 0; i < len; i++) {
        __CPROVER_assert(a[i].key == table[was[i].key & 3u] && a[i].tag == was[i].tag, "each element mapped");
    }
}

void harness_algo_reverse(void)
{
    any_array(up_to(N));
    algo_reverse(arr(), len, sizeof(elem));
    for (usize i = 0; i < len; i++) {
        __CPROVER_assert(same(a[i], was[len - 1u - i]), "each element where its mirror was");
    }
}

/* ── The sorts ───────────────────────────────────────────────────────── */

void harness_algo_sort_swap_(void)
{
    u8 x[9], y[9], x_was[9], y_was[9];
    const usize n = up_to(9);
    __CPROVER_assume(n > 0u);
    contract_set_handler(contract_fails);
    for (usize i = 0; i < 9u; i++) {
        x[i] = x_was[i] = nondet_uchar();
        y[i] = y_was[i] = nondet_uchar();
    }
    algo_sort_swap_(x, y, n);
    for (usize i = 0; i < 9u; i++) {
        __CPROVER_assert(x[i] == (i < n ? y_was[i] : x_was[i]) && y[i] == (i < n ? x_was[i] : y_was[i]),
                         "n bytes exchanged, no more");
    }
}

void harness_algo_insertion_sort_range_(void)
{
    any_array(N);
    const usize left = nondet_usize(), right = up_to(N);
    __CPROVER_assume(left < right);
    for (usize l = 0; l < N; l++) {
        for (usize r = l + 1u; r <= N; r++) {
            if (l == left && r == right) {
                algo_insertion_sort_range_(a, l, r, sizeof(elem), cmp, &token);
                sorted_stably(l, r);
            }
        }
    }
}

void harness_algo_merge_(void)
{
    any_array(N);
    const usize mid = nondet_usize();
    __CPROVER_assume(1u <= mid && mid <= 4u);
    in_order(1, mid);
    in_order(mid, 4);
    for (usize m = 1; m <= 4u; m++) {
        if (m == mid) {
            algo_merge_(a, 1, m, 4, sizeof(elem), cmp, &token, out);
            sorted_stably(1, 4);
        }
    }
}

void harness_algo_merge_sort_range_(void)
{
    any_array(10);
    few_keys(2);
    algo_merge_sort_range_(a, 0, 10, sizeof(elem), cmp, &token, out);
    sorted_stably(0, 10);
}

void harness_algo_sort(void)
{
    const usize n = nondet_usize();
    __CPROVER_assume(n <= N || n == 16u);
    for (usize k = 0; k <= 16u; k++) {
        if (k == n && (k <= N || k == 16u)) {
            any_array(k);
            if (k == 16u) { few_keys(2); }
            algo_sort(arr(), k, sizeof(elem), cmp, &token, (k == 16u || nondet_bool()) ? out : NULL);
            sorted_stably(0, k);
        }
    }
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    any_array(up_to(N));
    __CPROVER_assert(algo_unique(a, len, sizeof(elem), cmp, &token) == len, "false: no run of equals");
}
