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
 * @file contract.h
 * @brief Explicit contracts, invariants, and assertions for Canon-C
 *
 * Provides explicit contract checking with better error messages and
 * customizable panic handling. Replaces standard assert() with semantic
 * clarity: require() for preconditions, ensure() for debug checks,
 * unreachable() for impossible code paths.
 *
 * Core ideas:
 * ────────────────────────────────────────────────────────────────────────────
 * - Explicitness: Contracts are visible and self-documenting in code
 * - Safety: Catch invariant violations early with clear diagnostics
 * - Flexibility: require() always checks, ensure() only in debug builds
 * - Clarity: Different macros signal different contract types
 * - Customizable: Single panic handler for all contract violations
 *
 * Header-only usage:
 * ────────────────────────────────────────────────────────────────────────────
 * This header is self-contained — no separate .c file is required.
 * However, exactly one translation unit must provide the handler definition
 * by defining CANON_CONTRACT_IMPL before including this header:
 *
 *   // In exactly one .c file (e.g. main.c):
 *   #define CANON_CONTRACT_IMPL
 *   #include "core/primitives/contract.h"
 *
 *   // In all other .c files:
 *   #include "core/primitives/contract.h"
 *
 * Defined in zero translation units: linker error, undefined reference to
 * canon_contract_handler; in two or more: duplicate symbol. Both failure
 * modes are loud and immediate: no runtime behavior is silently wrong.
 *
 * Build configuration flags:
 * ────────────────────────────────────────────────────────────────────────────
 * Four independent flags control enforcement levels:
 *
 * CANON_CONTRACT_IMPL (define in exactly one translation unit)
 *   Emits the definition of canon_contract_handler. Required once per
 *   program. All other TUs see the extern declaration and link against it.
 *
 * CANON_STRICT (define to enable)
 *   Promotes ensure() and ensure_msg() to always-on: they check their
 *   condition in every build, as require() and require_msg() do unless
 *   CANON_NO_REQUIRE is defined. Use for certified builds (DO-178C,
 *   ISO 26262) where debug-only checks must survive into production.
 *   Takes precedence over NDEBUG, and over CANON_NO_REQUIRE, for ensure
 *   variants.
 *
 *   #define CANON_STRICT
 *   #include "core/primitives/contract.h"
 *
 * NDEBUG (standard — define to disable debug checks)
 *   Disables ensure() and ensure_msg() in release builds.
 *   Has no effect when CANON_STRICT is defined.
 *   Standard convention — same as assert.h.
 *
 * CANON_NO_REQUIRE (define to disable — use with extreme caution)
 *   Disables require() and require_msg() — the always-on precondition
 *   checks. Only for environments where contract violations have been
 *   proved impossible by formal verification (Frama-C, SPARK) and the
 *   panic handler overhead is unacceptable (bare metal, ISR).
 *   Without CANON_STRICT it disables ensure() and ensure_msg() too: in a
 *   debug build they expand to require() and require_msg().
 *
 *   WARNING: Disabling require() removes Canon-C's last line of defense
 *   against null pointer dereference, overflow, and invariant violations.
 *   Do not use unless formal proof covers every call site.
 *
 *   #define CANON_NO_REQUIRE
 *   #include "core/primitives/contract.h"
 *
 * CANON_NO_GNU_EXTENSIONS (define to disable compiler-specific extensions)
 *   Disables __builtin_unreachable(), __assume(0), #pragma message and the
 *   noreturn attribute or declspec (C11's _Noreturn stays). For strictly
 *   conforming C99, or compilers without these extensions: unreachable()
 *   degrades to a no-op hint (the panic call still fires in debug builds).
 *
 * CANON_FREESTANDING (define for a build without a C library)
 *   Leaves out <stdio.h>, <stdlib.h> and the default handler, which prints
 *   and calls abort(): the program installs its own. Until it does, and
 *   after one that returns, a violation stops at __builtin_trap(), or in an
 *   endless loop under CANON_NO_GNU_EXTENSIONS or another compiler. Frama-C
 *   reads the default handler still. README, "Freestanding" (VERIFY-177).
 *
 * Enforcement matrix:
 * ────────────────────────────────────────────────────────────────────────────
 *
 *   Flag combination                  require()   ensure()
 *   ──────────────────────────────────────────────────────
 *   default (nothing defined)         ON          debug only
 *   NDEBUG                            ON          OFF
 *   CANON_STRICT                      ON          ON (always)
 *   CANON_STRICT + NDEBUG             ON          ON (STRICT wins)
 *   CANON_NO_REQUIRE                  OFF         OFF (debug: ensure is require)
 *   CANON_NO_REQUIRE + NDEBUG         OFF         OFF
 *   CANON_NO_REQUIRE + CANON_STRICT   OFF         ON
 *
 * Recommended build configurations:
 * ────────────────────────────────────────────────────────────────────────────
 *   Development:       default — require ON, ensure debug-only
 *   Release:           NDEBUG  — require ON, ensure OFF
 *   Certified build:   CANON_STRICT — require ON, ensure ON (always)
 *   Formal proof done: CANON_NO_REQUIRE — require and ensure OFF (proved impossible)
 *   Strict C99:        CANON_NO_GNU_EXTENSIONS — no compiler extensions
 *
 * Performance:
 * ────────────────────────────────────────────────────────────────────────────
 * - All checks: O(1) — simple boolean expression evaluation
 * - require(): Always enabled by default, 1 branch + handler call on failure
 * - ensure(): Zero cost in release builds (NDEBUG defined, CANON_STRICT not)
 * - unreachable(): Zero cost hint in release, abort in debug
 * - Panic handler: User-defined, typically prints message + aborts
 *
 * Thread-safety:
 * ────────────────────────────────────────────────────────────────────────────
 * - Macros themselves are thread-safe (no shared state)
 * - Panic handler must be thread-safe if used in multithreaded context
 * - Default panic handler uses fprintf (not guaranteed thread-safe on all platforms)
 * - contract_set_handler() is NOT thread-safe — call once during init only
 * - canon_contract_handler is the library's ONLY global mutable object;
 *   the full contract is in docs/thread-safety.md
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Requires C99 or later (__FILE__, __LINE__, __func__ are C99 guaranteed)
 * - Stops with abort(), also after a handler that returns; freestanding: above
 * - Compiler-specific hints (__builtin_unreachable, __assume) are used where
 *   available and guarded by CANON_NO_GNU_EXTENSIONS for strict builds
 * - NDEBUG macro follows standard convention (same as assert.h)
 *
 * Formal verification:
 * ────────────────────────────────────────────────────────────────────────────
 * When __FRAMAC__ is defined (automatic under Frama-C), the default
 * handler's stdio body is replaced with a non-terminating while(1){}
 * loop. The function contract specifies `ensures \false` and
 * `exits \false`, together stating that the handler never returns and
 * never calls exit(), and `terminates \false`, stating that it need not
 * terminate. WP proves the first two because the loop has no exit, and
 * the third asks nothing; the loop carries no invariant. (Until VERIFY-039
 * G14 it carried `loop invariant \false`, whose establishment is the goal
 * `false`, and the contract left termination to the default, which the
 * loop cannot meet: two false goals in every unit that includes this
 * header.) This pattern avoids ~20 spurious fprintf/fflush goals that
 * would otherwise appear in every WP run of a header that uses
 * require_msg or ensure_msg at runtime, while still proving the critical
 * property (non-return) that callers depend on. The runtime behavior in
 * normal (non-Frama-C) builds is unchanged.
 *
 * Handler storage:
 * ────────────────────────────────────────────────────────────────────────────
 * canon_contract_handler is a plain extern variable, defined in the TU that
 * defines CANON_CONTRACT_IMPL and shared by all TUs through C's extern
 * linkage; contract_set_handler() writes it directly, with no indirection.
 *
 * Typical use cases:
 * ────────────────────────────────────────────────────────────────────────────
 * - Precondition checks: require(ptr != NULL)
 * - Postcondition checks: ensure(result >= 0)
 * - Invariant checks: ensure(pool->used <= pool->capacity)
 * - Unreachable code: unreachable() in switch default cases
 * - Custom error messages: require_msg(len > 0, "empty buffer")
 *
 * NOT suitable for:
 * ────────────────────────────────────────────────────────────────────────────
 * - Recoverable errors (use Result type instead)
 * - Input validation from untrusted sources (use explicit checks + errors)
 * - Performance-critical hot loops (check once outside loop)
 * - Expected failure conditions (contracts are for bugs, not expected errors)
 *
 * @sa types.h, result.h
 */

#ifndef CANON_CORE_PRIMITIVES_CONTRACT_H
#define CANON_CORE_PRIMITIVES_CONTRACT_H

#include "types.h"
#ifndef CANON_FREESTANDING
/* cppcheck-suppress misra-c2012-21.6 ; MISRA-DEV-016 */
#include <stdio.h>
#include <stdlib.h>
#endif
#include <stddef.h>  /* where C23 defines unreachable(): see canon_unreachable */

/* ============================================================================
 * Contract Violation Handler
 * ========================================================================= */

/**
 * @brief Contract violation handler function type
 *
 * Called on a contract's violation. Must not return: one that does is stopped.
 *
 * @param file Source file where violation occurred
 * @param line Line number of violation
 * @param func Function name where violation occurred
 * @param expr Expression that failed (stringified condition)
 * @param msg  Optional custom message (may be NULL)
 */
typedef void (*contract_handler_fn)(
    const char* file,
    int         line,
    const char* func,
    const char* expr,
    const char* msg
);

/**
 * @brief Default contract violation handler
 *
 * Prints diagnostic information to stderr and calls abort(). This is the
 * default handler used if no custom handler is installed. A freestanding
 * build (CANON_FREESTANDING) leaves it out: the program installs its own.
 *
 * @note Not thread-safe (uses fprintf). Never returns.
 *
 * Formal verification: under Frama-C (__FRAMAC__ defined), the stdio
 * body is replaced with a non-terminating loop, which needs no library and
 * stays in a freestanding build. The contract states `ensures \false` and
 * `exits \false`, which WP proves because the loop has no exit, and
 * `terminates \false`: the handler need not terminate. */
#if !defined(CANON_FREESTANDING) || defined(__FRAMAC__)
/*@
  terminates \false;
  assigns \nothing;
  ensures \false;
  exits   \false;
 */
static inline void contract_default_handler(
    const char* file,
    int         line,
    const char* func,
    const char* expr,
    const char* msg
) {
#ifndef __FRAMAC__
    (void)fprintf(stderr, "\n");
    (void)fprintf(stderr, "════════════════════════════════════════════════════════════════\n");
    (void)fprintf(stderr, "CONTRACT VIOLATION\n");
    (void)fprintf(stderr, "════════════════════════════════════════════════════════════════\n");
    (void)fprintf(stderr, "Location:   %s:%d\n", file, line);
    (void)fprintf(stderr, "Function:   %s\n",    func);
    (void)fprintf(stderr, "Condition:  %s\n",    expr);
    if (msg != NULL) {
        (void)fprintf(stderr, "Message:    %s\n", msg);
    }
    (void)fprintf(stderr, "════════════════════════════════════════════════════════════════\n");
    (void)fprintf(stderr, "\n");
    (void)fflush(stderr);
    abort();
#else
    /* Under Frama-C, replace the stdio body with a non-terminating loop.
     * The loop has no exit, so the function never returns and never
     * calls exit(): WP proves `ensures \false` and `exits \false` from
     * that alone, with no invariant. `terminates \false` in the contract
     * says the loop need not end. */
    (void)file;
    (void)line;
    (void)func;
    (void)expr;
    (void)msg;
    /*@ loop assigns \nothing; */
    while (1) { }
#endif
}
#endif

/* ============================================================================
 * Handler storage
 * ============================================================================
 *
 * canon_contract_handler is a plain extern variable shared across all
 * translation units through standard C extern linkage. Exactly one of
 * them defines CANON_CONTRACT_IMPL before including this header, and
 * emits the definition; the others link against the same slot. It holds
 * contract_default_handler, or in a freestanding build no handler (NULL).
 *
 * contract_set_handler() writes directly to this variable — no indirection.
 * It is NOT thread-safe. Call once during program initialization, before
 * any concurrent code runs.
 * ========================================================================= */

/* Declared in every translation unit, so that the definition below, in the
 * one that sets CANON_CONTRACT_IMPL, has its declaration before it (MISRA
 * C:2012 rule 8.4, VERIFY-068). */
CANON_C_BEGIN_ extern contract_handler_fn canon_contract_handler; CANON_C_END_

#ifdef CANON_CONTRACT_IMPL
    /* The global contract violation handler, defined in the translation
     * unit that sets CANON_CONTRACT_IMPL: contract_default_handler, or in
     * a freestanding build none, until the program installs its own.
     * Write through contract_set_handler() only. */
    #if defined(CANON_FREESTANDING) && !defined(__FRAMAC__)
    contract_handler_fn canon_contract_handler = NULL;
    #else
    contract_handler_fn canon_contract_handler = contract_default_handler;
    #endif
#endif

/**
 * @brief Set a custom contract violation handler (program-wide)
 *
 * Replaces the default handler for all subsequent contract violations
 * across all translation units. Call once during program initialization,
 * before spawning threads.
 *
 * @param handler Function to call on contract violations (must not return).
 *                Passing NULL restores the default handler; in a
 *                freestanding build, which has none, it leaves none.
 *
 * Example:
 * ```c
 * void my_handler(const char* file, int line, const char* func,
 *                 const char* expr, const char* msg) {
 *     log_fatal("Contract failed: %s at %s:%d", expr, file, line);
 *     cleanup_and_exit(1);
 * }
 *
 * int main(void) { contract_set_handler(my_handler); ... }
 * ```
 */
#if !defined(CANON_FREESTANDING) || defined(__FRAMAC__)
static inline void contract_set_handler(contract_handler_fn handler) {
    canon_contract_handler = handler
        ? handler
        : contract_default_handler;
}
#else
static inline void contract_set_handler(contract_handler_fn handler) {
    canon_contract_handler = handler;
}
#endif

/* ============================================================================
 * Internal Helper Macros
 * ========================================================================= */

/**
 * @brief Compiler hint for unreachable code paths
 *
 * Provides an optimization hint to the compiler when a code path is
 * provably unreachable. This is a hint only — the panic call in
 * unreachable() fires before this is ever reached in debug builds.
 *
 * Disabled entirely when CANON_NO_GNU_EXTENSIONS is defined, falling
 * back to a safe no-op.
 *
 * @note This is a code-generation hint, not a safety mechanism.
 *       Safety is provided by the panic call that precedes it.
 */
#if !defined(CANON_NO_GNU_EXTENSIONS) && defined(__GNUC__)
    #define CANON_UNREACHABLE_HINT() __builtin_unreachable()
#elif !defined(CANON_NO_GNU_EXTENSIONS) && defined(_MSC_VER)
    #define CANON_UNREACHABLE_HINT() __assume(0)
#else
    #define CANON_UNREACHABLE_HINT() ((void)0)
#endif

/**
 * @brief Internal macro: how each compiler is told that a function does not
 *        return
 *
 * GCC and Clang take the attribute, MSVC the declspec, and another compiler
 * at C11 or later the keyword; under CANON_NO_GNU_EXTENSIONS only the
 * keyword, and at C99 nothing (VERIFY-163). The conditions are those of
 * CANON_UNREACHABLE_HINT and static_require, and no others.
 */
#if !defined(CANON_NO_GNU_EXTENSIONS) && defined(__GNUC__)
    #define CANON_CONTRACT_NORETURN_ __attribute__((noreturn))
#elif !defined(CANON_NO_GNU_EXTENSIONS) && defined(_MSC_VER)
    #define CANON_CONTRACT_NORETURN_ __declspec(noreturn)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
    #define CANON_CONTRACT_NORETURN_ _Noreturn
#else
    #define CANON_CONTRACT_NORETURN_
#endif

#ifndef __FRAMAC__
/**
 * @brief A contract's violation: the handler, then abort() if it returns
 *
 * Every contract macro calls the handler through this function. A handler
 * must not return; one that does is stopped here by abort(), rather than
 * left to run on into the code its contract guards. Declared not to
 * return, so that the compilers, and their analyzers, end each failed
 * contract's path at the call (VERIFY-163).
 *
 * A freestanding build (CANON_FREESTANDING) has no abort(). There the
 * handler is called if the program has installed one, and then
 * __builtin_trap() stops it: GCC and Clang compile it to the target's trap
 * instruction (x86's ud2), or, on a target that has none, to a call of
 * abort(), which the program must then provide. Under
 * CANON_NO_GNU_EXTENSIONS, and for other compilers, an endless loop stops
 * it instead (VERIFY-177).
 *
 * Under Frama-C (__FRAMAC__) the macros call the handler directly, as
 * before this function: the proofs build without the checks
 * (CANON_NO_REQUIRE), and Eva reads the handler's value and the default
 * handler's `ensures \false`.
 *
 * @note Never returns
 */
static inline CANON_CONTRACT_NORETURN_ void contract_fail_(
    const char* file,
    int         line,
    const char* func,
    const char* expr,
    const char* msg
) {
#ifdef CANON_FREESTANDING
    if (canon_contract_handler != NULL) {
        canon_contract_handler(file, line, func, expr, msg);
    }
#if !defined(CANON_NO_GNU_EXTENSIONS) && defined(__GNUC__)
    __builtin_trap();
#else
    /* C++ lets a compiler take a loop without a side effect to end, and Clang
     * then runs on into the code that follows. A volatile access is a side
     * effect, in C and in C++ (VERIFY-385). */
    volatile unsigned int stopped_ = 0u;
    for (;;) { stopped_ = stopped_ + 1u; }
#endif
#else
    canon_contract_handler(file, line, func, expr, msg);
    abort();
#endif
}
#endif

/**
 * @brief Internal macro: invoke the current contract handler
 *
 * Calls the handler in canon_contract_handler — the same variable in all
 * translation units through standard extern linkage — through
 * contract_fail_(), which stops the program if the handler returns; under
 * Frama-C, the handler directly, as before VERIFY-163.
 */
#ifdef __FRAMAC__
    #define CANON_INVOKE_HANDLER_(expr_str, msg) \
        canon_contract_handler(__FILE__, __LINE__, __func__, expr_str, msg)
#else
    #define CANON_INVOKE_HANDLER_(expr_str, msg) \
        contract_fail_(__FILE__, __LINE__, __func__, expr_str, msg)
#endif

/* ============================================================================
 * Core Contract Macros
 * ========================================================================= */

/**
 * @brief Always-on precondition check (disabled only with CANON_NO_REQUIRE)
 *
 * Use for critical invariants that must hold in production builds.
 * Never disabled by NDEBUG.
 *
 * Can be disabled by defining CANON_NO_REQUIRE — only appropriate when
 * formal verification (Frama-C, SPARK) has proved all call sites safe
 * and the panic handler overhead is unacceptable (bare metal, ISR context).
 *
 * @warning Disabling via CANON_NO_REQUIRE removes Canon-C's primary defense
 *          against null pointer dereference and invariant violations.
 *          Only use when formal proof covers every call site.
 *
 * @param cond Condition that must be true
 *
 * Example:
 * ```c
 * void* arena_alloc(Arena* arena, usize size) {
 *     require(arena != NULL);
 *     require(size > 0);
 *     // ... allocation logic
 * }
 * ```
 *
 * @sa ensure(), require_msg()
 */
#ifdef CANON_NO_REQUIRE
    #define require(cond) ((void)0)
#else
    #define require(cond) \
        do { \
            if (!(cond)) { \
                CANON_INVOKE_HANDLER_(#cond, NULL); \
            } \
        } while (0)
#endif

/**
 * @brief Always-on precondition check with custom message
 *
 * Like require(), but includes a custom error message.
 * Disabled by CANON_NO_REQUIRE — see require() for full warning.
 *
 * @param cond Condition that must be true
 * @param msg  Custom error message (string literal)
 *
 * Example:
 * ```c
 * require_msg(index < vec->len, "index out of bounds");
 * ```
 *
 * @sa require()
 */
#ifdef CANON_NO_REQUIRE
    #define require_msg(cond, msg) ((void)0)
#else
    #define require_msg(cond, msg) \
        do { \
            if (!(cond)) { \
                CANON_INVOKE_HANDLER_(#cond, msg); \
            } \
        } while (0)
#endif

/**
 * @brief Debug-only contract check — always-on with CANON_STRICT
 *
 * Default behavior:
 * - Debug builds (NDEBUG not defined): ON, as require(), so
 *   CANON_NO_REQUIRE turns it off
 * - Release builds (NDEBUG defined):   OFF
 *
 * With CANON_STRICT defined:
 * - Always ON, regardless of NDEBUG and of CANON_NO_REQUIRE
 * - Use for certified builds (DO-178C, ISO 26262) where debug
 *   assertions must survive into production
 *
 * @param cond Condition that should be true
 *
 * Example:
 * ```c
 * void pool_release(Pool* pool, void* ptr) {
 *     ensure(pool != NULL);
 *     ensure(ptr != NULL);
 *     ensure(pool->used > 0);  // internal invariant
 * }
 * ```
 *
 * @sa require(), ensure_msg()
 */
#ifdef CANON_STRICT
    #define ensure(cond) \
        do { \
            if (!(cond)) { \
                CANON_INVOKE_HANDLER_(#cond, NULL); \
            } \
        } while (0)
#elif defined(NDEBUG)
    #define ensure(cond) ((void)0)
#else
    #define ensure(cond) require(cond)
#endif

/**
 * @brief Debug-only contract check with custom message — always-on with CANON_STRICT
 *
 * Like ensure(), but includes a custom error message.
 *
 * With CANON_STRICT: always-on regardless of NDEBUG.
 * Without CANON_STRICT: compiled out when NDEBUG is defined; otherwise
 * require_msg(), so compiled out by CANON_NO_REQUIRE too.
 *
 * @param cond Condition that should be true
 * @param msg  Custom error message (string literal)
 *
 * @sa ensure(), require_msg()
 */
#ifdef CANON_STRICT
    #define ensure_msg(cond, msg) \
        do { \
            if (!(cond)) { \
                CANON_INVOKE_HANDLER_(#cond, msg); \
            } \
        } while (0)
#elif defined(NDEBUG)
    #define ensure_msg(cond, msg) ((void)0)
#else
    #define ensure_msg(cond, msg) require_msg(cond, msg)
#endif

/**
 * @brief Mark code path as unreachable
 *
 * Use in code that should never execute (e.g., switch default cases for
 * exhaustive enums). In debug builds, triggers panic. In release builds,
 * provides an optimization hint to the compiler (see CANON_UNREACHABLE_HINT).
 *
 * With CANON_STRICT: always triggers panic (never silently optimized away).
 *
 * canon_unreachable() has these semantics in every standard. The short
 * name unreachable() is the same macro in C before C23. C23's <stddef.h>
 * defines unreachable() as a hint only, whose reaching is undefined, and a
 * program may not redefine it (C 7.1.3); C++23's std::unreachable() is that
 * hint, and a macro would break it. There, code that wants the panic writes
 * canon_unreachable(). CANON_UNREACHABLE_IS_CANON is defined when
 * unreachable() is Canon-C's (VERIFY-044; in no C++, VERIFY-335).
 *
 * @note Never returns
 *
 * Example:
 * ```c
 * switch (state) {
 *     case STATE_INIT:    return init_handler();
 *     case STATE_RUNNING: return run_handler();
 *     case STATE_STOPPED: return stop_handler();
 *     default: canon_unreachable();
 * }
 * ```
 *
 * @sa unreachable_msg()
 */
#if defined(CANON_STRICT)
    #define canon_unreachable() \
        do { \
            CANON_INVOKE_HANDLER_("unreachable code path", NULL); \
            CANON_UNREACHABLE_HINT(); \
        } while (0)
#elif defined(NDEBUG)
    #define canon_unreachable() CANON_UNREACHABLE_HINT()
#else
    #define canon_unreachable() \
        do { \
            CANON_INVOKE_HANDLER_("unreachable code path", NULL); \
            CANON_UNREACHABLE_HINT(); \
        } while (0)
#endif

#if !defined(unreachable) && !defined(__cplusplus)
    #define unreachable() canon_unreachable()
    #define CANON_UNREACHABLE_IS_CANON 1
#endif

/**
 * @brief Mark code path as unreachable with custom message
 *
 * Like canon_unreachable(), but includes a custom error message.
 * With CANON_STRICT: always panics.
 *
 * @param msg Custom error message explaining why code is unreachable
 *
 * @sa canon_unreachable()
 */
#if defined(CANON_STRICT)
    #define unreachable_msg(msg) \
        do { \
            CANON_INVOKE_HANDLER_("unreachable code path", msg); \
            CANON_UNREACHABLE_HINT(); \
        } while (0)
#elif defined(NDEBUG)
    #define unreachable_msg(msg) CANON_UNREACHABLE_HINT()
#else
    #define unreachable_msg(msg) \
        do { \
            CANON_INVOKE_HANDLER_("unreachable code path", msg); \
            CANON_UNREACHABLE_HINT(); \
        } while (0)
#endif

/**
 * @brief Unconditional panic with message
 *
 * Immediately triggers the contract violation handler with a custom message.
 * Use for fatal errors that cannot be recovered from.
 * Never disabled by any flag — panic is always unconditional.
 *
 * @param msg Error message (string literal)
 *
 * @note Never returns
 *
 * Example:
 * ```c
 * if (config_parse_failed) {
 *     panic("failed to parse configuration file");
 * }
 * ```
 */
#define panic(msg) \
    do { \
        CANON_INVOKE_HANDLER_("panic", msg); \
    } while (0)

/* ============================================================================
 * Compile-Time Assertions
 * ========================================================================= */

/**
 * @brief Compile-time assertion (fails at compile time if condition is false)
 *
 * Use for checking compile-time constants like struct sizes, alignments,
 * or configuration values. Never disabled by any flag.
 *
 * Expands to _Static_assert in C11 and later, to static_assert in C++, and
 * in C99 to a struct whose bit-field has a negative width, a compile error,
 * where cond is false. Each refuses a cond that is not a constant expression
 * too; C99's was an array typedef until VERIFY-385, which inside a function took
 * such a cond for a variable length and passed.
 *
 * @param cond Compile-time constant expression
 * @param msg  Identifier-safe message (no spaces — appears in compiler error)
 *
 * Example:
 * ```c
 * static_require(sizeof(Header) == 64, header_must_be_64_bytes);
 * static_require(BUFFER_SIZE >= 1024, buffer_too_small);
 * ```
 */
#if defined(__cplusplus)
    #define static_require(cond, msg) static_assert(cond, #msg)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
    #define static_require(cond, msg) _Static_assert(cond, #msg)
#else /* C99: a bit-field's width must be a constant, and not negative */
    #define static_require(cond, msg) \
        struct static_assert_##msg { unsigned int holds_ : (cond) ? 1 : -1; }
#endif

/* ============================================================================
 * Build configuration sanity checks
 * ========================================================================= */

/*
 * Warn if CANON_NO_REQUIRE is combined with CANON_STRICT.
 * CANON_STRICT promotes ensure() to always-on, but CANON_NO_REQUIRE
 * silences require() entirely, leaving preconditions unprotected.
 * The combination is legal (require OFF, ensure ON) but almost certainly
 * a misconfiguration — warn unless GNU extensions are suppressed.
 */
#if defined(CANON_NO_REQUIRE) && defined(CANON_STRICT) && !defined(CANON_NO_GNU_EXTENSIONS)
    #ifdef __GNUC__
        #pragma message \
            "WARNING: CANON_NO_REQUIRE + CANON_STRICT: require() is disabled " \
            "but ensure() is always-on. Preconditions are unprotected. " \
            "Only use this combination if formal proof covers all require() sites."
    #endif
#endif

/* ============================================================================
 * Steps of a proof
 * ========================================================================= */

/*
 * An assertion in a function's body that only leads WP to what the contract
 * says. A program that Eva analyses, or that E-ACSL runs, is not asked for it:
 * they do not decide most of them. Read by WP where CANON_WP_STEPS is defined,
 * as the drivers of util/'s headers do (vmacros/vdrivers/, VERIFY-390).
 */
#if defined(__FRAMAC__)
    #if defined(CANON_WP_STEPS)
        #define CANON_WP_STEP_(...) (__VA_ARGS__)
    #else
        #define CANON_WP_STEP_(...) (0 == 0)
    #endif
#endif

/* ============================================================================
 * Usage Examples (documentation only)
 * ========================================================================= */

/*
// ─────────────────────────────────────────────────────────────────────────────
// Example 1: Project setup — define CANON_CONTRACT_IMPL in exactly one TU
// ─────────────────────────────────────────────────────────────────────────────

// main.c — the one TU that owns the handler definition
#define CANON_CONTRACT_IMPL
#include "core/primitives/contract.h"

// arena.c, pool.c, etc. — all other TUs just include normally
#include "core/primitives/contract.h"

// ─────────────────────────────────────────────────────────────────────────────
// Example 2: Arena allocator with contracts
// ─────────────────────────────────────────────────────────────────────────────
void* arena_alloc(Arena* arena, usize size) {
    require(arena != NULL);
    require(size > 0);

    usize new_offset;
    if (!checked_add(arena->offset, size, &new_offset)) {
        panic("arena allocation overflow");
    }

    require_msg(new_offset <= arena->capacity, "arena out of memory");

    void* ptr = arena->base + arena->offset;
    arena->offset = new_offset;

    ensure(is_aligned(ptr, 8));  // debug-only, always-on with CANON_STRICT
    return ptr;
}

// ─────────────────────────────────────────────────────────────────────────────
// Example 3: Pool with exhaustive enum check
// ─────────────────────────────────────────────────────────────────────────────
typedef enum { BLOCK_FREE, BLOCK_USED } BlockState;

void pool_process(Pool* pool, usize index) {
    BlockState state = pool->states[index];

    switch (state) {
        case BLOCK_FREE: handle_free_block(pool, index); break;
        case BLOCK_USED: handle_used_block(pool, index); break;
        default: unreachable_msg("invalid block state");
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Example 4: Compile-time checks
// ─────────────────────────────────────────────────────────────────────────────
static_require(sizeof(Header) == 64, header_size_mismatch);
static_require(MAX_POOL_SIZE <= USIZE_MAX / sizeof(Block), pool_size_overflow);

// ─────────────────────────────────────────────────────────────────────────────
// Example 5: Custom panic handler — embedded systems
// ─────────────────────────────────────────────────────────────────────────────
void embedded_panic_handler(const char* file, int line, const char* func,
                            const char* expr, const char* msg) {
    uart_printf("PANIC: %s at %s:%d\n", expr, file, line);
    signal_fatal_error();
    while (1) { __WFI(); }
}

void embedded_init(void) {
    contract_set_handler(embedded_panic_handler);
}

// ─────────────────────────────────────────────────────────────────────────────
// Example 6: Build configurations
// ─────────────────────────────────────────────────────────────────────────────

// Development build (default):
//   require ON, ensure debug-only
//   gcc -o myapp main.c

// Release build:
//   require ON, ensure OFF
//   gcc -DNDEBUG -o myapp main.c

// Certified build (DO-178C / ISO 26262):
//   require ON, ensure always-on
//   gcc -DCANON_STRICT -o myapp main.c

// Formally verified build (Frama-C proved all sites):
//   require OFF, ensure OFF
//   gcc -DCANON_NO_REQUIRE -DNDEBUG -o myapp main.c

// Strictly conforming C99 (no compiler extensions):
//   gcc -DCANON_NO_GNU_EXTENSIONS -o myapp main.c

// Freestanding (no C library; install a handler, as in Example 5):
//   gcc -ffreestanding -DCANON_FREESTANDING -c module.c

// ─────────────────────────────────────────────────────────────────────────────
// Example 7: Restore default handler
// ─────────────────────────────────────────────────────────────────────────────
contract_set_handler(NULL);  // NULL restores contract_default_handler
                             // (freestanding: there is none, so none)
*/

#endif /* CANON_CORE_PRIMITIVES_CONTRACT_H */
