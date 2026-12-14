/* hashmap.c -- the hashmap's two helpers whose goals WP leaves unproved,
 * hm_home and hm_wrap, its masks, under CBMC (tools/cbmc/cbmc.py,
 * VERIFY-262).
 *
 * WP's unit frama-c-hashmap leaves two goals of the hashmap's own, the
 * postconditions of hm_home and hm_wrap, \result < capacity: each a
 * bitwise AND with capacity - 1, which the provers do not take as a
 * bound. One harness a function, harness_<function>, the hashmap
 * included as vmacros/vdrivers/hashmap_verify.h includes it, its keys u64
 * and its values int. cbmc.py's check holds the two to the goals
 * frama-c-hashmap pins.
 *
 * What each must do: give a slot of the map, below its capacity, for a
 * hash or an index any and any capacity of at least 1, as the contract
 * says; and, for a capacity a power of two, as hashmap_init accepts no
 * other (hashmap.h, "Capacity must be a power of 2"), the hash's or the
 * index's remainder by it: hm_home the hash's home slot, hm_wrap an index
 * past the last slot back to the first.
 *
 * One path, "default": the two make no check. The control: a false claim,
 * which CBMC must refute.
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

void harness_hm_wrap(void)
{
    const usize index = nondet_usize();
    const usize capacity = any_capacity();
    __CPROVER_assert(hm_wrap(index, capacity) < capacity, "a slot below the capacity, for any capacity");
    const usize power = any_power_of_two();
    __CPROVER_assert(hm_wrap(index, power) == index % power,
                     "for a power of two, the index's remainder by it: past the last slot, the first");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    const u64 hash = nondet_u64();
    const usize capacity = any_capacity();
    __CPROVER_assert(hm_home(hash, capacity) == (usize)(hash % (u64)capacity),
                     "false: the hash's remainder for any capacity");
}
