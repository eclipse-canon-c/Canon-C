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

/* test/core/primitives/lifetime_test.c
 * ============================================================================
 * Sequential tests for the lifetime token generator (VERIFY-021).
 *
 * Division of labour with test/concurrency/lifetime_token_test.c: that file
 * tests the COUNTER under concurrency — whether two threads can draw the same
 * value. This file tests the SEQUENTIAL properties, which are the ones the
 * ACSL contract claims, and it is the runtime witness for them. Neither file
 * subsumes the other and neither reimplements the generator: both call the
 * shipped `canon_lifetime_next_id_` directly, per the one-source-of-truth
 * rule in docs/vmacros.md.
 *
 * ── What the contract claims, and what this file checks ───────────────────
 *
 *   ensures \result != REGION_ID_STATIC
 *       Checked here over 100000 draws. This is the property with teeth:
 *       handing out 0 would mark the owner as static-lifetime, so borrows
 *       over it would stop expiring and the instrument would fail OPEN.
 *
 *   assigns counter_
 *       Not directly observable from outside the function — `counter_` has
 *       internal linkage inside the function body. Its EFFECT is observable
 *       and is checked: two calls return different ids, which is only
 *       possible if the counter advanced.
 *
 * ── What is deliberately NOT tested, and why ──────────────────────────────
 *
 * The REGION_ID_STATIC guard's TRUE leg is NOT driven, and cannot be driven
 * by any test. It fires at one count, 2^32 times the low half of the
 * counter's own address: past 2^32 calls. The proof still needs the guard,
 * its contract being for every count. (Until OWN-004 the count and the
 * owner's address cancelled at the count equal to the address, which a small
 * target could reach.)
 *
 * The correct disposition is therefore an MC/DC JUSTIFICATION ROW, not a
 * test (MCDC-013). Forcing it would mean reimplementing the generator with an
 * injectable counter, i.e. verifying a copy, which the project does not do.
 *
 * ── No id comes twice (OWN-004) ───────────────────────────────────────────
 *
 * An id is a count, and in its upper half the address of the counter it is
 * of. Within one translation unit, this one, that is checked here. For two
 * units, each with a counter of its own, separate_compilation_test checks it.
 * ============================================================================ */

/* The CI matrix builds this file BOTH ways: the ordinary suite leaves
 * CANON_LIFETIME=off, so the test must switch the machinery on itself; the
 * lifetime-debug job configures with CANON_LIFETIME=debug, which adds
 * CANON_LIFETIME_DEBUG project-wide via add_compile_definitions. An
 * unconditional #define collides with the command-line one under -Werror
 * (GCC -Werror, Clang -Wmacro-redefined, MSVC C4005). */
#ifndef CANON_LIFETIME_DEBUG
#  define CANON_LIFETIME_DEBUG
#endif
#include "core/primitives/lifetime.h"

#include <stdio.h>

static int g_failed = 0;

#define EXPECT(cond)                                                \
    do {                                                            \
        if (!(cond)) {                                              \
            fprintf(stderr, "FAIL %s:%d  %s\n",                     \
                    __FILE__, __LINE__, #cond);                     \
            g_failed++;                                             \
        }                                                           \
    } while (0)

/* ── The contracted postcondition ────────────────────────────────────────── */

/* Sustained: the postcondition is a claim about every call, not the first
 * few. 100k calls is cheap and would catch a counter-derived id landing on
 * zero within the range the test can reach. The counter is a u32: an
 * unsigned int of 16 bits (MSP430) never reaches 100000 (VERIFY-097). */
static void test_never_returns_reserved_id_sustained(void)
{
    u32      i;
    int      zero_seen = 0;

    for (i = 0; i < 100000u; i++) {
        if (canon_lifetime_next_id_() == REGION_ID_STATIC) {
            zero_seen = 1;
        }
    }
    EXPECT(zero_seen == 0);
}

/* ── The observable effect of `assigns counter_` ─────────────────────────── */

/* Two calls must yield different ids. The upper half is the same in both, so
 * any difference is the counter's, which makes this the external witness for
 * the assigns clause — and the direct regression test for the historical
 * `assigns \nothing`, which was false precisely because the counter moves. */
static void test_counter_advances(void)
{
    region_id_t first  = canon_lifetime_next_id_();
    region_id_t second = canon_lifetime_next_id_();
    region_id_t third  = canon_lifetime_next_id_();

    EXPECT(first  != second);
    EXPECT(second != third);
    EXPECT(first  != third);
}

/* ── No id comes twice ───────────────────────────────────────────────────── */

/* Each of 64 ids differs from every other, and the first of them from the
 * 10000 drawn after. Until OWN-004 an id was the count XOR its owner's
 * address, and two owners shared one wherever the addresses differed by what
 * the counts did: two Arenas 16 bytes apart did after some 50 draws. */
static void test_no_id_twice(void)
{
    enum { N = 64 };
    region_id_t ids[N];
    unsigned    i, j;
    u32         k;
    int         met = 0;

    for (i = 0; i < (unsigned)N; i++) {
        ids[i] = canon_lifetime_next_id_();
    }
    for (i = 0; i < (unsigned)N; i++) {
        for (j = i + 1u; j < (unsigned)N; j++) {
            EXPECT(ids[i] != ids[j]);
        }
    }
    for (k = 0; k < 10000u; k++) {
        if (canon_lifetime_next_id_() == ids[0]) { met = 1; }
    }
    EXPECT(met == 0);
}

/* ── The ladder actually selected what the build asked for ───────────────── */

/* A tripwire, not a property test. CANON_LIFETIME_ATOMIC_LEVEL_ is defined on
 * every path as of CI #1243-#1245 (MISRA 20.9), so an undefined level here
 * means that fix regressed and the #if selection silently reads it as 0. */
static void test_ladder_level_defined(void)
{
#if !defined(CANON_LIFETIME_ATOMIC_LEVEL_)
    EXPECT(0 && "CANON_LIFETIME_ATOMIC_LEVEL_ undefined - MISRA 20.9 fix regressed");
#else
    EXPECT(CANON_LIFETIME_ATOMIC_LEVEL_ >= 1 && CANON_LIFETIME_ATOMIC_LEVEL_ <= 4);
#endif
#if defined(CANON_LIFETIME_NO_ATOMICS)
    /* The verified configuration. If this ever selects anything but level 4,
     * the frama-c-lifetime job is proving a body other than the one its
     * contract is gated on. */
    EXPECT(CANON_LIFETIME_ATOMIC_LEVEL_ == 4);
    EXPECT(CANON_LIFETIME_ATOMIC_IDS == 0);
#endif
}

int main(void)
{
    test_never_returns_reserved_id_sustained();
    test_counter_advances();
    test_no_id_twice();
    test_ladder_level_defined();

    if (g_failed == 0) {
        printf("OK  lifetime_test  (all assertions passed, level %d)\n",
               CANON_LIFETIME_ATOMIC_LEVEL_);
        return 0;
    }

    fprintf(stderr, "FAILED  lifetime_test  (%d assertion(s) failed)\n", g_failed);
    return 1;
}
