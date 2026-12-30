/* dynvec.c -- the growing vector's functions under CBMC, each against what
 * dynvec.h says it does (tools/cbmc/cbmc.py, VERIFY-387).
 *
 * No other tool of proof reads dynvec.h, smallvec.h and dynstring.h: WP
 * reasons weakly of memory that is allocated, and the three do little else.
 * CBMC models malloc, realloc and free, lets each allocation fail, and finds
 * a block used or freed after it was freed, and one that nobody freed. One
 * harness a function, harness_<function>, at int, DEFINE_DYNVEC(int).
 *
 * A vector is NULL, or empty with no buffer, or one that malloc gave: ELEMS
 * elements at most, 3, its length at most its capacity, its elements any.
 * The elements it holds are compared with those before the call, wherever
 * they are after it.
 *
 * What each does is stated here, from dynvec.h's words, not its code: a call
 * that succeeds leaves the elements that were there, in order, and the new
 * ones where it says; one that fails leaves the vector as it was; NULL is
 * refused or answered as each function says; a vector grown has room for what
 * was asked, or more. extend's elements may be the vector's own (VERIFY-385),
 * and grow moves them with the rest. After every call the vector is freed:
 * nothing is left allocated, and nothing is freed twice.
 *
 * realloc always moves here, as CBMC models it: a caller may not count on the
 * old address. Three paths: "default"; "no_require" (CANON_NO_REQUIRE), the
 * build the proofs make; and "debug" (CANON_LIFETIME_DEBUG), where a vector has
 * a lifetime: open until it is freed, with an ID that changes when the elements
 * move, and not before, so that a borrow of them is refused then and no sooner.
 * malloc and realloc fail as they may (--malloc-may-fail --malloc-fail-null,
 * cbmc.py's flags for this unit). The control: a false claim, which CBMC must
 * refute on each path.
 */
#define CANON_CONTRACT_IMPL
#include "data/convenience/dynvec.h"

#include <stdlib.h>

usize nondet_usize(void);
int nondet_int(void);
_Bool nondet_bool(void);

DEFINE_DYNVEC(int)

#define ELEMS ((usize)3)

/* ── The handler, as in vec.c ────────────────────────────────────────── */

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
    dynvec_int *v;       /* the vector, or NULL */
    dynvec_int was;      /* it before the call */
    int old[ELEMS];      /* and its elements */
};

static dynvec_int the_vec;

/* A vector as its invariant allows, or, where null may be, NULL. */
static void any_vec(struct a_vec *a, _Bool null_may_be)
{
    const usize cap = nondet_usize(), len = nondet_usize();
    __CPROVER_assume(cap <= ELEMS && len <= cap);
    the_vec = dynvec_int_init();
    if (cap != 0u) {
        const usize bytes = cap << 2;
        __CPROVER_assert(bytes == cap * sizeof(int), "an int has 4 bytes here");
        the_vec.data = malloc(bytes);
        __CPROVER_assume(the_vec.data != NULL);
        the_vec.cap = cap;
        the_vec.len = len;
    }
    for (usize q = 0u; q < ELEMS; q++) {
        a->old[q] = q < the_vec.len ? the_vec.data[q] : 0;
    }
    a->was = the_vec;
    a->v = null_may_be && nondet_bool() ? NULL : &the_vec;
}

static usize any_below(usize n)
{
    const usize q = nondet_usize();
    __CPROVER_assume(q < n);
    return q;
}

/* The vector's fields can be: a buffer exactly where there is a capacity. */
static void sound(void)
{
    __CPROVER_assert((the_vec.data == NULL) == (the_vec.cap == 0u) && the_vec.len <= the_vec.cap,
                     "a buffer exactly where there is a capacity, and a length within it");
    __CPROVER_assert(the_vec.data == NULL
                     || (__CPROVER_OBJECT_SIZE(the_vec.data) == the_vec.cap * sizeof(int)
                         && __CPROVER_POINTER_OFFSET(the_vec.data) == 0),
                     "the buffer is a block of its own, of that capacity");
}

/* Its lifetime after a call, in a build that gives it one: open, with another
 * ID exactly where the elements have moved. */
static void lives(const struct a_vec *a)
{
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(the_vec.lt.open && (the_vec.lt.id == a->was.lt.id) == (the_vec.data == a->was.data),
                     "open, with another ID exactly where the elements have moved");
#else
    (void)a;
#endif
}

/* A vector just made: open, and its ID one that no borrow of nothing has. */
static void born(void)
{
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(the_vec.lt.open && the_vec.lt.id != REGION_ID_STATIC, "open, with an ID");
#endif
}

/* The same buffer, length, capacity and elements as before the call. */
static void in_place(const struct a_vec *a)
{
    __CPROVER_assert(the_vec.data == a->was.data && the_vec.len == a->was.len && the_vec.cap == a->was.cap,
                     "the vector is as it was");
    if (a->was.len != 0u) {
        const usize q = any_below(a->was.len);
        __CPROVER_assert(the_vec.data[q] == a->old[q], "and so is each element");
    }
}

/* All as before the call, its lifetime too. */
static void untouched(const struct a_vec *a)
{
    in_place(a);
    lives(a);
}

/* Freed, whatever the call left: no block is, or was already, let go of twice. */
static void freed(void)
{
    dynvec_int_free(&the_vec);
    __CPROVER_assert(__CPROVER_memory_leak == NULL, "nothing is left allocated");
}

/* ── Its lifetime ────────────────────────────────────────────────────── */

/* The three do nothing but in a build with CANON_LIFETIME_DEBUG. */
void harness_dynvec_int_lifetime_open_(void)
{
    struct a_vec a;
    any_vec(&a, 0);
    expect(0);
    dynvec_int_lifetime_open_(&the_vec);
    returned();
    in_place(&a);
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(the_vec.lt.open && the_vec.lt.id != a.was.lt.id && the_vec.lt.id != REGION_ID_STATIC,
                     "open, with an ID of its own");
#endif
}

void harness_dynvec_int_lifetime_restamp_(void)
{
    struct a_vec a;
    any_vec(&a, 0);
    expect(0);
    dynvec_int_lifetime_restamp_(&the_vec);
    returned();
    in_place(&a);
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(the_vec.lt.open && the_vec.lt.id != a.was.lt.id && the_vec.lt.id != REGION_ID_STATIC,
                     "open as it was, with another ID");
#endif
}

void harness_dynvec_int_lifetime_close_(void)
{
    struct a_vec a;
    any_vec(&a, 0);
    expect(0);
    dynvec_int_lifetime_close_(&the_vec);
    returned();
    in_place(&a);
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(!the_vec.lt.open && the_vec.lt.id == a.was.lt.id, "closed, with the ID it had");
#endif
}

/* ── Making and asking ───────────────────────────────────────────────── */

void harness_dynvec_int_init(void)
{
    expect(0);
    the_vec = dynvec_int_init();
    returned();
    __CPROVER_assert(the_vec.data == NULL && the_vec.len == 0u && the_vec.cap == 0u, "empty, with no buffer");
    born();
    freed();
}

void harness_dynvec_int_with_capacity(void)
{
    const usize cap = nondet_usize();
    expect(0);
    the_vec = dynvec_int_with_capacity(cap);
    returned();
    sound();
    __CPROVER_assert(the_vec.len == 0u, "empty");
    born();
    __CPROVER_assert(the_vec.cap == cap || the_vec.cap == 0u, "room for what was asked, or none");
    freed();
}

void harness_dynvec_int_len(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    expect(0);
    const usize n = dynvec_int_len(a.v);
    returned();
    __CPROVER_assert(n == (a.v == NULL ? 0u : a.was.len), "its length, 0 for NULL");
    untouched(&a);
}

void harness_dynvec_int_capacity(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    expect(0);
    const usize n = dynvec_int_capacity(a.v);
    returned();
    __CPROVER_assert(n == (a.v == NULL ? 0u : a.was.cap), "its capacity, 0 for NULL");
    untouched(&a);
}

void harness_dynvec_int_is_empty(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    expect(0);
    const _Bool e = dynvec_int_is_empty(a.v);
    returned();
    __CPROVER_assert(e == (a.v == NULL || a.was.len == 0u), "empty where it holds none, and for NULL");
    untouched(&a);
}

void harness_dynvec_int_get(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    const usize i = nondet_usize();
    const int cell_was = nondet_int();
    int cell = cell_was;
    int *out = nondet_bool() ? NULL : &cell;
    const _Bool ok = a.v != NULL && out != NULL && i < a.was.len;
    expect(0);
    const _Bool r = dynvec_int_get(a.v, i, out);
    returned();
    __CPROVER_assert(r == ok, "true exactly where there is such an element, and a place for it");
    __CPROVER_assert(cell == (ok ? a.old[i] : cell_was), "the element there, and nothing written otherwise");
    untouched(&a);
}

void harness_dynvec_int_get_unchecked(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    const usize i = nondet_usize();
    const _Bool fine = a.v != NULL && i < a.was.len;
#ifdef CANON_NO_REQUIRE
    __CPROVER_assume(fine);
#endif
    expect(!fine);
    const int x = dynvec_int_get_unchecked(a.v, i);
    returned();
    __CPROVER_assert(x == a.old[i], "the element there");
    untouched(&a);
}

void harness_dynvec_int_set(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    const usize i = nondet_usize();
    const int value = nondet_int();
    const _Bool ok = a.v != NULL && i < a.was.len;
    expect(0);
    const _Bool r = dynvec_int_set(a.v, i, value);
    returned();
    __CPROVER_assert(r == ok, "true exactly where there is such an element");
    if (ok) {
        __CPROVER_assert(the_vec.data[i] == value, "it has the value");
        a.old[i] = value;
    }
    untouched(&a);
}

void harness_dynvec_int_data(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    expect(0);
    int *p = dynvec_int_data(a.v);
    returned();
    __CPROVER_assert(p == (a.v == NULL ? NULL : a.was.data), "its buffer, NULL for NULL");
    untouched(&a);
}

void harness_dynvec_int_first(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    expect(0);
    int *p = dynvec_int_first(a.v);
    returned();
    __CPROVER_assert(a.v != NULL && a.was.len != 0u ? p == a.was.data : p == NULL,
                     "its first element's address, NULL where there is none");
    untouched(&a);
}

void harness_dynvec_int_last(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    expect(0);
    int *p = dynvec_int_last(a.v);
    returned();
    __CPROVER_assert(a.v != NULL && a.was.len != 0u ? p == a.was.data + (a.was.len - 1u) : p == NULL,
                     "its last element's address, NULL where there is none");
    untouched(&a);
}

/* ── Growing ─────────────────────────────────────────────────────────── */

/* After a call that may grow: the elements there before, at the front. */
static void elements_kept(const struct a_vec *a, usize upto)
{
    lives(a);
    if (upto != 0u) {
        const usize q = any_below(upto);
        __CPROVER_assert(the_vec.data[q] == a->old[q], "the elements before it as they were");
    }
}

void harness_dynvec_int_grow(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    const usize min_cap = nondet_usize();
#ifdef CANON_NO_REQUIRE
    expect(0);
#else
    expect(a.v == NULL);
#endif
    const _Bool r = dynvec_int_grow(a.v, min_cap);
    returned();
    if (r) {
        sound();
        __CPROVER_assert(a.v != NULL && the_vec.cap >= min_cap && the_vec.len == a.was.len,
                         "room for min_cap elements, and as many in it as before");
        __CPROVER_assert(a.was.cap < min_cap || (the_vec.data == a.was.data && the_vec.cap == a.was.cap),
                         "nothing done where there was room");
        elements_kept(&a, a.was.len);
    } else {
        __CPROVER_assert(a.v == NULL || a.was.cap < min_cap, "no failure where there was room");
        untouched(&a);
    }
    freed();
}

void harness_dynvec_int_reserve(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    const usize min_cap = nondet_usize();
    expect(0);
    const _Bool r = dynvec_int_reserve(a.v, min_cap);
    returned();
    if (r) {
        sound();
        __CPROVER_assert(a.v != NULL && the_vec.cap >= min_cap && the_vec.len == a.was.len,
                         "room for min_cap elements, and as many in it as before");
        __CPROVER_assert(a.was.cap < min_cap || the_vec.data == a.was.data, "not moved where there was room");
        elements_kept(&a, a.was.len);
    } else {
        __CPROVER_assert(a.v == NULL || a.was.cap < min_cap, "no failure where there was room");
        untouched(&a);
    }
    freed();
}

void harness_dynvec_int_push(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    const int value = nondet_int();
    expect(0);
    const _Bool r = dynvec_int_push(a.v, value);
    returned();
    if (r) {
        sound();
        __CPROVER_assert(a.v != NULL && the_vec.len == a.was.len + 1u, "one element more");
        __CPROVER_assert(the_vec.data[a.was.len] == value, "the value, last");
        elements_kept(&a, a.was.len);
    } else {
        __CPROVER_assert(a.v == NULL || a.was.len == a.was.cap, "no failure where there was room");
        untouched(&a);
    }
    freed();
}

/* The vector of any elements, with the capacity and length given. */
static void vec_of(struct a_vec *a, usize cap, usize len)
{
    the_vec = dynvec_int_init();
    if (cap != 0u) {
        the_vec.data = malloc(cap * sizeof(int));
        __CPROVER_assume(the_vec.data != NULL);
        the_vec.cap = cap;
        the_vec.len = len;
    }
    for (usize q = 0u; q < len; q++) {
        const int x = nondet_int();
        the_vec.data[q] = x;
        a->old[q] = x;
    }
    a->was = the_vec;
    a->v = &the_vec;
}

/* The functions that move elements take each capacity, length, index and count
 * in turn, so that every block has a size that CBMC knows: over moves of any
 * size between blocks of any size it runs out of memory, and, as in vec.c, it
 * misjudges some. */
#define EACH_VEC(cap, len)                                \
    for (usize cap = 0u; cap <= ELEMS; cap++)             \
        for (usize len = 0u; len <= cap; len++)

static void insert_one(usize cap, usize len, usize i)
{
    struct a_vec a;
    const int value = nondet_int();
    vec_of(&a, cap, len);
    expect(0);
    const _Bool r = dynvec_int_insert(a.v, i, value);
    returned();
    if (r) {
        __CPROVER_assert(i <= len && the_vec.len == len + 1u && the_vec.cap >= the_vec.len, "one element more");
        lives(&a);
        for (usize q = 0u; q <= len; q++) {
            __CPROVER_assert(the_vec.data[q] == (q == i ? value : a.old[q < i ? q : q - 1u]),
                             "the value at i, those before it as they were, those after it one further");
        }
    } else {
        __CPROVER_assert(i > len || len == cap,
                         "no failure where i is an index, or the length, and there was room");
        untouched(&a);
    }
    freed();
}

void harness_dynvec_int_insert(void)
{
    const usize i_any = nondet_usize();
    struct a_vec a;
    EACH_VEC(cap, len) {
        for (usize i = 0u; i <= len; i++) {
            if (nondet_bool()) { insert_one(cap, len, i); return; }
        }
    }
    vec_of(&a, 2u, 1u);
    expect(0);
    __CPROVER_assert(!dynvec_int_insert(NULL, i_any, 1), "false for NULL");
    __CPROVER_assert(i_any <= 1u || !dynvec_int_insert(a.v, i_any, 1), "and past the length");
    returned();
    untouched(&a);
}

static void extend_one(usize cap, usize len, _Bool own, usize at, usize count)
{
    struct a_vec a;
    int other[ELEMS], from[ELEMS];
    vec_of(&a, cap, len);
    for (usize q = 0u; q < ELEMS; q++) {
        other[q] = nondet_int();
        from[q] = own && q < len ? a.old[q] : other[q];
    }
    expect(0);
    const _Bool r = dynvec_int_extend(a.v, own ? a.was.data + at : other + at, count);
    returned();
    if (r) {
        __CPROVER_assert(the_vec.len == len + count && the_vec.cap >= the_vec.len, "count elements more");
        lives(&a);
        for (usize q = 0u; q < len; q++) {
            __CPROVER_assert(the_vec.data[q] == a.old[q], "the elements before it as they were");
        }
        for (usize q = 0u; q < count; q++) {
            __CPROVER_assert(the_vec.data[len + q] == from[at + q], "src's, after them, though they were its own");
        }
    } else {
        __CPROVER_assert(count > cap - len, "no failure where there was room");
        untouched(&a);
    }
    freed();
}

void harness_dynvec_int_extend(void)
{
    int other[1];
    const usize count_any = nondet_usize();
    struct a_vec a;
    EACH_VEC(cap, len) {
        for (usize count = 0u; count <= ELEMS; count++) {
            if (nondet_bool()) { extend_one(cap, len, 0, 0u, count); return; }
        }
        for (usize at = 0u; at < len; at++) {
            for (usize count = 0u; count <= len - at; count++) {
                if (nondet_bool()) { extend_one(cap, len, 1, at, count); return; }
            }
        }
    }
    vec_of(&a, 1u, 1u);
    expect(0);
    __CPROVER_assert(!dynvec_int_extend(NULL, other, count_any), "false for a NULL vector");
    __CPROVER_assert(!dynvec_int_extend(a.v, NULL, count_any), "and for a NULL src");
    __CPROVER_assert(!dynvec_int_extend(a.v, other, CANON_USIZE_MAX), "and where the length would wrap");
    returned();
    untouched(&a);
}

/* ── Taking away ─────────────────────────────────────────────────────── */

void harness_dynvec_int_pop(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    const int cell_was = nondet_int();
    int cell = cell_was;
    int *out = nondet_bool() ? NULL : &cell;
    const _Bool ok = a.v != NULL && out != NULL && a.was.len != 0u;
    expect(0);
    const _Bool r = dynvec_int_pop(a.v, out);
    returned();
    __CPROVER_assert(r == ok, "true exactly where there is an element, and a place for it");
    __CPROVER_assert(cell == (ok ? a.old[a.was.len - 1u] : cell_was), "the last one there");
    __CPROVER_assert(the_vec.data == a.was.data && the_vec.cap == a.was.cap
                     && the_vec.len == a.was.len - (ok ? 1u : 0u), "one element fewer, in the same buffer");
    elements_kept(&a, the_vec.len);
}

static void remove_one(usize cap, usize len, usize i)
{
    struct a_vec a;
    int cell = nondet_int();
    vec_of(&a, cap, len);
    expect(0);
    const _Bool r = dynvec_int_remove(a.v, i, &cell);
    returned();
    __CPROVER_assert(r && cell == a.old[i], "the element there");
    __CPROVER_assert(the_vec.data == a.was.data && the_vec.cap == cap && the_vec.len == len - 1u,
                     "one element fewer, in the same buffer");
    lives(&a);
    for (usize q = 0u; q + 1u < len; q++) {
        __CPROVER_assert(the_vec.data[q] == a.old[q < i ? q : q + 1u],
                         "those before i as they were, those after it one back");
    }
    freed();
}

void harness_dynvec_int_remove(void)
{
    const usize i_any = nondet_usize();
    const int cell_was = nondet_int();
    int cell = cell_was;
    struct a_vec a;
    EACH_VEC(cap, len) {
        for (usize i = 0u; i < len; i++) {
            if (nondet_bool()) { remove_one(cap, len, i); return; }
        }
    }
    vec_of(&a, 2u, 1u);
    expect(0);
    __CPROVER_assert(!dynvec_int_remove(NULL, i_any, &cell), "false for NULL");
    __CPROVER_assert(!dynvec_int_remove(a.v, i_any, NULL), "and for a NULL out");
    __CPROVER_assert(i_any == 0u || !dynvec_int_remove(a.v, i_any, &cell), "and at the length or past it");
    returned();
    __CPROVER_assert(cell == cell_was, "nothing written");
    untouched(&a);
}

void harness_dynvec_int_clear(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    expect(0);
    dynvec_int_clear(a.v);
    returned();
    __CPROVER_assert(the_vec.data == a.was.data && the_vec.cap == a.was.cap
                     && the_vec.len == (a.v == NULL ? a.was.len : 0u), "no element, and the same buffer");
    lives(&a);
    freed();
}

void harness_dynvec_int_shrink_to_fit(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    expect(0);
    const _Bool r = dynvec_int_shrink_to_fit(a.v);
    returned();
    if (r && a.v != NULL) {
        sound();
        __CPROVER_assert(the_vec.cap == a.was.len && the_vec.len == a.was.len, "no room but for what it holds");
#ifdef CANON_LIFETIME_DEBUG
        __CPROVER_assert((the_vec.lt.id == a.was.lt.id) == (a.was.len == a.was.cap),
                         "and another ID, moved or not, where there was more");
#endif
        elements_kept(&a, a.was.len);
    } else {
        __CPROVER_assert(a.v == NULL ? r : a.was.len != 0u && a.was.len != a.was.cap,
                         "true for NULL, and no failure where nothing is to be done");
        untouched(&a);
    }
    freed();
}

void harness_dynvec_int_free(void)
{
    struct a_vec a;
    any_vec(&a, 1);
    expect(0);
    dynvec_int_free(a.v);
    returned();
    if (a.v == NULL) {
        untouched(&a);
    } else {
        __CPROVER_assert(the_vec.data == NULL && the_vec.len == 0u && the_vec.cap == 0u, "empty, with no buffer");
#ifdef CANON_LIFETIME_DEBUG
        __CPROVER_assert(!the_vec.lt.open, "its lifetime closed");
#endif
        __CPROVER_assert(__CPROVER_memory_leak == NULL, "its buffer freed");
        dynvec_int_free(a.v);                          /* a second one does nothing */
    }
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    struct a_vec a;
    any_vec(&a, 0);
    expect(0);
    (void)dynvec_int_push(a.v, 1);
    returned();
    __CPROVER_assert(the_vec.data == a.was.data, "false: a push never moves the vector");
}
