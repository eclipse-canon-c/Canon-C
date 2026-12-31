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
 * @file log_test.c
 * @brief Unit tests for util/log/log.h and util/log/log_macros.h
 *
 * Coverage
 * ───────────────────────────────────────────────────────────────────────────
 *   log_vfmt_to    — NULL stream, NULL fmt, all three levels, formatted output
 *   log_fmt_to     — formatted wrapper, correct prefix + content
 *   log_to         — plain string, NULL msg, NULL stream
 *   a full stream  — ERR_IO_FAILED at each write (Linux, /dev/full)
 *   log_msg        — plain string to default stream
 *   log_fmt        — formatted to default stream
 *   which stream   — an error to stderr, the rest to stdout
 *   macros         — LOG_INFO/WARN/ERROR, _FMT, _CHECKED compile + run
 *   after syslog.h — log.h compiles where LOG_INFO is a macro already
 *   error codes    — ERR_INVALID_ARG for NULL, correct error_message()
 *
 * Strategy
 * ───────────────────────────────────────────────────────────────────────────
 *   Output is captured via tmpfile() — write to it, rewind, read back,
 *   verify content. All tmpfile() calls are NULL-guarded.
 */

#define CANON_CONTRACT_IMPL

#include <stdio.h>

/* log.h's stdout and stderr, and the tests' own: the C library's, or the stream
 * that a test puts in the place of one, to see what goes there. */
static FILE* g_out = NULL;
static FILE* g_err = NULL;
static FILE* out_stream(void) { return (g_out != NULL) ? g_out : stdout; }
static FILE* err_stream(void) { return (g_err != NULL) ? g_err : stderr; }
#undef stdout
#undef stderr
#define stdout out_stream()
#define stderr err_stream()

/* What POSIX's <syslog.h> defines of these names, stood in for so that every
 * platform tests it: log.h compiles after it, and its levels stay its own
 * (API-003). */
#define LOG_INFO 6
#include "util/log/log.h"
#undef LOG_INFO

#include "util/log/log_macros.h"
#include <stdlib.h>
#include <string.h>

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
 * Helper: read tmpfile contents into buffer (NULL-safe)
 * ====================================================================== */

static int read_tmpfile(FILE* f, char* buf, int bufsize) {
    int len;
    if (!f) { buf[0] = '\0'; return 0; }
    rewind(f);
    len = (int)fread(buf, 1, (size_t)(bufsize - 1), f);
    buf[len] = '\0';
    return len;
}

static bool contains(const char* buf, const char* substr) {
    return strstr(buf, substr) != NULL;
}

/* =========================================================================
 * log_vfmt_to / log_fmt_to — NULL args return ERR_INVALID_ARG
 * ====================================================================== */

TEST(null_stream) {
    result_bool_Error r = log_fmt_to(NULL, LOG_LEVEL_INFO, "test");
    EXPECT(result_bool_Error_is_err(r));
    EXPECT(result_bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

/* A message's line that does not reach its stream is ERR_IO_FAILED, wherever
 * it stops. Linux's /dev/full refuses each write, but a stream's buffer takes
 * what it has room for first: so by the text's length it is the text, the
 * newline or the flush that fails, and with no buffer the prefix. */
#if defined(__linux__)
static bool io_failed(result_bool_Error r)
{
    return result_bool_Error_is_err(r) && result_bool_Error_unwrap_err(r) == ERR_IO_FAILED;
}

TEST(stream_full) {
    static char room[128];
    for (int width = -1; width <= 160; width++) {
        FILE* f = fopen("/dev/full", "r+");
        if (!f) { break; }
        if (setvbuf(f, (width < 0) ? NULL : room, (width < 0) ? _IONBF : _IOFBF,
                    (width < 0) ? 0u : sizeof room) == 0) {
            EXPECT(io_failed(log_fmt_to(f, LOG_LEVEL_INFO, "%*s", (width < 0) ? 1 : width, "")));
        }
        (void)fclose(f);
    }
}
#endif

TEST(plain_null_stream) {
    result_bool_Error r = log_to(NULL, LOG_LEVEL_INFO, "test");
    EXPECT(result_bool_Error_is_err(r));
    EXPECT(result_bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

TEST(null_fmt) {
    FILE* f = tmpfile();
    if (!f) { EXPECT(false); return; }
    result_bool_Error r = log_fmt_to(f, LOG_LEVEL_INFO, NULL);
    EXPECT(result_bool_Error_is_err(r));
    EXPECT(result_bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
    fclose(f);
}

/* =========================================================================
 * log_to — NULL msg returns ERR_INVALID_ARG
 * ====================================================================== */

TEST(null_msg) {
    FILE* f = tmpfile();
    if (!f) { EXPECT(false); return; }
    result_bool_Error r = log_to(f, LOG_LEVEL_INFO, NULL);
    EXPECT(result_bool_Error_is_err(r));
    EXPECT(result_bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
    fclose(f);
}

/* =========================================================================
 * Prefix correctness — each level writes correct prefix
 * ====================================================================== */

TEST(prefix_info) {
    char buf[256];
    FILE* f = tmpfile();
    if (!f) { EXPECT(false); return; }
    result_bool_Error r = log_fmt_to(f, LOG_LEVEL_INFO, "hello");
    EXPECT(result_bool_Error_is_ok(r));
    read_tmpfile(f, buf, sizeof(buf));
    EXPECT(contains(buf, "[INFO] "));
    EXPECT(contains(buf, "hello"));
    fclose(f);
}

TEST(prefix_warn) {
    char buf[256];
    FILE* f = tmpfile();
    if (!f) { EXPECT(false); return; }
    result_bool_Error r = log_fmt_to(f, LOG_LEVEL_WARN, "caution");
    EXPECT(result_bool_Error_is_ok(r));
    read_tmpfile(f, buf, sizeof(buf));
    EXPECT(contains(buf, "[WARN] "));
    EXPECT(contains(buf, "caution"));
    fclose(f);
}

TEST(prefix_error) {
    char buf[256];
    FILE* f = tmpfile();
    if (!f) { EXPECT(false); return; }
    result_bool_Error r = log_fmt_to(f, LOG_LEVEL_ERROR, "failure");
    EXPECT(result_bool_Error_is_ok(r));
    read_tmpfile(f, buf, sizeof(buf));
    EXPECT(contains(buf, "[ERROR] "));
    EXPECT(contains(buf, "failure"));
    fclose(f);
}

/* A level that is none of the three, as a number read from a file may be: the
 * message is written, and its prefix says so. */
TEST(prefix_unknown) {
    char buf[256];
    FILE* f = tmpfile();
    if (!f) { EXPECT(false); return; }
    result_bool_Error r = log_fmt_to(f, (log_level)3, "hello");
    EXPECT(result_bool_Error_is_ok(r));
    read_tmpfile(f, buf, sizeof(buf));
    EXPECT(contains(buf, "[????] hello"));
    fclose(f);
}

/* =========================================================================
 * Format string interpolation
 * ====================================================================== */

TEST(formatted_output) {
    char buf[256];
    FILE* f = tmpfile();
    if (!f) { EXPECT(false); return; }
    result_bool_Error r = log_fmt_to(f, LOG_LEVEL_INFO, "count=%d name=%s", 42, "test");
    EXPECT(result_bool_Error_is_ok(r));
    read_tmpfile(f, buf, sizeof(buf));
    EXPECT(contains(buf, "count=42"));
    EXPECT(contains(buf, "name=test"));
    fclose(f);
}

/* =========================================================================
 * Newline termination — each log line ends with \n
 * ====================================================================== */

TEST(newline_termination) {
    char buf[256];
    int len;
    FILE* f = tmpfile();
    if (!f) { EXPECT(false); return; }
    (void)log_fmt_to(f, LOG_LEVEL_INFO, "line");
    len = read_tmpfile(f, buf, sizeof(buf));
    EXPECT(len > 0);
    if (len > 0) {
        EXPECT(buf[len - 1] == '\n');
    }
    fclose(f);
}

/* =========================================================================
 * log_to — plain string (no format specifiers)
 * ====================================================================== */

TEST(plain_string) {
    char buf[256];
    FILE* f = tmpfile();
    if (!f) { EXPECT(false); return; }
    result_bool_Error r = log_to(f, LOG_LEVEL_WARN, "plain message");
    EXPECT(result_bool_Error_is_ok(r));
    read_tmpfile(f, buf, sizeof(buf));
    EXPECT(contains(buf, "[WARN] "));
    EXPECT(contains(buf, "plain message"));
    fclose(f);
}

/* =========================================================================
 * log_msg — routes to default stream (just verify it returns Ok)
 * ====================================================================== */

TEST(log_msg_ok) {
    result_bool_Error r = log_msg(LOG_LEVEL_INFO, "msg test");
    EXPECT(result_bool_Error_is_ok(r) && result_bool_Error_unwrap(r));
}

TEST(log_msg_null) {
    result_bool_Error r = log_msg(LOG_LEVEL_INFO, NULL);
    EXPECT(result_bool_Error_is_err(r));
    EXPECT(result_bool_Error_unwrap_err(r) == ERR_INVALID_ARG);
}

/* =========================================================================
 * log_fmt — routes to default stream (just verify it returns Ok)
 * ====================================================================== */

TEST(log_fmt_ok) {
    result_bool_Error r = log_fmt(LOG_LEVEL_WARN, "value=%d", 7);
    EXPECT(result_bool_Error_is_ok(r));
}

/* An error goes to stderr, anything else to stdout: what each of the two gets. */
TEST(which_stream) {
    char out[128];
    char err[128];
    FILE* const to_out = tmpfile();
    FILE* const to_err = tmpfile();
    if ((to_out != NULL) && (to_err != NULL)) {
        g_out = to_out;
        g_err = to_err;
        (void)log_msg(LOG_LEVEL_INFO,  "a");
        (void)log_msg(LOG_LEVEL_WARN,  "b");
        (void)log_msg(LOG_LEVEL_ERROR, "c");
        (void)log_fmt(LOG_LEVEL_INFO,  "%d", 1);
        (void)log_fmt(LOG_LEVEL_WARN,  "%d", 2);
        (void)log_fmt(LOG_LEVEL_ERROR, "%d", 3);
        g_out = NULL;
        g_err = NULL;
        (void)read_tmpfile(to_out, out, (int)sizeof(out));
        (void)read_tmpfile(to_err, err, (int)sizeof(err));
        EXPECT(strcmp(out, "[INFO] a\n[WARN] b\n[INFO] 1\n[WARN] 2\n") == 0);
        EXPECT(strcmp(err, "[ERROR] c\n[ERROR] 3\n") == 0);
    } else {
        EXPECT(false);
    }
    if (to_out != NULL) { (void)fclose(to_out); }
    if (to_err != NULL) { (void)fclose(to_err); }
}

/* =========================================================================
 * Multiple log lines to same stream
 * ====================================================================== */

TEST(multiple_lines) {
    char buf[1024];
    FILE* f = tmpfile();
    if (!f) { EXPECT(false); return; }

    (void)log_fmt_to(f, LOG_LEVEL_INFO,  "first");
    (void)log_fmt_to(f, LOG_LEVEL_WARN,  "second");
    (void)log_fmt_to(f, LOG_LEVEL_ERROR, "third");

    read_tmpfile(f, buf, sizeof(buf));
    EXPECT(contains(buf, "[INFO] first"));
    EXPECT(contains(buf, "[WARN] second"));
    EXPECT(contains(buf, "[ERROR] third"));
    fclose(f);
}

/* =========================================================================
 * Empty message — valid, produces prefix + newline
 * ====================================================================== */

TEST(empty_message) {
    char buf[256];
    FILE* f = tmpfile();
    if (!f) { EXPECT(false); return; }
    result_bool_Error r = log_to(f, LOG_LEVEL_INFO, "");
    EXPECT(result_bool_Error_is_ok(r));
    read_tmpfile(f, buf, sizeof(buf));
    EXPECT(contains(buf, "[INFO] "));
    fclose(f);
}

/* =========================================================================
 * error_message — returns human-readable strings for log error codes
 * ====================================================================== */

TEST(error_messages) {
    EXPECT(strstr(error_message(ERR_INVALID_ARG), "invalid") != NULL ||
           strstr(error_message(ERR_INVALID_ARG), "argument") != NULL);
    EXPECT(strstr(error_message(ERR_IO_FAILED), "I/O") != NULL ||
           strstr(error_message(ERR_IO_FAILED), "failed") != NULL);
}

/* =========================================================================
 * Fire-and-forget macros — compile and execute without crash
 * ====================================================================== */

TEST(macros_compile) {
    LOG_INFO("info macro");
    LOG_WARN("warn macro");
    LOG_ERROR("error macro");

    LOG_INFO_FMT("fmt %d", 1);
    LOG_WARN_FMT("fmt %d", 2);
    LOG_ERROR_FMT("fmt %d", 3);

    LOG_INFO_CHECKED("checked %d", 4);
    LOG_WARN_CHECKED("checked %d", 5);
    LOG_ERROR_CHECKED("checked %d", 6);

    EXPECT(true);
}

/* =========================================================================
 * Entry point
 * ====================================================================== */

int main(void) {
    RUN(null_stream);
    RUN(plain_null_stream);
#if defined(__linux__)
    RUN(stream_full);
#endif
    RUN(null_fmt);
    RUN(null_msg);

    RUN(prefix_info);
    RUN(prefix_warn);
    RUN(prefix_error);
    RUN(prefix_unknown);

    RUN(formatted_output);
    RUN(newline_termination);
    RUN(plain_string);

    RUN(log_msg_ok);
    RUN(log_msg_null);
    RUN(log_fmt_ok);
    RUN(which_stream);

    RUN(multiple_lines);
    RUN(empty_message);
    RUN(error_messages);
    RUN(macros_compile);

    printf("\nlog_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
