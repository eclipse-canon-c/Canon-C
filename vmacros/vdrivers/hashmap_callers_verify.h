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
/* hashmap_callers_verify.h -- what a program takes for granted of a map: that
 * get finds what insert stored, that what was removed is gone, that the other
 * keys keep their values, and that a walk meets every element once. Each caller
 * is proved from the map's contracts alone, for any hash function (VERIFY-410).
 */
#ifndef CANON_VDRIVER_HASHMAP_CALLERS_VERIFY_H
#define CANON_VDRIVER_HASHMAP_CALLERS_VERIFY_H

#include "vmacros/vdrivers/hashmap_verify.h"

/*@ requires hashmap_inv_(m) && m->len < m->capacity - m->capacity / 4;
    ensures found: \result == x;
 */
static int caller_stores(hashmap* m, u64 a, int x)
{
    (void)hashmap_insert(m, &a, &x);
    const option_hashmap_val_t r = hashmap_get(m, &a);
    return r.has_value ? r.value : 0;
}

/* Two keys: the second does not change the first's value, unless it is the first */
/*@ requires hashmap_inv_(m) && m->len + 1 < m->capacity - m->capacity / 4;
    ensures kept: \result == (a == b ? y : x);
 */
static int caller_stores_two(hashmap* m, u64 a, int x, u64 b, int y)
{
    (void)hashmap_insert(m, &a, &x);
    /*@ assert one: hashmap_maps_(m, a, x) && m->len < m->capacity - m->capacity / 4; */
    (void)hashmap_insert(m, &b, &y);
    /*@ assert two: a != b ==> hashmap_maps_(m, a, x); */
    /*@ assert new: a == b ==> hashmap_maps_(m, a, y); */
    /*@ assert still: a == \at(a, Pre) && b == \at(b, Pre) && x == \at(x, Pre) && y == \at(y, Pre); */
    const option_hashmap_val_t r = hashmap_get(m, &a);
    return r.has_value ? r.value : 0;
}

/* The one that is taken out is gone, its value comes back, and the other stays */
/*@ requires hashmap_inv_(m) && m->len + 1 < m->capacity - m->capacity / 4 && a != b;
    ensures back: \result == \true && hashmap_lacks_(m, a);
 */
static bool caller_removes(hashmap* m, u64 a, int x, u64 b, int y)
{
    (void)hashmap_insert(m, &a, &x);
    /*@ assert one: hashmap_maps_(m, a, x) && m->len < m->capacity - m->capacity / 4; */
    (void)hashmap_insert(m, &b, &y);
    /*@ assert two: hashmap_maps_(m, a, x) && hashmap_maps_(m, b, y); */
    const result_hashmap_val_t_Error t = hashmap_remove(m, &a);
    /*@ assert out: t.is_ok && t.val.ok == x && hashmap_lacks_(m, a) && hashmap_maps_(m, b, y); */
    const option_hashmap_val_t r = hashmap_get(m, &b);
    return t.is_ok && (t.val.ok == x) && r.has_value && (r.value == y);
}

/* A key that the map has can be given a new value where the map takes no more */
/*@ requires hashmap_inv_(m) && !hashmap_lacks_(m, a);
    ensures taken: \result == \true && hashmap_maps_(m, a, x) && m->len == \old(m->len);
 */
static bool caller_renews(hashmap* m, u64 a, int x)
{
    return hashmap_insert(m, &a, &x).is_ok;
}

/* A value can be changed where it stands */
/*@ requires hashmap_inv_(m) && !hashmap_lacks_(m, a);
    ensures there: \result == x;
 */
static int caller_changes(hashmap* m, u64 a, int x)
{
    int* const p = hashmap_get_or_null(m, &a);
    /*@ ghost Before: ; */
    if (p != NULL) { *p = x; }
    /*@ assert one: \exists integer j; 0 <= j < m->capacity && p == &m->slots[j].value && hashmap_holds_(m->slots, j, a) &&
          m->slots == \at(m->slots, Before) && m->capacity == \at(m->capacity, Before) && m->len == \at(m->len, Before) &&
          hashmap_renewed_{Before, Here}(m->slots, m->capacity, j, x); */
    const option_hashmap_val_t r = hashmap_get(m, &a);
    return r.has_value ? r.value : 0;
}

/* A walk meets as many elements as the map has */
/*@ requires hashmap_inv_read_(m);
    assigns \nothing;
    ensures all: \result == m->len;
 */
static usize caller_walks(const hashmap* m)
{
    usize n = 0;
    usize at = 0;
    const u64* key = NULL;
    const int* val = NULL;
    /*@ loop invariant at <= m->capacity && n == hashmap_used_(m->slots, at) && n <= at;
        loop assigns n, at, key, val;
        loop variant m->capacity - at; */
    while (hashmap_iter_next(m, &at, &key, &val)) { n++; }
    return n;
}

#endif /* CANON_VDRIVER_HASHMAP_CALLERS_VERIFY_H */
