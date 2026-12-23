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
 * algo/'s generic functions are declared here too, as a module's own .c file
 * has them through its header, and the compiler compares each definition
 * with its declaration (VERIFY-330). */
#include "algo/any_all/any_all_decl.h"
#include "algo/any_all/any_all_defn.h"
#include "algo/filter/filter_decl.h"
#include "algo/filter/filter_defn.h"
#include "algo/find/find_decl.h"
#include "algo/find/find_defn.h"
#include "algo/map/map_decl.h"
#include "algo/map/map_defn.h"
#include "algo/reverse/reverse_decl.h"
#include "algo/reverse/reverse_defn.h"
#include "algo/search/search_decl.h"
#include "algo/search/search_defn.h"
#include "algo/sort/sort_decl.h"
#include "algo/sort/sort_defn.h"
#include "algo/unique/unique_decl.h"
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
