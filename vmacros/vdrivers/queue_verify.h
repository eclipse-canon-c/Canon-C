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

/* vmacros/vdrivers/queue_verify.h                                [VERIFY-413]
 *
 * WP driver for data/queue.h, at int. The queue's fourteen functions are the
 * deque's under the names of a queue, with their contracts in the macro's body
 * (-CC): in the terms of a queue, first in, first out. The deque's functions
 * are proved in 7's family `deque`; the queue's are proved from their contracts
 * in the family `queue`, with the lemmas on the places of a ring, which
 * `data_lemmas` proves.
 */
#ifndef CANON_VDRIVER_QUEUE_VERIFY_H
#define CANON_VDRIVER_QUEUE_VERIFY_H

#include "vmacros/vdrivers/queue_lemmas.h"
#include "vmacros/vdrivers/deque_cc_experiment.h"

#include "data/queue.h"
DEFINE_QUEUE(static inline, int)

#endif /* CANON_VDRIVER_QUEUE_VERIFY_H */
