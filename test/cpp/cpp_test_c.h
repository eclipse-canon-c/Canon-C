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
 * @file cpp_test_c.h
 * @brief What the C file and the C++ file of cpp_test share (VERIFY-335)
 *
 * The two files give each other values of Canon-C's types, as arguments and
 * as results, in both directions. That works only where a type has one
 * layout in both languages and is passed one way, which is what a program
 * with files in both relies on.
 */
#ifndef CANON_TEST_CPP_TEST_C_H
#define CANON_TEST_CPP_TEST_C_H

#include "core/arena.h"
#include "core/ownership.h"
#include "core/slice.h"
#include "data/convenience/dynvec.h"
#include "data/range.h"
#include "semantics/borrow.h"
#include "semantics/error.h"
#include "semantics/option/option.h"
#include "semantics/result/result.h"
#include "util/log/log.h"

typedef struct { int x; int y; } Point;
typedef struct { f64 a; f64 b; f64 c; } Triple;   /* too large for registers on most targets */
typedef enum { COLOR_RED = 1, COLOR_GREEN = 2, COLOR_BLUE = 3 } Color;

CANON_OPTION(int)
CANON_OPTION(f64)
CANON_OPTION(Point)
CANON_OPTION(Triple)
CANON_OPTION(Color)
CANON_RESULT(Point, Error)
#ifndef CANON_RESULT_BOOL_ERROR_DEFINED
#define CANON_RESULT_BOOL_ERROR_DEFINED
CANON_RESULT(_Bool, Error)
#endif
DEFINE_SLICE(Point)
DEFINE_OWNED(Point)
DEFINE_DYNVEC(Point)   /* made here and not called: no compiler may call it unused (VERIFY-336) */

/* A type's size and the offset of its last member, as one language has them. */
typedef struct { usize size; usize last; } Layout;
enum { LAYOUTS = 19 };

static inline usize layouts_here(Layout out[LAYOUTS])
{
    usize n = 0;
#define LAYOUT_OF(type, member) \
    do { out[n].size = sizeof(type); out[n].last = offsetof(type, member); n++; } while (0)
    LAYOUT_OF(option_int, value);
    LAYOUT_OF(option_f64, value);
    LAYOUT_OF(option_isize, value);
    LAYOUT_OF(option_Point, value);
    LAYOUT_OF(option_Triple, value);
    LAYOUT_OF(option_Color, value);
    LAYOUT_OF(result_Point_Error, val);
    LAYOUT_OF(result__Bool_Error, val);
    LAYOUT_OF(bytes_t, len);
    LAYOUT_OF(cbytes_t, len);
    LAYOUT_OF(str_t, len);
    LAYOUT_OF(slice_Point, len);
    LAYOUT_OF(range, step);
    LAYOUT_OF(owned_Point, ptr);
    LAYOUT_OF(borrowed_bytes, source);
    LAYOUT_OF(Arena, padding_accum);
#undef LAYOUT_OF
    out[n].size = sizeof(Color); out[n].last = 0; n++;   /* an enum's size is the compiler's choice */
    out[n].size = sizeof(Error); out[n].last = 0; n++;
    out[n].size = sizeof(log_level); out[n].last = 0; n++;
    return n;
}

#ifdef __cplusplus
extern "C" {
#endif

/* Defined in cpp_test_c.c, called by cpp_test.cpp. */
usize              c_layouts(Layout out[LAYOUTS]);
option_int         c_option_int(option_int o);            /* Some(v) as Some(v + 1) */
option_f64         c_option_f64(option_f64 o);            /* Some(v) as Some(2v)    */
option_Point       c_option_point(option_Point o);        /* x and y exchanged      */
option_Triple      c_option_triple(option_Triple o);      /* a and c exchanged      */
option_Color       c_option_color(option_Color o);        /* red as blue            */
result_Point_Error c_result_point(result_Point_Error r);  /* x and y exchanged      */
result__Bool_Error c_result_bool(result__Bool_Error r);   /* Ok(b) as Ok(!b)        */
str_t              c_str(str_t s);                        /* without its first char */
cbytes_t           c_bytes(bytes_t b);                    /* without its first byte */
slice_Point        c_slice(slice_Point s);                /* without its first      */
range              c_range(range r);                      /* one step on            */
Point*             c_owned(owned_Point o);                /* what it holds          */
void*              c_arena_take(Arena* arena, usize size);
bool               c_contract_that_fails(int value);      /* true once c_come_back() */
void               c_come_back(void);                     /* for its handler to call  */

/* Defined in cpp_test.cpp, called by cpp_test_c.c: each does what the c_
 * function of its name does. */
option_int         cpp_option_int(option_int o);
option_f64         cpp_option_f64(option_f64 o);
option_Point       cpp_option_point(option_Point o);
option_Triple      cpp_option_triple(option_Triple o);
option_Color       cpp_option_color(option_Color o);
result_Point_Error cpp_result_point(result_Point_Error r);
result__Bool_Error cpp_result_bool(result__Bool_Error r);
str_t              cpp_str(str_t s);
range              cpp_range(range r);

/* C's half of the test: how many of its calls of cpp_ functions went wrong. */
int                c_calls_cpp(void);

#ifdef __cplusplus
}
#endif

#endif /* CANON_TEST_CPP_TEST_C_H */
