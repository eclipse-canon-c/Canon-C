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


/* Every container of bool, whose name <stdbool.h> makes _Bool of before C23:
 * the Option it gives must have the name that CANON_OPTION(bool) made
 * (VERIFY-385: stack, queue, array, priority_queue and find wrote it by hand,
 * and did not compile at C99, C11 and C17). In a header, for a test calls only
 * some of the functions, and a compiler warns of the others in a .c file. */
#ifndef CANON_TEST_SUPPORT_BOOL_CONTAINERS_H
#define CANON_TEST_SUPPORT_BOOL_CONTAINERS_H

#include "core/slice.h"
#include "semantics/option/option.h"
#include "algo/find/find.h"
#include "data/array.h"
#include "data/deque/deque.h"
#include "data/priority_queue.h"
#include "data/queue.h"
#include "data/stack.h"
#include "data/vec/vec.h"

CANON_OPTION(bool)
DEFINE_SLICE(bool)
DEFINE_VEC(static inline, bool)
DEFINE_STACK(static inline, bool)
DEFINE_DEQUE(static inline, bool)
DEFINE_QUEUE(static inline, bool)
DEFINE_ARRAY(bool, 2)
DEFINE_PRIORITY_QUEUE(bool)
DEFINE_ALGO_FIND(bool)

#endif /* CANON_TEST_SUPPORT_BOOL_CONTAINERS_H */
