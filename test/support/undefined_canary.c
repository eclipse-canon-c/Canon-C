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

/* The sanitized builds' canary (VERIFY-331): undefined behaviour, on
 * purpose, in no test of the library. CMakeLists.txt builds it where
 * ENABLE_SANITIZERS or ENABLE_FUZZING is on, and expects it to fail: the
 * overflow below must end the program. Where UndefinedBehaviorSanitizer
 * only prints what it finds, the program succeeds, and a test of the
 * library with undefined behaviour would too. Given an argument it adds
 * nothing, overflows nothing, and must succeed. */
#include <limits.h>
#include <stdio.h>

int main(int argc, char** argv)
{
    volatile int most = INT_MAX;
    volatile int step = (argc > 1) ? 0 : 1;

    (void)argv;
    printf("%d\n", most + step);
    return 0;
}
