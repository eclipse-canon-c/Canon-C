/*
 * satdiag.c -- VERIFY-312's probe: saturating_test, and then each case
 * where a function of saturating.h and the test's reference disagree.
 *
 * The test (test/core/primitives/saturating_test.c) prints the first such
 * case alone, its operands without the operation or the values. Here it
 * runs as it is, its main renamed, and then every operation at each
 * width's edge pairs, as check_unsigned and check_signed take them, is
 * compared again: each case that disagrees is printed with the
 * operation, the function's result and the reference's, and at an
 * unsigned width a third, plain C's (plain_*), the first DIAG_SHOWN of a
 * width, and then the counts. Last, what the pointer width's product
 * computes on the way, for the operands of the MSP430's large model's
 * first failure (VERIFY-311): the operands as unsigned long, the bound
 * divided by the first, and the product.
 *
 * Built by satdiag_probe.py with the flags and the link CMake gives
 * saturating_test at the leg and build type; printf without long long
 * (the MSP430's newlib has no %ll), each 64-bit value in two halves.
 */
#define main saturating_test_main
#include "../../../test/core/primitives/saturating_test.c"
#undef main

#define DIAG_SHOWN 4

static void diag_u64(const char *label, u64 v) {
    printf("%s0x%08lx%08lx", label, (unsigned long)(v >> 32), (unsigned long)(v & 0xFFFFFFFFu));
}

/* A third opinion at an unsigned width: plain C, in u64. */
static u64 plain_uadd(u64 a, u64 b, u64 max) {
    u64 r = a + b;
    return ((r < a) || (r > max)) ? max : r;
}

static u64 plain_usub(u64 a, u64 b) {
    return (a < b) ? 0u : (a - b);
}

static u64 plain_umul(u64 a, u64 b, u64 max) {
    return ((a != 0u) && (b > (max / a))) ? max : (a * b);
}

/* Each operation at the edge pairs of one unsigned width. */
static void diag_unsigned(const char *name, u_op add, u_op sub, u_op mul, u64 max, u64 s) {
    static const char *const ops[3] = { "add", "sub", "mul" };
    u64 v[NEDGE];
    unsigned long bad[3] = { 0u, 0u, 0u };
    unsigned long shown = 0u;
    unsigned i, j, k;
    u_edges(max, s, v);
    for (i = 0u; i < (unsigned)NEDGE; i++) {
        for (j = 0u; j < (unsigned)NEDGE; j++) {
            u64 got[3], want[3], plain[3];
            got[0] = add(v[i], v[j]); want[0] = ref_uadd(v[i], v[j], max);
            got[1] = sub(v[i], v[j]); want[1] = ref_usub(v[i], v[j], max);
            got[2] = mul(v[i], v[j]); want[2] = ref_umul(v[i], v[j], max);
            plain[0] = plain_uadd(v[i], v[j], max);
            plain[1] = plain_usub(v[i], v[j]);
            plain[2] = plain_umul(v[i], v[j], max);
            for (k = 0u; k < 3u; k++) {
                if (got[k] != want[k]) {
                    bad[k]++;
                    if (shown < (unsigned long)DIAG_SHOWN) {
                        shown++;
                        printf("DIAG %s %s", name, ops[k]);
                        diag_u64("(", v[i]); diag_u64(", ", v[j]);
                        diag_u64("): function ", got[k]); diag_u64(", reference ", want[k]);
                        diag_u64(", plain ", plain[k]);
                        printf("\n");
                    }
                }
            }
        }
    }
    printf("DIAG %s: of %u pairs, add %lu, sub %lu, mul %lu disagree\n", name,
           (unsigned)(NEDGE * NEDGE), bad[0], bad[1], bad[2]);
}

/* Each operation at the edge pairs of one signed width. */
static void diag_signed(const char *name, s_op add, s_op sub, s_op mul, i64 min, i64 max, i64 s) {
    static const char *const ops[3] = { "add", "sub", "mul" };
    i64 v[NEDGE];
    unsigned long bad[3] = { 0u, 0u, 0u };
    unsigned long shown = 0u;
    unsigned i, j, k;
    s_edges(min, max, s, v);
    for (i = 0u; i < (unsigned)NEDGE; i++) {
        for (j = 0u; j < (unsigned)NEDGE; j++) {
            u64 got[3], want[3];
            got[0] = add(v[i], v[j]); want[0] = ref_sadd(v[i], v[j], min, max);
            got[1] = sub(v[i], v[j]); want[1] = ref_ssub(v[i], v[j], min, max);
            got[2] = mul(v[i], v[j]); want[2] = ref_smul(v[i], v[j], min, max);
            for (k = 0u; k < 3u; k++) {
                if (got[k] != want[k]) {
                    bad[k]++;
                    if (shown < (unsigned long)DIAG_SHOWN) {
                        shown++;
                        printf("DIAG %s %s", name, ops[k]);
                        diag_u64("(", (u64)v[i]); diag_u64(", ", (u64)v[j]);
                        diag_u64("): function ", got[k]); diag_u64(", reference ", want[k]);
                        printf("\n");
                    }
                }
            }
        }
    }
    printf("DIAG %s: of %u pairs, add %lu, sub %lu, mul %lu disagree\n", name,
           (unsigned)(NEDGE * NEDGE), bad[0], bad[1], bad[2]);
}

/* What saturating_mul_usize computes on the way: the operands as unsigned
 * long, CANON_USIZE_MAX / a as the header writes it, the comparison, and
 * the product, with volatile operands so that nothing is folded. */
static void diag_usize_product(usize a0, usize b0) {
    volatile usize va = a0, vb = b0;
    usize a = va, b = vb;
    unsigned long q = (unsigned long)(CANON_USIZE_MAX / a);
    int fits = (b <= (CANON_USIZE_MAX / a)) ? 1 : 0;
    usize r = saturating_mul_usize(a, b);
    usize p = a * b;
    printf("DIAG usize product: a 0x%lx, b 0x%lx, CANON_USIZE_MAX 0x%lx, CANON_USIZE_MAX / a 0x%lx, "
           "b <= it %d, function 0x%lx, a * b 0x%lx\n",
           (unsigned long)a, (unsigned long)b, (unsigned long)CANON_USIZE_MAX, q, fits,
           (unsigned long)r, (unsigned long)p);
}

int main(void) {
    int rc = saturating_test_main();
    printf("DIAG the test's own run: exit %d\n", rc);
    diag_unsigned("u8", u_add_u8, u_sub_u8, u_mul_u8, CANON_U8_MAX, 15u);
    diag_unsigned("u16", u_add_u16, u_sub_u16, u_mul_u16, CANON_U16_MAX, 255u);
    diag_unsigned("u32", u_add_u32, u_sub_u32, u_mul_u32, CANON_U32_MAX, 65535u);
    diag_unsigned("u64", u_add_u64, u_sub_u64, u_mul_u64, CANON_U64_MAX, 4294967295u);
    diag_unsigned("usize", u_add_usize, u_sub_usize, u_mul_usize, CANON_USIZE_MAX,
                  isqrt((u64)CANON_USIZE_MAX));
    diag_signed("i8", s_add_i8, s_sub_i8, s_mul_i8, CANON_I8_MIN, CANON_I8_MAX, 11);
    diag_signed("i16", s_add_i16, s_sub_i16, s_mul_i16, CANON_I16_MIN, CANON_I16_MAX, 181);
    diag_signed("i32", s_add_i32, s_sub_i32, s_mul_i32, CANON_I32_MIN, CANON_I32_MAX, 46340);
    diag_signed("i64", s_add_i64, s_sub_i64, s_mul_i64, CANON_I64_MIN, CANON_I64_MAX, 3037000499);
    diag_signed("isize", s_add_isize, s_sub_isize, s_mul_isize, CANON_ISIZE_MIN, CANON_ISIZE_MAX,
                (i64)isqrt((u64)CANON_ISIZE_MAX));
    diag_usize_product((usize)2u, CANON_USIZE_MAX);
    diag_usize_product(CANON_USIZE_MAX, (usize)2u);
    diag_usize_product((usize)1u, CANON_USIZE_MAX);
    return 0;
}
