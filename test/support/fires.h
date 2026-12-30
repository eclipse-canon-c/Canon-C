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
 * none. EXPECT_ENSURES is EXPECT_FIRES for an ensure_msg. Each uses the test's
 * own EXPECT. Where the check is not compiled, under CANON_NO_REQUIRE and for
 * an ensure_msg under NDEBUG, a call that breaks a contract is undefined, and
 * WASI has no way back from one: there it is compiled and not run.
 *
 * The handler leaves by longjmp, for one that returns is stopped by abort()
 * (VERIFY-163). What a call works on is static, or not changed by it: C leaves
 * an automatic object that changes between setjmp and longjmp without a value.
 * FIRES_ZERO is a 0, and FIRES_NULL(T*) a NULL of that type, read at run time,
 * so that no compiler or analyzer sees that a call fails, and warns of what
 * follows it. (VERIFY-385.) */
#ifndef CANON_TEST_SUPPORT_FIRES_H
#define CANON_TEST_SUPPORT_FIRES_H

#if !defined(__wasi__)            /* WASI has no longjmp (tools/wasm/README.md) */
    #include <setjmp.h>
    #define FIRES_CAN_JUMP 1
#endif
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "core/primitives/types.h"
#include "core/primitives/contract.h"

static volatile usize         fires_zero_ = 0u;
static void* volatile         fires_null_ = NULL;
#define FIRES_ZERO    fires_zero_
#define FIRES_NULL(T) ((T)fires_null_)

#define FIRES_SKIP_(call)  do { if (FIRES_ZERO != 0u) { call; } } while (0)

#ifdef FIRES_CAN_JUMP
static jmp_buf                fires_back_;
static const char* volatile   fires_said_ = NULL;

static inline void fires_handler_(const char* file, int line, const char* func,
                                  const char* expr, const char* msg)
{
    (void)file; (void)line; (void)func; (void)expr;
    fires_said_ = msg;
    longjmp(fires_back_, 1);
}

static inline void fires_begin_(void)
{
    fires_said_ = NULL;
    fires_zero_ = 0u;    /* as it is: written, so that no analyzer reads it as a constant */
    contract_set_handler(fires_handler_);
}

static inline bool fires_end_(const char* want)
{
    const char* const said = fires_said_;
    const bool        same = ((said == NULL) || (want == NULL)) ? (said == want)
                                                                : (strcmp(said, want) == 0);
    contract_set_handler(NULL);
    if (!same) {
        fprintf(stderr, "wanted: %s\nfired:  %s\n", (want != NULL) ? want : "none",
                (said != NULL) ? said : "none");
    }
    return same;
}

#define FIRES_RUN_(call, want)                       \
    do {                                             \
        bool fires_ok_;                              \
        fires_begin_();                              \
        if (setjmp(fires_back_) == 0) { call; }      \
        fires_ok_ = fires_end_(want);                \
        EXPECT(fires_ok_);                           \
    } while (0)
#define EXPECT_SILENT(call)               FIRES_RUN_(call, NULL)
#else   /* a contract that fires where none should ends the test */
#define FIRES_RUN_(call, want)            FIRES_SKIP_(call)
#define EXPECT_SILENT(call)               do { call; } while (0)
#endif

#ifdef CANON_NO_REQUIRE
    #define EXPECT_FIRES(call, message)   FIRES_SKIP_(call)
#else
    #define EXPECT_FIRES(call, message)   FIRES_RUN_(call, message)
#endif
#if defined(CANON_STRICT) || (!defined(NDEBUG) && !defined(CANON_NO_REQUIRE))
    #define EXPECT_ENSURES(call, message) FIRES_RUN_(call, message)
#else
    #define EXPECT_ENSURES(call, message) FIRES_SKIP_(call)
#endif

#endif /* CANON_TEST_SUPPORT_FIRES_H */
