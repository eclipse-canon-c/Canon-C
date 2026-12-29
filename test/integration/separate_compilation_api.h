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

/* The shared header of separate_compilation_test (VERIFY-049 S1, S2): the
 * declaration side of the documented separate-compilation path, written as
 * the headers' examples now show it. Included by the test, which only calls,
 * and by nothing else; separate_compilation_defs.c holds the definitions. */
#ifndef CANON_TEST_SEPARATE_COMPILATION_API_H
#define CANON_TEST_SEPARATE_COMPILATION_API_H

/* A Result, declared before any other header, so that result_decl.h has by
 * itself what its macros use: no test had included it (VERIFY-335). */
#include "semantics/result/result_decl.h"

/* A struct element type, as the examples use. */
typedef struct { int id; } SepTask;
typedef enum { SEP_NONE, SEP_LOST } SepError;

DECLARE_RESULT_ALL(extern, SepTask, SepError)

/* ALGO_SORT_TYPED's buffer, of 8 elements in place of 128 (VERIFY-339). */
#define ALGO_SORT_STACK_TEMP_MAX 8
#include "algo/any_all/any_all_decl.h"
#include "algo/filter/filter_decl.h"
#include "algo/find/find_decl.h"
#include "algo/fold/fold_decl.h"
#include "algo/map/map_decl.h"
#include "algo/reverse/reverse_decl.h"
#include "algo/search/search_decl.h"
#include "algo/sort/sort_decl.h"
#include "algo/unique/unique_decl.h"
#include "semantics/option/option_decl.h"
#include "data/vec/vec_decl.h"
#include "data/deque/deque_decl.h"
#include "data/stack.h"
#include "data/queue.h"

DECLARE_OPTION_ALL(extern, SepTask)
DECLARE_VEC(SepTask)
DECLARE_STACK(SepTask)
DECLARE_DEQUE(SepTask)
DECLARE_QUEUE(SepTask)

/* A fallible fold function, which fold_decl.h has the type for (VERIFY-339).
 * With a C name, as the library's: 21 · C++ compiles its caller as C++, and the
 * file that defines it as C. */
CANON_C_LINKAGE_ result_bool_Error sep_add_positive(int* acc, const int* elem, void* ctx);

/* The ids of N local Regions of the unit that defines it, one after another,
 * as the test's own function gives those of its (OWN-004). */
#include "core/region.h"
CANON_C_LINKAGE_ void sep_region_ids(region_id_t* ids, int n);

/* algo/'s macros and slice functions, on the functions declared above: each
 * entry header made functions of its own after its declarations, and C
 * refused the file (VERIFY-339). In a header, as Clang wants what a file does
 * not call. */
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
CANON_OPTION(int)
DEFINE_ALGO_ANY_ALL(int)
DEFINE_ALGO_FILTER(int)
DEFINE_ALGO_FIND(int)
DEFINE_ALGO_FOLD(int)
DEFINE_ALGO_MAP_INPLACE(int)
DEFINE_ALGO_REVERSE(int)
DEFINE_ALGO_SEARCH(int)
DEFINE_ALGO_SORT(int)
DEFINE_ALGO_UNIQUE(int)

#endif /* CANON_TEST_SEPARATE_COMPILATION_API_H */
