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

#ifndef CANON_DATA_STACK_H
#define CANON_DATA_STACK_H

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/ownership.h"
#include "semantics/option/option.h"
#include "data/vec/vec.h"

/**
 * @file stack.h
 * @brief Bounded LIFO stack — thin wrapper over vec_##type
 *
 * Provides a clean, intention-revealing LIFO interface with fixed capacity.
 * All operations delegate directly to the underlying vec with zero overhead.
 * push = vec_push, pop = vec_pop, peek = vec_last.
 *
 * Core ideas:
 * ────────────────────────────────────────────────────────────────────────────
 * - Zero overhead — every function is a direct vec passthrough
 * - LIFO semantics only — no enqueue, no front-access (use deque for that)
 * - Three-tier push API: Result (full diagnostics), try (bool), unchecked (void)
 * - result__Bool_Error from push/pop — matches vec and queue
 * - Option variants for pop and peek — no out-param required
 * - Caller owns the buffer (stack memory, arena, static, heap)
 * - Fixed capacity is intentional — real-time safe, deterministic
 * - All pointer parameters annotated with borrowed() per ownership.h conventions
 *
 * Push API tiers:
 * ────────────────────────────────────────────────────────────────────────────
 * - push(s, item):
 *     Returns result__Bool_Error with specific error codes.
 *     Use when you need to know WHY the push failed (NULL arg vs full).
 *
 * - try_push(s, item):
 *     Returns bool — true on success, false on any failure.
 *     Use in normal code paths where only pass/fail matters.
 *     No Result construction overhead.
 *
 * - push_unchecked(s, item):
 *     Returns void — no checks in release builds.
 *     Preconditions enforced by ensure_msg() in debug builds only.
 *     Use in tight loops where you have already verified
 *     the stack is not full via is_full().
 *
 * Note on result__Bool_Error:
 * ────────────────────────────────────────────────────────────────────────────
 * CANON_RESULT(_Bool, Error) token-pastes to result__Bool_Error (not
 * result_bool_Error): it is written with _Bool, a keyword in every standard.
 * All push/pop signatures use result__Bool_Error to match the type
 * instantiated by vec_impl.h.
 *
 * Dependency rule:
 * ────────────────────────────────────────────────────────────────────────────
 * stack.h is data/. It wraps data/vec/vec.h.
 * DEFINE_VEC(linkage, type) must be called before DEFINE_STACK(linkage, type).
 *
 * Include dependencies (direct only):
 * ────────────────────────────────────────────────────────────────────────────
 * - core/primitives/types.h    — usize and bool used directly in DECLARE_STACK
 *                                extern signatures and peek's return type
 * - core/primitives/contract.h — require_msg used directly in init and peek
 * - core/ownership.h           — borrowed() used directly in all generated
 *                                function signatures and DECLARE_STACK externs
 * - semantics/option/option.h  — option_##type_some/none called directly in
 *                                peek_option; type named in pop_option and
 *                                peek_option signatures; not transitive via vec.h
 * - data/vec/vec.h             — all MANGLE_VEC_* macros used directly
 *
 * Intentionally excluded:
 * - semantics/result/result.h  — result__Bool_Error is named in push/pop
 *                                signatures but the type is already instantiated
 *                                transitively by vec_impl.h via CANON_RESULT.
 *                                stack.h never calls CANON_RESULT itself.
 * - semantics/error.h          — no ERR_* codes referenced directly
 *
 * Thread-safety:
 * ────────────────────────────────────────────────────────────────────────────
 * Each stack instance is independent — no shared state.
 * Concurrent modifications require external synchronization.
 *
 * An interrupt handler counts as another thread. It can come between any two
 * steps of a call, and both ends of a stack write its count: an element is
 * then lost, or handed out twice. If a handler and the main code share one,
 * mask that interrupt around EVERY call the main code makes on it.
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Requires C99 or later
 * - Depends on data/vec/vec.h
 *
 * Performance:
 * ────────────────────────────────────────────────────────────────────────────
 * - push:                            O(1) — no allocation
 * - try_push:                        O(1) — no allocation, no Result
 * - push_unchecked:                  O(1) — zero overhead in release
 * - pop / pop_option:                O(1)
 * - peek / peek_option:              O(1)
 * - len / capacity / remaining:      O(1)
 * - is_empty / is_full:              O(1)
 * - clear:                           O(1)
 * - struct size:                     same as vec_##type (typedef alias)
 * - element overhead:                0 bytes beyond sizeof(type) per element
 *
 * Quick start:
 * ```c
 * #include "data/stack.h"
 *
 * // Vec and Option must be instantiated first
 * CANON_OPTION(int)
 * DEFINE_VEC(static inline, int)
 * DEFINE_STACK(static inline, int)
 *
 * // Stack-allocated buffer backing a LIFO stack
 * int buf[128];
 * stack_int s;
 * stack_int_init(&s, buf, 128);
 *
 * stack_int_push(&s, 10);
 * stack_int_push(&s, 20);
 *
 * int val;
 * stack_int_pop(&s, &val);   // val = 20 (LIFO)
 *
 * // Bool variant — no Result overhead
 * if (!stack_int_try_push(&s, 42)) {
 *     // stack is full or NULL — handle gracefully
 * }
 *
 * // Unchecked variant — the caller guarantees that it is not full
 * if (!stack_int_is_full(&s)) {
 *     stack_int_push_unchecked(&s, frame);
 * }
 *
 * // Option variant — no out-param needed
 * option_int top = stack_int_pop_option(&s);   // Some(frame), the last pushed
 *
 * // Peek without popping
 * option_int peek = stack_int_peek_option(&s);
 * ```
 *
 * Separate compilation:
 * ```c
 * // In tasks.h:
 * #include "semantics/option/option_decl.h"
 * #include "data/vec/vec_decl.h"
 * #include "data/stack.h"
 * #include "task.h"                  // typedef struct { ... } Task;
 * DECLARE_OPTION_ALL(extern, Task)
 * DECLARE_VEC(Task)
 * DECLARE_STACK(Task)
 *
 * // In tasks.c (which does not include tasks.h):
 * #include "semantics/option/option_defn.h"
 * #include "data/vec/vec_defn.h"
 * #include "data/stack.h"
 * #include "task.h"
 * DEFINE_OPTION_ALL(, Task)
 * DEFINE_VEC(, Task)
 * DEFINE_STACK(, Task)
 * ```
 * Built and linked by test/integration/separate_compilation_test.c
 * (VERIFY-049).
 *
 * Common use cases:
 * ────────────────────────────────────────────────────────────────────────────
 * - Undo/redo history
 * - Expression evaluation (RPN, operator precedence)
 * - Recursive descent parser state
 * - Backtracking algorithms (DFS frontier)
 * - Call stack simulation
 *
 * NOT suitable for:
 * ────────────────────────────────────────────────────────────────────────────
 * - FIFO access (use queue.h)
 * - Double-ended access (use deque.h)
 * - Random access by index (use vec directly)
 * - Auto-growing containers
 * - Multi-threaded access without external synchronization
 *
 * @sa data/vec/vec.h, data/queue.h, data/deque/deque.h
 */

/* ════════════════════════════════════════════════════════════════════════════
   DEFINE_STACK — emit all typedefs and functions for a typed LIFO stack
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Instantiates a typed LIFO stack as a thin wrapper over vec_##type
 *
 * Generated type (typedef alias, no new struct):
 * - stack_##type  (alias for vec_##type)
 *
 * Generated functions:
 *
 * Constructor:
 * - stack_##type##_init(s, buffer, capacity)  → void
 *
 * Queries:
 * - stack_##type##_len(s)                     → usize
 * - stack_##type##_capacity(s)                → usize
 * - stack_##type##_remaining(s)               → usize
 * - stack_##type##_is_empty(s)                → bool
 * - stack_##type##_is_full(s)                 → bool
 *
 * Push (Result variant — full diagnostics):
 * - stack_##type##_push(s, item)              → result__Bool_Error
 *
 * Push (bool variant — no Result overhead):
 * - stack_##type##_try_push(s, item)          → bool
 *
 * Push (unchecked variant — debug-only assertions):
 * - stack_##type##_push_unchecked(s, item)    → void
 *
 * Pop (Result variant):
 * - stack_##type##_pop(s, out)                → result__Bool_Error
 *
 * Pop (Option variant):
 * - stack_##type##_pop_option(s)              → option_##type
 *
 * Peek (bool + out-param variant):
 * - stack_##type##_peek(s, out)               → bool
 *
 * Peek (Option variant — preferred when caller has not checked is_empty):
 * - stack_##type##_peek_option(s)             → option_##type
 *
 * Misc:
 * - stack_##type##_clear(s)                   → void
 *
 * @param linkage C linkage specifier: `static inline`, `static`, or empty
 * @param type    Element type — DEFINE_VEC(linkage, type) must be called first
 *
 * @pre CANON_OPTION(type) has already been called for the same type
 * @pre DEFINE_VEC(linkage, type) has already been called for the same type
 *
 * @note stack_##type is a typedef alias for vec_##type — all vec
 *       functions remain usable. DEFINE_STACK only adds LIFO-named wrappers
 *       for clarity.
 *
 * Contracts (VERIFY-049): each function's ACSL, in the macro body, states
 * the contract of the vec function it calls. push, try_push and pop state
 * their frame once, at the top, and not per behaviour: WP frames a call by
 * the callee's top-level `assigns`, so a wrapper's narrower per-behaviour
 * frame is true but not provable (run 1 left exactly those seven goals; the
 * convention pool.h and vec_fmt.h already follow). That a refused call leaves
 * the stack as it was they say as a result, `unchanged`, since VERIFY-407:
 * from there a caller's proof has it, and goes on after the refusal.
 */
/* NOLINTBEGIN(bugprone-macro-parentheses): MISRA-DEV-012 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define DEFINE_STACK(linkage, type) \
\
/** \
 * @brief Fixed-capacity LIFO stack for type \
 * \
 * Typedef alias for vec_##type. \
 * All vec_##type functions are available; \
 * use stack_##type functions for LIFO-specific clarity. \
 */ \
typedef MANGLE_VEC_TYPE(type) stack_##type; \
CANON_C_BEGIN_ \
/** \
 * @brief Initializes the stack with a caller-owned buffer \
 * \
 * @param s        borrowed(stack_##type*) — must not be NULL \
 * @param buffer   borrowed(type*) — must remain valid for stack lifetime \
 * @param capacity Maximum number of elements \
 * \
 * @pre s != NULL \
 * @pre buffer != NULL || capacity == 0 \
 * \
 * @post Stack is empty, ready for push/pop \
 * @post Capacity is fixed — no growth possible \
 * @post s->items is buffer if capacity > 0, NULL if capacity == 0, as \
 *       vec_init returns it (VERIFY-062) \
 * @post If capacity > CANON_VEC_MAX_CAPACITY / sizeof(type), the stack is \
 *       zero (items NULL, capacity 0), as vec_init returns it: every push \
 *       then fails with ERR_INVALID_ARG (VERIFY-049 S4) \
 * \
 * Performance: \
 * - Time:  O(1) \
 * - Space: O(1) — wraps caller-provided buffer \
 */ \
/*@ requires \valid(s);                                                              \
    requires buffer == \null ==> capacity == 0;                                      \
    requires (capacity > 0 && capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*buffer))  \
    ==> \valid(buffer + (0 .. capacity - 1));                                        \
    assigns *s;                                                                      \
    behavior too_big:                                                                \
    assumes capacity > CANON_VEC_MAX_CAPACITY / sizeof(*buffer);                     \
    ensures s->items == \null && s->len == 0 && s->capacity == 0;                    \
    behavior ok:                                                                     \
    assumes capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*buffer);                    \
    ensures (capacity > 0 ==> s->items == buffer)                                    \
         && (capacity == 0 ==> s->items == \null)                                    \
         && s->len == 0 && s->capacity == capacity;                                  \
    complete behaviors;                                                              \
    disjoint behaviors; */                                                           \
linkage void stack_##type##_init( \
    borrowed(stack_##type*) s, borrowed(type*) buffer, usize capacity) \
{ \
    require_msg(s != NULL, "stack_" #type "_init: s cannot be NULL"); \
    *s = MANGLE_VEC_INIT(type)(buffer, capacity); \
} \
\
/** \
 * @brief Pushes an item onto the top of the stack, returns Result \
 * \
 * @param s    borrowed(stack_##type*) — initialized stack instance \
 * @param item Value to push \
 * @return result__Bool_Error — Ok(true) on success \
 * \
 * @post Returns Err(ERR_INVALID_ARG)       if s == NULL or s->items == NULL \
 * @post Returns Err(ERR_CAPACITY_EXCEEDED) if stack is full \
 * \
 * Performance: \
 * - Time:  O(1) — no allocation \
 * - Space: O(1) \
 */ \
/*@ requires s == \null || ((\valid_read(s) && s->len <= s->capacity && s->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*s->items) && (s->items == \null <==> s->capacity == 0) && (s->capacity > 0 ==> \valid_read(s->items + (0 .. s->capacity - 1)))) && \valid(s) && (s->capacity > 0 ==> \valid(s->items + (0 .. s->capacity - 1))) && \separated(s, s->items + (0 .. s->capacity - 1)));  \
    assigns s->len, s->items[0 .. s->capacity - 1];                                                                                                                                                                                                                                                                                                                                           \
    behavior invalid:                                                                                                                                                                                                                                                                                                                                                                         \
    assumes s == \null || (s != \null && s->items == \null);                                                                                                                                                                                                                                                                                                                                  \
    ensures \result.is_ok == \false && \result.val.err == ERR_INVALID_ARG;                                                                                                                                                                                                                                                                                                                    \
    ensures unchanged: s != \null ==> s->len == \old(s->len);                                                                                                                                                                                                                                                                                                                                 \
    ensures unchanged: s != \null ==> \forall integer k; 0 <= k < s->len                                                                                                                                                                                                                                                                                                                      \
        ==> s->items[k] == \old(s->items[k]);                                                                                                                                                                                                                                                                                                                                                 \
    behavior full:                                                                                                                                                                                                                                                                                                                                                                            \
    assumes s != \null && s->items != \null && s->len >= s->capacity;                                                                                                                                                                                                                                                                                                                         \
    ensures \result.is_ok == \false && \result.val.err == ERR_CAPACITY_EXCEEDED;                                                                                                                                                                                                                                                                                                              \
    ensures unchanged: s != \null ==> s->len == \old(s->len);                                                                                                                                                                                                                                                                                                                                 \
    ensures unchanged: s != \null ==> \forall integer k; 0 <= k < s->len                                                                                                                                                                                                                                                                                                                      \
        ==> s->items[k] == \old(s->items[k]);                                                                                                                                                                                                                                                                                                                                                 \
    behavior ok:                                                                                                                                                                                                                                                                                                                                                                              \
    assumes s != \null && s->items != \null && s->len < s->capacity;                                                                                                                                                                                                                                                                                                                          \
    ensures \result.is_ok == \true;                                                                                                                                                                                                                                                                                                                                                           \
    ensures s->len == \old(s->len) + 1;                                                                                                                                                                                                                                                                                                                                                       \
    ensures s->items[\old(s->len)] == item;                                                                                                                                                                                                                                                                                                                                                   \
    ensures \forall integer k; 0 <= k < \old(s->len) ==> s->items[k] == \old(s->items[k]);                                                                                                                                                                                                                                                                                                    \
    complete behaviors;                                                                                                                                                                                                                                                                                                                                                                       \
    disjoint behaviors; */                                                                                                                                                                                                                                                                                                                                                                    \
linkage result__Bool_Error stack_##type##_push( \
    borrowed(stack_##type*) s, type item) \
{ \
    return MANGLE_VEC_PUSH(type)(s, item); \
} \
\
/** \
 * @brief Pushes an item onto the top of the stack, returns bool (no Result overhead) \
 * \
 * @param s    borrowed(stack_##type*) — initialized stack instance \
 * @param item Value to push \
 * @return true on success, false if s == NULL, s->items == NULL, or stack is full \
 * \
 * @remark O(1) time, O(1) space — no allocation, no Result construction \
 * @remark Preferred over push in hot paths where only pass/fail matters \
 * \
 * @sa stack_##type##_push — Result variant with specific error codes \
 * @sa stack_##type##_push_unchecked — unchecked variant for maximum throughput \
 */ \
/*@ requires s == \null || ((\valid_read(s) && s->len <= s->capacity && s->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*s->items) && (s->items == \null <==> s->capacity == 0) && (s->capacity > 0 ==> \valid_read(s->items + (0 .. s->capacity - 1)))) && \valid(s) && (s->capacity > 0 ==> \valid(s->items + (0 .. s->capacity - 1))) && \separated(s, s->items + (0 .. s->capacity - 1)));  \
    assigns s->len, s->items[0 .. s->capacity - 1];                                                                                                                                                                                                                                                                                                                                           \
    behavior refuse:                                                                                                                                                                                                                                                                                                                                                                          \
    assumes s == \null || (s != \null && (s->items == \null || s->len >= s->capacity));                                                                                                                                                                                                                                                                                                       \
    ensures \result == \false;                                                                                                                                                                                                                                                                                                                                                                \
    ensures unchanged: s != \null ==> s->len == \old(s->len);                                                                                                                                                                                                                                                                                                                                 \
    ensures unchanged: s != \null ==> \forall integer k; 0 <= k < s->len                                                                                                                                                                                                                                                                                                                      \
        ==> s->items[k] == \old(s->items[k]);                                                                                                                                                                                                                                                                                                                                                 \
    behavior ok:                                                                                                                                                                                                                                                                                                                                                                              \
    assumes s != \null && s->items != \null && s->len < s->capacity;                                                                                                                                                                                                                                                                                                                          \
    ensures \result == \true;                                                                                                                                                                                                                                                                                                                                                                 \
    ensures s->len == \old(s->len) + 1;                                                                                                                                                                                                                                                                                                                                                       \
    ensures s->items[\old(s->len)] == item;                                                                                                                                                                                                                                                                                                                                                   \
    ensures \forall integer k; 0 <= k < \old(s->len) ==> s->items[k] == \old(s->items[k]);                                                                                                                                                                                                                                                                                                    \
    complete behaviors;                                                                                                                                                                                                                                                                                                                                                                       \
    disjoint behaviors; */                                                                                                                                                                                                                                                                                                                                                                    \
linkage bool stack_##type##_try_push( \
    borrowed(stack_##type*) s, type item) \
{ \
    return MANGLE_VEC_TRY_PUSH(type)(s, item); \
} \
\
/** \
 * @brief Pushes an item onto the top of the stack without any checking (fast path) \
 * \
 * @param s    borrowed(stack_##type*) — initialized stack instance \
 * @param item Value to push \
 * \
 * @pre s != NULL \
 * @pre s->items != NULL \
 * @pre Stack is not full — caller must guarantee this \
 * \
 * @note Preconditions enforced by ensure_msg() in debug builds only. \
 *       Undefined behavior in release builds if violated. \
 * \
 * @remark O(1) time, O(1) space — zero overhead in release builds \
 * @remark Use in tight loops where you have already checked is_full \
 * \
 * @sa stack_##type##_push — Result variant with full diagnostics \
 * @sa stack_##type##_try_push — bool variant with runtime checks \
 */ \
/*@ requires ((\valid_read(s) && s->len <= s->capacity && s->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*s->items) && (s->items == \null <==> s->capacity == 0) && (s->capacity > 0 ==> \valid_read(s->items + (0 .. s->capacity - 1)))) && \valid(s) && (s->capacity > 0 ==> \valid(s->items + (0 .. s->capacity - 1))) && \separated(s, s->items + (0 .. s->capacity - 1)));  \
    requires s->items != \null;                                                                                                                                                                                                                                                                                                                                                 \
    requires s->len < s->capacity;                                                                                                                                                                                                                                                                                                                                              \
    assigns s->len, s->items[s->len];                                                                                                                                                                                                                                                                                                                                           \
    ensures s->len == \old(s->len) + 1;                                                                                                                                                                                                                                                                                                                                         \
    ensures s->items[\old(s->len)] == item;                                                                                                                                                                                                                                                                                                                                     \
    ensures \forall integer k; 0 <= k < \old(s->len) ==> s->items[k] == \old(s->items[k]); */                                                                                                                                                                                                                                                                                   \
linkage void stack_##type##_push_unchecked( \
    borrowed(stack_##type*) s, type item) \
{ \
    MANGLE_VEC_PUSH_UNCHECKED(type)(s, item); \
} \
\
/** \
 * @brief Removes and returns the top item (LIFO order) \
 * \
 * @param s   borrowed(stack_##type*) — initialized stack instance \
 * @param out borrowed(type*) — pointer to store the popped value \
 * @return result__Bool_Error — Ok(true) on success \
 * \
 * @post Returns Err(ERR_INVALID_ARG)   if s == NULL, out == NULL, \
 *       or s->items == NULL \
 * @post Returns Err(ERR_EMPTY) if stack is empty         \
 * \
 * Performance: \
 * - Time:  O(1) \
 * - Space: O(1) \
 */ \
/*@ requires s == \null || ((\valid_read(s) && s->len <= s->capacity && s->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*s->items) && (s->items == \null <==> s->capacity == 0) && (s->capacity > 0 ==> \valid_read(s->items + (0 .. s->capacity - 1)))) && \valid(s) && (s->capacity > 0 ==> \valid(s->items + (0 .. s->capacity - 1))) && \separated(s, s->items + (0 .. s->capacity - 1)));  \
    requires out == \null || \valid(out);                                                                                                                                                                                                                                                                                                                                                     \
    requires (s != \null && out != \null) ==>                                                                                                                                                                                                                                                                                                                                                 \
    \separated(out, s->items + (0 .. s->capacity - 1)) && \separated(out, s);                                                                                                                                                                                                                                                                                                                 \
    assigns s->len, *out;                                                                                                                                                                                                                                                                                                                                                                     \
    behavior invalid:                                                                                                                                                                                                                                                                                                                                                                         \
    assumes s == \null || out == \null || (s != \null && s->items == \null);                                                                                                                                                                                                                                                                                                                  \
    ensures \result.is_ok == \false && \result.val.err == ERR_INVALID_ARG;                                                                                                                                                                                                                                                                                                                    \
    ensures unchanged: s != \null ==> s->len == \old(s->len);                                                                                                                                                                                                                                                                                                                                 \
    ensures unchanged: out != \null ==> *out == \old(*out);                                                                                                                                                                                                                                                                                                                                   \
    behavior empty:                                                                                                                                                                                                                                                                                                                                                                           \
    assumes s != \null && out != \null && s->items != \null && s->len == 0;                                                                                                                                                                                                                                                                                                                   \
    ensures \result.is_ok == \false && \result.val.err == ERR_EMPTY;                                                                                                                                                                                                                                                                                                                          \
    ensures unchanged: s != \null ==> s->len == \old(s->len);                                                                                                                                                                                                                                                                                                                                 \
    ensures unchanged: out != \null ==> *out == \old(*out);                                                                                                                                                                                                                                                                                                                                   \
    behavior ok:                                                                                                                                                                                                                                                                                                                                                                              \
    assumes s != \null && out != \null && s->items != \null && s->len > 0;                                                                                                                                                                                                                                                                                                                    \
    ensures \result.is_ok == \true;                                                                                                                                                                                                                                                                                                                                                           \
    ensures s->len == \old(s->len) - 1;                                                                                                                                                                                                                                                                                                                                                       \
    ensures *out == \old(s->items[s->len - 1]);                                                                                                                                                                                                                                                                                                                                               \
    ensures \forall integer k; 0 <= k < s->len ==> s->items[k] == \old(s->items[k]);                                                                                                                                                                                                                                                                                                          \
    complete behaviors;                                                                                                                                                                                                                                                                                                                                                                       \
    disjoint behaviors; */                                                                                                                                                                                                                                                                                                                                                                    \
linkage result__Bool_Error stack_##type##_pop( \
    borrowed(stack_##type*) s, borrowed(type*) out) \
{ \
    return MANGLE_VEC_POP(type)(s, out); \
} \
\
/** \
 * @brief Removes and returns the top item as Option<(type)> \
 * \
 * @param s borrowed(stack_##type*) — initialized stack instance \
 * @return option_##type — Some(item) on success, None if empty or invalid \
 * \
 * Performance: \
 * - Time:  O(1) \
 * - Space: O(1) \
 */ \
/*@ requires s == \null || ((\valid_read(s) && s->len <= s->capacity && s->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*s->items) && (s->items == \null <==> s->capacity == 0) && (s->capacity > 0 ==> \valid_read(s->items + (0 .. s->capacity - 1)))) && \valid(s) && (s->capacity > 0 ==> \valid(s->items + (0 .. s->capacity - 1))) && \separated(s, s->items + (0 .. s->capacity - 1)));  \
    assigns s->len;                                                                                                                                                                                                                                                                                                                                                                           \
    behavior some:                                                                                                                                                                                                                                                                                                                                                                            \
    assumes s != \null && s->items != \null && s->len > 0;                                                                                                                                                                                                                                                                                                                                    \
    assigns s->len;                                                                                                                                                                                                                                                                                                                                                                           \
    ensures \result.has_value == \true;                                                                                                                                                                                                                                                                                                                                                       \
    ensures \result.value == \old(s->items[s->len - 1]);                                                                                                                                                                                                                                                                                                                                      \
    ensures s->len == \old(s->len) - 1;                                                                                                                                                                                                                                                                                                                                                       \
    behavior none:                                                                                                                                                                                                                                                                                                                                                                            \
    assumes s == \null || (s != \null && (s->items == \null || s->len == 0));                                                                                                                                                                                                                                                                                                                 \
    ensures \result.has_value == \false;                                                                                                                                                                                                                                                                                                                                                      \
    ensures unchanged: s != \null ==> s->len == \old(s->len);                                                                                                                                                                                                                                                                                                                                 \
    complete behaviors;                                                                                                                                                                                                                                                                                                                                                                       \
    disjoint behaviors; */                                                                                                                                                                                                                                                                                                                                                                    \
linkage MANGLE_OPTION_TYPE(type) stack_##type##_pop_option( \
    borrowed(stack_##type*) s) \
{ \
    return MANGLE_VEC_POP_OPTION(type)(s); \
} \
\
/** \
 * @brief Returns the top item without removing it \
 * \
 * Use peek_option() when the caller has not already confirmed the stack \
 * is non-empty. Use peek() as a fast path after an is_empty() check. \
 * \
 * @param s   borrowed(const stack_##type*) — must not be NULL \
 * @param out borrowed(type*) — must not be NULL \
 * @return true if a value was written to *out, false if stack is empty \
 * \
 * @pre s   != NULL (programming error — triggers require_msg) \
 * @pre out != NULL (programming error — triggers require_msg) \
 * @pre out does not point into the stack's buffer or at the stack itself: \
 *      the copy would write the stack (VERIFY-049 S5, as vec's G1) \
 * \
 * @post Stack is unchanged \
 * \
 * Performance: \
 * - Time:  O(1) \
 * - Space: O(1) \
 */ \
/*@ requires \valid_read(s) && s->len <= s->capacity && s->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*s->items) && (s->items == \null <==> s->capacity == 0) && (s->capacity > 0 ==> \valid_read(s->items + (0 .. s->capacity - 1)));  \
    requires \valid(out);                                                                                                                                                                                                               \
    requires \separated(out, s);                                                                                                                                                                                                        \
    requires s->capacity > 0 ==> \separated(out, s->items + (0 .. s->capacity - 1));                                                                                                                                                    \
    assigns *out;                                                                                                                                                                                                                       \
    behavior empty:                                                                                                                                                                                                                     \
    assumes s->len == 0;                                                                                                                                                                                                                \
    assigns \nothing;                                                                                                                                                                                                                   \
    ensures \result == \false;                                                                                                                                                                                                          \
    behavior top:                                                                                                                                                                                                                       \
    assumes s->len > 0;                                                                                                                                                                                                                 \
    ensures \result == \true;                                                                                                                                                                                                           \
    ensures *out == s->items[s->len - 1];                                                                                                                                                                                               \
    complete behaviors;                                                                                                                                                                                                                 \
    disjoint behaviors; */                                                                                                                                                                                                              \
linkage bool stack_##type##_peek( \
    borrowed(const stack_##type*) s, borrowed(type*) out) \
{ \
    require_msg(s   != NULL, "stack_" #type "_peek: s cannot be NULL"); \
    require_msg(out != NULL, "stack_" #type "_peek: out cannot be NULL"); \
    if (MANGLE_VEC_IS_EMPTY(type)(s)) { return false; } \
    type* last = MANGLE_VEC_LAST(type)(s); \
    if (!last) { return false; } \
    *out = *last; \
    return true; \
} \
\
/** \
 * @brief Returns the top item as Option<(type)> without removing it \
 * \
 * Preferred over peek() when the caller has not already confirmed the \
 * stack is non-empty. Returns None cleanly instead of requiring a \
 * prior is_empty() check. \
 * \
 * @param s borrowed(const stack_##type*) — must not be NULL \
 * @return option_##type — Some(top) if non-empty, None if empty \
 * \
 * @pre s != NULL (programming error — triggers require_msg via peek) \
 * \
 * @post Stack is unchanged \
 * \
 * Performance: \
 * - Time:  O(1) \
 * - Space: O(1) \
 */ \
/*@ requires \valid_read(s) && s->len <= s->capacity && s->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*s->items) && (s->items == \null <==> s->capacity == 0) && (s->capacity > 0 ==> \valid_read(s->items + (0 .. s->capacity - 1)));  \
    assigns \nothing;                                                                                                                                                                                                                   \
    behavior empty:                                                                                                                                                                                                                     \
    assumes s->len == 0;                                                                                                                                                                                                                \
    ensures \result.has_value == \false;                                                                                                                                                                                                \
    behavior top:                                                                                                                                                                                                                       \
    assumes s->len > 0;                                                                                                                                                                                                                 \
    ensures \result.has_value == \true;                                                                                                                                                                                                 \
    ensures \result.value == s->items[s->len - 1];                                                                                                                                                                                      \
    complete behaviors;                                                                                                                                                                                                                 \
    disjoint behaviors; */                                                                                                                                                                                                              \
linkage MANGLE_OPTION_TYPE(type) stack_##type##_peek_option( \
    borrowed(const stack_##type*) s) \
{ \
    type val = CANON_ZERO_INIT_; /* zero-init so val is never uninitialized on any path */ \
    if (stack_##type##_peek(s, &val)) { \
        return MANGLE_OPTION_SOME(type)(val); \
    } \
    return MANGLE_OPTION_NONE(type)(); \
} \
\
/** \
 * @brief Returns the current number of elements \
 * \
 * @param s borrowed(const stack_##type*) — NULL-safe, returns 0 if NULL \
 * @return usize \
 * \
 * Performance: \
 * - Time:  O(1) \
 * - Space: O(1) \
 */ \
/*@ requires s == \null || (\valid_read(s) && s->len <= s->capacity && s->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*s->items) && (s->items == \null <==> s->capacity == 0) && (s->capacity > 0 ==> \valid_read(s->items + (0 .. s->capacity - 1))));  \
    assigns \nothing;                                                                                                                                                                                                                                   \
    ensures \result == (s == \null ? 0 : s->len); */                                                                                                                                                                                                    \
linkage usize stack_##type##_len( \
    borrowed(const stack_##type*) s) \
{ \
    return MANGLE_VEC_LEN(type)(s); \
} \
\
/** \
 * @brief Returns the fixed maximum capacity \
 * \
 * @param s borrowed(const stack_##type*) — NULL-safe, returns 0 if NULL \
 * @return usize \
 * \
 * Performance: \
 * - Time:  O(1) \
 * - Space: O(1) \
 */ \
/*@ requires s == \null || (\valid_read(s) && s->len <= s->capacity && s->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*s->items) && (s->items == \null <==> s->capacity == 0) && (s->capacity > 0 ==> \valid_read(s->items + (0 .. s->capacity - 1))));  \
    assigns \nothing;                                                                                                                                                                                                                                   \
    ensures \result == (s == \null ? 0 : s->capacity); */                                                                                                                                                                                               \
linkage usize stack_##type##_capacity( \
    borrowed(const stack_##type*) s) \
{ \
    return MANGLE_VEC_CAPACITY(type)(s); \
} \
\
/** \
 * @brief Returns remaining free slots (capacity - len) \
 * \
 * @param s borrowed(const stack_##type*) — NULL-safe, returns 0 if NULL \
 * @return usize \
 * \
 * Performance: \
 * - Time:  O(1) \
 * - Space: O(1) \
 */ \
/*@ requires s == \null || (\valid_read(s) && s->len <= s->capacity && s->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*s->items) && (s->items == \null <==> s->capacity == 0) && (s->capacity > 0 ==> \valid_read(s->items + (0 .. s->capacity - 1))));  \
    assigns \nothing;                                                                                                                                                                                                                                   \
    ensures s == \null ==> \result == 0;                                                                                                                                                                                                                \
    ensures s != \null ==> \result == s->capacity - s->len; */                                                                                                                                                                                          \
linkage usize stack_##type##_remaining( \
    borrowed(const stack_##type*) s) \
{ \
    return MANGLE_VEC_REMAINING(type)(s); \
} \
\
/** \
 * @brief Returns true if the stack has no elements (len == 0) \
 * \
 * @param s borrowed(const stack_##type*) — NULL-safe, returns true if NULL \
 * @return bool \
 * \
 * Performance: \
 * - Time:  O(1) \
 * - Space: O(1) \
 */ \
/*@ requires s == \null || (\valid_read(s) && s->len <= s->capacity && s->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*s->items) && (s->items == \null <==> s->capacity == 0) && (s->capacity > 0 ==> \valid_read(s->items + (0 .. s->capacity - 1))));  \
    assigns \nothing;                                                                                                                                                                                                                                   \
    ensures \result <==> (s == \null || s->len == 0); */                                                                                                                                                                                                \
linkage bool stack_##type##_is_empty( \
    borrowed(const stack_##type*) s) \
{ \
    return MANGLE_VEC_IS_EMPTY(type)(s); \
} \
\
/** \
 * @brief Returns true if the stack is at capacity (len == capacity) \
 * \
 * @param s borrowed(const stack_##type*) — NULL-safe, returns true if NULL \
 * @return bool \
 * \
 * Performance: \
 * - Time:  O(1) \
 * - Space: O(1) \
 */ \
/*@ requires s == \null || (\valid_read(s) && s->len <= s->capacity && s->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*s->items) && (s->items == \null <==> s->capacity == 0) && (s->capacity > 0 ==> \valid_read(s->items + (0 .. s->capacity - 1))));  \
    assigns \nothing;                                                                                                                                                                                                                                   \
    ensures \result <==> (s == \null || s->len >= s->capacity); */                                                                                                                                                                                      \
linkage bool stack_##type##_is_full( \
    borrowed(const stack_##type*) s) \
{ \
    return MANGLE_VEC_IS_FULL(type)(s); \
} \
\
/** \
 * @brief Resets the stack to empty state (O(1), does not zero buffer) \
 * \
 * @param s borrowed(stack_##type*) — NULL-safe \
 * \
 * @post s->len == 0 \
 * @post Buffer contents are NOT zeroed — only logical state is reset \
 * @note For sensitive data, zero the buffer manually before calling clear \
 * \
 * Performance: \
 * - Time:  O(1) \
 * - Space: O(1) \
 */ \
/*@ requires s == \null || ((\valid_read(s) && s->len <= s->capacity && s->capacity <= CANON_VEC_MAX_CAPACITY / sizeof(*s->items) && (s->items == \null <==> s->capacity == 0) && (s->capacity > 0 ==> \valid_read(s->items + (0 .. s->capacity - 1)))) && \valid(s) && (s->capacity > 0 ==> \valid(s->items + (0 .. s->capacity - 1))) && \separated(s, s->items + (0 .. s->capacity - 1)));  \
    assigns s->len;                                                                                                                                                                                                                                                                                                                                                                           \
    behavior null:                                                                                                                                                                                                                                                                                                                                                                            \
    assumes s == \null;                                                                                                                                                                                                                                                                                                                                                                       \
    assigns \nothing;                                                                                                                                                                                                                                                                                                                                                                         \
    behavior live:                                                                                                                                                                                                                                                                                                                                                                            \
    assumes s != \null;                                                                                                                                                                                                                                                                                                                                                                       \
    assigns s->len;                                                                                                                                                                                                                                                                                                                                                                           \
    ensures s->len == 0;                                                                                                                                                                                                                                                                                                                                                                      \
    complete behaviors;                                                                                                                                                                                                                                                                                                                                                                       \
    disjoint behaviors; */                                                                                                                                                                                                                                                                                                                                                                    \
linkage void stack_##type##_clear(borrowed(stack_##type*) s) { \
    MANGLE_VEC_CLEAR(type)(s); \
} \
CANON_C_END_
/* NOLINTEND(bugprone-macro-parentheses) */

/* ════════════════════════════════════════════════════════════════════════════
   DECLARE_STACK — forward-declare a typed stack (for separate compilation)
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Forward-declares a typed stack and all its function signatures
 *
 * Use in shared headers alongside DECLARE_VEC(type).
 * Match with DEFINE_STACK(linkage, type) in exactly one .c file.
 *
 * Note: push and pop return result__Bool_Error (not result_bool_Error).
 * CANON_RESULT(_Bool, Error) token-pastes to result__Bool_Error in every
 * standard (written with bool, C23 would paste bool as written).
 *
 * @param type Element type — DECLARE_VEC(type) must be called first
 *
 * @pre DECLARE_VEC(type) has already been called for the same type
 * @pre option_##type is declared (DECLARE_OPTION_ALL(extern, type))
 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define DECLARE_STACK(type) \
\
typedef MANGLE_VEC_TYPE(type) stack_##type; \
CANON_C_BEGIN_ \
extern void                stack_##type##_init(borrowed(stack_##type*) s, borrowed(type*) buffer, usize capacity); \
extern result__Bool_Error  stack_##type##_push(borrowed(stack_##type*) s, type item); \
extern bool                stack_##type##_try_push(borrowed(stack_##type*) s, type item); \
extern void                stack_##type##_push_unchecked(borrowed(stack_##type*) s, type item); \
extern result__Bool_Error  stack_##type##_pop(borrowed(stack_##type*) s, borrowed(type*) out); \
extern MANGLE_OPTION_TYPE(type) stack_##type##_pop_option(borrowed(stack_##type*) s); \
extern bool                stack_##type##_peek(borrowed(const stack_##type*) s, borrowed(type*) out); \
extern MANGLE_OPTION_TYPE(type) stack_##type##_peek_option(borrowed(const stack_##type*) s); \
extern usize               stack_##type##_len(borrowed(const stack_##type*) s); \
extern usize               stack_##type##_capacity(borrowed(const stack_##type*) s); \
extern usize               stack_##type##_remaining(borrowed(const stack_##type*) s); \
extern bool                stack_##type##_is_empty(borrowed(const stack_##type*) s); \
extern bool                stack_##type##_is_full(borrowed(const stack_##type*) s); \
extern void                stack_##type##_clear(borrowed(stack_##type*) s); \
CANON_C_END_

#endif /* CANON_DATA_STACK_H */
