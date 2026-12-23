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

/* The C side of cpp_test (VERIFY-335): C99, compiled by the C compiler and
 * linked with cpp_test.cpp. cpp_test_c.h says what each function does. */
#include "test/cpp/cpp_test_c.h"
#include "data/vec/vec_defn.h"

#include <setjmp.h>

/* External: cpp_test.cpp declares it, with DECLARE_VEC(Point). */
DEFINE_VEC(, Point)

usize c_layouts(Layout out[LAYOUTS]) { return layouts_here(out); }

static Point exchanged(Point p)
{
    Point q;
    q.x = p.y;
    q.y = p.x;
    return q;
}

option_int c_option_int(option_int o)
{
    return option_int_is_some(o) ? option_int_some(option_int_unwrap(o) + 1) : option_int_none();
}

option_f64 c_option_f64(option_f64 o)
{
    return option_f64_is_some(o) ? option_f64_some(option_f64_unwrap(o) * 2.0) : option_f64_none();
}

option_Point c_option_point(option_Point o)
{
    return option_Point_is_some(o) ? option_Point_some(exchanged(option_Point_unwrap(o))) : option_Point_none();
}

option_Triple c_option_triple(option_Triple o)
{
    if (option_Triple_is_some(o)) {
        const Triple t = option_Triple_unwrap(o);
        Triple u;
        u.a = t.c;
        u.b = t.b;
        u.c = t.a;
        return option_Triple_some(u);
    }
    return option_Triple_none();
}

option_Color c_option_color(option_Color o)
{
    return (option_Color_unwrap_or(o, COLOR_GREEN) == COLOR_RED) ? option_Color_some(COLOR_BLUE) : o;
}

result_Point_Error c_result_point(result_Point_Error r)
{
    return result_Point_Error_is_ok(r) ? result_Point_Error_ok(exchanged(result_Point_Error_unwrap(r))) : r;
}

result__Bool_Error c_result_bool(result__Bool_Error r)
{
    return result__Bool_Error_is_ok(r) ? result__Bool_Error_ok(!result__Bool_Error_unwrap(r)) : r;
}

str_t       c_str(str_t s)         { return str_skip(s, 1u); }
cbytes_t    c_bytes(bytes_t b)     { return bytes_as_const(bytes_skip(b, 1u)); }
slice_Point c_slice(slice_Point s) { return slice_Point_skip(s, 1u); }

range c_range(range r)
{
    (void)range_next(&r);
    return r;
}

Point* c_owned(owned_Point o)                       { return owned_Point_unwrap(&o); }
void*  c_arena_take(Arena* arena, usize size)       { return arena_alloc(arena, size); }

/* The setjmp is here, in C: Visual C++ warns of one in a C++ file (C4611). */
static jmp_buf g_back;

bool c_contract_that_fails(int value)
{
    (void)value;   /* nothing reads it under CANON_NO_REQUIRE */
    if (setjmp(g_back) != 0) { return true; }
    require_msg(value == 0, "the C file's contract");
    return false;
}

void c_come_back(void) { longjmp(g_back, 1); }

int c_calls_cpp(void)
{
    int wrong = 0;
    Point p;
    Triple t;
    range r = range_upto(3);

    p.x = 3;
    p.y = 4;
    t.a = 1.0;
    t.b = 2.0;
    t.c = 3.0;

#define WRONG_UNLESS(cond) do { if (!(cond)) { wrong++; } } while (0)
    WRONG_UNLESS(option_int_unwrap_or(cpp_option_int(option_int_some(41)), 0) == 42);
    WRONG_UNLESS(option_int_is_none(cpp_option_int(option_int_none())));
    WRONG_UNLESS(option_f64_unwrap_or(cpp_option_f64(option_f64_some(1.5)), 0.0) == 3.0);
    p = option_Point_unwrap_or(cpp_option_point(option_Point_some(p)), p);
    WRONG_UNLESS(p.x == 4 && p.y == 3);
    WRONG_UNLESS(option_Point_is_none(cpp_option_point(option_Point_none())));
    t = option_Triple_unwrap_or(cpp_option_triple(option_Triple_some(t)), t);
    WRONG_UNLESS(t.a == 3.0 && t.b == 2.0 && t.c == 1.0);
    WRONG_UNLESS(option_Color_unwrap_or(cpp_option_color(option_Color_some(COLOR_RED)), COLOR_RED) == COLOR_BLUE);
    p = result_Point_Error_unwrap_or(cpp_result_point(result_Point_Error_ok(p)), p);
    WRONG_UNLESS(p.x == 3 && p.y == 4);
    WRONG_UNLESS(result_Point_Error_is_err(cpp_result_point(result_Point_Error_err(ERR_TIMEOUT))));
    WRONG_UNLESS(result_Point_Error_unwrap_err(cpp_result_point(result_Point_Error_err(ERR_TIMEOUT))) == ERR_TIMEOUT);
    WRONG_UNLESS(result__Bool_Error_unwrap_or(cpp_result_bool(result__Bool_Error_ok(true)), true) == false);
    WRONG_UNLESS(str_equal(cpp_str(str_from_cstr("canon")), str_from_cstr("anon")));
    r = cpp_range(r);
    WRONG_UNLESS(range_len(&r) == 2u);
#undef WRONG_UNLESS
    return wrong;
}
