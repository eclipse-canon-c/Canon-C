/* checked.c -- checked.h's functions under CBMC, each against what it
 * promises, for every input (tools/cbmc/cbmc.py, VERIFY-215).
 *
 * One harness a function, harness_<function>: its operands CBMC's
 * nondeterministic values of their type, its result written through a
 * valid pointer.
 *
 * Addition, subtraction and multiplication: the exact result, computed in
 * a type twice as wide (unsigned __int128 and __int128 for the 64-bit
 * types, usize and isize among them at x86_64), not in the function's
 * type nor by its code. The function returns true exactly when the exact
 * result fits its type, and then stores it.
 *
 * Division and modulo: the function returns false exactly where C leaves
 * the operation undefined, a zero divisor, and for isize and i64 the quotient
 * of the least value by -1 and the remainder of the same, and CBMC's checks
 * find no division by zero nor overflow on any input. The quotient and
 * remainder it then stores are C's own operators', which the harnesses do
 * not derive a second time.
 *
 * cbmc.py runs each harness twice: as GCC compiles checked.h, its
 * __builtin_*_overflow (CANON_HAS_BUILTIN_OVERFLOW), and with
 * CANON_CHECKED_FORCE_FALLBACK, the portable code Frama-C's WP proves.
 * control_false_claim states something false of checked_add_u8, and must
 * fail on both.
 */
#include "checked.h"

u8 nondet_u8(void);
u16 nondet_u16(void);
u32 nondet_u32(void);
u64 nondet_u64(void);
usize nondet_usize(void);
isize nondet_isize(void);
i64 nondet_i64(void);

typedef unsigned __int128 u128;
typedef __int128 i128;

#define CANON_ISIZE_MIN_W ((i128)CANON_ISIZE_MIN)
#define CANON_ISIZE_MAX_W ((i128)CANON_ISIZE_MAX)

/* ---- addition ---------------------------------------------------------- */

void harness_checked_add(void)
{
    usize a = nondet_usize(), b = nondet_usize(), r = nondet_usize();
    bool ok = checked_add(a, b, &r);
    u128 e = (u128)a + (u128)b;
    __CPROVER_assert(ok == (e <= (u128)CANON_USIZE_MAX), "true exactly when the sum fits");
    __CPROVER_assert(!ok || (u128)r == e, "the sum, when it fits");
}

void harness_checked_add_u8(void)
{
    u8 a = nondet_u8(), b = nondet_u8(), r = nondet_u8();
    bool ok = checked_add_u8(a, b, &r);
    u64 e = (u64)a + (u64)b;
    __CPROVER_assert(ok == (e <= 0xFFu), "true exactly when the sum fits");
    __CPROVER_assert(!ok || (u64)r == e, "the sum, when it fits");
}

void harness_checked_add_u16(void)
{
    u16 a = nondet_u16(), b = nondet_u16(), r = nondet_u16();
    bool ok = checked_add_u16(a, b, &r);
    u64 e = (u64)a + (u64)b;
    __CPROVER_assert(ok == (e <= 0xFFFFu), "true exactly when the sum fits");
    __CPROVER_assert(!ok || (u64)r == e, "the sum, when it fits");
}

void harness_checked_add_u32(void)
{
    u32 a = nondet_u32(), b = nondet_u32(), r = nondet_u32();
    bool ok = checked_add_u32(a, b, &r);
    u64 e = (u64)a + (u64)b;
    __CPROVER_assert(ok == (e <= 0xFFFFFFFFu), "true exactly when the sum fits");
    __CPROVER_assert(!ok || (u64)r == e, "the sum, when it fits");
}

void harness_checked_add_u64(void)
{
    u64 a = nondet_u64(), b = nondet_u64(), r = nondet_u64();
    bool ok = checked_add_u64(a, b, &r);
    u128 e = (u128)a + (u128)b;
    __CPROVER_assert(ok == (e <= (u128)0xFFFFFFFFFFFFFFFFull), "true exactly when the sum fits");
    __CPROVER_assert(!ok || (u128)r == e, "the sum, when it fits");
}

void harness_checked_add_isize(void)
{
    isize a = nondet_isize(), b = nondet_isize(), r = nondet_isize();
    bool ok = checked_add_isize(a, b, &r);
    i128 e = (i128)a + (i128)b;
    __CPROVER_assert(ok == (e >= CANON_ISIZE_MIN_W && e <= CANON_ISIZE_MAX_W), "true exactly when the sum fits");
    __CPROVER_assert(!ok || (i128)r == e, "the sum, when it fits");
}

void harness_checked_add_i64(void)
{
    i64 a = nondet_i64(), b = nondet_i64(), r = nondet_i64();
    bool ok = checked_add_i64(a, b, &r);
    i128 e = (i128)a + (i128)b;
    __CPROVER_assert(ok == (e >= CANON_I64_MIN && e <= CANON_I64_MAX), "true exactly when the sum fits");
    __CPROVER_assert(!ok || (i128)r == e, "the sum, when it fits");
}

/* ---- subtraction ------------------------------------------------------- */

void harness_checked_sub(void)
{
    usize a = nondet_usize(), b = nondet_usize(), r = nondet_usize();
    bool ok = checked_sub(a, b, &r);
    i128 e = (i128)a - (i128)b;
    __CPROVER_assert(ok == (e >= 0), "true exactly when the difference is not negative");
    __CPROVER_assert(!ok || (i128)r == e, "the difference, when it fits");
}

void harness_checked_sub_u8(void)
{
    u8 a = nondet_u8(), b = nondet_u8(), r = nondet_u8();
    bool ok = checked_sub_u8(a, b, &r);
    i128 e = (i128)a - (i128)b;
    __CPROVER_assert(ok == (e >= 0), "true exactly when the difference is not negative");
    __CPROVER_assert(!ok || (i128)r == e, "the difference, when it fits");
}

void harness_checked_sub_u16(void)
{
    u16 a = nondet_u16(), b = nondet_u16(), r = nondet_u16();
    bool ok = checked_sub_u16(a, b, &r);
    i128 e = (i128)a - (i128)b;
    __CPROVER_assert(ok == (e >= 0), "true exactly when the difference is not negative");
    __CPROVER_assert(!ok || (i128)r == e, "the difference, when it fits");
}

void harness_checked_sub_u32(void)
{
    u32 a = nondet_u32(), b = nondet_u32(), r = nondet_u32();
    bool ok = checked_sub_u32(a, b, &r);
    i128 e = (i128)a - (i128)b;
    __CPROVER_assert(ok == (e >= 0), "true exactly when the difference is not negative");
    __CPROVER_assert(!ok || (i128)r == e, "the difference, when it fits");
}

void harness_checked_sub_u64(void)
{
    u64 a = nondet_u64(), b = nondet_u64(), r = nondet_u64();
    bool ok = checked_sub_u64(a, b, &r);
    i128 e = (i128)a - (i128)b;
    __CPROVER_assert(ok == (e >= 0), "true exactly when the difference is not negative");
    __CPROVER_assert(!ok || (i128)r == e, "the difference, when it fits");
}

void harness_checked_sub_isize(void)
{
    isize a = nondet_isize(), b = nondet_isize(), r = nondet_isize();
    bool ok = checked_sub_isize(a, b, &r);
    i128 e = (i128)a - (i128)b;
    __CPROVER_assert(ok == (e >= CANON_ISIZE_MIN_W && e <= CANON_ISIZE_MAX_W), "true exactly when the difference fits");
    __CPROVER_assert(!ok || (i128)r == e, "the difference, when it fits");
}

void harness_checked_sub_i64(void)
{
    i64 a = nondet_i64(), b = nondet_i64(), r = nondet_i64();
    bool ok = checked_sub_i64(a, b, &r);
    i128 e = (i128)a - (i128)b;
    __CPROVER_assert(ok == (e >= CANON_I64_MIN && e <= CANON_I64_MAX), "true exactly when the difference fits");
    __CPROVER_assert(!ok || (i128)r == e, "the difference, when it fits");
}

/* ---- multiplication ---------------------------------------------------- */

void harness_checked_mul(void)
{
    usize a = nondet_usize(), b = nondet_usize(), r = nondet_usize();
    bool ok = checked_mul(a, b, &r);
    u128 e = (u128)a * (u128)b;
    __CPROVER_assert(ok == (e <= (u128)CANON_USIZE_MAX), "true exactly when the product fits");
    __CPROVER_assert(!ok || (u128)r == e, "the product, when it fits");
}

void harness_checked_mul_u8(void)
{
    u8 a = nondet_u8(), b = nondet_u8(), r = nondet_u8();
    bool ok = checked_mul_u8(a, b, &r);
    u64 e = (u64)a * (u64)b;
    __CPROVER_assert(ok == (e <= 0xFFu), "true exactly when the product fits");
    __CPROVER_assert(!ok || (u64)r == e, "the product, when it fits");
}

void harness_checked_mul_u16(void)
{
    u16 a = nondet_u16(), b = nondet_u16(), r = nondet_u16();
    bool ok = checked_mul_u16(a, b, &r);
    u64 e = (u64)a * (u64)b;
    __CPROVER_assert(ok == (e <= 0xFFFFu), "true exactly when the product fits");
    __CPROVER_assert(!ok || (u64)r == e, "the product, when it fits");
}

void harness_checked_mul_u32(void)
{
    u32 a = nondet_u32(), b = nondet_u32(), r = nondet_u32();
    bool ok = checked_mul_u32(a, b, &r);
    u64 e = (u64)a * (u64)b;
    __CPROVER_assert(ok == (e <= 0xFFFFFFFFu), "true exactly when the product fits");
    __CPROVER_assert(!ok || (u64)r == e, "the product, when it fits");
}

void harness_checked_mul_u64(void)
{
    u64 a = nondet_u64(), b = nondet_u64(), r = nondet_u64();
    bool ok = checked_mul_u64(a, b, &r);
    u128 e = (u128)a * (u128)b;
    __CPROVER_assert(ok == (e <= (u128)0xFFFFFFFFFFFFFFFFull), "true exactly when the product fits");
    __CPROVER_assert(!ok || (u128)r == e, "the product, when it fits");
}

void harness_checked_mul_isize(void)
{
    isize a = nondet_isize(), b = nondet_isize(), r = nondet_isize();
    bool ok = checked_mul_isize(a, b, &r);
    i128 e = (i128)a * (i128)b;
    __CPROVER_assert(ok == (e >= CANON_ISIZE_MIN_W && e <= CANON_ISIZE_MAX_W), "true exactly when the product fits");
    __CPROVER_assert(!ok || (i128)r == e, "the product, when it fits");
}

void harness_checked_mul_i64(void)
{
    i64 a = nondet_i64(), b = nondet_i64(), r = nondet_i64();
    bool ok = checked_mul_i64(a, b, &r);
    i128 e = (i128)a * (i128)b;
    __CPROVER_assert(ok == (e >= CANON_I64_MIN && e <= CANON_I64_MAX), "true exactly when the product fits");
    __CPROVER_assert(!ok || (i128)r == e, "the product, when it fits");
}

/* ---- division and modulo ----------------------------------------------- */

void harness_checked_div(void)
{
    usize a = nondet_usize(), b = nondet_usize(), r = nondet_usize();
    __CPROVER_assert(checked_div(a, b, &r) == (b != 0u), "false exactly when the divisor is 0");
}

void harness_checked_div_u8(void)
{
    u8 a = nondet_u8(), b = nondet_u8(), r = nondet_u8();
    __CPROVER_assert(checked_div_u8(a, b, &r) == (b != 0u), "false exactly when the divisor is 0");
}

void harness_checked_div_u16(void)
{
    u16 a = nondet_u16(), b = nondet_u16(), r = nondet_u16();
    __CPROVER_assert(checked_div_u16(a, b, &r) == (b != 0u), "false exactly when the divisor is 0");
}

void harness_checked_div_u32(void)
{
    u32 a = nondet_u32(), b = nondet_u32(), r = nondet_u32();
    __CPROVER_assert(checked_div_u32(a, b, &r) == (b != 0u), "false exactly when the divisor is 0");
}

void harness_checked_div_u64(void)
{
    u64 a = nondet_u64(), b = nondet_u64(), r = nondet_u64();
    __CPROVER_assert(checked_div_u64(a, b, &r) == (b != 0u), "false exactly when the divisor is 0");
}

void harness_checked_div_isize(void)
{
    isize a = nondet_isize(), b = nondet_isize(), r = nondet_isize();
    __CPROVER_assert(checked_div_isize(a, b, &r) == (b != 0 && !(a == CANON_ISIZE_MIN && b == -1)),
                     "false exactly when the divisor is 0, or the quotient is -CANON_ISIZE_MIN");
}

void harness_checked_div_i64(void)
{
    i64 a = nondet_i64(), b = nondet_i64(), r = nondet_i64();
    __CPROVER_assert(checked_div_i64(a, b, &r) == (b != 0 && !(a == CANON_I64_MIN && b == -1)),
                     "false exactly when the divisor is 0, or the quotient is -CANON_I64_MIN");
}

void harness_checked_mod(void)
{
    usize a = nondet_usize(), b = nondet_usize(), r = nondet_usize();
    __CPROVER_assert(checked_mod(a, b, &r) == (b != 0u), "false exactly when the divisor is 0");
}

void harness_checked_mod_u8(void)
{
    u8 a = nondet_u8(), b = nondet_u8(), r = nondet_u8();
    __CPROVER_assert(checked_mod_u8(a, b, &r) == (b != 0u), "false exactly when the divisor is 0");
}

void harness_checked_mod_u16(void)
{
    u16 a = nondet_u16(), b = nondet_u16(), r = nondet_u16();
    __CPROVER_assert(checked_mod_u16(a, b, &r) == (b != 0u), "false exactly when the divisor is 0");
}

void harness_checked_mod_u32(void)
{
    u32 a = nondet_u32(), b = nondet_u32(), r = nondet_u32();
    __CPROVER_assert(checked_mod_u32(a, b, &r) == (b != 0u), "false exactly when the divisor is 0");
}

void harness_checked_mod_u64(void)
{
    u64 a = nondet_u64(), b = nondet_u64(), r = nondet_u64();
    __CPROVER_assert(checked_mod_u64(a, b, &r) == (b != 0u), "false exactly when the divisor is 0");
}

void harness_checked_mod_isize(void)
{
    isize a = nondet_isize(), b = nondet_isize(), r = nondet_isize();
    __CPROVER_assert(checked_mod_isize(a, b, &r) == (b != 0 && !(a == CANON_ISIZE_MIN && b == -1)),
                     "false exactly when the divisor is 0, or the quotient is -CANON_ISIZE_MIN");
}

void harness_checked_mod_i64(void)
{
    i64 a = nondet_i64(), b = nondet_i64(), r = nondet_i64();
    __CPROVER_assert(checked_mod_i64(a, b, &r) == (b != 0 && !(a == CANON_I64_MIN && b == -1)),
                     "false exactly when the divisor is 0, or the quotient is -CANON_I64_MIN");
}

/* False: 200 + 100 does not fit a u8. */
void control_false_claim(void)
{
    u8 a = nondet_u8(), b = nondet_u8(), r = nondet_u8();
    bool ok = checked_add_u8(a, b, &r);
    __CPROVER_assert(ok, "a false claim: no sum of two u8 overflows");
}
