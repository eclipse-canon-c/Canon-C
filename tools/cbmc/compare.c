/* compare.c -- compare.h's comparators under CBMC, each against the order
 * it promises, for every pair of values (tools/cbmc/cbmc.py, VERIFY-216).
 *
 * One harness a comparator, harness_<comparator>: two values of its type,
 * CBMC's nondeterministic ones, passed by pointer as qsort passes them,
 * with no context. compare.h's contracts give each result's range, -1 to
 * 1; each harness asserts which of the three it is:
 *
 *   integers, ascending      -1 when a < b, 1 when a > b, 0 when equal;
 *                            descending, the reverse
 *   f32 and f64, ascending   a NaN after every number and equal to a NaN,
 *                            found by CBMC's own test of NaN, not by
 *                            x != x; numbers as the integers are, -0.0
 *                            equal to 0.0 as IEEE 754 compares them;
 *                            descending, the reverse, a NaN first
 *
 * stated with C's comparison operators on the values, not from the
 * comparators' code, (x > y) - (x < y). compare.h has one path: no
 * builtin. control_false_claim states something false of algo_cmp_f64,
 * and must fail.
 */
#include "compare.h"

u8 nondet_u8(void);
u16 nondet_u16(void);
u32 nondet_u32(void);
u64 nondet_u64(void);
i8 nondet_i8(void);
i16 nondet_i16(void);
i32 nondet_i32(void);
i64 nondet_i64(void);
usize nondet_usize(void);
isize nondet_isize(void);
f32 nondet_f32(void);
f64 nondet_f64(void);

/* The order of two integers: -1, 0 or 1. */
#define ORDER(x, y) ((x) < (y) ? -1 : ((x) > (y) ? 1 : 0))

void harness_algo_cmp_u8(void)
{
    u8 a = nondet_u8(), b = nondet_u8();
    __CPROVER_assert(algo_cmp_u8(&a, &b, NULL) == ORDER(a, b), "-1, 0 or 1 as a is below, equal to or above b");
}

void harness_algo_cmp_u8_desc(void)
{
    u8 a = nondet_u8(), b = nondet_u8();
    __CPROVER_assert(algo_cmp_u8_desc(&a, &b, NULL) == ORDER(b, a), "the reverse: 1, 0 or -1 as a is below, equal to or above b");
}

void harness_algo_cmp_u16(void)
{
    u16 a = nondet_u16(), b = nondet_u16();
    __CPROVER_assert(algo_cmp_u16(&a, &b, NULL) == ORDER(a, b), "-1, 0 or 1 as a is below, equal to or above b");
}

void harness_algo_cmp_u16_desc(void)
{
    u16 a = nondet_u16(), b = nondet_u16();
    __CPROVER_assert(algo_cmp_u16_desc(&a, &b, NULL) == ORDER(b, a), "the reverse: 1, 0 or -1 as a is below, equal to or above b");
}

void harness_algo_cmp_u32(void)
{
    u32 a = nondet_u32(), b = nondet_u32();
    __CPROVER_assert(algo_cmp_u32(&a, &b, NULL) == ORDER(a, b), "-1, 0 or 1 as a is below, equal to or above b");
}

void harness_algo_cmp_u32_desc(void)
{
    u32 a = nondet_u32(), b = nondet_u32();
    __CPROVER_assert(algo_cmp_u32_desc(&a, &b, NULL) == ORDER(b, a), "the reverse: 1, 0 or -1 as a is below, equal to or above b");
}

void harness_algo_cmp_u64(void)
{
    u64 a = nondet_u64(), b = nondet_u64();
    __CPROVER_assert(algo_cmp_u64(&a, &b, NULL) == ORDER(a, b), "-1, 0 or 1 as a is below, equal to or above b");
}

void harness_algo_cmp_u64_desc(void)
{
    u64 a = nondet_u64(), b = nondet_u64();
    __CPROVER_assert(algo_cmp_u64_desc(&a, &b, NULL) == ORDER(b, a), "the reverse: 1, 0 or -1 as a is below, equal to or above b");
}

void harness_algo_cmp_i8(void)
{
    i8 a = nondet_i8(), b = nondet_i8();
    __CPROVER_assert(algo_cmp_i8(&a, &b, NULL) == ORDER(a, b), "-1, 0 or 1 as a is below, equal to or above b");
}

void harness_algo_cmp_i8_desc(void)
{
    i8 a = nondet_i8(), b = nondet_i8();
    __CPROVER_assert(algo_cmp_i8_desc(&a, &b, NULL) == ORDER(b, a), "the reverse: 1, 0 or -1 as a is below, equal to or above b");
}

void harness_algo_cmp_i16(void)
{
    i16 a = nondet_i16(), b = nondet_i16();
    __CPROVER_assert(algo_cmp_i16(&a, &b, NULL) == ORDER(a, b), "-1, 0 or 1 as a is below, equal to or above b");
}

void harness_algo_cmp_i16_desc(void)
{
    i16 a = nondet_i16(), b = nondet_i16();
    __CPROVER_assert(algo_cmp_i16_desc(&a, &b, NULL) == ORDER(b, a), "the reverse: 1, 0 or -1 as a is below, equal to or above b");
}

void harness_algo_cmp_i32(void)
{
    i32 a = nondet_i32(), b = nondet_i32();
    __CPROVER_assert(algo_cmp_i32(&a, &b, NULL) == ORDER(a, b), "-1, 0 or 1 as a is below, equal to or above b");
}

void harness_algo_cmp_i32_desc(void)
{
    i32 a = nondet_i32(), b = nondet_i32();
    __CPROVER_assert(algo_cmp_i32_desc(&a, &b, NULL) == ORDER(b, a), "the reverse: 1, 0 or -1 as a is below, equal to or above b");
}

void harness_algo_cmp_i64(void)
{
    i64 a = nondet_i64(), b = nondet_i64();
    __CPROVER_assert(algo_cmp_i64(&a, &b, NULL) == ORDER(a, b), "-1, 0 or 1 as a is below, equal to or above b");
}

void harness_algo_cmp_i64_desc(void)
{
    i64 a = nondet_i64(), b = nondet_i64();
    __CPROVER_assert(algo_cmp_i64_desc(&a, &b, NULL) == ORDER(b, a), "the reverse: 1, 0 or -1 as a is below, equal to or above b");
}

void harness_algo_cmp_usize(void)
{
    usize a = nondet_usize(), b = nondet_usize();
    __CPROVER_assert(algo_cmp_usize(&a, &b, NULL) == ORDER(a, b), "-1, 0 or 1 as a is below, equal to or above b");
}

void harness_algo_cmp_usize_desc(void)
{
    usize a = nondet_usize(), b = nondet_usize();
    __CPROVER_assert(algo_cmp_usize_desc(&a, &b, NULL) == ORDER(b, a), "the reverse: 1, 0 or -1 as a is below, equal to or above b");
}

void harness_algo_cmp_isize(void)
{
    isize a = nondet_isize(), b = nondet_isize();
    __CPROVER_assert(algo_cmp_isize(&a, &b, NULL) == ORDER(a, b), "-1, 0 or 1 as a is below, equal to or above b");
}

void harness_algo_cmp_isize_desc(void)
{
    isize a = nondet_isize(), b = nondet_isize();
    __CPROVER_assert(algo_cmp_isize_desc(&a, &b, NULL) == ORDER(b, a), "the reverse: 1, 0 or -1 as a is below, equal to or above b");
}

/* f32's order: a NaN after every number, two NaNs equal. */
static int order_f32(f32 x, f32 y)
{
    if (__CPROVER_isnanf(x))
        return __CPROVER_isnanf(y) ? 0 : 1;
    if (__CPROVER_isnanf(y))
        return -1;
    return ORDER(x, y);
}

void harness_algo_cmp_f32(void)
{
    f32 a = nondet_f32(), b = nondet_f32();
    __CPROVER_assert(algo_cmp_f32(&a, &b, NULL) == order_f32(a, b), "numbers in order, a NaN after every number and equal to a NaN");
}

void harness_algo_cmp_f32_desc(void)
{
    f32 a = nondet_f32(), b = nondet_f32();
    __CPROVER_assert(algo_cmp_f32_desc(&a, &b, NULL) == order_f32(b, a), "the reverse: a NaN before every number");
}

/* f64's order: a NaN after every number, two NaNs equal. */
static int order_f64(f64 x, f64 y)
{
    if (__CPROVER_isnand(x))
        return __CPROVER_isnand(y) ? 0 : 1;
    if (__CPROVER_isnand(y))
        return -1;
    return ORDER(x, y);
}

void harness_algo_cmp_f64(void)
{
    f64 a = nondet_f64(), b = nondet_f64();
    __CPROVER_assert(algo_cmp_f64(&a, &b, NULL) == order_f64(a, b), "numbers in order, a NaN after every number and equal to a NaN");
}

void harness_algo_cmp_f64_desc(void)
{
    f64 a = nondet_f64(), b = nondet_f64();
    __CPROVER_assert(algo_cmp_f64_desc(&a, &b, NULL) == order_f64(b, a), "the reverse: a NaN before every number");
}

/* False: a NaN is not below 1.0. */
void control_false_claim(void)
{
    f64 a = nondet_f64(), b = 1.0;
    __CPROVER_assert(algo_cmp_f64(&a, &b, NULL) <= 0 || a > b, "a false claim: only a number above 1.0 is ordered after it");
}
