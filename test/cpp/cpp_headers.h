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
 * @file cpp_headers.h
 * @brief Every public header of Canon-C, for cpp_test (VERIFY-335)
 *
 * cpp_test.cpp includes this as a program does, and cpp_test_defs.cpp inside
 * extern "C", which C++ programs put around C headers by habit. Canon-C's
 * need none and must bear one.
 */
#ifndef CANON_TEST_CPP_HEADERS_H
#define CANON_TEST_CPP_HEADERS_H

#include "core/primitives/types.h"
#include "core/primitives/sizes.h"
#include "core/primitives/contract.h"
#include "core/primitives/ptr.h"
#include "core/primitives/bits.h"
#include "core/primitives/checked.h"
#include "core/primitives/saturating.h"
#include "core/primitives/compare.h"
#include "core/primitives/lifetime.h"
#include "core/primitives/memops.h"
#include "core/memory.h"
#include "core/arena.h"
#include "core/pool.h"
#include "core/region.h"
#include "core/scope.h"
#include "core/slice.h"
#include "core/ownership.h"
#include "semantics/error.h"
#include "semantics/option/option.h"
#include "semantics/result/result.h"
#include "semantics/borrow.h"
#include "semantics/diag.h"
#include "data/array.h"
#include "data/bitset.h"
#include "data/priority_queue.h"
#include "data/queue.h"
#include "data/range.h"
#include "data/stack.h"
#include "data/stringbuf.h"
#include "data/deque/deque.h"
#include "data/vec/vec.h"
#include "data/vec/vec_decl.h"
#include "data/vec/vec_fmt.h"
#include "data/vec/vec_range.h"
#include "data/deque/deque_decl.h"
#include "semantics/option/option_decl.h"
#include "semantics/result/result_decl.h"
#include "data/convenience/dynstring.h"
#include "data/convenience/dynvec.h"
#include "data/convenience/smallvec.h"
#include "algo/any_all/any_all.h"
#include "algo/filter/filter.h"
#include "algo/find/find.h"
#include "algo/fold/fold.h"
#include "algo/map/map.h"
#include "algo/reverse/reverse.h"
#include "algo/search/search.h"
#include "algo/sort/sort.h"
#include "algo/unique/unique.h"
#include "util/crc.h"
#include "util/file.h"
#include "util/parse.h"
#include "util/random.h"
#ifndef CANON_CPP_NO_STD
#include "util/stopwatch.h"   /* needs a clock of the operating system's */
#endif
#include "util/log/log.h"
#include "util/log/log_macros.h"
#include "util/str/intern.h"
#include "util/str/str.h"
#include "util/str/str_join.h"
#include "util/str/str_split.h"
#include "util/str/str_view.h"

#endif /* CANON_TEST_CPP_HEADERS_H */
