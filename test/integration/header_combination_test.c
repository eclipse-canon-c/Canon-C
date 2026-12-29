/**
 * @file header_combination_test.c
 * @brief Regression guard: canon public headers must be combinable.
 *
 * Several headers instantiate the shared `result_bool_Error` /
 * `option_*` types. Each such instantiation declares a struct tag, and a
 * second declaration of the same tag in one translation unit is a
 * redefinition error — so every instantiation site must participate in the
 * `CANON_RESULT_BOOL_ERROR_DEFINED` guard protocol, and since API-003 and
 * API-004 in those of `option_usize`, `result_usize_Error` and
 * `result_str_t_Error`.
 *
 * Before the fix accompanying this test, ten public header pairs failed to
 * compile together (e.g. fold.h + priority_queue.h, priority_queue.h +
 * log.h). No test combined headers, so nothing caught it. This file exists
 * to make that class of breakage a test failure rather than a user's
 * problem.
 *
 * Deliberately includes the widest combination that is expected to work.
 * Template headers requiring pre-definition of configuration macros
 * (hashmap's HASHMAP_KEY_TYPE) are excluded by design, not by oversight.
 */
#define CANON_CONTRACT_IMPL
#include "core/primitives/contract.h"

#include "algo/any_all/any_all.h"
#include "algo/filter/filter.h"
#include "algo/find/find.h"
#include "algo/fold/fold.h"
#include "algo/fold/fold_decl.h"
#include "algo/map/map.h"
#include "algo/map/map_decl.h"
#include "algo/reverse/reverse.h"
#include "algo/search/search.h"
#include "algo/search/search_decl.h"
#include "algo/sort/sort.h"
#include "algo/unique/unique.h"
#include "data/array.h"
#include "data/bitset.h"
#include "data/priority_queue.h"
#include "data/queue.h"
#include "data/range.h"
#include "data/vec/vec.h"
#include "data/deque/deque.h"
#include "data/stack.h"
#include "data/stringbuf.h"
#include "semantics/option/option.h"
#include "semantics/result/result.h"
#include "util/parse.h"
#include "util/file.h"
#include "util/log/log.h"
#include "util/str/intern.h"
#include "util/str/str.h"
#include "util/str/str_join.h"
#include "util/str/str_split.h"
#include "util/str/str_view.h"

#include <stdio.h>

#include "test/support/bool_containers.h"

/* The name that a macro of the library writes: with _Bool, where bool is one */
#define NAME(mangle, type) mangle(type)

static bool is_true(const void* b, void* ctx) { (void)ctx; return *(const bool*)b; }
static int  cmp_bool(const void* a, const void* b, void* ctx) {
    (void)ctx;
    return (int)*(const bool*)a - (int)*(const bool*)b;
}

static bool containers_of_bool(void) {
    bool room[4][2] = { { false, false }, { false, false }, { false, false }, { false, true } };
    stack_bool   s;
    queue_bool   q;
    pq_bool      p;
    array_bool_2 a = { { false, false } };

    stack_bool_init(&s, room[0], 2u);
    queue_bool_init(&q, room[1], 2u);
    pq_bool_init(&p, room[2], 2u, cmp_bool, NULL);
    if (!stack_bool_try_push(&s, true) || !queue_bool_try_enqueue(&q, true)) {
        return false;
    }
    return NAME(MANGLE_OPTION_UNWRAP_OR, bool)(stack_bool_pop_option(&s), false) &&
           NAME(MANGLE_OPTION_IS_NONE, bool)(stack_bool_pop_option(&s)) &&
           NAME(MANGLE_OPTION_UNWRAP_OR, bool)(queue_bool_dequeue_option(&q), false) &&
           NAME(MANGLE_OPTION_IS_NONE, bool)(pq_bool_pop_option(&p)) &&
           NAME(MANGLE_OPTION_IS_NONE, bool)(pq_bool_peek_option(&p)) &&
           !NAME(MANGLE_OPTION_UNWRAP_OR, bool)(array_bool_2_first_option(&a), true) &&
           NAME(MANGLE_OPTION_UNWRAP_OR, bool)(
               NAME(ALGO_FIND_SLICE_FN, bool)(slice_bool_from(room[3], 2u), is_true, NULL), false);
}

int main(void) {
    if (!containers_of_bool()) { printf("FAIL: a container of bool\n"); return 1; }

    /* The shared instantiation is usable under BOTH spellings: the mangled
       canonical name and log.h's documented alias. */
    result__Bool_Error a = result__Bool_Error_ok(true);
    result_bool_Error   b = result_bool_Error_ok(true);

    if (!result__Bool_Error_is_ok(a)) { printf("FAIL: canonical spelling\n"); return 1; }
    if (!result_bool_Error_is_ok(b))  { printf("FAIL: log.h alias\n");       return 1; }

    /* Both spellings must denote the SAME type, not two parallel ones. */
    a = b;
    if (!result__Bool_Error_is_ok(a)) { printf("FAIL: alias is a distinct type\n"); return 1; }

    /* The three made by the first header that needs them: option_usize by
       find.h, search.h, search_decl.h, bitset.h or str_view.h,
       result_usize_Error by file.h or str_split.h, result_str_t_Error by
       file.h or intern.h (API-003, API-004). */
    option_usize       at   = str_find_char(str_from_cstr("a=b"), '=');
    result_usize_Error n    = str_split(str_from_cstr("a=b"), '=', NULL, 0u);
    result_str_t_Error text = result_str_t_Error_ok(str_from_cstr("a"));

    if (!option_usize_is_some(at))      { printf("FAIL: option_usize\n");       return 1; }
    if (!result_usize_Error_is_err(n))  { printf("FAIL: result_usize_Error\n"); return 1; }
    if (!result_str_t_Error_is_ok(text)) { printf("FAIL: result_str_t_Error\n"); return 1; }

    printf("OK  header_combination_test  (all assertions passed)\n");
    return 0;
}
