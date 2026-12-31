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

/* util/file.h, with its calls of fopen, fclose, ferror and rename going
 * through the functions below, so that file_test.c can have one of them fail
 * on any platform as it does where a file may not be written (fopen), a disk
 * is full (fclose), a read failed (ferror) (VERIFY-328), or a file cannot be
 * moved (rename, which file.h does not call on Windows) (VERIFY-329), and can
 * count the files left open (VERIFY-385). Each calls the C library's; all
 * switched off, as they start, they change nothing. The names are given back
 * after file.h: the tests' own calls are the C library's. */
#ifndef CANON_TEST_SUPPORT_FILE_FAILURES_H
#define CANON_TEST_SUPPORT_FILE_FAILURES_H

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>

static bool g_fopen_fails  = false;
static int  g_fopen_errno  = 0;       /* what an fopen that fails leaves; LEFT_ALONE: what there was */
#define LEFT_ALONE (-1)
static int  g_files_open   = 0;       /* opened by file.h, and not closed */
static bool g_fclose_fails = false;   /* the file is closed, and EOF returned */
static bool g_ferror_set   = false;   /* as after a read that failed */

static FILE* failing_fopen(const char* path, const char* mode) {
    FILE* f = NULL;
    if (g_fopen_fails) {
        if (g_fopen_errno != LEFT_ALONE) { errno = g_fopen_errno; }
        return NULL;
    }
    f = fopen(path, mode);
    if (f != NULL) { g_files_open++; }
    return f;
}

static int failing_fclose(FILE* f) {
    const int r = fclose(f);
    g_files_open--;
    return g_fclose_fails ? EOF : r;
}

static int failing_ferror(FILE* f) {
    return g_ferror_set ? 1 : ferror(f);
}

#if !defined(_WIN32)
static bool g_rename_fails = false;
static int  g_rename_errno = 0;       /* what a rename that fails leaves */

static int failing_rename(const char* from, const char* to) {
    if (g_rename_fails) {
        if (g_rename_errno != LEFT_ALONE) { errno = g_rename_errno; }
        return -1;
    }
    return rename(from, to);
}
#endif

/* A C library may have any of them as a macro too (C99 7.1.4), ferror
 * most often. */
#undef fopen
#undef fclose
#undef ferror
#define fopen  failing_fopen
#define fclose failing_fclose
#define ferror failing_ferror
#if !defined(_WIN32)
#undef rename
#define rename failing_rename
#endif
#include "util/file.h"
#undef fopen
#undef fclose
#undef ferror
#if !defined(_WIN32)
#undef rename
#endif

#endif /* CANON_TEST_SUPPORT_FILE_FAILURES_H */
