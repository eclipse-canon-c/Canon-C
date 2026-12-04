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
 * @brief memcpy, memmove, memset, memcmp and strlen: <string.h>'s, or in
 *        a freestanding build the environment's
 *
 * The five functions of <string.h> Canon-C calls: memory.h, array.h,
 * borrow.h and diag.h the first four, slice.h and stringbuf.h strlen. In a
 * hosted build this header is <string.h>.
 *
 * A freestanding build (CANON_FREESTANDING, contract.h) has C99's
 * freestanding headers, and no <string.h>. Its environment is to provide
 * the four, as GCC's manual requires ("C Language": the compiler may call
 * them of its own, as Clang may), and strlen, which C23 requires of a
 * freestanding implementation (clause 4). They are declared here, and
 * nothing else of <string.h> is, with C99's types (7.21.2.1, 7.21.2.2,
 * 7.21.6.1, 7.21.4.1, 7.21.6.3; a parameter's `restrict` does not count,
 * 6.7.5.3p15): Rule 21.2's deviation MISRA-DEV-028 (README, "Freestanding").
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
size_t strlen(const char* s);
#endif

#endif /* CANON_CORE_PRIMITIVES_MEMOPS_H */
