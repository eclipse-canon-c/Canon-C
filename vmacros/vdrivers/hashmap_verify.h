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
/* vmacros/vdrivers/hashmap_verify.h                              [VERIFY-055]
 *
 * WP driver for data/hashmap/, header-only, u64 -> int. hashmap's contracts
 * are in hashmap_impl.h's functions, not in macro bodies, but the option
 * and result types it instantiates carry theirs in macro bodies, so the unit
 * is preprocessed with -CC, as the other data/ units.
 *
 * The hash and equality functions are declared, with contracts, and not defined:
 * they read the key or the two, and write nothing. What the hash computes is
 * u64_hash, of which WP knows nothing but that it is a function of the key; the
 * equality is ==. So what is proved holds for any hash. HASHMAP_KEY_HASH and
 * HASHMAP_KEY_SAME give their names to the map's contracts (VERIFY-414). A
 * caller's own functions must meet hashmap's requirements in the same way.
 */
#ifndef CANON_VDRIVER_HASHMAP_VERIFY_H
#define CANON_VDRIVER_HASHMAP_VERIFY_H

#define CANON_WP_STEPS
#include "core/primitives/types.h"

/*@ axiomatic U64Hash { logic integer u64_hash(integer k); }
*/
/*@ requires \valid_read(k);
    assigns \nothing;
    ensures \result == u64_hash(*k); */
extern u64 hash_u64(const u64* k, void* ctx);

/*@ requires \valid_read(a) && \valid_read(b);
    assigns \nothing;
    ensures \result <==> *a == *b; */
extern bool eq_u64(const u64* a, const u64* b, void* ctx);

#define HASHMAP_KEY_HASH(k)    u64_hash(k)
#define HASHMAP_KEY_SAME(a, b) ((a) == (b))
#define HASHMAP_KEY_TYPE u64
#define HASHMAP_VAL_TYPE int
#define HASHMAP_HASH_FN  hash_u64
#define HASHMAP_EQ_FN    eq_u64
#include "data/hashmap/hashmap.h"
#ifndef CANON_HASHMAP_FACTS
#include "vmacros/vdrivers/hashmap_lemmas.h"
#endif

#endif /* CANON_VDRIVER_HASHMAP_VERIFY_H */
