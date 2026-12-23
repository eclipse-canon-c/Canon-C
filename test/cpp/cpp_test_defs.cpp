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

/* The third file of cpp_test (VERIFY-335): containers of a C++ class with
 * external functions, defined here and declared by cpp_test_types.h, so that
 * they meet at link time, as test/integration/separate_compilation_defs.c's
 * do for C. */
extern "C" {   /* needless, and must do no harm: cpp_headers.h */
#include "test/cpp/cpp_headers.h"
}
#include "test/cpp/cpp_test_class.h"
#include "semantics/option/option_defn.h"
#include "semantics/result/result_defn.h"
#include "data/deque/deque_defn.h"

DEFINE_OPTION_ALL(, Id)
DEFINE_RESULT_ALL(, Id, Level)
DEFINE_DEQUE(, Id)
DEFINE_QUEUE(, Id)

u64  hash_id(const Id* key, void*)               { return static_cast<u64>(key->value()) * 0x9E3779B97F4A7C15u; }
bool equal_id(const Id* a, const Id* b, void*)   { return a->value() == b->value(); }

#define HASHMAP_KEY_TYPE  Id
#define HASHMAP_VAL_TYPE  Id
#define HASHMAP_HASH_FN   hash_id
#define HASHMAP_EQ_FN     equal_id
#define HASHMAP_TYPE_NAME id_map
#define HASHMAP_FN(name)  id_map_##name
#include "data/hashmap/hashmap_defn.h"
