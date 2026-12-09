/* lifetime.c -- lifetime.h's lifetime ids under CBMC, for every value of
 * the counter and every owner's address (tools/cbmc/cbmc.py, VERIFY-218).
 *
 * canon_lifetime_next_id_, the id an owner gets under CANON_LIFETIME_DEBUG:
 * its counter, a static local, takes any value, by cbmc.py's
 * --nondet-static, and the owner any address, from any 64-bit integer. The
 * id is never REGION_ID_STATIC, and it is the counter, advanced by one a
 * call, XOR the owner's address, or 1 where that is 0. WP proves the first,
 * its one `ensures`, at level 4 alone, the plain counter; CBMC checks both
 * at the three levels of lifetime.h's ladder a GCC build reaches, one a
 * path: "c11", C11's atomic_fetch_add_explicit, at CBMC's own C11; "gnu",
 * GCC's __atomic_fetch_add, at C99 (--c99); and "plain", level 4
 * (CANON_LIFETIME_NO_ATOMICS). With one thread: two threads' increments,
 * what the atomics are for, stay the concurrency test's
 * (test/concurrency/lifetime_token_test.c).
 *
 * Level 3 is MSVC's: _InterlockedIncrement64, and at x86 the
 * compare-and-swap loop canon_lifetime_inc64_cas_, behind
 * #include <intrin.h>. No path here reaches it, and cbmc.py checks that
 * none defines it, as the author chose (VERIFY-218); the Win32 job's
 * lifetime_test runs it.
 *
 * The control: two calls on one owner give two ids. lifetime.h says it is
 * false, its guard mapping 0 onto 1, which a call also gives, and CBMC
 * must find such a pair.
 */
#include "core/primitives/lifetime.h"

#include <stdint.h>

u64 nondet_u64(void);

/* An owner at any address. */
static const void *any_owner(void)
{
    return (const void *)(uintptr_t)nondet_u64();
}

/* The id lifetime.h says an owner gets when the counter is c. */
static region_id_t id_of(region_id_t c, const void *owner)
{
    const region_id_t x = c ^ (region_id_t)(uintptr_t)owner;
    return x == REGION_ID_STATIC ? (region_id_t)1 : x;
}

void harness_canon_lifetime_next_id_(void)
{
    /* A first call on NULL, at address 0, gives the counter, or 1 where
     * it is 0: the counter is that id, or 0 or 1 where the id is 1. The
     * second call is on any owner. */
    const region_id_t first = canon_lifetime_next_id_(NULL);
    const void *owner = any_owner();
    const region_id_t id = canon_lifetime_next_id_(owner);
    __CPROVER_assert(first != REGION_ID_STATIC && id != REGION_ID_STATIC, "never REGION_ID_STATIC");
    __CPROVER_assert(id == id_of(first + 1u, owner) || (first == 1u && id == id_of(1u, owner)),
                     "the counter, advanced by one, XOR the owner's address, or 1 for 0");
}

void control_false_claim(void)
{
    const void *owner = any_owner();
    const region_id_t a = canon_lifetime_next_id_(owner);
    const region_id_t b = canon_lifetime_next_id_(owner);
    __CPROVER_assert(a != b, "false: two calls on one owner give two ids");
}
