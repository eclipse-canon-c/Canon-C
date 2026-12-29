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

/* vmacros/coverage/fold_cover.c                                  [MCDC-023]
 *
 * MC/DC for fold.h's own conditions: ALGO_FOLD's and ALGO_FOLD_RESULT's, and
 * those of the two functions DEFINE_ALGO_FOLD makes. They are macro-body
 * conditions, which GCC stamps to the line of the use, so they are measured
 * here and not in test/algo/fold_test.c (filtered). Flags as the proof's:
 * CANON_NO_REQUIRE, NDEBUG.
 */
#define CANON_CONTRACT_IMPL

#include "core/slice.h"
#include "algo/fold/fold.h"

DEFINE_SLICE(int)
DEFINE_ALGO_FOLD(int)

static volatile int g_sink;

static void sum(void* acc, const int* elem, void* ctx)
{
    (void)ctx;
    *(int*)acc += *elem;
}

/* An element below zero ends the fold. */
static result_bool_Error sum_natural(void* acc, const int* elem, void* ctx)
{
    (void)ctx;
    return (*elem < 0) ? result_bool_Error_err(ERR_INVALID_ARG)
                       : (*(int*)acc += *elem, result_bool_Error_ok(true));
}

/* One use of the macro, so one line, for both its ends. */
static result_bool_Error fold_result(const int* items, usize len, int* acc)
{
    result_bool_Error r;
    ALGO_FOLD_RESULT(acc, items, len, int, sum_natural, NULL, r);
    return r;
}

int main(void)
{
    int all[3] = { 1, 2, 3 };
    int bad[3] = { 1, -2, 3 };
    const slice_int none = { NULL, 0u };
    const slice_int good = { all, 3u };
    const slice_int ends = { bad, 3u };
    int acc = 0;

    ALGO_FOLD(&acc, all, 3u, int, sum, NULL);                     /* loop: both         */
    g_sink = (int)fold_result(all, 3u, &acc).is_ok;               /* the loop's own end */
    g_sink = (int)fold_result(bad, 3u, &acc).is_ok;               /* an Err ends it     */

    algo_fold_slice_int(&acc, none, sum, NULL);
    algo_fold_slice_int(&acc, good, sum, NULL);
    g_sink = (int)algo_fold_result_slice_int(&acc, none, sum_natural, NULL).is_ok;
    g_sink = (int)algo_fold_result_slice_int(&acc, good, sum_natural, NULL).is_ok;
    g_sink = (int)algo_fold_result_slice_int(&acc, ends, sum_natural, NULL).is_ok;
    g_sink = acc;
    return 0;
}
