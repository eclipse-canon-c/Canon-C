/*
 * The hash map with u64 keys and int values, as its proof instantiates it
 * (vmacros/vdrivers/hashmap_verify.h), but with functions of its own, the quick
 * start's: the proof is for any, and has no body for them (VERIFY-414). For the
 * programs that run it: hashmap.c, and Aorai's two in tools/aorai/programs.
 */
#ifndef CANON_EVA_HASHMAP_INSTANCE_H
#define CANON_EVA_HASHMAP_INSTANCE_H

#include "core/primitives/types.h"

#define HASHMAP_KEY_HASH(k)    (((k) * 11400714819323198485) % 18446744073709551616)
#define HASHMAP_KEY_SAME(a, b) ((a) == (b))

/*@ requires \valid_read(k);
    assigns \nothing;
    ensures \result == HASHMAP_KEY_HASH(*k); */
static u64 hash_u64(const u64* k, void* ctx)
{
    (void)ctx;
    return *k * 11400714819323198485ULL;
}

/*@ requires \valid_read(a) && \valid_read(b);
    assigns \nothing;
    ensures \result <==> HASHMAP_KEY_SAME(*a, *b); */
static bool eq_u64(const u64* a, const u64* b, void* ctx)
{
    (void)ctx;
    return *a == *b;
}

#define HASHMAP_KEY_TYPE u64
#define HASHMAP_VAL_TYPE int
#define HASHMAP_HASH_FN  hash_u64
#define HASHMAP_EQ_FN    eq_u64
#include "data/hashmap/hashmap.h"

#endif /* CANON_EVA_HASHMAP_INSTANCE_H */
