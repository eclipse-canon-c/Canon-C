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

#ifndef CANON_UTIL_STOPWATCH_H
#define CANON_UTIL_STOPWATCH_H

/* clock_gettime and CLOCK_MONOTONIC are POSIX's. Under a strict -std=c99 glibc
 * hides them unless a feature-test macro asks for them before the first system
 * header: where the mode is strict and nothing has asked, this header asks, so
 * that it works when it is included first. Elsewhere it does not. The macro is
 * a limit too: it hid strdup, usleep and M_PI from the rest of a file compiled
 * with -std=gnu99 (VERIFY-385). */
#if !defined(_WIN32) && defined(_POSIX_C_SOURCE)
    #if _POSIX_C_SOURCE < 199309L
        /* cppcheck-suppress misra-c2012-21.1 ; MISRA-DEV-011 */
        #undef  _POSIX_C_SOURCE /* NOLINT(cert-dcl37-c): MISRA-DEV-011 */
        /* cppcheck-suppress misra-c2012-21.1 ; MISRA-DEV-011 */
        #define _POSIX_C_SOURCE 199309L /* NOLINT(cert-dcl37-c): MISRA-DEV-011 */
    #endif
#elif !defined(_WIN32) && defined(__STRICT_ANSI__) && !defined(__APPLE__) && \
      !defined(_GNU_SOURCE) && !defined(_DEFAULT_SOURCE) && !defined(_XOPEN_SOURCE)
    /* cppcheck-suppress misra-c2012-21.1 ; MISRA-DEV-011 */
    #define _POSIX_C_SOURCE 199309L /* NOLINT(cert-dcl37-c): MISRA-DEV-011 */
#endif

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/ownership.h"

#ifdef _WIN32
    #include <windows.h>
#else
    #include <time.h>
    #if !defined(CLOCK_MONOTONIC) && !defined(__cppcheck__)
        #error "util/stopwatch.h needs clock_gettime(): include it first, or compile with -D_POSIX_C_SOURCE=200809L"
    #endif
#endif

/**
 * @file util/stopwatch.h
 * @brief Lightweight, high-resolution monotonic stopwatch
 *
 * Measures time intervals using monotonic clocks — unaffected by system time
 * changes, NTP adjustments, DST, or leap seconds. Provides nanosecond
 * precision where the platform supports it.
 *
 * Portability:
 * ────────────────────────────────────────────────────────────────────────────
 * - Windows:       QueryPerformanceCounter (Win2000+)
 * - POSIX/Linux/macOS: clock_gettime(CLOCK_MONOTONIC)
 * - Monotonic:     never goes backward, unaffected by wall-clock changes
 * - Resolution:    typically 1-100 ns (platform-dependent)
 * - Precision:     nanoseconds reported, actual resolution varies by platform
 *
 * Runtime dependency:
 * ────────────────────────────────────────────────────────────────────────────
 * - Windows:  <windows.h> — QueryPerformanceCounter, QueryPerformanceFrequency
 * - POSIX:    <time.h>    — clock_gettime, CLOCK_MONOTONIC, struct timespec
 * The correct header is selected automatically via _WIN32 preprocessor guard.
 * Under a strict -std=c99, include this header first, or compile with
 * -D_POSIX_C_SOURCE=200809L; with -std=gnu99 it may stand anywhere.
 *
 * Thread-safety:
 * ────────────────────────────────────────────────────────────────────────────
 * - Each Stopwatch instance is fully independent
 * - Safe to use different instances from multiple threads simultaneously
 * - NOT safe to share one instance across threads without external locking
 *
 * Performance:
 * ────────────────────────────────────────────────────────────────────────────
 * - O(1) per operation
 * - Single syscall or hardware counter read per query
 * - Overhead: ~20-100 ns typical (platform-dependent)
 * - No allocations, no global state
 *
 * Core ideas:
 * ────────────────────────────────────────────────────────────────────────────
 * - Monotonic time — safe for intervals, timeouts, and benchmarking
 * - Simple API — start + measure, no pause/resume complexity
 * - Explicit control — caller decides when to start or restart
 * - Contracts — NULL pointer is a programming error (require_msg)
 * - Overflow-safe — u64 nanoseconds wraps after ~584 years
 *
 * Contracts:
 * ────────────────────────────────────────────────────────────────────────────
 * - sw (Stopwatch pointer) must not be NULL — violated → contract abort
 * - An unstarted stopwatch (start == 0) returns 0 from all query functions
 *
 * Monotonic vs wall-clock:
 * ────────────────────────────────────────────────────────────────────────────
 * - Use this (monotonic) for: intervals, performance, timeouts, frame timing
 * - Use wall-clock (time(), gettimeofday()) for: timestamps, logging, scheduling
 *
 * Typical use cases:
 * ────────────────────────────────────────────────────────────────────────────
 * - Benchmarking / profiling
 * - Frame timing in games
 * - Timeout implementation
 * - Latency measurement
 * - Rate limiting
 * - Progress reporting
 *
 * NOT suitable for:
 * ────────────────────────────────────────────────────────────────────────────
 * - Displaying current date/time (use wall-clock)
 * - Scheduling at specific wall-clock times
 * - Sub-100 ns intervals (platform resolution limits apply)
 * - Cross-system time synchronization
 */

/**
 * @brief Monotonic stopwatch instance (8 bytes)
 *
 * Initialize by calling stopwatch_start(). An unstarted stopwatch
 * (start == 0) returns 0 from all query functions.
 */
typedef struct {
    u64 start;  ///< Monotonic nanoseconds at last start (0 = not started)
} Stopwatch;

/* ────────────────────────────────────────────────────────────────────────────
   Internal: read current monotonic time in nanoseconds
   ──────────────────────────────────────────────────────────────────────────── */

/*@ // a whole number of times f, and b over: what the division gives, and what it leaves for b
    predicate stopwatch_over(integer a, integer b, integer f) = (a * f + b) / f == a + b / f;
 */

/**
 * @brief Converts a counter's ticks to nanoseconds
 *
 * The whole seconds and the rest of the ticks are converted apart:
 * ticks * 10^9 in one product passes 64 bits after 2^64 / 10^9 ticks, half
 * an hour at Windows' 10 MHz (VERIFY-328). The result is that product
 * divided by freq, rounded down, as long as it fits a u64 (~584 years).
 *
 * @param ticks The counter's value
 * @param freq  Its ticks a second, 1 to 18 * 10^9
 * @return Nanoseconds
 *
 * @remark Internal — for stopwatch_now_ns_(), on Windows.
 */
/*@
    requires 1 <= freq <= 18000000000;
    assigns  \nothing;
    ensures  ticks * 1000000000 / freq <= 0xFFFFFFFFFFFFFFFF ==> \result == ticks * 1000000000 / freq;
 */
static inline u64 stopwatch_ticks_to_ns_(u64 ticks, u64 freq) {
    const u64 seconds = ticks / freq;
    const u64 rest    = ticks % freq;
    /*@ assert parts: CANON_WP_STEP_(ticks == seconds * freq + rest && 0 <= rest < freq); */
    /*@ assert scaled: CANON_WP_STEP_(ticks * 1000000000 == (seconds * 1000000000) * freq + rest * 1000000000); */
    /*@ assert whole: CANON_WP_STEP_(stopwatch_over(seconds * 1000000000, rest * 1000000000, freq)); */
    /*@ assert fits: CANON_WP_STEP_(rest * 1000000000 < 0xFFFFFFFFFFFFFFFF); */
    return (seconds * 1000000000ULL) + ((rest * 1000000000ULL) / freq);
}

/**
 * @brief Returns current monotonic time in nanoseconds
 *
 * Abstracts platform differences between QueryPerformanceCounter (Windows)
 * and clock_gettime(CLOCK_MONOTONIC) (POSIX).
 *
 * @return Monotonic nanosecond timestamp
 *
 * @remark Internal — use stopwatch_start() and stopwatch_elapsed_ns() instead.
 */
/*@ assigns __fc_time; */
static inline u64 stopwatch_now_ns_(void) {
#ifdef _WIN32
    LARGE_INTEGER freq;
    LARGE_INTEGER counter;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    return stopwatch_ticks_to_ns_((u64)counter.QuadPart, (u64)freq.QuadPart);
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ((u64)ts.tv_sec * 1000000000ULL) + (u64)ts.tv_nsec;
#endif
}

/* ────────────────────────────────────────────────────────────────────────────
   Control
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Starts or restarts the stopwatch
 *
 * Records the current monotonic time as the reference point.
 * Calling again on a running stopwatch resets the measurement.
 *
 * @param sw Valid Stopwatch pointer (must not be NULL — contract)
 */
/*@
    requires \valid(sw);
    assigns  *sw, __fc_time;
 */
static inline void stopwatch_start(borrowed(Stopwatch*) sw) {
    require_msg(sw != NULL, "stopwatch_start: sw is NULL");
    sw->start = stopwatch_now_ns_();
}

/* ────────────────────────────────────────────────────────────────────────────
   Queries
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Returns elapsed time since last start in nanoseconds
 *
 * @param sw Valid Stopwatch pointer (must not be NULL — contract)
 * @return Nanoseconds elapsed since last stopwatch_start() call,
 *         or 0 if stopwatch has not been started (start == 0)
 */
/*@
    requires \valid_read(sw);
    assigns  __fc_time;
    ensures  not_started: sw->start == 0 ==> \result == 0;
 */
static inline u64 stopwatch_elapsed_ns(borrowed(const Stopwatch*) sw) {
    require_msg(sw != NULL, "stopwatch_elapsed_ns: sw is NULL");
    if (sw->start == 0u) { return 0u; }
    return stopwatch_now_ns_() - sw->start;
}

/**
 * @brief Returns elapsed time since last start in microseconds
 *
 * @param sw Valid Stopwatch pointer (must not be NULL — contract)
 * @return Microseconds elapsed (truncated, not rounded)
 */
/*@
    requires \valid_read(sw);
    assigns  __fc_time;
    ensures  not_started: sw->start == 0 ==> \result == 0;
 */
static inline u64 stopwatch_elapsed_us(borrowed(const Stopwatch*) sw) {
    return stopwatch_elapsed_ns(sw) / 1000ULL;
}

/**
 * @brief Returns elapsed time since last start in milliseconds
 *
 * @param sw Valid Stopwatch pointer (must not be NULL — contract)
 * @return Milliseconds elapsed (truncated, not rounded)
 */
/*@
    requires \valid_read(sw);
    assigns  __fc_time;
    ensures  not_started: sw->start == 0 ==> \result == 0;
 */
static inline u64 stopwatch_elapsed_ms(borrowed(const Stopwatch*) sw) {
    return stopwatch_elapsed_ns(sw) / 1000000ULL;
}

/**
 * @brief Returns elapsed time since last start as fractional seconds
 *
 * @param sw Valid Stopwatch pointer (must not be NULL — contract)
 * @return Seconds elapsed with sub-second precision
 */
/*@
    requires \valid_read(sw);
    assigns  __fc_time;
    ensures  not_started: sw->start == 0 ==> \result == 0;
 */
static inline f64 stopwatch_elapsed_sec(borrowed(const Stopwatch*) sw) {
    return (f64)stopwatch_elapsed_ns(sw) / 1e9;
}

#endif /* CANON_UTIL_STOPWATCH_H */
