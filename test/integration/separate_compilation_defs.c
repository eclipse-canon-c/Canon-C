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

/* The definition side of separate_compilation_test (VERIFY-049): one
 * translation unit, external linkage, as the headers' examples show. It
 * does not include the shared header: the containers' definitions and
 * declarations meet only at link time, which is what the test checks.
 * algo/'s generic functions need their X_defn.h alone, as its comment says:
 * each includes its X_decl.h, and the compiler compares the definitions with
 * the declarations (VERIFY-339). */
#include "algo/any_all/any_all_defn.h"
#include "algo/filter/filter_defn.h"
#include "algo/find/find_defn.h"
#include "algo/fold/fold_defn.h"
#include "algo/map/map_defn.h"
#include "algo/reverse/reverse_defn.h"
#include "algo/search/search_defn.h"
#include "algo/sort/sort_defn.h"
#include "algo/unique/unique_defn.h"
#include "semantics/option/option_defn.h"
#include "semantics/result/result_defn.h"
#include "data/vec/vec_defn.h"
#include "data/deque/deque_defn.h"
#include "data/stack.h"
#include "data/queue.h"

typedef struct { int id; } SepTask;
typedef enum { SEP_NONE, SEP_LOST } SepError;

DEFINE_OPTION_ALL(, SepTask)   /* external: the header declares it extern */
DEFINE_RESULT_ALL(, SepTask, SepError)
DEFINE_VEC(, SepTask)
DEFINE_STACK(, SepTask)
DEFINE_DEQUE(, SepTask)
DEFINE_QUEUE(, SepTask)

CANON_C_LINKAGE_ result_bool_Error sep_add_positive(int* acc, const int* elem, void* ctx);

result_bool_Error sep_add_positive(int* acc, const int* elem, void* ctx) {
    (void)ctx;
    if (*elem < 0) { return result_bool_Error_err(ERR_INVALID_ARG); }
    *acc += *elem;
    return result_bool_Error_ok(true);
}

#include "core/region.h"
CANON_C_LINKAGE_ void sep_region_ids(region_id_t* ids, int n);

void sep_region_ids(region_id_t* ids, int n) {
    for (int i = 0; i < n; i++) {
        Region r;
        region_begin(&r);
        ids[i] = region_id(&r);
        region_end(&r);
    }
}
