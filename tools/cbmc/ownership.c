/* ownership.c -- core/ownership.h's eight functions under CBMC, each
 * against what ownership.h says it does (tools/cbmc/cbmc.py, VERIFY-228).
 *
 * One harness a function, harness_<function>: the five DEFINE_OWNED
 * generates and the three DEFINE_BORROWED generates, here for an element
 * type `elem`, owned_elem_wrap to borrowed_elem_is_valid. A pointer to
 * elements is NULL or any into an object of ELEMS elements, 8, one past
 * its end included; a pointer to a wrapper NULL or a wrapper's, which
 * holds any such pointer; a free function NULL or one of two that record
 * their call.
 *
 * What each computes is stated here, from ownership.h's words, not its
 * code: a wrapper made from a pointer holds it (wrap, from); unwrap
 * returns the held pointer and marks the wrapper consumed, holding NULL,
 * and a second unwrap of it is a contract violation; borrow and get
 * return the held pointer and leave the wrapper as it was; is_valid is
 * true exactly for a wrapper that holds a pointer that is not NULL; drop
 * frees the held pointer, once, with the function given, and NULLs it,
 * and a wrapper that holds NULL, consumed or made from NULL, it leaves
 * alone, a second drop included.
 *
 * The preconditions ownership.h checks, with require_msg: a NULL wrapper
 * given to unwrap, borrow, drop or get; a consumed one, holding NULL, to
 * unwrap; a NULL free function to drop. Each harness gives those inputs
 * too, and the contract handler here checks that a contract fails exactly
 * where one is broken, and ends the path; a call that returns must have
 * broken none.
 *
 * Two paths: "default"; and "no_require" (CANON_NO_REQUIRE), the build
 * contract.h names for a program whose proof shows no contract broken,
 * where require_msg checks nothing and each harness gives only what the
 * contracts ask. The control: a false claim, which CBMC must refute on
 * each path.
 */
#define CANON_CONTRACT_IMPL
#include "core/ownership.h"

#include <stdlib.h>

usize nondet_usize(void);
_Bool nondet_bool(void);
int nondet_int(void);

typedef i32 elem;
DEFINE_OWNED(elem)
DEFINE_BORROWED(elem)

/* An object's size, in elements. */
#define ELEMS ((usize)8)

/* ownership.h checks with require_msg: unless CANON_NO_REQUIRE is defined. */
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
    __CPROVER_assert(broken, "a contract of ownership.h fails only where its precondition is broken");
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

/* ── Pointers and wrappers ───────────────────────────────────────────── */

/* A pointer to elements: NULL, or any into an object of ELEMS elements,
 * one past its end included. */
static elem *any_pointer(void)
{
    elem *obj = malloc(ELEMS * sizeof(elem));
    __CPROVER_assume(obj != NULL);
    const usize at = nondet_usize();
    __CPROVER_assume(at <= ELEMS);
    return nondet_bool() ? NULL : obj + at;
}

/* A wrapper, which holds any pointer to elements. */
static owned_elem *an_owned(void)
{
    owned_elem *w = malloc(sizeof *w);
    __CPROVER_assume(w != NULL);
    w->ptr = any_pointer();
    return w;
}

static borrowed_elem *a_borrowed(void)
{
    borrowed_elem *w = malloc(sizeof *w);
    __CPROVER_assume(w != NULL);
    w->ptr = any_pointer();
    return w;
}

/* ── Free functions that record their call ───────────────────────────── */

static unsigned calls;   /* calls of either */
static int which;        /* the last one called: 1 or 2 */
static elem *freed;      /* its argument */

static void free_one(elem *p) { calls++; which = 1; freed = p; }
static void free_two(elem *p) { calls++; which = 2; freed = p; }

/* ── DEFINE_OWNED's five ─────────────────────────────────────────────── */

void harness_owned_elem_wrap(void)
{
    elem *const p = any_pointer();
    expect(0);
    const owned_elem r = owned_elem_wrap(p);
    returned();
    __CPROVER_assert(r.ptr == p, "the wrapper holds the pointer");
}

void harness_owned_elem_unwrap(void)
{
    owned_elem *const w = an_owned();
    elem *const held = w->ptr;
    owned_elem *const o = nondet_bool() ? NULL : w;
    const _Bool ok = o != NULL && held != NULL;
    if (!REQUIRES) {
        __CPROVER_assume(ok);
    }
    expect(!ok);
    elem *const r = owned_elem_unwrap(o);
    returned();
    __CPROVER_assert(r == held, "the held pointer");
    __CPROVER_assert(w->ptr == NULL, "the wrapper consumed: it holds NULL");
    if (REQUIRES) {
        /* "Calling it twice on the same wrapper is a contract violation." */
        expect(1);
        (void)owned_elem_unwrap(o);
        returned();
    }
}

void harness_owned_elem_borrow(void)
{
    owned_elem *const w = an_owned();
    elem *const held = w->ptr;
    const owned_elem *const o = nondet_bool() ? NULL : w;
    if (!REQUIRES) {
        __CPROVER_assume(o != NULL);
    }
    expect(o == NULL);
    elem *const r = owned_elem_borrow(o);
    returned();
    __CPROVER_assert(r == held, "the held pointer");
    __CPROVER_assert(w->ptr == held, "the wrapper as it was: not consumed");
}

void harness_owned_elem_is_valid(void)
{
    owned_elem *const w = an_owned();
    elem *const held = w->ptr;
    const owned_elem *const o = nondet_bool() ? NULL : w;
    expect(0);
    const _Bool r = owned_elem_is_valid(o);
    returned();
    __CPROVER_assert(r == (o != NULL && held != NULL),
                     "true exactly for a wrapper that holds a pointer");
    __CPROVER_assert(w->ptr == held, "the wrapper as it was");
}

void harness_owned_elem_drop(void)
{
    owned_elem *const w = an_owned();
    elem *const held = w->ptr;
    owned_elem *const o = nondet_bool() ? NULL : w;
    const int given = nondet_int();
    __CPROVER_assume(given >= 0 && given <= 2);
    /* An if, not a conditional: CPAchecker's C front end cannot type
     * given == 1 ? free_one : given == 2 ? free_two : NULL (VERIFY-243). */
    void (*free_fn)(elem *) = NULL;
    if (given == 1) {
        free_fn = free_one;
    } else if (given == 2) {
        free_fn = free_two;
    }
    const _Bool ok = o != NULL && free_fn != NULL;
    if (!REQUIRES) {
        __CPROVER_assume(ok);
    }
    calls = 0u;
    expect(!ok);
    owned_elem_drop(o, free_fn);
    returned();
    if (held != NULL) {
        __CPROVER_assert(calls == 1u && which == given && freed == held,
                         "the held pointer freed, once, by the function given");
    } else {
        __CPROVER_assert(calls == 0u, "a wrapper that holds NULL: nothing freed");
    }
    __CPROVER_assert(w->ptr == NULL, "the wrapper NULLed");
    owned_elem_drop(o, free_fn);
    returned();
    __CPROVER_assert(calls == (held != NULL ? 1u : 0u), "a second drop frees nothing");
}

/* ── DEFINE_BORROWED's three ─────────────────────────────────────────── */

void harness_borrowed_elem_from(void)
{
    const elem *const p = any_pointer();
    expect(0);
    const borrowed_elem r = borrowed_elem_from(p);
    returned();
    __CPROVER_assert(r.ptr == p, "the wrapper holds the pointer");
}

void harness_borrowed_elem_get(void)
{
    borrowed_elem *const w = a_borrowed();
    const elem *const held = w->ptr;
    const borrowed_elem *const b = nondet_bool() ? NULL : w;
    if (!REQUIRES) {
        __CPROVER_assume(b != NULL);
    }
    expect(b == NULL);
    const elem *const r = borrowed_elem_get(b);
    returned();
    __CPROVER_assert(r == held, "the held pointer");
    __CPROVER_assert(w->ptr == held, "the wrapper as it was");
}

void harness_borrowed_elem_is_valid(void)
{
    borrowed_elem *const w = a_borrowed();
    const elem *const held = w->ptr;
    const borrowed_elem *const b = nondet_bool() ? NULL : w;
    expect(0);
    const _Bool r = borrowed_elem_is_valid(b);
    returned();
    __CPROVER_assert(r == (b != NULL && held != NULL),
                     "true exactly for a wrapper that holds a pointer");
    __CPROVER_assert(w->ptr == held, "the wrapper as it was");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    owned_elem *const w = an_owned();
    elem *const held = w->ptr;
    __CPROVER_assume(held != NULL);
    expect(0);
    (void)owned_elem_unwrap(w);
    returned();
    __CPROVER_assert(w->ptr == held, "false: unwrap leaves the wrapper holding its pointer");
}
