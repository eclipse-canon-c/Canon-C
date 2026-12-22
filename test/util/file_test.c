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
 * @file file_test.c
 * @brief Unit tests for util/file.h
 *
 * Coverage
 * ───────────────────────────────────────────────────────────────────────────
 *   file_exists            — nonexistent, existing file
 *   file_write_all         — write success, byte count, empty content
 *   file_read_all_arena    — read back, empty file, large file, arena exhaustion
 *   file_read_all          — heap-backed read, must free with str_free
 *   file_write_all_atomic  — atomic write + verify, path too long; replaces
 *                            a file that exists, on Windows too, and a
 *                            target held open (VERIFY-074)
 *   round-trip, overwrite  — write → read → verify; a second write replaces
 *   failures (VERIFY-328)  — a disk full, a stream longer than the arena
 *
 * Contract note
 * ───────────────────────────────────────────────────────────────────────────
 *   NULL input to all file_* functions is a contract violation
 *   (require_msg → abort). This is not tested here — contract violations
 *   are tested separately via fork/signal in contract_test.c patterns.
 *   I/O failures (file not found, arena exhausted) are data errors
 *   returned as None or Err.
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   Tests create temporary files in the current working directory with
 *   a "canon_test_" prefix and remove them in cleanup. Loop variables
 *   are declared before the loop body (C99).
 */

#define CANON_CONTRACT_IMPL
#include "test/support/file_failures.h"   /* util/file.h, its fclose, fseek, ftell and ferror to fail */
#include <errno.h>
#include <stdio.h>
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
 * Test file helpers
 * ====================================================================== */

static const char* TEST_FILE       = "canon_test_file.tmp";
static const char* TEST_ATOMIC     = "canon_test_atomic.tmp";
static const char* TEST_NONEXIST   = "canon_test_nonexistent_file_xyz.tmp";

static void cleanup_test_files(void) {
    remove(TEST_FILE);
    remove(TEST_ATOMIC);
    remove("canon_test_atomic.tmp.tmp");
}

/* =========================================================================
 * file_exists
 * ====================================================================== */

TEST(exists_nonexistent) {
    remove(TEST_NONEXIST);
    EXPECT(file_exists(TEST_NONEXIST) == false);
}

TEST(exists_real_file) {
    result_usize_Error r = file_write_all(TEST_FILE, "hello");
    EXPECT(result_usize_Error_is_ok(r));
    EXPECT(file_exists(TEST_FILE) == true);
    remove(TEST_FILE);
    EXPECT(file_exists(TEST_FILE) == false);
}

/* =========================================================================
 * file_write_all — success and byte count
 * ====================================================================== */

TEST(write_success) {
    const char* content = "Hello, Canon-C!";
    result_usize_Error r = file_write_all(TEST_FILE, content);

    EXPECT(result_usize_Error_is_ok(r));
    EXPECT(result_usize_Error_unwrap(r) == str_len(content));

    remove(TEST_FILE);
}

TEST(write_empty) {
    result_usize_Error r = file_write_all(TEST_FILE, "");

    EXPECT(result_usize_Error_is_ok(r));
    EXPECT(result_usize_Error_unwrap(r) == 0);

    EXPECT(file_exists(TEST_FILE) == true);
    remove(TEST_FILE);
}

/* =========================================================================
 * file_read_all_arena — nonexistent file
 * ====================================================================== */

TEST(read_arena_nonexistent) {
    u8 buf[256];
    Arena arena;
    arena_init(&arena, buf, sizeof(buf));

    remove(TEST_NONEXIST);
    EXPECT(option_charp_is_none(file_read_all_arena(TEST_NONEXIST, &arena)));
}

/* =========================================================================
 * Round trip: write → read_arena → verify
 * ====================================================================== */

TEST(round_trip_arena) {
    const char* content = "The quick brown fox jumps over the lazy dog.";
    u8 buf[4096];
    Arena arena;

    result_usize_Error wr = file_write_all(TEST_FILE, content);
    EXPECT(result_usize_Error_is_ok(wr));

    arena_init(&arena, buf, sizeof(buf));
    option_charp rd = file_read_all_arena(TEST_FILE, &arena);
    EXPECT(option_charp_is_some(rd));

    char* got = option_charp_unwrap(rd);
    EXPECT(strcmp(got, content) == 0);

    remove(TEST_FILE);
}

/* =========================================================================
 * Round trip: empty file
 * ====================================================================== */

TEST(round_trip_empty) {
    u8 buf[256];
    Arena arena;

    file_write_all(TEST_FILE, "");

    arena_init(&arena, buf, sizeof(buf));
    option_charp rd = file_read_all_arena(TEST_FILE, &arena);
    EXPECT(option_charp_is_some(rd));
    EXPECT(strcmp(option_charp_unwrap(rd), "") == 0);

    remove(TEST_FILE);
}

/* =========================================================================
 * Round trip: larger content
 * ====================================================================== */

TEST(round_trip_large) {
    char content[10240];
    int i;
    for (i = 0; i < 10239; i++) {
        content[i] = 'A' + (char)(i % 26);
    }
    content[10239] = '\0';

    u8 arena_buf[12288];
    Arena arena;

    file_write_all(TEST_FILE, content);

    arena_init(&arena, arena_buf, sizeof(arena_buf));
    option_charp rd = file_read_all_arena(TEST_FILE, &arena);
    EXPECT(option_charp_is_some(rd));
    EXPECT(strcmp(option_charp_unwrap(rd), content) == 0);

    remove(TEST_FILE);
}

/* =========================================================================
 * Arena exhaustion — arena too small for file
 * ====================================================================== */

TEST(arena_exhaustion) {
    char content[101];
    int i;
    for (i = 0; i < 100; i++) content[i] = 'X';
    content[100] = '\0';

    u8 tiny[10];
    Arena arena;

    file_write_all(TEST_FILE, content);

    arena_init(&arena, tiny, sizeof(tiny));
    option_charp rd = file_read_all_arena(TEST_FILE, &arena);
    EXPECT(option_charp_is_none(rd));

    remove(TEST_FILE);
}

/* =========================================================================
 * file_read_all — heap-backed round trip
 * ====================================================================== */

TEST(round_trip_heap) {
    const char* content = "Heap-backed file read test content.";
    u8 scratch_buf[4096];
    Arena scratch;

    file_write_all(TEST_FILE, content);

    arena_init(&scratch, scratch_buf, sizeof(scratch_buf));
    option_charp rd = file_read_all(TEST_FILE, &scratch);
    EXPECT(option_charp_is_some(rd));

    char* got = option_charp_unwrap(rd);
    EXPECT(strcmp(got, content) == 0);

    /* Must free heap-allocated result */
    str_free(got);
    remove(TEST_FILE);
}

/* =========================================================================
 * file_write_all_atomic — success round trip
 * ====================================================================== */

TEST(atomic_round_trip) {
    const char* content = "Atomic write test content.";
    u8 buf[4096];
    Arena arena;

    result_usize_Error wr = file_write_all_atomic(TEST_ATOMIC, content);
    EXPECT(result_usize_Error_is_ok(wr));
    EXPECT(result_usize_Error_unwrap(wr) == str_len(content));

    /* Temp file should be gone after successful rename */
    EXPECT(file_exists("canon_test_atomic.tmp.tmp") == false);

    /* Read back and verify */
    arena_init(&arena, buf, sizeof(buf));
    option_charp rd = file_read_all_arena(TEST_ATOMIC, &arena);
    EXPECT(option_charp_is_some(rd));
    EXPECT(strcmp(option_charp_unwrap(rd), content) == 0);

    remove(TEST_ATOMIC);
}

/* =========================================================================
 * file_write_all_atomic — replaces a file that exists (VERIFY-074)
 *
 * The Windows C library's rename refuses a name that exists;
 * file_write_all_atomic moves with MoveFileExA there, and replaces the
 * file on every platform.
 * ====================================================================== */

TEST(atomic_replaces_existing) {
    u8 buf[4096];
    Arena arena;
    result_usize_Error old_wr;
    result_usize_Error wr;
    option_charp rd;

    old_wr = file_write_all(TEST_ATOMIC, "old content");
    EXPECT(result_usize_Error_is_ok(old_wr));

    wr = file_write_all_atomic(TEST_ATOMIC, "new");
    EXPECT(result_usize_Error_is_ok(wr) && (result_usize_Error_unwrap(wr) == 3u));
    EXPECT(file_exists("canon_test_atomic.tmp.tmp") == false);

    arena_init(&arena, buf, sizeof(buf));
    rd = file_read_all_arena(TEST_ATOMIC, &arena);
    EXPECT(option_charp_is_some(rd) && (strcmp(option_charp_unwrap(rd), "new") == 0));

    remove(TEST_ATOMIC);
}

/* =========================================================================
 * file_write_all_atomic — a target held open (VERIFY-074)
 *
 * POSIX rename replaces a file that is open: the open stream keeps the old
 * file, and the name the new one. On Windows the C library opens a file
 * without delete sharing, and MoveFileExA cannot replace it while it is
 * open: the write fails, and the file is as it was. Either way nothing is
 * left at the temporary name.
 * ====================================================================== */

TEST(atomic_target_open) {
    u8 buf[4096];
    Arena arena;
    result_usize_Error old_wr;
    result_usize_Error wr;
    option_charp rd;
    FILE* held;

    old_wr = file_write_all(TEST_ATOMIC, "old content");
    EXPECT(result_usize_Error_is_ok(old_wr));

    held = fopen(TEST_ATOMIC, "rb");
    EXPECT(held != NULL);
    wr = file_write_all_atomic(TEST_ATOMIC, "new");
    if (held != NULL) { (void)fclose(held); }

    arena_init(&arena, buf, sizeof(buf));
    rd = file_read_all_arena(TEST_ATOMIC, &arena);
#if defined(_WIN32)
    EXPECT(result_usize_Error_is_err(wr) &&
           (result_usize_Error_unwrap_err(wr) == ERR_IO_FAILED));
    EXPECT(option_charp_is_some(rd) && (strcmp(option_charp_unwrap(rd), "old content") == 0));
#else
    EXPECT(result_usize_Error_is_ok(wr) && (result_usize_Error_unwrap(wr) == 3u));
    EXPECT(option_charp_is_some(rd) && (strcmp(option_charp_unwrap(rd), "new") == 0));
#endif
    EXPECT(file_exists("canon_test_atomic.tmp.tmp") == false);

    remove(TEST_ATOMIC);
}

/* =========================================================================
 * file_write_all_atomic — path too long
 * ====================================================================== */

TEST(atomic_path_too_long) {
    char long_path[FILE_MAX_PATH + 16];
    usize i;
    for (i = 0; i < FILE_MAX_PATH; i++) {
        long_path[i] = 'a';
    }
    long_path[FILE_MAX_PATH] = '\0';

    result_usize_Error r = file_write_all_atomic(long_path, "test");
    EXPECT(result_usize_Error_is_err(r));
    EXPECT(result_usize_Error_unwrap_err(r) == ERR_BUFFER_TOO_SMALL);
}

/* =========================================================================
 * Overwrite — writing to existing file replaces content
 * ====================================================================== */

TEST(overwrite) {
    u8 buf[4096];
    Arena arena;
    option_charp rd;

    file_write_all(TEST_FILE, "first content");
    file_write_all(TEST_FILE, "second");

    arena_init(&arena, buf, sizeof(buf));
    rd = file_read_all_arena(TEST_FILE, &arena);
    EXPECT(option_charp_is_some(rd));
    EXPECT(strcmp(option_charp_unwrap(rd), "second") == 0);

    remove(TEST_FILE);
}

/* =========================================================================
 * A directory on the path that does not exist (issue #11, VERIFY-173).
 * file.h reads the errno its fopen leaves: ENOENT, which a hosted C
 * library gives here, as ERR_NOT_FOUND, and anything else, or none (GDB's
 * RX simulator leaves none), as ERR_IO_FAILED. Each test asks the C
 * library first, with its own fopen of the path, and expects what file.h
 * makes of the answer. The atomic write fails at its temporary file, in
 * the same directory.
 * ====================================================================== */

static const char* TEST_NO_DIR = "canon_test_no_such_dir/f.tmp";

/* The error file.h gives for a write to TEST_NO_DIR, from the errno of the
 * C library's own fopen; ERR_OK if the fopen succeeds, which no test
 * expects. */
static Error missing_dir_error(void) {
    errno = 0;
    FILE* f = fopen(TEST_NO_DIR, "wb");
    const int e = errno;
    if (f != NULL) {
        (void)fclose(f);
        (void)remove(TEST_NO_DIR);
        return ERR_OK;
    }
#if defined(ENOENT)
    if (e == ENOENT) { return ERR_NOT_FOUND; }
#endif
    (void)e;
    return ERR_IO_FAILED;
}

TEST(write_missing_dir) {
    const Error want = missing_dir_error();
    result_usize_Error r = file_write_all(TEST_NO_DIR, "x");
    EXPECT((want != ERR_OK) && result_usize_Error_is_err(r) &&
           (result_usize_Error_unwrap_err(r) == want));
}

TEST(atomic_missing_dir) {
    const Error want = missing_dir_error();
    result_usize_Error r = file_write_all_atomic(TEST_NO_DIR, "x");
    EXPECT((want != ERR_OK) && result_usize_Error_is_err(r) &&
           (result_usize_Error_unwrap_err(r) == want));
}

/* =========================================================================
 * A write whose failure only fclose reports (VERIFY-328): on a full disk,
 * fwrite leaves a short content in the stream's buffer and succeeds.
 * file_write_all said Ok, and file_write_all_atomic then moved the empty
 * temporary file onto the good one.
 * ====================================================================== */

TEST(write_close_fails) {
    result_usize_Error r;

    g_fclose_fails = true;
    r = file_write_all(TEST_FILE, "hello");
    g_fclose_fails = false;
    EXPECT(result_usize_Error_is_err(r) &&
           (result_usize_Error_unwrap_err(r) == ERR_IO_FAILED));

    remove(TEST_FILE);
}

TEST(atomic_close_fails) {
    static u8 buf[256];
    Arena arena;
    result_usize_Error r;
    option_charp rd;

    r = file_write_all(TEST_ATOMIC, "old content");
    EXPECT(result_usize_Error_is_ok(r));

    g_fclose_fails = true;
    r = file_write_all_atomic(TEST_ATOMIC, "new");
    g_fclose_fails = false;
    EXPECT(result_usize_Error_is_err(r) &&
           (result_usize_Error_unwrap_err(r) == ERR_IO_FAILED));
    EXPECT(file_exists("canon_test_atomic.tmp.tmp") == false);

    arena_init(&arena, buf, sizeof(buf));
    rd = file_read_all_arena(TEST_ATOMIC, &arena);
    EXPECT(option_charp_is_some(rd) && (strcmp(option_charp_unwrap(rd), "old content") == 0));

    remove(TEST_ATOMIC);
}

/* The same from the system itself, where it has a device that is always
 * full (Linux, Cygwin and FreeBSD have). */
TEST(write_full_device) {
    FILE* f = fopen("/dev/full", "wb");
    if (f != NULL) {
        result_usize_Error r;
        (void)fclose(f);
        r = file_write_all("/dev/full", "hello");
        EXPECT(result_usize_Error_is_err(r) &&
               (result_usize_Error_unwrap_err(r) == ERR_IO_FAILED));
    }
}

/* =========================================================================
 * A stream that cannot be positioned, a pipe's: read to its end, whole or
 * not at all (VERIFY-328). It was cut to what the arena had left, and was
 * not read at all where the arena's next allocation needed padding.
 * ====================================================================== */

static option_charp read_as_stream(Arena* arena) {
    option_charp r;
    g_fseek_fails = true;
    r = file_read_all_arena(TEST_FILE, arena);
    g_fseek_fails = false;
    return r;
}

TEST(stream_whole_or_none) {
    static u8 buf[64];
    Arena arena;
    usize size;
    int whole = 0;
    int none = 0;

    (void)file_write_all(TEST_FILE, "0123456789");

    for (size = 1; size <= sizeof(buf); size++) {
        option_charp r;
        arena_init(&arena, buf, size);
        r = read_as_stream(&arena);
        if (option_charp_is_some(r)) {
            EXPECT(strcmp(option_charp_unwrap(r), "0123456789") == 0);
            whole++;
        } else {
            EXPECT(arena_used(&arena) == 0u);
            none++;
        }
    }
    EXPECT(none >= 10);     /* 1 to 10 bytes do not hold 10 and a '\0' */
    EXPECT(whole >= 32);    /* 64 less those, and less the most padding */

    remove(TEST_FILE);
}

TEST(stream_after_allocation) {
    static u8 buf[96];
    Arena arena;
    usize before;

    (void)file_write_all(TEST_FILE, "0123456789");

    for (before = 1; before <= 32u; before++) {
        option_charp r;
        arena_init(&arena, buf, sizeof(buf));
        EXPECT(arena_alloc(&arena, before) != NULL);
        r = read_as_stream(&arena);
        EXPECT(option_charp_is_some(r) && (strcmp(option_charp_unwrap(r), "0123456789") == 0));
    }

    remove(TEST_FILE);
}

/* None: an arena with no room at all, and a stream whose read failed. */
TEST(stream_none) {
    static u8 buf[64];
    Arena arena;
    option_charp r;

    (void)file_write_all(TEST_FILE, "0123456789");
    arena_init(&arena, buf, sizeof(buf));
    while (arena_alloc(&arena, 1u) != NULL) { }
    EXPECT(option_charp_is_none(read_as_stream(&arena)));

    arena_init(&arena, buf, sizeof(buf));
    g_ferror_set = true;
    r = read_as_stream(&arena);
    g_ferror_set = false;
    EXPECT(option_charp_is_none(r) && (arena_used(&arena) == 0u));
    remove(TEST_FILE);
}

/* More than one piece of FILE_READ_CHUNK_SIZE, and a file longer than a
 * long can count, whose ftell fails: read from its start, where it was read
 * from its end, as "" (VERIFY-328). */
TEST(stream_long) {
    static char content[10240];
    static u8 buf[12288];
    Arena arena;
    option_charp r;
    int i;

    for (i = 0; i < 10239; i++) { content[i] = (char)('a' + (i % 26)); }
    (void)file_write_all(TEST_FILE, content);

    arena_init(&arena, buf, sizeof(buf));
    r = read_as_stream(&arena);
    EXPECT(option_charp_is_some(r) && (strcmp(option_charp_unwrap(r), content) == 0));

    arena_init(&arena, buf, sizeof(buf));
    g_ftell_fails = true;
    r = file_read_all_arena(TEST_FILE, &arena);
    EXPECT(option_charp_is_some(r) && (strcmp(option_charp_unwrap(r), content) == 0));

    arena_init(&arena, buf, 1024);
    r = file_read_all_arena(TEST_FILE, &arena);
    g_ftell_fails = false;
    EXPECT(option_charp_is_none(r) && (arena_used(&arena) == 0u));

    remove(TEST_FILE);
}

/* A file shorter than its size said, and file_read_all's scratch arena:
 * the arena's space is given back (VERIFY-328). */
TEST(space_given_back) {
    static u8 buf[64];
    Arena arena;
    int i;

    (void)file_write_all(TEST_FILE, "0123456789");
    arena_init(&arena, buf, sizeof(buf));

    g_ftell_more = 1;
    EXPECT(option_charp_is_none(file_read_all_arena(TEST_FILE, &arena)));
    g_ftell_more = 0;
    EXPECT(arena_used(&arena) == 0u);

    for (i = 0; i < 10; i++) {
        option_charp r = file_read_all(TEST_FILE, &arena);
        EXPECT(option_charp_is_some(r));
        if (option_charp_is_some(r)) {
            char* got = option_charp_unwrap(r);
            EXPECT(strcmp(got, "0123456789") == 0);
            str_free(got);
        }
        EXPECT(arena_used(&arena) == 0u);
    }

    remove(TEST_FILE);
}

/* =========================================================================
 * Entry point
 * ====================================================================== */

int main(void) {
    cleanup_test_files();

    /* file_exists */
    RUN(exists_nonexistent);
    RUN(exists_real_file);

    /* file_write_all */
    RUN(write_success);
    RUN(write_empty);

    /* file_read_all_arena */
    RUN(read_arena_nonexistent);
    RUN(round_trip_arena);
    RUN(round_trip_empty);
    RUN(round_trip_large);
    RUN(arena_exhaustion);

    /* file_read_all (heap) */
    RUN(round_trip_heap);

    /* file_write_all_atomic */
    RUN(atomic_round_trip);
    RUN(atomic_replaces_existing);
    RUN(atomic_target_open);
    RUN(atomic_path_too_long);

    /* Edge cases */
    RUN(overwrite);

    /* errno's cause (issue #11) */
    RUN(write_missing_dir);
    RUN(atomic_missing_dir);

    /* VERIFY-328's: last, where a platform without rename has stopped */
    RUN(write_close_fails);
    RUN(atomic_close_fails);
    RUN(write_full_device);
    RUN(stream_whole_or_none);
    RUN(stream_after_allocation);
    RUN(stream_none);
    RUN(stream_long);
    RUN(space_given_back);

    cleanup_test_files();

    printf("\nfile_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
