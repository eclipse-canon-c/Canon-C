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

/* queue_lemmas.h -- the places of a ring of c slots, for the queue's driver: the
 * i-th element from the front h lies at (h + i) % c. Two elements lie at two
 * places, and the i-th behind a front that has moved on is the one after it.
 */
/*@
    lemma queue_place: \forall integer x, c; 0 < c && 0 <= x ==> 0 <= x % c < c;
    lemma queue_in:    \forall integer x, c; 0 <= x < c ==> x % c == x;
    lemma queue_once:  \forall integer x, c; 0 < c <= x < 2 * c ==> x % c == x - c;
    lemma queue_apart: \forall integer h, i, n, c; 0 <= h < c && 0 <= i < n < c ==> (h + i) % c != (h + n) % c;
    lemma queue_step:  \forall integer h, i, c; 0 <= h < c && 0 <= i < c ==> ((h + 1) % c + i) % c == (h + i + 1) % c;
 */
