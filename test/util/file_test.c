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
 *   file_write_all_atomic  — atomic write + verify, path too long; replaces
 *                            a file that exists, on Windows too, and a
 *                            target held open (VERIFY-074)
 *   round-trip, overwrite  — write → read → verify; a second write replaces
 *   failures (VERIFY-328)  — a disk full, a stream longer than the arena; why
 *   VERIFY-385             — a file with no size to ask, a directory, somebody
 *                            else's file at the temporary name; every file
 *                            opened is closed
 *
 * Contract note
 * ───────────────────────────────────────────────────────────────────────────
 *   NULL input to all file_* functions is a contract violation
 *   (require_msg → abort): contracts_fire.
 *   I/O failures (file not found, arena exhausted) are data errors
 *   returned as Err.
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   Tests create temporary files in the current working directory with
 *   a "canon_test_" prefix and remove them in cleanup. Loop variables
 *   are declared before the loop body (C99).
 */

#define CANON_CONTRACT_IMPL
#include "test/support/file_failures.h"   /* util/file.h, its fopen, fclose, ferror and rename to fail */
#include "test/support/fires.h"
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
#define S(text) str_from_cstr(text)

/* =========================================================================
 * file_exists
 * ====================================================================== */

TEST(exists_nonexistent) {
    remove(TEST_NONEXIST);
    EXPECT(file_exists(TEST_NONEXIST) == false);
}

TEST(exists_real_file) {
    result_usize_Error r = file_write_all(TEST_FILE, S("hello"));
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
    result_usize_Error r = file_write_all(TEST_FILE, S(content));

    EXPECT(result_usize_Error_is_ok(r));
    EXPECT(result_usize_Error_unwrap(r) == S(content).len);

    remove(TEST_FILE);
}

TEST(write_empty) {
    result_usize_Error r = file_write_all(TEST_FILE, S(""));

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
    EXPECT(result_str_t_Error_is_err(file_read_all_arena(TEST_NONEXIST, &arena)));
}

/* =========================================================================
 * Round trip: write → read_arena → verify
 * ====================================================================== */

TEST(round_trip_arena) {
    const char* content = "The quick brown fox jumps over the lazy dog.";
    u8 buf[4096];
    Arena arena;

    result_usize_Error wr = file_write_all(TEST_FILE, S(content));
    EXPECT(result_usize_Error_is_ok(wr));

    memset(buf, 'x', sizeof(buf));                /* used before */
    arena_init(&arena, buf, sizeof(buf));
    result_str_t_Error rd = file_read_all_arena(TEST_FILE, &arena);
    EXPECT(result_str_t_Error_is_ok(rd));

    str_t got = result_str_t_Error_unwrap(rd);
    EXPECT(str_equal(got, S(content)));
    EXPECT(got.ptr[got.len] == '\0');             /* a C string too */

    remove(TEST_FILE);
}

/* =========================================================================
 * Round trip: empty file
 * ====================================================================== */

TEST(round_trip_empty) {
    u8 buf[256];
    Arena arena;

    file_write_all(TEST_FILE, S(""));

    arena_init(&arena, buf, sizeof(buf));
    result_str_t_Error rd = file_read_all_arena(TEST_FILE, &arena);
    EXPECT(result_str_t_Error_is_ok(rd));
    EXPECT(str_equal(result_str_t_Error_unwrap(rd), S("")));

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

    file_write_all(TEST_FILE, S(content));

    arena_init(&arena, arena_buf, sizeof(arena_buf));
    result_str_t_Error rd = file_read_all_arena(TEST_FILE, &arena);
    EXPECT(result_str_t_Error_is_ok(rd));
    EXPECT(str_equal(result_str_t_Error_unwrap(rd), S(content)));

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

    file_write_all(TEST_FILE, S(content));

    arena_init(&arena, tiny, sizeof(tiny));
    result_str_t_Error rd = file_read_all_arena(TEST_FILE, &arena);
    EXPECT(result_str_t_Error_is_err(rd) && (result_str_t_Error_unwrap_err(rd) == ERR_OUT_OF_MEMORY));

    remove(TEST_FILE);
}

/* =========================================================================
 * Round trip: zero bytes, written and read as any other (API-003)
 * ====================================================================== */

TEST(round_trip_zero_bytes) {
    static const char bytes[7] = { 'a', '\0', 'b', '\0', '\0', 'c', '\0' };
    const str_t content = str_from(bytes, sizeof(bytes));
    u8 buf[256];
    Arena arena;

    result_usize_Error wr = file_write_all(TEST_FILE, content);
    EXPECT(result_usize_Error_is_ok(wr));
    EXPECT(result_usize_Error_unwrap(wr) == sizeof(bytes));

    arena_init(&arena, buf, sizeof(buf));
    result_str_t_Error rd = file_read_all_arena(TEST_FILE, &arena);
    EXPECT(result_str_t_Error_is_ok(rd));

    str_t got = result_str_t_Error_unwrap(rd);
    EXPECT(str_equal(got, content) && (got.ptr[got.len] == '\0'));
    remove(TEST_FILE);
}

/* =========================================================================
 * file_write_all_atomic — success round trip
 * ====================================================================== */

TEST(atomic_round_trip) {
    const char* content = "Atomic write test content.";
    u8 buf[4096];
    Arena arena;

    result_usize_Error wr = file_write_all_atomic(TEST_ATOMIC, S(content));
    EXPECT(result_usize_Error_is_ok(wr));
    EXPECT(result_usize_Error_unwrap(wr) == S(content).len);

    /* Temp file should be gone after successful rename */
    EXPECT(file_exists("canon_test_atomic.tmp.tmp") == false);

    /* Read back and verify */
    arena_init(&arena, buf, sizeof(buf));
    result_str_t_Error rd = file_read_all_arena(TEST_ATOMIC, &arena);
    EXPECT(result_str_t_Error_is_ok(rd));
    EXPECT(str_equal(result_str_t_Error_unwrap(rd), S(content)));

    remove(TEST_ATOMIC);
}

/* =========================================================================
 * What a read gave, against what it should
 * ====================================================================== */

static bool holds(result_str_t_Error r, const char* text) {
    return result_str_t_Error_is_ok(r) &&
           str_equal(result_str_t_Error_unwrap(r), str_from_cstr(text));
}

static bool fails(result_str_t_Error r, Error with) {
    return result_str_t_Error_is_err(r) && (result_str_t_Error_unwrap_err(r) == with);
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
    result_str_t_Error rd;

    old_wr = file_write_all(TEST_ATOMIC, S("old content"));
    EXPECT(result_usize_Error_is_ok(old_wr));

    wr = file_write_all_atomic(TEST_ATOMIC, S("new"));
    EXPECT(result_usize_Error_is_ok(wr) && (result_usize_Error_unwrap(wr) == 3u));
    EXPECT(file_exists("canon_test_atomic.tmp.tmp") == false);

    arena_init(&arena, buf, sizeof(buf));
    rd = file_read_all_arena(TEST_ATOMIC, &arena);
    EXPECT(holds(rd, "new"));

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
    result_str_t_Error rd;
    FILE* held;

    old_wr = file_write_all(TEST_ATOMIC, S("old content"));
    EXPECT(result_usize_Error_is_ok(old_wr));

    held = fopen(TEST_ATOMIC, "rb");
    EXPECT(held != NULL);
    wr = file_write_all_atomic(TEST_ATOMIC, S("new"));
    if (held != NULL) { (void)fclose(held); }

    arena_init(&arena, buf, sizeof(buf));
    rd = file_read_all_arena(TEST_ATOMIC, &arena);
#if defined(_WIN32)
    EXPECT(result_usize_Error_is_err(wr) &&
           (result_usize_Error_unwrap_err(wr) == ERR_IO_FAILED));
    EXPECT(holds(rd, "old content"));
#else
    EXPECT(result_usize_Error_is_ok(wr) && (result_usize_Error_unwrap(wr) == 3u));
    EXPECT(holds(rd, "new"));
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

    result_usize_Error r = file_write_all_atomic(long_path, S("test"));
    EXPECT(result_usize_Error_is_err(r));
    EXPECT(result_usize_Error_unwrap_err(r) == ERR_BUFFER_TOO_SMALL);
}

/* The longest path, whose ".tmp" and '\0' fill the buffer: "./////" and a name.
 * The system may refuse it, file.h does not; with one more '/', it does. */
TEST(atomic_longest_path) {
    static u8 buf[64];
    char path[FILE_MAX_PATH];
    const usize name = S(TEST_ATOMIC).len;
    usize len;
    for (len = FILE_MAX_PATH - 5u; len < (FILE_MAX_PATH - 3u); len++) {
        const bool fits = len == (FILE_MAX_PATH - 5u);
        result_usize_Error r;
        memset(path, '/', sizeof(path));
        path[0] = '.';
        memcpy(&path[len - name], TEST_ATOMIC, name + 1u);
        r = file_write_all_atomic(path, S("new"));
        EXPECT((result_usize_Error_is_err(r) &&
                (result_usize_Error_unwrap_err(r) == ERR_BUFFER_TOO_SMALL)) == !fits);
        if (result_usize_Error_is_ok(r)) {
            Arena arena;
            arena_init(&arena, buf, sizeof(buf));
            EXPECT(fits && holds(file_read_all_arena(TEST_ATOMIC, &arena), "new"));
            remove(TEST_ATOMIC);
        }
    }
}

/* =========================================================================
 * Overwrite — writing to existing file replaces content
 * ====================================================================== */

TEST(overwrite) {
    u8 buf[4096];
    Arena arena;
    result_str_t_Error rd;

    file_write_all(TEST_FILE, S("first content"));
    file_write_all(TEST_FILE, S("second"));

    arena_init(&arena, buf, sizeof(buf));
    rd = file_read_all_arena(TEST_FILE, &arena);
    EXPECT(holds(rd, "second"));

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

/* The error file.h gives where path cannot be opened, from the errno of the
 * C library's own fopen; ERR_OK if the fopen succeeds, which no test
 * expects. */
static Error open_error(const char* path, const char* mode) {
    errno = 0;
    FILE* f = fopen(path, mode);
    const int e = errno;
    if (f != NULL) {
        (void)fclose(f);
        (void)remove(path);
        return ERR_OK;
    }
#if defined(ENOENT)
    if (e == ENOENT) { return ERR_NOT_FOUND; }
#endif
    (void)e;
    return ERR_IO_FAILED;
}

TEST(write_missing_dir) {
    const Error want = open_error(TEST_NO_DIR, "wb");
    result_usize_Error r = file_write_all(TEST_NO_DIR, S("x"));
    EXPECT((want != ERR_OK) && result_usize_Error_is_err(r) &&
           (result_usize_Error_unwrap_err(r) == want));
}

TEST(atomic_missing_dir) {
    const Error want = open_error(TEST_NO_DIR, "wb");
    result_usize_Error r = file_write_all_atomic(TEST_NO_DIR, S("x"));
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
    r = file_write_all(TEST_FILE, S("hello"));
    g_fclose_fails = false;
    EXPECT(result_usize_Error_is_err(r) &&
           (result_usize_Error_unwrap_err(r) == ERR_IO_FAILED));

    remove(TEST_FILE);
}

TEST(atomic_close_fails) {
    static u8 buf[256];
    Arena arena;
    result_usize_Error r;
    result_str_t_Error rd;

    r = file_write_all(TEST_ATOMIC, S("old content"));
    EXPECT(result_usize_Error_is_ok(r));

    g_fclose_fails = true;
    r = file_write_all_atomic(TEST_ATOMIC, S("new"));
    g_fclose_fails = false;
    EXPECT(result_usize_Error_is_err(r) &&
           (result_usize_Error_unwrap_err(r) == ERR_IO_FAILED));
    EXPECT(file_exists("canon_test_atomic.tmp.tmp") == false);

    arena_init(&arena, buf, sizeof(buf));
    rd = file_read_all_arena(TEST_ATOMIC, &arena);
    EXPECT(holds(rd, "old content"));

    remove(TEST_ATOMIC);
}

/* The same from the system itself, where it has a device that is always
 * full (Linux, Cygwin and FreeBSD have). */
TEST(write_full_device) {
    FILE* f = fopen("/dev/full", "wb");
    if (f != NULL) {
        result_usize_Error r;
        (void)fclose(f);
        r = file_write_all("/dev/full", S("hello"));
        EXPECT(result_usize_Error_is_err(r) &&
               (result_usize_Error_unwrap_err(r) == ERR_IO_FAILED));
    }
}

/* The move fails: the file is as it was, nothing is left at the temporary
 * name, and the error is what the errno left says (VERIFY-329). On Windows,
 * where file.h moves with MoveFileExA, atomic_target_open has it fail. */
#if !defined(_WIN32)
static bool move_fails(int left, Error with) {
    result_usize_Error r;
    g_rename_errno = left;
    g_rename_fails = true;
    r = file_write_all_atomic(TEST_ATOMIC, S("new"));
    g_rename_fails = false;
    return result_usize_Error_is_err(r) && (result_usize_Error_unwrap_err(r) == with) &&
           !file_exists("canon_test_atomic.tmp.tmp");
}

TEST(atomic_move_fails) {
    static u8 buf[64];
    Arena arena;

    (void)file_write_all(TEST_ATOMIC, S("old content"));
    EXPECT(move_fails(0, ERR_IO_FAILED));
#if defined(ENOENT)
    EXPECT(move_fails(ENOENT, ERR_NOT_FOUND));
#endif
#if defined(EACCES)
    EXPECT(move_fails(EACCES, ERR_PERMISSION));
#endif
#if defined(EPERM)
    EXPECT(move_fails(EPERM, ERR_PERMISSION));
#endif
#if defined(EIO)
    EXPECT(move_fails(EIO, ERR_IO_FAILED));
#endif

    arena_init(&arena, buf, sizeof(buf));
    EXPECT(holds(file_read_all_arena(TEST_ATOMIC, &arena), "old content"));
    remove(TEST_ATOMIC);
}
#endif

/* =========================================================================
 * A file is read to its end, whole or not at all (VERIFY-328), and is asked
 * for no size first (VERIFY-385).
 * ====================================================================== */

TEST(stream_whole_or_none) {
    static u8 buf[64];
    Arena arena;
    usize size;
    int whole = 0;
    int none = 0;

    (void)file_write_all(TEST_FILE, S("0123456789"));

    for (size = 1; size <= sizeof(buf); size++) {
        result_str_t_Error r;
        arena_init(&arena, buf, size);
        r = file_read_all_arena(TEST_FILE, &arena);
        if (result_str_t_Error_is_ok(r)) {
            EXPECT(holds(r, "0123456789"));
            whole++;
        } else {
            EXPECT(fails(r, ERR_OUT_OF_MEMORY));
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

    (void)file_write_all(TEST_FILE, S("0123456789"));

    for (before = 1; before <= 32u; before++) {
        result_str_t_Error r;
        arena_init(&arena, buf, sizeof(buf));
        EXPECT(arena_alloc(&arena, before) != NULL);
        r = file_read_all_arena(TEST_FILE, &arena);
        EXPECT(holds(r, "0123456789"));
    }

    remove(TEST_FILE);
}

/* Neither: an arena with no room at all, and a stream whose read failed. */
TEST(stream_none) {
    static u8 buf[64];
    Arena arena;
    result_str_t_Error r;

    (void)file_write_all(TEST_FILE, S("0123456789"));
    arena_init(&arena, buf, sizeof(buf));
    while (arena_alloc(&arena, 1u) != NULL) { }
    EXPECT(fails(file_read_all_arena(TEST_FILE, &arena), ERR_OUT_OF_MEMORY));

    arena_init(&arena, buf, sizeof(buf));
    g_ferror_set = true;
    r = file_read_all_arena(TEST_FILE, &arena);
    g_ferror_set = false;
    EXPECT(fails(r, ERR_IO_FAILED) && (arena_used(&arena) == 0u));
    remove(TEST_FILE);
}

/* Files that fseek and ftell answer 0 of, though they hold text: Linux's under
 * /proc, whose text was "" until VERIFY-385. Where there is one. */
TEST(read_file_without_a_size) {
    static u8 buf[8192];
    FILE* f = fopen("/proc/self/status", "rb");
    if (f != NULL) {
        Arena arena;
        result_str_t_Error r;
        (void)fclose(f);
        arena_init(&arena, buf, sizeof(buf));
        r = file_read_all_arena("/proc/self/status", &arena);
        EXPECT(result_str_t_Error_is_ok(r) && (result_str_t_Error_unwrap(r).len > 0u));
        arena_init(&arena, buf, 32);
        r = file_read_all_arena("/proc/self/status", &arena);
        EXPECT(fails(r, ERR_OUT_OF_MEMORY) && (arena_used(&arena) == 0u));
    }
}

/* A directory, which some systems open as a file: never an empty text, where
 * a read that fails is told so. Semihosting tells it as the file's end. */
TEST(read_directory) {
    static u8 buf[4096];
    Arena arena;
    result_str_t_Error r;
    arena_init(&arena, buf, sizeof(buf));
    r = file_read_all_arena(".", &arena);
#if defined(__linux__)
    EXPECT(fails(r, ERR_IO_FAILED));
#elif defined(__unix__) || defined(__APPLE__) || defined(_WIN32)
    EXPECT(result_str_t_Error_is_err(r) || (result_str_t_Error_unwrap(r).len > 0u));
#endif
    EXPECT(result_str_t_Error_is_ok(r) || (arena_used(&arena) == 0u));
}

/* More than one piece of FILE_READ_CHUNK_SIZE. */
TEST(stream_long) {
    static char content[10240];
    static u8 buf[12288];
    Arena arena;
    result_str_t_Error r;
    int i;

    for (i = 0; i < 10239; i++) { content[i] = (char)('a' + (i % 26)); }
    (void)file_write_all(TEST_FILE, S(content));

    arena_init(&arena, buf, sizeof(buf));
    r = file_read_all_arena(TEST_FILE, &arena);
    EXPECT(holds(r, content));

    /* An arena that is part of a buffer: the rest of it is left alone, where
     * the file is longer than the arena by less than a piece or by more. */
    for (i = 0; i < 4; i++) {
        static const usize room[4] = { 100u, 1024u, 5000u, 10000u };
        usize changed = 0;
        usize k;
        memset(buf, '#', sizeof(buf));
        arena_init(&arena, buf, room[i]);
        r = file_read_all_arena(TEST_FILE, &arena);
        EXPECT(fails(r, ERR_OUT_OF_MEMORY) && (arena_used(&arena) == 0u));
        for (k = room[i]; k < sizeof(buf); k++) { changed += (buf[k] != (u8)'#') ? 1u : 0u; }
        EXPECT(changed == 0u);
    }

    remove(TEST_FILE);
}

/* The temporary file cannot be opened: what stands at its name is not
 * file.h's, and stays (VERIFY-385: it was removed). */
TEST(atomic_keeps_what_it_did_not_make) {
    static u8 buf[64];
    Arena arena;
    result_usize_Error r;

    (void)file_write_all(TEST_ATOMIC, S("old content"));
    (void)file_write_all("canon_test_atomic.tmp.tmp", S("somebody else's"));
#if defined(EACCES)
    g_fopen_errno = EACCES;
#endif
    g_fopen_fails = true;
    r = file_write_all_atomic(TEST_ATOMIC, S("new"));
    g_fopen_fails = false;
    EXPECT(result_usize_Error_is_err(r));
#if defined(EACCES)
    EXPECT(result_usize_Error_is_err(r) && (result_usize_Error_unwrap_err(r) == ERR_PERMISSION));
#endif
    arena_init(&arena, buf, sizeof(buf));
    EXPECT(holds(file_read_all_arena("canon_test_atomic.tmp.tmp", &arena), "somebody else's"));
    arena_init(&arena, buf, sizeof(buf));
    EXPECT(holds(file_read_all_arena(TEST_ATOMIC, &arena), "old content"));
    remove(TEST_ATOMIC);
    remove("canon_test_atomic.tmp.tmp");
}

/* Why a file could not be read (API-003): no such file, where the C library
 * says so; and no room for it, though it is there. */
TEST(read_why) {
    static u8 buf[40];
    const Error want = open_error(TEST_NONEXIST, "rb");
    Arena arena;

    arena_init(&arena, buf, sizeof(buf));
    EXPECT((want != ERR_OK) && fails(file_read_all_arena(TEST_NONEXIST, &arena), want));

    /* 40 bytes: no room for the '\0', wherever buf is */
    (void)file_write_all(TEST_FILE, S("0123456789012345678901234567890123456789"));
    EXPECT(fails(file_read_all_arena(TEST_FILE, &arena), ERR_OUT_OF_MEMORY));
    EXPECT(arena_used(&arena) == 0u);
    (void)file_write_all(TEST_FILE, S("0123456"));
    EXPECT(holds(file_read_all_arena(TEST_FILE, &arena), "0123456"));

    remove(TEST_FILE);
}

/* An empty view, whose pointer may be NULL, writes an empty file. */
TEST(write_empty_view) {
    static u8 buf[64];
    Arena arena;
    result_str_t_Error r_text;
    result_usize_Error r = file_write_all(TEST_FILE, str_empty());

    EXPECT(result_usize_Error_is_ok(r) && (result_usize_Error_unwrap(r) == 0u));
    arena_init(&arena, buf, sizeof(buf));
    EXPECT(holds(file_read_all_arena(TEST_FILE, &arena), ""));

    /* and an empty file is read where there is room for a '\0' */
    {
        usize size;
        for (size = 1; size <= 32u; size++) {
            bool room;
            arena_init(&arena, buf, size);
            room = arena_alloc(&arena, 1u) != NULL;
            arena_init(&arena, buf, size);
            r_text = file_read_all_arena(TEST_FILE, &arena);
            EXPECT(room ? holds(r_text, "") : fails(r_text, ERR_OUT_OF_MEMORY));
        }
    }

    remove(TEST_FILE);
}

/* Texts of nothing, one character and a few: written both ways, and read. */
TEST(write_each_length) {
    static u8 buf[64];
    static const char text[] = "abcd";
    usize len;
    for (len = 0; len <= 4u; len++) {
        const char* const last = &text[4u - len];
        Arena arena;
        result_usize_Error r = file_write_all(TEST_FILE, S(last));
        EXPECT(result_usize_Error_is_ok(r) && (result_usize_Error_unwrap(r) == len));
        r = file_write_all_atomic(TEST_ATOMIC, S(last));
        EXPECT(result_usize_Error_is_ok(r) && (result_usize_Error_unwrap(r) == len));
        arena_init(&arena, buf, sizeof(buf));
        EXPECT(holds(file_read_all_arena(TEST_FILE, &arena), last));
        EXPECT(holds(file_read_all_arena(TEST_ATOMIC, &arena), last));
    }
    remove(TEST_FILE);
    remove(TEST_ATOMIC);
}

/* A C library whose fopen or rename fails and sets no errno, which C allows:
 * ERR_IO_FAILED, and not what an earlier call left there. */
#if defined(EACCES)
TEST(no_reason_given) {
    static u8 buf[64];
    Arena arena;
    result_str_t_Error rd;
    result_usize_Error one;
    result_usize_Error two;
    arena_init(&arena, buf, sizeof(buf));
    g_fopen_errno = LEFT_ALONE;
    g_fopen_fails = true;
    errno = EACCES;
    rd = file_read_all_arena(TEST_FILE, &arena);
    errno = EACCES;
    one = file_write_all(TEST_FILE, S("x"));
    errno = EACCES;
    two = file_write_all_atomic(TEST_ATOMIC, S("x"));
    g_fopen_fails = false;
    g_fopen_errno = 0;
    EXPECT(fails(rd, ERR_IO_FAILED));
    EXPECT(result_usize_Error_is_err(one) && (result_usize_Error_unwrap_err(one) == ERR_IO_FAILED));
    EXPECT(result_usize_Error_is_err(two) && (result_usize_Error_unwrap_err(two) == ERR_IO_FAILED));
#if !defined(_WIN32)
    errno = EACCES;
    EXPECT(move_fails(LEFT_ALONE, ERR_IO_FAILED));
#endif
}
#endif

/* =========================================================================
 * Entry point
 * ====================================================================== */

/* A NULL for each function that asks, by its message. */
TEST(contracts_fire) {
    static u8          buf[64];
    static Arena       arena;
    static const char* no_path;
    FILE* const        f = fopen(TEST_FILE, "wb");
    arena_init(&arena, buf, sizeof(buf));
    no_path = FIRES_NULL(const char*);
    EXPECT(f != NULL);
    EXPECT_FIRES((void)file_read_stream_(FIRES_NULL(FILE*), &arena), "file_read_stream_: f is NULL");
    EXPECT_FIRES((void)file_read_stream_(f, FIRES_NULL(Arena*)),     "file_read_stream_: arena is NULL");
    if (f != NULL) { (void)fclose(f); }
    (void)remove(TEST_FILE);
    EXPECT_FIRES((void)file_read_all_arena(no_path, &arena),         "file_read_all_arena: path is NULL");
    EXPECT_FIRES((void)file_read_all_arena(TEST_FILE, FIRES_NULL(Arena*)), "file_read_all_arena: arena is NULL");
    EXPECT_FIRES((void)file_write_all(no_path, S("x")),              "file_write_all: path is NULL");
    EXPECT_FIRES((void)file_write_all_atomic(no_path, S("x")),       "file_write_all_atomic: path is NULL");
    EXPECT_FIRES((void)file_exists(no_path),                         "file_exists: path is NULL");
}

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
    RUN(round_trip_zero_bytes);

    /* file_write_all_atomic */
    RUN(atomic_round_trip);
    RUN(atomic_replaces_existing);
    RUN(atomic_target_open);
    RUN(atomic_path_too_long);
    RUN(atomic_longest_path);

    /* Edge cases */
    RUN(overwrite);

    /* errno's cause (issue #11) */
    RUN(write_missing_dir);
    RUN(atomic_missing_dir);

    /* VERIFY-328's and VERIFY-329's: last, where a platform without rename
       has stopped */
    RUN(write_close_fails);
    RUN(atomic_close_fails);
    RUN(write_full_device);
#if !defined(_WIN32)
    RUN(atomic_move_fails);
#endif
    RUN(stream_whole_or_none);
    RUN(stream_after_allocation);
    RUN(stream_none);
    RUN(read_file_without_a_size);
    RUN(read_directory);
    RUN(stream_long);
    RUN(atomic_keeps_what_it_did_not_make);
    RUN(read_why);
    RUN(write_empty_view);
    RUN(write_each_length);
#if defined(EACCES)
    RUN(no_reason_given);
#endif
    RUN(contracts_fire);

    /* Each file that file.h opened, on each path above, it closed */
    EXPECT(g_files_open == 0);

    cleanup_test_files();

    printf("\nfile_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
