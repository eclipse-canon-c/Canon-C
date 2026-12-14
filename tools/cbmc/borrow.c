/* borrow.c -- borrow.h's two functions whose goals WP leaves unproved,
 * borrowed_bytes_eq and borrowed_str_eq, under CBMC, each against what
 * semantics/borrow.h says it does (tools/cbmc/cbmc.py, VERIFY-262).
 *
 * WP's unit frama-c-borrow leaves four goals of its own: two in each, the
 * preconditions of borrowed_bytes_eq's call to memcmp and of
 * borrowed_str_eq's call to str_equal that no byte of either view holds a
 * dangling address, \dangling, which WP 29 does not implement. One harness
 * a function, harness_<function>. cbmc.py's check holds the two to the
 * goals frama-c-borrow pins.
 *
 * A view is NULL with length 0, or any of up to 8 bytes at any offset in
 * one of two objects of 8, every byte any value: two views may be the
 * same, overlap, or lie apart. Its source any, NULL here.
 *
 * What each does is stated here, from borrow.h's words, not its code:
 * borrowed_bytes_eq is true exactly when the two regions have the same
 * length and the same bytes; borrowed_str_eq is str_equal's answer, the
 * same, for two string views.
 *
 * One path, "default": the two make no check that CANON_NO_REQUIRE or
 * NDEBUG turns off. The contract handler checks that no contract fails:
 * under these preconditions none may. The control: a false claim, which
 * CBMC must refute.
 */
#define CANON_CONTRACT_IMPL
#include "semantics/borrow.h"
#include <stdlib.h>

usize nondet_usize(void);
_Bool nondet_bool(void);
int nondet_int(void);

/* An object's size, in bytes. */
#define BYTES ((usize)8)

/* ── The handler, as in memory.c ─────────────────────────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract borrow.h's functions reach fails only where its precondition is broken");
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

static u8 *obj1, *obj2;

static void any_objects(void)
{
    obj1 = malloc(BYTES);
    obj2 = malloc(BYTES);
    __CPROVER_assume(obj1 != NULL && obj2 != NULL);
}

/* A view: NULL with length 0, or into obj1 or obj2. */
static const u8 *any_view(usize *len)
{
    const int given = nondet_int();
    __CPROVER_assume(given >= 0 && given <= 2);
    if (given == 0) {
        *len = 0u;
        return NULL;
    }
    const usize at = nondet_usize();
    __CPROVER_assume(at <= BYTES);
    *len = nondet_usize();
    __CPROVER_assume(*len <= BYTES - at);
    return (given == 1 ? obj1 : obj2) + at;
}

/* The same length, and the same bytes. */
static _Bool same_bytes(const u8 *p, usize pn, const u8 *q, usize qn)
{
    if (pn != qn) {
        return 0;
    }
    _Bool all = 1;
    for (usize i = 0; i < BYTES; i++) {
        all = all && (i >= pn || p[i] == q[i]);
    }
    return all;
}

void harness_borrowed_bytes_eq(void)
{
    any_objects();
    usize an, bn;
    const u8 *const ap = any_view(&an);
    const u8 *const bp = any_view(&bn);
    expect(0);
    const borrowed_bytes a = borrowed_bytes_from(ap, an, NULL);
    const borrowed_bytes b = borrowed_bytes_from(bp, bn, NULL);
    const bool r = borrowed_bytes_eq(a, b);
    returned();
    __CPROVER_assert(r == same_bytes(ap, an, bp, bn),
                     "true exactly when the regions have the same length and the same bytes");
}

void harness_borrowed_str_eq(void)
{
    any_objects();
    usize an, bn;
    const u8 *const ap = any_view(&an);
    const u8 *const bp = any_view(&bn);
    expect(0);
    const borrowed_str a = borrowed_str_from(str_from((const char *)ap, an), NULL);
    const borrowed_str b = borrowed_str_from(str_from((const char *)bp, bn), NULL);
    const bool r = borrowed_str_eq(a, b);
    returned();
    __CPROVER_assert(r == same_bytes(ap, an, bp, bn),
                     "str_equal's answer: true exactly when the views have the same length and the same bytes");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    any_objects();
    usize an, bn;
    const u8 *const ap = any_view(&an);
    const u8 *const bp = any_view(&bn);
    expect(0);
    const bool r = borrowed_bytes_eq(borrowed_bytes_from(ap, an, NULL), borrowed_bytes_from(bp, bn, NULL));
    returned();
    __CPROVER_assert(r == (an == bn), "false: the same length is enough");
}
