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

/* EXPECT_FIRES(call, message): the call breaks the contract that has this
 * message, no other, and does not come back. EXPECT_SILENT(call): it breaks
 * none. Each uses the test's own EXPECT. Under CANON_NO_REQUIRE the checks are
 * not compiled, and a call that breaks a contract is undefined there:
 * EXPECT_FIRES then does nothing.
 *
 * The handler leaves by longjmp, for one that returns is stopped by abort()
 * (VERIFY-163). What a call works on is static, or not changed by it: C leaves
 * an automatic object that changes between setjmp and longjmp without a value.
 * FIRES_ZERO is a 0, and FIRES_NULL(T*) a NULL of that type, read at run time,
 * so that no compiler or analyzer sees that a call fails, and warns of what
 * follows it. (VERIFY-385.) */
#ifndef CANON_TEST_SUPPORT_FIRES_H
#define CANON_TEST_SUPPORT_FIRES_H

#include <setjmp.h>
#include <stdbool.h>
#include <string.h>

#include "core/primitives/types.h"
#include "core/primitives/contract.h"

static jmp_buf                fires_back_;
static const char* volatile   fires_said_ = NULL;
static volatile usize         fires_zero_ = 0u;
static void* volatile         fires_null_ = NULL;
#define FIRES_ZERO    fires_zero_
#define FIRES_NULL(T) ((T)fires_null_)

static inline void fires_handler_(const char* file, int line, const char* func,
                                  const char* expr, const char* msg)
{
    (void)file; (void)line; (void)func; (void)expr;
    fires_said_ = msg;
    longjmp(fires_back_, 1);
}

static inline bool fires_same_(const char* want)
{
    const char* const said = fires_said_;
    if ((said == NULL) || (want == NULL)) { return said == want; }
    return strcmp(said, want) == 0;
}

#define FIRES_RUN_(call, want)                       \
    do {                                             \
        fires_said_ = NULL;                          \
        contract_set_handler(fires_handler_);        \
        if (setjmp(fires_back_) == 0) { call; }      \
        contract_set_handler(NULL);                  \
        EXPECT(fires_same_(want));                   \
    } while (0)

#ifdef CANON_NO_REQUIRE
    #define EXPECT_FIRES(call, message) ((void)0)
#else
    #define EXPECT_FIRES(call, message) FIRES_RUN_(call, message)
#endif
#define EXPECT_SILENT(call)             FIRES_RUN_(call, NULL)

#endif /* CANON_TEST_SUPPORT_FIRES_H */
