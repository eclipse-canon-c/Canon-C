/* smallvec.c -- the small vector's functions under CBMC, each against what
 * smallvec.h says it does (tools/cbmc/cbmc.py, VERIFY-387), as dynvec.c does
 * the growing vector's. One harness a function, harness_<function>, at int,
 * two elements inside, DEFINE_SMALLVEC(int, 2).
 *
 * A vector is one of four: its elements inside it, and to spill to the heap or
 * into an arena; or spilled already, to the one or the other, with room for
 * three. A spill is its last: after it a full vector takes no more. Each kind,
 * with each length, index and count, is taken in turn, so that every block has
 * a size that CBMC knows (dynvec.c says why); the elements are any.
 *
 * What each does is stated here, from smallvec.h's words, not its code: a call
 * that succeeds leaves the elements that were there, in order, wherever they
 * are now, and the new ones where it says; one that fails leaves the vector as
 * it was. extend's elements may be the vector's own. free gives a heap block
 * back and an arena's not, and the vector spills where it did. After every
 * call the vector is freed: nothing is left allocated, and nothing is freed
 * twice. An arena's elements lie in what the arena had free.
 *
 * Three paths, as dynvec.c's: "default", "no_require" (CANON_NO_REQUIRE) and
 * "debug" (CANON_LIFETIME_DEBUG), where a vector has a lifetime: open, with an
 * ID that changes when the elements move, at the spill, and when it is freed.
 * malloc fails as it may (--malloc-may-fail --malloc-fail-null), and the arena
 * is empty or full. The control: a false claim, which CBMC must refute on each
 * path.
 */
#define CANON_CONTRACT_IMPL
#include "semantics/option/option.h"
#include "data/vec/vec.h"
#include "data/convenience/smallvec.h"

#include <stdlib.h>

usize nondet_usize(void);
int nondet_int(void);
_Bool nondet_bool(void);

CANON_OPTION(int)
DEFINE_VEC(static inline, int)
#define INSIDE 2
DEFINE_SMALLVEC(int, INSIDE)

#define SPILT ((usize)3)      /* a spilled vector's capacity here */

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

/* Inside it, to spill to the heap, into an arena, or into one that is full; or
 * spilled, to the heap or into an arena. */
enum { IN_HEAP, IN_ARENA, IN_FULL, OUT_HEAP, OUT_ARENA, KINDS };

/* The arena's bytes: ints, so that they are aligned for them. */
#define STORE ((usize)16)
static int store[STORE];
static Arena arena;

static smallvec_int the_vec;

struct a_vec {
    int kind;
    usize len, cap;
    int old[SPILT];
    const int *at;       /* where its elements were */
#ifdef CANON_LIFETIME_DEBUG
    region_id_t id;      /* and its lifetime's ID */
#endif
};

#define EACH_VEC(kind, len)                                                             \
    for (int kind = 0; kind < KINDS; kind++)                                            \
        for (usize len = 0u; len <= (kind < OUT_HEAP ? (usize)INSIDE : SPILT); len++)

/* one(kind, length, null) for each vector, and once with the call given NULL. */
#define FOR_EACH_VEC(one)                                    \
    EACH_VEC(kind, len) {                                    \
        if (nondet_bool()) { one(kind, len, 0); return; }    \
    }                                                        \
    one(IN_HEAP, 1u, 1);

static int *elements(void)
{
    return the_vec.using_inline ? the_vec.inline_buf : the_vec.data;
}

static void vec_of(struct a_vec *a, int kind, usize len)
{
    arena_init(&arena, store, sizeof store);
    the_vec = kind == IN_HEAP || kind == OUT_HEAP ? smallvec_int_init() : smallvec_int_init_arena(&arena);
    if (kind == IN_FULL) {
        arena.offset = sizeof store;
    } else if (kind == OUT_HEAP) {
        the_vec.data = malloc(SPILT * sizeof(int));
        __CPROVER_assume(the_vec.data != NULL);
    } else if (kind == OUT_ARENA) {                    /* the first the arena gives */
        the_vec.data = store;
        arena.offset = SPILT * sizeof(int);
    }
    if (kind >= OUT_HEAP) {
        the_vec.cap = SPILT;
        the_vec.using_inline = false;
    }
    the_vec.len = len;
    for (usize q = 0u; q < len; q++) {
        const int x = nondet_int();
        elements()[q] = x;
        a->old[q] = x;
    }
    a->kind = kind;
    a->len = len;
    a->cap = the_vec.cap;
    a->at = elements();
#ifdef CANON_LIFETIME_DEBUG
    a->id = the_vec.lt.id;
#endif
}

/* Its lifetime after a call, in a build that gives it one: open, with another
 * ID exactly where the elements have moved. */
static void lives(const struct a_vec *a)
{
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(the_vec.lt.open && (the_vec.lt.id == a->id) == (elements() == a->at),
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

/* The first n elements as they were. */
static void kept(const struct a_vec *a, usize n)
{
    for (usize q = 0u; q < n; q++) {
        __CPROVER_assert(elements()[q] == a->old[q], "the elements there before as they were");
    }
}

/* The place, length, capacity and elements as before the call. */
static void in_place(const struct a_vec *a)
{
    __CPROVER_assert(elements() == a->at && the_vec.len == a->len && the_vec.cap == a->cap
                     && the_vec.using_inline == (a->kind < OUT_HEAP), "the vector is as it was");
    kept(a, a->len);
}

/* All as before the call, its lifetime too. */
static void untouched(const struct a_vec *a)
{
    in_place(a);
    lives(a);
}

/* A vector that a call has added to: inside while there is room, else out, in
 * the heap or the arena it was made with, and with room for all it holds. */
static void grown(const struct a_vec *a, usize len)
{
    lives(a);
    __CPROVER_assert(the_vec.len == len && len <= the_vec.cap, "its length, within its capacity");
    __CPROVER_assert(the_vec.using_inline == (a->kind < OUT_HEAP && len <= INSIDE),
                     "inside while there is room, and out after");
    __CPROVER_assert(!the_vec.using_inline || the_vec.cap == INSIDE, "two inside");
    if (a->kind != IN_HEAP && a->kind < OUT_HEAP && !the_vec.using_inline) {
        __CPROVER_assert(__CPROVER_same_object(the_vec.data, store)
                         && __CPROVER_POINTER_OFFSET(the_vec.data) + the_vec.cap * sizeof(int) <= sizeof store,
                         "spilled into the arena");
    }
    if (a->kind == IN_HEAP && !the_vec.using_inline) {
        __CPROVER_assert(__CPROVER_DYNAMIC_OBJECT(the_vec.data)
                         && __CPROVER_OBJECT_SIZE(the_vec.data) >= the_vec.cap * sizeof(int),
                         "spilled to a heap block with that room");
    }
}

/* Freed, whatever the call left. */
static void freed(void)
{
    smallvec_int_free(&the_vec);
    __CPROVER_assert(__CPROVER_memory_leak == NULL, "nothing is left allocated");
}

/* ── Its lifetime ────────────────────────────────────────────────────── */

/* The three do nothing but in a build with CANON_LIFETIME_DEBUG. */
static void open_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    (void)null;
    vec_of(&a, kind, len);
    expect(0);
    smallvec_int_lifetime_open_(&the_vec);
    returned();
    in_place(&a);
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(the_vec.lt.id != a.id, "an ID of its own");
#endif
    born();
}

void harness_smallvec_int_lifetime_open_(void)
{
    FOR_EACH_VEC(open_one)
}

static void restamp_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    (void)null;
    vec_of(&a, kind, len);
    expect(0);
    smallvec_int_lifetime_restamp_(&the_vec);
    returned();
    in_place(&a);
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(the_vec.lt.id != a.id, "another ID, and open as it was");
#endif
    born();
}

void harness_smallvec_int_lifetime_restamp_(void)
{
    FOR_EACH_VEC(restamp_one)
}

static void close_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    (void)null;
    vec_of(&a, kind, len);
    expect(0);
    smallvec_int_lifetime_close_(&the_vec);
    returned();
    in_place(&a);
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(!the_vec.lt.open && the_vec.lt.id == a.id, "closed, with the ID it had");
#endif
}

void harness_smallvec_int_lifetime_close_(void)
{
    FOR_EACH_VEC(close_one)
}

/* ── Making and asking ───────────────────────────────────────────────── */

void harness_smallvec_int_init(void)
{
    expect(0);
    the_vec = smallvec_int_init();
    returned();
    __CPROVER_assert(the_vec.len == 0u && the_vec.cap == INSIDE && the_vec.using_inline
                     && the_vec.arena == NULL, "empty, with room for two inside, and the heap to spill to");
    born();
}

void harness_smallvec_int_init_arena(void)
{
    const _Bool null = nondet_bool();
    arena_init(&arena, store, sizeof store);
#ifdef CANON_NO_REQUIRE
    __CPROVER_assume(!null);
#endif
    expect(null);
    the_vec = smallvec_int_init_arena(null ? NULL : &arena);
    returned();
    __CPROVER_assert(the_vec.len == 0u && the_vec.cap == INSIDE && the_vec.using_inline
                     && the_vec.arena == &arena, "empty, with room for two inside, and the arena to spill into");
    __CPROVER_assert(arena_used(&arena) == 0u, "of which it took nothing");
    born();
}

static void len_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    vec_of(&a, kind, len);
    expect(0);
    const usize n = smallvec_int_len(null ? NULL : &the_vec);
    returned();
    __CPROVER_assert(n == (null ? 0u : a.len), "its length, 0 for NULL");
    untouched(&a);
}

void harness_smallvec_int_len(void)
{
    FOR_EACH_VEC(len_one)
}

static void capacity_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    vec_of(&a, kind, len);
    expect(0);
    const usize n = smallvec_int_capacity(null ? NULL : &the_vec);
    returned();
    __CPROVER_assert(n == (null ? 0u : a.cap), "its capacity, 0 for NULL");
    untouched(&a);
}

void harness_smallvec_int_capacity(void)
{
    FOR_EACH_VEC(capacity_one)
}

static void is_empty_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    vec_of(&a, kind, len);
    expect(0);
    const _Bool e = smallvec_int_is_empty(null ? NULL : &the_vec);
    returned();
    __CPROVER_assert(e == (null || a.len == 0u), "empty where it holds none, and for NULL");
    untouched(&a);
}

void harness_smallvec_int_is_empty(void)
{
    FOR_EACH_VEC(is_empty_one)
}

static void using_inline_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    vec_of(&a, kind, len);
    expect(0);
    const _Bool u = smallvec_int_using_inline(null ? NULL : &the_vec);
    returned();
    __CPROVER_assert(u == (!null && a.kind < OUT_HEAP), "true until it spills, false for NULL");
    untouched(&a);
}

void harness_smallvec_int_using_inline(void)
{
    FOR_EACH_VEC(using_inline_one)
}

static void buf__one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    (void)null;
    vec_of(&a, kind, len);
    expect(0);
    int *p = smallvec_int_buf_(&the_vec);
    returned();
    __CPROVER_assert(p == elements(), "where its elements are");
    untouched(&a);
}

void harness_smallvec_int_buf_(void)
{
    FOR_EACH_VEC(buf__one)
}

static void data_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    vec_of(&a, kind, len);
    expect(0);
    int *p = smallvec_int_data(null ? NULL : &the_vec);
    returned();
    __CPROVER_assert(p == (null ? NULL : elements()), "where its elements are, NULL for NULL");
    untouched(&a);
}

void harness_smallvec_int_data(void)
{
    FOR_EACH_VEC(data_one)
}

static void first_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    vec_of(&a, kind, len);
    expect(0);
    int *p = smallvec_int_first(null ? NULL : &the_vec);
    returned();
    __CPROVER_assert(p == (null || a.len == 0u ? NULL : elements()),
                     "its first element's address, NULL where there is none");
    untouched(&a);
}

void harness_smallvec_int_first(void)
{
    FOR_EACH_VEC(first_one)
}

static void last_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    vec_of(&a, kind, len);
    expect(0);
    int *p = smallvec_int_last(null ? NULL : &the_vec);
    returned();
    __CPROVER_assert(p == (null || a.len == 0u ? NULL : elements() + (a.len - 1u)),
                     "its last element's address, NULL where there is none");
    untouched(&a);
}

void harness_smallvec_int_last(void)
{
    FOR_EACH_VEC(last_one)
}

static void get_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    vec_of(&a, kind, len);
    const usize i = nondet_usize();
    const int cell_was = nondet_int();
    int cell = cell_was;
    int *out = nondet_bool() ? NULL : &cell;
    const _Bool ok = !null && out != NULL && i < a.len;
    expect(0);
    const _Bool r = smallvec_int_get(null ? NULL : &the_vec, i, out);
    returned();
    __CPROVER_assert(r == ok, "true exactly where there is such an element, and a place for it");
    __CPROVER_assert(cell == (ok ? a.old[i] : cell_was), "the element there, and nothing written otherwise");
    untouched(&a);
}

void harness_smallvec_int_get(void)
{
    FOR_EACH_VEC(get_one)
}

static void get_unchecked_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    vec_of(&a, kind, len);
    const usize i = nondet_usize();
    const _Bool fine = !null && i < a.len;
#ifdef CANON_NO_REQUIRE
    __CPROVER_assume(fine);
#endif
    expect(!fine);
    const int x = smallvec_int_get_unchecked(null ? NULL : &the_vec, i);
    returned();
    __CPROVER_assert(x == a.old[i], "the element there");
    untouched(&a);
}

void harness_smallvec_int_get_unchecked(void)
{
    FOR_EACH_VEC(get_unchecked_one)
}

static void as_vec_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    vec_of(&a, kind, len);
#ifdef CANON_NO_REQUIRE
    __CPROVER_assume(!null);
#endif
    expect(null);
    const vec_int w = smallvec_int_as_vec(null ? NULL : &the_vec);
    returned();
    __CPROVER_assert(w.items == elements() && w.len == a.len && w.capacity == a.cap,
                     "a view of its elements, with its length and capacity");
    untouched(&a);
}

void harness_smallvec_int_as_vec(void)
{
    FOR_EACH_VEC(as_vec_one)
}

/* ── Growing ─────────────────────────────────────────────────────────── */

/* A spill leaves a vector as it was only where it has no memory for it. */
static void refused(const struct a_vec *a, usize len)
{
    __CPROVER_assert(len > a->cap, "no failure where there was room");
    untouched(a);
}

static void spill_one(int kind, usize len, usize min_cap)
{
    struct a_vec a;
    vec_of(&a, kind, len);
#ifdef CANON_NO_REQUIRE
    expect(0);
#else
    expect(kind >= OUT_HEAP);
#endif
    const _Bool r = smallvec_int_spill(&the_vec, min_cap);
    returned();
    if (r) {
        __CPROVER_assert(!the_vec.using_inline && the_vec.cap >= min_cap && the_vec.cap >= 2u * INSIDE
                         && the_vec.len == len, "out, with twice the room it had, or what was asked if more");
        __CPROVER_assert(kind != IN_HEAP ? __CPROVER_same_object(the_vec.data, store)
                                          : __CPROVER_DYNAMIC_OBJECT(the_vec.data), "where it was to spill");
        lives(&a);
        kept(&a, len);
    } else {
        untouched(&a);
    }
    freed();
}

void harness_smallvec_int_spill(void)
{
    EACH_VEC(kind, len) {
        for (usize min_cap = 0u; min_cap <= 6u; min_cap++) {
            if (nondet_bool()) { spill_one(kind, len, min_cap); return; }
        }
    }
#ifndef CANON_NO_REQUIRE
    expect(1);
#endif
    __CPROVER_assert(!smallvec_int_spill(NULL, 1u), "false for NULL");
}

static void push_one(int kind, usize len)
{
    struct a_vec a;
    const int value = nondet_int();
    vec_of(&a, kind, len);
    expect(0);
    const _Bool r = smallvec_int_push(&the_vec, value);
    returned();
    if (r) {
        grown(&a, len + 1u);
        kept(&a, len);
        __CPROVER_assert(elements()[len] == value, "the value, last");
    } else {
        refused(&a, len + 1u);
    }
    freed();
}

void harness_smallvec_int_push(void)
{
    EACH_VEC(kind, len) {
        if (nondet_bool()) { push_one(kind, len); return; }
    }
    expect(0);
    __CPROVER_assert(!smallvec_int_push(NULL, 1), "false for NULL");
}

static void insert_one(int kind, usize len, usize i)
{
    struct a_vec a;
    const int value = nondet_int();
    vec_of(&a, kind, len);
    expect(0);
    const _Bool r = smallvec_int_insert(&the_vec, i, value);
    returned();
    if (r) {
        grown(&a, len + 1u);
        for (usize q = 0u; q <= len; q++) {
            __CPROVER_assert(elements()[q] == (q == i ? value : a.old[q < i ? q : q - 1u]),
                             "the value at i, those before it as they were, those after it one further");
        }
    } else {
        refused(&a, len + 1u);
    }
    freed();
}

void harness_smallvec_int_insert(void)
{
    const usize i_any = nondet_usize();
    struct a_vec a;
    EACH_VEC(kind, len) {
        for (usize i = 0u; i <= len; i++) {
            if (nondet_bool()) { insert_one(kind, len, i); return; }
        }
    }
    vec_of(&a, IN_HEAP, 1u);
    expect(0);
    __CPROVER_assert(!smallvec_int_insert(NULL, i_any, 1), "false for NULL");
    __CPROVER_assert(i_any <= 1u || !smallvec_int_insert(&the_vec, i_any, 1), "and past the length");
    returned();
    untouched(&a);
}

static void extend_one(int kind, usize len, _Bool own, usize at, usize count)
{
    struct a_vec a;
    int other[SPILT], from[SPILT];
    vec_of(&a, kind, len);
    for (usize q = 0u; q < SPILT; q++) {
        other[q] = nondet_int();
        from[q] = own && q < len ? a.old[q] : other[q];
    }
    expect(0);
    const _Bool r = smallvec_int_extend(&the_vec, own ? elements() + at : other + at, count);
    returned();
    if (r) {
        grown(&a, len + count);
        kept(&a, len);
        for (usize q = 0u; q < count; q++) {
            __CPROVER_assert(elements()[len + q] == from[at + q], "src's, after them, though they were its own");
        }
    } else {
        refused(&a, len + count);
    }
    freed();
}

void harness_smallvec_int_extend(void)
{
    int other[1];
    const usize count_any = nondet_usize();
    struct a_vec a;
    EACH_VEC(kind, len) {
        for (usize count = 0u; count <= SPILT; count++) {
            if (nondet_bool()) { extend_one(kind, len, 0, 0u, count); return; }
        }
        for (usize at = 0u; at < len; at++) {
            for (usize count = 0u; count <= len - at; count++) {
                if (nondet_bool()) { extend_one(kind, len, 1, at, count); return; }
            }
        }
    }
    vec_of(&a, IN_HEAP, 1u);
    expect(0);
    __CPROVER_assert(!smallvec_int_extend(NULL, other, count_any), "false for a NULL vector");
    __CPROVER_assert(!smallvec_int_extend(&the_vec, NULL, count_any), "and for a NULL src");
    __CPROVER_assert(!smallvec_int_extend(&the_vec, other, CANON_USIZE_MAX), "and where the length would wrap");
    returned();
    untouched(&a);
}

/* ── Taking away ─────────────────────────────────────────────────────── */

static void pop_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    vec_of(&a, kind, len);
    const int cell_was = nondet_int();
    int cell = cell_was;
    int *out = nondet_bool() ? NULL : &cell;
    const _Bool ok = !null && out != NULL && a.len != 0u;
    expect(0);
    const _Bool r = smallvec_int_pop(null ? NULL : &the_vec, out);
    returned();
    __CPROVER_assert(r == ok, "true exactly where there is an element, and a place for it");
    __CPROVER_assert(cell == (ok ? a.old[a.len - 1u] : cell_was), "the last one there");
    if (ok) { a.len--; }
    untouched(&a);
}

void harness_smallvec_int_pop(void)
{
    FOR_EACH_VEC(pop_one)
}

static void remove_one(int kind, usize len, usize i)
{
    struct a_vec a;
    int cell = nondet_int();
    vec_of(&a, kind, len);
    expect(0);
    const _Bool r = smallvec_int_remove(&the_vec, i, &cell);
    returned();
    __CPROVER_assert(r && cell == a.old[i], "the element there");
    __CPROVER_assert(elements() == a.at && the_vec.cap == a.cap && the_vec.len == len - 1u,
                     "one element fewer, in the same place");
    lives(&a);
    for (usize q = 0u; q + 1u < len; q++) {
        __CPROVER_assert(elements()[q] == a.old[q < i ? q : q + 1u],
                         "those before i as they were, those after it one back");
    }
    freed();
}

void harness_smallvec_int_remove(void)
{
    const usize i_any = nondet_usize();
    const int cell_was = nondet_int();
    int cell = cell_was;
    struct a_vec a;
    EACH_VEC(kind, len) {
        for (usize i = 0u; i < len; i++) {
            if (nondet_bool()) { remove_one(kind, len, i); return; }
        }
    }
    vec_of(&a, IN_HEAP, 1u);
    expect(0);
    __CPROVER_assert(!smallvec_int_remove(NULL, i_any, &cell), "false for NULL");
    __CPROVER_assert(!smallvec_int_remove(&the_vec, i_any, NULL), "and for a NULL out");
    __CPROVER_assert(i_any == 0u || !smallvec_int_remove(&the_vec, i_any, &cell), "and at the length or past it");
    returned();
    __CPROVER_assert(cell == cell_was, "nothing written");
    untouched(&a);
}

static void clear_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    vec_of(&a, kind, len);
    expect(0);
    smallvec_int_clear(null ? NULL : &the_vec);
    returned();
    if (!null) { a.len = 0u; }
    untouched(&a);                                     /* no element, and the same place */
    freed();
}

void harness_smallvec_int_clear(void)
{
    FOR_EACH_VEC(clear_one)
}

static void free_one(int kind, usize len, _Bool null)
{
    struct a_vec a;
    vec_of(&a, kind, len);
    Arena *const its = the_vec.arena;
    const usize used = arena_used(&arena);
    expect(0);
    smallvec_int_free(null ? NULL : &the_vec);
    returned();
    if (null) {
        untouched(&a);
    } else {
        __CPROVER_assert(the_vec.len == 0u && the_vec.cap == INSIDE && the_vec.using_inline,
                         "empty, with room for two inside");
        __CPROVER_assert(the_vec.arena == its, "and it spills where it did");
#ifdef CANON_LIFETIME_DEBUG
        __CPROVER_assert(the_vec.lt.id != a.id, "another ID: no borrow of its elements holds");
#endif
        born();
        __CPROVER_assert(__CPROVER_memory_leak == NULL, "its heap block freed");
        smallvec_int_free(&the_vec);                   /* a second one does nothing */
    }
    __CPROVER_assert(arena_used(&arena) == used, "the arena as it was: a reset gives back what it holds");
}

void harness_smallvec_int_free(void)
{
    FOR_EACH_VEC(free_one)
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    struct a_vec a;
    vec_of(&a, IN_HEAP, INSIDE);
    expect(0);
    (void)smallvec_int_push(&the_vec, 1);
    returned();
    __CPROVER_assert(the_vec.using_inline, "false: a small vector never spills");
}
