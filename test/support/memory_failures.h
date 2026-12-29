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

/* malloc and realloc as a test says: each the C library's, or one that has
 * no memory; and a realloc that gives another block where the C library's
 * may keep the one it has (VERIFY-382). A test gives the library these in
 * the C library's place, by two macros around the header, or around the
 * macro that makes the functions, whose body reads the names where it is
 * used:
 *
 *   #define malloc(size)       g_malloc(size)
 *   #define realloc(old, size) g_realloc(old, size)
 *   #include "data/convenience/dynstring.h"
 *   #undef malloc
 *   #undef realloc
 *
 * and says which it wants: g_malloc = no_memory. They start as the C
 * library's. Pointers to functions, not functions that read a flag: GCC's
 * analyzer and Clang's then know what malloc is, as without this file. */
#ifndef CANON_TEST_SUPPORT_MEMORY_FAILURES_H
#define CANON_TEST_SUPPORT_MEMORY_FAILURES_H

#include <stdlib.h>
#include <string.h>

static inline void* some_memory(size_t size) { return malloc(size); }
static inline void* no_memory(size_t size)   { (void)size; return NULL; }

static inline void* any_block(void* old, size_t size) { return realloc(old, size); }
static inline void* no_block(void* old, size_t size)  { (void)old; (void)size; return NULL; }

/* The block it has, while that has room: a new one has 1024 bytes over. */
static inline void* same_block(void* old, size_t size) {
    return (old == NULL) ? malloc(size + 1024u) : old;
}

/* For a shrink: the old block holds SIZE bytes. */
static inline void* another_block(void* old, size_t size) {
    void* moved = malloc(size);
    if ((moved != NULL) && (old != NULL)) {
        memcpy(moved, old, size);
        free(old);
    }
    return moved;
}

static void* (*g_malloc)(size_t size)              = some_memory;
static void* (*g_realloc)(void* old, size_t size)  = any_block;

#endif /* CANON_TEST_SUPPORT_MEMORY_FAILURES_H */
