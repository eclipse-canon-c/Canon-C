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
 * @file cpp_test_types.h
 * @brief The types of cpp_test, C++'s own among them, and what Canon-C makes
 *        for them (VERIFY-335)
 *
 * In a header, as the README says to: Clang's -Wunused-function reports each
 * function made in a source file that the file does not call.
 */
#ifndef CANON_TEST_CPP_TEST_TYPES_H
#define CANON_TEST_CPP_TEST_TYPES_H

#include "test/cpp/cpp_test_class.h"

/* Not copied byte for byte: each copy counts itself. An Option holds one, by
 * C++'s own copies; a container and a Result refuse it (cpp_elements.cpp). */
class Counted {
public:
    Counted() : value_(0) { alive++; }
    explicit Counted(int value) : value_(value) { alive++; }
    Counted(const Counted& other) : value_(other.value_) { alive++; }
    Counted& operator=(const Counted& other) { value_ = other.value_; return *this; }
    ~Counted() { alive--; }
    int value() const { return value_; }
    static int alive;
private:
    int value_;
};

typedef const char* cstring;

/* Defined in cpp_test_defs.cpp, another C++ file, and declared before any
 * use of theirs here. */
DECLARE_OPTION_ALL(extern, Id)
DECLARE_RESULT_ALL(extern, Id, Level)
DECLARE_DEQUE(Id)
DECLARE_QUEUE(Id)

#define HASHMAP_KEY_TYPE  Id
#define HASHMAP_VAL_TYPE  Id
#define HASHMAP_HASH_FN   hash_id
#define HASHMAP_EQ_FN     equal_id
#define HASHMAP_TYPE_NAME id_map
#define HASHMAP_FN(name)  id_map_##name
#include "data/hashmap/hashmap_decl.h"
#undef HASHMAP_KEY_TYPE
#undef HASHMAP_VAL_TYPE
#undef HASHMAP_HASH_FN
#undef HASHMAP_EQ_FN
#undef HASHMAP_TYPE_NAME
#undef HASHMAP_FN

CANON_OPTION(Level)
CANON_OPTION(cstring)
CANON_OPTION(Counted)
CANON_RESULT(Level, Error)
CANON_RESULT(cstring, Level)
CANON_RESULT(Id, Error)
CANON_RESULT(int, Id)

DEFINE_SLICE(int)
DEFINE_SLICE(f64)
DEFINE_SLICE(Color)
DEFINE_SLICE(Id)
DEFINE_BORROWED(Id)
DEFINE_BORROWED_SLICE(Id)

DEFINE_VEC(static inline, int)
DEFINE_VEC_SLICE(int)
DEFINE_VEC_RANGE(static inline, int)
DEFINE_VEC_FMT(static inline, int)
DEFINE_VEC(static inline, Id)
DEFINE_VEC(static inline, Color)
DEFINE_STACK(static inline, Id)
DEFINE_DEQUE(static inline, Level)
DEFINE_QUEUE(static inline, Level)
DEFINE_ARRAY(Color, 4)
DEFINE_PRIORITY_QUEUE(Id)
DEFINE_DYNVEC(Id)
DEFINE_SMALLVEC(Color, 2)

DEFINE_ALGO_SORT(int)
DEFINE_ALGO_SEARCH(int)
DEFINE_ALGO_FIND(int)
DEFINE_ALGO_ANY_ALL(int)
DEFINE_ALGO_FILTER(int)
DEFINE_ALGO_FOLD(int)
DEFINE_ALGO_MAP(int, f64)
DEFINE_ALGO_MAP_INPLACE(int)
DEFINE_ALGO_REVERSE(int)
DEFINE_ALGO_UNIQUE(int)

/* Defined in cpp_test_c.c, by a C compiler, with DEFINE_VEC(, Point). */
DECLARE_VEC(Point)

/* Containers of a type this program knows by name alone, as a C module may
 * give them. Visual C++ does not take them: to it, a function with a C name
 * cannot return a type that is only declared (C2526; VERIFY-336). */
#if !defined(_MSC_VER) || defined(__clang__)
typedef struct Opaque Opaque;
DECLARE_OPTION_TYPEDEF(Opaque)
DECLARE_VEC(Opaque)
DECLARE_DEQUE(Opaque)
#endif

static u64 hash_level(const Level* key, void*) { return static_cast<u64>(*key) * 0x9E3779B97F4A7C15u; }
static bool equal_level(const Level* a, const Level* b, void*) { return *a == *b; }

#define HASHMAP_KEY_TYPE  Level
#define HASHMAP_VAL_TYPE  Id
#define HASHMAP_HASH_FN   hash_level
#define HASHMAP_EQ_FN     equal_level
#define HASHMAP_TYPE_NAME level_map
#define HASHMAP_FN(name)  level_map_##name
#include "data/hashmap/hashmap.h"

#endif /* CANON_TEST_CPP_TEST_TYPES_H */
