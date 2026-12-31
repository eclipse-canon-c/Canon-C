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

#ifndef CANON_DATA_STRINGBUF_H
#define CANON_DATA_STRINGBUF_H

#if !defined(CANON_FREESTANDING) || defined(__FRAMAC__)
#include <stdarg.h>
/* cppcheck-suppress misra-c2012-21.6 ; MISRA-DEV-016 */
#include <stdio.h>
#endif
#include "core/primitives/memops.h"   /* strlen */

#include "core/primitives/types.h"
#include "core/primitives/sizes.h"
#include "core/primitives/contract.h"
#include "core/primitives/ptr.h"
#include "core/primitives/checked.h"
#include "core/memory.h"
#include "core/arena.h"
#include "core/slice.h"
#include "core/ownership.h"
#include "semantics/borrow.h"

#ifdef CANON_LIFETIME_DEBUG
    #include <stdint.h>                    /* uintptr_t */
    #include "core/primitives/lifetime.h"  /* region_id_t, lifetime_t */
#endif

#ifdef __FRAMAC__
/* ────────────────────────────────────────────────────────────────────────
   WP-only trusted axiom for vsnprintf (VERIFY-031, design item 5).

   Visible ONLY to Frama-C (__FRAMAC__), never to the C compiler. It is an
   ASSUMED specification: an extern prototype with no body, which WP takes
   as an axiom and never proves. diag.h's snprintf/fprintf pair is the
   precedent; this is the project's third trusted axiom.

   Design rule: the axiom states only the intersection of the libcs the
   project claims. `term` is ISO C's guarantee for a complete conversion
   (C11 7.21.6.12) and nothing more. It says nothing when \result < 0 and
   nothing that rules out failure, so it holds on glibc AND on musl, which
   fails with EOVERFLOW when n > INT_MAX (VERIFY-031 G2). It is weaker than
   diag.h's unconditional `term`, which rests on an environmental
   assumption this one does not need.

   `sep` encodes the restrict qualification of s and format, for the
   format's first byte only (G5). Separating the whole format string would
   put the strlen axiomatics into a trusted clause, which is the noise
   source VERIFY-017 recorded. The variadic arguments are invisible to the
   axiom, so the `%s`-argument half of G5 is documented, not verified.

   No \from clauses (WP ignores them). Frama-C's bundled libc declares its
   own spec for vsnprintf; the two merge (VERIFY-031 Q2 records what
   appears). vsnprintf is not itself variadic, so this binds whether or not
   the Variadic plugin translates the callers (Q1).
   ──────────────────────────────────────────────────────────────────────── */
/*@
  requires fmt_nonnull: format != \null;
  requires valid_buf:   \valid(s + (0 .. n - 1));
  requires sep:         \separated(s + (0 .. n - 1), format);
  assigns  s[0 .. n - 1];
  ensures  term: 0 <= \result < n ==> s[\result] == '\0';
*/
extern int vsnprintf(char *s, size_t n, const char *format, va_list arg);
#endif /* __FRAMAC__ */

/**
 * @file stringbuf.h
 * @brief Fixed-capacity incremental string builder (arena-backed or caller-owned buffer)
 *
 * StringBuf provides efficient, safe string concatenation and formatting into a
 * fixed-size buffer. It is deliberately NOT a growable string.
 *
 * Core ideas:
 * ────────────────────────────────────────────────────────────────────────────
 * - Capacity is fixed at initialization — no automatic growth or reallocation
 * - Always null-terminated — even when empty or after a failed append
 * - All appends return bool — fail gracefully and leave the string unchanged
 * - Two backing strategies: Arena-allocated (recommended) or caller-owned buffer
 * - Zero hidden state, no global variables, minimal overhead
 * - str_t / bytes_t views via stringbuf_as_str() / stringbuf_as_bytes()
 * - Tracked borrowed_str / borrowed_bytes views via the _as_borrowed_*
 *   accessors when borrows need to participate in the lifetime substrate
 *
 * Ownership model:
 * ────────────────────────────────────────────────────────────────────────────
 * StringBuf does not own its backing buffer. It borrows either a region of an
 * Arena (arena-backed) or a caller-owned char array (buffer-backed). All
 * pointer parameters are annotated with borrowed() from core/ownership.h to
 * make this explicit at every call site. The backing buffer must outlive every
 * StringBuf that views it.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * stringbuf.h is data/. It may include core/primitives/, core/, and semantics/.
 * No other data/ headers may be included here.
 *
 * Thread-safety:
 * ────────────────────────────────────────────────────────────────────────────
 * Each StringBuf instance is independent — no shared state.
 * Concurrent modifications require external synchronization.
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Requires C99 or later (vsnprintf, va_copy, inline)
 * - Uses <stdarg.h>, <stdio.h>, memops.h — no Canon-C replacements exist
 * - No platform-specific code
 * - With no C library (CANON_FREESTANDING) the two functions that format,
 *   stringbuf_append_fmt() and stringbuf_append_fmt_va(), are not there, and
 *   neither header is included; the rest is as it is (VERIFY-395)
 *
 * - <stdarg.h>: va_list/va_start/va_end are compiler ABI intrinsics — not a library concern
 * - <stdio.h>:  vsnprintf is the only way to implement printf-style formatting — no Canon-C substitute
 * - memops.h:   strlen required by stringbuf_append(const char*) — stringbuf_append_str(str_t)
 *               avoids it entirely if you prefer length-explicit call sites
 *
 * va_list double-pass contract:
 * ────────────────────────────────────────────────────────────────────────────
 * Both stringbuf_append_fmt and stringbuf_append_fmt_va use two vsnprintf
 * passes (measure, then write). Each pass requires a fresh va_list:
 *
 * - stringbuf_append_fmt:    One va_start / va_end around a call to
 *                            stringbuf_append_fmt_va, which does both passes
 *                            (VERIFY-031 G4: one formatting body).
 *
 * - stringbuf_append_fmt_va: The caller-supplied args must not be consumed.
 *                            Both the measure pass and the write pass each
 *                            receive their own va_copy. The original args is
 *                            left intact for the caller's va_end. This is the
 *                            only portable pattern on ABIs where va_list is an
 *                            array type (e.g. AArch64 AAPCS64) and therefore
 *                            non-replayable after use.
 *
 * Overflow safety:
 * ────────────────────────────────────────────────────────────────────────────
 * All length arithmetic uses checked_add() from core/primitives/checked.h.
 * No manual two-step overflow guards appear in this file.
 *
 * Lifetime tracking (define CANON_LIFETIME_DEBUG before including):
 * ────────────────────────────────────────────────────────────────────────────
 *   - Embeds a lifetime_t lt field (id + open) on the StringBuf.
 *   - stringbuf_init_arena() and stringbuf_init_buffer() open a fresh
 *     lifetime, with an ID that no owner has had (core/primitives/
 *     lifetime.h). Borrows constructed via stringbuf_as_borrowed_str(),
 *     stringbuf_as_borrowed_bytes(), or stringbuf_buffer_as_borrowed_bytes()
 *     capture this ID.
 *   - stringbuf_close() CLOSES the lifetime (lt.open = false). Any
 *     borrow captured prior to close fires require_msg via
 *     lifetime_assert_valid() on the next read.
 *   - Mutating operations (append, append_char, append_fmt, append_n,
 *     append_str, clear, truncate) do NOT restamp. StringBuf has fixed
 *     capacity and never reallocates — the backing buffer's address is
 *     stable for the StringBuf's whole lifetime. A view captured before
 *     a clear or append still points at valid memory; the substrate
 *     does not catch use-of-truncated-characters or use-of-stale-len,
 *     consistent with the dynstring docblock. Appending such a view back
 *     into the same StringBuf is well-defined: the bytes are moved with
 *     memmove semantics (VERIFY-031 G1).
 *   - Arena resets: if a StringBuf was initialized via stringbuf_init_arena
 *     and the Arena is reset, the StringBuf's data pointer becomes
 *     dangling. The StringBuf's lt does NOT track this — the Arena
 *     tracks its own lifetime, and callers needing arena-reset-resilience
 *     should additionally capture the Arena's lt. Mixing both gives full
 *     coverage: the StringBuf's lt catches stringbuf_close; the Arena's
 *     lt catches arena_reset.
 *   Zero cost in release builds — struct layout is identical without the flag.
 *
 * Performance:
 * ────────────────────────────────────────────────────────────────────────────
 * - append:            O(n) where n = appended string length
 * - append_char:       O(1)
 * - append_fmt:        O(n) — two vsnprintf passes (measure then write)
 * - append_n:          O(min(n, strlen(s)))
 * - append_str:        O(n) — accepts str_t directly, no strlen needed
 * - as_str / as_bytes: O(1) — view construction
 * - All queries:       O(1)
 * - No allocations after initialization
 *
 * Important limitations:
 * ────────────────────────────────────────────────────────────────────────────
 * - Once full, all appends fail (return false) — buffer is unchanged
 * - capacity includes the null terminator — usable chars = capacity - 1
 * - Arena-backed buffers become invalid after arena_reset()
 * - No reserve, grow, or realloc functions — by design
 *
 * Quick start:
 * ```c
 * #include "data/stringbuf.h"
 *
 * // Arena-backed (recommended)
 * StringBuf sb;
 * if (!stringbuf_init_arena(&sb, &arena, 1024)) { ... }
 * stringbuf_append(&sb, "Hello, ");
 * stringbuf_append_fmt(&sb, "%s!", name);
 * printf("%s\n", stringbuf_str(&sb));
 *
 * // Stack-backed (zero allocation)
 * char buf[256];
 * StringBuf path;
 * stringbuf_init_buffer(&path, buf, sizeof(buf));
 * stringbuf_append(&path, "/home/user/");
 * stringbuf_append(&path, filename);
 *
 * // str_t / bytes_t views (untracked)
 * str_t   sv = stringbuf_as_str(&sb);     // borrowed, no copy
 * bytes_t bv = stringbuf_as_bytes(&sb);   // raw byte view
 *
 * // Tracked views (CANON_LIFETIME_DEBUG)
 * borrowed_str   bs = stringbuf_as_borrowed_str(&sb);
 * borrowed_bytes bb = stringbuf_as_borrowed_bytes(&sb);
 * // ... use them ...
 * stringbuf_close(&sb);   // invalidates bs and bb
 * ```
 *
 * @sa core/slice.h       — str_t, bytes_t used for views
 * @sa core/ownership.h   — borrowed() annotation used throughout
 * @sa semantics/borrow.h — borrowed_str / borrowed_bytes for tracked views
 * @sa data/vec/vec_fmt.h — format a vec into a StringBuf
 */

/* ════════════════════════════════════════════════════════════════════════════
   StringBuf struct
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Fixed-capacity string builder
 *
 * Invariants:
 * - data[len] == '\0' (always null-terminated)
 * - len < capacity (always room for null terminator)
 * - If arena != NULL, data was allocated from that arena
 *
 * Do not access or modify fields directly — use the provided functions.
 *
 * Memory layout:
 * - sizeof(StringBuf) = sizeof(Arena*) + sizeof(char*) + 2*sizeof(usize)
 *   [+ sizeof(lifetime_t) under CANON_LIFETIME_DEBUG]
 */
typedef struct {
    borrowed(Arena*) arena;    ///< Backing arena (NULL = caller-owned buffer); not owned
    char*            data;     ///< Buffer pointer (always null-terminated when valid)
    usize            len;      ///< Current string length (excluding '\0')
    usize            capacity; ///< Total buffer size including space for '\0'
#ifdef CANON_LIFETIME_DEBUG
    lifetime_t       lt;       ///< [debug] Lifetime token: id + open
#endif
} StringBuf;

/* ════════════════════════════════════════════════════════════════════════════
   Formal specification (ACSL) — VERIFY-031
   ════════════════════════════════════════════════════════════════════════════
   Verified configuration: -DCANON_NO_REQUIRE -DNDEBUG, CANON_LIFETIME_DEBUG
   off (the borrow.h precedent, OWN-001 §7). Model Typed+Cast.

   STATUS — VERIFY-031 run 2 (report-only). Run 1 (CI #1319, f6e54ca) put
   these contracts on the unfixed bodies; run 2 applies the fixes:
     G1  the helper copies with mem_move, so a view captured before
         clear/truncate may be appended back (well-defined, memmove
         semantics); the helper's separation @pre is gone.
     G2  vsnprintf's size is needed + 1, never the remaining capacity
         (POSIX: n > INT_MAX fails with EOVERFLOW; musl enforces it).
     G3  a failed write pass restores data[len] = '\0'.
     G4  stringbuf_append_fmt is a wrapper over stringbuf_append_fmt_va.
     G5  the format string must not point into [data+len, data+capacity)
         — stated in the docs and as fmt_sep below.
     G6  the helper's add_len > 0 @pre is gone (stringbuf_append("") passes
         0, and the helper is correct for 0).
   Plus one contract omission run 1 exposed: the helper read sb->len
   without requiring \valid(sb) (stringbuf_wf does not include it; the
   public functions get it from stringbuf_ok).
   Run 3: stringbuf_append_fmt repeats _va's NULL/zero-state guard (WP
   frames a call with the callee's top-level assigns), and append_n's loop
   carries the range-validity invariant `readable`.

   stringbuf_wf has exactly the five clauses VERIFY-031 fixed before any
   contract was written:
     1. data != NULL                      header invariant (initialised)
     2. len < capacity                    header invariant
     3. data[0 .. capacity-1] writable    ownership paragraph, memory form
     4. the struct is not inside its own buffer   ditto
     5. data[len] == '\0'                 header invariant
   The header's third invariant (arena provenance) is not encoded: it is
   provenance, not a property of the state.

   The "zero state" (sb != NULL, data == NULL: a `StringBuf z = {0}`) is
   what the NULL-safe functions document as "uninitialised"; each gets a
   behaviour for it with the documented result.

   Not claimed (VERIFY-031 design item 7): the characters of a formatted
   append, which vsnprintf chooses (every other append says which it added:
   VERIFY-396); strlen(data) == len
   (embedded NULs are legal); arena provenance; anything under
   CANON_LIFETIME_DEBUG; that a formatted append succeeds; the %s half of
   G5.
   ════════════════════════════════════════════════════════════════════════════ */

/*@
  predicate stringbuf_wf(StringBuf *sb) =
    sb->data != \null &&
    sb->len < sb->capacity &&
    \valid(sb->data + (0 .. sb->capacity - 1)) &&
    \separated(sb, sb->data + (0 .. sb->capacity - 1)) &&
    sb->data[sb->len] == '\0';

  // sb points at a readable struct that is either well-formed or in the
  // zero state. The precondition of every function that dereferences sb.
  predicate stringbuf_ok(StringBuf *sb) =
    \valid(sb) && (sb->data == \null || stringbuf_wf(sb));

  // The string value data[0 .. len] (terminator included) is the same at
  // L1 and L2. VERIFY-031's `failure_unchanged`.
  predicate stringbuf_unchanged{L1, L2}(StringBuf *sb) =
    \at(sb->len, L1) == \at(sb->len, L2) &&
    \at(sb->data, L1) == \at(sb->data, L2) &&
    \at(sb->capacity, L1) == \at(sb->capacity, L2) &&
    \forall integer i; 0 <= i <= \at(sb->len, L1) ==>
        \at(sb->data[i], L1) == \at(sb->data[i], L2);

  // The first n bytes are the same at L1 and L2 (the prefix an append
  // must not disturb).
  predicate stringbuf_prefix{L1, L2}(StringBuf *sb, integer n) =
    \at(sb->data, L1) == \at(sb->data, L2) &&
    \forall integer i; 0 <= i < n ==>
        \at(sb->data[i], L1) == \at(sb->data[i], L2);

  // stringbuf_append_n's reading precondition, stated as exactly what the
  // loop reads: every byte up to and including the first NUL, or the
  // first n bytes, whichever comes first, is readable. It is weaker than
  // Frama-C's valid_read_nstring (which demands all n bytes OR a whole
  // valid string), so it admits every caller the documentation admits.
  predicate stringbuf_nreadable(char *s, integer n) =
    \forall integer i; 0 <= i < n ==>
      (\forall integer j; 0 <= j < i ==> s[j] != '\0') ==>
        \valid_read(s + i);
*/

/* ════════════════════════════════════════════════════════════════════════════
   Internal: lifetime helpers (compiled away in release)
   ════════════════════════════════════════════════════════════════════════════
   When CANON_LIFETIME_DEBUG is enabled, a StringBuf exposes a lifetime_t
   that borrows constructed via the _as_borrowed_* accessors can capture
   and validate against. The helpers below manage the (id, open) pair
   across the StringBuf lifecycle:

     stringbuf_lifetime_open_(sb)
       Called by stringbuf_init_arena and stringbuf_init_buffer. Draws a
       fresh id from lifetime.h's generator, which gives none twice
       (OWN-004), and marks the lifetime open.

     stringbuf_lifetime_close_(sb)
       Called by stringbuf_close. Marks the lifetime closed, which makes
       any subsequent borrow read fire lifetime_assert_valid.

   There is intentionally no restamp helper — StringBuf has fixed
   capacity and never relocates its backing buffer. Append / clear /
   truncate operations do not invalidate borrows on the data array.
   See file docblock for the substrate's honesty boundary.

   In release builds (CANON_LIFETIME_DEBUG undefined) both helpers are
   no-ops — the StringBuf struct does not have an lt field and no code
   touches it.
   ════════════════════════════════════════════════════════════════════════════ */

#ifdef CANON_LIFETIME_DEBUG
    /* The ids: from lifetime.h's generator, by this named call.
     *
     * Its counter is a `static` inside a `static inline` function, so
     * each translation unit has its own copy and increments are TU-local.
     * An id holds the count, and in its upper half the address of the
     * counter, which says which TU's it is. So no two StringBufs get one
     * id, initialized in the same TU or in different ones (OWN-004). The
     * same ids serve vec / deque / pq / hashmap / dynvec / smallvec /
     * dynstring / bitset, Arena, Pool and Region.
     *
     * Why the struct's address would not do: StringBuf's init functions
     * take the struct by pointer (not by value), so a StringBuf
     * initialized again has the address it had. The count tells the two
     * apart: it guarantees that sequential init / close / init
     * cycles on the same StringBuf slot produce different ids, so
     * borrows captured before close cannot silently re-validate against
     * the post-init StringBuf.
     *
     * Thread safety: the counter is lifetime.h's, atomic where
     * CANON_LIFETIME_ATOMIC_IDS is 1. Its plain fallback (0) can collide
     * under concurrent init or close (docs/thread-safety.md, section 3).
     *
     * REGION_ID_STATIC (0) is reserved, and the generator never gives it
     * (VERIFY-021 proves so, at its level 4).
     */
    /* Delegates to the single shared generator in
     * core/primitives/lifetime.h — see docs/thread-safety.md for the
     * concurrency contract on token generation. */
    static inline region_id_t stringbuf_lifetime_next_id_(void) {
        return canon_lifetime_next_id_();
    }
#endif

/*@ assigns \nothing; */
static inline void stringbuf_lifetime_open_(StringBuf* sb) {
#ifdef CANON_LIFETIME_DEBUG
    sb->lt.id   = stringbuf_lifetime_next_id_();
    sb->lt.open = true;
#endif
    (void)sb;
}

/*@ assigns \nothing; */
static inline void stringbuf_lifetime_close_(StringBuf* sb) {
#ifdef CANON_LIFETIME_DEBUG
    sb->lt.open = false;
#endif
    (void)sb;
}

/* ════════════════════════════════════════════════════════════════════════════
   Constructors
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Initializes StringBuf using an Arena-allocated buffer (recommended)
 *
 * @param sb          Pointer to uninitialized StringBuf
 * @param arena       Valid, initialized Arena (borrowed — StringBuf does not own it)
 * @param initial_cap Total capacity including null terminator (must be > 1)
 * @return true on success, false if the arena cannot satisfy the allocation
 *
 * @pre sb != NULL, arena != NULL, initial_cap > 1
 *
 * @post On success: sb->data[0] == '\0', sb->len == 0, sb->capacity == initial_cap
 *
 * Lifetime (CANON_LIFETIME_DEBUG): opens a fresh lifetime token on success.
 * No owner has had its ID (core/primitives/lifetime.h). Borrows
 * constructed via _as_borrowed_* carry this ID. On allocation failure
 * the lifetime is NOT opened — the StringBuf is left in an uninitialized
 * state and any borrow read against it would fire (captured_id stays 0
 * but source_open stays false from the unwritten struct).
 *
 * Performance:
 * - Time:  O(1) — single arena bump
 * - Space: O(initial_cap) consumed from arena
 */
/*@
  requires valid_sb:    \valid(sb);
  requires arena_ok:    arena_invariant(arena);
  requires cap_ok:      initial_cap > 1;
  requires sep_arena:   \separated(sb, arena);
  // sb may live in the arena's used part (allocated earlier from the same
  // arena), but not in the free tail the new buffer will come from.
  requires sep_storage: \separated(sb,
                          ((char *)arena->buffer) + (arena->offset .. arena->capacity - 1));
  assigns *sb, *arena,
          ((char *)arena->buffer)[arena->offset .. arena->capacity - 1];
  ensures arena_kept:   arena_invariant(arena);
  ensures init_ok:      \result ==>
                          stringbuf_wf(sb) && sb->len == 0 &&
                          sb->capacity == initial_cap && sb->arena == arena;
*/
static inline bool stringbuf_init_arena(
        borrowed(StringBuf*) sb,
        borrowed(Arena*)     arena,
        usize                initial_cap)
{
    require_msg(sb != NULL,      "stringbuf_init_arena: sb cannot be NULL");
    require_msg(arena != NULL,   "stringbuf_init_arena: arena cannot be NULL");
    require_msg(initial_cap > 1u, "stringbuf_init_arena: initial_cap must be > 1");

    char* buf = (char*)arena_alloc(arena, initial_cap);
    if (!buf) { return false; }

    buf[0] = '\0';
    sb->arena    = arena;
    sb->data     = buf;
    sb->len      = 0;
    sb->capacity = initial_cap;
    stringbuf_lifetime_open_(sb);
    return true;
}

/**
 * @brief Initializes StringBuf with a caller-owned fixed buffer
 *
 * @param sb     Pointer to uninitialized StringBuf
 * @param buffer Pointer to char buffer (borrowed — must remain valid for StringBuf lifetime)
 * @param cap    Total capacity including null terminator (must be > 1)
 *
 * @pre sb != NULL, buffer != NULL, cap > 1
 *
 * @post sb->data == buffer, sb->data[0] == '\0', sb->arena == NULL
 *
 * Lifetime (CANON_LIFETIME_DEBUG): opens a fresh lifetime token. Same
 * derivation as stringbuf_init_arena.
 *
 * Performance:
 * - Time:  O(1)
 * - Space: O(1) — no allocation
 */
/*@
  requires valid_sb:  \valid(sb);
  requires cap_ok:    cap > 1;
  requires valid_buf: \valid(buffer + (0 .. cap - 1));
  requires sep:       \separated(sb, buffer + (0 .. cap - 1));
  assigns *sb, buffer[0];
  ensures wf:     stringbuf_wf(sb);
  ensures fields: sb->data == buffer && sb->len == 0 &&
                  sb->capacity == cap && sb->arena == \null;
*/
static inline void stringbuf_init_buffer(
        borrowed(StringBuf*) sb,
        borrowed(char*)      buffer,
        usize                cap)
{
    require_msg(sb != NULL,     "stringbuf_init_buffer: sb cannot be NULL");
    require_msg(buffer != NULL, "stringbuf_init_buffer: buffer cannot be NULL");
    require_msg(cap > 1u,        "stringbuf_init_buffer: cap must be > 1");

    buffer[0] = '\0';
    sb->arena    = NULL;
    sb->data     = buffer;
    sb->len      = 0;
    sb->capacity = cap;
    stringbuf_lifetime_open_(sb);
}

/**
 * @brief Closes the StringBuf's lifetime — invalidates outstanding borrowed views
 *
 * The StringBuf's storage (the caller-provided buffer or arena allocation)
 * is NOT freed — StringBuf never owned it. This function exists purely to
 * signal "I'm done with this StringBuf; any borrowed views captured against
 * it should now fail." It is the symmetric counterpart of the init functions.
 *
 * NULL-safe: stringbuf_close(NULL) is a no-op.
 *
 * Lifetime (CANON_LIFETIME_DEBUG): CLOSES the lifetime (lt.open = false).
 * Any borrowed_str / borrowed_bytes that captured this StringBuf's ID will
 * fire require_msg on the next read. The lifetime is reopened only by a
 * fresh stringbuf_init_arena or stringbuf_init_buffer.
 *
 * In release builds (CANON_LIFETIME_DEBUG undefined): this function
 * compiles to nothing — it is purely a substrate hook. Callers that do
 * not opt into lifetime tracking may still call it freely; it costs
 * nothing.
 *
 * @param sb StringBuf to close (NULL-safe)
 *
 * Performance: O(1)
 */
/*@
  requires sb == \null || \valid(sb);
  assigns \nothing;
*/
static inline void stringbuf_close(borrowed(StringBuf*) sb) {
    if (!sb) { return; }
    stringbuf_lifetime_close_(sb);
}

/* ════════════════════════════════════════════════════════════════════════════
   Internal: common append-bytes helper
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Core append implementation — copies add_len bytes from src into sb.
 *
 * Called by all append variants after they have resolved src and add_len.
 * Not part of the public API — internal linkage only.
 *
 * Overflow safety:
 *   checked_add(sb->len, add_len, &end) guards sb->len + add_len.
 *   checked_add(end, 1u, &with_nul)     guards the +1 for the null terminator.
 *   Both must succeed and with_nul must not exceed capacity.
 *
 * Copies with mem_move, so src may point into sb's own buffer — including
 * a view captured before stringbuf_clear()/stringbuf_truncate(), whose
 * bytes may now overlap the destination (VERIFY-031 G1). The bytes
 * appended are the bytes src held at the call, as memmove defines.
 *
 * add_len == 0 is allowed: nothing is copied and the terminator is
 * rewritten in place (VERIFY-031 G6 — stringbuf_append("") passes 0).
 *
 * @pre sb != NULL && sb->data != NULL
 * @pre src != NULL
 * @pre [src, src+add_len) readable
 */
/*@
  requires valid_sb:   \valid(sb);
  requires wf:         stringbuf_wf(sb);
  requires src_nonnull: src != \null;
  requires src_read:   \valid_read(src + (0 .. add_len - 1));
  assigns sb->len, sb->data[sb->len .. sb->capacity - 1];
  ensures fits:   \result <==> \old(sb->len) + add_len + 1 <= \old(sb->capacity);
  ensures grown:  \result ==> sb->len == \old(sb->len) + add_len;
  ensures content: \result ==> \forall integer i; 0 <= i < add_len ==>
                     sb->data[\old(sb->len) + i] == \at(src[i], Pre);
  ensures wf_ok:  \result ==> stringbuf_wf(sb);
  ensures failure_unchanged: !\result ==> stringbuf_unchanged{Pre, Post}(sb);
  ensures prefix: stringbuf_prefix{Pre, Post}(sb, \old(sb->len));
*/
static inline bool stringbuf_append_bytes(
        borrowed(StringBuf*)  sb,
        borrowed(const char*) src,
        usize                 add_len)
{
    usize end;
    usize with_nul;

    if (!checked_add(sb->len, add_len, &end))   { return false; }
    if (!checked_add(end, 1u, &with_nul))        { return false; }
    if (with_nul > sb->capacity)                 { return false; }

    mem_move((u8*)sb->data + sb->len, src, add_len);
    sb->len = end;
    sb->data[sb->len] = '\0';
    return true;
}

/* ════════════════════════════════════════════════════════════════════════════
   Append operations
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Appends a null-terminated C string (bounds-checked)
 *
 * Prefer stringbuf_append_str() at call sites that already hold a str_t
 * to avoid the strlen scan.
 *
 * @param sb StringBuf to append to
 * @param s  Null-terminated string to append (NULL = no-op, returns true)
 * @return true on success, false if insufficient space
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT restamp. Buffer address is
 * unchanged; existing borrows still point at valid memory. A borrow's
 * captured len may now be stale relative to the new logical len, but
 * the substrate does not catch this — see the file docblock.
 *
 * Performance: O(strlen(s))
 */
/*@
  requires sb_ok:  sb == \null || stringbuf_ok(sb);
  requires s_ok:   s == \null || valid_read_string(s);
  assigns sb->len, sb->data[sb->len .. sb->capacity - 1];
  behavior no_buffer:
    assumes sb == \null || sb->data == \null;
    assigns \nothing;
    ensures \result == \false;
    ensures unchanged: sb != \null ==> stringbuf_unchanged{Pre, Post}(sb);
  behavior no_source:
    assumes sb != \null && sb->data != \null && s == \null;
    assigns \nothing;
    ensures \result == \true;
    ensures unchanged: sb != \null ==> stringbuf_unchanged{Pre, Post}(sb);
  behavior append:
    assumes sb != \null && sb->data != \null && s != \null;
    ensures fits:   \result <==>
                      \old(sb->len) + \at(strlen(s), Pre) + 1 <= \old(sb->capacity);
    ensures grown:  \result ==> sb->len == \old(sb->len) + \at(strlen(s), Pre);
    ensures content: \result ==> \forall integer i; 0 <= i < \at(strlen(s), Pre) ==>
                       sb->data[\old(sb->len) + i] == \at(s[i], Pre);
    ensures wf_ok:  \result ==> stringbuf_wf(sb);
    ensures failure_unchanged: !\result ==> stringbuf_unchanged{Pre, Post}(sb);
    ensures prefix: stringbuf_prefix{Pre, Post}(sb, \old(sb->len));
  complete behaviors;
  disjoint behaviors;
*/
static inline bool stringbuf_append(
        borrowed(StringBuf*)  sb,
        borrowed(const char*) s)
{
    if (!sb || !sb->data) { return false; }
    if (!s) { return true; }
    return stringbuf_append_bytes(sb, s, (usize)strlen(s));
}

/**
 * @brief Appends a str_t view (no null terminator required in source)
 *
 * Accepts the canonical str_t type from core/slice.h directly.
 * Length is taken from s.len — no strlen scan needed.
 *
 * @param sb StringBuf to append to
 * @param s  str_t view to append (empty str_t = no-op, returns true)
 * @return true on success, false if insufficient space
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT restamp. Same rationale as
 * stringbuf_append.
 *
 * Performance: O(s.len)
 */
/*@
  requires sb_ok: sb == \null || stringbuf_ok(sb);
  requires s_ok:  (s.ptr != \null && s.len > 0) ==>
                    \valid_read(s.ptr + (0 .. s.len - 1));
  assigns sb->len, sb->data[sb->len .. sb->capacity - 1];
  behavior no_buffer:
    assumes sb == \null || sb->data == \null;
    assigns \nothing;
    ensures \result == \false;
    ensures unchanged: sb != \null ==> stringbuf_unchanged{Pre, Post}(sb);
  behavior no_source:
    assumes sb != \null && sb->data != \null && (s.ptr == \null || s.len == 0);
    assigns \nothing;
    ensures \result == \true;
    ensures unchanged: sb != \null ==> stringbuf_unchanged{Pre, Post}(sb);
  behavior append:
    assumes sb != \null && sb->data != \null && s.ptr != \null && s.len > 0;
    ensures fits:   \result <==> \old(sb->len) + s.len + 1 <= \old(sb->capacity);
    ensures grown:  \result ==> sb->len == \old(sb->len) + s.len;
    ensures content: \result ==> \forall integer i; 0 <= i < s.len ==>
                       sb->data[\old(sb->len) + i] == \at(s.ptr[i], Pre);
    ensures wf_ok:  \result ==> stringbuf_wf(sb);
    ensures failure_unchanged: !\result ==> stringbuf_unchanged{Pre, Post}(sb);
    ensures prefix: stringbuf_prefix{Pre, Post}(sb, \old(sb->len));
  complete behaviors;
  disjoint behaviors;
*/
static inline bool stringbuf_append_str(
        borrowed(StringBuf*) sb,
        str_t                s)
{
    if (!sb || !sb->data)     { return false; }
    if (!s.ptr || (s.len == 0u)) { return true; }
    return stringbuf_append_bytes(sb, s.ptr, s.len);
}

/**
 * @brief Appends a single character
 *
 * @param sb StringBuf to append to
 * @param c  Character to append
 * @return true on success, false if buffer full
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT restamp. Same rationale as
 * stringbuf_append.
 *
 * Performance: O(1)
 */
/*@
  requires sb_ok: sb == \null || stringbuf_ok(sb);
  assigns sb->len, sb->data[sb->len .. sb->capacity - 1];
  behavior no_buffer:
    assumes sb == \null || sb->data == \null;
    assigns \nothing;
    ensures \result == \false;
    ensures unchanged: sb != \null ==> stringbuf_unchanged{Pre, Post}(sb);
  behavior append:
    assumes sb != \null && sb->data != \null;
    ensures fits:    \result <==> \old(sb->len) + 2 <= \old(sb->capacity);
    ensures grown:   \result ==> sb->len == \old(sb->len) + 1;
    ensures content: \result ==> sb->data[\old(sb->len)] == c;
    ensures wf_ok:   \result ==> stringbuf_wf(sb);
    ensures failure_unchanged: !\result ==> stringbuf_unchanged{Pre, Post}(sb);
    ensures prefix:  stringbuf_prefix{Pre, Post}(sb, \old(sb->len));
  complete behaviors;
  disjoint behaviors;
*/
static inline bool stringbuf_append_char(
        borrowed(StringBuf*) sb,
        char                 c)
{
    usize with_nul;

    if (!sb || !sb->data) { return false; }
    /* Need room for c plus the null terminator: len + 2 <= capacity.
     * checked_add guards against len already being at USIZE_MAX. */
    if (!checked_add(sb->len, 2u, &with_nul)) { return false; }
    if (with_nul > sb->capacity)              { return false; }

    sb->data[sb->len] = c;
    sb->len++;
    sb->data[sb->len]   = '\0';
    return true;
}

#if !defined(CANON_FREESTANDING) || defined(__FRAMAC__)   /* vsnprintf is the C library's */
/**
 * @brief Appends formatted text using an existing va_list
 *
 * Both the measure pass and the write pass receive their own va_copy so
 * that the original args is never consumed. The caller retains full
 * responsibility for va_end(args) as normal.
 *
 * va_list portability:
 *   On ABIs where va_list is an array type (e.g. AArch64 AAPCS64), a va_list
 *   cannot be replayed after use — even by value assignment. va_copy is the
 *   only portable solution. Both passes use independent va_copy instances;
 *   the original args is left intact throughout.
 *
 * On failure the string (data[0 .. len], terminator included) is
 * unchanged; bytes past the terminator may have been overwritten.
 *
 * @pre The same separation as stringbuf_append_fmt(): neither fmt nor a %s
 *      argument may read data[len] or a byte after it. The buffer's own text,
 *      whose '\0' that is, is no argument for a %s.
 *
 * @param sb   StringBuf to append to
 * @param fmt  Format string
 * @param args va_list of arguments (caller manages va_start/va_end)
 * @return true on success, false on failure
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT restamp. Same rationale as
 * stringbuf_append.
 *
 * Performance: O(n) — two vsnprintf passes via va_copy
 */
/*@
  requires sb_ok:   sb == \null || stringbuf_ok(sb);
  requires fmt_ok:  fmt == \null || valid_read_string(fmt);
  requires fmt_sep: (sb == \null || fmt == \null || sb->data == \null) ||
                    \separated(fmt, sb->data + (sb->len .. sb->capacity - 1));
  assigns sb->len, sb->data[sb->len .. sb->capacity - 1];
  behavior no_buffer:
    assumes sb == \null || fmt == \null || sb->data == \null;
    assigns \nothing;
    ensures \result == \false;
    ensures unchanged: sb != \null ==> stringbuf_unchanged{Pre, Post}(sb);
  behavior format:
    assumes sb != \null && fmt != \null && sb->data != \null;
    ensures grown:  \result ==> \old(sb->len) <= sb->len;
    ensures wf_ok:  \result ==> stringbuf_wf(sb);
    ensures failure_unchanged: !\result ==> stringbuf_unchanged{Pre, Post}(sb);
    ensures prefix: stringbuf_prefix{Pre, Post}(sb, \old(sb->len));
  complete behaviors;
  disjoint behaviors;
*/
static inline CANON_PRINTF_(2, 0) bool stringbuf_append_fmt_va(
        borrowed(StringBuf*)  sb,
        borrowed(const char*) fmt,
        va_list               args)
{
    va_list measure_args;
    va_list write_args;
    int     needed_i;
    usize   needed;
    usize   end;
    usize   with_nul;
    int     written;

    if (!sb || !fmt || !sb->data) { return false; }

    /* Pass 1: measure — independent copy so original args is not consumed */
    va_copy(measure_args, args);
    needed_i = vsnprintf(NULL, 0, fmt, measure_args);
    va_end(measure_args);

    if (needed_i < 0) { return false; }
    needed = (usize)needed_i;

    if (!checked_add(sb->len, needed, &end))  { return false; }
    if (!checked_add(end, 1u, &with_nul))      { return false; }
    if (with_nul > sb->capacity)               { return false; }

    /* Pass 2: write — second independent copy, original args still intact.
     * The size is exactly needed + 1 (= with_nul - len), never the whole
     * remaining capacity: POSIX requires vsnprintf to fail with EOVERFLOW
     * when n > INT_MAX, and musl does (VERIFY-031 G2). */
    va_copy(write_args, args);
    written = vsnprintf(
        (char*)((u8*)sb->data + sb->len),
        with_nul - sb->len,
        fmt, write_args);
    va_end(write_args);

    if ((written < 0) || ((usize)written != needed)) {
        /* The write pass may already have overwritten data[len]; restore
         * the terminator so the string is unchanged (VERIFY-031 G3). */
        sb->data[sb->len] = '\0';
        return false;
    }
    sb->len = end;
    return true;
}

/**
 * @brief Appends formatted text (printf-style)
 *
 * A wrapper around stringbuf_append_fmt_va(): it opens the argument list,
 * delegates, and closes it again (VERIFY-031 G4 — one formatting body,
 * not two copies of it).
 *
 * On failure the string (data[0 .. len], terminator included) is
 * unchanged. Bytes past the terminator may have been overwritten by a
 * failed write pass; they are not part of the string.
 *
 * @pre Neither fmt nor what a conversion reads (e.g. a %s string, its '\0'
 *      included) may reach data[len] or a byte after it — the region this
 *      call writes. vsnprintf's buffer and format are restrict-qualified,
 *      and overlapping copies are undefined (C11 7.21.6.5). (VERIFY-031 G5.
 *      The fmt half is verified as fmt_sep; the argument half is invisible
 *      to the verifier and is documentation.)
 *
 * @warning So the buffer's own text cannot be a %s argument: its '\0' is
 *      data[len], the first byte written, and with "<%s>" the conversion then
 *      reads on into what it writes. The result is wrong text, with true or
 *      with false, and nothing checks it. (This comment called it legal until
 *      VERIFY-385.) Append the buffer's own text with
 *        stringbuf_append_str(&sb, stringbuf_as_str(&sb));
 *      which allows it, or give the conversion a precision that ends inside
 *      the text ("%.*s"), or format into another buffer. DynString's
 *      dynstring_append_fmt() accepts its own text.
 *
 * @param sb  StringBuf to append to
 * @param fmt printf-style format string
 * @param ... Format arguments
 * @return true on success, false on failure or insufficient space
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT restamp. Same rationale as
 * stringbuf_append.
 *
 * Performance: O(n) — two vsnprintf passes
 */
/*@
  requires sb_ok:   sb == \null || stringbuf_ok(sb);
  requires fmt_ok:  fmt == \null || valid_read_string(fmt);
  requires fmt_sep: (sb == \null || fmt == \null || sb->data == \null) ||
                    \separated(fmt, sb->data + (sb->len .. sb->capacity - 1));
  assigns sb->len, sb->data[sb->len .. sb->capacity - 1];
  behavior no_buffer:
    assumes sb == \null || fmt == \null || sb->data == \null;
    assigns \nothing;
    ensures \result == \false;
    ensures unchanged: sb != \null ==> stringbuf_unchanged{Pre, Post}(sb);
  behavior format:
    assumes sb != \null && fmt != \null && sb->data != \null;
    ensures grown:  \result ==> \old(sb->len) <= sb->len;
    ensures wf_ok:  \result ==> stringbuf_wf(sb);
    ensures failure_unchanged: !\result ==> stringbuf_unchanged{Pre, Post}(sb);
    ensures prefix: stringbuf_prefix{Pre, Post}(sb, \old(sb->len));
  complete behaviors;
  disjoint behaviors;
*/
static inline CANON_PRINTF_(2, 3) bool stringbuf_append_fmt(
        borrowed(StringBuf*)  sb,
        borrowed(const char*) fmt,
        ...)
{
    va_list args;
    bool    ok;

    /* The same guard as stringbuf_append_fmt_va's, repeated here on
     * purpose: WP frames a call with the callee's top-level assigns, not
     * with the behaviour that applies, so without a local early return the
     * no_buffer behaviour's `assigns \nothing` is unprovable (VERIFY-031
     * run 2). */
    if (!sb || !fmt || !sb->data) { return false; }

    va_start(args, fmt);
    ok = stringbuf_append_fmt_va(sb, fmt, args);
    va_end(args);
    return ok;
}
#endif

/**
 * @brief Appends at most n characters from string s
 *
 * Appends min(n, strlen(s)) characters. Stops at the first null byte
 * in s or after n characters, whichever comes first.
 *
 * @param sb StringBuf to append to
 * @param s  Source string (NULL = no-op, returns true)
 * @param n  Maximum number of characters to append
 * @return true on success, false if insufficient space
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT restamp. Same rationale as
 * stringbuf_append.
 *
 * Performance: O(min(n, strlen(s)))
 */
/*@
  requires sb_ok: sb == \null || stringbuf_ok(sb);
  requires s_ok:  (s != \null && n > 0) ==> stringbuf_nreadable((char *)s, n);
  assigns sb->len, sb->data[sb->len .. sb->capacity - 1];
  behavior no_buffer:
    assumes sb == \null || sb->data == \null;
    assigns \nothing;
    ensures \result == \false;
    ensures unchanged: sb != \null ==> stringbuf_unchanged{Pre, Post}(sb);
  behavior no_source:
    assumes sb != \null && sb->data != \null && (s == \null || n == 0);
    assigns \nothing;
    ensures \result == \true;
    ensures unchanged: sb != \null ==> stringbuf_unchanged{Pre, Post}(sb);
  behavior append:
    assumes sb != \null && sb->data != \null && s != \null && n > 0;
    ensures room:   \old(sb->len) + n + 1 <= \old(sb->capacity) ==> \result;
    ensures grown:  \result ==> \old(sb->len) <= sb->len <= \old(sb->len) + n;
    ensures content: \result ==> \forall integer i; 0 <= i < sb->len - \old(sb->len) ==>
                       sb->data[\old(sb->len) + i] == \at(s[i], Pre) && \at(s[i], Pre) != 0;
    ensures whole:  \result && sb->len < \old(sb->len) + n ==> \at(s[\at(sb->len, Post) - \at(sb->len, Pre)], Pre) == 0;
    ensures wf_ok:  \result ==> stringbuf_wf(sb);
    ensures failure_unchanged: !\result ==> stringbuf_unchanged{Pre, Post}(sb);
    ensures prefix: stringbuf_prefix{Pre, Post}(sb, \old(sb->len));
  complete behaviors;
  disjoint behaviors;
*/
static inline bool stringbuf_append_n(
        borrowed(StringBuf*)  sb,
        borrowed(const char*) s,
        usize                 n)
{
    usize actual_len;

    if (!sb || !sb->data) { return false; }
    if (!s || (n == 0u))     { return true; }

    /* Determine how many bytes to actually copy: stop at null or n */
    actual_len = 0;
    /*@ loop invariant bound:    0 <= actual_len <= n;
        loop invariant no_nul:   \forall integer i; 0 <= i < actual_len ==> s[i] != '\0';
        loop invariant readable: \valid_read(s + (0 .. actual_len - 1));
        loop assigns actual_len;
        loop variant n - actual_len;
    */
    while ((actual_len < n) && (s[actual_len] != '\0')) { actual_len++; }

    if (actual_len == 0u) { return true; }
    return stringbuf_append_bytes(sb, s, actual_len);
}

/* ════════════════════════════════════════════════════════════════════════════
   Access and views
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Returns a raw C string pointer (null-terminated, borrowed)
 *
 * Always safe — returns "" for NULL or uninitialised StringBuf.
 * Pointer is valid until the backing buffer is destroyed or arena is reset.
 *
 * @note Do NOT free the returned pointer — it is borrowed from the StringBuf.
 *
 * Performance: O(1)
 */
/*@
  requires sb == \null || (\valid_read(sb) &&
             (sb->data == \null || stringbuf_wf((StringBuf *)sb)));
  assigns \nothing;
  ensures nonnull: \result != \null;
  ensures live:    (sb != \null && sb->data != \null) ==> \result == sb->data;
*/
static inline borrowed(const char*) stringbuf_str(borrowed(const StringBuf*) sb) {
    return (sb && sb->data) ? sb->data : "";
}

/**
 * @brief Returns a str_t non-owning view over the current string contents
 *
 * The returned str_t is valid until the backing buffer is destroyed,
 * the arena is reset, or the StringBuf is cleared/truncated.
 * Do NOT free str_t.ptr — it is borrowed from the StringBuf's backing buffer.
 *
 * This is the untracked view. For substrate-aware views that participate
 * in lifetime checking, use stringbuf_as_borrowed_str() instead.
 *
 * @param sb StringBuf to view
 * @return str_t — empty str_t if sb == NULL or data == NULL
 *
 * Performance: O(1)
 */
/*@
  requires sb == \null || (\valid_read(sb) &&
             (sb->data == \null || stringbuf_wf((StringBuf *)sb)));
  assigns \nothing;
  ensures empty: (sb == \null || sb->data == \null) ==>
                   \result.ptr == \null && \result.len == 0;
  ensures live:  (sb != \null && sb->data != \null) ==>
                   \result.ptr == sb->data && \result.len == sb->len;
*/
static inline str_t stringbuf_as_str(borrowed(const StringBuf*) sb) {
    if (!sb || !sb->data) { return str_empty(); }
    return str_from(sb->data, sb->len);
}

/**
 * @brief Returns a bytes_t non-owning view over the string's raw bytes
 *
 * Covers [data, data + len) — does NOT include the null terminator byte.
 * Useful for passing StringBuf contents to byte-level APIs.
 *
 * This is the untracked view. For substrate-aware views that participate
 * in lifetime checking, use stringbuf_as_borrowed_bytes() instead.
 *
 * @param sb StringBuf to view
 * @return bytes_t — empty bytes_t if sb == NULL or data == NULL
 *
 * Performance: O(1)
 */
/*@
  requires sb == \null || (\valid_read(sb) &&
             (sb->data == \null || stringbuf_wf((StringBuf *)sb)));
  assigns \nothing;
  ensures empty: (sb == \null || sb->data == \null) ==>
                   \result.ptr == \null && \result.len == 0;
  ensures live:  (sb != \null && sb->data != \null) ==>
                   \result.ptr == (u8 *)sb->data && \result.len == sb->len;
*/
static inline bytes_t stringbuf_as_bytes(borrowed(StringBuf*) sb) {
    if (!sb || !sb->data) { return bytes_empty(); }
    return bytes_from(sb->data, sb->len);
}

/**
 * @brief Read-only twin of stringbuf_as_bytes() — see API-001
 */
/*@
  requires sb == \null || (\valid_read(sb) &&
             (sb->data == \null || stringbuf_wf((StringBuf *)sb)));
  assigns \nothing;
  ensures empty: (sb == \null || sb->data == \null) ==>
                   \result.ptr == \null && \result.len == 0;
  ensures live:  (sb != \null && sb->data != \null) ==>
                   \result.ptr == (u8 *)sb->data && \result.len == sb->len;
*/
static inline cbytes_t stringbuf_as_cbytes(borrowed(const StringBuf*) sb) {
    if (!sb || !sb->data) { return cbytes_empty(); }
    return cbytes_from(sb->data, sb->len);
}

/**
 * @brief Returns a bytes_t view over the entire buffer including free space
 *
 * Covers [data, data + capacity). Includes used + null terminator + free.
 * Useful for bulk inspection or passing the full buffer to I/O.
 *
 * This is the untracked view. For substrate-aware views that participate
 * in lifetime checking, use stringbuf_buffer_as_borrowed_bytes() instead.
 *
 * Performance: O(1)
 */
/*@
  requires sb == \null || (\valid_read(sb) &&
             (sb->data == \null || stringbuf_wf((StringBuf *)sb)));
  assigns \nothing;
  ensures empty: (sb == \null || sb->data == \null) ==>
                   \result.ptr == \null && \result.len == 0;
  ensures live:  (sb != \null && sb->data != \null) ==>
                   \result.ptr == (u8 *)sb->data && \result.len == sb->capacity;
*/
static inline bytes_t stringbuf_buffer_bytes(borrowed(StringBuf*) sb) {
    if (!sb || !sb->data) { return bytes_empty(); }
    return bytes_from(sb->data, sb->capacity);
}

/**
 * @brief Read-only twin of stringbuf_buffer_bytes() — see API-001
 */
/*@
  requires sb == \null || (\valid_read(sb) &&
             (sb->data == \null || stringbuf_wf((StringBuf *)sb)));
  assigns \nothing;
  ensures empty: (sb == \null || sb->data == \null) ==>
                   \result.ptr == \null && \result.len == 0;
  ensures live:  (sb != \null && sb->data != \null) ==>
                   \result.ptr == (u8 *)sb->data && \result.len == sb->capacity;
*/
static inline cbytes_t stringbuf_buffer_cbytes(borrowed(const StringBuf*) sb) {
    if (!sb || !sb->data) { return cbytes_empty(); }
    return cbytes_from(sb->data, sb->capacity);
}

/**
 * @brief Returns a tracked borrowed_str view over the current string contents
 *
 * Like stringbuf_as_str(), but the returned view captures the StringBuf's
 * lifetime token (under CANON_LIFETIME_DEBUG). After stringbuf_close(),
 * any borrowed_str_get() on the returned view fires require_msg.
 *
 * The view's len reflects the StringBuf's len at the moment of capture.
 * Subsequent appends do not extend the view; subsequent clears do not
 * shrink it. The substrate catches use-after-close, not stale-len.
 *
 * Arena resets are NOT tracked through the StringBuf's lt. If you need
 * arena-reset-resilience, also capture the Arena's lt — see file docblock.
 *
 * NULL sb returns borrowed_str_empty().
 *
 * In release builds (CANON_LIFETIME_DEBUG undefined), the returned
 * borrowed_str carries source_lt == NULL — the check is a no-op.
 *
 * @param sb StringBuf to view (NULL-safe)
 * @return borrowed_str covering [data, data + len)
 *
 * Performance: O(1)
 */
/*@
  requires sb == \null || (\valid_read(sb) &&
             (sb->data == \null || stringbuf_wf((StringBuf *)sb)));
  assigns \nothing;
  ensures empty: (sb == \null || sb->data == \null) ==>
                   \result.str.ptr == \null && \result.str.len == 0;
  ensures live:  (sb != \null && sb->data != \null) ==>
                   \result.str.ptr == sb->data && \result.str.len == sb->len;
*/
static inline borrowed_str stringbuf_as_borrowed_str(borrowed(const StringBuf*) sb) {
    if (!sb || !sb->data) { return borrowed_str_empty(); }
    return borrowed_str_from_lifetime(
        str_from(sb->data, sb->len),
#ifdef CANON_LIFETIME_DEBUG
        &sb->lt,
#else
        NULL,
#endif
        sb);
}

/**
 * @brief Returns a tracked borrowed_bytes view over the string's raw bytes
 *
 * Like stringbuf_as_bytes(), but the returned view captures the
 * StringBuf's lifetime token under CANON_LIFETIME_DEBUG. Covers
 * [data, data + len) — does NOT include the null terminator byte.
 *
 * NULL sb returns borrowed_bytes_empty().
 *
 * @param sb StringBuf to view (NULL-safe)
 * @return borrowed_bytes covering [data, data + len)
 *
 * Performance: O(1)
 */
/*@
  requires sb == \null || (\valid_read(sb) &&
             (sb->data == \null || stringbuf_wf((StringBuf *)sb)));
  assigns \nothing;
  ensures empty: (sb == \null || sb->data == \null) ==>
                   \result.bytes.ptr == \null && \result.bytes.len == 0;
  ensures live:  (sb != \null && sb->data != \null) ==>
                   \result.bytes.ptr == (u8 *)sb->data && \result.bytes.len == sb->len;
*/
static inline borrowed_bytes stringbuf_as_borrowed_bytes(borrowed(const StringBuf*) sb) {
    if (!sb || !sb->data) { return borrowed_bytes_empty(); }
    return borrowed_bytes_from_lifetime(
        sb->data,
        sb->len,
#ifdef CANON_LIFETIME_DEBUG
        &sb->lt,
#else
        NULL,
#endif
        sb);
}

/**
 * @brief Returns a tracked borrowed_bytes view over the entire backing buffer
 *
 * Like stringbuf_buffer_bytes(), but the returned view captures the
 * StringBuf's lifetime token under CANON_LIFETIME_DEBUG. Covers
 * [data, data + capacity) — includes used + null terminator + free.
 *
 * NULL sb returns borrowed_bytes_empty().
 *
 * @param sb StringBuf to view (NULL-safe)
 * @return borrowed_bytes covering [data, data + capacity)
 *
 * Performance: O(1)
 */
/*@
  requires sb == \null || (\valid_read(sb) &&
             (sb->data == \null || stringbuf_wf((StringBuf *)sb)));
  assigns \nothing;
  ensures empty: (sb == \null || sb->data == \null) ==>
                   \result.bytes.ptr == \null && \result.bytes.len == 0;
  ensures live:  (sb != \null && sb->data != \null) ==>
                   \result.bytes.ptr == (u8 *)sb->data && \result.bytes.len == sb->capacity;
*/
static inline borrowed_bytes stringbuf_buffer_as_borrowed_bytes(borrowed(const StringBuf*) sb) {
    if (!sb || !sb->data) { return borrowed_bytes_empty(); }
    return borrowed_bytes_from_lifetime(
        sb->data,
        sb->capacity,
#ifdef CANON_LIFETIME_DEBUG
        &sb->lt,
#else
        NULL,
#endif
        sb);
}

/* ════════════════════════════════════════════════════════════════════════════
   Query
   ════════════════════════════════════════════════════════════════════════════ */

/** @brief Returns current string length (excluding '\0'). NULL-safe. O(1) */
/*@
  requires sb == \null || \valid_read(sb);
  assigns \nothing;
  ensures \result == (sb == \null ? 0 : sb->len);
*/
static inline usize stringbuf_len(borrowed(const StringBuf*) sb) {
    return sb ? sb->len : 0u;
}

/** @brief Returns total buffer capacity (including '\0' byte). NULL-safe. O(1) */
/*@
  requires sb == \null || \valid_read(sb);
  assigns \nothing;
  ensures \result == (sb == \null ? 0 : sb->capacity);
*/
static inline usize stringbuf_capacity(borrowed(const StringBuf*) sb) {
    return sb ? sb->capacity : 0u;
}

/**
 * @brief Returns number of characters still appendable. NULL-safe. O(1)
 *
 * Equivalent to capacity - len - 1. Returns 0 if full or sb == NULL.
 * Uses checked_sub to guard against len + 1 exceeding capacity without
 * wrapping.
 */
/*@
  requires sb == \null || \valid_read(sb);
  assigns \nothing;
  ensures absent: (sb == \null || sb->capacity == 0) ==> \result == 0;
  ensures live:   (sb != \null && sb->data != \null &&
                   stringbuf_wf((StringBuf *)sb)) ==>
                    \result == sb->capacity - sb->len - 1;
*/
static inline usize stringbuf_remaining(borrowed(const StringBuf*) sb) {
    usize usable;
    if (!sb || (sb->capacity == 0u)) { return 0u; }
    /* capacity - (len + 1): the -1 reserves the null terminator slot.
     * checked_sub returns false (→ 0) when len + 1 >= capacity, i.e. full. */
    if (!checked_sub(sb->capacity, sb->len + 1u, &usable)) { return 0; }
    return usable;
}

/** @brief Returns true if string is empty (len == 0). NULL-safe. O(1) */
/*@
  requires sb == \null || \valid_read(sb);
  assigns \nothing;
  ensures \result <==> (sb == \null || sb->len == 0);
*/
static inline bool stringbuf_is_empty(borrowed(const StringBuf*) sb) {
    return !sb || (sb->len == 0u);
}

/**
 * @brief Returns true if no more characters can be appended. NULL-safe. O(1)
 *
 * Full when len + 1 >= capacity, i.e. only the null terminator slot remains.
 * Equivalent to stringbuf_remaining() == 0.
 */
/*@
  requires sb == \null || \valid_read(sb);
  assigns \nothing;
  ensures absent: sb == \null ==> \result;
  ensures live:   (sb != \null && sb->data != \null &&
                   stringbuf_wf((StringBuf *)sb)) ==>
                    (\result <==> sb->len + 1 == sb->capacity);
*/
static inline bool stringbuf_is_full(borrowed(const StringBuf*) sb) {
    return !sb || ((sb->len + 1u) >= sb->capacity);
}

/**
 * @brief Returns true if buffer was allocated from an arena. NULL-safe. O(1)
 *
 * @pre The arena sb names, if any, still exists: C does not allow a pointer
 *      to an object that has ended to be read, even to test it (6.2.4p2)
 *      (VERIFY-062)
 */
/*@
  requires sb == \null || \valid_read(sb);
  requires sb == \null || \object_pointer(sb->arena);   // VERIFY-062
  assigns \nothing;
  ensures \result <==> (sb != \null && sb->arena != \null);
*/
static inline bool stringbuf_is_arena_backed(borrowed(const StringBuf*) sb) {
    return sb && (sb->arena != NULL);
}

/* ════════════════════════════════════════════════════════════════════════════
   Mutation
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Resets the string to empty without freeing the buffer
 *
 * @post sb->len == 0, sb->data[0] == '\0'
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT restamp. The buffer is
 * unchanged and existing borrows still point at valid memory. The
 * substrate does not catch use-of-cleared-characters — see file docblock.
 *
 * Performance: O(1)
 */
/*@
  requires sb_ok: sb == \null || stringbuf_ok(sb);
  behavior no_buffer:
    assumes sb == \null || sb->data == \null;
    assigns \nothing;
  behavior live:
    assumes sb != \null && sb->data != \null;
    assigns sb->len, sb->data[0];
    ensures emptied: sb->len == 0;
    ensures wf_ok:   stringbuf_wf(sb);
  complete behaviors;
  disjoint behaviors;
*/
static inline void stringbuf_clear(borrowed(StringBuf*) sb) {
    if (sb && sb->data) {
        sb->data[0] = '\0';
        sb->len     = 0;
    }
}

/**
 * @brief Truncates the string to new_len characters
 *
 * No-op if new_len >= sb->len.
 *
 * @post If new_len < sb->len: sb->len == new_len, sb->data[new_len] == '\0'
 *
 * Lifetime (CANON_LIFETIME_DEBUG): does NOT restamp. Same rationale as
 * stringbuf_clear.
 *
 * Performance: O(1)
 */
/*@
  requires sb_ok: sb == \null || stringbuf_ok(sb);
  behavior no_buffer:
    assumes sb == \null || sb->data == \null;
    assigns \nothing;
  behavior shorten:
    assumes sb != \null && sb->data != \null && new_len < sb->len;
    assigns sb->len, sb->data[new_len];
    ensures shortened: sb->len == new_len;
    ensures wf_ok:     stringbuf_wf(sb);
    ensures prefix:    stringbuf_prefix{Pre, Post}(sb, new_len);
  behavior keep:
    assumes sb != \null && sb->data != \null && new_len >= sb->len;
    assigns \nothing;
  complete behaviors;
  disjoint behaviors;
*/
static inline void stringbuf_truncate(borrowed(StringBuf*) sb, usize new_len) {
    if (sb && sb->data && (new_len < sb->len)) {
        sb->len           = new_len;
        sb->data[sb->len] = '\0';
    }
}

/* ════════════════════════════════════════════════════════════════════════════
   Convenience alias
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @def stringbuf_printf
 * @brief Alias for stringbuf_append_fmt — matches printf naming conventions
 *
 * ```c
 * stringbuf_printf(&sb, "x=%d y=%d", x, y);
 * ```
 */
#define stringbuf_printf stringbuf_append_fmt

#endif /* CANON_DATA_STRINGBUF_H */
