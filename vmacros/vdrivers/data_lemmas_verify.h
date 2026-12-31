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

/* data_lemmas_verify.h -- the lemmas that data/'s drivers give WP, proved
 * (VERIFY-413), by the -CC workflow's family data_lemmas, which asks for lemmas
 * alone (-wp-prop=@lemma), as util_lemmas_verify.h does for util/'s: WP proves no
 * lemma where it runs on functions named by -wp-fct, but uses each all the same.
 */
#include "vmacros/vdrivers/queue_lemmas.h"

/* False on purpose, and pinned as unproved: with a lemma that says too much, WP
 * proves it, and the job fails. The element behind the last one of a full ring
 * lies where the first one does. */
/*@ check lemma data_control_places: \forall integer h, n, c; 0 <= h < c && 0 <= n <= c ==> (h + n) % c != h || n == 0; */
