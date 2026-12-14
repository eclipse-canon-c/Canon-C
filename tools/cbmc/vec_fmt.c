/* vec_fmt.c -- vec_fmt.h's function whose goals WP leaves unproved,
 * vec_int_to_stringbuf_cb, under CBMC, against what data/vec/vec_fmt.h
 * says it does (tools/cbmc/cbmc.py, VERIFY-262).
 *
 * WP's unit frama-c-vec-fmt instantiates the vector's formatting at int
 * and leaves four goals of its own, all in vec_int_to_stringbuf_cb: the
 * run-time check at its call through the caller's callback,
 * \valid_function, which WP 29 does not implement, that of its read of an
 * element, and its loop's invariant and variant. One harness,
 * harness_vec_int_to_stringbuf_cb, at int as there: DEFINE_VEC and
 * DEFINE_VEC_FMT at int. cbmc.py's check holds it to the goals
 * frama-c-vec-fmt pins.
 *
 * A vector is NULL, or any its invariant allows of up to 8 elements: its
 * buffer NULL with capacity 0, or capacity elements at any offset in an
 * object of 8, its length at most its capacity, every element any value.
 * A StringBuf is NULL or one over a buffer of its own. A callback is NULL
 * or one of two that record each call, which of the two, its StringBuf
 * and its element, and return, call by call, a value the harness chose,
 * any.
 *
 * What it does is stated here, from vec_fmt.h's words, not its code:
 * false if the vector, the StringBuf or the callback is NULL, and true
 * for an empty vector, no call made; otherwise each element present at
 * the call passed to the callback with the StringBuf, in order, once,
 * through the pointer given, until the first call that returns false,
 * after which no element is passed; true exactly when every call returned
 * true.
 *
 * One path, "default": it makes no check that CANON_NO_REQUIRE or NDEBUG
 * turns off. The contract handler checks that no contract fails: under
 * these preconditions none may. The objects are allocated by their size
 * in bytes, and the vector is a static object, as in vec.c. The control:
 * a false claim, which CBMC must refute.
 */
#define CANON_CONTRACT_IMPL
#include "semantics/option/option.h"
#include "data/vec/vec.h"
#include "data/vec/vec_fmt.h"
#include <stdlib.h>

CANON_OPTION(int)
DEFINE_VEC(static inline, int)
DEFINE_VEC_FMT(static inline, int)

usize nondet_usize(void);
_Bool nondet_bool(void);
int nondet_int(void);

#define ELEMS ((usize)8)
#define OBJ_BYTES ((usize)32)
typedef char obj_bytes_hold_elems[(ELEMS * sizeof(int) == OBJ_BYTES) ? 1 : -1];

/* ── The handler, as in memory.c ─────────────────────────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract vec_fmt.h's function reaches fails only where its precondition is broken");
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

/* ── Callbacks that record their calls ───────────────────────────────── */

static unsigned calls;            /* calls of either */
static int which;                 /* the one called: 1 or 2 */
static _Bool both;                /* every call through the same one */
static StringBuf *given_sb;       /* the StringBuf the call was given */
static _Bool same_sb;             /* every call given it */
static int seen[ELEMS];           /* the elements passed, call by call */
static _Bool rets[ELEMS];         /* what each call returns */

static _Bool called(int k, StringBuf *sb, int x)
{
    __CPROVER_assert(calls < ELEMS, "no more calls than elements");
    both = both && (which == 0 || which == k);
    which = k;
    same_sb = same_sb && sb == given_sb;
    seen[calls] = x;
    return rets[calls++];
}

static bool cb_one(StringBuf *sb, int x) { return called(1, sb, x); }
static bool cb_two(StringBuf *sb, int x) { return called(2, sb, x); }

void harness_vec_int_to_stringbuf_cb(void)
{
    /* The vector: NULL, or any its invariant allows. */
    static vec_int the_vec;
    int *const obj = malloc(OBJ_BYTES);
    __CPROVER_assume(obj != NULL);
    const usize cap = nondet_usize(), at = nondet_usize(), len = nondet_usize();
    __CPROVER_assume(cap <= ELEMS && at <= ELEMS - cap && len <= cap);
    the_vec.items = cap == 0u ? NULL : obj + at;
    the_vec.capacity = cap;
    the_vec.len = len;
    const vec_int *const v = nondet_bool() ? NULL : &the_vec;

    /* The StringBuf: NULL, or one over a buffer of its own. */
    static StringBuf the_sb;
    static char out[16];
    stringbuf_init_buffer(&the_sb, out, sizeof(out));
    StringBuf *const sb = nondet_bool() ? NULL : &the_sb;

    /* The callback: NULL, cb_one or cb_two. */
    const int given = nondet_int();
    __CPROVER_assume(given >= 0 && given <= 2);
    bool (*cb)(StringBuf *, int) = NULL;
    if (given == 1) {
        cb = cb_one;
    } else if (given == 2) {
        cb = cb_two;
    }
    calls = 0u;
    which = 0;
    both = 1;
    given_sb = sb;
    same_sb = 1;
    for (usize i = 0; i < ELEMS; i++) {
        rets[i] = nondet_bool();
    }
    int was[ELEMS];
    for (usize i = 0; i < len; i++) {
        was[i] = the_vec.items[i];
    }

    expect(0);
    const bool r = vec_int_to_stringbuf_cb(v, sb, cb);
    returned();

    if (v == NULL || sb == NULL || cb == NULL) {
        __CPROVER_assert(!r && calls == 0u, "false for NULL, no call made");
        return;
    }
    /* Where the calls stop: at the first that returns false, or past the last element. */
    usize stop = len;
    for (usize i = 0; i < len; i++) {
        if (stop == len && !rets[i]) {
            stop = i;
        }
    }
    __CPROVER_assert(calls == (stop < len ? stop + 1u : len),
                     "a call for each element in order, up to the first that returns false, and no later one");
    __CPROVER_assert(r == (stop == len), "true exactly when every call returned true, an empty vector's none");
    const usize k = nondet_usize();
    __CPROVER_assume(k < calls);
    __CPROVER_assert(seen[k] == was[k], "each call passed its element, in order");
    __CPROVER_assert(calls == 0u || (both && which == given && same_sb),
                     "each through the pointer given, with the StringBuf");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    static vec_int the_vec;
    int *const obj = malloc(OBJ_BYTES);
    __CPROVER_assume(obj != NULL);
    const usize len = nondet_usize();
    __CPROVER_assume(len >= 1u && len <= ELEMS);
    the_vec.items = obj;
    the_vec.capacity = ELEMS;
    the_vec.len = len;
    static StringBuf the_sb;
    static char out[16];
    stringbuf_init_buffer(&the_sb, out, sizeof(out));
    calls = 0u;
    which = 0;
    both = 1;
    given_sb = &the_sb;
    same_sb = 1;
    for (usize i = 0; i < ELEMS; i++) {
        rets[i] = nondet_bool();
    }
    expect(0);
    (void)vec_int_to_stringbuf_cb(&the_vec, &the_sb, cb_one);
    returned();
    __CPROVER_assert(calls == len, "false: every element is passed, whatever the callback returns");
}
