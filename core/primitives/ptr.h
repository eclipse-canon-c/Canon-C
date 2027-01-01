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

/**
 * @file ptr.h
 * @brief Explicit, named pointer arithmetic and alignment utilities for Canon-C
 *
 * Centralizes all pointer manipulation performed by Canon-C modules:
 * arena bump allocation, pool block indexing, vec offset calculation,
 * slice construction, and buffer alignment checks. Replaces raw pointer
 * arithmetic with named operations that document intent at the call site.
 *
 * Core ideas:
 * ----------------------------------------------------------------------------
 * - Explicitness: All pointer arithmetic is named - no raw + on void or char*
 * - Alignment safety: Every alignment operation is explicit - no silent
 *   padding assumptions
 * - NULL discipline: Every function documents its NULL behavior - null-tolerant
 *   or null-intolerant (see "NULL handling" below)
 * - Overflow: a sum or product that must not wrap is a @pre of its function.
 *   ptr_offset, ptr_retreat and ptr_elem, and their const variants, check
 *   theirs in debug builds and with CANON_STRICT (ensure_msg); align_up and
 *   ptr_align_up do not: a size that may lie near CANON_USIZE_MAX is rounded
 *   up with mem_align_to (core/memory.h). align_padding's 0 - n wraps by
 *   design: the wrap leaves the value modulo align unchanged, and the mask
 *   keeps only that (VERIFY-039 G16)
 * - Type neutrality: All operations work on void* or u8* - no type puns needed
 *
 * NULL handling:
 * ----------------------------------------------------------------------------
 * Canon-C categorizes functions by whether NULL has meaningful semantics:
 *
 *   Null-tolerant - NULL is a valid input with a defined safe response.
 *     These functions preserve NULL or return a safe default. Use them
 *     freely in code paths where NULL propagation is expected.
 *     Examples: ptr_offset(NULL, n)     -> NULL
 *               ptr_is_aligned(NULL, a) -> false
 *               ptr_align_padding(NULL) -> 0
 *               ptr_or(NULL, fb)        -> fb
 *
 *   Null-intolerant - NULL is a contract violation (programmer error).
 *     These functions trigger require_msg() when given NULL because the
 *     operation has no meaningful answer for NULL input.
 *     Examples: ptr_elem requires base != NULL
 *               ptr_span requires ordered pointers
 *               ptr_diff requires same-allocation pointers
 *
 * Each function's behavior is documented explicitly in its @pre clause.
 *
 * Formal verification:
 * ----------------------------------------------------------------------------
 * Every function in this header carries an ACSL contract suitable for
 * Frama-C WP. The Typed+Cast memory model is required because ptr.h
 * performs void-to-u8 pointer casts extensively for byte-level pointer
 * arithmetic (same rationale as compare.h - see VERIFY-005).
 *
 * Some ensures clauses are intentionally weaker than the full functional
 * specification - they prove the formula but not all mathematical
 * consequences. This mirrors the bits.h pattern (VERIFY-004) where WP's
 * integer theory cannot reason across bitwise operations and pointer-
 * integer round-trips. CBMC checks the exact results (tools/cbmc/ptr.c), and
 * the tests do. See VERIFY-006 in docs/deviations.md.
 *
 * Compile-time invariant: static_require asserts CANON_USIZE_MAX equals
 * SIZE_MAX at compile time. Every overflow check in this file depends on
 * CANON_USIZE_MAX being the true maximum value representable in usize.
 *
 * Performance:
 * ----------------------------------------------------------------------------
 * - All operations: O(1) - constant time pointer/integer operations
 * - Every function is static inline, zero call overhead
 * - Compilers reduce every operation here to 1-3 machine instructions
 * - Alignment operations compile to a single AND (align_down) or
 *   ADD+AND (align_up)
 * - Pointer arithmetic compiles to a single LEA or ADD instruction
 * - No heap allocation, no hidden branches, no runtime dispatch
 *
 * Thread-safety:
 * ----------------------------------------------------------------------------
 * All functions are pure or operate on caller-supplied pointers.
 * No shared mutable state - fully thread-safe.
 *
 * Portability:
 * ----------------------------------------------------------------------------
 * - Requires C99 or later (inline functions, stdint.h via types.h)
 * - Assumes flat address space (true for all hosted and most embedded targets)
 * - Pointer-to-integer conversion uses uintptr_t (via types.h)
 * - No platform-specific intrinsics
 * - Only includes stddef.h from the standard library (for offsetof)
 * - PACKED, CACHE_ALIGNED, ALIGNAS use GCC/Clang attributes when available,
 *   degrade to no-ops in strict C99 mode (see attribute-specific docs)
 *
 * Dependency rule:
 * ----------------------------------------------------------------------------
 * ptr.h lives in core/primitives/ and may only include from core/primitives/
 * and stddef.h (for offsetof). No other standard headers are included.
 *
 * Typical use cases:
 * ----------------------------------------------------------------------------
 * - Arena bump allocation: ptr_align_padding + ptr_offset
 * - Pool block indexing:   ptr_elem(buffer, i, block_size)
 * - Slice construction:    ptr_span(end, start)
 * - Bounds checking:       ptr_in_range(p, buf, buf + sz)
 * - Alignment checks:      ptr_is_aligned(ptr, 16)
 * - Intrusive containers:  PTR_CONTAINER_OF(node_ptr, MyItem, node)
 * - Size rounding:         align_up(size, ALIGN_OF(double))
 *
 * NOT suitable for:
 * ----------------------------------------------------------------------------
 * - Pointer differences across different allocations (ptr_diff, ptr_span:
 *   UB in C). The bounds checks compare addresses instead (VERIFY-059)
 * - Raw pointer arithmetic in performance-critical SIMD code (use intrinsics)
 * - Cross-segment addressing on segmented architectures (flat-address
 *   assumption does not hold)
 * - Security-sensitive bounds checks where an untrusted caller supplies
 *   region_start and region_end: the checks compare addresses with the
 *   region given, and say nothing of whether that region is memory the
 *   caller may use
 *
 * @sa types.h
 * @sa sizes.h
 * @sa contract.h
 * @sa checked.h
 */

#ifndef CANON_CORE_PRIMITIVES_PTR_H
#define CANON_CORE_PRIMITIVES_PTR_H

#include <stddef.h>          /* offsetof */

#include "core/primitives/types.h"
#include "core/primitives/sizes.h"
#include "core/primitives/contract.h"
#include "core/primitives/checked.h"

/* Compile-time invariant: CANON_USIZE_MAX must equal SIZE_MAX.
 * Every overflow check in this file depends on CANON_USIZE_MAX being
 * the true maximum value representable in usize. If types.h drifts,
 * catch it at compile time rather than at runtime. */
/* cppcheck-suppress misra-c2012-2.4 ; MISRA-DEV-017 */
static_require(CANON_USIZE_MAX == SIZE_MAX,
               canon_usize_max_matches_size_max);

/* ============================================================================
 * Compiler Attributes
 *
 * PACKED        - removes all padding between struct members
 * CACHE_ALIGNED - aligns to cache line size (from sizes.h)
 * ALIGNAS(n)    - aligns to exactly n bytes
 *
 * Disabled when CANON_NO_GNU_EXTENSIONS is defined (strict C99 mode).
 *
 * IMPORTANT - correctness risk in strict C99 mode:
 * When CANON_NO_GNU_EXTENSIONS is defined, these attributes expand to
 * nothing. If your code RELIES on packing (network protocols, hardware
 * register layouts, on-wire formats) or cache-line alignment (false
 * sharing avoidance, SIMD alignment requirements), the attributes
 * absence silently changes struct layout and may cause correctness bugs.
 *
 * If you use PACKED for layout-critical structs, either:
 *   1. Commit to compiling with GNU extensions available, or
 *   2. Use explicit byte-level serialization (read/write individual
 *      fields with memcpy) instead of trusting struct layout.
 * ========================================================================= */

#if (defined(__GNUC__) || defined(__clang__)) && !defined(CANON_NO_GNU_EXTENSIONS)
#   define PACKED          __attribute__((packed))
#   define CACHE_ALIGNED   __attribute__((aligned(CANON_CACHE_LINE)))
#   define ALIGNAS(n)      __attribute__((aligned(n)))
#else
#   define PACKED
#   define CACHE_ALIGNED
#   define ALIGNAS(n)
#endif

/* ============================================================================
 * Compile-Time Alignment Helpers
 * ========================================================================= */

/**
 * @def ALIGN_OF(type)
 * @brief Compile-time alignment requirement of a type (in bytes)
 *
 * C11's _Alignof, or C++'s alignof; at C99 the offset of a member after a
 * char in an anonymous struct, which equals the member's alignment.
 *
 * @param type C type whose alignment is queried
 *
 * @return Alignment requirement in bytes (always a power of two)
 *
 * @remark Pure compile-time expression: zero runtime cost, zero code size
 * @remark At C99 GCC's, Clang's and Visual C++'s own operator (VERIFY-385): it
 *         may give more than a member has, as 8 for a u64 on i386 under
 *         FreeBSD, not 4. With CANON_NO_GNU_EXTENSIONS the offset, which
 *         Clang's -Wpedantic reports (-Wgnu-offsetof-extensions).
 *
 * Example:
 * @code
 *   usize a = ALIGN_OF(double);
 *   usize p = ALIGN_OF(void*);
 * @endcode
 *
 * @sa ALIGN_MAX()
 */
#if defined(__cplusplus)
#   define ALIGN_OF(type)    alignof(type)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L && !defined(__FRAMAC__)
#   define ALIGN_OF(type)    _Alignof(type)
#elif defined(__GNUC__) && !defined(CANON_NO_GNU_EXTENSIONS) && !defined(__FRAMAC__)
#   define ALIGN_OF(type)    (__extension__ _Alignof(type))
#elif defined(_MSC_VER)
#   define ALIGN_OF(type)    __alignof(type)
#else
#   define ALIGN_OF(type)    offsetof(struct { char _c; type _m; }, _m)
#endif

/**
 * @def ALIGN_MAX(a, b)
 * @brief Larger of two alignment values (compile-time)
 *
 * Useful when computing alignment for unions or generic containers
 * whose members have different natural alignments.
 *
 * @param a First alignment value
 * @param b Second alignment value
 *
 * @return Larger of a and b
 *
 * @remark Evaluates arguments twice - pass compile-time constants only.
 *         Passing expressions with side effects produces those side
 *         effects twice.
 *
 * Example:
 * @code
 *   usize worst = ALIGN_MAX(ALIGN_OF(int), ALIGN_OF(double));
 * @endcode
 *
 * @sa ALIGN_OF()
 */
#define ALIGN_MAX(a, b)  ((a) > (b) ? (a) : (b))

/* The alignment to allocate an object of a type at: CANON_DEFAULT_ALIGN, or the
 * type's own where that is stricter, as a CACHE_ALIGNED or a SIMD type's is.
 * C99 by itself has no such type, and its ALIGN_OF may warn: the default there,
 * and under Frama-C, which reads no _Alignof. */
#if !defined(__FRAMAC__) && (defined(__cplusplus) || defined(_MSC_VER) || \
    (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L) || \
    (defined(__GNUC__) && !defined(CANON_NO_GNU_EXTENSIONS)))
#   define CANON_ALIGN_FOR_(type)  ALIGN_MAX((usize)ALIGN_OF(type), CANON_DEFAULT_ALIGN)
#else
#   define CANON_ALIGN_FOR_(type)  CANON_DEFAULT_ALIGN
#endif

/* ============================================================================
 * Integer Alignment Operations
 *
 * Operate on usize values. All require align to be a nonzero power of two,
 * and check it (require_msg: on in every build but with CANON_NO_REQUIRE).
 * ========================================================================= */

/**
 * @brief Test if value is a nonzero power of two
 *
 * @param n Value to test
 *
 * @return true if n is 1, 2, 4, 8, 16, ...; false otherwise (including 0)
 *
 * @remark Compiles to: (n != 0) && ((n & (n - 1)) == 0)
 * @remark Zero is explicitly not a power of two
 *
 * Example:
 * @code
 *   is_power_of_two(16)    // → true
 *   is_power_of_two(15)    // → false
 *   is_power_of_two(0)     // → false
 * @endcode
 *
 * @sa is_aligned(), align_up(), ptr_is_aligned()
 */
/*@
    assigns \nothing;
    ensures \result <==> (n > 0 && (n & (n - 1)) == 0);
 */
static inline bool is_power_of_two(usize n) {
    return (n > 0u) && ((n & (n - 1u)) == 0u);
}

/**
 * @brief Test if integer value is aligned to a power-of-two boundary
 *
 * @param n     Integer value to test
 * @param align Alignment requirement (must be a nonzero power of two)
 *
 * @return true if n is a multiple of align, false otherwise
 *
 * @pre is_power_of_two(align)
 *
 * @remark Compiles to: (n & (align - 1)) == 0
 *
 * Example:
 * @code
 *   is_aligned(16, 8)      // → true
 *   is_aligned(17, 8)      // → false
 *   is_aligned(0,  8)      // → true
 * @endcode
 *
 * @sa align_up(), align_down(), ptr_is_aligned()
 */
/*@
    requires align > 0;
    requires (align & (align - 1)) == 0;
    assigns  \nothing;
    ensures  \result <==> ((n & (align - 1)) == 0);
 */
static inline bool is_aligned(usize n, usize align) {
    require_msg(is_power_of_two(align), "is_aligned: align must be a nonzero power of two");
    return (n & (align - 1u)) == 0u;
}

/**
 * @brief Round n up to the nearest multiple of align
 *
 * @param n     Value to round
 * @param align Alignment requirement (must be a nonzero power of two)
 *
 * @return Smallest multiple of align that is >= n
 *
 * @pre is_power_of_two(align)
 * @pre n <= CANON_USIZE_MAX - (align - 1) prevents overflow
 *
 * @remark Compiles to: (n + align - 1) & ~(align - 1)
 * @remark align_up(0, a) == 0 for any valid a
 * @remark Idempotent on already-aligned values
 *
 * @note The ensures clause specifies the formula only. The mathematical
 *       consequences (result is a multiple of align, result >= n, result
 *       minus n is less than align) are not provable through WP's integer
 *       theory across the bitwise AND. Verified by testing and MC/DC
 *       coverage. See VERIFY-006 in docs/deviations.md.
 *
 * Example:
 * @code
 *   align_up(13, 8)        // → 16
 *   align_up(16, 8)        // → 16
 *   align_up( 0, 8)        // → 0
 * @endcode
 *
 * @sa align_down(), align_padding(), ptr_align_up()
 */
/*@
    requires align > 0;
    requires (align & (align - 1)) == 0;
    requires n <= CANON_USIZE_MAX - (align - 1);
    assigns  \nothing;
    ensures  \result == ((n + align - 1) & ~(align - 1));
 */
static inline usize align_up(usize n, usize align) {
    require_msg(is_power_of_two(align), "align_up: align must be a nonzero power of two");
    return (n + align - 1u) & ~(align - 1u);
}

/**
 * @brief Round n down to the nearest multiple of align
 *
 * @param n     Value to round
 * @param align Alignment requirement (must be a nonzero power of two)
 *
 * @return Largest multiple of align that is <= n
 *
 * @pre is_power_of_two(align)
 *
 * @remark Compiles to: n & ~(align - 1)
 * @remark align_down(0, a) == 0 for any valid a
 * @remark Idempotent on already-aligned values
 * @remark Cannot overflow - always produces a value <= n
 *
 * @note The ensures clause specifies the formula only. See align_up for
 *       rationale. VERIFY-006 in docs/deviations.md.
 *
 * Example:
 * @code
 *   align_down(13, 8)      // → 8
 *   align_down(16, 8)      // → 16
 *   align_down( 7, 8)      // → 0
 * @endcode
 *
 * @sa align_up(), align_padding(), ptr_align_down()
 */
/*@
    requires align > 0;
    requires (align & (align - 1)) == 0;
    assigns  \nothing;
    ensures  \result == (n & ~(align - 1));
 */
static inline usize align_down(usize n, usize align) {
    require_msg(is_power_of_two(align), "align_down: align must be a nonzero power of two");
    return n & ~(align - 1u);
}

/**
 * @brief Compute padding bytes needed to align n to the next align boundary
 *
 * @param n     Current value (often a size or offset)
 * @param align Alignment requirement (must be a nonzero power of two)
 *
 * @return Padding bytes such that (n + result) is a multiple of align
 *
 * @pre is_power_of_two(align)
 *
 * @remark Always returns a value in [0, align - 1]
 * @remark Returns 0 when n is already aligned
 * @remark Equivalent to align_up(n, align) - n wherever align_up is
 *         defined; computed as (0 - n) & (align - 1), which needs no
 *         bound on n, so an n within align - 1 of CANON_USIZE_MAX is
 *         admitted too (VERIFY-039 G16)
 *
 * @note The ensures clause specifies the formula only. See align_up for
 *       rationale. VERIFY-006 in docs/deviations.md.
 *
 * Example:
 * @code
 *   align_padding(13, 8)   // → 3
 *   align_padding(16, 8)   // → 0
 *   align_padding( 0, 8)   // → 0
 * @endcode
 *
 * @sa align_up(), align_down(), ptr_align_padding()
 */
/*@
    requires align > 0;
    requires (align & (align - 1)) == 0;
    assigns  \nothing;
    ensures  \result == ((n + align - 1) & ~(align - 1)) - n;
 */
static inline usize align_padding(usize n, usize align) {
    require_msg(is_power_of_two(align), "align_padding: align must be a nonzero power of two");
    return (0u - n) & (align - 1u);
}

/* ============================================================================
 * Pointer Alignment Operations (Null-Tolerant)
 *
 * NULL is a valid input with a defined safe response. Use freely in code
 * paths where NULL propagation is expected.
 * ========================================================================= */

/**
 * @brief Round pointer p up to the nearest align-byte boundary
 *
 * @param p     Pointer to align (may be NULL)
 * @param align Alignment requirement (must be a nonzero power of two)
 *
 * @return p's address rounded up to a multiple of align, as a pointer, or
 *         NULL if p == NULL
 *
 * @pre is_power_of_two(align)
 * @pre p == NULL, or p's address is at most CANON_USIZE_MAX - (align - 1):
 *      above it the rounding wraps past the top of the address space, to 0
 *
 * @remark Null-tolerant: NULL in -> NULL out
 * @remark For arena bump allocation use ptr_align_padding, as arena.h
 *         does: check the padding and the size against the space left
 *         before forming the pointer (VERIFY-036 F3). A result rounded past
 *         a buffer's end can be compared with it only as an integer
 *         address: C orders two pointers only within one object
 * @remark The result is an address, not a pointer into p's object: rounding
 *         up may pass the end of p's object, and the result then points
 *         into whatever follows, or nowhere. The postcondition states the
 *         address (VERIFY-039 G16).
 * @remark Under CHERI's pure-capability ABI (CheriABI) a pointer is a
 *         capability, and one made from an address has no tag: using it
 *         faults. There the result is p's own capability, its address
 *         rounded by __builtin_align_up, which CHERI's compilers provide,
 *         as CHERI's C/C++ Programming Guide advises; the address is the
 *         same (VERIFY-302).
 *
 * @note The nonnull behavior does not prove the result is non-NULL because
 *       WP cannot track non-null through the uintptr_t round-trip. This is
 *       the same model limitation that affects all void-to-u8 pointer
 *       round-trips in ptr.h. VERIFY-006.
 *
 * Example:
 * @code
 *   unsigned char buf[64 + 15];  // 15 spare bytes for the rounding
 *   void *aligned = ptr_align_up(buf, 16);
 *   // aligned is 16-aligned, with at least 64 bytes of buf from it
 * @endcode
 *
 * @sa ptr_align_down(), ptr_is_aligned(), align_up()
 */
/*@
    requires align > 0;
    requires (align & (align - 1)) == 0;
    requires fits: p == \null ||
                   (usize)(uintptr_t)p <= CANON_USIZE_MAX - (align - 1);
    assigns  \nothing;
    behavior null:
        assumes p == \null;
        ensures \result == \null;
    behavior nonnull:
        assumes p != \null;
        ensures  address: (usize)(uintptr_t)\result ==
                          (((usize)(uintptr_t)p + align - 1) & ~(align - 1));
    complete behaviors;
    disjoint behaviors;
 */
static inline void* ptr_align_up(void* p, usize align) {
    require_msg(is_power_of_two(align), "ptr_align_up: align must be a nonzero power of two");
    if (!p) { return NULL; }
#if defined(__CHERI_PURE_CAPABILITY__)
    return __builtin_align_up(p, align);
#else
    return (void*)(uintptr_t)align_up((usize)(uintptr_t)p, align);
#endif
}

/**
 * @brief Round pointer p down to the nearest align-byte boundary
 *
 * @param p     Pointer to align (may be NULL)
 * @param align Alignment requirement (must be a nonzero power of two)
 *
 * @return p's address rounded down to a multiple of align, as a pointer,
 *         or NULL if p == NULL
 *
 * @pre is_power_of_two(align)
 *
 * @remark Null-tolerant: NULL in -> NULL out
 * @remark The result's address is at most p's and does not wrap, but it need
 *         not lie in p's allocation: rounding down may cross the start of
 *         p's object, as ptr_align_down(p, 4096) does for a p in a heap
 *         block's first page unless the block begins on a page, and the
 *         result then points into whatever precedes, or nowhere. The
 *         postcondition states the address (VERIFY-039 G16).
 * @remark Under CheriABI the result is p's own capability, its address
 *         rounded by __builtin_align_down, as at ptr_align_up (VERIFY-302).
 *
 * @note See ptr_align_up for WP limitation note. VERIFY-006.
 *
 * Example:
 * @code
 *   void *p         = some_pointer_into_a_buffer;
 *   void *page_base = ptr_align_down(p, 4096);
 * @endcode
 *
 * @sa ptr_align_up(), ptr_is_aligned(), align_down()
 */
/*@
    requires align > 0;
    requires (align & (align - 1)) == 0;
    assigns  \nothing;
    behavior null:
        assumes p == \null;
        ensures \result == \null;
    behavior nonnull:
        assumes p != \null;
        ensures  address: (usize)(uintptr_t)\result ==
                          ((usize)(uintptr_t)p & ~(align - 1));
    complete behaviors;
    disjoint behaviors;
 */
static inline void* ptr_align_down(void* p, usize align) {
    require_msg(is_power_of_two(align), "ptr_align_down: align must be a nonzero power of two");
    if (!p) { return NULL; }
#if defined(__CHERI_PURE_CAPABILITY__)
    return __builtin_align_down(p, align);
#else
    return (void*)(uintptr_t)align_down((usize)(uintptr_t)p, align);
#endif
}

/**
 * @brief Test if pointer p is aligned to align bytes
 *
 * @param p     Pointer to test (may be NULL)
 * @param align Alignment requirement (must be a nonzero power of two)
 *
 * @return true if p's address is a multiple of align, false otherwise
 *         (including when p == NULL)
 *
 * @pre is_power_of_two(align)
 *
 * @remark Null-tolerant: NULL in -> false out
 * @remark Useful as a precondition check before SIMD loads, DMA transfers,
 *         or other operations with alignment requirements
 *
 * Example:
 * @code
 *   if (!ptr_is_aligned(buf, 16)) {
 *       return ERROR_UNALIGNED_BUFFER;
 *   }
 * @endcode
 *
 * @sa ptr_align_up(), ptr_align_down(), is_aligned()
 */
/*@
    requires align > 0;
    requires (align & (align - 1)) == 0;
    assigns  \nothing;
    behavior null:
        assumes p == \null;
        ensures \result == \false;
    behavior nonnull:
        assumes p != \null;
        ensures \result <==> (((usize)(uintptr_t)p & (align - 1)) == 0);
    complete behaviors;
    disjoint behaviors;
 */
static inline bool ptr_is_aligned(const void* p, usize align) {
    require_msg(is_power_of_two(align), "ptr_is_aligned: align must be a nonzero power of two");
    if (!p) { return false; }
    return is_aligned((usize)(uintptr_t)p, align);
}

/**
 * @brief Compute padding bytes needed to align pointer p to align
 *
 * @param p     Pointer (may be NULL)
 * @param align Alignment requirement (must be a nonzero power of two)
 *
 * @return Padding bytes in [0, align - 1], or 0 if p == NULL
 *
 * @pre is_power_of_two(align)
 *
 * @remark Null-tolerant: NULL in -> 0 out
 * @remark Useful for computing arena fragmentation or reservation sizes
 *
 * Example:
 * @code
 *   usize pad    = ptr_align_padding(arena_cur, 16);
 *   usize needed = pad + object_size;
 *   if (arena_remaining < needed) return OUT_OF_MEMORY;
 * @endcode
 *
 * @sa ptr_align_up(), align_padding()
 */
/*@
    requires align > 0;
    requires (align & (align - 1)) == 0;
    assigns  \nothing;
    behavior null:
        assumes p == \null;
        ensures \result == 0;
    behavior nonnull:
        assumes p != \null;
        ensures \result < align;
        // VERIFY-036 F4: the exact value, align_padding's ensures with its
        // argument substituted; callers need it to relate pad to an address.
        ensures exact: \result == (((usize)(uintptr_t)p + align - 1) & ~(align - 1))
                                   - (usize)(uintptr_t)p;
    complete behaviors;
    disjoint behaviors;
 */
static inline usize ptr_align_padding(const void* p, usize align) {
    require_msg(is_power_of_two(align), "ptr_align_padding: align must be a nonzero power of two");
    if (!p) { return 0; }
    return align_padding((usize)(uintptr_t)p, align);
}

/* ============================================================================
 * Pointer Arithmetic
 *
 * ptr_offset / ptr_offset_const : null-tolerant, NULL in -> NULL out
 * ptr_retreat                   : null-tolerant, NULL in -> NULL out
 * ptr_diff                      : null-intolerant, contract violation on NULL
 * ptr_span                      : null-intolerant, contract violation on NULL
 *
 * Overflow/underflow is caught by ensure_msg() in debug builds.
 * ========================================================================= */

/* ════════════════════════════════════════════════════════════════════════════
 * VERIFY-023 — the four address helpers now STATE THEIR RESULT.
 *
 * Until 2026-09 ptr_offset, ptr_offset_const, ptr_elem and ptr_elem_const
 * carried `assigns \nothing` and no ensures on \result. Under WP's modular
 * verification a callee IS its contract, so every address these returned was
 * an unconstrained pointer: a caller could prove nothing about the element it
 * had just addressed — no rte_mem_access, no mem_copy precondition, no frame
 * goal through an element write.
 *
 * Nobody noticed for eleven verified modules because none of them addresses
 * elements this way: bitset indexes words[] directly, vec and deque use typed
 * T* arithmetic inside macro bodies. priority_queue (VERIFY-022) is the first
 * verified module that reaches elements through ptr_elem, and at CI #1283 it
 * showed ~85 of its 170 own residuals were this opacity, not its own logic.
 * An upstream specification-strength ceiling, the VERIFY-020 F4 family, met
 * at the primitive every void*-generic container depends on.
 *
 * The ensures are the bodies, restated: ptr_offset returns (u8*)p + n and
 * ptr_elem delegates with n = index * elem_size. They are stated in u8* to
 * match the code and avoid a second signed-to-unsigned byte bridge in the spec.
 *
 * This is a ratchet across every TU that includes ptr.h — memory, arena,
 * arena-32, pool, region, vec, bitset, priority_queue — and is
 * pre-registered as such in the frama-c-ptr job banner.
 * ════════════════════════════════════════════════════════════════════════════ */

/* ════════════════════════════════════════════════════════════════════════════
 * VERIFY-058 — the offsets STATE THEIR BOUND.
 *
 * ptr_offset, ptr_offset_const and ptr_retreat admitted any n, so for an
 * admitted call the result could leave its object, which C leaves undefined
 * whether or not the result is used (C11 6.5.6p8). -wp-rte does not check a
 * computed pointer; VERIFY-057's probe, run with -warn-invalid-pointer, found
 * the three goals on these results false. Each now requires, as in_object,
 * that its result be null, in p's object or one past its end. ptr_elem and
 * ptr_elem_const call them, and require the same of base + index * elem_size.
 * Signatures and code are unchanged; the callers owe the clause and prove it
 * from their own invariants (arena.h, pool.h, priority_queue.h). That p
 * itself is in its object is checked where p is computed.
 * ════════════════════════════════════════════════════════════════════════════ */
/**
 * @brief Advance pointer p forward by n bytes
 *
 * @param p Pointer to advance (may be NULL)
 * @param n Number of bytes to advance
 *
 * @return p + n (byte-wise), or NULL if p == NULL
 *
 * @pre (uintptr_t)p + n does not overflow the address space
 * @pre p + n is within p's object, or one past its end (C11 6.5.6p8):
 *      required as in_object (VERIFY-058); no run-time check can test it
 *
 * @remark Null-tolerant: NULL in -> NULL out
 * @remark Byte-wise advance regardless of pointed-to type - use ptr_elem
 *         for typed element access
 * @remark Overflow is caught by ensure_msg() in debug builds
 *
 * @note The nonnull behavior does not prove the result is non-NULL because
 *       WP cannot track non-null through u8 pointer arithmetic. VERIFY-006.
 *
 * Example:
 * @code
 *   void *next = ptr_offset(base, 64);
 *   u8   *tail = ptr_offset(header, sizeof(Header));
 * @endcode
 *
 * @sa ptr_offset_const(), ptr_retreat(), ptr_elem()
 */
/*@
    requires in_object: p == \null || \object_pointer((u8*)p + n);
    assigns  \nothing;
    behavior null:
        assumes p == \null;
        ensures \result == \null;
    behavior nonnull:
        assumes p != \null;
        ensures (u8*)\result == (u8*)p + n;
    complete behaviors;
    disjoint behaviors;
 */
static inline void* ptr_offset(void* p, usize n) {
    if (!p) { return NULL; }
    ensure_msg((usize)(uintptr_t)p <= (CANON_USIZE_MAX - n),
               "ptr_offset: offset would overflow address space");
    return (void*)((u8*)p + n);
}

/**
 * @brief Const-correct variant of ptr_offset
 *
 * @param p Pointer to advance (may be NULL)
 * @param n Number of bytes to advance
 *
 * @return p + n (byte-wise), or NULL if p == NULL
 *
 * @pre (uintptr_t)p + n does not overflow the address space
 * @pre p + n is within p's object, or one past its end (in_object,
 *      VERIFY-058), as for ptr_offset
 *
 * @remark Null-tolerant: NULL in -> NULL out
 * @remark Use on read-only buffers to preserve const-correctness
 *
 * @note See ptr_offset for WP limitation note. VERIFY-006.
 *
 * Example:
 * @code
 *   const void *payload = ptr_offset_const(packet, sizeof(Header));
 * @endcode
 *
 * @sa ptr_offset()
 */
/*@
    requires in_object: p == \null || \object_pointer((const u8*)p + n);
    assigns  \nothing;
    behavior null:
        assumes p == \null;
        ensures \result == \null;
    behavior nonnull:
        assumes p != \null;
        ensures (const u8*)\result == (const u8*)p + n;
    complete behaviors;
    disjoint behaviors;
 */
static inline const void* ptr_offset_const(const void* p, usize n) {
    if (!p) { return NULL; }
    ensure_msg((usize)(uintptr_t)p <= (CANON_USIZE_MAX - n),
               "ptr_offset_const: offset would overflow address space");
    return (const void*)((const u8*)p + n);
}

/**
 * @brief Retreat pointer p backward by n bytes
 *
 * @param p Pointer to retreat (may be NULL)
 * @param n Number of bytes to retreat
 *
 * @return p - n (byte-wise), or NULL if p == NULL
 *
 * @pre (uintptr_t)p >= n prevents address-space underflow
 * @pre p - n is within p's object, or one past its end (C11 6.5.6p8):
 *      required as in_object (VERIFY-058)
 *
 * @warning The run-time check is only that the raw address does not
 *          underflow zero. That the result stays within p's object is the
 *          caller's to ensure: the contract requires it, and no run-time
 *          check can test it.
 *
 * @remark Null-tolerant: NULL in -> NULL out
 * @remark Underflow is caught by ensure_msg() in debug builds
 *
 * @note See ptr_offset for WP limitation note. VERIFY-006.
 *
 * Example:
 * @code
 *   void *header = ptr_retreat(payload, sizeof(Header));
 * @endcode
 *
 * @sa ptr_offset(), ptr_diff()
 */
/*@
    requires in_object: p == \null || \object_pointer((char*)p - n);
    assigns  \nothing;
    behavior null:
        assumes p == \null;
        ensures \result == \null;
    behavior nonnull:
        assumes p != \null;
        ensures  address: (char*)\result == (char*)p - n;
    complete behaviors;
    disjoint behaviors;
 */
static inline void* ptr_retreat(void* p, usize n) {
    if (!p) { return NULL; }
    ensure_msg((usize)(uintptr_t)p >= n,
               "ptr_retreat: retreat would underflow address space");
    return (void*)((u8*)p - n);
}

/**
 * @brief Compute signed byte distance from from to to (to - from)
 *
 * @param to   End pointer
 * @param from Start pointer
 *
 * @return Signed byte distance. Positive if to > from, negative if
 *         to < from, zero if equal.
 *
 * @pre to   != NULL
 * @pre from != NULL
 * @pre Both pointers are in the same allocation (or one-past-end).
 *      Subtracting pointers from different allocations is undefined
 *      behavior in C - Canon-C cannot detect this at runtime but
 *      requires the caller to honor it.
 *
 * @remark Null-intolerant: passing NULL is a contract violation
 *
 * Example:
 * @code
 *   isize used      = ptr_diff(cur, start);
 *   isize remaining = ptr_diff(end, cur);
 * @endcode
 *
 * @sa ptr_span(), ptr_offset()
 */
/*@
    requires to != \null && from != \null;
    requires in_object: \object_pointer((char*)to) && \object_pointer((char*)from);
    requires \base_addr((char*)to) == \base_addr((char*)from);
    assigns  \nothing;
    ensures  (char*)to == (char*)from + \result;
 */
static inline isize ptr_diff(const void* to, const void* from) {
    require_msg(to   != NULL, "ptr_diff: 'to' is NULL");
    require_msg(from != NULL, "ptr_diff: 'from' is NULL");
    return (const u8*)to - (const u8*)from;
}

/**
 * @brief Compute unsigned byte distance from from to to
 *
 * @param to   End pointer (must be >= from)
 * @param from Start pointer
 *
 * @return Unsigned byte distance
 *
 * @pre to   != NULL
 * @pre from != NULL
 * @pre to >= from (checked by require_msg)
 * @pre Both pointers are in the same allocation (caller responsibility,
 *      pointer comparison across allocations is undefined behavior)
 *
 * @remark Null-intolerant: passing NULL is a contract violation
 * @remark Prefer ptr_span over ptr_diff when the ordering is known:
 *         it catches inverted arguments at the require_msg check
 *
 * Example:
 * @code
 *   usize remaining = ptr_span(end, cur);
 *   usize used      = ptr_span(cur, start);
 * @endcode
 *
 * @sa ptr_diff(), ptr_in_range()
 */
/*@
    requires to != \null && from != \null;
    requires in_object: \object_pointer((char*)to) && \object_pointer((char*)from);
    requires \base_addr((char*)to) == \base_addr((char*)from);
    requires (char*)to >= (char*)from;
    assigns  \nothing;
    ensures  \result == (usize)((char*)to - (char*)from);
 */
static inline usize ptr_span(const void* to, const void* from) {
    require_msg(to   != NULL, "ptr_span: 'to' is NULL");
    require_msg(from != NULL, "ptr_span: 'from' is NULL");
    require_msg((const u8*)to >= (const u8*)from,
                "ptr_span: 'to' must be >= 'from'");
    const isize diff = (const u8*)to - (const u8*)from;
    return (usize)diff;
}

/* ============================================================================
 * Bounds Checking (Null-Tolerant)
 *
 * All functions return false on any NULL argument.
 * ========================================================================= */

/* ════════════════════════════════════════════════════════════════════════════
 * VERIFY-059 — the bounds checks compare ADDRESSES and STATE THEIR RESULT.
 *
 * ptr_in_range and ptr_range_in_range compared the pointers with < and >=,
 * which C leaves undefined unless they point into one object (C11 6.5.8p5),
 * and ptr_range_in_range also subtracted them (6.5.6p9). Their documentation
 * required one allocation and their contracts did not; and their use, asking
 * whether a pointer from elsewhere lies in a buffer, is the case that rules
 * out. ptr_range_in_range also returned true for a range starting past
 * region_end: it tested p against region_start only, and region_end - p,
 * negative there, wrapped to a large usize. Their contracts stated no result
 * for non-null arguments, so no goal could see it. Both now compare the
 * addresses as uintptr_t values, as memory.h's mem_regions_overlap does:
 * defined for any valid pointer (C11 7.20.1.4), implementation-defined only
 * through the conversion (6.3.2.3p6), which is the address on the
 * flat-memory targets the CI builds for. Each states its result in those
 * addresses.
 * ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Test if pointer p lies within [region_start, region_end)
 *
 * @param p            Pointer to test
 * @param region_start Region start (inclusive)
 * @param region_end   Region end (exclusive, one-past-last)
 *
 * @return true if p's address is in the half-open range of addresses,
 *         false otherwise (including when any argument is NULL)
 *
 * @remark Compares the addresses as uintptr_t values (VERIFY-059), so p
 *         may be any valid pointer: into the region, into another object,
 *         or past the region's end. C makes the conversion
 *         implementation-defined (C11 6.3.2.3p6); on flat memory it is
 *         the address.
 * @remark Null-tolerant: any NULL argument -> false
 * @remark Half-open range: region_end itself is NOT included (standard
 *         C convention for iterator-like endpoints)
 * @remark A region with region_end <= region_start contains no pointer
 *
 * Example:
 * @code
 *   if (!ptr_in_range(user_ptr, buf, buf + buf_size)) {
 *       return ERROR_POINTER_OUT_OF_RANGE;
 *   }
 * @endcode
 *
 * @sa ptr_range_in_range(), ptr_span(), mem_regions_overlap()
 */
/*@
    assigns  \nothing;
    behavior any_null:
        assumes p == \null || region_start == \null || region_end == \null;
        ensures \result == \false;
    behavior all_nonnull:
        assumes p != \null && region_start != \null && region_end != \null;
        ensures \result <==>
            ((uintptr_t)region_start <= (uintptr_t)p &&
             (uintptr_t)p < (uintptr_t)region_end);
    complete behaviors;
    disjoint behaviors;
 */
static inline bool ptr_in_range(const void*  p,
                                 const void*  region_start,
                                 const void*  region_end) {
    if (!p || !region_start || !region_end) { return false; }
    const uintptr_t up = (uintptr_t)p;
    const uintptr_t us = (uintptr_t)region_start;
    const uintptr_t ue = (uintptr_t)region_end;
    return (up >= us) && (up < ue);
}

/**
 * @brief Test if the range [p, p+len) lies fully within [region_start, region_end)
 *
 * @param p            Start of range to check
 * @param len          Length of range in bytes
 * @param region_start Region start (inclusive)
 * @param region_end   Region end (exclusive)
 *
 * @return true if the addresses [p, p+len) are inside the region's,
 *         false otherwise (including when any pointer is NULL)
 *
 * @remark Compares the addresses as uintptr_t values (VERIFY-059), as
 *         ptr_in_range does: p may be any valid pointer.
 * @remark Null-tolerant: any NULL pointer argument -> false
 * @remark Overflow-safe: never computes p + len. Once p's address is
 *         known to be in [region_start, region_end], it tests
 *         len <= region_end - p, which cannot wrap.
 * @remark A zero-length range at an address in [region_start, region_end]
 *         returns true, region_end included: the empty range at the end
 *         is inside, as in half-open interval arithmetic
 *
 * Example:
 * @code
 *   if (!ptr_range_in_range(user_ptr, user_len, buf, buf + buf_size)) {
 *       return ERROR_RANGE_OUT_OF_BOUNDS;
 *   }
 * @endcode
 *
 * @sa ptr_in_range()
 */
/*@
    assigns  \nothing;
    behavior any_null:
        assumes p == \null || region_start == \null || region_end == \null;
        ensures \result == \false;
    behavior all_nonnull:
        assumes p != \null && region_start != \null && region_end != \null;
        ensures \result <==>
            ((uintptr_t)region_start <= (uintptr_t)p &&
             (uintptr_t)p + len <= (uintptr_t)region_end);
    complete behaviors;
    disjoint behaviors;
 */
static inline bool ptr_range_in_range(const void*  p,
                                       usize        len,
                                       const void*  region_start,
                                       const void*  region_end) {
    if (!p || !region_start || !region_end) { return false; }
    /* The addresses, as usize: where uintptr_t is a capability (CHERI,
       VERIFY-299), one subtracted from another may keep a pointer's tag,
       and CHERI Clang refuses it (-Wcheri-provenance-pedantic). */
    const usize up = (usize)(uintptr_t)p;
    const usize us = (usize)(uintptr_t)region_start;
    const usize ue = (usize)(uintptr_t)region_end;
    if ((up < us) || (up > ue)) { return false; }  /* starts outside [start, end] */
    return len <= (ue - up);                       /* up <= ue: cannot wrap */
}

/* ============================================================================
 * Typed Element Access (Null-Intolerant)
 *
 * NULL base is a contract violation - indexing into a nonexistent array
 * has no meaningful answer, so this is a programmer error, not a case
 * where NULL should propagate.
 *
 * That index * elem_size does not wrap is a @pre, checked in debug builds and
 * with CANON_STRICT (ensure_msg).
 * ========================================================================= */

/**
 * @brief Compute pointer to element i in a flat array at base
 *
 * Equivalent to taking the address of the i-th element in a typed array,
 * but works through a void pointer so callers can use it generically.
 *
 * @param base      Pointer to array start (must NOT be NULL)
 * @param index     Element index (zero-based)
 * @param elem_size Size of each element in bytes (must be > 0)
 *
 * @return Pointer to the i-th element
 *
 * @pre base      != NULL (contract violation if NULL - indexing into a
 *                          nonexistent array has no meaningful answer)
 * @pre elem_size > 0
 * @pre index * elem_size does not overflow usize
 * @pre base + index * elem_size is within base's object, or one past its
 *      end (in_object, VERIFY-058): ptr_offset requires it
 *
 * @remark Null-intolerant: NULL base is a contract violation
 * @remark Useful for iterating generic containers without type-punning
 *
 * Example:
 * @code
 *   void *slot = ptr_elem(pool_buffer, 3, sizeof(MyStruct));
 *   MyStruct *item = (MyStruct *)slot;
 * @endcode
 *
 * @sa ptr_elem_const(), ptr_offset()
 */
/*@
    requires base      != \null;
    requires elem_size >  0;
    requires index     <= CANON_USIZE_MAX / elem_size;
    requires in_object: \object_pointer((u8*)base + index * elem_size);
    assigns  \nothing;
    ensures  (u8*)\result == (u8*)base + index * elem_size;
 */
static inline void* ptr_elem(void* base, usize index, usize elem_size) {
    require_msg(base      != NULL, "ptr_elem: base cannot be NULL");
    require_msg(elem_size >  0u,    "ptr_elem: elem_size must be > 0");
    ensure_msg(index <= (CANON_USIZE_MAX / elem_size),
               "ptr_elem: index * elem_size overflows usize");
    return ptr_offset(base, index * elem_size);
}

/**
 * @brief Const variant of ptr_elem
 *
 * @param base      Pointer to array start (must NOT be NULL)
 * @param index     Element index (zero-based)
 * @param elem_size Size of each element in bytes (must be > 0)
 *
 * @return Const pointer to the i-th element
 *
 * @pre base      != NULL (contract violation if NULL)
 * @pre elem_size > 0
 * @pre index * elem_size does not overflow usize
 * @pre base + index * elem_size is within base's object, or one past its
 *      end (in_object, VERIFY-058)
 *
 * @remark Null-intolerant: NULL base is a contract violation
 * @remark Use for read-only access to const arrays
 *
 * Example:
 * @code
 *   const void *slot = ptr_elem_const(data, 10, sizeof(Record));
 * @endcode
 *
 * @sa ptr_elem()
 */
/*@
    requires base      != \null;
    requires elem_size >  0;
    requires index     <= CANON_USIZE_MAX / elem_size;
    requires in_object: \object_pointer((const u8*)base + index * elem_size);
    assigns  \nothing;
    ensures  (const u8*)\result == (const u8*)base + index * elem_size;
 */
static inline const void* ptr_elem_const(const void* base, usize index, usize elem_size) {
    require_msg(base      != NULL, "ptr_elem_const: base cannot be NULL");
    require_msg(elem_size >  0u,    "ptr_elem_const: elem_size must be > 0");
    ensure_msg(index <= (CANON_USIZE_MAX / elem_size),
               "ptr_elem_const: index * elem_size overflows usize");
    return ptr_offset_const(base, index * elem_size);
}

/* ============================================================================
 * Null Safety (Null-Tolerant Utilities)
 *
 * Utility functions where NULL has defined safe response. Use freely in
 * code paths where NULL propagation is expected.
 * ========================================================================= */

/**
 * @brief Return p if non-NULL, otherwise return fallback
 *
 * @param p        Primary pointer
 * @param fallback Pointer to return if p is NULL
 *
 * @return p if p != NULL, otherwise fallback
 *
 * @remark Null-tolerant: NULL primary -> fallback returned
 * @remark Useful for replacing ternary idioms at call sites
 *
 * Example:
 * @code
 *   void *buf = ptr_or(user_supplied, internal_default);
 * @endcode
 *
 * @sa ptr_or_const(), ptr_is_valid()
 */
/*@
    assigns \nothing;
    behavior null:
        assumes p == \null;
        ensures \result == fallback;
    behavior nonnull:
        assumes p != \null;
        ensures \result == p;
    complete behaviors;
    disjoint behaviors;
 */
static inline void* ptr_or(void* p, void* fallback) {
    return p ? p : fallback;
}

/**
 * @brief Const variant of ptr_or
 *
 * @param p        Primary pointer
 * @param fallback Pointer to return if p is NULL
 *
 * @return p if p != NULL, otherwise fallback
 *
 * @remark Null-tolerant: NULL primary -> fallback returned
 *
 * Example:
 * @code
 *   const char *name = ptr_or_const(config_name, "default");
 * @endcode
 *
 * @sa ptr_or()
 */
/*@
    assigns \nothing;
    behavior null:
        assumes p == \null;
        ensures \result == fallback;
    behavior nonnull:
        assumes p != \null;
        ensures \result == p;
    complete behaviors;
    disjoint behaviors;
 */
static inline const void* ptr_or_const(const void* p, const void* fallback) {
    return p ? p : fallback;
}

/**
 * @brief Test if pointer is not NULL
 *
 * @param p Pointer to test
 *
 * @return true if p != NULL, false if p == NULL
 *
 * @remark Avoids implicit boolean conversion of pointers in contract macros
 * @remark Useful as an explicit validity check in require_msg/ensure_msg
 *         expressions to make the intent unambiguous
 *
 * Example:
 * @code
 *   require_msg(ptr_is_valid(ctx), "ctx cannot be NULL");
 * @endcode
 *
 * @sa ptr_or()
 */
/*@
    assigns \nothing;
    ensures \result <==> (p != \null);
 */
static inline bool ptr_is_valid(const void* p) {
    return p != NULL;
}

/* ============================================================================
 * Struct Introspection Macros
 *
 * Both delegate to offsetof() from stddef.h (included at top of file),
 * avoiding the undefined null-pointer dereference of a hand-rolled version.
 * ========================================================================= */

/**
 * @def PTR_OFFSET_OF(type, member)
 * @brief Byte offset of member within type
 *
 * Thin, consistently-named wrapper over the standard offsetof macro.
 *
 * @param type   Struct type
 * @param member Member name within type
 *
 * @return Byte offset of member within type, as usize
 *
 * @remark Pure compile-time expression: zero runtime cost
 * @remark Cast to usize for type consistency with the rest of Canon-C
 *
 * Example:
 * @code
 *   usize off = PTR_OFFSET_OF(MyStruct, next);
 * @endcode
 *
 * @sa PTR_CONTAINER_OF()
 */
#define PTR_OFFSET_OF(type, member) \
    ((usize)offsetof(type, member))

/**
 * @def PTR_CONTAINER_OF(ptr, type, member)
 * @brief Recover the enclosing struct pointer from a member pointer
 *
 * Given a pointer to member inside a type, returns a pointer to
 * the containing type instance. Used for intrusive data structures
 * where nodes are embedded directly in user structs.
 *
 * @param ptr    Pointer to the member field
 * @param type   Type of the containing struct
 * @param member Name of the member field within type
 *
 * @return Pointer to the containing struct
 *
 * @warning The caller must ensure ptr actually points to a member
 *          inside a type instance. This macro performs no validation -
 *          passing an unrelated pointer produces undefined behavior.
 *
 * @remark Canonical intrusive-container pattern used by Linux kernel
 *         lists, ThreadX queues, and similar embedded systems code
 *
 * Example:
 * @code
 *   typedef struct { int x; Node node; } MyItem;
 *   Node    *node_ptr = list_pop(&list);
 *   MyItem  *item     = PTR_CONTAINER_OF(node_ptr, MyItem, node);
 * @endcode
 *
 * @sa PTR_OFFSET_OF()
 */
#define PTR_CONTAINER_OF(ptr, type, member) \
    ((type*)((u8*)(ptr) - PTR_OFFSET_OF(type, member)))

/* ============================================================================
 * Pointer Tagging Constants
 *
 * Until VERIFY-140 these were core/primitives/limits.h's. VERIFY-140
 * split that header, its integer limits and platform information into
 * types.h, its sizes into sizes.h and these here, and removed it.
 * ========================================================================= */

/**
 * @brief Number of low-order bits available for pointer tagging.
 *
 * Aligned pointers have low bits that are always zero and can carry metadata.
 * This value reflects minimum pointer alignment on each platform width.
 *
 * - 64-bit: 8-byte alignment → 3 tag bits
 * - 32-bit: 4-byte alignment → 2 tag bits
 * - other:  conservative 1 tag bit, as where there is no uintptr_t, which
 *   C99 makes optional (7.18.1.4): UINTPTR_MAX is then not defined, and is
 *   tested for first (MISRA C:2012 rule 20.9, VERIFY-068)
 */
#if defined(UINTPTR_MAX) && (UINTPTR_MAX == UINT64_MAX)
#  define CANON_PTR_TAG_BITS 3
#elif defined(UINTPTR_MAX) && (UINTPTR_MAX == UINT32_MAX)
#  define CANON_PTR_TAG_BITS 2
#else
#  define CANON_PTR_TAG_BITS 1
#endif

/**
 * @brief Mask for extracting the tag stored in the low bits of a pointer.
 *
 * Always typed as uintptr_t to match pointer arithmetic; computed as a
 * usize, since where uintptr_t is a capability (CHERI, VERIFY-299) CHERI
 * Clang refuses one uintptr_t subtracted from another.
 *
 * Example:
 * ```c
 * usize      tag     = (uintptr_t)ptr & CANON_PTR_TAG_MASK;
 * void      *untagged = (void*)((uintptr_t)ptr & CANON_PTR_ADDR_MASK);
 * uintptr_t  tagged   = ((uintptr_t)untagged & CANON_PTR_ADDR_MASK) | tag;
 * ```
 */
#define CANON_PTR_TAG_MASK  ((uintptr_t)(((usize)1 << CANON_PTR_TAG_BITS) - (usize)1))

/** @brief Mask for stripping tag bits and recovering the original address. */
#define CANON_PTR_ADDR_MASK ((uintptr_t)(~CANON_PTR_TAG_MASK))

#endif /* CANON_CORE_PRIMITIVES_PTR_H */
