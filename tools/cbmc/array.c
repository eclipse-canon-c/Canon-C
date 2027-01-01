/* array.c -- array.h's three functions whose goals WP leaves unproved, and
 * the two whose answer no contract states, under CBMC, each against what
 * data/array.h says it does (tools/cbmc/cbmc.py, VERIFY-262, VERIFY-431).
 *
 * WP's unit frama-c-array instantiates the array at (int, 8) and leaves
 * six goals of its own in three functions: array_int_8_as_bytes and
 * array_int_8_as_cbytes, the preconditions of their calls to bytes_from
 * and cbytes_from, which hand the elements to a byte view WP's model does
 * not carry across; and array_int_8_equal, four of its call to memcmp,
 * whose \dangling WP does not implement. One harness a function,
 * harness_<function>, at (int, 8) as there: option and slice at int, then
 * DEFINE_ARRAY(int, 8), as vmacros/vdrivers/array_verify.h. cbmc.py's
 * check holds the three to the goals frama-c-array pins.
 *
 * An array is any: its eight elements any values. equal is given NULL,
 * either of two arrays, or the same one twice.
 *
 * What each does is stated here, from array.h's words, not its code:
 * equal is false if either is NULL, true for the same array, and
 * otherwise true exactly when the two arrays' elements are equal, which
 * for int, without padding, is memcmp's equality; as_bytes and as_cbytes
 * view the array's elements, N * sizeof(type) bytes, 32; len is N, 8, and
 * size_bytes N * sizeof(type), which their contracts cannot say, for ACSL in
 * a macro's body does not see the macro's N.
 *
 * as_bytes and as_cbytes check with require_msg that the array is not
 * NULL: on "default" a contract fails exactly there; on "no_require"
 * (CANON_NO_REQUIRE), the build the proofs make, the array is not NULL.
 * The control: a false claim, which CBMC must refute.
 */
#define CANON_CONTRACT_IMPL
#include "semantics/option/option.h"
CANON_OPTION(int)
#include "core/slice.h"
DEFINE_SLICE(int)
#include "data/array.h"
DEFINE_ARRAY(int, 8)

int nondet_int(void);

#define ELEMS ((usize)8)

#ifdef CANON_NO_REQUIRE
#define REQUIRES 0
#else
#define REQUIRES 1
#endif

/* ── The handler, as in memory.c ─────────────────────────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract of array.h fails only where its precondition is broken");
    __CPROVER_assume(0);
}

static void expect(_Bool is_broken)
{
    contract_set_handler(contract_fails);
    broken = is_broken;
}

static void returned(void)
{
    __CPROVER_assert(!broken, "a broken precondition is caught");
}

/* ── Arrays ──────────────────────────────────────────────────────────── */

static array_int_8 x, y;

static void any_arrays(void)
{
    for (usize i = 0; i < ELEMS; i++) {
        x.items[i] = nondet_int();
        y.items[i] = nondet_int();
    }
}

/* NULL, x or y. */
static array_int_8 *any_array(void)
{
    const int given = nondet_int();
    __CPROVER_assume(given >= 0 && given <= 2);
    array_int_8 *a = NULL;
    if (given == 1) {
        a = &x;
    } else if (given == 2) {
        a = &y;
    }
    return a;
}

static _Bool same_elements(const array_int_8 *a, const array_int_8 *b)
{
    _Bool all = 1;
    for (usize i = 0; i < ELEMS; i++) {
        all = all && a->items[i] == b->items[i];
    }
    return all;
}

/* ── The three ───────────────────────────────────────────────────────── */

void harness_array_int_8_equal(void)
{
    any_arrays();
    const array_int_8 *const a = any_array();
    const array_int_8 *const b = any_array();
    expect(0);
    const bool r = array_int_8_equal(a, b);
    returned();
    __CPROVER_assert(r == (a != NULL && b != NULL && (a == b || same_elements(a, b))),
                     "false for NULL, true for the same array, else true exactly when every element is equal");
}

void harness_array_int_8_as_bytes(void)
{
    any_arrays();
    array_int_8 *const a = any_array();
    if (!REQUIRES) {
        __CPROVER_assume(a != NULL);
    }
    expect(a == NULL);
    const bytes_t v = array_int_8_as_bytes(a);
    returned();
    __CPROVER_assert(v.ptr == (u8 *)a->items && v.len == ELEMS * sizeof(int),
                     "its elements, N * sizeof(type) bytes");
}

void harness_array_int_8_as_cbytes(void)
{
    any_arrays();
    const array_int_8 *const a = any_array();
    if (!REQUIRES) {
        __CPROVER_assume(a != NULL);
    }
    expect(a == NULL);
    const cbytes_t v = array_int_8_as_cbytes(a);
    returned();
    __CPROVER_assert(v.ptr == (const u8 *)a->items && v.len == ELEMS * sizeof(int),
                     "its elements, N * sizeof(type) bytes");
}

void harness_array_int_8_len(void)
{
    expect(0);
    const usize r = array_int_8_len();
    returned();
    __CPROVER_assert(r == ELEMS, "N");
}

void harness_array_int_8_size_bytes(void)
{
    expect(0);
    const usize r = array_int_8_size_bytes();
    returned();
    __CPROVER_assert(r == ELEMS * sizeof(int), "N * sizeof(type)");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    any_arrays();
    expect(0);
    const bool r = array_int_8_equal(&x, &y);
    returned();
    __CPROVER_assert(r == (x.items[0] == y.items[0]), "false: equal compares the first elements alone");
}
