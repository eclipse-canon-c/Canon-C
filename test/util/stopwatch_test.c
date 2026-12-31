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
 * @file stopwatch_test.c
 * @brief Unit tests for util/stopwatch.h
 *
 * Coverage
 * ───────────────────────────────────────────────────────────────────────────
 *   stopwatch_start        — start / restart behaviour
 *   stopwatch_elapsed_ns   — nanosecond query, unstarted
 *   stopwatch_elapsed_us   — microsecond query, unit consistency
 *   stopwatch_elapsed_ms   — millisecond query, unit consistency
 *   stopwatch_elapsed_sec  — fractional seconds query, unit consistency
 *   stopwatch_now_ns_ — monotonicity of underlying clock
 *   stopwatch_ticks_to_ns_ — Windows' counter in nanoseconds, on every platform
 *
 * Contract note
 * ───────────────────────────────────────────────────────────────────────────
 *   NULL input to stopwatch_start and stopwatch_elapsed_* is a contract
 *   violation (require_msg → abort): contracts_fire.
 *
 * Timing strategy
 * ───────────────────────────────────────────────────────────────────────────
 *   CI runners have unpredictable scheduling. Tests use generous lower
 *   bounds (e.g. >= 10 ms for a 50 ms sleep) and avoid tight upper bounds.
 *   The goal is to verify correctness of the API — not benchmark precision.
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   A portable sleep helper is provided: sleep_ms() uses Sleep() on
 *   Windows and nanosleep() on POSIX. Loop variables are declared before
 *   the loop body (C99).
 */

#define CANON_CONTRACT_IMPL
#include "util/stopwatch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test/support/fires.h"

/* =========================================================================
 * Portability: unused-function suppression
 * ====================================================================== */

#if defined(__GNUC__) || defined(__clang__)
    #define CANON_MAYBE_UNUSED __attribute__((unused))
#else
    #define CANON_MAYBE_UNUSED
#endif

/* =========================================================================
 * Minimal test framework
 * ====================================================================== */

static int g_pass = 0;
static int g_fail = 0;

#define TEST(name) static CANON_MAYBE_UNUSED void test_##name(void)
#define RUN(name)  do { test_##name(); } while (0)

#define EXPECT(expr)                                                \
    do {                                                            \
        if (expr) {                                                 \
            g_pass++;                                               \
        } else {                                                    \
            g_fail++;                                               \
            fprintf(stderr, "FAIL  %s:%d  %s\n",                   \
                    __FILE__, __LINE__, #expr);                     \
        }                                                           \
    } while (0)

/* =========================================================================
 * Portable sleep helper
 * ====================================================================== */

static void sleep_ms(u32 ms) {
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    struct timespec req;
    req.tv_sec  = (time_t)(ms / 1000u);
    req.tv_nsec = (long)((ms % 1000u) * 1000000uL);
    nanosleep(&req, NULL);
#endif
}

/* =========================================================================
 * Unstarted stopwatch — zero-initialised, never started
 * ====================================================================== */

TEST(unstarted_returns_zero) {
    Stopwatch sw;
    memset(&sw, 0, sizeof(sw));

    EXPECT(sw.start == 0);
    EXPECT(stopwatch_elapsed_ns(&sw)  == 0);
    EXPECT(stopwatch_elapsed_us(&sw)  == 0);
    EXPECT(stopwatch_elapsed_ms(&sw)  == 0);
    EXPECT(stopwatch_elapsed_sec(&sw) == 0.0);
}

/* =========================================================================
 * Basic start + elapsed — time passes after start
 * ====================================================================== */

TEST(elapsed_after_start) {
    Stopwatch sw;
    u64 ns;

    stopwatch_start(&sw);
    EXPECT(sw.start != 0);

    sleep_ms(50);

    ns = stopwatch_elapsed_ns(&sw);

    /* 50 ms sleep — generous lower bound of 10 ms to tolerate CI jitter */
    EXPECT(ns >= 10u * 1000000ULL);
}

/* =========================================================================
 * Unit conversion consistency
 * ====================================================================== */

TEST(unit_conversions) {
    Stopwatch sw;
    u64 ns, us, ms, last;
    f64 sec;

    stopwatch_start(&sw);
    sleep_ms(80);

    ns  = stopwatch_elapsed_ns(&sw);
    us  = stopwatch_elapsed_us(&sw);
    ms  = stopwatch_elapsed_ms(&sw);
    sec = stopwatch_elapsed_sec(&sw);
    last = stopwatch_elapsed_ns(&sw);

    /*
     * Queries are sequential, so each reads a slightly later time.
     * Verify all are non-zero and reflect >= 10 ms (generous lower
     * bound for 80 ms sleep).
     */
    EXPECT(ns  > 0);
    EXPECT(us  > 0);
    EXPECT(ms  > 0);
    EXPECT(sec > 0.0);

    EXPECT(ns  >= 10u * 1000000ULL);
    EXPECT(us  >= 10u * 1000ULL);
    EXPECT(ms  >= 10u);
    EXPECT(sec >= 0.01);

    /* Read in turn: each is no less than the first reading, and no more than
     * the last (VERIFY-403: a second counted as 10^18 of them passed). */
    EXPECT((us  >= (ns / 1000u))       && (us  <= (last / 1000u)));
    EXPECT((ms  >= (ns / 1000000u))    && (ms  <= (last / 1000000u)));
    EXPECT((sec >= ((f64)ns / 1e9))    && (sec <= ((f64)last / 1e9)));
}

/* =========================================================================
 * Restart — calling start again resets the measurement
 * ====================================================================== */

TEST(restart_resets) {
    Stopwatch sw;
    u64 first_elapsed, second_elapsed;

    stopwatch_start(&sw);
    sleep_ms(60);
    first_elapsed = stopwatch_elapsed_ms(&sw);

    /* Restart — elapsed should drop back near zero */
    stopwatch_start(&sw);
    second_elapsed = stopwatch_elapsed_ms(&sw);

    EXPECT(first_elapsed >= 10);        /* original sleep was measured   */
    EXPECT(second_elapsed < first_elapsed); /* restart brought it down   */
    EXPECT(second_elapsed < 50);        /* should be near zero after restart */
}

/* =========================================================================
 * Monotonicity — successive reads never decrease
 * ====================================================================== */

TEST(monotonic_reads) {
    Stopwatch sw;
    u64 prev, curr;
    int i;

    stopwatch_start(&sw);
    prev = stopwatch_elapsed_ns(&sw);

    for (i = 0; i < 100; i++) {
        curr = stopwatch_elapsed_ns(&sw);
        EXPECT(curr >= prev);
        prev = curr;
    }
}

/* =========================================================================
 * Underlying clock monotonicity
 * ====================================================================== */

TEST(now_ns_monotonic) {
    u64 prev, curr;
    int i;

    prev = stopwatch_now_ns_();
    for (i = 0; i < 100; i++) {
        curr = stopwatch_now_ns_();
        EXPECT(curr >= prev);
        prev = curr;
    }
}

/* =========================================================================
 * The system's clock, whole seconds and nanoseconds, before and after
 * (VERIFY-403: the seconds could be left out)
 * ====================================================================== */

#ifndef _WIN32
static u64 clock_ns(void) {
    struct timespec ts;
    EXPECT(clock_gettime(CLOCK_MONOTONIC, &ts) == 0);
    return ((u64)ts.tv_sec * 1000000000u) + (u64)ts.tv_nsec;
}

TEST(now_ns_is_the_clock) {
    const u64 before = clock_ns();
    const u64 now    = stopwatch_now_ns_();
    EXPECT((before <= now) && (now <= clock_ns()));
}
#endif

/* =========================================================================
 * A counter's ticks in nanoseconds (VERIFY-328). At Windows' 10 MHz, the
 * product ticks * 10^9 passes 64 bits after 18446744073 ticks, 31 minutes;
 * an interval across that point came out as 584 years, less what it was.
 * ====================================================================== */

TEST(ticks_to_ns) {
    const u64 mhz10 = 10000000u;
    const u64 last = 18446744073u;      /* 2^64 / 10^9, rounded down */

    EXPECT(stopwatch_ticks_to_ns_(0u, mhz10) == 0u);
    EXPECT(stopwatch_ticks_to_ns_(1u, mhz10) == 100u);
    EXPECT(stopwatch_ticks_to_ns_(last, mhz10) == 1844674407300u);
    EXPECT(stopwatch_ticks_to_ns_(last + 1u, mhz10) == 1844674407400u);

    /* Five seconds from two seconds before that point. */
    EXPECT((stopwatch_ticks_to_ns_(last + (3u * mhz10), mhz10) -
            stopwatch_ticks_to_ns_(last - (2u * mhz10), mhz10)) == 5000000000u);

    /* A hundred years, and a frequency that does not divide 10^9: rounded
       down, 1 / 3579545 s being 279.36 ns. */
    EXPECT(stopwatch_ticks_to_ns_(3155760000u * mhz10, mhz10) == 3155760000000000000u);
    EXPECT(stopwatch_ticks_to_ns_(1u, 3579545u) == 279u);
    EXPECT(stopwatch_ticks_to_ns_(3579545u * (u64)3600u, 3579545u) == 3600000000000u);
}

/* =========================================================================
 * Struct size — Stopwatch should be exactly 8 bytes (one u64)
 * ====================================================================== */

TEST(struct_size) {
    EXPECT(sizeof(Stopwatch) == sizeof(u64));
    EXPECT(sizeof(Stopwatch) == 8u);
}

/* =========================================================================
 * Multiple independent stopwatches
 * ====================================================================== */

TEST(independent_instances) {
    Stopwatch a, b;
    u64 a_elapsed, b_elapsed;

    stopwatch_start(&a);
    sleep_ms(60);

    stopwatch_start(&b);
    sleep_ms(60);

    a_elapsed = stopwatch_elapsed_ms(&a);
    b_elapsed = stopwatch_elapsed_ms(&b);

    /* a was running ~120 ms, b was running ~60 ms */
    EXPECT(a_elapsed >= 40);   /* generous lower bound for ~120 ms */
    EXPECT(b_elapsed >= 10);   /* generous lower bound for  ~60 ms */
    EXPECT(a_elapsed > b_elapsed);  /* a ran longer than b */
}

/* =========================================================================
 * Entry point
 * ====================================================================== */

TEST(contracts_fire) {
    EXPECT_FIRES(stopwatch_start(FIRES_NULL(Stopwatch*)),            "stopwatch_start: sw is NULL");
    EXPECT_FIRES((void)stopwatch_elapsed_ns(FIRES_NULL(Stopwatch*)), "stopwatch_elapsed_ns: sw is NULL");
}

int main(void) {
    RUN(unstarted_returns_zero);
    RUN(elapsed_after_start);
    RUN(unit_conversions);
    RUN(restart_resets);
    RUN(monotonic_reads);
    RUN(now_ns_monotonic);
#ifndef _WIN32
    RUN(now_ns_is_the_clock);
#endif
    RUN(ticks_to_ns);
    RUN(struct_size);
    RUN(independent_instances);
    RUN(contracts_fire);

    printf("\nstopwatch_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
