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

/* util/file.h, with its calls of fclose, fseek, ftell and ferror going
 * through the four functions below, so that file_test.c can have one of them
 * fail on any platform as it does where a disk is full (fclose), a stream
 * cannot be positioned (fseek), a file is longer than a long can count
 * (ftell), or a read failed (ferror) (VERIFY-328). Each calls the C
 * library's; all switched off, as they start, they change nothing. The names
 * are given back after file.h: the tests' own calls are the C library's. */
#ifndef CANON_TEST_SUPPORT_FILE_FAILURES_H
#define CANON_TEST_SUPPORT_FILE_FAILURES_H

#include <stdbool.h>
#include <stdio.h>

static bool g_fclose_fails = false;   /* the file is closed, and EOF returned */
static bool g_fseek_fails  = false;
static bool g_ftell_fails  = false;
static long g_ftell_more   = 0;       /* what ftell's answer is off by */
static bool g_ferror_set   = false;   /* as after a read that failed */

static int failing_fclose(FILE* f) {
    const int r = fclose(f);
    return g_fclose_fails ? EOF : r;
}

static int failing_fseek(FILE* f, long offset, int from) {
    return g_fseek_fails ? -1 : fseek(f, offset, from);
}

static long failing_ftell(FILE* f) {
    return g_ftell_fails ? -1L : (ftell(f) + g_ftell_more);
}

static int failing_ferror(FILE* f) {
    return g_ferror_set ? 1 : ferror(f);
}

/* A C library may have any of them as a macro too (C99 7.1.4), ferror
 * most often. */
#undef fclose
#undef fseek
#undef ftell
#undef ferror
#define fclose failing_fclose
#define fseek  failing_fseek
#define ftell  failing_ftell
#define ferror failing_ferror
#include "util/file.h"
#undef fclose
#undef fseek
#undef ftell
#undef ferror

#endif /* CANON_TEST_SUPPORT_FILE_FAILURES_H */
