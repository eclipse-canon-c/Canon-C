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
 * @file map.h
 * @brief Element-wise transformation over sequences
 *
 * This is the entry point for header-only usage. Including this file
 * generates statically-inlined implementations of algo_map and
 * algo_map_inplace, plus typed macro wrappers and the DEFINE_ALGO_MAP and
 * DEFINE_ALGO_MAP_INPLACE instantiation macros.
 *
 * For separate compilation (external linkage), use map_decl.h in
 * headers and map_defn.h in exactly one .c file instead.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * QUICK START
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Level 1 — Generic (void* interface, works on any type):
 * ```c
 * static void scale(void* out, const void* in, void* ctx) {
 *     *(double*)out = (double)(*(const int*)in) * (*(const double*)ctx);
 * }
 *
 * int    input[4]  = {1, 2, 3, 4};
 * double output[4] = {0};
 * double factor    = 0.5;
 * algo_map(output, input, 4, sizeof(double), sizeof(int), scale, &factor);
 * // output = {0.5, 1.0, 1.5, 2.0}
 *
 * static void increment(void* elem, void* ctx) {
 *     (void)ctx;
 *     (*(int*)elem)++;
 * }
 * algo_map_inplace(input, 4, sizeof(int), increment, NULL);
 * // input = {2, 3, 4, 5}
 * ```
 *
 * Level 2 — Typed macro (compile-time sizeof, same fn signature):
 * ```c
 * ALGO_MAP_TYPED(output, input, 4, double, int, scale, &factor);
 * ALGO_MAP_INPLACE_TYPED(input, 4, int, increment, NULL);
 * ```
 *
 * Level 3 — Typed slice instantiation (slices, and a function on the types):
 * ```c
 * DEFINE_SLICE(int)
 * DEFINE_SLICE(double)
 * DEFINE_ALGO_MAP(int, double)
 *
 * static void half(double* out, const int* in, void* ctx) {
 *     (void)ctx;
 *     *out = (double)(*in) / 2.0;
 * }
 *
 * int    buf_in[4]  = {1, 2, 3, 4};
 * double buf_out[4] = {0};
 * slice_int    sv_in  = slice_int_from(buf_in,  4);
 * slice_double sv_out = slice_double_from(buf_out, 4);
 *
 * algo_map_slice_int_double(sv_out, sv_in, half, NULL);
 * // buf_out = {0.5, 1.0, 1.5, 2.0}
 *
 * // In place, of one type, by a macro of its own:
 * DEFINE_ALGO_MAP_INPLACE(int)
 * static void next(int* elem, void* ctx) { (void)ctx; (*elem)++; }
 *
 * algo_map_inplace_slice_int(sv_in, next, NULL);
 * // buf_in = {2, 3, 4, 5}
 * ```
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * LENGTHS
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * An empty sequence, len == 0, is a valid no-op, whatever its pointers, NULL
 * among them: fn is never called, and no memory is read or written.
 *
 * algo_map_slice_##in_type##_##out_type maps the whole of its input. An
 * output slice shorter than it is a failed contract, as for mem_copy_bytes()
 * (core/memory.h), and not a map cut short; with the checks off
 * (CANON_NO_REQUIRE) nothing is written. A longer one keeps its elements past
 * the input's length. To map the first n elements, pass
 * slice_##in_type##_take(sv_in, n).
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * API SUMMARY
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Generic:
 *   algo_map(out, in, len, out_elem_size, in_elem_size, fn, ctx)  → void
 *   algo_map_inplace(base, len, elem_size, fn, ctx)               → void
 *
 * Typed macros:
 *   ALGO_MAP_TYPED(out, in, len, OutType, InType, fn, ctx)        → void
 *   ALGO_MAP_INPLACE_TYPED(arr, len, Type, fn, ctx)               → void
 *
 * Typed instantiation, each for its own function:
 *   DEFINE_ALGO_MAP(in_type, out_type)  — from one slice into another; the
 *                                         two types may be the same
 *   DEFINE_ALGO_MAP_INPLACE(type)       — a slice in place
 *
 * Generated functions:
 *   algo_map_slice_##in_type##_##out_type(sv_out, sv_in, fn, ctx) → void
 *   algo_map_inplace_slice_##type(sv, fn, ctx)                    → void
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * PERFORMANCE
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * All variants: O(n) time, O(1) space, fn called exactly n times.
 *
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * TRANSFORMATION FUNCTION SIGNATURES
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 *
 * Generic and typed macro levels (algo_map, algo_map_inplace):
 *   algo_map_fn:          void (*)(void* out, const void* in, void* ctx)
 *   algo_map_inplace_fn:  void (*)(void* elem, void* ctx)
 *
 * Typed slice level (generated per instantiation):
 *   algo_map_fn_##in##_##out:    void (*)(out_type*, const in_type*, void*)
 *   algo_map_inplace_fn_##type:  void (*)(type*, void*)
 *
 * The compiler checks the function given against these: no macro casts it.
 *
 * @sa map_mangle.h — name customization for slice variants
 * @sa map_decl.h   — forward declarations for separate compilation
 * @sa map_defn.h   — definitions for separate compilation
 * @sa map_impl.h   — pure logic (do not include directly)
 * @sa core/slice.h — slice_##type used by DEFINE_ALGO_MAP
 */

#ifndef CANON_ALGO_MAP_H
#define CANON_ALGO_MAP_H

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/primitives/ptr.h"
#include "core/slice.h"
#include "core/ownership.h"

/*
 * The functions, static inline. After map_decl.h they are another
 * file's, and this header only adds its macros to them.
 */
#ifndef CANON_ALGO_MAP_DECL_H
/* The callbacks DEFINE_ALGO_MAP's and _INPLACE's contracts are for. They are
 * of the elements' types, which a comment in a macro's body cannot name: so
 * the proof's driver (vmacros/vdrivers/map_verify.h) names its own, and
 * without it a contract asks only that the callback is not null. */
#if defined(__FRAMAC__) && !defined(CANON_WP_MAP_TYPED_)
#  define CANON_WP_MAP_TYPED_                algo_any_map
#  define CANON_WP_MAP_TYPED_IS_(f)          ((f) != \null)
#  define CANON_WP_MAP_INPLACE_TYPED_        algo_any_map_inplace
#  define CANON_WP_MAP_INPLACE_TYPED_IS_(f)  ((f) != \null)
/* to is what the mapping makes of from: the driver says, for its own */
#  define CANON_WP_MAP_TYPED_MADE_(to, from, ctx)          (0 == 0)
#  define CANON_WP_MAP_INPLACE_TYPED_MADE_(to, from, ctx)  (0 == 0)
#endif

#define ALGO_MAP_LINKAGE static inline
#include "map_impl.h"   /* implementation logic — NOT map_defn.h */
#undef ALGO_MAP_LINKAGE
#endif

/* ════════════════════════════════════════════════════════════════════════════
   Typed macros

   The compiler checks that an array given holds Type.
   ════════════════════════════════════════════════════════════════════════════ */

/* 0u, with a diagnostic from the compiler if p does not point to Type: two
 * pointers that must have one type are compared, and neither is evaluated. A
 * void* passes, as anywhere in C (VERIFY-339).
 * In two pairs of parentheses: in one, Visual C++'s /analyze warns of the
 * operator inside sizeof wherever a macro is used (C6334; VERIFY-342). */
/* NOLINTNEXTLINE(bugprone-sizeof-expression): it only compares two types */
#define ALGO_MAP_TYPE_CHECK_(p, Type)  (0u * sizeof(((p) == (Type*)NULL)))

#define ALGO_MAP_TYPED(out, in, len, OutType, InType, fn, ctx) \
    algo_map((out), (in), (len), \
        sizeof(OutType) + ALGO_MAP_TYPE_CHECK_(out, OutType), \
        sizeof(InType) + ALGO_MAP_TYPE_CHECK_(in, InType), \
        (fn), (ctx))

#define ALGO_MAP_INPLACE_TYPED(arr, len, Type, fn, ctx) \
    algo_map_inplace((arr), (len), \
        sizeof(Type) + ALGO_MAP_TYPE_CHECK_(arr, Type), \
        (fn), (ctx))

/* ════════════════════════════════════════════════════════════════════════════
   DEFINE_ALGO_MAP — from one slice into another
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Generates a map function from slice_##in_type into slice_##out_type
 *
 * Also generates a per-instantiation typedef for the transformation function
 * pointer, enabling borrowed() on all parameters.
 *
 * Prerequisites: DEFINE_SLICE(in_type) and DEFINE_SLICE(out_type).
 *
 * Generated function:
 *   algo_map_slice_##in_type##_##out_type(sv_out, sv_in, fn, ctx) → void
 *     sv_out must be at least as long as sv_in (contract), and the two do not
 *     overlap: for one slice in place, DEFINE_ALGO_MAP_INPLACE.
 *
 * One call for each pair of types; several with one in_type go together.
 */
/* NOLINTBEGIN(bugprone-macro-parentheses): MISRA-DEV-012 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define DEFINE_ALGO_MAP(in_type, out_type) \
\
typedef void (*algo_map_fn_##in_type##_##out_type)(out_type*, const in_type*, void*); \
\
/*@ requires CANON_WP_MAP_TYPED_IS_(fn); \
    requires sv_in.len == 0 || (sv_in.ptr != \null && \valid_read(sv_in.ptr + (0 .. sv_in.len - 1))); \
    requires sv_out.len == 0 || (sv_out.ptr != \null && \valid(sv_out.ptr + (0 .. sv_out.len - 1))); \
    requires sv_out.len >= sv_in.len; \
    requires \separated(sv_out.ptr + (0 .. sv_in.len - 1), sv_in.ptr + (0 .. sv_in.len - 1)); \
    assigns sv_out.ptr[0 .. sv_in.len - 1]; \
    ensures mapped: \forall integer j; 0 <= j < sv_in.len ==> \
      CANON_WP_MAP_TYPED_MADE_(sv_out.ptr[j], \old(sv_in.ptr[j]), ctx); */ \
static inline void ALGO_MAP_SLICE_FN(in_type, out_type)( \
    borrowed(slice_##out_type)                          sv_out, \
    borrowed(slice_##in_type)                           sv_in, \
    borrowed(algo_map_fn_##in_type##_##out_type)        fn, \
    borrowed(void*)                                     ctx) \
{ \
    require_msg(fn != NULL, \
        "algo_map_slice_" #in_type "_" #out_type ": fn cannot be NULL"); \
    require_msg(sv_in.len == 0 || sv_in.ptr != NULL, \
        "algo_map_slice_" #in_type "_" #out_type ": non-empty sv_in has NULL ptr"); \
    require_msg(sv_out.len == 0 || sv_out.ptr != NULL, \
        "algo_map_slice_" #in_type "_" #out_type ": non-empty sv_out has NULL ptr"); \
    require_msg(sv_out.len >= sv_in.len, \
        "algo_map_slice_" #in_type "_" #out_type ": sv_out is shorter than sv_in"); \
    if (sv_out.len < sv_in.len) { return; } \
    /*@ loop invariant 0 <= _i <= sv_in.len; \
        loop invariant mapped: \forall integer j; 0 <= j < _i ==> \
          CANON_WP_MAP_TYPED_MADE_(sv_out.ptr[j], \at(sv_in.ptr[j], Pre), ctx); \
        loop assigns _i, sv_out.ptr[0 .. sv_in.len - 1]; \
        loop variant sv_in.len - _i; */ \
    for (usize _i = 0; _i < sv_in.len; _i++) { \
        /*@ calls CANON_WP_MAP_TYPED_; */ \
        fn(&sv_out.ptr[_i], &sv_in.ptr[_i], ctx); \
    } \
}
/* NOLINTEND(bugprone-macro-parentheses) */

/* ════════════════════════════════════════════════════════════════════════════
   DEFINE_ALGO_MAP_INPLACE — a slice in place
   ════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief Generates an in-place map function for slice_##type
 *
 * Also generates a per-instantiation typedef for the transformation function
 * pointer, enabling borrowed() on all parameters.
 *
 * Prerequisites: DEFINE_SLICE(type) must have been called.
 *
 * Generated function:
 *   algo_map_inplace_slice_##type(sv, fn, ctx) → void
 */
/* NOLINTBEGIN(bugprone-macro-parentheses): MISRA-DEV-012 */
/* cppcheck-suppress misra-c2012-20.7 ; MISRA-DEV-012 */
#define DEFINE_ALGO_MAP_INPLACE(type) \
\
typedef void (*algo_map_inplace_fn_##type)(type*, void*); \
\
/*@ requires CANON_WP_MAP_INPLACE_TYPED_IS_(fn); \
    requires sv.len == 0 || (sv.ptr != \null && \valid(sv.ptr + (0 .. sv.len - 1))); \
    assigns sv.ptr[0 .. sv.len - 1]; \
    ensures mapped: \forall integer j; 0 <= j < sv.len ==> \
      CANON_WP_MAP_INPLACE_TYPED_MADE_(sv.ptr[j], \old(sv.ptr[j]), ctx); */ \
static inline void ALGO_MAP_INPLACE_SLICE_FN(type)( \
    borrowed(slice_##type)                      sv, \
    borrowed(algo_map_inplace_fn_##type)        fn, \
    borrowed(void*)                             ctx) \
{ \
    require_msg(fn != NULL, \
        "algo_map_inplace_slice_" #type ": fn cannot be NULL"); \
    require_msg(sv.len == 0 || sv.ptr != NULL, \
        "algo_map_inplace_slice_" #type ": non-empty slice has NULL ptr"); \
    /*@ loop invariant 0 <= _i <= sv.len; \
        loop invariant rest: \forall integer j; _i <= j < sv.len ==> \
          sv.ptr[j] == \at(sv.ptr[j], Pre); \
        loop invariant mapped: \forall integer j; 0 <= j < _i ==> \
          CANON_WP_MAP_INPLACE_TYPED_MADE_(sv.ptr[j], \at(sv.ptr[j], Pre), ctx); \
        loop assigns _i, sv.ptr[0 .. sv.len - 1]; \
        loop variant sv.len - _i; */ \
    for (usize _i = 0; _i < sv.len; _i++) { \
        /*@ calls CANON_WP_MAP_INPLACE_TYPED_; */ \
        fn(&sv.ptr[_i], ctx); \
    } \
}
/* NOLINTEND(bugprone-macro-parentheses) */

#endif /* CANON_ALGO_MAP_H */
