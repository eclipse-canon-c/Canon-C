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
 * width, and then the counts. Then what the pointer width's product
 * computes on the way, for the operands of the MSP430's large model's
 * failures (VERIFY-311, VERIFY-312): the operands as unsigned long, the
 * bound divided by the first, and the product.
 *
 * VERIFY-313 adds: the pieces of saturating_mul_usize's condition and of
 * the reference's u64 subtraction, each in a function of its own called
 * through a volatile pointer, so that each is compiled alone; and a
 * candidate pointer-width product, computed at 64 bits where the
 * pointer width is 32 bits or fewer, compared at each width's edges as
 * the header's are.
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
 * the product, with volatile operands so that nothing is folded; and, from
 * VERIFY-313, a == 0u. */
static void diag_usize_product(usize a0, usize b0) {
    volatile usize va = a0, vb = b0;
    usize a = va, b = vb;
    unsigned long q = (unsigned long)(CANON_USIZE_MAX / a);
    int fits = (b <= (CANON_USIZE_MAX / a)) ? 1 : 0;
    int zero = (a == 0u) ? 1 : 0;
    usize r = saturating_mul_usize(a, b);
    usize p = a * b;
    printf("DIAG usize product: a 0x%lx, b 0x%lx, CANON_USIZE_MAX 0x%lx, CANON_USIZE_MAX / a 0x%lx, "
           "b <= it %d, a == 0 %d, function 0x%lx, a * b 0x%lx\n",
           (unsigned long)a, (unsigned long)b, (unsigned long)CANON_USIZE_MAX, q, fits, zero,
           (unsigned long)r, (unsigned long)p);
}

/* The pieces of saturating_mul_usize's condition, each a function of its
 * own, called through a volatile pointer so that none is inlined. */
static int h_is_zero(usize a) { return (a == 0u) ? 1 : 0; }
static int h_le(usize b, usize q) { return (b <= q) ? 1 : 0; }
static unsigned long h_div(usize a) { return (unsigned long)(CANON_USIZE_MAX / a); }
static int h_le_div(usize a, usize b) { return (b <= (CANON_USIZE_MAX / a)) ? 1 : 0; }
static int h_cond(usize a, usize b) { return ((a == 0u) || (b <= (CANON_USIZE_MAX / a))) ? 1 : 0; }
static usize h_mul(usize a, usize b) { return saturating_mul_usize(a, b); }

static int (*volatile p_is_zero)(usize) = h_is_zero;
static int (*volatile p_le)(usize, usize) = h_le;
static unsigned long (*volatile p_div)(usize) = h_div;
static int (*volatile p_le_div)(usize, usize) = h_le_div;
static int (*volatile p_cond)(usize, usize) = h_cond;
static usize (*volatile p_mul)(usize, usize) = h_mul;

static void diag_usize_pieces(usize a, usize b) {
    unsigned long q = p_div(a);
    printf("DIAG usize pieces at (0x%lx, 0x%lx): a == 0 %d, CANON_USIZE_MAX / a 0x%lx, "
           "b <= that %d, b <= CANON_USIZE_MAX / a %d, the condition %d, function 0x%lx\n",
           (unsigned long)a, (unsigned long)b, p_is_zero(a), q, p_le(b, (usize)q), p_le_div(a, b),
           p_cond(a, b), (unsigned long)p_mul(a, b));
}

/* The reference's u64 subtraction and its pieces, each alone. */
static u64 h_ref_usub(u64 a, u64 b) { return ref_usub(a, b, CANON_U64_MAX); }
static u64 h_sub_hi(u64 a, u64 b) { return w_sub(w_from_u64(a), w_from_u64(b)).hi; }
static int h_sub_neg(u64 a, u64 b) { return w_is_neg(w_sub(w_from_u64(a), w_from_u64(b))); }
static int h_sub_lt0(u64 a, u64 b) { return w_lt(w_sub(w_from_u64(a), w_from_u64(b)), w_from_u64(0u)); }

static u64 (*volatile p_ref_usub)(u64, u64) = h_ref_usub;
static u64 (*volatile p_sub_hi)(u64, u64) = h_sub_hi;
static int (*volatile p_sub_neg)(u64, u64) = h_sub_neg;
static int (*volatile p_sub_lt0)(u64, u64) = h_sub_lt0;

static void diag_u64_sub_pieces(u64 a, u64 b) {
    printf("DIAG u64 sub pieces at (0x%lx, 0x%lx): ", (unsigned long)a, (unsigned long)b);
    diag_u64("128-bit difference's high word ", p_sub_hi(a, b));
    printf(", negative %d, below 0 %d", p_sub_neg(a, b), p_sub_lt0(a, b));
    diag_u64(", reference ", p_ref_usub(a, b));
    printf("\n");
}

/* A candidate pointer-width product: at 64 bits where the width is 32 bits
 * or fewer, as saturating_mul_u32 is; the header's otherwise. */
static usize cand_mul_usize(usize a, usize b) {
#if CANON_USIZE_MAX <= CANON_U32_MAX
    u64 prod = (u64)a * (u64)b;
    return (prod <= (u64)CANON_USIZE_MAX) ? (usize)prod : CANON_USIZE_MAX;
#else
    return saturating_mul_usize(a, b);
#endif
}

static isize cand_mul_isize(isize a, isize b) {
#if CANON_ISIZE_MAX <= CANON_I32_MAX
    i64 prod = (i64)a * (i64)b;
    return (prod > (i64)CANON_ISIZE_MAX) ? CANON_ISIZE_MAX
         : ((prod < (i64)CANON_ISIZE_MIN) ? CANON_ISIZE_MIN : (isize)prod);
#else
    return saturating_mul_isize(a, b);
#endif
}

static u64 c_mul_usize(u64 a, u64 b) { return (u64)cand_mul_usize((usize)a, (usize)b); }
static u64 c_mul_isize(i64 a, i64 b) { return (u64)(i64)cand_mul_isize((isize)a, (isize)b); }

/* The candidate's products at the width's edge pairs, against the
 * reference. */
static void diag_candidate(void) {
    u64 uv[NEDGE];
    i64 sv[NEDGE];
    unsigned long ubad = 0u, sbad = 0u;
    unsigned i, j;
    u_edges(CANON_USIZE_MAX, isqrt((u64)CANON_USIZE_MAX), uv);
    s_edges(CANON_ISIZE_MIN, CANON_ISIZE_MAX, (i64)isqrt((u64)CANON_ISIZE_MAX), sv);
    for (i = 0u; i < (unsigned)NEDGE; i++) {
        for (j = 0u; j < (unsigned)NEDGE; j++) {
            if (c_mul_usize(uv[i], uv[j]) != ref_umul(uv[i], uv[j], CANON_USIZE_MAX)) {
                ubad++;
            }
            if (c_mul_isize(sv[i], sv[j]) != ref_smul(sv[i], sv[j], CANON_ISIZE_MIN, CANON_ISIZE_MAX)) {
                sbad++;
            }
        }
    }
    printf("DIAG candidate: of %u pairs, usize mul %lu, isize mul %lu disagree\n",
           (unsigned)(NEDGE * NEDGE), ubad, sbad);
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
    diag_usize_product(CANON_USIZE_MAX, CANON_USIZE_MAX);
    diag_usize_product((usize)3u, CANON_USIZE_MAX);
    diag_usize_pieces(CANON_USIZE_MAX, CANON_USIZE_MAX);
    diag_usize_pieces(CANON_USIZE_MAX, (usize)2u);
    diag_u64_sub_pieces(0u, 1u);
    diag_u64_sub_pieces(3u, 5u);
    diag_u64_sub_pieces(5u, 3u);
    diag_candidate();
    return 0;
}
