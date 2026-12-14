/* option.c -- Option's six combinators, those whose goals WP leaves
 * unproved, under CBMC, each against what option_defn.h says it does
 * (tools/cbmc/cbmc.py, VERIFY-260).
 *
 * WP's unit frama-c-option instantiates Option at int and leaves one goal
 * in each of six functions, the run-time check at its call through the
 * caller's pointer, \valid_function, which WP 29 does not implement:
 * option_int_map, option_int_and_then, option_int_or_else,
 * option_int_filter, option_int_combine_with and option_int_eq. One
 * harness a function, harness_<function>, at int as there, CANON_OPTION(int).
 * cbmc.py's check holds the six to the goals frama-c-option pins.
 *
 * An Option is any: Some or None, its value any. A callback is NULL or one
 * of two functions of its type, each recording that it was called, which
 * of the two, and with what, and returning a value the harness chose, any.
 * Where the contract says the combinator calls it, its precondition
 * (C ==> \valid_function(f)), it is one of the two; elsewhere it may be
 * NULL. CBMC checks each call through a pointer against the functions it
 * may point to: a call through NULL fails.
 *
 * What each does is stated here, from option_defn.h's words, not its code:
 * map gives Some(f(value)) for Some and None for None; and_then f(value)
 * for Some and None for None; or_else the Option for Some and fallback()
 * for None; filter the Option for Some whose value pred accepts, None
 * otherwise; combine_with Some(combine(v1, v2)) when both are Some, None
 * otherwise; eq true for two Nones, false for a Some and a None, and
 * eq(v1, v2) for two Somes. Each calls its callback there, once, through
 * the pointer given, with the values as they are, and nowhere else.
 *
 * One path, "default": the six make no check that CANON_NO_REQUIRE or
 * NDEBUG turns off. The contract handler checks that no contract fails:
 * under these preconditions none may. The control: a false claim, which
 * CBMC must refute.
 */
#define CANON_CONTRACT_IMPL
#include "semantics/option/option.h"

int nondet_int(void);
_Bool nondet_bool(void);

CANON_OPTION(int)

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

/* ── Options ─────────────────────────────────────────────────────────── */

static option_int any_option(void)
{
    option_int o;
    o.has_value = nondet_bool();
    o.value = nondet_int();
    return o;
}

/* The same Option: its tag, and its value where it has one. */
static _Bool same(option_int a, option_int b)
{
    return a.has_value == b.has_value && (!a.has_value || a.value == b.value);
}

/* ── Callbacks that record their call ────────────────────────────────── */

static unsigned calls;   /* calls of any callback */
static int which;        /* the last one called: 1 or 2 */
static int arg1, arg2;   /* its arguments */
static int ret_int;      /* what an int callback returns */
static _Bool ret_bool;   /* what a bool callback returns */
static option_int ret_opt;   /* what an Option callback returns */

static void called(int k, int a, int b)
{
    calls++;
    which = k;
    arg1 = a;
    arg2 = b;
}

static int map_one(int x) { called(1, x, 0); return ret_int; }
static int map_two(int x) { called(2, x, 0); return ret_int; }
static option_int then_one(int x) { called(1, x, 0); return ret_opt; }
static option_int then_two(int x) { called(2, x, 0); return ret_opt; }
static option_int fallback_one(void) { called(1, 0, 0); return ret_opt; }
static option_int fallback_two(void) { called(2, 0, 0); return ret_opt; }
static _Bool pred_one(int x) { called(1, x, 0); return ret_bool; }
static _Bool pred_two(int x) { called(2, x, 0); return ret_bool; }
static int combine_one(int a, int b) { called(1, a, b); return ret_int; }
static int combine_two(int a, int b) { called(2, a, b); return ret_int; }
static _Bool eq_one(int a, int b) { called(1, a, b); return ret_bool; }
static _Bool eq_two(int a, int b) { called(2, a, b); return ret_bool; }

/* Which callback the call is given: 0 for NULL, 1 or 2; not 0 where the
 * combinator must call it. The returns are any, chosen before the call. */
static int any_given(_Bool called_there)
{
    const int given = nondet_int();
    __CPROVER_assume(given >= (called_there ? 1 : 0) && given <= 2);
    calls = 0u;
    which = 0;
    ret_int = nondet_int();
    ret_bool = nondet_bool();
    ret_opt = any_option();
    return given;
}

/* Called once, by the one given, with these arguments; or not at all. */
static _Bool once(_Bool there, int given, int a, int b)
{
    return there ? (calls == 1u && which == given && arg1 == a && arg2 == b) : calls == 0u;
}

/* ── The six ─────────────────────────────────────────────────────────── */

void harness_option_int_map(void)
{
    const option_int o = any_option();
    const int given = any_given(o.has_value);
    int (*f)(int) = NULL;
    if (given == 1) {
        f = map_one;
    } else if (given == 2) {
        f = map_two;
    }
    expect(0);
    const option_int r = option_int_map(o, f);
    returned();
    __CPROVER_assert(r.has_value == o.has_value, "Some for Some, None for None");
    __CPROVER_assert(!r.has_value || r.value == ret_int, "for Some, f's value");
    __CPROVER_assert(once(o.has_value, given, o.value, 0),
                     "f called for Some, once, through the pointer given, with the value; for None, never");
}

void harness_option_int_and_then(void)
{
    const option_int o = any_option();
    const int given = any_given(o.has_value);
    option_int (*f)(int) = NULL;
    if (given == 1) {
        f = then_one;
    } else if (given == 2) {
        f = then_two;
    }
    expect(0);
    const option_int r = option_int_and_then(o, f);
    returned();
    __CPROVER_assert(o.has_value ? same(r, ret_opt) : !r.has_value, "for Some, f's Option; None for None");
    __CPROVER_assert(once(o.has_value, given, o.value, 0),
                     "f called for Some, once, through the pointer given, with the value; for None, never");
}

void harness_option_int_or_else(void)
{
    const option_int o = any_option();
    const int given = any_given(!o.has_value);
    option_int (*fallback)(void) = NULL;
    if (given == 1) {
        fallback = fallback_one;
    } else if (given == 2) {
        fallback = fallback_two;
    }
    expect(0);
    const option_int r = option_int_or_else(o, fallback);
    returned();
    __CPROVER_assert(same(r, o.has_value ? o : ret_opt), "the Option for Some, fallback's for None");
    __CPROVER_assert(once(!o.has_value, given, 0, 0),
                     "fallback called for None, once, through the pointer given; for Some, never");
}

void harness_option_int_filter(void)
{
    const option_int o = any_option();
    const int given = any_given(o.has_value);
    _Bool (*pred)(int) = NULL;
    if (given == 1) {
        pred = pred_one;
    } else if (given == 2) {
        pred = pred_two;
    }
    expect(0);
    const option_int r = option_int_filter(o, pred);
    returned();
    __CPROVER_assert(o.has_value && ret_bool ? same(r, o) : !r.has_value,
                     "the Option for Some whose value pred accepts, None otherwise");
    __CPROVER_assert(once(o.has_value, given, o.value, 0),
                     "pred called for Some, once, through the pointer given, with the value; for None, never");
}

void harness_option_int_combine_with(void)
{
    const option_int o1 = any_option(), o2 = any_option();
    const _Bool both = o1.has_value && o2.has_value;
    const int given = any_given(both);
    int (*combine)(int, int) = NULL;
    if (given == 1) {
        combine = combine_one;
    } else if (given == 2) {
        combine = combine_two;
    }
    expect(0);
    const option_int r = option_int_combine_with(o1, o2, combine);
    returned();
    __CPROVER_assert(r.has_value == both, "Some when both are Some, None otherwise");
    __CPROVER_assert(!r.has_value || r.value == ret_int, "when both are Some, combine's value");
    __CPROVER_assert(once(both, given, o1.value, o2.value),
                     "combine called when both are Some, once, through the pointer given, with the two values; otherwise never");
}

void harness_option_int_eq(void)
{
    const option_int o1 = any_option(), o2 = any_option();
    const _Bool both = o1.has_value && o2.has_value;
    const int given = any_given(both);
    _Bool (*eq)(int, int) = NULL;
    if (given == 1) {
        eq = eq_one;
    } else if (given == 2) {
        eq = eq_two;
    }
    expect(0);
    const _Bool r = option_int_eq(o1, o2, eq);
    returned();
    __CPROVER_assert(r == (both ? ret_bool : !o1.has_value && !o2.has_value),
                     "true for two Nones, false for a Some and a None, eq's answer for two Somes");
    __CPROVER_assert(once(both, given, o1.value, o2.value),
                     "eq called for two Somes, once, through the pointer given, with the two values; otherwise never");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    const option_int o = any_option();
    const int given = any_given(o.has_value);
    int (*f)(int) = NULL;
    if (given == 1) {
        f = map_one;
    } else if (given == 2) {
        f = map_two;
    }
    expect(0);
    const option_int r = option_int_map(o, f);
    returned();
    __CPROVER_assert(!r.has_value || r.value == o.value, "false: map leaves the value as it was");
}
