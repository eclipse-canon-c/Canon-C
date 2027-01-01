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
 * The five functions of <string.h> Canon-C calls: memory.h the first four,
 * array.h, borrow.h and slice.h memcmp, diag.h memcpy, and slice.h and
 * stringbuf.h strlen. In a hosted build this header is <string.h>.
 *
 * A freestanding build (CANON_FREESTANDING, contract.h) has C99's
 * freestanding headers, and no <string.h>. Its environment is to provide
 * the four, as GCC's manual requires ("C Language": the compiler may call
 * them of its own, as Clang may), and strlen, which C23 requires of a
 * freestanding implementation (clause 4). They are declared here, and
 * nothing else of <string.h> is, with C99's types (7.21.2.1, 7.21.2.2,
 * 7.21.6.1, 7.21.4.1, 7.21.6.3; a parameter's `restrict` does not count,
 * 6.7.5.3p15): Rule 21.2's deviation MISRA-DEV-028 (README, "Freestanding").
 *
 * What a caller gives them:
 * ────────────────────────────────────────────────────────────────────────────
 * - Valid pointers, with n == 0 too: a null pointer is an invalid
 *   argument (C99 7.1.4p1), and where n is 0 the pointers are to be valid
 *   all the same (7.21.1p2).
 * - n bytes at each pointer: writable at the destination of memcpy,
 *   memmove and memset, readable at the source and at both of memcmp's;
 *   for strlen, a string, its null character within the object (7.1.1p1).
 * - For memcpy, objects that do not overlap: a copy between overlapping
 *   objects is undefined (7.21.2.1p2). memmove copies as if through a
 *   temporary array (7.21.2.2p2).
 *
 * memory.h's wrappers keep these for their callers: each returns before
 * the call where a pointer is NULL or the size 0, each that calls memcpy
 * checks with require_msg that the regions do not overlap, and their ACSL
 * contracts require the bytes valid. The other callers' contracts ask of
 * their own callers what their calls need.
 *
 * Formal verification:
 * ────────────────────────────────────────────────────────────────────────────
 * This header has no ACSL of its own. Frama-C preprocesses with its own
 * libc's headers, so that <string.h> here is Frama-C's, whose
 * specifications of the five WP trusts and holds each call to, a goal for
 * each precondition. Those it leaves unproved are pinned by name in their
 * proof jobs: memcmp's that no byte compared holds a dangling address, a
 * predicate WP does not implement, at its nine callers
 * (docs/verification.md, "Past memcmp's call"), and two of array.h's, its
 * elements read as bytes (VERIFY-052). CBMC runs tools/cbmc/'s harnesses
 * through its own models of the functions. CPAchecker runs memory.h's and
 * slice.h's, held to what its predicate analysis answers where it is told to
 * handle memcpy: cpa.predicate.enableMemoryAssignmentFunctions=true (VERIFY-245).
 * 2 · Platforms' job freestanding holds each header a freestanding build
 * can use to calling these five, and the compiler's helpers it pins
 * (tools/freestanding/).
 *
 * Why the standard functions, not __builtin_memcpy:
 * ────────────────────────────────────────────────────────────────────────────
 * GCC recognises memcpy, memset, memcmp and strlen as built-in functions
 * unless -fno-builtin (its manual, "Builtins for C Library Functions"),
 * and Clang does too: a call by the standard name is expanded inline where
 * the compiler can, and is otherwise a call of the library's function, as
 * one of __builtin_memcpy is ("a call to the library function is
 * emitted"). The __builtin_ names would gain nothing in a hosted build,
 * and would not spare a freestanding environment the four. They are GNU
 * extensions, not ISO C (MISRA C:2012 Rule 1.2, advisory), which a C99
 * compiler need not accept; and what the tools above verify is the
 * standard functions' calls. -ffreestanding implies -fno-builtin (GCC's
 * manual, "C Dialect Options"): there each call is a call of the
 * environment's function.
 */
#ifndef CANON_CORE_PRIMITIVES_MEMOPS_H
#define CANON_CORE_PRIMITIVES_MEMOPS_H

#ifdef CANON_FREESTANDING
#include <stddef.h>   /* size_t */
#else
#include <string.h>
#endif

#ifdef CANON_FREESTANDING
#ifdef __cplusplus
extern "C" {   /* the environment's are C functions, for a C++ caller too (VERIFY-335) */
#endif
void* memcpy(void* s1, const void* s2, size_t n);
void* memmove(void* s1, const void* s2, size_t n);
void* memset(void* s, int c, size_t n);
int memcmp(const void* s1, const void* s2, size_t n);
size_t strlen(const char* s);
#ifdef __cplusplus
}
#endif
#endif

#endif /* CANON_CORE_PRIMITIVES_MEMOPS_H */
