/* hashmap.c -- the hashmap's one helper whose goal WP leaves unproved,
 * hm_home, its mask, under CBMC (tools/cbmc/cbmc.py, VERIFY-262).
 *
 * WP's unit frama-c-hashmap leaves one goal of the hashmap's own, the
 * postcondition of hm_home, \result < capacity: a bitwise AND with
 * capacity - 1, which the provers do not take as a bound. One harness,
 * harness_hm_home, the hashmap included with u64 keys and int values.
 * cbmc.py's check holds it to the goal that frama-c-hashmap pins. Until
 * VERIFY-414 hm_wrap masked too, and had a harness here; it compares now,
 * which WP proves.
 *
 * What it must do: give a slot of the map, below its capacity, for any hash
 * and any capacity of at least 1, as the contract says; and, for a capacity
 * a power of two, as hashmap_init accepts no other (hashmap.h, "Capacity must
 * be a power of 2"), the hash's remainder by it, its home slot.
 *
 * One path, "default": it makes no check. The control: a false claim, which
 * CBMC must refute.
 */
#define CANON_CONTRACT_IMPL
#include "core/primitives/types.h"

u64 nondet_u64(void);
usize nondet_usize(void);
unsigned nondet_unsigned(void);

/* The hashmap as frama-c-hashmap's driver includes it. */
static u64 hash_u64(const u64 *k, void *ctx)
{
    (void)ctx;
    const u64 h = *k * 11400714819323198485ULL;
    return h ? h : 1u;
}

static bool eq_u64(const u64 *a, const u64 *b, void *ctx)
{
    (void)ctx;
    return *a == *b;
}

#define HASHMAP_KEY_TYPE u64
#define HASHMAP_VAL_TYPE int
#define HASHMAP_HASH_FN  hash_u64
#define HASHMAP_EQ_FN    eq_u64
#include "data/hashmap/hashmap.h"

/* A capacity of at least 1, any; and a power of two, any. */
static usize any_capacity(void)
{
    const usize capacity = nondet_usize();
    __CPROVER_assume(capacity >= 1u);
    return capacity;
}

static usize any_power_of_two(void)
{
    const unsigned k = nondet_unsigned();
    __CPROVER_assume(k < sizeof(usize) * 8u);
    return (usize)1 << k;
}

void harness_hm_home(void)
{
    const u64 hash = nondet_u64();
    const usize capacity = any_capacity();
    __CPROVER_assert(hm_home(hash, capacity) < capacity, "a slot below the capacity, for any capacity");
    const usize power = any_power_of_two();
    __CPROVER_assert(hm_home(hash, power) == (usize)(hash % (u64)power),
                     "for a power of two, the hash's remainder by it: its home slot");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    const u64 hash = nondet_u64();
    const usize capacity = any_capacity();
    __CPROVER_assert(hm_home(hash, capacity) == (usize)(hash % (u64)capacity),
                     "false: the hash's remainder for any capacity");
}
