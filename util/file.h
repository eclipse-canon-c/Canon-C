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

#ifndef CANON_UTIL_FILE_H
#define CANON_UTIL_FILE_H

#include <stdbool.h>
/* cppcheck-suppress misra-c2012-21.6 ; MISRA-DEV-016 */
#include <stdio.h>
#include <errno.h>
#if defined(_WIN32)
    /* MoveFileExA and MOVEFILE_REPLACE_EXISTING, for
       file_write_all_atomic (VERIFY-074) */
    #include <windows.h>
#endif

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/ownership.h"
#include "core/memory.h"
#include "core/arena.h"
#include "semantics/result/result.h"
#include "semantics/error.h"
#include "util/str/str.h"

/**
 * @file util/file.h
 * @brief Safe, explicit file I/O with Result/Option error handling and arena support
 *
 * High-level file utilities emphasizing:
 * - Observable failures via Result<T,Error> and Option<T>
 * - Deterministic memory usage via arena allocation (preferred)
 * - Binary mode by default for cross-platform consistency
 * - Contracts for programming errors (NULL arguments)
 *
 * Contracts:
 * ────────────────────────────────────────────────────────────────────────────
 * - path must not be NULL — violated → contract abort
 * - arena/scratch must not be NULL — violated → contract abort
 * - content must not be NULL — violated → contract abort
 * - I/O failures (file not found, write error, arena exhausted) are data
 *   errors returned as None or Err — not contract violations
 *
 * Reading strategy:
 * ────────────────────────────────────────────────────────────────────────────
 * file_read_all_arena() uses a two-phase approach:
 *
 * Phase 1 — seek-based (fast path):
 *   Uses fseek/ftell to determine file size upfront, allocates once,
 *   reads in a single fread call.
 *
 * Phase 2 — streaming fallback (portability path):
 *   If fseek fails (pipes, sockets, exotic filesystems), falls back to
 *   incremental fread using all remaining arena space.
 *
 * Resource cleanup:
 * ────────────────────────────────────────────────────────────────────────────
 * All internal functions use explicit fclose() via a single exit point
 * (goto cleanup pattern) to guarantee file handle closure on every path,
 * including early returns. This is portable across GCC, Clang, and MSVC
 * without relying on __attribute__((cleanup)).
 *
 * Side effects:
 * ────────────────────────────────────────────────────────────────────────────
 * - File system operations (fopen, fwrite, rename, remove; MoveFileExA on
 *   Windows) modify external state
 * - file_write_all_atomic() creates and removes a temporary ".tmp" file
 * - file_exists() opens and immediately closes the file (TOCTOU advisory)
 */

/* ────────────────────────────────────────────────────────────────────────────
   Result type for write operations
   ──────────────────────────────────────────────────────────────────────────── */
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
CANON_RESULT(usize, Error)

/* ────────────────────────────────────────────────────────────────────────────
   Internal: streaming fread fallback for non-seekable streams
   ──────────────────────────────────────────────────────────────────────────── */

#ifndef FILE_READ_CHUNK_SIZE
    #define FILE_READ_CHUNK_SIZE ((usize)4096)
#endif

/**
 * @brief Reads a stream to its end into arena using a single contiguous allocation
 *
 * @param f     Open FILE* in binary read mode (must not be NULL — contract)
 * @param arena Arena with sufficient remaining space (must not be NULL — contract)
 * @return Some(char*) on success, None on error or insufficient arena space:
 *         a stream longer than what is left of the arena is not cut short.
 *         On None no space of the arena is used
 *
 * @remark Internal — use file_read_all_arena() instead.
 * @remark Does NOT close f — caller is responsible for fclose.
 */
static inline option_charp file_read_stream_(
    borrowed(FILE*)  f,
    borrowed(Arena*) arena)
{
    require_msg(f     != NULL, "file_read_stream_: f is NULL");
    require_msg(arena != NULL, "file_read_stream_: arena is NULL");

    ArenaMark mark = arena_mark(arena);

    /* The '\0' first: arena_alloc may pad before it, so what is left after
       it, not before, is the room for the stream (VERIFY-328). */
    if (!arena_alloc(arena, 1u)) { return option_charp_none(); }
    usize usable = arena_remaining(arena);
    arena_reset_to(arena, mark);

    char* base = (char*)arena_alloc(arena, usable + 1u);
    if (!base) { return option_charp_none(); }

    usize total = 0;
    bool  more  = false;

    while (total < usable) {
        usize chunk = usable - total;
        if (chunk > FILE_READ_CHUNK_SIZE) { chunk = FILE_READ_CHUNK_SIZE; }

        usize n = fread(base + total, 1, chunk, f);
        total += n;

        if (n < chunk) { break; }       /* the end, or an error: ferror, below */
    }

    /* The room is used up: is there a byte more? */
    if (total == usable) {
        char next;
        more = (fread(&next, 1, 1, f) != 0u);
    }

    arena_reset_to(arena, mark);
    if (more || (ferror(f) != 0)) { return option_charp_none(); }

    char* result = (char*)arena_alloc(arena, total + 1u);   /* base again */
    if (!result) { return option_charp_none(); }

    result[total] = '\0';
    return option_charp_some(result);
}

/* ────────────────────────────────────────────────────────────────────────────
   Reading — arena-backed (preferred, zero-heap)
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Reads entire file into arena-allocated, null-terminated buffer
 *
 * @param path  Null-terminated file path (must not be NULL — contract)
 * @param arena Valid initialized arena (must not be NULL — contract)
 * @return Some(arena-owned char*) on success, None on I/O failure, or if the
 *         whole file and its '\0' do not fit in what is left of the arena.
 *         On None no space of the arena is used
 *
 * @remark Returned pointer MUST NOT be freed — valid until arena reset
 * @remark Binary mode ("rb") — no line-ending translation
 */
static inline option_charp file_read_all_arena(
    borrowed(const char*) path,
    borrowed(Arena*)      arena)
{
    require_msg(path  != NULL, "file_read_all_arena: path is NULL");
    require_msg(arena != NULL, "file_read_all_arena: arena is NULL");

    option_charp result = option_charp_none();
    ArenaMark mark = arena_mark(arena);

    FILE* f = fopen(path, "rb");
    if (!f) { return result; }

    if (fseek(f, 0, SEEK_END) == 0) {
        long len = ftell(f);

        /* Back to the start, where ftell failed too: a file longer than a
           long can count, 2 GB on Windows, is read as a stream below. */
        if (fseek(f, 0, SEEK_SET) != 0) goto done;

        if (len >= 0) {
            if (((usize)len + 1u) < (usize)len) goto done;

            usize size = (usize)len + 1u;
            char* buf  = (char*)arena_alloc(arena, size);
            if (!buf) goto done;

            if (fread(buf, 1, (usize)len, f) != (usize)len) {
                arena_reset_to(arena, mark);
                goto done;
            }

            buf[len] = '\0';
            result = option_charp_some(buf);
            goto done;
        }
    }

    /* fseek or ftell failed: use the streaming fallback */
    result = file_read_stream_(f, arena);

done:
    (void)fclose(f);
    return result;
}
#ifndef CANON_FREESTANDING   /* no heap in a freestanding build */
/* ────────────────────────────────────────────────────────────────────────────
   Reading — heap-backed (persistent data)
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Reads entire file into heap-allocated, null-terminated buffer
 *
 * @param path    Null-terminated file path (must not be NULL — contract)
 * @param scratch Initialized arena for temporary use (must not be NULL —
 *                contract): the whole file has to fit in what is left of it,
 *                and the space is given back
 * @return Some(heap-owned char*) on success, None on failure
 *
 * @remark Caller MUST free returned string with str_free()
 * @remark Binary mode ("rb")
 */
static inline option_charp file_read_all(
    borrowed(const char*) path,
    borrowed(Arena*)      scratch)
{
    require_msg(path    != NULL, "file_read_all: path is NULL");
    require_msg(scratch != NULL, "file_read_all: scratch is NULL");

    ArenaMark mark = arena_mark(scratch);
    option_charp tmp = file_read_all_arena(path, scratch);
    if (option_charp_is_none(tmp)) { return option_charp_none(); }

    option_charp copy = str_alloc_copy(option_charp_unwrap(tmp));
    arena_reset_to(scratch, mark);
    return copy;
}
#endif /* CANON_FREESTANDING */
/* ────────────────────────────────────────────────────────────────────────────
   Writing
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief The Error for a failed fopen or rename, from the errno it left
 *
 * C99 requires neither fopen nor rename to set errno; POSIX and Windows'
 * C library do. ENOENT (a directory on the path is missing, or the file
 * to move) gives ERR_NOT_FOUND; EACCES and EPERM give ERR_PERMISSION; any
 * other value, or a C library that names none of the three, ERR_IO_FAILED
 * (issue #11; docs/design-decisions.md, API-002).
 *
 * @param e errno, read right after the call failed
 */
static inline Error file_error_from_errno_(int e) {
    Error err = ERR_IO_FAILED;
#if defined(ENOENT)
    if (e == ENOENT) { err = ERR_NOT_FOUND; }
#endif
#if defined(EACCES)
    if (e == EACCES) { err = ERR_PERMISSION; }
#endif
#if defined(EPERM)
    if (e == EPERM) { err = ERR_PERMISSION; }
#endif
    (void)e;
    return err;
}

/**
 * @brief Writes entire content to file (binary mode)
 *
 * @param path    Null-terminated file path (must not be NULL — contract)
 * @param content Null-terminated content to write (must not be NULL — contract)
 * @return Ok(bytes written) on success
 *         Err(ERR_NOT_FOUND) if the file cannot be opened because a
 *         directory on its path is missing, Err(ERR_PERMISSION) if access
 *         is denied, where errno says so (file_error_from_errno_)
 *         Err(ERR_IO_FAILED) on another open failure, or a write failure,
 *         one that only closing the file reports among them, as on a full
 *         disk: the file then holds part of content, or none
 */
static inline result_usize_Error file_write_all(
    borrowed(const char*) path,
    borrowed(const char*) content)
{
    require_msg(path    != NULL, "file_write_all: path is NULL");
    require_msg(content != NULL, "file_write_all: content is NULL");

    errno = 0;
    FILE* f = fopen(path, "wb");
    if (!f) { return result_usize_Error_err(file_error_from_errno_(errno)); }

    usize len = str_len(content);
    bool stored = (fwrite(content, 1, len, f) == len);

    /* What fwrite left in the stream's buffer is written here at the
       latest, so a full disk may show only now (VERIFY-328). */
    if (fclose(f) != 0) { stored = false; }

    if (!stored) { return result_usize_Error_err(ERR_IO_FAILED); }
    return result_usize_Error_ok(len);
}

/**
 * @brief Maximum supported file path length for atomic writes
 *
 * Override by defining FILE_MAX_PATH before including this header.
 */
#ifndef FILE_MAX_PATH
    #define FILE_MAX_PATH ((usize)512)
#endif

/**
 * @brief Atomic write: writes to temp file then renames
 *
 * Writes content to path with ".tmp" appended, then moves that file onto
 * path. On Windows, whose C library's rename() refuses a name that exists,
 * the move is MoveFileExA() with MOVEFILE_REPLACE_EXISTING (VERIFY-074),
 * which replaces the file; Microsoft does not document that move as
 * atomic. Elsewhere it is rename(), whose effect on a file that exists C
 * leaves to the implementation: POSIX systems replace the file atomically,
 * so that path names the old file or the new one throughout. If the move
 * fails (on Windows, for one, while another handle has path open without
 * delete sharing), or the temporary file cannot be written whole (on a full
 * disk, say), the temporary file is removed and path is as it was.
 * Nothing is flushed to the device: a power failure can lose the new
 * contents.
 *
 * @param path    Final file path (must not be NULL — contract)
 * @param content Null-terminated content to write (must not be NULL — contract)
 * @return Ok(bytes written) on success
 *         Err(ERR_BUFFER_TOO_SMALL) if path is too long for temp buffer
 *         file_write_all's error, writing the temporary file
 *         Err(ERR_NOT_FOUND) or Err(ERR_PERMISSION) where errno gives the
 *         move's failure so (file_error_from_errno_), else Err(ERR_IO_FAILED);
 *         on Windows, whose MoveFileExA reports through GetLastError and not
 *         errno, a failed move is Err(ERR_IO_FAILED)
 */
static inline result_usize_Error file_write_all_atomic(
    borrowed(const char*) path,
    borrowed(const char*) content)
{
    require_msg(path    != NULL, "file_write_all_atomic: path is NULL");
    require_msg(content != NULL, "file_write_all_atomic: content is NULL");

    char tmp[FILE_MAX_PATH];
    usize path_len = str_len(path);

    if ((path_len + 5u) > FILE_MAX_PATH) { return result_usize_Error_err(ERR_BUFFER_TOO_SMALL); }

    mem_copy(tmp, path, path_len);
    mem_copy(tmp + path_len, ".tmp", 5);

    result_usize_Error r = file_write_all(tmp, content);
    if (result_usize_Error_is_err(r)) {
        (void)remove(tmp);
        return r;
    }

#if defined(_WIN32)
    /* The temporary file is in path's directory, so on its volume: no
       MOVEFILE_COPY_ALLOWED. */
    if (MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING) == 0) {
        (void)remove(tmp);
        return result_usize_Error_err(ERR_IO_FAILED);
    }
#else
    errno = 0;
    if (rename(tmp, path) != 0) {
        Error err = file_error_from_errno_(errno);
        (void)remove(tmp);
        return result_usize_Error_err(err);
    }
#endif

    return r;
}

/* ────────────────────────────────────────────────────────────────────────────
   Helpers
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Checks if file exists and is readable
 *
 * @param path Null-terminated file path (must not be NULL — contract)
 * @return true if file can be opened for reading, false otherwise
 *
 * @remark Advisory only — TOCTOU risk. Do not use as a security gate.
 */
static inline bool file_exists(borrowed(const char*) path) {
    require_msg(path != NULL, "file_exists: path is NULL");
    FILE* f = fopen(path, "rb");
    if (!f) { return false; }
    (void)fclose(f);
    return true;
}

#endif /* CANON_UTIL_FILE_H */
