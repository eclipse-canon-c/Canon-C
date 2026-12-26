/* algo_typed.c -- algo/'s typed functions under CBMC, each against what its
 * header says it does (tools/cbmc/cbmc.py, VERIFY-374).
 *
 * The nineteen that DEFINE_ALGO_ANY_ALL, _FILTER, _FIND, _FOLD, _MAP,
 * _MAP_INPLACE, _REVERSE, _SEARCH, _SORT and _UNIQUE make, at int, one
 * harness each, on slices of 0 to 4 elements, any ints, NULL where there are
 * none. The callbacks are as algo.c's: a predicate, a comparator that
 * returns any int of the right sign, a mapping and a fold's step; each
 * asserts that it is given the ctx passed.
 *
 * One path, "default": the contract handler checks that no contract fails.
 * The control: a false claim, which CBMC must refute.
 */
#define CANON_CONTRACT_IMPL
#include "semantics/option/option_defn.h"
DEFINE_OPTION_STRUCT(int)
DEFINE_OPTION_FUNCTIONS(static inline, int)

#include "core/slice.h"
#include "algo/any_all/any_all.h"
#include "algo/filter/filter.h"
#include "algo/find/find.h"
#include "algo/fold/fold.h"
#include "algo/map/map.h"
#include "algo/reverse/reverse.h"
#include "algo/search/search.h"
#include "algo/sort/sort.h"
#include "algo/unique/unique.h"

DEFINE_SLICE(int)
DEFINE_ALGO_ANY_ALL(int)
DEFINE_ALGO_FILTER(int)
DEFINE_ALGO_FIND(int)
DEFINE_ALGO_FOLD(int)
DEFINE_ALGO_MAP(int, int)
DEFINE_ALGO_MAP_INPLACE(int)
DEFINE_ALGO_REVERSE(int)
DEFINE_ALGO_SEARCH(int)
DEFINE_ALGO_SORT(int)
DEFINE_ALGO_UNIQUE(int)

usize nondet_usize(void);
int nondet_int(void);
_Bool nondet_bool(void);

#define N ((usize)4)        /* a slice's elements, at most */

static int a[N], was[N], out[N];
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

static _Bool holds(int e) { return ((unsigned int)e & 1u) != 0u; }
static int image(int e) { return (int)((unsigned int)e ^ 5u); }

static bool pred(const void *e, void *ctx)
{
    __CPROVER_assert(ctx == &token, "the ctx passed");
    return holds(*(const int *)e);
}

static int cmp(const void *x, const void *y, void *ctx)
{
    const int p = *(const int *)x, q = *(const int *)y, r = nondet_int();
    __CPROVER_assert(ctx == &token, "the ctx passed");
    __CPROVER_assume((p < q && r < 0) || (p == q && r == 0) || (p > q && r > 0));
    return r;
}

static void map_fn(int *to, const int *from, void *ctx)
{
    __CPROVER_assert(ctx == &token, "the ctx passed");
    *to = image(*from);
}

static void map_in(int *e, void *ctx)
{
    __CPROVER_assert(ctx == &token, "the ctx passed");
    *e = image(*e);
}

/* A fold's step keeps what it was given, in order. */
typedef struct { int seen[N]; usize n; } trail;

static void step(void *acc, const int *e, void *ctx)
{
    trail *const t = (trail *)acc;
    __CPROVER_assert(ctx == &token && t->n < N, "the ctx passed, and no element too many");
    t->seen[t->n++] = *e;
}

static result_bool_Error step_or_stop(void *acc, const int *e, void *ctx)
{
    step(acc, e, ctx);
    return holds(*e) ? result_bool_Error_ok(true) : result_bool_Error_err(ERR_INVALID_ARG);
}

/* ── The slices ──────────────────────────────────────────────────────── */

static slice_int any_slice(void)
{
    slice_int sv;
    contract_set_handler(contract_fails);
    len = nondet_usize();
    __CPROVER_assume(len <= N);
    for (usize i = 0; i < N; i++) { a[i] = was[i] = nondet_int(); out[i] = 0; }
    sv.ptr = (len == 0u && nondet_bool()) ? NULL : a;
    sv.len = len;
    return sv;
}

static slice_int sorted_slice(void)
{
    const slice_int sv = any_slice();
    for (usize i = 1; i < len; i++) { __CPROVER_assume(a[i - 1u] <= a[i]); }
    return sv;
}

static void unchanged(void)
{
    for (usize i = 0; i < N; i++) { __CPROVER_assert(a[i] == was[i], "the slice as it was"); }
}

static usize first_match(void)
{
    for (usize i = 0; i < len; i++) { if (holds(was[i])) { return i; } }
    return len;
}

static usize below(int key)
{
    usize n = 0;
    for (usize i = 0; i < len; i++) { n += was[i] < key; }
    return n;
}

static usize up_to(int key)
{
    usize n = 0;
    for (usize i = 0; i < len; i++) { n += was[i] <= key; }
    return n;
}

/* ── any, all, filter, find ──────────────────────────────────────────── */

void harness_algo_any_slice_int(void)
{
    const slice_int sv = any_slice();
    __CPROVER_assert(algo_any_slice_int(sv, pred, &token) == (first_match() < len), "whether one satisfies it");
    unchanged();
}

void harness_algo_all_slice_int(void)
{
    const slice_int sv = any_slice();
    _Bool each = 1;
    for (usize i = 0; i < len; i++) { each = each && holds(was[i]); }
    __CPROVER_assert(algo_all_slice_int(sv, pred, &token) == each, "whether each satisfies it");
    unchanged();
}

void harness_algo_filter_slice_int(void)
{
    const slice_int sv = any_slice();
    const _Bool in_place = nondet_bool();
    usize cap = nondet_usize();
    int *const to = in_place ? sv.ptr : out;
    __CPROVER_assume(cap <= N && (!in_place || cap == len));
    const usize r = algo_filter_slice_int(to, cap, sv, pred, &token);
    usize n = 0;
    for (usize i = 0; i < len && n < cap; i++) {
        if (holds(was[i])) {
            __CPROVER_assert(to[n] == was[i], "those that satisfy it, in their order");
            n++;
        }
    }
    __CPROVER_assert(r == n, "how many were written");
    if (!in_place) {
        unchanged();
        for (usize i = r; i < N; i++) { __CPROVER_assert(out[i] == 0, "the rest of out as it was"); }
    }
}

void harness_algo_find_slice_int(void)
{
    const slice_int sv = any_slice();
    const usize first = first_match();
    const option_int r = algo_find_slice_int(sv, pred, &token);
    __CPROVER_assert(r.has_value == (first < len), "Some where one satisfies it");
    __CPROVER_assert(!r.has_value || r.value == was[first], "the first that does");
    unchanged();
}

void harness_algo_find_index_slice_int(void)
{
    const slice_int sv = any_slice();
    const usize first = first_match();
    const option_usize r = algo_find_index_slice_int(sv, pred, &token);
    __CPROVER_assert(r.has_value == (first < len), "Some where one satisfies it");
    __CPROVER_assert(!r.has_value || r.value == first, "the first one's index");
    unchanged();
}

/* ── fold ────────────────────────────────────────────────────────────── */

void harness_algo_fold_slice_int(void)
{
    const slice_int sv = any_slice();
    trail t = { { 0 }, 0u };
    algo_fold_slice_int(&t, sv, step, &token);
    __CPROVER_assert(t.n == len, "each element once");
    for (usize i = 0; i < len; i++) { __CPROVER_assert(t.seen[i] == was[i], "from the first to the last"); }
    unchanged();
}

void harness_algo_fold_result_slice_int(void)
{
    const slice_int sv = any_slice();
    trail t = { { 0 }, 0u };
    usize stop = 0;
    while (stop < len && holds(was[stop])) { stop++; }
    const result_bool_Error r = algo_fold_result_slice_int(&t, sv, step_or_stop, &token);
    __CPROVER_assert(result_bool_Error_is_ok(r) == (stop == len), "Ok where no step fails");
    __CPROVER_assert(result_bool_Error_is_ok(r) || result_bool_Error_unwrap_err(r) == ERR_INVALID_ARG,
                     "or the first Err");
    __CPROVER_assert(t.n == ((stop < len) ? stop + 1u : len), "no step after it");
    for (usize i = 0; i < t.n; i++) { __CPROVER_assert(t.seen[i] == was[i], "from the first on"); }
    unchanged();
}

/* ── map, reverse ────────────────────────────────────────────────────── */

void harness_algo_map_slice_int_int(void)
{
    const slice_int sv = any_slice();
    slice_int to = { out, N };
    to.len = nondet_usize();
    __CPROVER_assume(len <= to.len && to.len <= N);
    algo_map_slice_int_int(to, sv, map_fn, &token);
    for (usize i = 0; i < N; i++) {
        __CPROVER_assert(out[i] == (i < len ? image(was[i]) : 0), "each element mapped, no more");
    }
    unchanged();
}

void harness_algo_map_inplace_slice_int(void)
{
    const slice_int sv = any_slice();
    algo_map_inplace_slice_int(sv, map_in, &token);
    for (usize i = 0; i < N; i++) {
        __CPROVER_assert(a[i] == (i < len ? image(was[i]) : was[i]), "each element mapped, no more");
    }
}

void harness_algo_reverse_slice_int(void)
{
    const slice_int sv = any_slice();
    algo_reverse_slice_int(sv);
    for (usize i = 0; i < N; i++) {
        __CPROVER_assert(a[i] == (i < len ? was[len - 1u - i] : was[i]), "each element where its mirror was");
    }
}

void harness_algo_is_palindrome_slice_int(void)
{
    const slice_int sv = any_slice();
    _Bool mirrored = 1;
    for (usize i = 0; i < len; i++) { mirrored = mirrored && was[i] == was[len - 1u - i]; }
    __CPROVER_assert(algo_is_palindrome_slice_int(sv, cmp, &token) == mirrored, "whether it reads the same from its end");
    unchanged();
}

/* ── The searches ────────────────────────────────────────────────────── */

void harness_algo_lower_bound_slice_int(void)
{
    const slice_int sv = sorted_slice();
    const int key = nondet_int();
    __CPROVER_assert(algo_lower_bound_slice_int(sv, &key, cmp, &token) == below(key), "the first not before the key");
    unchanged();
}

void harness_algo_upper_bound_slice_int(void)
{
    const slice_int sv = sorted_slice();
    const int key = nondet_int();
    __CPROVER_assert(algo_upper_bound_slice_int(sv, &key, cmp, &token) == up_to(key), "the first after the key");
    unchanged();
}

void harness_algo_find_sorted_slice_int(void)
{
    const slice_int sv = sorted_slice();
    const int key = nondet_int();
    const option_usize r = algo_find_sorted_slice_int(sv, &key, cmp, &token);
    __CPROVER_assert(r.has_value == (below(key) < up_to(key)), "whether one equals the key");
    __CPROVER_assert(!r.has_value || r.value == below(key), "the first that does");
    unchanged();
}

void harness_algo_binary_search_slice_int(void)
{
    const slice_int sv = sorted_slice();
    const int key = nondet_int();
    __CPROVER_assert(algo_binary_search_slice_int(sv, &key, cmp, &token) == (below(key) < up_to(key)),
                     "whether one equals the key");
    unchanged();
}

void harness_algo_equal_range_slice_int(void)
{
    const slice_int sv = sorted_slice();
    const int key = nondet_int();
    usize range[2];
    algo_equal_range_slice_int(sv, &key, cmp, &token, range);
    /* An empty slice's range is 0 and 0, as below() and up_to() are. */
    __CPROVER_assert(range[0] == below(key) && range[1] == up_to(key), "the elements equal to the key");
    unchanged();
}

/* ── sort, is_sorted, unique ─────────────────────────────────────────── */

static usize count(const int *from, int e)
{
    usize n = 0;
    for (usize i = 0; i < len; i++) { n += from[i] == e; }
    return n;
}

void harness_algo_sort_slice_int(void)
{
    const slice_int sv = any_slice();
    usize cap = nondet_usize();
    __CPROVER_assume(cap <= N);
    /* The length a constant in each call: the sorts' loops then end by it. */
    for (usize k = 0; k <= N; k++) {
        if (k == len) {
            const slice_int same = { sv.ptr, k };
            algo_sort_slice_int(same, cmp, &token, nondet_bool() ? out : NULL, cap);
        }
    }
    for (usize i = 0; i < len; i++) {
        __CPROVER_assert(i == 0u || a[i - 1u] <= a[i], "in order");
        __CPROVER_assert(count(a, a[i]) == count(was, a[i]), "each value as often as before");
    }
    for (usize i = len; i < N; i++) { __CPROVER_assert(a[i] == was[i], "nothing past the slice"); }
}

void harness_algo_is_sorted_slice_int(void)
{
    const slice_int sv = any_slice();
    _Bool ordered = 1;
    for (usize i = 1; i < len; i++) { ordered = ordered && was[i - 1u] <= was[i]; }
    __CPROVER_assert(algo_is_sorted_slice_int(sv, cmp, &token) == ordered, "whether each is not after the next");
    unchanged();
}

void harness_algo_unique_slice_int(void)
{
    const slice_int sv = any_slice();
    const usize r = algo_unique_slice_int(sv, cmp, &token);
    usize n = 0;
    for (usize i = 0; i < len; i++) {
        if (i == 0u || was[i] != was[i - 1u]) {
            __CPROVER_assert(a[n] == was[i], "the first of each run of equals, in their order");
            n++;
        }
    }
    __CPROVER_assert(r == n, "how many runs");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    const slice_int sv = any_slice();
    __CPROVER_assert(algo_unique_slice_int(sv, cmp, &token) == len, "false: no run of equals");
}
