/* vec.c -- the vector's six functions whose goals WP leaves unproved,
 * under CBMC, each against what vec_impl.h says it does
 * (tools/cbmc/cbmc.py, VERIFY-259).
 *
 * WP's unit frama-c-vec instantiates the vector at int and leaves goals of
 * six of its functions unproved, each named in its pins: vec_int_fill,
 * vec_int_insert, vec_int_remove, vec_int_append_array, vec_int_alloc and
 * vec_int_free. One harness a function, harness_<function>, at int as
 * there, DEFINE_VEC(static inline, int) as vec.h's quick start writes it.
 * cbmc.py's check holds the six to the goals frama-c-vec pins: a function
 * of the instance whose goal it pins must have its harness here, and a
 * harness its function's pinned goal.
 *
 * A vector is NULL, or as its invariant allows: its buffer NULL with
 * capacity 0, or capacity elements, up to ELEMS, 8, at any offset in an
 * object of ELEMS ints, its length at most its capacity, its elements and
 * the object's others CBMC's nondeterministic ones; the vector its own
 * object, not in its buffer. An element of the object is checked at any
 * index, a nondeterministic one, against the elements before the call:
 * inside the range the function writes and outside it.
 *
 * What each does is stated here, from vec_impl.h's words, not its code:
 * fill appends the value up to the room left, count times or fewer, and
 * does nothing for NULL; insert puts the item at i and shifts the elements
 * from i to the length one further, with ERR_INVALID_ARG for NULL, then
 * ERR_OUT_OF_RANGE past the length, then ERR_CAPACITY_EXCEEDED for a full
 * vector; remove gives the element at i in *out and shifts those after it
 * one back, with ERR_INVALID_ARG for NULL, then ERR_EMPTY, then
 * ERR_OUT_OF_RANGE; append_array copies count elements from src past the
 * length, with ERR_INVALID_ARG for NULL, then ERR_OVERFLOW where the length
 * and count overflow, then ERR_CAPACITY_EXCEEDED past the capacity; an
 * error changes nothing. alloc gives an empty vector of capacity elements,
 * its buffer its own heap object at offset 0, or for 0, a capacity above
 * CANON_VEC_MAX_CAPACITY / sizeof(int) or malloc failing, the empty vector,
 * nothing left allocated; free frees what alloc gave and leaves the vector
 * empty, NULL and 0.
 * Every other element, and the buffer and capacity, as they were.
 *
 * The preconditions are vec_impl.h's: out and src in objects of their own;
 * free's vector one alloc gave, with any length its capacity allows. No
 * function here checks one with require_msg; memory.h's mem_copy, which
 * append_array calls, checks that its two ranges do not overlap. The
 * contract handler here checks that no contract fails: under these
 * preconditions none may.
 *
 * Two ways the harnesses give CBMC 5.95.1 what it decides correctly, each
 * measured (VERIFY-259): an object here is allocated by its size in
 * bytes, which CBMC types as bytes, where one allocated as ELEMS *
 * sizeof(int), typed as ints, it misjudges after a memmove or memcpy of a
 * size it keeps symbolic, the elements written left as they were; and the
 * vector is a static object, given to a call, or NULL in its place, in
 * calls of their own, where CBMC found remove's shift false with the
 * vector's address malloc's, or NULL on another path.
 *
 * Two paths: "default"; and "no_require" (CANON_NO_REQUIRE), the build the
 * proofs make, where require_msg checks nothing. malloc fails as it may
 * (--malloc-may-fail --malloc-fail-null, cbmc.py's flags for this unit).
 * The control: a false claim, which CBMC must refute on each path.
 */
#define CANON_CONTRACT_IMPL
#include "semantics/option/option.h"
#include "data/vec/vec.h"

#include <stdlib.h>

usize nondet_usize(void);
int nondet_int(void);
_Bool nondet_bool(void);

/* Option must be instantiated before DEFINE_VEC (vec.h). */
CANON_OPTION(int)
DEFINE_VEC(static inline, int)

/* The object holding a buffer, in elements, and in bytes. */
#define ELEMS     ((usize)8)
#define OBJ_BYTES ((usize)32)
typedef char obj_bytes_hold_elems[(ELEMS * sizeof(int) == OBJ_BYTES) ? 1 : -1];

/* ── The handler, as in memory.c ─────────────────────────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract the vector reaches fails only where its precondition is broken");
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

/* ── Vectors ─────────────────────────────────────────────────────────── */

struct a_vec {
    _Bool null;          /* the call is given NULL, not the vector */
    vec_int *v;          /* the vector's address, never NULL */
    vec_int was;         /* the vector before the call */
    int *obj;            /* the object of ELEMS ints its buffer is in */
    usize at;            /* the buffer's offset in it */
    int old[ELEMS];      /* the object's elements before the call */
};

/* A vector as its invariant allows, and whether the call is given NULL. */
static void any_vec(struct a_vec *a)
{
    a->obj = malloc(OBJ_BYTES);
    __CPROVER_assume(a->obj != NULL);
    static vec_int the_vec;
    a->v = &the_vec;
    const usize cap = nondet_usize(), len = nondet_usize(), at = nondet_usize();
    __CPROVER_assume(cap <= ELEMS && at <= ELEMS - cap && len <= cap);
    a->v->items = cap == 0u ? NULL : a->obj + at;
    a->v->len = len;
    a->v->capacity = cap;
    a->at = at;
    a->was = *a->v;
    for (usize q = 0u; q < ELEMS; q++) {
        a->old[q] = a->obj[q];
    }
    a->null = nondet_bool();
}

/* An index into the object, any. */
static usize any_index(void)
{
    const usize q = nondet_usize();
    __CPROVER_assume(q < ELEMS);
    return q;
}

/* The buffer and capacity, as they were. */
static void kept(const struct a_vec *a)
{
    __CPROVER_assert(a->v->items == a->was.items && a->v->capacity == a->was.capacity,
                     "its buffer and capacity kept");
}

/* ── The six ─────────────────────────────────────────────────────────── */

void harness_vec_int_fill(void)
{
    struct a_vec a;
    any_vec(&a);
    const int value = nondet_int();
    const usize count = nondet_usize();
    expect(0);
    if (a.null) {
        vec_int_fill(NULL, value, count);
    } else {
        vec_int_fill(a.v, value, count);
    }
    returned();
    const _Bool live = !a.null && a.was.items != NULL;
    const usize room = a.was.capacity - a.was.len;
    usize n = 0u;
    if (live) {
        n = room;
        if (count < room) {
            n = count;
        }
    }
    kept(&a);
    __CPROVER_assert(a.v->len == a.was.len + n,
                     "its length grown by count, or by the room left if less; for NULL, as it was");
    const usize q = any_index();
    const _Bool filled = live && q >= a.at + a.was.len && q < a.at + a.was.len + n;
    __CPROVER_assert(a.obj[q] == (filled ? value : a.old[q]),
                     "the value in each slot it fills past the old length, every other element as it was");
}

void harness_vec_int_insert(void)
{
    struct a_vec a;
    any_vec(&a);
    const usize i = nondet_usize();
    const int item = nondet_int();
    expect(0);
    const result__Bool_Error r = a.null ? vec_int_insert(NULL, i, item) : vec_int_insert(a.v, i, item);
    returned();
    const _Bool invalid = a.null || a.was.items == NULL;
    const _Bool range = !invalid && i > a.was.len;
    const _Bool full = !invalid && !range && a.was.len >= a.was.capacity;
    const _Bool ok = !invalid && !range && !full;
    __CPROVER_assert(r.is_ok == ok, "Ok exactly where it inserts");
    __CPROVER_assert(ok || r.val.err == (invalid ? ERR_INVALID_ARG
                                         : range ? ERR_OUT_OF_RANGE : ERR_CAPACITY_EXCEEDED),
                     "ERR_INVALID_ARG for NULL, else ERR_OUT_OF_RANGE past the length, else ERR_CAPACITY_EXCEEDED for a full vector");
    kept(&a);
    __CPROVER_assert(a.v->len == a.was.len + (ok ? 1u : 0u), "its length one more on Ok, else as it was");
    const usize q = any_index();
    int want = a.old[q];
    if (ok && q >= a.at) {
        const usize k = q - a.at;
        if (k == i) {
            want = item;
        } else if (k > i && k <= a.was.len) {
            want = a.old[q - 1u];
        }
    }
    __CPROVER_assert(a.obj[q] == want,
                     "on Ok the item at i and the elements from i to the old length one further, every other element as it was");
}

void harness_vec_int_remove(void)
{
    struct a_vec a;
    any_vec(&a);
    int *cell = malloc(sizeof *cell);
    __CPROVER_assume(cell != NULL);
    const int cell_was = *cell;
    int *out = nondet_bool() ? NULL : cell;
    const usize i = nondet_usize();
    expect(0);
    const result__Bool_Error r = a.null ? vec_int_remove(NULL, i, out) : vec_int_remove(a.v, i, out);
    returned();
    const _Bool invalid = a.null || a.was.items == NULL || out == NULL;
    const _Bool empty = !invalid && a.was.len == 0u;
    const _Bool range = !invalid && !empty && i >= a.was.len;
    const _Bool ok = !invalid && !empty && !range;
    __CPROVER_assert(r.is_ok == ok, "Ok exactly where it removes");
    __CPROVER_assert(ok || r.val.err == (invalid ? ERR_INVALID_ARG
                                         : empty ? ERR_EMPTY : ERR_OUT_OF_RANGE),
                     "ERR_INVALID_ARG for NULL, else ERR_EMPTY, else ERR_OUT_OF_RANGE at the length or past it");
    __CPROVER_assert(*cell == (ok ? a.old[a.at + i] : cell_was),
                     "the element at i in *out on Ok, *out untouched otherwise");
    kept(&a);
    __CPROVER_assert(a.v->len == a.was.len - (ok ? 1u : 0u), "its length one less on Ok, else as it was");
    const usize q = any_index();
    int want = a.old[q];
    _Bool claimed = 1;
    if (ok && q >= a.at) {
        const usize k = q - a.at;
        if (k >= i && k + 1u < a.was.len) {
            want = a.old[q + 1u];
        } else if (k + 1u == a.was.len) {
            claimed = 0;   /* the old last slot: vec_impl.h says nothing of it */
        }
    }
    __CPROVER_assert(!claimed || a.obj[q] == want,
                     "on Ok the elements after i one back, every other element but the old last as it was");
}

void harness_vec_int_append_array(void)
{
    struct a_vec a;
    any_vec(&a);
    int *from = malloc(OBJ_BYTES);
    __CPROVER_assume(from != NULL);
    int from_old[ELEMS];
    for (usize q = 0u; q < ELEMS; q++) {
        from_old[q] = from[q];
    }
    const usize s = nondet_usize(), count = nondet_usize();
    __CPROVER_assume(s <= ELEMS);
    const int *src = nondet_bool() ? NULL : from + s;
    const _Bool invalid = a.null || a.was.items == NULL || src == NULL;
    const _Bool overflow = !invalid && count > CANON_USIZE_MAX - a.was.len;
    const _Bool too_big = !invalid && !overflow && a.was.len + count > a.was.capacity;
    const _Bool ok = !invalid && !overflow && !too_big;
    /* Where it copies, src's count elements are there to read. */
    __CPROVER_assume(!ok || count <= ELEMS - s);
    expect(0);
    const result__Bool_Error r = a.null ? vec_int_append_array(NULL, src, count)
                                        : vec_int_append_array(a.v, src, count);
    returned();
    __CPROVER_assert(r.is_ok == ok, "Ok exactly where it appends");
    __CPROVER_assert(ok || r.val.err == (invalid ? ERR_INVALID_ARG
                                         : overflow ? ERR_OVERFLOW : ERR_CAPACITY_EXCEEDED),
                     "ERR_INVALID_ARG for NULL, else ERR_OVERFLOW where the length and count overflow, else ERR_CAPACITY_EXCEEDED past the capacity");
    kept(&a);
    __CPROVER_assert(a.v->len == a.was.len + (ok ? count : 0u), "its length grown by count on Ok, else as it was");
    const usize q = any_index();
    const _Bool copied = ok && q >= a.at + a.was.len && q < a.at + a.was.len + count;
    __CPROVER_assert(a.obj[q] == (copied ? from_old[s + (q - a.at - a.was.len)] : a.old[q]),
                     "on Ok src's count elements past the old length, every other element as it was");
    __CPROVER_assert(from[q] == from_old[q], "src's elements as they were");
}

void harness_vec_int_alloc(void)
{
    int *other = malloc(sizeof *other);
    __CPROVER_assume(other != NULL);
    const usize capacity = nondet_usize();
    expect(0);
    const vec_int v = vec_int_alloc(capacity);
    returned();
    __CPROVER_assert(v.len == 0u, "empty");
    __CPROVER_assert((v.items == NULL) == (v.capacity == 0u), "its buffer NULL exactly when its capacity is 0");
    __CPROVER_assert(v.items == NULL || (capacity > 0u && capacity <= CANON_VEC_MAX_CAPACITY / sizeof(int)),
                     "no buffer for 0, nor above CANON_VEC_MAX_CAPACITY / sizeof(int)");
    __CPROVER_assert(v.items == NULL
                     || (v.capacity == capacity
                         && __CPROVER_OBJECT_SIZE(v.items) == capacity * sizeof(int)
                         && __CPROVER_POINTER_OFFSET(v.items) == 0
                         && __CPROVER_DYNAMIC_OBJECT(v.items)
                         && !__CPROVER_same_object(v.items, other)),
                     "else, unless malloc fails, a buffer of capacity elements, its own heap object, at offset 0");
    free(other);
    __CPROVER_assert(v.items != NULL || __CPROVER_memory_leak == NULL,
                     "the empty vector leaves nothing allocated: no object left to leak");
}

void harness_vec_int_free(void)
{
    const usize capacity = nondet_usize(), len = nondet_usize();
    const _Bool null = nondet_bool();
    expect(0);
    vec_int h = vec_int_alloc(capacity);
    __CPROVER_assume(len <= h.capacity);
    h.len = len;
    const vec_int was = h;
    if (null) {
        vec_int_free(NULL);
    } else {
        vec_int_free(&h);
    }
    returned();
    __CPROVER_assert(null || (h.items == NULL && h.len == 0u && h.capacity == 0u), "empty: NULL, 0 and 0");
    __CPROVER_assert(!null || (h.items == was.items && h.len == was.len && h.capacity == was.capacity),
                     "for NULL, nothing done");
    __CPROVER_assert(null || __CPROVER_memory_leak == NULL, "what alloc gave, freed: no object left to leak");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    struct a_vec a;
    any_vec(&a);
    const usize i = nondet_usize();
    const int item = nondet_int();
    expect(0);
    const result__Bool_Error r = a.null ? vec_int_insert(NULL, i, item) : vec_int_insert(a.v, i, item);
    returned();
    __CPROVER_assert(!r.is_ok, "false: vec_int_insert never inserts");
}
