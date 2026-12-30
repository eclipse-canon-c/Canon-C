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
#include "core/slice.h"
#include "core/arena.h"
#include "semantics/result/result.h"
#include "semantics/error.h"

/**
 * @file util/file.h
 * @brief Safe, explicit file I/O with Result error handling and arena support
 *
 * High-level file utilities emphasizing:
 * - Observable failures via Result<T,Error>: what failed, not only that it did
 * - Texts with their length, str_t, read and written: a zero byte is a byte
 *   like another (API-003)
 * - Deterministic memory usage via arena allocation, and no heap
 * - Binary mode by default for cross-platform consistency
 * - Contracts for programming errors (NULL arguments)
 *
 * Contracts:
 * ────────────────────────────────────────────────────────────────────────────
 * - path must not be NULL — violated → contract abort
 * - arena must not be NULL — violated → contract abort
 * - I/O failures (file not found, write error, arena exhausted) are data
 *   errors returned as Err — not contract violations
 *
 * Reading strategy:
 * ────────────────────────────────────────────────────────────────────────────
 * file_read_all_arena() reads from the start to the end, into the arena's
 * remaining space, and then keeps the bytes it read. It asks for no size
 * first: C promises none of a binary file, and what fseek and ftell answer is
 * wrong of a pipe, of the files of /proc and /sys, of one that is growing, and
 * of a directory (until VERIFY-385 they were asked, and /proc/meminfo read as
 * an empty text).
 *
 * Resource cleanup:
 * ────────────────────────────────────────────────────────────────────────────
 * The function that opens a file closes it, once, on its one path from
 * fopen to its return; what may fail in between is in a function of its
 * own. This is portable across GCC, Clang, and MSVC without relying on
 * __attribute__((cleanup)).
 *
 * Side effects:
 * ────────────────────────────────────────────────────────────────────────────
 * - File system operations (fopen, fwrite, rename, remove; MoveFileExA on
 *   Windows) modify external state
 * - file_write_all_atomic() writes a temporary file, path with ".tmp" appended,
 *   over whatever stands there
 * - file_exists() opens and immediately closes the file (TOCTOU advisory)
 */

/* ────────────────────────────────────────────────────────────────────────────
   Result types: a file's text, and how much was written

   Each under a guard, shared with util/str/intern.h and
   util/str/str_split.h: a program that makes one itself first defines its
   guard too.
   ──────────────────────────────────────────────────────────────────────────── */
#ifndef CANON_RESULT_STR_T_ERROR_DEFINED
#define CANON_RESULT_STR_T_ERROR_DEFINED
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
CANON_RESULT(str_t, Error)
#endif

#ifndef CANON_RESULT_USIZE_ERROR_DEFINED
#define CANON_RESULT_USIZE_ERROR_DEFINED
/* cppcheck-suppress misra-c2012-19.2 ; MISRA-DEV-014 */
CANON_RESULT(usize, Error)
#endif

/* ────────────────────────────────────────────────────────────────────────────
   Internal: the errno a failed call left
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief The Error for a failed fopen or rename, from the errno it left
 *
 * C99 requires neither fopen nor rename to set errno; POSIX and Windows'
 * C library do. ENOENT (the file to read or to move, or a directory on the
 * path, is missing) gives ERR_NOT_FOUND; EACCES and EPERM ERR_PERMISSION; any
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

/* ────────────────────────────────────────────────────────────────────────────
   Internal: reading an open file
   ──────────────────────────────────────────────────────────────────────────── */

#ifndef FILE_READ_CHUNK_SIZE
    #define FILE_READ_CHUNK_SIZE ((usize)4096)
#endif

/**
 * @brief Reads a stream to its end into arena using a single contiguous allocation
 *
 * @param f     Open FILE* in binary read mode (must not be NULL — contract)
 * @param arena Arena with sufficient remaining space (must not be NULL — contract)
 * @return Ok(text), a '\0' after it, or
 *         Err(ERR_OUT_OF_MEMORY) if the stream is longer than what is left of
 *         the arena: it is not cut short
 *         Err(ERR_IO_FAILED) if a read failed.
 *         On Err no space of the arena is used
 *
 * @remark Internal — use file_read_all_arena() instead.
 * @remark Does NOT close f — caller is responsible for fclose.
 */
static inline result_str_t_Error file_read_stream_(
    FILE*  f,
    Arena* arena)
{
    require_msg(f     != NULL, "file_read_stream_: f is NULL");
    require_msg(arena != NULL, "file_read_stream_: arena is NULL");

    ArenaMark mark = arena_mark(arena);

    /* The '\0' first: arena_alloc may pad before it, so what is left after
       it, not before, is the room for the stream (VERIFY-328). */
    if (!arena_alloc(arena, 1u)) { return result_str_t_Error_err(ERR_OUT_OF_MEMORY); }
    usize usable = arena_remaining(arena);
    arena_reset_to(arena, mark);

    char* base = (char*)arena_alloc(arena, usable + 1u);
    if (!base) { return result_str_t_Error_err(ERR_OUT_OF_MEMORY); }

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
    if (ferror(f) != 0) { return result_str_t_Error_err(ERR_IO_FAILED); }
    if (more)           { return result_str_t_Error_err(ERR_OUT_OF_MEMORY); }

    char* text = (char*)arena_alloc(arena, total + 1u);     /* base again */
    if (!text) { return result_str_t_Error_err(ERR_OUT_OF_MEMORY); }

    text[total] = '\0';
    return result_str_t_Error_ok(str_from(text, total));
}

/* ────────────────────────────────────────────────────────────────────────────
   Reading — arena-backed, zero-heap
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Reads entire file into arena
 *
 * @param path  Null-terminated file path (must not be NULL — contract)
 * @param arena Valid initialized arena (must not be NULL — contract)
 * @return Ok(text): the whole file with its length, in the arena, zero bytes
 *         and all. A '\0' follows it, so its ptr is a C string too, where the
 *         file holds no zero byte.
 *         Err(ERR_NOT_FOUND) if there is no such file, Err(ERR_PERMISSION) if
 *         it may not be read, where errno says so (file_error_from_errno_)
 *         Err(ERR_OUT_OF_MEMORY) if the file and its '\0' do not fit in what
 *         is left of the arena
 *         Err(ERR_IO_FAILED) if it cannot be opened for another reason, or a
 *         read fails, as a directory's does where it can be opened. Through
 *         semihosting no read is told to have failed: the text ends there.
 *         On Err no space of the arena is used, though bytes of its free space
 *         may have been written
 *
 * @remark The text MUST NOT be freed — valid until arena reset
 * @remark Binary mode ("rb") — no line-ending translation
 */
static inline result_str_t_Error file_read_all_arena(
    borrowed(const char*) path,
    borrowed(Arena*)      arena)
{
    require_msg(path  != NULL, "file_read_all_arena: path is NULL");
    require_msg(arena != NULL, "file_read_all_arena: arena is NULL");

    errno = 0;  /* read after a failed fopen */
    FILE* f = fopen(path, "rb");
    if (!f) { return result_str_t_Error_err(file_error_from_errno_(errno)); }

    result_str_t_Error r = file_read_stream_(f, arena);
    (void)fclose(f);    /* opened to read: nothing is left to store */
    return r;
}

/* ────────────────────────────────────────────────────────────────────────────
   Writing
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Writes a text to a file just opened, and closes it
 *
 * @param f       FILE* open for writing in binary mode; closed on return
 * @param content Text to write, zero bytes and all
 * @return true if all of it was stored
 *
 * @remark Internal — use file_write_all() or file_write_all_atomic() instead.
 */
static inline bool file_store_(FILE* f, str_t content) {
    /* An empty view may have no pointer: nothing is asked of fwrite */
    bool stored = true;
    if (content.len > 0u) {
        stored = (fwrite(content.ptr, 1, content.len, f) == content.len);
    }

    /* What fwrite left in the stream's buffer is written here at the
       latest, so a full disk may show only now (VERIFY-328). */
    if (fclose(f) != 0) { stored = false; }
    return stored;
}

/**
 * @brief Writes a text to file (overwrites if exists)
 *
 * Creates or truncates file, writes content, closes handle.
 *
 * A new file's permissions are the system's choice, as fopen has no say in
 * them: on POSIX, reading and writing for everybody, less the process's
 * umask. A program that writes a secret sets its umask first.
 *
 * @param path    Null-terminated file path (must not be NULL — contract)
 * @param content Text to write, zero bytes and all; str_from_cstr() makes one
 *                of a C string
 * @return Ok(bytes written), content's length, on success
 *         Err(ERR_NOT_FOUND) if the file cannot be opened because a
 *         directory on its path is missing, Err(ERR_PERMISSION) if access
 *         is denied, where errno says so (file_error_from_errno_)
 *         Err(ERR_IO_FAILED) on another open failure, or a write failure,
 *         one that only closing the file reports among them, as on a full
 *         disk: the file then holds part of content, or none
 */
static inline result_usize_Error file_write_all(
    borrowed(const char*) path,
    str_t                 content)
{
    require_msg(path != NULL, "file_write_all: path is NULL");

    errno = 0;  /* read after a failed fopen */
    FILE* f = fopen(path, "wb");
    if (!f) { return result_usize_Error_err(file_error_from_errno_(errno)); }

    if (!file_store_(f, content)) { return result_usize_Error_err(ERR_IO_FAILED); }
    return result_usize_Error_ok(content.len);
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
 * disk, say), the temporary file is removed and path is as it was. If it
 * cannot be opened, nothing is removed: what stands there was not made here
 * (until VERIFY-385 a read-only file of yours of that name was deleted).
 * Nothing is flushed to the device: a power failure can lose the new
 * contents. path then has the temporary file's permissions, a new
 * file's (file_write_all), and not those it had.
 *
 * @warning Path with ".tmp" appended is this function's: a file of that name is
 *          overwritten and moved, one that an earlier call left when the power
 *          failed among them, and through a symbolic link of that name the file
 *          it points to is. So keep nothing of your own there, write path from
 *          one thread at a time, and use a directory in which nobody untrusted
 *          can make files.
 *
 * @param path    Final file path (must not be NULL — contract)
 * @param content Text to write, as file_write_all's
 * @return Ok(bytes written), content's length, on success
 *         Err(ERR_BUFFER_TOO_SMALL) if path is too long for temp buffer
 *         file_write_all's error, opening or writing the temporary file
 *         Err(ERR_NOT_FOUND) or Err(ERR_PERMISSION) where errno gives the
 *         move's failure so (file_error_from_errno_), else Err(ERR_IO_FAILED);
 *         on Windows, whose MoveFileExA reports through GetLastError and not
 *         errno, a failed move is Err(ERR_IO_FAILED)
 */
static inline result_usize_Error file_write_all_atomic(
    borrowed(const char*) path,
    str_t                 content)
{
    require_msg(path != NULL, "file_write_all_atomic: path is NULL");

    char tmp[FILE_MAX_PATH];
    const usize path_len = str_from_cstr(path).len;

    if ((path_len + 5u) > FILE_MAX_PATH) { return result_usize_Error_err(ERR_BUFFER_TOO_SMALL); }

    mem_copy(tmp, path, path_len);
    mem_copy(tmp + path_len, ".tmp", 5);
    tmp[FILE_MAX_PATH - 1u] = '\0';     /* the text ends before it, or here: said
                                           for an analyzer that follows no copy */

    errno = 0;  /* read after a failed fopen */
    FILE* f = fopen(tmp, "wb");
    if (!f) { return result_usize_Error_err(file_error_from_errno_(errno)); }
    if (!file_store_(f, content)) {
        (void)remove(tmp);
        return result_usize_Error_err(ERR_IO_FAILED);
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

    return result_usize_Error_ok(content.len);
}

/* ────────────────────────────────────────────────────────────────────────────
   Helpers
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief Checks if file exists and is readable
 *
 * @param path Null-terminated file path (must not be NULL — contract)
 * @return true if file can be opened for reading, false otherwise. A directory
 *         can, on POSIX systems, though nothing can be read from it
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
