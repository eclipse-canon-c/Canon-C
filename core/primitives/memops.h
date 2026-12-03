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
 * @file memops.h
 * @brief memcpy, memmove, memset and memcmp: <string.h>'s, or in a
 *        freestanding build the environment's
 *
 * The four functions of <string.h> that memory.h, array.h, borrow.h and
 * diag.h call. In a hosted build this header is <string.h>.
 *
 * A freestanding build (CANON_FREESTANDING, contract.h) has C99's
 * freestanding headers, and no <string.h>. Its environment provides these
 * four all the same: GCC's manual requires it to ("C Language"), since the
 * compiler may call them of its own, as Clang may. They are declared here,
 * with C99's types (7.21.2.1, 7.21.2.2, 7.21.6.1, 7.21.4.1; a parameter's
 * `restrict` does not count, 6.7.5.3p15), and nothing else of <string.h>
 * is: slice.h and stringbuf.h call strlen too, and include <string.h>
 * (README, "Freestanding"; VERIFY-177). The declarations are Rule 21.2's
 * deviation MISRA-DEV-028.
 */
#ifndef CANON_CORE_PRIMITIVES_MEMOPS_H
#define CANON_CORE_PRIMITIVES_MEMOPS_H

#ifdef CANON_FREESTANDING
#include <stddef.h>   /* size_t */
#else
#include <string.h>
#endif

#ifdef CANON_FREESTANDING
void* memcpy(void* s1, const void* s2, size_t n);
void* memmove(void* s1, const void* s2, size_t n);
void* memset(void* s, int c, size_t n);
int memcmp(const void* s1, const void* s2, size_t n);
#endif

#endif /* CANON_CORE_PRIMITIVES_MEMOPS_H */
