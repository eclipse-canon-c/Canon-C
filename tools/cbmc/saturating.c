/* saturating.c -- saturating.h's functions under CBMC, each against what it
 * promises, for every input (tools/cbmc/cbmc.py, VERIFY-311).
 *
 * One harness a function, harness_<function>: its operands CBMC's
 * nondeterministic values of their type. Each result is the exact one,
 * computed in a type twice as wide (u16, u32 and u64 for the narrow types,
 * as checked.c computes theirs; unsigned __int128 and __int128 for the
 * 64-bit types, usize and isize among them at x86_64), where no sum,
 * difference or product of two operands can leave its range, not in the
 * function's type, then clamped to the type's range: the maximum where the
 * exact result is above it, the minimum (0 for an unsigned type) where it
 * is below.
 *
 * saturating.h has no builtin, and one path, "portable": the code WP
 * proves is the code every compiler compiles. control_false_claim states
 * something false of saturating_add_u8, and must fail.
 */
#include "saturating.h"

u8 nondet_u8(void);
u16 nondet_u16(void);
u32 nondet_u32(void);
u64 nondet_u64(void);
usize nondet_usize(void);
i8 nondet_i8(void);
i16 nondet_i16(void);
i32 nondet_i32(void);
i64 nondet_i64(void);
isize nondet_isize(void);

typedef unsigned __int128 u128;
typedef __int128 i128;

/* The exact value e, clamped to [lo, hi], in each width's wider type. */
static u128 uclamp(u128 e, u128 hi) { return (e > hi) ? hi : e; }
static i128 sclamp(i128 e, i128 lo, i128 hi) { return (e < lo) ? lo : ((e > hi) ? hi : e); }
static u64 uclamp64(u64 e, u64 hi) { return (e > hi) ? hi : e; }
static i64 sclamp64(i64 e, i64 lo, i64 hi) { return (e < lo) ? lo : ((e > hi) ? hi : e); }

/* ---- addition ---------------------------------------------------------- */

void harness_saturating_add_u8(void)
{
    u8 a = nondet_u8(), b = nondet_u8();
    __CPROVER_assert((u64)saturating_add_u8(a, b) == uclamp64((u64)a + (u64)b, 0xFFu),
                     "the sum, or the maximum");
}

void harness_saturating_add_u16(void)
{
    u16 a = nondet_u16(), b = nondet_u16();
    __CPROVER_assert((u64)saturating_add_u16(a, b) == uclamp64((u64)a + (u64)b, 0xFFFFu),
                     "the sum, or the maximum");
}

void harness_saturating_add_u32(void)
{
    u32 a = nondet_u32(), b = nondet_u32();
    __CPROVER_assert((u64)saturating_add_u32(a, b) == uclamp64((u64)a + (u64)b, 0xFFFFFFFFu),
                     "the sum, or the maximum");
}

void harness_saturating_add_u64(void)
{
    u64 a = nondet_u64(), b = nondet_u64();
    __CPROVER_assert((u128)saturating_add_u64(a, b) == uclamp((u128)a + (u128)b, 0xFFFFFFFFFFFFFFFFull),
                     "the sum, or the maximum");
}

void harness_saturating_add_usize(void)
{
    usize a = nondet_usize(), b = nondet_usize();
    __CPROVER_assert((u128)saturating_add_usize(a, b) == uclamp((u128)a + (u128)b, (u128)CANON_USIZE_MAX),
                     "the sum, or the maximum");
}

void harness_saturating_add_i8(void)
{
    i8 a = nondet_i8(), b = nondet_i8();
    __CPROVER_assert((i64)saturating_add_i8(a, b) ==
                     sclamp64((i64)a + (i64)b, (i64)CANON_I8_MIN, (i64)CANON_I8_MAX),
                     "the sum, or the bound it passes");
}

void harness_saturating_add_i16(void)
{
    i16 a = nondet_i16(), b = nondet_i16();
    __CPROVER_assert((i64)saturating_add_i16(a, b) ==
                     sclamp64((i64)a + (i64)b, (i64)CANON_I16_MIN, (i64)CANON_I16_MAX),
                     "the sum, or the bound it passes");
}

void harness_saturating_add_i32(void)
{
    i32 a = nondet_i32(), b = nondet_i32();
    __CPROVER_assert((i64)saturating_add_i32(a, b) ==
                     sclamp64((i64)a + (i64)b, (i64)CANON_I32_MIN, (i64)CANON_I32_MAX),
                     "the sum, or the bound it passes");
}

void harness_saturating_add_i64(void)
{
    i64 a = nondet_i64(), b = nondet_i64();
    __CPROVER_assert((i128)saturating_add_i64(a, b) ==
                     sclamp((i128)a + (i128)b, (i128)CANON_I64_MIN, (i128)CANON_I64_MAX),
                     "the sum, or the bound it passes");
}

void harness_saturating_add_isize(void)
{
    isize a = nondet_isize(), b = nondet_isize();
    __CPROVER_assert((i128)saturating_add_isize(a, b) ==
                     sclamp((i128)a + (i128)b, (i128)CANON_ISIZE_MIN, (i128)CANON_ISIZE_MAX),
                     "the sum, or the bound it passes");
}

/* ---- subtraction ------------------------------------------------------- */

void harness_saturating_sub_u8(void)
{
    u8 a = nondet_u8(), b = nondet_u8();
    __CPROVER_assert((i64)saturating_sub_u8(a, b) == sclamp64((i64)a - (i64)b, 0, (i64)0xFFu),
                     "the difference, or 0");
}

void harness_saturating_sub_u16(void)
{
    u16 a = nondet_u16(), b = nondet_u16();
    __CPROVER_assert((i64)saturating_sub_u16(a, b) == sclamp64((i64)a - (i64)b, 0, (i64)0xFFFFu),
                     "the difference, or 0");
}

void harness_saturating_sub_u32(void)
{
    u32 a = nondet_u32(), b = nondet_u32();
    __CPROVER_assert((i64)saturating_sub_u32(a, b) == sclamp64((i64)a - (i64)b, 0, (i64)0xFFFFFFFFu),
                     "the difference, or 0");
}

void harness_saturating_sub_u64(void)
{
    u64 a = nondet_u64(), b = nondet_u64();
    __CPROVER_assert((i128)saturating_sub_u64(a, b) ==
                     sclamp((i128)a - (i128)b, 0, (i128)0xFFFFFFFFFFFFFFFFull),
                     "the difference, or 0");
}

void harness_saturating_sub_usize(void)
{
    usize a = nondet_usize(), b = nondet_usize();
    __CPROVER_assert((i128)saturating_sub_usize(a, b) ==
                     sclamp((i128)a - (i128)b, 0, (i128)CANON_USIZE_MAX),
                     "the difference, or 0");
}

void harness_saturating_sub_i8(void)
{
    i8 a = nondet_i8(), b = nondet_i8();
    __CPROVER_assert((i64)saturating_sub_i8(a, b) ==
                     sclamp64((i64)a - (i64)b, (i64)CANON_I8_MIN, (i64)CANON_I8_MAX),
                     "the difference, or the bound it passes");
}

void harness_saturating_sub_i16(void)
{
    i16 a = nondet_i16(), b = nondet_i16();
    __CPROVER_assert((i64)saturating_sub_i16(a, b) ==
                     sclamp64((i64)a - (i64)b, (i64)CANON_I16_MIN, (i64)CANON_I16_MAX),
                     "the difference, or the bound it passes");
}

void harness_saturating_sub_i32(void)
{
    i32 a = nondet_i32(), b = nondet_i32();
    __CPROVER_assert((i64)saturating_sub_i32(a, b) ==
                     sclamp64((i64)a - (i64)b, (i64)CANON_I32_MIN, (i64)CANON_I32_MAX),
                     "the difference, or the bound it passes");
}

void harness_saturating_sub_i64(void)
{
    i64 a = nondet_i64(), b = nondet_i64();
    __CPROVER_assert((i128)saturating_sub_i64(a, b) ==
                     sclamp((i128)a - (i128)b, (i128)CANON_I64_MIN, (i128)CANON_I64_MAX),
                     "the difference, or the bound it passes");
}

void harness_saturating_sub_isize(void)
{
    isize a = nondet_isize(), b = nondet_isize();
    __CPROVER_assert((i128)saturating_sub_isize(a, b) ==
                     sclamp((i128)a - (i128)b, (i128)CANON_ISIZE_MIN, (i128)CANON_ISIZE_MAX),
                     "the difference, or the bound it passes");
}

/* ---- multiplication ---------------------------------------------------- */

void harness_saturating_mul_u8(void)
{
    u8 a = nondet_u8(), b = nondet_u8();
    __CPROVER_assert((u64)saturating_mul_u8(a, b) == uclamp64((u64)a * (u64)b, 0xFFu),
                     "the product, or the maximum");
}

void harness_saturating_mul_u16(void)
{
    u16 a = nondet_u16(), b = nondet_u16();
    __CPROVER_assert((u64)saturating_mul_u16(a, b) == uclamp64((u64)a * (u64)b, 0xFFFFu),
                     "the product, or the maximum");
}

void harness_saturating_mul_u32(void)
{
    u32 a = nondet_u32(), b = nondet_u32();
    __CPROVER_assert((u64)saturating_mul_u32(a, b) == uclamp64((u64)a * (u64)b, 0xFFFFFFFFu),
                     "the product, or the maximum");
}

void harness_saturating_mul_u64(void)
{
    u64 a = nondet_u64(), b = nondet_u64();
    __CPROVER_assert((u128)saturating_mul_u64(a, b) == uclamp((u128)a * (u128)b, 0xFFFFFFFFFFFFFFFFull),
                     "the product, or the maximum");
}

void harness_saturating_mul_usize(void)
{
    usize a = nondet_usize(), b = nondet_usize();
    __CPROVER_assert((u128)saturating_mul_usize(a, b) == uclamp((u128)a * (u128)b, (u128)CANON_USIZE_MAX),
                     "the product, or the maximum");
}

void harness_saturating_mul_i8(void)
{
    i8 a = nondet_i8(), b = nondet_i8();
    __CPROVER_assert((i64)saturating_mul_i8(a, b) ==
                     sclamp64((i64)a * (i64)b, (i64)CANON_I8_MIN, (i64)CANON_I8_MAX),
                     "the product, or the bound it passes");
}

void harness_saturating_mul_i16(void)
{
    i16 a = nondet_i16(), b = nondet_i16();
    __CPROVER_assert((i64)saturating_mul_i16(a, b) ==
                     sclamp64((i64)a * (i64)b, (i64)CANON_I16_MIN, (i64)CANON_I16_MAX),
                     "the product, or the bound it passes");
}

void harness_saturating_mul_i32(void)
{
    i32 a = nondet_i32(), b = nondet_i32();
    __CPROVER_assert((i64)saturating_mul_i32(a, b) ==
                     sclamp64((i64)a * (i64)b, (i64)CANON_I32_MIN, (i64)CANON_I32_MAX),
                     "the product, or the bound it passes");
}

void harness_saturating_mul_i64(void)
{
    i64 a = nondet_i64(), b = nondet_i64();
    __CPROVER_assert((i128)saturating_mul_i64(a, b) ==
                     sclamp((i128)a * (i128)b, (i128)CANON_I64_MIN, (i128)CANON_I64_MAX),
                     "the product, or the bound it passes");
}

void harness_saturating_mul_isize(void)
{
    isize a = nondet_isize(), b = nondet_isize();
    __CPROVER_assert((i128)saturating_mul_isize(a, b) ==
                     sclamp((i128)a * (i128)b, (i128)CANON_ISIZE_MIN, (i128)CANON_ISIZE_MAX),
                     "the product, or the bound it passes");
}

/* False: 200 + 100 saturates. */
void control_false_claim(void)
{
    u8 a = nondet_u8(), b = nondet_u8();
    __CPROVER_assert(saturating_add_u8(a, b) == (u8)(a + b), "a false claim: no sum of two u8 saturates");
}
