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
 * @file contract_test.c
 * @brief Unit tests for contract.h
 *
 * Strategy
 * ───────────────────────────────────────────────────────────────────────────
 * contract.h macros call canon_contract_handler on violation and that
 * handler must not return. Testing violation behaviour therefore requires
 * intercepting the handler before it calls abort(). We do this by:
 *
 *   1. Installing a capture handler via contract_set_handler() that records
 *      the violation arguments and then longjmp()s back to the test site
 *      instead of calling abort().
 *   2. Using setjmp() around each "should fire" call to catch the jump.
 *   3. Restoring the capture handler after each test group so subsequent
 *      passing tests still use a safe handler.
 *   4. Where abort() is what is asked for, giving contract.h one of the
 *      test's own, which comes back in the same way.
 *
 * This requires CANON_CONTRACT_IMPL in exactly one TU — this file is that TU.
 *
 * Coverage
 * ───────────────────────────────────────────────────────────────────────────
 *   require()        — fires on false, silent on true
 *   require_msg()    — fires on false with correct message, silent on true
 *   ensure()         — fires on false in debug, silent in release (NDEBUG)
 *   ensure_msg()     — fires on false with correct message
 *   canon_unreachable() — always fires in debug builds
 *   unreachable_msg()— fires with correct message
 *   panic()          — always fires, correct message
 *   contract_set_handler() — custom handler is called; NULL restores default
 *   the default handler    — ends in abort(), and so does a handler that returns;
 *                      and it prints where, what and why
 *   static_require() — compile-time; tested via static_require(1 == 1, ...)
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   setjmp/longjmp are C89/C99 standard. No 0b literals. Variables declared
 *   before use. CANON_MAYBE_UNUSED suppresses -Wunused-function for the
 *   static helper functions below.
 */

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* contract.h's stderr, and the tests' own: the C library's, or the stream that a
 * test puts in its place, to see what the default handler prints. */
static FILE* g_err = NULL;
static FILE* err_stream(void) { return (g_err != NULL) ? g_err : stderr; }
#undef stderr
#define stderr err_stream()

/* contract.h's abort(): back to the test, if one waits for it, and the C
 * library's if none does. Not by a function that signal() sets for SIGABRT: one
 * that is left by longjmp leaves the signal blocked, and musl's next abort()
 * then ends the program (VERIFY-411). */
static jmp_buf _abort_back;
static int     _abort_awaited = 0;
static int     _aborted       = 0;
static void _abort_here(void)
{
    if (_abort_awaited != 0) {
        _aborted++;
        longjmp(_abort_back, 1);
    }
}
#define abort() do { _abort_here(); (abort)(); } while (0)

/* Must be defined in exactly one TU before including contract.h */
#define CANON_CONTRACT_IMPL
#include "contract.h"
#undef abort

/* =========================================================================
 * Portability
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

/* What this build asks: the rows of contract.h's enforcement matrix. Where a
 * check is compiled out, a condition that does not hold fires nothing. */
#ifdef CANON_NO_REQUIRE
    #define REQUIRE_ON 0
#else
    #define REQUIRE_ON 1
#endif
#if defined(CANON_STRICT)
    #define ENSURE_ON 1
#elif defined(NDEBUG)
    #define ENSURE_ON 0
#else
    #define ENSURE_ON REQUIRE_ON
#endif

/* A check fired where this build has it, and then with this to say. */
#define EXPECT_FIRED(on)      EXPECT(_cap_fired == (on))
#define EXPECT_SAID(on, expr) EXPECT(!(on) || (expr))

/* =========================================================================
 * Capture handler
 *
 * Installed via contract_set_handler() before any "should fire" test.
 * Records the violation arguments, which are string literals, then
 * longjmp()s back to the setjmp() site in the test. Never calls abort().
 * ====================================================================== */

static jmp_buf          _cap_jmp;
static int              _cap_fired  = 0;
static int              _cap_line   = 0;
static const char*      _cap_file   = "";
static const char*      _cap_func   = "";
static const char*      _cap_expr   = "";
static const char*      _cap_msg    = "";    /* empty string when msg == NULL */

static CANON_MAYBE_UNUSED void _capture_handler(
    const char* file, int line, const char* func,
    const char* expr, const char* msg)
{
    _cap_fired = 1;
    _cap_line  = line;
    _cap_file  = file ? file : "";
    _cap_func  = func ? func : "";
    _cap_expr  = expr ? expr : "";
    _cap_msg   = msg ? msg : "";
    longjmp(_cap_jmp, 1);
}

/* Reset capture state before each "should fire" block */
static void _cap_reset(void) {
    _cap_fired = 0;
    _cap_line  = 0;
    _cap_file  = "";
    _cap_func  = "";
    _cap_expr  = "";
    _cap_msg   = "";
}

/*
 * FIRES(stmt) — execute stmt expecting a violation.
 * Sets _cap_fired=1 if the handler was called, 0 if not.
 */
#define FIRES(stmt)                     \
    do {                                \
        _cap_reset();                   \
        if (setjmp(_cap_jmp) == 0) {    \
            stmt;                       \
        }                               \
    } while (0)

/*
 * SILENT(stmt) — execute stmt expecting no violation.
 * If the handler fires anyway the longjmp skips the rest of the block,
 * which is benign for our test structure.
 */
#define SILENT(stmt)                    \
    do {                                \
        _cap_reset();                   \
        if (setjmp(_cap_jmp) == 0) {    \
            stmt;                       \
            /* _cap_fired remains 0 */  \
        }                               \
    } while (0)

/* =========================================================================
 * require() tests
 * ====================================================================== */

static void test_require(void) {
    contract_set_handler(_capture_handler);

    /* True condition — must not fire */
    SILENT(require(1 == 1));
    EXPECT(_cap_fired == 0);

    SILENT(require(1 > 0));
    EXPECT(_cap_fired == 0);

    /* False condition — must fire */
    FIRES(require(0));
    EXPECT_FIRED(REQUIRE_ON);

    FIRES(require(1 == 2));
    EXPECT_FIRED(REQUIRE_ON);

    /* expr string is captured (not NULL) */
    FIRES(require(0 == 1));
    EXPECT_FIRED(REQUIRE_ON);
    EXPECT_SAID(REQUIRE_ON, _cap_expr[0] != '\0');

    /* msg is NULL for require() (no message variant) */
    FIRES(require(0));
    EXPECT_FIRED(REQUIRE_ON);
    EXPECT(_cap_msg[0] == '\0');  /* handler received NULL → stored as "" */

    /* file and func are populated */
    FIRES(require(0));
    EXPECT_FIRED(REQUIRE_ON);
    EXPECT_SAID(REQUIRE_ON, _cap_file[0] != '\0');
    EXPECT_SAID(REQUIRE_ON, _cap_func[0] != '\0');
    EXPECT_SAID(REQUIRE_ON, _cap_line > 0);

    contract_set_handler(_capture_handler);  /* ensure still installed */
}

/* =========================================================================
 * require_msg() tests
 * ====================================================================== */

static void test_require_msg(void) {
    contract_set_handler(_capture_handler);

    /* True condition — must not fire */
    SILENT(require_msg(1 == 1, "should not fire"));
    EXPECT(_cap_fired == 0);

    /* False condition — must fire with correct message */
    FIRES(require_msg(0, "sentinel_message"));
    EXPECT_FIRED(REQUIRE_ON);
    EXPECT_SAID(REQUIRE_ON, strcmp(_cap_msg, "sentinel_message") == 0);

    FIRES(require_msg(1 == 2, "another message"));
    EXPECT_FIRED(REQUIRE_ON);
    EXPECT_SAID(REQUIRE_ON, strcmp(_cap_msg, "another message") == 0);

    /* expr string is not empty */
    FIRES(require_msg(0, "check expr"));
    EXPECT_SAID(REQUIRE_ON, _cap_expr[0] != '\0');

    contract_set_handler(_capture_handler);
}

/* =========================================================================
 * ensure() tests
 *
 * ensure() is debug-only. In a Release build (NDEBUG defined without
 * CANON_STRICT) it compiles away completely, and in a debug build it is
 * require(): on, but for CANON_NO_REQUIRE.
 * ====================================================================== */

static void test_ensure(void) {
    contract_set_handler(_capture_handler);

    SILENT(ensure(1 == 1));
    EXPECT(_cap_fired == 0);

    FIRES(ensure(0));
    EXPECT_FIRED(ENSURE_ON);

    FIRES(ensure(1 == 2));
    EXPECT_FIRED(ENSURE_ON);

    contract_set_handler(_capture_handler);
}

/* =========================================================================
 * ensure_msg() tests
 * ====================================================================== */

static void test_ensure_msg(void) {
    contract_set_handler(_capture_handler);

    SILENT(ensure_msg(1 == 1, "no fire"));
    EXPECT(_cap_fired == 0);

    FIRES(ensure_msg(0, "ensure_msg_sentinel"));
    EXPECT_FIRED(ENSURE_ON);
    EXPECT_SAID(ENSURE_ON, strcmp(_cap_msg, "ensure_msg_sentinel") == 0);

    contract_set_handler(_capture_handler);
}

/* =========================================================================
 * unreachable() tests
 *
 * canon_unreachable() fires the handler in debug builds and CANON_STRICT.
 * In Release builds without CANON_STRICT it expands to a compiler hint
 * that does not call the handler. unreachable() is the same macro only
 * where contract.h says so (CANON_UNREACHABLE_IS_CANON); under C23 it is
 * the standard's, whose reaching is undefined, so it is never executed.
 * ====================================================================== */

/* Release without CANON_STRICT: the macros are a pure hint, and reaching
 * one is undefined behaviour, so they are compiled behind a branch never
 * taken and not executed (VERIFY-044, C4). Elsewhere they must fire. */
#if defined(NDEBUG) && !defined(CANON_STRICT)
    #define CANON_TEST_HINT_ONLY_ 1
static volatile int never_taken_ = 0;
#else
static void check_unreachable_fired_(void) {
    EXPECT(_cap_fired == 1);
    /* expr string contains "unreachable" */
    EXPECT(strstr(_cap_expr, "unreachable") != NULL);
    /* msg is NULL (no message variant) */
    EXPECT(_cap_msg[0] == '\0');
}
#endif

static void test_unreachable(void) {
    contract_set_handler(_capture_handler);

#if defined(CANON_TEST_HINT_ONLY_)
    _cap_reset();
    if (never_taken_ != 0) { canon_unreachable(); }
  #if defined(CANON_UNREACHABLE_IS_CANON)
    if (never_taken_ != 0) { unreachable(); }
  #endif
    EXPECT(_cap_fired == 0);
#else
    FIRES(canon_unreachable());
    check_unreachable_fired_();
  #if defined(CANON_UNREACHABLE_IS_CANON)
    contract_set_handler(_capture_handler);
    FIRES(unreachable());
    check_unreachable_fired_();
  #endif
#endif

    contract_set_handler(_capture_handler);
}

static void test_unreachable_msg(void) {
    contract_set_handler(_capture_handler);

#if defined(CANON_TEST_HINT_ONLY_)
    _cap_reset();
    if (never_taken_ != 0) { unreachable_msg("release_unreachable"); }
    EXPECT(_cap_fired == 0);
#else
    FIRES(unreachable_msg("test_unreachable_msg_sentinel"));
    EXPECT(_cap_fired == 1);
    EXPECT(strcmp(_cap_msg, "test_unreachable_msg_sentinel") == 0);
    EXPECT(strstr(_cap_expr, "unreachable") != NULL);
#endif

    contract_set_handler(_capture_handler);
}

/* =========================================================================
 * panic() tests
 *
 * panic() is unconditional — never disabled by any flag.
 * ====================================================================== */

static void test_panic(void) {
    contract_set_handler(_capture_handler);

    FIRES(panic("test_panic_message"));
    EXPECT(_cap_fired == 1);
    EXPECT(strcmp(_cap_msg, "test_panic_message") == 0);

    /* expr is "panic" for panic() calls */
    FIRES(panic("second_panic"));
    EXPECT(_cap_fired == 1);
    EXPECT(strcmp(_cap_expr, "panic") == 0);
    EXPECT(strcmp(_cap_msg, "second_panic") == 0);

    /* file, func, line populated */
    FIRES(panic("location_check"));
    EXPECT(_cap_fired == 1);
    EXPECT(_cap_file[0] != '\0');
    EXPECT(_cap_func[0] != '\0');
    EXPECT(_cap_line > 0);

    contract_set_handler(_capture_handler);
}

/* =========================================================================
 * contract_set_handler() tests
 * ====================================================================== */

static int _custom_called = 0;
static const char* _custom_msg = "";

static CANON_MAYBE_UNUSED void _custom_handler(
    const char* file, int line, const char* func,
    const char* expr, const char* msg)
{
    (void)file; (void)line; (void)func; (void)expr;
    _custom_called = 1;
    _custom_msg = msg ? msg : "";
    longjmp(_cap_jmp, 1);
}

static void test_set_handler(void) {
    /* Install custom handler — panic should call it */
    contract_set_handler(_custom_handler);
    _custom_called = 0;
    _custom_msg = "";

    _cap_reset();
    if (setjmp(_cap_jmp) == 0) {
        panic("custom_handler_test");
    }
    EXPECT(_custom_called == 1);
    EXPECT(strcmp(_custom_msg, "custom_handler_test") == 0);

    /* Passing NULL restores the default handler, which test_ends_in_abort()
     * calls; and one installed after it is called again. */
    contract_set_handler(NULL);
    contract_set_handler(_capture_handler);

    _cap_reset();
    FIRES(panic("after_null_restore"));
    EXPECT(_cap_fired == 1);
    EXPECT(strcmp(_cap_msg, "after_null_restore") == 0);

    /* Install a second custom handler, then switch to capture handler */
    contract_set_handler(_custom_handler);
    _custom_called = 0;
    if (setjmp(_cap_jmp) == 0) {
        require(0);
    }
    EXPECT(_custom_called == REQUIRE_ON);

    contract_set_handler(_capture_handler);
}

/* =========================================================================
 * What ends the program: the default handler, and abort() behind a handler
 * that returns
 *
 * Both by contract.h's abort(), which is _abort_here(), above.
 * ====================================================================== */

static void _returning_handler(
    const char* file, int line, const char* func,
    const char* expr, const char* msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
}

/* ABORTS(stmt): stmt ends in abort(). */
#define ABORTS(stmt)                                            \
    do {                                                        \
        _aborted       = 0;                                     \
        _abort_awaited = 1;                                     \
        if (setjmp(_abort_back) == 0) { stmt; }                 \
        _abort_awaited = 0;                                     \
        EXPECT(_aborted == 1);                                  \
    } while (0)

static void test_ends_in_abort(void) {
    /* The default handler, with a message and with none: it prints both ways */
    contract_set_handler(NULL);
    ABORTS(contract_default_handler("a_file.c", 7, "a_function", "x > 0", "a message"));
    ABORTS(contract_default_handler("a_file.c", 7, "a_function", "x > 0", NULL));
    ABORTS(panic("after the default handler"));

    /* A handler must not return; one that does is stopped */
    contract_set_handler(_returning_handler);
    ABORTS(panic("after a handler that returns"));

    contract_set_handler(_capture_handler);
}

/* Not on a board, whose library may have no tmpfile(). */
#if defined(__unix__) || defined(__APPLE__) || defined(_WIN32)
/* What the default handler prints with this message, or with none; NULL if there
 * is no file to be had. The pointer is static: longjmp() comes back here from the
 * handler. */
static const char* handler_text(const char* const msg) {
    static char  text[2048];
    static FILE* f;
    size_t n;
    f = tmpfile();
    if (f == NULL) { return NULL; }
    g_err = f;
    ABORTS(contract_default_handler("a_file.c", 7, "a_function", "x > 0", msg));
    g_err = NULL;
    rewind(f);
    n = fread(text, 1, sizeof(text) - 1u, f);
    text[n] = '\0';
    (void)fclose(f);
    return text;
}

static void test_default_handler_text(void) {
    const char* said = handler_text("a message");
    if (said == NULL) { return; }
    EXPECT(strstr(said, "CONTRACT VIOLATION\n") != NULL);
    EXPECT(strstr(said, "Location:   a_file.c:7\n") != NULL);
    EXPECT(strstr(said, "Function:   a_function\n") != NULL);
    EXPECT(strstr(said, "Condition:  x > 0\n") != NULL);
    EXPECT(strstr(said, "Message:    a message\n") != NULL);
    said = handler_text(NULL);
    if (said == NULL) { return; }
    EXPECT(strstr(said, "Condition:  x > 0\n") != NULL);
    EXPECT(strstr(said, "Message") == NULL);
}
#endif

/* =========================================================================
 * Diagnostic fields — file, line, func correctness
 *
 * Verifies that the handler receives the correct source location.
 * ====================================================================== */

static void test_diagnostic_fields(void) {
    /*
     * Declared volatile to prevent -Werror=clobbered: local variables
     * that are written before setjmp and read after longjmp must be
     * volatile so the compiler does not cache them in a register that
     * longjmp may restore to a stale value.
     */
    volatile int line_a = 0;
    volatile int line_b = 0;

    contract_set_handler(_capture_handler);

    /* require(0) — verify line number, file, and func are populated */
    _cap_reset();
    if (setjmp(_cap_jmp) == 0) {
        line_a = __LINE__; require(0);  /* same line so __LINE__ matches */
    }
    EXPECT_FIRED(REQUIRE_ON);
    EXPECT_SAID(REQUIRE_ON, _cap_line == line_a);
    EXPECT_SAID(REQUIRE_ON, strstr(_cap_file, "contract_test") != NULL);
    EXPECT_SAID(REQUIRE_ON, _cap_func[0] != '\0');

    /* panic() — verify line number is captured */
    _cap_reset();
    if (setjmp(_cap_jmp) == 0) {
        line_b = __LINE__; panic("line_check");  /* same line */
    }
    EXPECT(_cap_fired == 1);
    EXPECT(_cap_line == line_b);
    EXPECT(_cap_line > 0);

    contract_set_handler(_capture_handler);
}

/* =========================================================================
 * static_require() tests
 *
 * static_require() is a compile-time assertion. If the condition is true
 * it produces no code at all. We can only test passing conditions at
 * runtime — a failing condition would be a compile error, not a test
 * failure, which is the correct and desired behaviour.
 * ====================================================================== */

/* These must compile without error — that is the test */
static_require(1 == 1, one_equals_one);
static_require(sizeof(char) == 1, char_is_one_byte);
static_require(sizeof(int) >= 2, int_at_least_two_bytes);
static_require(sizeof(u64) == 8, u64_is_eight_bytes);
static_require(sizeof(u32) == 4, u32_is_four_bytes);
static_require(sizeof(u16) == 2, u16_is_two_bytes);
static_require(sizeof(u8)  == 1, u8_is_one_byte);

/* Inside a function too, more than one, and with no warning of an unused type
 * (tools/refused_check.py has the conditions that must not pass). */
static int static_require_in_a_function(void) {
    static_require(sizeof(u64) == 8, u64_is_eight_bytes_here_too);
    static_require(CANON_U8_MAX == 255u, u8_max_is_255);
    return 0;
}

static void test_static_require(void) {
    /* If we reached this function, all the static_require() calls above
     * compiled successfully — that is the entire test. */
    EXPECT(static_require_in_a_function() == 0);
}

/* =========================================================================
 * Interaction: require fires even if ensure would not (NDEBUG)
 * ====================================================================== */

static void test_require_fires_in_release(void) {
    contract_set_handler(_capture_handler);

    /* require() fires whatever NDEBUG says: only CANON_NO_REQUIRE takes it out */
    FIRES(require(0));
    EXPECT_FIRED(REQUIRE_ON);

    FIRES(require_msg(0, "require_in_release"));
    EXPECT_FIRED(REQUIRE_ON);
    EXPECT_SAID(REQUIRE_ON, strcmp(_cap_msg, "require_in_release") == 0);

    contract_set_handler(_capture_handler);
}

/* =========================================================================
 * main
 * ====================================================================== */

int main(void) {
    test_require();
    test_require_msg();
    test_ensure();
    test_ensure_msg();
    test_unreachable();
    test_unreachable_msg();
    test_panic();
    test_set_handler();
    test_ends_in_abort();
#if defined(__unix__) || defined(__APPLE__) || defined(_WIN32)
    test_default_handler_text();
#endif
    test_diagnostic_fields();
    test_static_require();
    test_require_fires_in_release();

    printf("\ncontract_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
