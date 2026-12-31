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

/* The hash map's, at the types of its proof. Its driver includes them itself:
 * what they take as axioms hashmap_facts_verify.h proves without them. */
#define CANON_HASHMAP_FACTS
#include "vmacros/vdrivers/hashmap_verify.h"
#include "vmacros/vdrivers/hashmap_lemmas.h"

/* False on purpose, and pinned as unproved: with a lemma or an axiom that says too
 * much, WP proves them, and the job fails. The element behind the last one of a
 * full ring lies where the first one does; and how many slots are used depends on
 * what is in memory, of which two states need not agree. */
/*@ check lemma data_control_places: \forall integer h, n, c; 0 <= h < c && 0 <= n <= c ==> (h + n) % c != h || n == 0;
    check lemma data_control_used{L1, L2}: \forall hashmap_slot* s, integer n; 0 <= n ==> hashmap_used_{L1}(s, n) == hashmap_used_{L2}(s, n);
 */
