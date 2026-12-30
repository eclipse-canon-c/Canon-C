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

/* A slice of bool, by a name of its own: before C23 bool is a macro, which
 * DEFINE_SLICE pastes as it stands and algo/'s macros expand (core/slice.h). In
 * a header, for the functions that no test calls. (VERIFY-386.) */
#ifndef CANON_TEST_SUPPORT_FLAG_SLICE_H
#define CANON_TEST_SUPPORT_FLAG_SLICE_H

#include <stdbool.h>

#include "core/slice.h"
#include "algo/any_all/any_all.h"

typedef bool flag;
DEFINE_SLICE(flag)
DEFINE_ALGO_ANY_ALL(flag)

#endif /* CANON_TEST_SUPPORT_FLAG_SLICE_H */
