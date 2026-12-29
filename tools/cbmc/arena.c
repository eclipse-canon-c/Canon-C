/* arena.c -- core/arena.h's twenty-three functions under CBMC, each against
 * what arena.h says it does, for any arena (tools/cbmc/cbmc.py, VERIFY-220).
 *
 * One harness a function, harness_<function>. An arena is any that
 * arena_invariant allows: a capacity from 1 to CANON_ARENA_MAX_SIZE, an
 * offset up to it, any padding_accum, and a buffer malloc gives, at any
 * address modulo 16 (a skew below 16 into its object); with
 * CANON_ARENA_DEBUG any counters, and with CANON_LIFETIME_DEBUG any
 * lifetime token. The Arena is the harness's own, outside its buffer, as
 * arena.h asks. A size is any, an alignment any, a power of two or not.
 * arena_reset_secure's buffer is in an object of 32 bytes, a constant, its
 * capacity up to 32 less the skew: mem_secure_zero runs a loop over the
 * bytes used, which CBMC decides in a second on a constant object.
 *
 * What each does is stated here, from arena.h's words, not its code: an
 * allocation fits exactly when the offset, the padding that aligns the
 * address it starts at and the size come to at most the capacity, as
 * integers; then its block starts at that aligned address, the offset
 * moves past it and padding_accum gains the padding, and otherwise NULL,
 * the arena as it was. A reset empties the arena; a secure reset zeroes
 * every byte used, and no other; a rollback moves the offset to the mark
 * and nothing else; the queries and views give the fields. Under
 * CANON_ARENA_DEBUG an allocation counts itself and raises the peak, and a
 * reset clears both; under CANON_LIFETIME_DEBUG arena_init opens a token
 * and a reset gives it an id that is not REGION_ID_STATIC, where a
 * rollback leaves it.
 *
 * A precondition arena.h checks at run time, by require_msg: a NULL arena
 * or buffer, a capacity of 0 or above CANON_ARENA_MAX_SIZE, an alignment not
 * a power of two, a mark ahead of the offset. Each harness gives those
 * inputs too, and the contract handler here checks that a contract fails
 * exactly where one is broken, ptr.h's and slice.h's among them, and ends
 * the path; a call that returns must have broken none.
 *
 * Two paths: "release", and "debug" (CANON_ARENA_DEBUG,
 * CANON_LIFETIME_DEBUG), which alone has arena_stats: cbmc.py checks the
 * release source has no arena_stats and runs its harness on "debug" alone
 * (VERIFY-220). control_false_claim states something false of arena_alloc,
 * and must fail.
 */
#define CANON_CONTRACT_IMPL
#include "core/arena.h"

#include <stdlib.h>

usize nondet_usize(void);
u64 nondet_u64(void);
_Bool nondet_bool(void);
typedef unsigned __int128 u128;

/* ── The handler, as in memory.c ─────────────────────────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract fails only where a precondition arena.h checks is broken");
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

/* ── Arenas ───────────────────────────────────────────────────────────── */

/* An arena arena_invariant allows, its capacity at most `most` and its
 * buffer in an object of `object` bytes, or of capacity and skew bytes
 * where `object` is 0. */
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

/* The arena as it was before a call. */
static Arena before;

/* Nothing of the arena changed but what `changed` names; each field is
 * checked where it is not named. */
enum { OFFSET = 1, PADDING = 2, COUNTERS = 4, TOKEN = 8 };

static void unchanged_but(const Arena *a, int changed)
{
    __CPROVER_assert(a->buffer == before.buffer && a->capacity == before.capacity,
                     "the buffer and capacity as they were");
    __CPROVER_assert((changed & OFFSET) || a->offset == before.offset, "the offset as it was");
    __CPROVER_assert((changed & PADDING) || a->padding_accum == before.padding_accum,
                     "padding_accum as it was");
#ifdef CANON_ARENA_DEBUG
    __CPROVER_assert((changed & COUNTERS) || (a->alloc_count == before.alloc_count && a->peak == before.peak),
                     "the counters as they were");
#endif
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert((changed & TOKEN) || (a->lt.id == before.lt.id && a->lt.open == before.lt.open),
                     "the lifetime token as it was");
#endif
    (void)changed;
}

/* n is 2^k for a k below 64, and which. */
static _Bool power_of_two(usize n, unsigned *k)
{
    _Bool found = 0;
    for (unsigned s = 0u; s < 64u; s++) {
        if (n == ((usize)1 << s)) { found = 1; *k = s; }
    }
    return found;
}

/* The least padding that aligns addr to 2^k. */
static usize padding_to(usize addr, unsigned k)
{
    const usize below = addr & (((usize)1 << k) - 1u);
    return below == 0u ? 0u : ((usize)1 << k) - below;
}

/* What an allocation of size bytes at alignment 2^k must do: NULL for 0,
 * or where the offset, the padding and the size come to more than the
 * capacity, the arena as it was; else a block at the aligned address, the
 * offset past it, padding_accum gaining the padding. */
static void allocated(const Arena *a, void *p, usize size, unsigned k)
{
    const usize addr = (usize)(uintptr_t)(before.buffer + before.offset);
    const usize pad = padding_to(addr, k);
    const _Bool fits = size > 0u && (u128)before.offset + pad + size <= before.capacity;
    if (!fits) {
        __CPROVER_assert(p == NULL, "NULL for 0, or where the block does not fit");
        unchanged_but(a, 0);
        return;
    }
    __CPROVER_assert(p == before.buffer + before.offset + pad, "the block at the aligned address");
    __CPROVER_assert(((usize)(uintptr_t)p & (((usize)1 << k) - 1u)) == 0u, "aligned");
    __CPROVER_assert(a->offset == before.offset + pad + size, "the offset past the block");
    __CPROVER_assert(a->padding_accum == before.padding_accum + pad, "padding_accum gains the padding");
#ifdef CANON_ARENA_DEBUG
    __CPROVER_assert(a->alloc_count == before.alloc_count + 1u, "the allocation counted");
    __CPROVER_assert(a->peak == (a->offset > before.peak ? a->offset : before.peak), "the peak raised to the offset");
#endif
    unchanged_but(a, OFFSET | PADDING | COUNTERS);
}

/* A default alignment's k. */
static unsigned default_k(void)
{
    unsigned k = 0u;
    __CPROVER_assert(power_of_two(CANON_DEFAULT_ALIGN, &k), "CANON_DEFAULT_ALIGN is a power of two");
    return k;
}

/* ── Initialization and reset ─────────────────────────────────────────── */

void harness_arena_init(void)
{
    Arena a;
    Arena *arena = nondet_bool() ? NULL : &a;
    const usize capacity = nondet_usize();
    const _Bool valid = capacity > 0u && capacity <= CANON_ARENA_MAX_SIZE;
    void *buffer = nondet_bool() ? NULL : malloc(valid ? capacity : 1u);
    __CPROVER_assume(buffer == NULL || __CPROVER_r_ok(buffer, 1));
    expect(arena == NULL || buffer == NULL || !valid);
    arena_init(arena, buffer, capacity);
    returned();
    __CPROVER_assert(a.buffer == (u8 *)buffer && a.capacity == capacity && a.offset == 0u
                     && a.padding_accum == 0u, "the buffer and capacity given, empty");
#ifdef CANON_ARENA_DEBUG
    __CPROVER_assert(a.alloc_count == 0u && a.peak == 0u, "the counters cleared");
#endif
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(a.lt.open && a.lt.id != REGION_ID_STATIC, "a lifetime opened, its id not REGION_ID_STATIC");
#endif
}

static void emptied(const Arena *a)
{
    __CPROVER_assert(a->offset == 0u && a->padding_accum == 0u, "empty, its padding cleared");
#ifdef CANON_ARENA_DEBUG
    __CPROVER_assert(a->alloc_count == 0u && a->peak == 0u, "the counters cleared");
#endif
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(a->lt.id != REGION_ID_STATIC && a->lt.open == before.lt.open,
                     "a new id, not REGION_ID_STATIC; the token as open as it was");
#endif
    unchanged_but(a, OFFSET | PADDING | COUNTERS | TOKEN);
}

void harness_arena_reset(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    before = a;
    Arena *arena = nondet_bool() ? NULL : &a;
    expect(0);
    arena_reset(arena);
    returned();
    if (arena == NULL) {
        unchanged_but(&a, 0);
    } else {
        emptied(&a);
    }
}

void harness_arena_reset_secure(void)
{
    Arena a;
    any_arena(&a, 32u, 32u);
    before = a;
    const usize i = nondet_usize();
    __CPROVER_assume(i < a.capacity);
    const u8 was = a.buffer[i];
    Arena *arena = nondet_bool() ? NULL : &a;
    expect(0);
    arena_reset_secure(arena);
    returned();
    if (arena == NULL || before.offset == 0u) {
        /* of an empty arena, the lifetime alone is a new one (VERIFY-385) */
        unchanged_but(&a, arena == NULL ? 0 : TOKEN);
#ifdef CANON_LIFETIME_DEBUG
        __CPROVER_assert(arena == NULL || (a.lt.id != REGION_ID_STATIC && a.lt.open == before.lt.open),
                         "an empty arena's id new, not REGION_ID_STATIC; its token as open as it was");
#endif
        __CPROVER_assert(a.buffer[i] == was, "no byte written for NULL or an empty arena");
    } else {
        emptied(&a);
        __CPROVER_assert(i < before.offset ? a.buffer[i] == 0u : a.buffer[i] == was,
                         "each byte used zeroed, each other as it was");
    }
}

/* ── Allocation ───────────────────────────────────────────────────────── */

void harness_arena_alloc(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    before = a;
    Arena *arena = nondet_bool() ? NULL : &a;
    const usize size = nondet_usize();
    expect(arena == NULL);
    void *p = arena_alloc(arena, size);
    returned();
    allocated(&a, p, size, default_k());
}

void harness_arena_alloc_aligned(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    before = a;
    Arena *arena = nondet_bool() ? NULL : &a;
    const usize size = nondet_usize(), alignment = nondet_usize();
    unsigned k = 0u;
    const _Bool pow2 = power_of_two(alignment, &k);
    expect(arena == NULL || !pow2);
    void *p = arena_alloc_aligned(arena, size, alignment);
    returned();
    allocated(&a, p, size, k);
}

/* The block's bytes 0, the arena's other bytes as they were. */
static void zeroed(const Arena *a, const u8 *p, usize size, usize i, u8 was)
{
    if (p != NULL && i >= (usize)(p - before.buffer) && i < (usize)(p - before.buffer) + size) {
        __CPROVER_assert(a->buffer[i] == 0u, "each byte of the block 0");
    } else {
        __CPROVER_assert(a->buffer[i] == was, "each other byte as it was");
    }
}

void harness_arena_alloc_zero(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    before = a;
    const usize size = nondet_usize(), i = nondet_usize();
    __CPROVER_assume(i < a.capacity);
    const u8 was = a.buffer[i];
    Arena *arena = nondet_bool() ? NULL : &a;
    expect(arena == NULL);
    u8 *p = arena_alloc_zero(arena, size);
    returned();
    allocated(&a, p, size, default_k());
    zeroed(&a, p, size, i, was);
}

void harness_arena_alloc_aligned_zero(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    before = a;
    const usize size = nondet_usize(), alignment = nondet_usize(), i = nondet_usize();
    __CPROVER_assume(i < a.capacity);
    const u8 was = a.buffer[i];
    unsigned k = 0u;
    const _Bool pow2 = power_of_two(alignment, &k);
    Arena *arena = nondet_bool() ? NULL : &a;
    expect(arena == NULL || !pow2);
    u8 *p = arena_alloc_aligned_zero(arena, size, alignment);
    returned();
    allocated(&a, p, size, k);
    zeroed(&a, p, size, i, was);
}

void harness_arena_try_alloc(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    before = a;
    void *slot = (void *)&slot;
    void **out = nondet_bool() ? NULL : &slot;
    Arena *arena = nondet_bool() ? NULL : &a;
    const usize size = nondet_usize();
    expect(arena == NULL);
    const _Bool r = arena_try_alloc(arena, size, out);
    returned();
    void *p = out != NULL ? *out : NULL;
    if (out != NULL) {
        allocated(&a, p, size, default_k());
        __CPROVER_assert(r == (p != NULL), "true exactly when a block was stored");
    } else {
        __CPROVER_assert(!r, "false for a NULL out");
    }
}

void harness_arena_try_alloc_aligned(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    before = a;
    void *slot = (void *)&slot;
    void **out = nondet_bool() ? NULL : &slot;
    const usize size = nondet_usize(), alignment = nondet_usize();
    unsigned k = 0u;
    const _Bool pow2 = power_of_two(alignment, &k);
    Arena *arena = nondet_bool() ? NULL : &a;
    expect(arena == NULL || !pow2);
    const _Bool r = arena_try_alloc_aligned(arena, size, alignment, out);
    returned();
    void *p = out != NULL ? *out : NULL;
    if (out != NULL) {
        allocated(&a, p, size, k);
        __CPROVER_assert(r == (p != NULL), "true exactly when a block was stored");
    } else {
        __CPROVER_assert(!r, "false for a NULL out");
    }
}

/* ── Queries, rollback and views ──────────────────────────────────────── */

void harness_arena_capacity(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    const Arena *arena = nondet_bool() ? NULL : &a;
    expect(0);
    const usize r = arena_capacity(arena);
    returned();
    __CPROVER_assert(r == (arena != NULL ? a.capacity : 0u), "the capacity, 0 for NULL");
}

void harness_arena_remaining(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    const Arena *arena = nondet_bool() ? NULL : &a;
    expect(0);
    const usize r = arena_remaining(arena);
    returned();
    __CPROVER_assert(r == (arena != NULL ? a.capacity - a.offset : 0u), "the bytes left, 0 for NULL");
}

void harness_arena_used(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    const Arena *arena = nondet_bool() ? NULL : &a;
    expect(0);
    const usize r = arena_used(arena);
    returned();
    __CPROVER_assert(r == (arena != NULL ? a.offset : 0u), "the offset, 0 for NULL");
}

void harness_arena_is_empty(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    const Arena *arena = nondet_bool() ? NULL : &a;
    expect(0);
    const _Bool r = arena_is_empty(arena);
    returned();
    __CPROVER_assert(r == (arena == NULL || a.offset == 0u), "true for NULL and for nothing used");
}

void harness_arena_is_full(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    const Arena *arena = nondet_bool() ? NULL : &a;
    expect(0);
    const _Bool r = arena_is_full(arena);
    returned();
    __CPROVER_assert(r == (arena == NULL || a.offset == a.capacity), "true for NULL and for nothing left");
}

void harness_arena_mark(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    const Arena *arena = nondet_bool() ? NULL : &a;
    expect(0);
    const ArenaMark r = arena_mark(arena);
    returned();
    __CPROVER_assert(r == (arena != NULL ? a.offset : 0u), "the offset, 0 for NULL");
}

void harness_arena_reset_to(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    before = a;
    Arena *arena = nondet_bool() ? NULL : &a;
    const ArenaMark mark = nondet_usize();
    expect(arena != NULL && mark > a.offset);
    arena_reset_to(arena, mark);
    returned();
    if (arena == NULL) {
        unchanged_but(&a, 0);
    } else {
        __CPROVER_assert(a.offset == mark, "the offset at the mark");
        unchanged_but(&a, OFFSET);
    }
}

void harness_arena_as_bytes(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    Arena *arena = nondet_bool() ? NULL : &a;
    expect(arena == NULL);
    const bytes_t r = arena_as_bytes(arena);
    returned();
    __CPROVER_assert(r.ptr == a.buffer && r.len == a.offset, "the bytes used, from the buffer");
}

void harness_arena_as_cbytes(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    const Arena *arena = nondet_bool() ? NULL : &a;
    expect(arena == NULL);
    const cbytes_t r = arena_as_cbytes(arena);
    returned();
    __CPROVER_assert(r.ptr == a.buffer && r.len == a.offset, "the bytes used, from the buffer");
}

void harness_arena_buffer_bytes(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    Arena *arena = nondet_bool() ? NULL : &a;
    expect(arena == NULL);
    const bytes_t r = arena_buffer_bytes(arena);
    returned();
    __CPROVER_assert(r.ptr == a.buffer && r.len == a.capacity, "the whole buffer");
}

void harness_arena_buffer_cbytes(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    const Arena *arena = nondet_bool() ? NULL : &a;
    expect(arena == NULL);
    const cbytes_t r = arena_buffer_cbytes(arena);
    returned();
    __CPROVER_assert(r.ptr == a.buffer && r.len == a.capacity, "the whole buffer");
}

void harness_arena_free_bytes(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    Arena *arena = nondet_bool() ? NULL : &a;
    expect(arena == NULL);
    const bytes_t r = arena_free_bytes(arena);
    returned();
    if (a.offset == a.capacity) {
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty for a full arena");
    } else {
        __CPROVER_assert(r.ptr == a.buffer + a.offset && r.len == a.capacity - a.offset, "the bytes left");
    }
}

void harness_arena_free_cbytes(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    const Arena *arena = nondet_bool() ? NULL : &a;
    expect(arena == NULL);
    const cbytes_t r = arena_free_cbytes(arena);
    returned();
    if (a.offset == a.capacity) {
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty for a full arena");
    } else {
        __CPROVER_assert(r.ptr == a.buffer + a.offset && r.len == a.capacity - a.offset, "the bytes left");
    }
}

#ifdef CANON_ARENA_DEBUG
void harness_arena_stats(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    const Arena *arena = nondet_bool() ? NULL : &a;
    expect(0);
    const ArenaStats s = arena_stats(arena);
    returned();
    if (arena == NULL) {
        __CPROVER_assert(s.used == 0u && s.remaining == 0u && s.capacity == 0u && s.peak == 0u
                         && s.alloc_count == 0u, "zeros for NULL");
    } else {
        __CPROVER_assert(s.used == a.offset && s.remaining == a.capacity - a.offset
                         && s.capacity == a.capacity && s.peak == a.peak
                         && s.alloc_count == a.alloc_count, "the fields");
    }
}
#endif

void control_false_claim(void)
{
    Arena a;
    any_arena(&a, CANON_ARENA_MAX_SIZE, 0u);
    expect(0);
    void *p = arena_alloc(&a, 1u);
    returned();
    __CPROVER_assert(p != NULL, "false: a byte always fits");
}
