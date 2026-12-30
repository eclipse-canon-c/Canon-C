/***************************************************************************
 * Copyright (C) 2026 Eclipse Canon-C contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * AI Disclosure: This file was largely AI-generated.
 * The AI-generated portions may be considered public domain (CC0-1.0)
 * and not subject to the project's licence. The human contributor has
 * reviewed and verified that the code is correct.
 *
 * SPDX-License-Identifier: MIT AND CC0-1.0
 **************************************************************************/

#ifndef CANON_CORE_REGION_H
#define CANON_CORE_REGION_H

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/primitives/lifetime.h"  /* region_id_t, REGION_ID_STATIC, lifetime_t */
#include "core/arena.h"

/**
 * @file core/region.h
 * @brief Explicit lifetime region tokens — named boundaries for borrowed values
 *
 * A Region is a lifetime token, meant to be stack-allocated. It answers:
 * "how long is this borrowed value valid?"
 *
 * Borrowed views (core/slice.h, semantics/borrow.h) carry a source tag that
 * identifies *what* owns the data. A region_id_t identifies *how long* it lives.
 *
 * Usage:
 * ────────────────────────────────────────────────────────────────────────────
 *   Region r;
 *   region_begin(&r);
 *   // ... work ...
 *   region_end(&r);
 *
 * The pointer-based API is intentional: &r is the address of the caller's
 * own Region, which hooks, a child's parent field and, without
 * CANON_LIFETIME_DEBUG, the ID name it by. A by-value region_begin() would
 * capture the callee's frame address — a different, immediately-dead pointer.
 *
 * Core properties:
 * ────────────────────────────────────────────────────────────────────────────
 * - Meant to be stack-allocated (no clause requires it), never dynamically
 *   sized
 * - ID: the Region's own address — no global counter, no shared state,
 *   fully thread-safe; with CANON_LIFETIME_DEBUG, a new one each time it opens
 * - Optional arena attachment — arena_reset() called on region_end()
 * - Up to REGION_MAX_CLEANUP cleanup hooks per region, called LIFO
 * - Nesting is explicit and caller-managed — no implicit propagation
 * - No global state anywhere in this file
 *
 * LIFO cleanup is region.h's own mechanism:
 * ────────────────────────────────────────────────────────────────────────────
 * Region maintains its own runtime array of {fn, ctx} cleanup hooks
 * registered via region_register() and walked in reverse order by
 * region_end(). This is independent of core/scope.h — region's LIFO
 * ordering is a runtime property of the hook array, not a compile-time
 * property of any macro. The two headers solve different problems:
 *
 *   core/scope.h  — inline cleanup expression paired with a single block,
 *                   zero runtime state, fires on normal exit and continue.
 *
 *   core/region.h — runtime-registered multi-hook cleanup, arena attachment,
 *                   lifetime ID for borrow validation, fires unconditionally
 *                   on region_end() regardless of how the caller reached it.
 *
 * Generalized lifetime mechanism — see lifetime_t in core/primitives/lifetime.h:
 * ────────────────────────────────────────────────────────────────────────────
 * Region's (id, open) pair is the prototype for a wider lifetime-tracking
 * mechanism used by other Canon-C modules (arena, pool, dynvec, hashmap,
 * stringbuf) under CANON_LIFETIME_DEBUG. Those modules embed lifetime_t
 * directly so that borrows can validate against any source via a single
 * const lifetime_t* pointer.
 *
 * Region itself does NOT embed lifetime_t — its id/open/arena/cleanups
 * fields are layout-frozen by the existing test suite and refactoring
 * them would be churn for no gain. lifetime_assert_valid() takes (id,
 * open) values directly, so Region's separate fields and other modules'
 * embedded lifetime_t are interoperable at the assertion site.
 *
 * What region is NOT:
 * ────────────────────────────────────────────────────────────────────────────
 * - Not an allocator (use core/arena.h)
 * - Not automatic — region_end() must be called explicitly on every exit
 *   path, or wrapped in a goto-cleanup block. For functions with early
 *   returns, use the goto cleanup pattern (see core/scope.h documentation).
 * - Not compiler-enforced (C99 — semantic contract, not structural)
 * - Not thread-local (stack-local; don't share across threads)
 * - Not a garbage collector
 *
 * ID design — what a borrow of an earlier opening meets:
 * ────────────────────────────────────────────────────────────────────────────
 * region_assert_borrow_valid() passes a borrow whose ID is r->id while r is
 * open. What it catches is what the ID tells apart (OWN-004).
 *
 * Without CANON_LIFETIME_DEBUG the ID is the Region's own address,
 *   r.id = (region_id_t)(uintptr_t)r   // r is the caller's Region*
 * - Distinct among all Regions open at one time (distinct objects)
 * - THE SAME EACH TIME A REGION IS OPENED. A borrow from before region_end()
 *   fails while the Region is closed, and PASSES AGAIN once it is reopened,
 *   or once another Region is opened at its address, as a local one of a
 *   function called twice often is. region_begin() cannot tell: the memory
 *   it is given may never have been written, so it must not read it.
 * - So: let no borrow, and no saved region_id(), outlive region_end(); take
 *   region_id() anew after each region_begin()
 * - No global state, no atomic operation, no race: each thread's stack is
 *   its own (DO-178C, ISO 26262)
 *
 * With CANON_LIFETIME_DEBUG (CMake: CANON_LIFETIME=debug) region_begin() draws
 * a new ID, as Arena and the containers do, from the one generator of
 * core/primitives/lifetime.h, which gives none twice.
 * - Both borrows above fail, and so does one of any other Region
 * - The generator counts, in a static of its own: global state, atomic where
 *   the compiler can (docs/thread-safety.md, section 3)
 * This is the build to look for stale borrows in.
 *
 * Build flags:
 * ────────────────────────────────────────────────────────────────────────────
 * These two change the Region struct. Set them for the WHOLE PROGRAM, on the
 * compiler's command line (-DREGION_MAX_CLEANUP=4), not in one file: where two
 * files see two layouts, a hook that one registers the other does not find, and
 * no compiler or linker says so. CANON_LIFETIME_DEBUG and CANON_ARENA_DEBUG
 * ask the same.
 *
 * REGION_MAX_CLEANUP (default 8)
 *   Max cleanup hooks per Region. sizeof(Region) grows with this.
 *
 * CANON_NO_REGION_PARENT
 *   Strips the parent pointer field. Smaller struct, simpler layout.
 *   region_set_parent() and region_has_parent() are removed/stubbed.
 *   Use for certified builds where parent tracking serves no mechanical role.
 *
 * CANON_STRICT (propagated from contract.h)
 *   Promotes ensure_msg() to always-on. region_assert_*() become
 *   always-active in certified builds without any changes here.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * region.h is in core/ and includes only core/primitives/ and core/arena.h.
 * The shared lifetime types (region_id_t, REGION_ID_STATIC, lifetime_t)
 * come from core/primitives/lifetime.h, which is also included by
 * core/arena.h under CANON_LIFETIME_DEBUG. lifetime_assert_valid lives
 * here in region.h because it depends on require_msg from contract.h.
 * No data/, semantics/, algo/, or util/ headers may be included here.
 *
 * Thread safety:
 * ────────────────────────────────────────────────────────────────────────────
 * Regions are meant to be stack-local. region_begin() touches no shared
 * state but, with CANON_LIFETIME_DEBUG, the ID generator's counter. Do not
 * share a Region* across threads. A Region must not be accessed after its
 * owner's stack frame exits.
 *
 * Performance:
 * ────────────────────────────────────────────────────────────────────────────
 * - region_begin:        O(1) — zeroes the struct and sets its ID
 * - region_end:          O(k) — k = registered hooks
 * - region_attach_arena: O(1)
 * - region_register:     O(1)
 * - region_is_open:      O(1)
 * - region_assert_*:     O(1) — debug-only by default, always-on with CANON_STRICT
 * - lifetime_assert_valid: O(1) — always-on; disabled only by CANON_NO_REQUIRE
 * - sizeof(Region):      fixed — no dynamic sizing
 *
 * Verification (Frama-C WP):
 * ────────────────────────────────────────────────────────────────────────────
 * Every function in this file carries an ACSL contract. region_invariant()
 * is the central predicate (validity, hook-count bound, arena validity, and
 * the Region apart from its Arena); it composes arena_invariant() from
 * core/arena.h. region_end() is the one function whose verification has an
 * inherent boundary: it calls caller-supplied hooks through a function
 * pointer with no `calls` clause, and a hook may loop, exit, write any other
 * object or free other storage. Its contract claims termination, no exit
 * and its frame (*r and the attached Arena) only where no slot below
 * num_hooks holds a hook (region_no_hook, behavior no_hook), and requires
 * each hook it calls to be a valid function and to keep a rule that no
 * clause can state of code behind a pointer (region_hook_rule, below). WP
 * leaves unproved the check that a hook is a valid function
 * (\valid_function is not implemented), and, after a hook, the loop's
 * invariants and variant, which need the rule: WP does not know what the call
 * wrote. WP also takes the loop's frame, stated for
 * no_hook, as the loop's effect where a hook is called, so the goals it
 * proves after a hook from that frame, or from a model in which a hook
 * frees nothing, are argued under the rule. See
 * docs/deviations.md, VERIFY-011 and VERIFY-039 G19 and G20, and the
 * frama-c-region job in .github/workflows/proofs-core.yml.
 *
 * Quick start:
 * ────────────────────────────────────────────────────────────────────────────
 * @code
 *   // Basic lifetime boundary
 *   Region r;
 *   region_begin(&r);
 *   // ... work ...
 *   region_end(&r);
 *
 *   // Arena-attached — arena reset on end, all of it
 *   Region r;
 *   region_begin(&r);
 *   region_attach_arena(&r, &scratch);
 *   void* buf = arena_alloc(&scratch, 256);
 *   region_end(&r); // arena_reset(&scratch) called automatically
 *
 *   // Stamped borrow validity check
 *   region_id_t rid = region_id(&r);
 *   // ... pass rid alongside borrowed pointer ...
 *   region_assert_borrow_valid(&r, rid); // debug: still open?
 *
 *   // Cleanup hook
 *   void release_lock(void* ctx) { mutex_unlock((Mutex*)ctx); }
 *   region_register(&r, release_lock, &my_mutex);
 *
 *   // Nested regions
 *   Region outer, inner;
 *   region_begin(&outer);
 *   region_begin(&inner);
 *   region_set_parent(&inner, &outer); // informational only
 *   region_end(&inner);
 *   region_end(&outer);
 *
 *   // Combining region with DEFER for run-to-completion blocks:
 *   // DEFER fires region_end() on the block's normal exit. Do not use
 *   // this pattern for functions that may return or goto out of the
 *   // block on error paths — DEFER does not cover those exits, and
 *   // region_end() would be silently skipped. For error-handled
 *   // functions, use the goto cleanup pattern instead.
 *   Region r;
 *   region_begin(&r);
 *   DEFER(region_end(&r)) {
 *       region_attach_arena(&r, &scratch);
 *       // ... run-to-completion work ...
 *   }
 *
 *   // For functions with error paths, use goto cleanup:
 *   Region r;
 *   int    rc = 0;
 *   region_begin(&r);
 *   region_attach_arena(&r, &scratch);
 *
 *   if (step_one(&r)   != OK) { rc = ERR_ONE;   goto done; }
 *   if (step_two(&r)   != OK) { rc = ERR_TWO;   goto done; }
 *   if (step_three(&r) != OK) { rc = ERR_THREE; goto done; }
 *
 * done:
 *   region_end(&r);
 *   return rc;
 * @endcode
 *
 * @sa core/primitives/lifetime.h — canonical home of region_id_t and lifetime_t
 * @sa core/arena.h               — bump allocator; attach to a region for scoped allocation
 * @sa core/slice.h               — bytes_t / str_t used with region lifetimes
 * @sa core/scope.h               — DEFER(expr) { body } for inline run-to-completion
 *                                  cleanup; complementary to region, not a replacement
 */

/* ════════════════════════════════════════════════════════════════════════════
   Configuration
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Maximum cleanup hooks per Region (default: 8)
 *
 * Each hook is a {fn, ctx} pair called LIFO on region_end().
 * sizeof(Region) grows linearly with this value: override it for the whole
 * program, on the compiler's command line ("Build flags", above).
 */
#ifndef REGION_MAX_CLEANUP
    #define REGION_MAX_CLEANUP 8
#endif

/* ════════════════════════════════════════════════════════════════════════════
   lifetime_assert_valid
   ════════════════════════════════════════════════════════════════════════════
   The three lifetime types (region_id_t, REGION_ID_STATIC, lifetime_t)
   come from core/primitives/lifetime.h, included at the top of this file.
   lifetime_assert_valid lives here in region.h because it depends on
   require_msg from contract.h — keeping it in primitives/ would force
   primitives/lifetime.h to include contract.h, which is heavier than
   the rest of the header warrants.

   Gating discipline — IMPORTANT:
   ──────────────────────────────────────────────────────────────────────────
   lifetime_assert_valid uses require_msg (always-on), NOT ensure_msg
   (NDEBUG-gated). The two assertion macros in region.h are deliberately
   gated differently:

     region_assert_open, region_assert_borrow_valid — ensure_msg
       These existed before CANON_LIFETIME_DEBUG and have always been
       NDEBUG-gated like assert(). Preserving that gating is the right
       call for the Region API contract from before lifetime tracking.

     lifetime_assert_valid                          — require_msg
       This is new infrastructure built specifically for the
       CANON_LIFETIME_DEBUG opt-in path. The user has already paid the
       cost of opting in (struct layout changes, additional code paths,
       extra fields on every borrow). Compiling out the actual check in
       Release would defeat the entire point of the flag — you would
       pay the cost of tracking and get none of the safety. The flag's
       contract is "if you set CANON_LIFETIME=debug, the checks fire,"
       period. require_msg honors that contract in Release as well as
       Debug. The escape hatch for formally-verified builds (Frama-C,
       SPARK) is CANON_NO_REQUIRE, which compiles out require_msg
       library-wide; that is the right place to disable this check
       since it disables all the other call-site preconditions too.

   See the CI history that led to this design choice: when
   lifetime_assert_valid was originally written with ensure_msg, the
   CANON_LIFETIME=debug + Release configuration silently no-op'd the
   check on every platform, making borrow_test's
   test_lifetime_get_after_reset_fires fail to fire across the entire
   lifetime-debug matrix expansion.
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Asserts that a borrow stamped with borrow_id is still valid
 *        against a (id, open) lifetime pair.
 *
 * Generic, type-agnostic version of region_assert_borrow_valid for
 * modules that embed lifetime_t (or two equivalent fields) without
 * embedding a full Region.
 *
 * Always-on regardless of NDEBUG. Disabled only by CANON_NO_REQUIRE,
 * which is intended for builds where formal verification has proved
 * all call sites safe and the runtime check is no longer needed.
 *
 * @param source_id   Lifetime ID currently held by the source
 * @param source_open Whether the source is currently open
 * @param borrow_id   ID stamped on the borrow at creation
 * @param site        Diagnostic name for require_msg failure messages
 *
 * Complexity: O(1)
 */
/*@
  assigns \nothing;
*/
static inline void lifetime_assert_valid(
    region_id_t source_id,
    bool        source_open,
    region_id_t borrow_id,
    const char* site)
{
    if (borrow_id == REGION_ID_STATIC) { return; }
    require_msg(source_open, site);
    require_msg(source_id == borrow_id, site);
    /* Suppress unused-parameter warnings when require_msg compiles away
     * (CANON_NO_REQUIRE defined). The parameters are genuinely used in
     * default builds. */
    (void)source_id;
    (void)source_open;
    (void)site;
}

/* ════════════════════════════════════════════════════════════════════════════
   RegionCleanup
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief A single registered cleanup hook
 *
 * fn  — cleanup function; receives ctx; must keep region_end()'s hook
 *       rule (region_hook_rule): it does not call region_end() on its
 *       Region, and it leaves the Region's storage in place, the attached
 *       Arena meeting arena_invariant and the slots below its own as they
 *       were, or with a null fn. It may register further hooks on the Region
 *       with region_register()
 * ctx — caller-provided context (may be NULL)
 */
typedef struct {
    void (*fn)(void* ctx);
    void* ctx;
} RegionCleanup;

/* ════════════════════════════════════════════════════════════════════════════
   Region
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief A named lifetime token — meant to be stack-allocated
 *
 * Fields (do not access directly — use the provided functions):
 *   id        — set by region_begin(): the Region's address, or with
 *               CANON_LIFETIME_DEBUG a new ID ("ID design", above)
 *   open      — true between region_begin() and region_end()
 *   arena     — optional attached arena, reset on region_end() (may be NULL)
 *   parent    — optional parent region (absent with CANON_NO_REGION_PARENT)
 *   cleanups  — registered hooks, called LIFO on region_end()
 *   num_hooks — number of registered hooks
 *
 * Invariants:
 *   id != REGION_ID_STATIC after region_begin()
 *   open == true  between begin and end
 *   open == false after region_end()
 *   num_hooks <= REGION_MAX_CLEANUP
 */
typedef struct Region Region;
struct Region {
    region_id_t   id;
    bool          open;
    Arena*        arena;
#ifndef CANON_NO_REGION_PARENT
    Region*       parent;
#endif
    RegionCleanup cleanups[REGION_MAX_CLEANUP];
    usize         num_hooks;
};

/* ════════════════════════════════════════════════════════════════════════════
   region_invariant — central ACSL predicate
   ════════════════════════════════════════════════════════════════════════════
   Mirrors the role arena_invariant / pool_invariant play in their headers:
   a single named predicate carried as a precondition by every function that
   takes a live Region, and re-established as a postcondition by every
   mutating function. It composes arena_invariant from core/arena.h for the
   optional attached arena, and separates the Region from that arena
   (VERIFY-039 G20), so that a store to the Region leaves the Arena alone.
   The hook count is bounded by REGION_MAX_CLEANUP so the region_end() walk
   and region_register() store are in-bounds. region_no_hook(r) holds when
   no slot below num_hooks holds a hook: region_end() then calls none.
   ════════════════════════════════════════════════════════════════════════════ */

/*@
  predicate region_invariant(Region *r) =
      \valid(r)
      && 0 <= r->num_hooks <= REGION_MAX_CLEANUP
      && (r->arena == \null || arena_invariant(r->arena))
      && (r->arena == \null || \separated(r, r->arena));

  predicate region_no_hook(Region *r) =
      \forall integer k; 0 <= k < r->num_hooks ==> r->cleanups[k].fn == \null;
*/

/*@
  axiomatic RegionHookRule {
    // The rule a hook keeps (VERIFY-039 G19), which no clause can state of
    // code behind a pointer: called by region_end() on r from slot k, it
    // does not call region_end() on r, it leaves r's storage in place, it
    // leaves the Arena attached to r when region_end() was called, if any,
    // meeting arena_invariant, it leaves each slot below k as it was, or with
    // a null fn, and it changes num_hooks and the other slots by
    // region_register() alone. No definition and no axiom: WP cannot use it,
    // and its meaning is this comment.
    predicate region_hook_rule{L}(Region *r, integer k);
  }
*/

/* ════════════════════════════════════════════════════════════════════════════
   Lifecycle
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Opens a Region and assigns it an ID
 *
 * The ID is r's own address — no global counter, no shared state, fully
 * thread-safe — and so the same each time r is opened. With
 * CANON_LIFETIME_DEBUG it is new each time, and region_assert_borrow_valid()
 * then catches a borrow of an earlier opening too ("ID design", above).
 * Must be paired with region_end().
 *
 * @param r  Caller's Region (must not be NULL)
 *
 * @pre  r != NULL
 * @post r->open == true
 * @post r->id   != REGION_ID_STATIC; without CANON_LIFETIME_DEBUG it is
 *       (region_id_t)(uintptr_t)r
 * @post r->arena     == NULL
 * @post r->num_hooks == 0
 *
 * Complexity: O(1)
 */
#ifdef CANON_LIFETIME_DEBUG
/*@
  // no assigns clause: *r, and the generator's counter, which no clause can name
  requires \valid(r);
  ensures  r->open == \true;
  ensures  r->arena == \null;
  ensures  r->num_hooks == 0;
  ensures  r->id != REGION_ID_STATIC;
  ensures  region_invariant(r);
*/
#else
/*@
  requires \valid(r);
  assigns  *r;
  ensures  r->open == \true;
  ensures  r->arena == \null;
  ensures  r->num_hooks == 0;
  ensures  r->id == (region_id_t)(uintptr_t)r;
  ensures  region_invariant(r);
*/
#endif
static inline void region_begin(Region* r) {
    require_msg(r != NULL, "region_begin: r cannot be NULL");
    *r      = CANON_ZERO_(Region);
#ifdef CANON_LIFETIME_DEBUG
    r->id   = canon_lifetime_next_id_();
#else
    r->id   = (region_id_t)(uintptr_t)r;
#endif
    r->open = true;
}

/**
 * @brief Closes a Region — calls cleanup hooks LIFO, resets arena
 *
 * After this call r->open == false. r->id is preserved for post-mortem
 * inspection but the region is considered dead.
 *
 * @param r  Open Region to close (must not be NULL)
 *
 * @pre  r != NULL
 * @pre  r->open == true
 * @pre  each hook below num_hooks a valid function that keeps the hook
 *       rule (region_hook_rule)
 * @post r->open == false
 * @post Every hook registered was called once, last first: one that a hook
 *       registers while it runs is called next, when that hook returns
 * @post r->arena reset and cleared (if was non-NULL)
 * @post r->num_hooks == 0
 *
 * A hook's slot is cleared before the hook is called. So a hook that does not
 * return, but leaves by longjmp (a contract handler's, say), is not called a
 * second time: the Region is still open, and the next region_end() goes on with
 * the hooks that are left. A hook that registers itself again each time keeps
 * region_end() from ever ending.
 *
 * Complexity: O(num_hooks)
 *
 * Verification note: the attached arena pointer is captured into a local
 * BEFORE the hook loop, and r->arena is cleared unconditionally AFTER it,
 * so the arena reset is the one attached when region_end() was called,
 * whatever a hook stores in r->arena; hooks may allocate from it. WP checks
 * the reset's precondition against the local, which no hook can reach,
 * rather than against a field a hook can write; a hook may write the Arena
 * it points to, and the rule keeps it meeting arena_invariant.
 */
/*@
  requires region_invariant(r);
  requires r->open;
  requires \forall integer k; 0 <= k < r->num_hooks && r->cleanups[k].fn != \null
             ==> \valid_function(r->cleanups[k].fn);
  requires \forall integer k; 0 <= k < r->num_hooks && r->cleanups[k].fn != \null
             ==> region_hook_rule(r, k);
  terminates region_no_hook(r);
  exits      !region_no_hook{Old}(r);
  ensures  r->open == \false;
  ensures  r->num_hooks == 0;
  ensures  r->arena == \null;
  ensures  region_invariant(r);
  behavior no_hook:
    assumes region_no_hook(r);
    assigns *r, *(r->arena);
  behavior hooks:
    assumes !region_no_hook(r);
  complete behaviors;
  disjoint behaviors;
*/
static inline void region_end(Region* r) {
    Arena* saved_arena;

    require_msg(r != NULL, "region_end: r cannot be NULL");
    require_msg(r->open,   "region_end: region is already closed");

    /* Capture before the hooks run: a non-NULL value satisfies
     * arena_invariant by region_invariant, and a local is immune to any
     * memory the opaque hook dispatch below may touch. */
    saved_arena = r->arena;

    /* Hooks — LIFO, each taken off the list before it is called, so that one it
     * registers comes next and none is called twice (VERIFY-385; a loop over
     * the slots below the count at the call dropped the first kind without a
     * word, and cleared a slot only after its call).
     * h.fn(h.ctx) is an indirect call through a caller-supplied pointer,
     * with no `calls` clause: a hook is any function region_register()
     * took. The loop's frame is stated for no_hook, where the second
     * invariant makes the call unreachable; where a hook is called, no
     * clause bounds what it writes, and the rule is what the code needs of
     * it. The region closed, its count 0 and its arena null are
     * re-established by the unconditional writes after the loop;
     * region_invariant(r) rests on the rule too (VERIFY-039 G19). */
    /*@
      loop invariant 0 <= r->num_hooks <= REGION_MAX_CLEANUP;
      loop invariant region_no_hook{Pre}(\at(r, Pre)) ==> region_no_hook(r);
      for no_hook: loop assigns r->num_hooks, r->cleanups[0 .. REGION_MAX_CLEANUP - 1];
      loop variant  r->num_hooks;
    */
    while (r->num_hooks > 0u) {
        RegionCleanup h;

        r->num_hooks--;
        h = r->cleanups[r->num_hooks];
        r->cleanups[r->num_hooks].fn  = NULL;
        r->cleanups[r->num_hooks].ctx = NULL;
        if (h.fn != NULL) {
            /* WP 29 does not implement \valid_function, so the check
             * that h.fn is one stays unproved; and WP knows nothing of
             * what a call through a pointer with no `calls` clause wrote,
             * so the loop's invariants and variant on this path stay
             * unproved. Each is true under the preconditions and the hook
             * rule, the variant for hooks that register none: with those
             * that do, the loop ends when they stop (docs/deviations.md,
             * VERIFY-011 and VERIFY-039 G19). */
            h.fn(h.ctx);
        }
    }
    r->num_hooks = 0;

    /* Reset attached arena (after hooks — hooks may still allocate from it) */
    if (saved_arena != NULL) {
        arena_reset(saved_arena);
    }
    r->arena = NULL;

    r->open = false;
}

/* ════════════════════════════════════════════════════════════════════════════
   Arena attachment
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Attaches an arena — arena_reset() will be called on region_end()
 *
 * Only one arena per region. Attaching a second replaces the first;
 * the first is NOT reset at replacement time.
 *
 * The arena is the region's from here on: region_end() empties it COMPLETELY,
 * what was allocated before the attachment included. So attach one arena to one
 * open region only: a nested region that shares it frees the outer one's
 * blocks, which region_assert_borrow_valid() cannot see. For a scope inside an
 * arena in use, take arena_mark() and roll back with arena_reset_to().
 *
 * @param r      Open Region (must not be NULL)
 * @param arena  Arena to attach (must not be NULL)
 *
 * @pre  r != NULL && r->open
 * @pre  arena != NULL
 * @pre  arena does not overlap *r: a store to the Region must leave the
 *       Arena alone (VERIFY-039 G20)
 * @post r->arena == arena
 *
 * Complexity: O(1)
 */
/*@
  requires region_invariant(r);
  requires r->open;
  requires arena_invariant(arena);
  requires \separated(r, arena);
  assigns  r->arena;
  ensures  r->arena == arena;
  ensures  region_invariant(r);
*/
static inline void region_attach_arena(Region* r, Arena* arena) {
    require_msg(r != NULL,     "region_attach_arena: r cannot be NULL");
    require_msg(r->open,       "region_attach_arena: region is not open");
    require_msg(arena != NULL, "region_attach_arena: arena cannot be NULL");
    r->arena = arena;
}

/* ════════════════════════════════════════════════════════════════════════════
   Cleanup registration
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Registers a cleanup hook — called LIFO on region_end()
 *
 * Returns false if the hook table is full (num_hooks == REGION_MAX_CLEANUP).
 * Increase REGION_MAX_CLEANUP if needed. A hook may call this while
 * region_end() runs it: the new hook is called next.
 *
 * @param r    Open Region (must not be NULL)
 * @param fn   Cleanup function — void fn(void* ctx); must not be NULL;
 *             must be a function of this type, and must keep
 *             region_end()'s hook rule (region_hook_rule)
 * @param ctx  Context passed to fn (may be NULL).
 *             The region never dereferences ctx: it passes it to fn unchanged.
 *             It may be any value, an integer converted to a pointer included,
 *             but not a pointer to an object that has ended, which C does not
 *             allow to be read (6.2.4p2). VERIFY-063 keeps the probe's goal
 *             here with this argument.
 * @return     true on success, false if table is full
 *
 * @pre  r != NULL && r->open
 * @pre  fn != NULL
 *
 * Complexity: O(1)
 */
/*@
  requires region_invariant(r);
  requires r->open;
  requires fn != \null;
  requires \valid_function(fn);
  assigns  r->cleanups[0 .. REGION_MAX_CLEANUP - 1], r->num_hooks;
  ensures  region_invariant(r);
  behavior full:
    assumes r->num_hooks >= REGION_MAX_CLEANUP;
    ensures \result == \false;
    ensures r->num_hooks == \old(r->num_hooks);
  behavior has_space:
    assumes r->num_hooks < REGION_MAX_CLEANUP;
    ensures \result == \true;
    ensures r->num_hooks == \old(r->num_hooks) + 1;
    ensures r->cleanups[\old(r->num_hooks)].fn  == fn;
    ensures r->cleanups[\old(r->num_hooks)].ctx == ctx;
  complete behaviors;
  disjoint behaviors;
*/
static inline bool region_register(Region* r, void (*fn)(void* ctx), void* ctx) {
    require_msg(r != NULL,  "region_register: r cannot be NULL");
    require_msg(r->open,    "region_register: region is not open");
    require_msg(fn != NULL, "region_register: fn cannot be NULL");

    if (r->num_hooks >= (usize)REGION_MAX_CLEANUP) {
        return false;
    }

    r->cleanups[r->num_hooks].fn  = fn;
    r->cleanups[r->num_hooks].ctx = ctx;
    r->num_hooks++;
    return true;
}

/* ════════════════════════════════════════════════════════════════════════════
   Parent tracking — disabled with CANON_NO_REGION_PARENT
   ════════════════════════════════════════════════════════════════════════════ */

#ifndef CANON_NO_REGION_PARENT

/**
 * @brief Sets the parent region (informational — parent is never auto-ended)
 *
 * Expresses nesting intent. region.h never dereferences parent for automatic
 * propagation — that is always the caller's responsibility. Useful for
 * diagnostic tools that walk the region tree.
 *
 * Absent when CANON_NO_REGION_PARENT is defined.
 *
 * @param r       Child region (must not be NULL, must be open)
 * @param parent  Parent region (must not be NULL, must be open)
 *
 * @pre  r != NULL && r->open
 * @pre  parent != NULL && parent->open
 *
 * Complexity: O(1)
 */
/*@
  requires region_invariant(r);
  requires r->open;
  requires \valid_read(parent);
  requires parent->open;
  assigns  r->parent;
  ensures  r->parent == parent;
  ensures  region_invariant(r);
*/
static inline void region_set_parent(Region* r, Region* parent) {
    require_msg(r != NULL,      "region_set_parent: r cannot be NULL");
    require_msg(r->open,        "region_set_parent: region is not open");
    require_msg(parent != NULL, "region_set_parent: parent cannot be NULL");
    require_msg(parent->open,   "region_set_parent: parent is not open");
    r->parent = parent;
}

#endif /* CANON_NO_REGION_PARENT */

/* ════════════════════════════════════════════════════════════════════════════
   Inspection
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Returns the region's ID, for this opening
 *
 * Returns REGION_ID_STATIC (0) if r == NULL. Take it anew after each
 * region_begin() ("ID design", above).
 *
 * Complexity: O(1)
 */
/*@
  requires r == \null || \valid_read(r);
  assigns  \nothing;
  behavior null:
    assumes r == \null;
    ensures \result == REGION_ID_STATIC;
  behavior nonnull:
    assumes r != \null;
    ensures \result == r->id;
  complete behaviors;
  disjoint behaviors;
*/
static inline region_id_t region_id(const Region* r) {
    return r ? r->id : REGION_ID_STATIC;
}

/**
 * @brief Returns true if the region is currently open
 *
 * Returns false if r == NULL.
 *
 * Complexity: O(1)
 */
/*@
  requires r == \null || \valid_read(r);
  assigns  \nothing;
  ensures  \result <==> (r != \null && r->open);
*/
static inline bool region_is_open(const Region* r) {
    return (r != NULL) && r->open;
}

/**
 * @brief Returns true if the region has a parent set
 *
 * Always returns false when CANON_NO_REGION_PARENT is defined.
 *
 * @pre The parent r names, if any, still exists: C does not allow a pointer
 *      to an object that has ended to be read, even to test it (6.2.4p2)
 *      (VERIFY-062)
 *
 * Complexity: O(1)
 */
#ifdef CANON_NO_REGION_PARENT
/*@
  requires r == \null || \valid_read(r);
  assigns  \nothing;
  ensures  \result == \false;
*/
#else
/*@
  requires r == \null || \valid_read(r);
  requires r == \null || \object_pointer(r->parent);   // VERIFY-062
  assigns  \nothing;
  ensures  \result <==> (r != \null && r->parent != \null);
*/
#endif
static inline bool region_has_parent(const Region* r) {
#ifdef CANON_NO_REGION_PARENT
    (void)r;
    return false;
#else
    return (r != NULL) && (r->parent != NULL);
#endif
}

/**
 * @brief Returns the number of registered cleanup hooks
 *
 * Returns 0 if r == NULL.
 *
 * Complexity: O(1)
 */
/*@
  requires r == \null || \valid_read(r);
  assigns  \nothing;
  behavior null:
    assumes r == \null;
    ensures \result == 0;
  behavior nonnull:
    assumes r != \null;
    ensures \result == r->num_hooks;
  complete behaviors;
  disjoint behaviors;
*/
static inline usize region_hook_count(const Region* r) {
    return r ? r->num_hooks : 0u;
}

/* ════════════════════════════════════════════════════════════════════════════
   Lifetime assertions
   ════════════════════════════════════════════════════════════════════════════
   Default:      debug builds only — compiled away under NDEBUG
   CANON_STRICT: always-on — propagated automatically from contract.h
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Asserts that the region is still open
 *
 * Call before using a borrowed value stamped with this region's ID.
 * Compiled away under NDEBUG unless CANON_STRICT is defined.
 *
 * @param r  Region to check (must not be NULL)
 *
 * Complexity: O(1)
 */
/*@
  requires r == \null || \valid_read(r);
  assigns  \nothing;
*/
static inline void region_assert_open(const Region* r) {
    ensure_msg(r != NULL, "region_assert_open: r cannot be NULL");
    ensure_msg(r->open,   "region_assert_open: region is closed — borrow may be invalid");
    /* Suppress unused-parameter warning when ensure_msg compiles away (NDEBUG
     * without CANON_STRICT). The parameter is genuinely used in debug builds. */
    (void)r;
}

/**
 * @brief Asserts that a borrow stamped with borrow_rid is still valid
 *
 * A borrow is valid if:
 *   - borrow_rid == REGION_ID_STATIC (static lifetime — always valid), OR
 *   - the region is open AND r->id == borrow_rid
 *
 * A borrow of an earlier opening of r has another ID only with
 * CANON_LIFETIME_DEBUG. Without it, it passes while r is open again ("ID
 * design", above).
 *
 * Compiled away under NDEBUG unless CANON_STRICT is defined.
 *
 * @param r          Region that owns the borrowed data (must not be NULL)
 * @param borrow_rid ID stamped on the borrow at creation time
 *
 * Complexity: O(1)
 */
/*@
  requires r == \null || \valid_read(r);
  assigns  \nothing;
*/
static inline void region_assert_borrow_valid(const Region* r, region_id_t borrow_rid) {
    if (borrow_rid == REGION_ID_STATIC) {
        return; /* static lifetime — always valid, no check needed */
    }
    ensure_msg(r != NULL,           "region_assert_borrow_valid: r cannot be NULL");
    ensure_msg(r->open,             "region_assert_borrow_valid: region is closed");
    ensure_msg(r->id == borrow_rid, "region_assert_borrow_valid: ID mismatch — another region, or an earlier opening");
    /* Suppress unused-parameter warning when ensure_msg compiles away (NDEBUG
     * without CANON_STRICT). The parameter is genuinely used in debug builds. */
    (void)r;
}

/* ════════════════════════════════════════════════════════════════════════════
   Note on automatic region_end

   Earlier versions of this header provided a REGION_SCOPE(name) macro that
   declared a Region and relied on core/scope.h's old SCOPE_DEFER { block }
   form to call region_end() at scope exit. Both the macro it depended on
   and the implicit semantics it promised have been removed:

     1. scope.h's SCOPE_DEFER { block } form could not deliver scope-exit
        semantics in pure C99 (cleanup ran at declaration, not at exit).
        It has been replaced with DEFER(expr) { body }, which delivers
        correct scope-exit semantics for normal fall-through and continue,
        but NOT for break, return, or outward goto.

     2. region_end() is load-bearing — it calls registered hooks, resets
        the attached arena, and invalidates all borrows stamped with this
        region's ID. Silently skipping it on an early return is exactly
        the kind of bug region.h exists to prevent.

     3. A REGION_SCOPE macro built on DEFER would silently inherit DEFER's
        exit-method limits, meaning region_end() would not fire on any
        early return or outward goto from inside the scope. This is the
        same category of bug the old header suffered from, in new clothes.

   The honest replacement is explicit. Call region_begin() and region_end()
   directly. For functions where the region's body runs to completion,
   wrap region_end() in a DEFER so the pairing is lexically visible:

       Region r;
       region_begin(&r);
       DEFER(region_end(&r)) {
           // run-to-completion work
       }

   For functions with error-return paths, use the goto cleanup pattern.
   region_end() at the bottom of the function in a single cleanup block
   is the auditable, certification-friendly shape, and it fires on every
   exit path including returns:

       Region r;
       int    rc = 0;
       region_begin(&r);

       if (step_one(&r)   != OK) { rc = ERR_ONE;   goto done; }
       if (step_two(&r)   != OK) { rc = ERR_TWO;   goto done; }
       rc = step_three(&r);

   done:
       region_end(&r);
       return rc;

   Both patterns are first-class in Canon-C. Use the one that matches
   the function's exit structure.
   ════════════════════════════════════════════════════════════════════════════ */

#endif /* CANON_CORE_REGION_H */
