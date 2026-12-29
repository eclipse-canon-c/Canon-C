/* lifetime.c -- lifetime.h's lifetime ids under CBMC, for every value of
 * the counter (tools/cbmc/cbmc.py, VERIFY-218, VERIFY-384).
 *
 * canon_lifetime_next_id_, the id an owner gets under CANON_LIFETIME_DEBUG:
 * its counter, a static local, takes any value, by cbmc.py's
 * --nondet-static. Two calls in a row give a and b, and each is what
 * lifetime.h says an id is: never REGION_ID_STATIC; its lower half the
 * count, so b's is a's and one; its upper half the counter's own address,
 * so b's is a's, but where the count carries into it; and b is not a. The
 * id the guard gives in place of 0, ~REGION_ID_STATIC, has no such halves,
 * so nothing is said of a pair with it but that neither is 0. WP proves
 * the first claim, its one `ensures`, at level 4 alone, the plain counter;
 * CBMC checks all four at the three levels of lifetime.h's ladder a GCC
 * build reaches, one a path: "c11", C11's atomic_fetch_add_explicit, at
 * CBMC's own C11; "gnu", GCC's __atomic_fetch_add, at C99 (--c99); and
 * "plain", level 4 (CANON_LIFETIME_NO_ATOMICS). With one thread: two
 * threads' increments, what the atomics are for, stay the concurrency
 * test's (test/concurrency/lifetime_token_test.c). With one counter: two
 * translation units' are separate_compilation_test's.
 *
 * Level 3 is MSVC's: _InterlockedIncrement64, and at x86 the
 * compare-and-swap loop canon_lifetime_inc64_cas_, behind
 * #include <intrin.h>. No path here reaches it, and cbmc.py checks that
 * none defines it, as the author chose (VERIFY-218); the Win32 job's
 * lifetime_test runs it.
 *
 * The control: two calls give one id. Until OWN-004 it was the opposite,
 * two ids for two calls on one owner, false for one value of the counter,
 * where the guard gave 1.
 */
#include "core/primitives/lifetime.h"

#include <stdint.h>

/* The id the generator's guard gives in place of REGION_ID_STATIC. */
#define GUARDS (~REGION_ID_STATIC)

void harness_canon_lifetime_next_id_(void)
{
    const region_id_t a = canon_lifetime_next_id_();
    const region_id_t b = canon_lifetime_next_id_();
    const _Bool guarded = a == GUARDS || b == GUARDS;
    __CPROVER_assert(a != REGION_ID_STATIC && b != REGION_ID_STATIC, "never REGION_ID_STATIC");
    __CPROVER_assert(guarded || (u32)b == (u32)(a + 1u), "the lower half the count, one more a call");
    __CPROVER_assert(guarded || (u32)b == 0u || b >> 32 == a >> 32,
                     "the upper half the counter's, but where the count carries");
    __CPROVER_assert(guarded || a != b, "two calls in a row, two ids");
}

void control_false_claim(void)
{
    const region_id_t a = canon_lifetime_next_id_();
    const region_id_t b = canon_lifetime_next_id_();
    __CPROVER_assert(a == b, "false: two calls give one id");
}
