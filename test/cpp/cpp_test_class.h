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
 * @file cpp_test_class.h
 * @brief The two C++ types whose containers cpp_test.cpp uses and
 *        cpp_test_defs.cpp defines (VERIFY-335)
 */
#ifndef CANON_TEST_CPP_TEST_CLASS_H
#define CANON_TEST_CPP_TEST_CLASS_H

#include "core/primitives/types.h"

enum class Level : unsigned char { low = 1, high = 2 };

/* Copied byte for byte, as Canon-C copies, though made by constructors. */
class Id {
public:
    Id() : value_(0) {}
    explicit Id(int value) : value_(value) {}
    int value() const { return value_; }
private:
    int value_;
};

/* The hash and the equality of a map whose functions cpp_test_defs.cpp
 * defines. */
u64  hash_id(const Id* key, void* ctx);
bool equal_id(const Id* a, const Id* b, void* ctx);

#endif /* CANON_TEST_CPP_TEST_CLASS_H */
