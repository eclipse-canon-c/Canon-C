/*
 * saturating.h: each operation, for each width, once with operands whose
 * result it can represent and once with operands whose result it clamps,
 * to the maximum and, for the signed types, to the minimum too; the
 * products of the two signed minimums by -1, and of two negative operands.
 */
#include "core/primitives/saturating.h"
#include "eva_program.h"

int main(void)
{
    int fails = 0;

    CHECK(saturating_add_u8(200u, 55u) == 255u);
    CHECK(saturating_add_u8(200u, 56u) == CANON_U8_MAX);
    CHECK(saturating_add_u16(60000u, 5535u) == 65535u);
    CHECK(saturating_add_u16(60000u, 5536u) == CANON_U16_MAX);
    CHECK(saturating_add_u32(4000000000u, 294967294u) == 4294967294u);
    CHECK(saturating_add_u32(CANON_U32_MAX, 1u) == CANON_U32_MAX);
    CHECK(saturating_add_u64(1u, 2u) == 3u);
    CHECK(saturating_add_u64(CANON_U64_MAX, 1u) == CANON_U64_MAX);
    CHECK(saturating_add_usize(40u, 2u) == 42u);
    CHECK(saturating_add_usize(CANON_USIZE_MAX, 1u) == CANON_USIZE_MAX);
    CHECK(saturating_add_i8(100, 27) == 127);
    CHECK(saturating_add_i8(100, 28) == CANON_I8_MAX);
    CHECK(saturating_add_i8(-100, -29) == CANON_I8_MIN);
    CHECK(saturating_add_i16(30000, -30000) == 0);
    CHECK(saturating_add_i16(30000, 2768) == CANON_I16_MAX);
    CHECK(saturating_add_i16(-30000, -2769) == CANON_I16_MIN);
    CHECK(saturating_add_i32(-5, 3) == -2);
    CHECK(saturating_add_i32(CANON_I32_MAX, 1) == CANON_I32_MAX);
    CHECK(saturating_add_i32(CANON_I32_MIN, -1) == CANON_I32_MIN);
    CHECK(saturating_add_i64(-5, 3) == -2);
    CHECK(saturating_add_i64(CANON_I64_MAX, 1) == CANON_I64_MAX);
    CHECK(saturating_add_i64(CANON_I64_MIN, -1) == CANON_I64_MIN);
    CHECK(saturating_add_isize(-5, 3) == -2);
    CHECK(saturating_add_isize(CANON_ISIZE_MAX, 1) == CANON_ISIZE_MAX);
    CHECK(saturating_add_isize(CANON_ISIZE_MIN, -1) == CANON_ISIZE_MIN);

    CHECK(saturating_sub_u8(10u, 10u) == 0u);
    CHECK(saturating_sub_u8(0u, 1u) == 0u);
    CHECK(saturating_sub_u16(1000u, 1u) == 999u);
    CHECK(saturating_sub_u16(0u, 1u) == 0u);
    CHECK(saturating_sub_u32(7u, 3u) == 4u);
    CHECK(saturating_sub_u32(3u, 7u) == 0u);
    CHECK(saturating_sub_u64(7u, 7u) == 0u);
    CHECK(saturating_sub_u64(0u, 1u) == 0u);
    CHECK(saturating_sub_usize(42u, 2u) == 40u);
    CHECK(saturating_sub_usize(1u, 2u) == 0u);
    CHECK(saturating_sub_i8(-100, 28) == -128);
    CHECK(saturating_sub_i8(-100, 29) == CANON_I8_MIN);
    CHECK(saturating_sub_i8(100, -28) == CANON_I8_MAX);
    CHECK(saturating_sub_i16(-30000, 2768) == -32768);
    CHECK(saturating_sub_i16(-30000, 2769) == CANON_I16_MIN);
    CHECK(saturating_sub_i16(30000, -2768) == CANON_I16_MAX);
    CHECK(saturating_sub_i32(-5, 3) == -8);
    CHECK(saturating_sub_i32(CANON_I32_MIN, 1) == CANON_I32_MIN);
    CHECK(saturating_sub_i32(0, CANON_I32_MIN) == CANON_I32_MAX);
    CHECK(saturating_sub_i64(-5, 3) == -8);
    CHECK(saturating_sub_i64(CANON_I64_MIN, 1) == CANON_I64_MIN);
    CHECK(saturating_sub_i64(0, CANON_I64_MIN) == CANON_I64_MAX);
    CHECK(saturating_sub_isize(-5, 3) == -8);
    CHECK(saturating_sub_isize(CANON_ISIZE_MIN, 1) == CANON_ISIZE_MIN);
    CHECK(saturating_sub_isize(0, CANON_ISIZE_MIN) == CANON_ISIZE_MAX);

    CHECK(saturating_mul_u8(15u, 17u) == 255u);
    CHECK(saturating_mul_u8(16u, 16u) == CANON_U8_MAX);
    CHECK(saturating_mul_u16(255u, 257u) == 65535u);
    CHECK(saturating_mul_u16(256u, 256u) == CANON_U16_MAX);
    CHECK(saturating_mul_u32(65535u, 65537u) == CANON_U32_MAX);
    CHECK(saturating_mul_u32(65536u, 65536u) == CANON_U32_MAX);
    CHECK(saturating_mul_u64(4294967296u, 4294967295u) == CANON_U64_MAX - 4294967295u);
    CHECK(saturating_mul_u64(4294967296u, 4294967296u) == CANON_U64_MAX);
    CHECK(saturating_mul_usize(6u, 7u) == 42u);
    CHECK(saturating_mul_usize(0u, CANON_USIZE_MAX) == 0u);
    CHECK(saturating_mul_usize(CANON_USIZE_MAX, 2u) == CANON_USIZE_MAX);
    CHECK(saturating_mul_i8(-16, 8) == -128);
    CHECK(saturating_mul_i8(16, 8) == CANON_I8_MAX);
    CHECK(saturating_mul_i8(-16, 9) == CANON_I8_MIN);
    CHECK(saturating_mul_i8(CANON_I8_MIN, -1) == CANON_I8_MAX);
    CHECK(saturating_mul_i16(-256, 128) == -32768);
    CHECK(saturating_mul_i16(256, 128) == CANON_I16_MAX);
    CHECK(saturating_mul_i16(-256, 129) == CANON_I16_MIN);
    CHECK(saturating_mul_i16(CANON_I16_MIN, -1) == CANON_I16_MAX);
    CHECK(saturating_mul_i32(-65536, 32768) == CANON_I32_MIN);
    CHECK(saturating_mul_i32(65536, 32768) == CANON_I32_MAX);
    CHECK(saturating_mul_i32(-65536, 32769) == CANON_I32_MIN);
    CHECK(saturating_mul_i32(CANON_I32_MIN, -1) == CANON_I32_MAX);
    CHECK(saturating_mul_i64(-6, 7) == -42);
    CHECK(saturating_mul_i64(-3, -5) == 15);
    CHECK(saturating_mul_i64(CANON_I64_MAX, 2) == CANON_I64_MAX);
    CHECK(saturating_mul_i64(CANON_I64_MIN, 2) == CANON_I64_MIN);
    CHECK(saturating_mul_i64(CANON_I64_MIN, -1) == CANON_I64_MAX);
    CHECK(saturating_mul_isize(-6, 7) == -42);
    CHECK(saturating_mul_isize(-3, -5) == 15);
    CHECK(saturating_mul_isize(CANON_ISIZE_MAX, 2) == CANON_ISIZE_MAX);
    CHECK(saturating_mul_isize(CANON_ISIZE_MIN, 2) == CANON_ISIZE_MIN);
    CHECK(saturating_mul_isize(CANON_ISIZE_MIN, -1) == CANON_ISIZE_MAX);

    END(fails);
    return fails != 0;
}
