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
 * @file cpp_elements.cpp
 * @brief The types Canon-C's containers and Result take in C++, and refuse
 *        (VERIFY-335)
 *
 * What the library copies, it copies byte for byte, as C does. A type whose
 * copies need C++ code of their own, std::string or this file's Owner, would
 * compile and be wrong; it is refused instead, by a static_assert of
 * core/primitives/types.h, CANON_COPYABLE_, where the container or the
 * Result is made.
 *
 * CMakeLists.txt compiles this file twice for each CASE_: with ELEMENT as
 * Plain it must compile, and as Owner it must not, with the library's
 * message.
 */
#define CANON_CONTRACT_IMPL

#include "core/slice.h"
#include "semantics/option/option.h"

struct Plain { int number; };

class Owner {
public:
    Owner() : number_(0) {}
    Owner(const Owner& other) : number_(other.number_) {}
    Owner& operator=(const Owner& other) { number_ = other.number_; return *this; }
    ~Owner() {}
private:
    int number_;
};

typedef ELEMENT Element;

#if defined(CASE_vec)
#include "data/vec/vec.h"
CANON_OPTION(Element)
DEFINE_VEC(static inline, Element)
#elif defined(CASE_deque)
#include "data/deque/deque.h"
CANON_OPTION(Element)
DEFINE_DEQUE(static inline, Element)
#elif defined(CASE_array)
#include "data/array.h"
CANON_OPTION(Element)
DEFINE_SLICE(Element)
DEFINE_ARRAY(Element, 4)
#elif defined(CASE_priority_queue)
#include "data/priority_queue.h"
CANON_OPTION(Element)
DEFINE_PRIORITY_QUEUE(Element)
#elif defined(CASE_dynvec)
#include "data/convenience/dynvec.h"
DEFINE_DYNVEC(Element)
#elif defined(CASE_smallvec)
#include "data/convenience/smallvec.h"
CANON_OPTION(Element)
DEFINE_VEC(static inline, Element)
DEFINE_SMALLVEC(Element, 4)
#elif defined(CASE_hashmap_key) || defined(CASE_hashmap_value)
#ifdef CASE_hashmap_key
typedef Element Key;
typedef int Value;
#else
typedef int Key;
typedef Element Value;
#endif
static u64 hash_key(const Key*, void*) { return 1u; }
static bool equal_key(const Key*, const Key*, void*) { return true; }
#define HASHMAP_KEY_TYPE Key
#define HASHMAP_VAL_TYPE Value
#define HASHMAP_HASH_FN  hash_key
#define HASHMAP_EQ_FN    equal_key
#include "data/hashmap/hashmap.h"
#elif defined(CASE_sort)
#include "algo/sort/sort.h"
DEFINE_SLICE(Element)
DEFINE_ALGO_SORT(Element)
#elif defined(CASE_reverse)
#include "algo/reverse/reverse.h"
DEFINE_SLICE(Element)
DEFINE_ALGO_REVERSE(Element)
#elif defined(CASE_unique)
#include "algo/unique/unique.h"
DEFINE_SLICE(Element)
DEFINE_ALGO_UNIQUE(Element)
#elif defined(CASE_filter)
#include "algo/filter/filter.h"
DEFINE_SLICE(Element)
DEFINE_ALGO_FILTER(Element)
#elif defined(CASE_result_value)
#include "semantics/error.h"
#include "semantics/result/result.h"
CANON_RESULT(Element, Error)
#elif defined(CASE_result_error)
#include "semantics/result/result.h"
CANON_RESULT(int, Element)
#elif defined(CASE_result_decl)
#include "semantics/result/result_decl.h"
DECLARE_RESULT_ALL(extern, int, Element)
#else
#error "no CASE_ defined"
#endif
