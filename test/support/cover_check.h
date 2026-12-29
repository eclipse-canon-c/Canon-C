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

/* What a cover TU of vmacros/coverage/ expects (VERIFY-382). It exits with
 * the number of its expectations that failed, and the coverage job stops at
 * one that is not 0. The condition is here, under test/, and not in the
 * TU, whose row in the coverage table counts the conditions of the library's
 * macros that it uses and no other. So its arguments hold no &&, || or ?:. */
#ifndef CANON_TEST_SUPPORT_COVER_CHECK_H
#define CANON_TEST_SUPPORT_COVER_CHECK_H

#include <stdbool.h>
#include <stdio.h>

static int g_unmet = 0;

static inline void expect_at(bool met, const char* file, int line) {
    if (!met) {
        fprintf(stderr, "FAIL %s:%d\n", file, line);
        g_unmet++;
    }
}

#define EXPECT(met) expect_at((met), __FILE__, __LINE__)

/* A printf's answer, or -1 where the TU wants one that fails. */
static bool g_print_fails = false;
static inline int printed(int answer) { return g_print_fails ? -1 : answer; }

#endif /* CANON_TEST_SUPPORT_COVER_CHECK_H */
