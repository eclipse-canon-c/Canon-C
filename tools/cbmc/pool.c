/* pool.c -- core/pool.h's twenty-one functions under CBMC, each against
 * what pool.h says it does, for any pool of up to 32 slots of up to 512
 * bytes pool_init makes (tools/cbmc/cbmc.py, VERIFY-221).
 *
 * One harness a function, harness_<function>. harness_pool_init checks
 * pool_init on any arena arena_invariant allows, its buffer at any address
 * modulo 16, for object sizes up to 512 bytes and counts up to 32, and for
 * any where either is above CANON_ARENA_MAX_SIZE, which never fits: it
 * succeeds exactly when the size rounded up to CANON_DEFAULT_ALIGN, times
 * the count, fits after the arena's padding, as integers, the rounding
 * and the product as memory.h's mem_align and checked.h's checked_mul give
 * them; then the pool's region starts at the aligned address the padding
 * gives, its slots of that rounded size, at most CANON_USIZE_MAX over it,
 * the bound WP leaves (VERIFY-039 G5), the arena's offset at its end; and
 * a failure leaves the pool and the arena as they were. The other
 * harnesses take any pool such a call makes, of up to 32 slots of up to
 * 512 bytes: its slot size a multiple of CANON_DEFAULT_ALIGN, its region
 * at an aligned address and inside the arena, any number of its slots
 * handed out (an allocation changes nothing else), and the arena's offset
 * anywhere: at the region's end or after it, with other allocations there,
 * or before it, the arena reset or rolled back and the region gone.
 *
 * What each does is stated here, from pool.h's words, not its code: an
 * allocation hands out the next slot, at the region's start plus the slots
 * before it, or NULL for a full pool, the pool as it was; a zeroing one's
 * slot is 0 and every other byte as it was; a try with a NULL out still
 * counts its slot; pool_get the slot at an index, NULL past the slots
 * handed out; the queries and views give the fields and the bytes they
 * say. A reset empties the pool and leaves the arena as it was, its
 * offset and what lies after the region among it; a secure one zeroes
 * every byte of the region first, and no other (VERIFY-385). Under
 * CANON_LIFETIME_DEBUG pool_init opens a token and a reset restamps it,
 * each drawing the next id of lifetime.h's generator, the one lifetime.c
 * states (VERIFY-384), never REGION_ID_STATIC.
 *
 * A precondition pool.h checks at run time, by require_msg: a NULL pool or
 * arena, a size or count of 0, and a region that the arena no longer holds,
 * in each function that would hand out, show or clear its bytes
 * (VERIFY-385). Each harness gives those inputs too, and the contract
 * handler here checks that a contract fails exactly where one is broken,
 * ptr.h's and slice.h's among them, and ends the path.
 * pool_reset_secure's arena is in an object of 80 bytes, a constant, its
 * capacity up to 64: mem_secure_zero runs a loop over the region's bytes.
 *
 * Two paths: "release", and "debug" (CANON_ARENA_DEBUG,
 * CANON_LIFETIME_DEBUG). control_false_claim states something false of
 * pool_alloc, and must fail.
 */
#define CANON_CONTRACT_IMPL
#include "core/pool.h"

#include <stdlib.h>

usize nondet_usize(void);
u64 nondet_u64(void);
_Bool nondet_bool(void);
typedef unsigned __int128 u128;

#define ALIGN ((usize)CANON_DEFAULT_ALIGN)

/* A pool's slots: up to SLOTS_MOST of up to SLOT_MOST bytes, the bounds
 * harness_pool_init takes below CANON_ARENA_MAX_SIZE. ptr.h's ptr_elem,
 * which hands each slot out, divides by the slot size, which MiniSat
 * decides in seconds at these sizes (VERIFY-221 measured). */
#define SLOT_MOST  ((usize)512)
#define SLOTS_MOST ((usize)32)

/* ── The handler, as in memory.c and arena.c ─────────────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract fails only where a precondition pool.h checks is broken");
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

/* ── Arenas and pools ─────────────────────────────────────────────────── */

static Arena arena_;
static Pool pool_;
static Arena arena_was;
static Pool pool_was;

/* An arena arena_invariant allows, as in arena.c: its capacity at most
 * `most`, its buffer at a skew below 16 into an object of `object` bytes,
 * or of capacity and skew bytes where `object` is 0. */
static void any_arena(Arena *a, usize most, usize object)
{
    const usize capacity = nondet_usize(), skew = nondet_usize();
    __CPROVER_assume(capacity > 0u && capacity <= most && skew < 16u);
    __CPROVER_assume(object == 0u || capacity <= object - skew);
    u8 *obj = malloc(object != 0u ? object : capacity + skew);
    __CPROVER_assume(obj != NULL);
    a->buffer = obj + skew;
    a->capacity = capacity;
    a->offset = nondet_usize();
    __CPROVER_assume(a->offset <= capacity);
    a->padding_accum = nondet_usize();
#ifdef CANON_ARENA_DEBUG
    a->alloc_count = nondet_usize();
    a->peak = nondet_usize();
#endif
#ifdef CANON_LIFETIME_DEBUG
    a->lt.id = nondet_u64();
    a->lt.open = nondet_bool();
#endif
}

static usize address(const u8 *p) { return (usize)(uintptr_t)p; }

/* Any pool pool_init makes on any arena, any of its slots handed out, and
 * the arena's offset anywhere. */
static void any_pool(usize most, usize object)
{
    any_arena(&arena_, most, object);
    const usize size = nondet_usize(), count = nondet_usize(), base = nondet_usize();
    __CPROVER_assume(size > 0u && size % ALIGN == 0u && size <= SLOT_MOST);
    __CPROVER_assume(count > 0u && count <= SLOTS_MOST);
    __CPROVER_assume(base <= arena_.capacity && address(arena_.buffer + base) % ALIGN == 0u);
    pool_.arena = &arena_;
    pool_.object_size = size;
    pool_.capacity = count;
    pool_.used = nondet_usize();
    __CPROVER_assume(pool_.used <= count);
    pool_.base_mark = base;
    /* The product is the pool's own fields', as pool.h's code reads them. */
    pool_.end_mark = base + pool_.object_size * pool_.capacity;
    __CPROVER_assume(pool_.end_mark <= arena_.capacity);
#ifdef CANON_LIFETIME_DEBUG
    pool_.lt.id = nondet_u64();
    pool_.lt.open = 1;
    __CPROVER_assume(pool_.lt.id != REGION_ID_STATIC);
#endif
    arena_.offset = nondet_usize();
    __CPROVER_assume(arena_.offset <= arena_.capacity);
}

/* The arena no longer holds the pool's region, or not all of it. */
static _Bool gone(void)
{
    return arena_.offset < pool_.end_mark;
}

/* The slot at index i. */
static u8 *slot(usize i)
{
    return arena_.buffer + pool_.base_mark + i * pool_.object_size;
}

static void pool_as_was(void)
{
    __CPROVER_assert(pool_.arena == pool_was.arena && pool_.object_size == pool_was.object_size
                     && pool_.capacity == pool_was.capacity && pool_.base_mark == pool_was.base_mark
                     && pool_.end_mark == pool_was.end_mark, "the pool's fields but used as they were");
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(pool_.lt.open == pool_was.lt.open, "the token as open as it was");
#endif
}

/* The token's id as it was: only a reset draws one. */
static void id_as_was(void)
{
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(pool_.lt.id == pool_was.lt.id, "the token's id as it was");
#endif
}

static void arena_as_was(void)
{
    __CPROVER_assert(arena_.buffer == arena_was.buffer && arena_.capacity == arena_was.capacity
                     && arena_.offset == arena_was.offset && arena_.padding_accum == arena_was.padding_accum,
                     "the arena as it was");
}

/* ── Lifetime ids, under CANON_LIFETIME_DEBUG ─────────────────────────── */

#ifdef CANON_LIFETIME_DEBUG
/* Is id the one lifetime.h's generator gives next after `last`, as
 * lifetime.c states it (VERIFY-384): the lower half one more, the upper
 * half the same, but where the count carries; never REGION_ID_STATIC. Of
 * ~REGION_ID_STATIC, the guard's, it says no more. */
static _Bool next_id(region_id_t last, region_id_t id)
{
    if (last == ~REGION_ID_STATIC || id == ~REGION_ID_STATIC) {
        return true;
    }
    return id != REGION_ID_STATIC && (u32)id == (u32)(last + 1u) && ((u32)id == 0u || id >> 32 == last >> 32);
}

static region_id_t last_;
#endif

/* Before a call that draws an id: the last one drawn before it. */
static void before_draw(void)
{
#ifdef CANON_LIFETIME_DEBUG
    last_ = canon_lifetime_next_id_();
#endif
}

/* The pool's id after it: the generator's next. */
static void drawn(void)
{
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(next_id(last_, pool_.lt.id), "an id drawn, the generator's next, never REGION_ID_STATIC");
#endif
}

/* ── Initialization ───────────────────────────────────────────────────── */

void harness_pool_init(void)
{
    any_arena(&arena_, CANON_ARENA_MAX_SIZE, 0u);
    arena_was = arena_;
    /* The pool before the call: any fields. */
    pool_.arena = (Arena *)(uintptr_t)nondet_u64();
    pool_.object_size = nondet_usize();
    pool_.capacity = nondet_usize();
    pool_.used = nondet_usize();
    pool_.base_mark = nondet_usize();
    pool_.end_mark = nondet_usize();
    pool_was = pool_;
    Pool *pool = nondet_bool() ? NULL : &pool_;
    Arena *arena = nondet_bool() ? NULL : &arena_;
    /* Any size and count where either is above CANON_ARENA_MAX_SIZE, and
     * so never fits, the product's overflow among them; below that, sizes
     * up to 512 bytes and counts up to 32, where MiniSat decides the
     * product in seconds (VERIFY-221 measured). */
    const usize object_size = nondet_usize(), max_objects = nondet_usize();
    __CPROVER_assume((object_size <= SLOT_MOST && max_objects <= SLOTS_MOST)
                     || object_size > CANON_ARENA_MAX_SIZE || max_objects > CANON_ARENA_MAX_SIZE);
    expect(pool == NULL || arena == NULL || object_size == 0u || max_objects == 0u);
    before_draw();
    const _Bool ok = pool_init(pool, arena, object_size, max_objects);
    returned();
    /* The slot size and the slots' bytes as memory.h's mem_align and
     * checked.h's checked_mul give them, which VERIFY-219 and VERIFY-215
     * check, and the padding that aligns the arena's next address. */
    const usize rounded = object_size > 0u ? mem_align(object_size) : 0u;
    usize needed = 0u;
    const _Bool counted = rounded != CANON_USIZE_MAX && checked_mul(rounded, max_objects, &needed);
    const usize at = address(arena_was.buffer + arena_was.offset);
    const usize pad = (ALIGN - at % ALIGN) % ALIGN;
    const _Bool fits = counted && arena_was.offset + pad <= arena_was.capacity
                       && needed <= arena_was.capacity - arena_was.offset - pad;
    __CPROVER_assert(ok == fits, "true exactly when the rounded slots fit after the arena's padding");
    if (!ok) {
        __CPROVER_assert(pool_.arena == pool_was.arena && pool_.object_size == pool_was.object_size
                         && pool_.capacity == pool_was.capacity && pool_.used == pool_was.used
                         && pool_.base_mark == pool_was.base_mark && pool_.end_mark == pool_was.end_mark,
                         "a failure leaves the pool as it was");
        arena_as_was();
        return;
    }
    __CPROVER_assert(pool_.arena == &arena_ && pool_.object_size == rounded && pool_.capacity == max_objects
                     && pool_.used == 0u, "the arena given, slots of the rounded size, as many as asked, none used");
    /* pool_invariant's conjunct WP leaves unproved, pool.h's own residual
     * (VERIFY-039 G5): implied by checked_mul's result, and stated. */
    __CPROVER_assert(pool_.capacity <= CANON_USIZE_MAX / pool_.object_size, "the division bound");
    __CPROVER_assert(pool_.base_mark == arena_was.offset + pad
                     && address(arena_.buffer + pool_.base_mark) % ALIGN == 0u,
                     "the region at the aligned address after the arena's padding");
    __CPROVER_assert(pool_.end_mark == pool_.base_mark + needed && arena_.offset == pool_.end_mark,
                     "the region's end its start and the slots, the arena's offset there");
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(pool_.lt.open, "a lifetime opened");
#endif
    drawn();
}

/* ── Allocation and index access ──────────────────────────────────────── */

/* What an allocation must do: the next slot, or NULL for a full pool. */
static void allocated(void *p)
{
    if (pool_was.used >= pool_was.capacity) {
        __CPROVER_assert(p == NULL && pool_.used == pool_was.used, "NULL for a full pool, the pool as it was");
    } else {
        __CPROVER_assert(p == slot(pool_was.used) && pool_.used == pool_was.used + 1u,
                         "the next slot, at the region's start and the slots before it");
    }
    pool_as_was();
    id_as_was();
    arena_as_was();
}

/* With out NULL, what pool_try_alloc and pool_try_alloc_zero must do: the
 * slot still handed out and counted, the rest as it was; pool.h states no
 * slot's bytes then. */
static void counted(_Bool r)
{
    __CPROVER_assert(pool_.used == pool_was.used + (r ? 1u : 0u), "the slot counted, with no pointer back");
    pool_as_was();
    id_as_was();
    arena_as_was();
}

/* The slot's bytes 0, the arena's other bytes as they were. */
static void zeroed(const u8 *p, usize i, u8 was)
{
    const u8 *b = arena_.buffer;
    if (p != NULL && i >= (usize)(p - b) && i < (usize)(p - b) + pool_.object_size) {
        __CPROVER_assert(b[i] == 0u, "each byte of the slot 0");
    } else {
        __CPROVER_assert(b[i] == was, "each other byte as it was");
    }
}

/* A pool before a call, and a byte of its arena's buffer. */
static usize byte_i;
static u8 byte_was;

static void before_call(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    pool_was = pool_;
    arena_was = arena_;
    byte_i = nondet_usize();
    __CPROVER_assume(byte_i < arena_.capacity);
    byte_was = arena_.buffer[byte_i];
}

void harness_pool_alloc(void)
{
    before_call();
    if (nondet_bool()) {
        expect(1);
        (void)pool_alloc(NULL);
        returned();
        return;
    }
    expect(pool_.used < pool_.capacity && gone());
    void *p = pool_alloc(&pool_);
    returned();
    allocated(p);
}

void harness_pool_alloc_zero(void)
{
    before_call();
    if (nondet_bool()) {
        expect(1);
        (void)pool_alloc_zero(NULL);
        returned();
        return;
    }
    expect(pool_.used < pool_.capacity && gone());
    u8 *p = pool_alloc_zero(&pool_);
    returned();
    allocated(p);
    zeroed(p, byte_i, byte_was);
}

void harness_pool_try_alloc(void)
{
    before_call();
    void *place = (void *)&place;
    void **out = nondet_bool() ? NULL : &place;
    if (nondet_bool()) {
        expect(1);
        (void)pool_try_alloc(NULL, out);
        returned();
        return;
    }
    expect(pool_.used < pool_.capacity && gone());
    const _Bool r = pool_try_alloc(&pool_, out);
    returned();
    __CPROVER_assert(r == (pool_was.used < pool_was.capacity), "true exactly when a slot was handed out");
    if (out != NULL) {
        allocated(*out);
    } else {
        counted(r);
    }
}

void harness_pool_try_alloc_zero(void)
{
    before_call();
    void *place = (void *)&place;
    void **out = nondet_bool() ? NULL : &place;
    if (nondet_bool()) {
        expect(1);
        (void)pool_try_alloc_zero(NULL, out);
        returned();
        return;
    }
    expect(pool_.used < pool_.capacity && gone());
    const _Bool r = pool_try_alloc_zero(&pool_, out);
    returned();
    __CPROVER_assert(r == (pool_was.used < pool_was.capacity), "true exactly when a slot was handed out");
    if (out != NULL) {
        allocated(*out);
        zeroed(*out, byte_i, byte_was);
    } else {
        counted(r);
    }
}

void harness_pool_get(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    pool_was = pool_;
    arena_was = arena_;
    const usize i = nondet_usize();
    expect(0);
    if (nondet_bool()) {
        void *p = pool_get(NULL, i);
        returned();
        __CPROVER_assert(p == NULL, "NULL for NULL");
    } else {
        expect(i < pool_.used && gone());
        void *p = pool_get(&pool_, i);
        returned();
        __CPROVER_assert(p == (i < pool_.used ? slot(i) : NULL), "the slot at the index, NULL past the slots handed out");
    }
    __CPROVER_assert(pool_.used == pool_was.used, "no slot handed out");
    pool_as_was();
    id_as_was();
    arena_as_was();
}

void harness_pool_get_const(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    pool_was = pool_;
    arena_was = arena_;
    const usize i = nondet_usize();
    expect(0);
    if (nondet_bool()) {
        const void *p = pool_get_const(NULL, i);
        returned();
        __CPROVER_assert(p == NULL, "NULL for NULL");
    } else {
        expect(i < pool_.used && gone());
        const void *p = pool_get_const(&pool_, i);
        returned();
        __CPROVER_assert(p == (i < pool_.used ? slot(i) : NULL), "the slot at the index, NULL past the slots handed out");
    }
    __CPROVER_assert(pool_.used == pool_was.used, "no slot handed out");
    pool_as_was();
    id_as_was();
    arena_as_was();
}

/* ── Queries and views ────────────────────────────────────────────────── */

void harness_pool_used(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    expect(0);
    if (nondet_bool()) {
        const usize r = pool_used(NULL);
        returned();
        __CPROVER_assert(r == 0u, "0 for NULL");
    } else {
        const usize r = pool_used(&pool_);
        returned();
        __CPROVER_assert(r == (pool_.used), "the slots handed out");
    }
}

void harness_pool_capacity(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    expect(0);
    if (nondet_bool()) {
        const usize r = pool_capacity(NULL);
        returned();
        __CPROVER_assert(r == 0u, "0 for NULL");
    } else {
        const usize r = pool_capacity(&pool_);
        returned();
        __CPROVER_assert(r == (pool_.capacity), "the slots");
    }
}

void harness_pool_remaining(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    expect(0);
    if (nondet_bool()) {
        const usize r = pool_remaining(NULL);
        returned();
        __CPROVER_assert(r == 0u, "0 for NULL");
    } else {
        const usize r = pool_remaining(&pool_);
        returned();
        __CPROVER_assert(r == (pool_.capacity - pool_.used), "the slots left");
    }
}

void harness_pool_is_full(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    expect(0);
    if (nondet_bool()) {
        const _Bool r = pool_is_full(NULL);
        returned();
        __CPROVER_assert(r == 1, "true for NULL");
    } else {
        const _Bool r = pool_is_full(&pool_);
        returned();
        __CPROVER_assert(r == (pool_.used == pool_.capacity), "true for no slot left");
    }
}

void harness_pool_is_empty(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    expect(0);
    if (nondet_bool()) {
        const _Bool r = pool_is_empty(NULL);
        returned();
        __CPROVER_assert(r == 1, "true for NULL");
    } else {
        const _Bool r = pool_is_empty(&pool_);
        returned();
        __CPROVER_assert(r == (pool_.used == 0u), "true for no slot handed out");
    }
}

void harness_pool_object_size(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    expect(0);
    if (nondet_bool()) {
        const usize r = pool_object_size(NULL);
        returned();
        __CPROVER_assert(r == 0u, "0 for NULL");
    } else {
        const usize r = pool_object_size(&pool_);
        returned();
        __CPROVER_assert(r == (pool_.object_size), "the slot size");
    }
}

void harness_pool_memory_used(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    expect(0);
    if (nondet_bool()) {
        const usize r = pool_memory_used(NULL);
        returned();
        __CPROVER_assert(r == 0u, "0 for NULL");
    } else {
        const usize r = pool_memory_used(&pool_);
        returned();
        __CPROVER_assert(r == (pool_.object_size * pool_.used), "the slot size times the slots handed out");
    }
}

void harness_pool_memory_reserved(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    expect(0);
    if (nondet_bool()) {
        const usize r = pool_memory_reserved(NULL);
        returned();
        __CPROVER_assert(r == 0u, "0 for NULL");
    } else {
        const usize r = pool_memory_reserved(&pool_);
        returned();
        __CPROVER_assert(r == (pool_.end_mark - pool_.base_mark), "the region's bytes");
    }
}

void harness_pool_as_bytes(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    const _Bool none = nondet_bool();
    expect(!none && pool_.used > 0u && gone());
    const bytes_t r = pool_as_bytes(none ? NULL : &pool_);
    returned();
    if (none || pool_.used == 0u) {
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty for NULL and for no slot handed out");
    } else {
        __CPROVER_assert(r.ptr == slot(0u) && r.len == pool_.object_size * pool_.used, "the bytes handed out");
    }
}

void harness_pool_as_cbytes(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    const _Bool none = nondet_bool();
    expect(!none && pool_.used > 0u && gone());
    const cbytes_t r = pool_as_cbytes(none ? NULL : &pool_);
    returned();
    if (none || pool_.used == 0u) {
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty for NULL and for no slot handed out");
    } else {
        __CPROVER_assert(r.ptr == slot(0u) && r.len == pool_.object_size * pool_.used, "the bytes handed out");
    }
}

void harness_pool_reserved_bytes(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    expect(0);
    if (nondet_bool()) {
        const bytes_t r = pool_reserved_bytes(NULL);
        returned();
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty for NULL");
    } else {
        expect(gone());
        const bytes_t r = pool_reserved_bytes(&pool_);
        returned();
        __CPROVER_assert(r.ptr == slot(0u) && r.len == pool_.end_mark - pool_.base_mark, "the region");
    }
}

void harness_pool_reserved_cbytes(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    expect(0);
    if (nondet_bool()) {
        const cbytes_t r = pool_reserved_cbytes(NULL);
        returned();
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty for NULL");
    } else {
        expect(gone());
        const cbytes_t r = pool_reserved_cbytes(&pool_);
        returned();
        __CPROVER_assert(r.ptr == slot(0u) && r.len == pool_.end_mark - pool_.base_mark, "the region");
    }
}

/* ── Reset ────────────────────────────────────────────────────────────── */

/* What a reset must do: no slot handed out, the arena and the rest of the
 * pool as they were, and an id drawn. */
static void emptied(void)
{
    __CPROVER_assert(pool_.used == 0u, "no slot handed out");
    arena_as_was();
    pool_as_was();
    drawn();
}

void harness_pool_reset(void)
{
    before_call();
    expect(0);
    if (nondet_bool()) {
        pool_reset(NULL);
        returned();
        __CPROVER_assert(pool_.used == pool_was.used, "nothing for NULL");
        arena_as_was();
    } else {
        expect(gone());
        before_draw();
        pool_reset(&pool_);
        returned();
        emptied();
        __CPROVER_assert(arena_.buffer[byte_i] == byte_was, "each byte as it was");
    }
}

void harness_pool_reset_secure(void)
{
    any_pool(64u, 80u);
    pool_was = pool_;
    arena_was = arena_;
    const usize i = nondet_usize();
    __CPROVER_assume(i < arena_.capacity);
    const u8 was = arena_.buffer[i];
    expect(0);
    if (nondet_bool()) {
        pool_reset_secure(NULL);
        returned();
        __CPROVER_assert(pool_.used == pool_was.used && arena_.buffer[i] == was, "nothing for NULL");
        arena_as_was();
        return;
    }
    expect(gone());
    before_draw();
    pool_reset_secure(&pool_);
    returned();
    emptied();
    __CPROVER_assert(i >= pool_.base_mark && i < pool_.end_mark ? arena_.buffer[i] == 0u : arena_.buffer[i] == was,
                     "each byte of the region zeroed, each other as it was");
}

void control_false_claim(void)
{
    any_pool(CANON_ARENA_MAX_SIZE, 0u);
    expect(pool_.used < pool_.capacity && gone());
    void *p = pool_alloc(&pool_);
    returned();
    __CPROVER_assert(p != NULL, "false: a pool always has a slot left");
}
