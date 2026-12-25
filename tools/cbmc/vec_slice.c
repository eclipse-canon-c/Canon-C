/* vec_slice.c -- vec.h's byte view, whose goal WP leaves unproved, under
 * CBMC, against what data/vec/vec.h says it does (tools/cbmc/cbmc.py,
 * VERIFY-369).
 *
 * WP's unit cc-vec_slice proves DEFINE_VEC_SLICE's three views at int, and
 * leaves one goal of its own: in vec_int_as_bytes, the precondition of its
 * call to bytes_from, that the elements' bytes are readable, which hands
 * the elements to a byte view that WP's model does not carry across. One
 * harness, harness_vec_int_as_bytes. cbmc.py's check holds it to the goal
 * cc-vec_slice pins.
 *
 * A vector is NULL, or as its invariant allows: its buffer NULL with
 * capacity 0, or capacity elements, up to 8, at any offset in an object of
 * 8 ints, its length at most its capacity.
 *
 * What it does, from vec.h's words: the bytes [items, items + len), len *
 * sizeof(type) of them; empty for NULL and for a vector without a buffer.
 * Each byte of the view is read, and is the element's.
 *
 * One path, "default": the contract handler checks that no contract fails.
 * The control: a false claim, which CBMC must refute.
 */
#define CANON_CONTRACT_IMPL
#include "semantics/option/option.h"
#include "core/slice.h"
#include "data/vec/vec.h"

#include <stdlib.h>
#include <string.h>

usize nondet_usize(void);
_Bool nondet_bool(void);

CANON_OPTION(int)
DEFINE_VEC(static inline, int)
DEFINE_SLICE(int)
DEFINE_VEC_SLICE(int)

#define ELEMS     ((usize)8)
#define OBJ_BYTES ((usize)32)
typedef char obj_bytes_hold_elems[(ELEMS * sizeof(int) == OBJ_BYTES) ? 1 : -1];

/* ── The handler, as in memory.c ─────────────────────────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract the view reaches fails only where its precondition is broken");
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

/* ── The view ────────────────────────────────────────────────────────── */

static vec_int the_vec;

static void any_vec(void)
{
    int *const obj = malloc(OBJ_BYTES);
    __CPROVER_assume(obj != NULL);
    const usize cap = nondet_usize(), len = nondet_usize(), at = nondet_usize();
    __CPROVER_assume(cap <= ELEMS && at <= ELEMS - cap && len <= cap);
    the_vec.items = cap == 0u ? NULL : obj + at;
    the_vec.len = len;
    the_vec.capacity = cap;
}

void harness_vec_int_as_bytes(void)
{
    any_vec();
    const _Bool null = nondet_bool();
    const vec_int was = the_vec;
    expect(0);
    const bytes_t v = vec_int_as_bytes(null ? NULL : &the_vec);
    returned();
    if (null || was.items == NULL) {
        __CPROVER_assert(v.ptr == NULL && v.len == 0u, "NULL, or no buffer: the empty view");
    } else {
        __CPROVER_assert(v.ptr == (u8 *)was.items && v.len == was.len * sizeof(int),
                         "the elements, len * sizeof(type) bytes");
        const usize k = nondet_usize();
        if (k < v.len) {
            unsigned char bytes[sizeof(int)];
            memcpy(bytes, &was.items[k / sizeof(int)], sizeof(int));
            __CPROVER_assert(v.ptr[k] == bytes[k % sizeof(int)], "each byte its element's");
        }
    }
    __CPROVER_assert(the_vec.items == was.items && the_vec.len == was.len
                     && the_vec.capacity == was.capacity, "the vector as it was");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    any_vec();
    expect(0);
    const bytes_t v = vec_int_as_bytes(&the_vec);
    returned();
    __CPROVER_assert(v.len == the_vec.capacity * sizeof(int), "false: the view covers the capacity");
}
