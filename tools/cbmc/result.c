/* result.c -- Result's five combinators, those whose goals WP leaves
 * unproved, under CBMC, each against what result_defn.h says it does
 * (tools/cbmc/cbmc.py, VERIFY-260).
 *
 * WP's unit frama-c-result instantiates Result at (int, VErr) and leaves
 * six goals in five functions, each the run-time check at a call through
 * the caller's pointer, \valid_function, which WP 29 does not implement:
 * result_int_VErr_map, result_int_VErr_map_err, result_int_VErr_and_then,
 * result_int_VErr_or_else, and result_int_VErr_eq, with two pointers. One
 * harness a function, harness_<function>, at (int, VErr) as there, VErr
 * the enum vmacros/vdrivers/result_verify.h defines, and CANON_RESULT(int,
 * VErr). cbmc.py's check holds the five to the goals frama-c-result pins.
 *
 * A Result is any: Ok with any value or Err with any error. A callback is
 * NULL or one of two functions of its type, each recording that it was
 * called, which of the two, and with what, and returning a value the
 * harness chose, any. Where the contract says the combinator calls it, its
 * precondition (C ==> \valid_function(f)), it is one of the two; elsewhere
 * it may be NULL. CBMC checks each call through a pointer against the
 * functions it may point to: a call through NULL fails.
 *
 * What each does is stated here, from result_defn.h's words, not its code:
 * map gives Ok(f(value)) for Ok and the Err unchanged; map_err Err(f(error))
 * for Err and the Ok unchanged; and_then f(value) for Ok and the Err
 * unchanged; or_else f(error) for Err and the Ok unchanged; eq false for an
 * Ok and an Err, eq_ok(v1, v2) for two Oks and eq_err(e1, e2) for two
 * Errs. Each calls its callback there, once, through the pointer given,
 * with the values as they are, and nowhere else; eq calls the other never.
 *
 * One path, "default": the five make no check that CANON_NO_REQUIRE or
 * NDEBUG turns off. The contract handler checks that no contract fails:
 * under these preconditions none may. The control: a false claim, which
 * CBMC must refute.
 */
#define CANON_CONTRACT_IMPL
#include "semantics/result/result.h"

int nondet_int(void);
_Bool nondet_bool(void);

/* The error type of frama-c-result's instance (vmacros/vdrivers/result_verify.h). */
typedef enum { VERR_A = 0, VERR_B = 1, VERR_C = 2 } VErr;
VErr nondet_verr(void);

CANON_RESULT(int, VErr)

/* ── The handler, as in memory.c ─────────────────────────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract the combinators reach fails only where its precondition is broken");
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

/* ── Results ─────────────────────────────────────────────────────────── */

static result_int_VErr any_result(void)
{
    result_int_VErr r;
    r.is_ok = nondet_bool();
    if (r.is_ok) {
        r.val.ok = nondet_int();
    } else {
        r.val.err = nondet_verr();
    }
    return r;
}

/* The same Result: its tag, and its value or its error. */
static _Bool same(result_int_VErr a, result_int_VErr b)
{
    return a.is_ok == b.is_ok && (a.is_ok ? a.val.ok == b.val.ok : a.val.err == b.val.err);
}

/* ── Callbacks that record their call ────────────────────────────────── */

static unsigned calls;      /* calls of any callback */
static int which;           /* the last one called: 1 or 2, eq_ok's; 3 or 4, eq_err's */
static int arg1, arg2;      /* its values */
static VErr err1, err2;     /* its errors */
static int ret_int;         /* what an int callback returns */
static VErr ret_err;        /* what an error callback returns */
static _Bool ret_bool;      /* what a bool callback returns */
static result_int_VErr ret_res;   /* what a Result callback returns */

static void called(int k, int a, int b, VErr e1, VErr e2)
{
    calls++;
    which = k;
    arg1 = a;
    arg2 = b;
    err1 = e1;
    err2 = e2;
}

static int map_one(int x) { called(1, x, 0, VERR_A, VERR_A); return ret_int; }
static int map_two(int x) { called(2, x, 0, VERR_A, VERR_A); return ret_int; }
static VErr map_err_one(VErr e) { called(1, 0, 0, e, VERR_A); return ret_err; }
static VErr map_err_two(VErr e) { called(2, 0, 0, e, VERR_A); return ret_err; }
static result_int_VErr then_one(int x) { called(1, x, 0, VERR_A, VERR_A); return ret_res; }
static result_int_VErr then_two(int x) { called(2, x, 0, VERR_A, VERR_A); return ret_res; }
static result_int_VErr else_one(VErr e) { called(1, 0, 0, e, VERR_A); return ret_res; }
static result_int_VErr else_two(VErr e) { called(2, 0, 0, e, VERR_A); return ret_res; }
static _Bool eq_ok_one(int a, int b) { called(1, a, b, VERR_A, VERR_A); return ret_bool; }
static _Bool eq_ok_two(int a, int b) { called(2, a, b, VERR_A, VERR_A); return ret_bool; }
static _Bool eq_err_one(VErr a, VErr b) { called(3, 0, 0, a, b); return ret_bool; }
static _Bool eq_err_two(VErr a, VErr b) { called(4, 0, 0, a, b); return ret_bool; }

/* Which callback the call is given: 0 for NULL, 1 or 2; not 0 where the
 * combinator must call it. The returns are any, chosen before the call. */
static int any_given(_Bool called_there)
{
    const int given = nondet_int();
    __CPROVER_assume(given >= (called_there ? 1 : 0) && given <= 2);
    calls = 0u;
    which = 0;
    ret_int = nondet_int();
    ret_err = nondet_verr();
    ret_bool = nondet_bool();
    ret_res = any_result();
    return given;
}

/* ── The five ────────────────────────────────────────────────────────── */

void harness_result_int_VErr_map(void)
{
    const result_int_VErr r = any_result();
    const int given = any_given(r.is_ok);
    int (*f)(int) = NULL;
    if (given == 1) {
        f = map_one;
    } else if (given == 2) {
        f = map_two;
    }
    expect(0);
    const result_int_VErr out = result_int_VErr_map(r, f);
    returned();
    __CPROVER_assert(r.is_ok ? out.is_ok && out.val.ok == ret_int : same(out, r),
                     "Ok of f's value for Ok, the Err unchanged");
    __CPROVER_assert(r.is_ok ? calls == 1u && which == given && arg1 == r.val.ok : calls == 0u,
                     "f called for Ok, once, through the pointer given, with the value; for Err, never");
}

void harness_result_int_VErr_map_err(void)
{
    const result_int_VErr r = any_result();
    const int given = any_given(!r.is_ok);
    VErr (*f)(VErr) = NULL;
    if (given == 1) {
        f = map_err_one;
    } else if (given == 2) {
        f = map_err_two;
    }
    expect(0);
    const result_int_VErr out = result_int_VErr_map_err(r, f);
    returned();
    __CPROVER_assert(!r.is_ok ? !out.is_ok && out.val.err == ret_err : same(out, r),
                     "Err of f's error for Err, the Ok unchanged");
    __CPROVER_assert(!r.is_ok ? calls == 1u && which == given && err1 == r.val.err : calls == 0u,
                     "f called for Err, once, through the pointer given, with the error; for Ok, never");
}

void harness_result_int_VErr_and_then(void)
{
    const result_int_VErr r = any_result();
    const int given = any_given(r.is_ok);
    result_int_VErr (*f)(int) = NULL;
    if (given == 1) {
        f = then_one;
    } else if (given == 2) {
        f = then_two;
    }
    expect(0);
    const result_int_VErr out = result_int_VErr_and_then(r, f);
    returned();
    __CPROVER_assert(same(out, r.is_ok ? ret_res : r), "f's Result for Ok, the Err unchanged");
    __CPROVER_assert(r.is_ok ? calls == 1u && which == given && arg1 == r.val.ok : calls == 0u,
                     "f called for Ok, once, through the pointer given, with the value; for Err, never");
}

void harness_result_int_VErr_or_else(void)
{
    const result_int_VErr r = any_result();
    const int given = any_given(!r.is_ok);
    result_int_VErr (*f)(VErr) = NULL;
    if (given == 1) {
        f = else_one;
    } else if (given == 2) {
        f = else_two;
    }
    expect(0);
    const result_int_VErr out = result_int_VErr_or_else(r, f);
    returned();
    __CPROVER_assert(same(out, !r.is_ok ? ret_res : r), "f's Result for Err, the Ok unchanged");
    __CPROVER_assert(!r.is_ok ? calls == 1u && which == given && err1 == r.val.err : calls == 0u,
                     "f called for Err, once, through the pointer given, with the error; for Ok, never");
}

void harness_result_int_VErr_eq(void)
{
    const result_int_VErr r1 = any_result(), r2 = any_result();
    const _Bool oks = r1.is_ok && r2.is_ok, errs = !r1.is_ok && !r2.is_ok;
    const int given_ok = any_given(oks);
    const int given_err = nondet_int();
    __CPROVER_assume(given_err >= (errs ? 1 : 0) && given_err <= 2);
    _Bool (*eq_ok)(int, int) = NULL;
    if (given_ok == 1) {
        eq_ok = eq_ok_one;
    } else if (given_ok == 2) {
        eq_ok = eq_ok_two;
    }
    _Bool (*eq_err)(VErr, VErr) = NULL;
    if (given_err == 1) {
        eq_err = eq_err_one;
    } else if (given_err == 2) {
        eq_err = eq_err_two;
    }
    expect(0);
    const _Bool out = result_int_VErr_eq(r1, r2, eq_ok, eq_err);
    returned();
    __CPROVER_assert(out == ((oks || errs) && ret_bool),
                     "false for an Ok and an Err, eq_ok's answer for two Oks, eq_err's for two Errs");
    __CPROVER_assert(oks ? calls == 1u && which == given_ok && arg1 == r1.val.ok && arg2 == r2.val.ok
                     : errs ? calls == 1u && which == given_err + 2 && err1 == r1.val.err && err2 == r2.val.err
                     : calls == 0u,
                     "eq_ok called for two Oks, eq_err for two Errs, once, through the pointer given, with the two; for an Ok and an Err, neither");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    const result_int_VErr r = any_result();
    const int given = any_given(r.is_ok);
    int (*f)(int) = NULL;
    if (given == 1) {
        f = map_one;
    } else if (given == 2) {
        f = map_two;
    }
    expect(0);
    const result_int_VErr out = result_int_VErr_map(r, f);
    returned();
    __CPROVER_assert(!out.is_ok || out.val.ok == r.val.ok, "false: map leaves the value as it was");
}
