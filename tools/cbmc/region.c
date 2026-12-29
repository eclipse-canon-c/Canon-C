/* region.c -- core/region.h's twelve functions under CBMC, each against
 * what region.h says it does, for any Region its invariant allows
 * (tools/cbmc/cbmc.py, VERIFY-222).
 *
 * One harness a function, harness_<function>. A Region here is any its
 * invariant allows: any id, open or closed, no arena or one
 * arena_invariant allows (as in arena.c), a parent of NULL or another
 * Region, and up to REGION_MAX_CLEANUP hooks, each slot empty or holding
 * one of two hooks with any context, an integer converted to a pointer:
 * one records its context, the other records it and stores another arena
 * in the Region's, which region_end's note allows; and, for region_end, one
 * slot may hold a third, which records its context and registers a hook
 * more. region_end calls each hook found below num_hooks, last first, with
 * its context, the one registered meanwhile right after the hook that
 * registered it (VERIFY-385), and clears each one's slot; resets the arena
 * attached when it was called, whatever a hook
 * stores, as arena.h says arena_reset does; and leaves the Region closed,
 * with no hook and no arena, its id kept. region_begin opens a Region, its
 * id its address, or under CANON_LIFETIME_DEBUG the generator's next
 * (OWN-004); region_attach_arena, region_register and
 * region_set_parent change what they say and nothing else; the queries
 * give the fields, or what each says for NULL; lifetime_assert_valid and
 * the region_assert_ pair accept exactly the borrows they say are valid.
 *
 * Each harness sets a contract handler that checks that a contract fails
 * only where the harness broke a precondition region.h checks, and ends
 * the path there; a call that returns must have broken none, as in
 * memory.c, arena.c and pool.c. Five paths: "default"; "ndebug" (NDEBUG),
 * where region_assert_open and region_assert_borrow_valid check nothing;
 * "strict" (NDEBUG and CANON_STRICT), where they check again; "no_parent"
 * (CANON_NO_REGION_PARENT), where region_set_parent is absent and
 * region_has_parent is false; and "debug" (CANON_ARENA_DEBUG and
 * CANON_LIFETIME_DEBUG), where region_begin draws the Region's id from
 * lifetime.h's generator, and region_end's reset clears the arena's
 * counters too and draws the arena's, each the next one, as lifetime.c
 * states it (VERIFY-384). The control: a false claim, which CBMC must
 * refute on each path.
 */

#include "core/region.h"
#include <stdint.h>
#include <stdlib.h>

usize nondet_usize(void);
u64 nondet_u64(void);
_Bool nondet_bool(void);
unsigned nondet_unsigned(void);

/* region_assert_open and region_assert_borrow_valid check, as ensure_msg
 * does: unless NDEBUG is defined, or always with CANON_STRICT. */
#if defined(CANON_STRICT) || !defined(NDEBUG)
#define ENSURES 1
#else
#define ENSURES 0
#endif

/* ── The handler, as in memory.c, arena.c and pool.c ─────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract fails only where a precondition region.h checks is broken");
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

static Arena arena_, other_;
static Arena arena_was, other_was;

/* An arena arena_invariant allows, as in arena.c: its capacity at most
 * CANON_ARENA_MAX_SIZE, its buffer at a skew below 16 into its object. */
static void any_arena(Arena *a)
{
    const usize capacity = nondet_usize(), skew = nondet_usize();
    __CPROVER_assume(capacity > 0u && capacity <= CANON_ARENA_MAX_SIZE && skew < 16u);
    u8 *obj = malloc(capacity + skew);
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

/* The arena as it was. */
static void arena_unchanged(const Arena *a, const Arena *was)
{
    __CPROVER_assert(a->buffer == was->buffer && a->capacity == was->capacity && a->offset == was->offset
                     && a->padding_accum == was->padding_accum, "the arena as it was");
#ifdef CANON_ARENA_DEBUG
    __CPROVER_assert(a->alloc_count == was->alloc_count && a->peak == was->peak, "its counters as they were");
#endif
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(a->lt.id == was->lt.id && a->lt.open == was->lt.open, "its lifetime token as it was");
#endif
}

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

/* Before a call that may draw an id: the last one drawn before it. */
static void before_draw(void)
{
#ifdef CANON_LIFETIME_DEBUG
    last_ = canon_lifetime_next_id_();
#endif
}

/* The arena as arena.h says arena_reset leaves it: empty, its padding
 * cleared, its buffer and capacity as they were; under CANON_ARENA_DEBUG
 * its counters cleared, and under CANON_LIFETIME_DEBUG its next id drawn
 * from the generator, its token as open as it was. */
static void reset(const Arena *a, const Arena *was)
{
    __CPROVER_assert(a->offset == 0u && a->padding_accum == 0u && a->buffer == was->buffer
                     && a->capacity == was->capacity, "the arena reset");
#ifdef CANON_ARENA_DEBUG
    __CPROVER_assert(a->alloc_count == 0u && a->peak == 0u, "its counters cleared");
#endif
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(a->lt.open == was->lt.open && next_id(last_, a->lt.id),
                     "its next id drawn from the generator, its token as open as it was");
#endif
}

/* ── Hooks ────────────────────────────────────────────────────────────── */

/* Each hook records its context, in the order called. The first two keep
 * region_hook_rule: neither ends the Region, and neither touches its
 * storage but its arena pointer, which hook_rearm points at other_.
 * hook_adds registers one hook more, as region_end's words allow. */
#define CALLS_MOST ((usize)REGION_MAX_CLEANUP + 1u)
static void *called_[CALLS_MOST];
static usize ncalled_;

static void hook_record(void *ctx)
{
    if (ncalled_ < CALLS_MOST) {
        called_[ncalled_] = ctx;
    }
    ncalled_++;
}

static Region region_, parent_;

static void hook_rearm(void *ctx)
{
    hook_record(ctx);
    region_.arena = &other_;
}

/* The context of the hook that hook_adds registers. */
static u8 added_;

static void hook_adds(void *ctx)
{
    hook_record(ctx);
    (void)region_register(&region_, hook_record, &added_);
}

/* None, or one of the first two hooks. */
typedef void (*Hook)(void *ctx);

static Hook any_hook(void)
{
    const unsigned which = nondet_unsigned();
    __CPROVER_assume(which < 3u);
    /* Ifs, not a conditional: CPAchecker's C front end cannot type
     * which == 0u ? (Hook)NULL : which == 1u ? hook_record : hook_rearm
     * (VERIFY-244). */
    if (which == 0u) {
        return NULL;
    }
    if (which == 1u) {
        return hook_record;
    }
    return hook_rearm;
}

/* Any context: an integer converted to a pointer, which region.h passes
 * on and never reads. */
static void *any_ctx(void)
{
    return (void *)(uintptr_t)nondet_u64();
}

/* ── Regions ──────────────────────────────────────────────────────────── */

static Region region_was, parent_was;

/* A Region region_invariant allows: any id, open or closed, no arena or
 * arena_, a parent of NULL or parent_, and up to REGION_MAX_CLEANUP hooks,
 * each slot empty or holding a hook, with any context. */
static void any_region(Region *r)
{
    r->id = nondet_u64();
    r->open = nondet_bool();
    if (nondet_bool()) {
        r->arena = NULL;
    } else {
        any_arena(&arena_);
        r->arena = &arena_;
    }
#ifndef CANON_NO_REGION_PARENT
    r->parent = nondet_bool() ? NULL : &parent_;
#endif
    r->num_hooks = nondet_usize();
    __CPROVER_assume(r->num_hooks <= (usize)REGION_MAX_CLEANUP);
    for (usize k = 0u; k < (usize)REGION_MAX_CLEANUP; k++) {
        r->cleanups[k].fn = any_hook();
        r->cleanups[k].ctx = any_ctx();
    }
}

/* Nothing of the Region changed but what `changed` names. */
enum { ARENA = 1, PARENT = 2, HOOKS = 4 };

static void region_as_was(int changed)
{
    __CPROVER_assert(region_.id == region_was.id && region_.open == region_was.open, "its id and state as they were");
    __CPROVER_assert((changed & ARENA) || region_.arena == region_was.arena, "its arena as it was");
#ifndef CANON_NO_REGION_PARENT
    __CPROVER_assert((changed & PARENT) || region_.parent == region_was.parent, "its parent as it was");
#endif
    if (!(changed & HOOKS)) {
        __CPROVER_assert(region_.num_hooks == region_was.num_hooks, "its hook count as it was");
        for (usize k = 0u; k < (usize)REGION_MAX_CLEANUP; k++) {
            __CPROVER_assert(region_.cleanups[k].fn == region_was.cleanups[k].fn
                             && region_.cleanups[k].ctx == region_was.cleanups[k].ctx, "each slot as it was");
        }
    }
    (void)changed;
}

/* ── lifetime_assert_valid ────────────────────────────────────────────── */

void harness_lifetime_assert_valid(void)
{
    const region_id_t source_id = nondet_u64(), borrow_id = nondet_u64();
    const _Bool source_open = nondet_bool();
    const char *site = nondet_bool() ? NULL : "site";
    expect(borrow_id != REGION_ID_STATIC && (!source_open || source_id != borrow_id));
    lifetime_assert_valid(source_id, source_open, borrow_id, site);
    returned();
}

/* ── Lifecycle ────────────────────────────────────────────────────────── */

void harness_region_begin(void)
{
    any_region(&region_);
    Region *r = nondet_bool() ? NULL : &region_;
    expect(r == NULL);
    before_draw();
    region_begin(r);
    returned();
    __CPROVER_assert(region_.open && region_.arena == NULL && region_.num_hooks == 0u, "open, with no arena and no hook");
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(next_id(last_, region_.id), "its id the generator's next, never REGION_ID_STATIC");
#else
    __CPROVER_assert(region_.id == (region_id_t)(uintptr_t)&region_ && region_.id != REGION_ID_STATIC,
                     "its id its address, never REGION_ID_STATIC");
#endif
}

void harness_region_end(void)
{
    any_region(&region_);
    any_arena(&other_);
    const usize adds = nondet_usize();
    if (adds < (usize)REGION_MAX_CLEANUP) {
        region_.cleanups[adds].fn = hook_adds;
    }
    region_was = region_;
    arena_was = arena_;
    other_was = other_;
    ncalled_ = 0u;
    Region *r = nondet_bool() ? NULL : &region_;
    expect(r == NULL || !region_was.open);
    before_draw();
    region_end(r);
    returned();
    __CPROVER_assert(!region_.open && region_.num_hooks == 0u && region_.arena == NULL,
                     "closed, with no hook and no arena");
    __CPROVER_assert(region_.id == region_was.id, "its id kept");
    usize n = 0u;
    for (usize k = region_was.num_hooks; k > 0u; k--) {
        const RegionCleanup c = region_was.cleanups[k - 1u];
        if (c.fn != NULL) {
            __CPROVER_assert(n < ncalled_ && n < CALLS_MOST && called_[n] == c.ctx,
                             "each hook below num_hooks called, last first, with its context");
            n++;
        }
        if (c.fn == hook_adds) {
            __CPROVER_assert(n < ncalled_ && n < CALLS_MOST && called_[n] == &added_,
                             "the hook it registered called next");
            n++;
        }
        __CPROVER_assert(region_.cleanups[k - 1u].fn == NULL && region_.cleanups[k - 1u].ctx == NULL,
                         "its slot cleared");
    }
    __CPROVER_assert(ncalled_ == n, "no other hook called");
    if (region_was.arena != NULL) {
        reset(&arena_, &arena_was);
    }
    arena_unchanged(&other_, &other_was);
}

/* ── Arena attachment ─────────────────────────────────────────────────── */

void harness_region_attach_arena(void)
{
    any_region(&region_);
    any_arena(&other_);
    region_was = region_;
    arena_was = arena_;
    other_was = other_;
    Region *r = nondet_bool() ? NULL : &region_;
    Arena *a = nondet_bool() ? NULL : &other_;
    expect(r == NULL || !region_was.open || a == NULL);
    region_attach_arena(r, a);
    returned();
    __CPROVER_assert(region_.arena == &other_, "the arena attached");
    region_as_was(ARENA);
    arena_unchanged(&other_, &other_was);
    arena_unchanged(&arena_, &arena_was);
}

/* ── Cleanup registration ─────────────────────────────────────────────── */

void harness_region_register(void)
{
    any_region(&region_);
    region_was = region_;
    Region *r = nondet_bool() ? NULL : &region_;
    const Hook fn = any_hook();
    void *ctx = any_ctx();
    expect(r == NULL || !region_was.open || fn == NULL);
    const _Bool ok = region_register(r, fn, ctx);
    returned();
    const usize n = region_was.num_hooks;
    __CPROVER_assert(ok == (n < (usize)REGION_MAX_CLEANUP), "true exactly when a slot is free");
    __CPROVER_assert(region_.num_hooks == (ok ? n + 1u : n), "the hook counted, or none");
    for (usize k = 0u; k < (usize)REGION_MAX_CLEANUP; k++) {
        if (ok && k == n) {
            __CPROVER_assert(region_.cleanups[k].fn == fn && region_.cleanups[k].ctx == ctx,
                             "the hook and its context in the next slot");
        } else if (k < n) {
            __CPROVER_assert(region_.cleanups[k].fn == region_was.cleanups[k].fn
                             && region_.cleanups[k].ctx == region_was.cleanups[k].ctx,
                             "each hook registered before as it was");
        }
    }
    region_as_was(HOOKS);
}

/* ── Parent tracking ──────────────────────────────────────────────────── */

#ifndef CANON_NO_REGION_PARENT
void harness_region_set_parent(void)
{
    any_region(&region_);
    parent_.open = nondet_bool();
    region_was = region_;
    parent_was = parent_;
    Region *r = nondet_bool() ? NULL : &region_;
    const unsigned which = nondet_unsigned();
    __CPROVER_assume(which < 3u);
    Region *p = which == 0u ? NULL : which == 1u ? &parent_ : &region_;
    expect(r == NULL || !region_was.open || p == NULL || !(p == &region_ ? region_was.open : parent_was.open));
    region_set_parent(r, p);
    returned();
    __CPROVER_assert(region_.parent == p, "the parent set");
    region_as_was(PARENT);
    __CPROVER_assert(parent_.open == parent_was.open && parent_.id == parent_was.id
                     && parent_.parent == parent_was.parent, "the parent as it was");
}
#endif

/* ── Inspection ───────────────────────────────────────────────────────── */

void harness_region_id(void)
{
    any_region(&region_);
    const Region *r = nondet_bool() ? NULL : &region_;
    expect(0);
    const region_id_t id = region_id(r);
    returned();
    __CPROVER_assert(id == (r == NULL ? REGION_ID_STATIC : region_.id), "its id, REGION_ID_STATIC for NULL");
}

void harness_region_is_open(void)
{
    any_region(&region_);
    const Region *r = nondet_bool() ? NULL : &region_;
    expect(0);
    const _Bool open = region_is_open(r);
    returned();
    __CPROVER_assert(open == (r != NULL && region_.open), "open, false for NULL");
}

void harness_region_has_parent(void)
{
    any_region(&region_);
    const Region *r = nondet_bool() ? NULL : &region_;
    expect(0);
    const _Bool has = region_has_parent(r);
    returned();
#ifdef CANON_NO_REGION_PARENT
    __CPROVER_assert(!has, "false without parents");
#else
    __CPROVER_assert(has == (r != NULL && region_.parent != NULL), "a parent set, false for NULL");
#endif
}

void harness_region_hook_count(void)
{
    any_region(&region_);
    const Region *r = nondet_bool() ? NULL : &region_;
    expect(0);
    const usize count = region_hook_count(r);
    returned();
    __CPROVER_assert(count == (r == NULL ? 0u : region_.num_hooks), "its hook count, 0 for NULL");
}

/* ── Lifetime assertions ──────────────────────────────────────────────── */

void harness_region_assert_open(void)
{
    any_region(&region_);
    const Region *r = nondet_bool() ? NULL : &region_;
    expect(ENSURES && (r == NULL || !region_.open));
    region_assert_open(r);
    returned();
}

void harness_region_assert_borrow_valid(void)
{
    any_region(&region_);
    const Region *r = nondet_bool() ? NULL : &region_;
    const region_id_t rid = nondet_u64();
    expect(ENSURES && rid != REGION_ID_STATIC && (r == NULL || !region_.open || region_.id != rid));
    region_assert_borrow_valid(r, rid);
    returned();
}

void control_false_claim(void)
{
    any_region(&region_);
    __CPROVER_assert(region_.num_hooks == 0u, "false: a Region has no hook");
}
