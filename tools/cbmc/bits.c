/* bits.c -- bits.h's functions under CBMC, each against its full
 * specification, for every input (tools/cbmc/cbmc.py, VERIFY-214).
 *
 * One harness a function, harness_<function>: its arguments CBMC's
 * nondeterministic values, its WP contract's `requires` assumed, and what
 * the function computes asserted bit by bit, from a statement of it
 * written here, not from its ACSL `ensures` nor its code. Where its WP
 * contract states less (popcount, clz, ctz, ffs, fls), the harness asserts
 * the whole of it. A bit position or a byte position is itself
 * nondeterministic: CBMC proves the claim at each one.
 *
 * cbmc.py runs each harness twice: as GCC compiles bits.h, its builtins
 * (CANON_BITS_GNUC), and with CANON_BITS_FORCE_FALLBACK, the portable code
 * Frama-C's WP proves. control_false_claim states something false of
 * bits_clz, and must fail on both: a run in which CBMC finds nothing wrong
 * there means nothing.
 */
#include "bits.h"

u64 nondet_u64(void);
u32 nondet_u32(void);
u16 nondet_u16(void);

/* Bit i of x, 0 or 1. */
static u64 bit_of(u64 x, u32 i)
{
    return (x >> i) & 1u;
}

/* A bit position: any of 0 to 63. */
static u32 any_bit(void)
{
    u32 i = nondet_u32();
    __CPROVER_assume(i < 64u);
    return i;
}

/* The number of 1 bits of x, one bit at a time. */
static u32 ones(u64 x)
{
    u32 n = 0;
    for (u32 i = 0; i < 64u; i++)
        n += (u32)bit_of(x, i);
    return n;
}

void harness_bits_test(void)
{
    u64 v = nondet_u64();
    u32 bit = nondet_u32();
    __CPROVER_assume(bit < 64u);
    bool r = bits_test(v, bit);
    __CPROVER_assert(r == ((v & ((u64)1 << bit)) != 0u), "true exactly when bit `bit` of value is 1");
}

void harness_bits_set(void)
{
    u64 v = nondet_u64();
    u32 bit = nondet_u32(), i = any_bit();
    __CPROVER_assume(bit < 64u);
    u64 r = bits_set(v, bit);
    __CPROVER_assert(bit_of(r, i) == (i == bit ? 1u : bit_of(v, i)), "bit `bit` 1, every other bit value's");
}

void harness_bits_clear(void)
{
    u64 v = nondet_u64();
    u32 bit = nondet_u32(), i = any_bit();
    __CPROVER_assume(bit < 64u);
    u64 r = bits_clear(v, bit);
    __CPROVER_assert(bit_of(r, i) == (i == bit ? 0u : bit_of(v, i)), "bit `bit` 0, every other bit value's");
}

void harness_bits_toggle(void)
{
    u64 v = nondet_u64();
    u32 bit = nondet_u32(), i = any_bit();
    __CPROVER_assume(bit < 64u);
    u64 r = bits_toggle(v, bit);
    __CPROVER_assert(bit_of(r, i) == (i == bit ? 1u - bit_of(v, i) : bit_of(v, i)), "bit `bit` flipped, every other bit value's");
}

void harness_bits_extract(void)
{
    u64 v = nondet_u64();
    u32 start = nondet_u32(), count = nondet_u32(), i = any_bit();
    __CPROVER_assume(start < 64u);
    u64 r = bits_extract(v, start, count);
    u64 want = (i < count && start + i < 64u) ? bit_of(v, start + i) : 0u;
    __CPROVER_assert(bit_of(r, i) == want, "bit i is value's bit start + i for the first count bits, else 0");
}

void harness_bits_insert(void)
{
    u64 dst = nondet_u64(), src = nondet_u64();
    u32 start = nondet_u32(), count = nondet_u32(), i = any_bit();
    __CPROVER_assume(start < 64u);
    u64 r = bits_insert(dst, src, start, count);
    u64 want;
    if (count == 0u)
        want = bit_of(dst, i);
    else if (count >= 64u)
        want = i >= start ? bit_of(src, i - start) : 0u;     /* src << start, as documented */
    else
        want = (i >= start && i - start < count) ? bit_of(src, i - start) : bit_of(dst, i);
    __CPROVER_assert(bit_of(r, i) == want, "src's low bits at start, dst's elsewhere; for count >= 64, src << start");
}

void harness_bits_popcount(void)
{
    u64 v = nondet_u64();
    __CPROVER_assert(bits_popcount(v) == ones(v), "the number of 1 bits");
}

void harness_bits_clz(void)
{
    u64 v = nondet_u64();
    u32 r = bits_clz(v);
    if (v == 0u)
        __CPROVER_assert(r == 64u, "64 for 0");
    else
        __CPROVER_assert(r <= 63u && (v >> (63u - r)) == 1u, "the highest 1 bit is bit 63 - result");
}

void harness_bits_ctz(void)
{
    u64 v = nondet_u64();
    u32 r = bits_ctz(v);
    if (v == 0u)
        __CPROVER_assert(r == 64u, "64 for 0");
    else
        __CPROVER_assert(r <= 63u && bit_of(v, r) == 1u && (v & (((u64)1 << r) - 1u)) == 0u,
                         "the lowest 1 bit is bit result");
}

void harness_bits_ffs(void)
{
    u64 v = nondet_u64();
    u32 r = bits_ffs(v);
    if (v == 0u)
        __CPROVER_assert(r == 0u, "0 for 0");
    else
        __CPROVER_assert(r >= 1u && r <= 64u && bit_of(v, r - 1u) == 1u
                         && (v & (((u64)1 << (r - 1u)) - 1u)) == 0u,
                         "the lowest 1 bit is bit result - 1");
}

void harness_bits_fls(void)
{
    u64 v = nondet_u64();
    u32 r = bits_fls(v);
    if (v == 0u)
        __CPROVER_assert(r == 0u, "0 for 0");
    else
        __CPROVER_assert(r >= 1u && r <= 64u && (v >> (r - 1u)) == 1u, "the highest 1 bit is bit result - 1");
}

void harness_bits_rotl(void)
{
    u64 v = nondet_u64();
    u32 shift = nondet_u32(), i = any_bit();
    u64 r = bits_rotl(v, shift);
    __CPROVER_assert(bit_of(r, (i + (shift & 63u)) & 63u) == bit_of(v, i),
                     "bit i of value is bit (i + shift) mod 64 of the result");
}

void harness_bits_rotr(void)
{
    u64 v = nondet_u64();
    u32 shift = nondet_u32(), i = any_bit();
    u64 r = bits_rotr(v, shift);
    __CPROVER_assert(bit_of(r, i) == bit_of(v, (i + (shift & 63u)) & 63u),
                     "bit (i + shift) mod 64 of value is bit i of the result");
}

void harness_bits_is_power_of_two(void)
{
    u64 v = nondet_u64();
    __CPROVER_assert(bits_is_power_of_two(v) == (ones(v) == 1u), "true exactly when one bit is 1");
}

void harness_bits_next_power_of_two(void)
{
    u64 v = nondet_u64();
    u64 r = bits_next_power_of_two(v);
    if (v == 0u || v > ((u64)1 << 63))
        __CPROVER_assert(r == 0u, "0 for 0, and where no power of two of 64 bits is as large");
    else
        __CPROVER_assert(ones(r) == 1u && r >= v && r / 2u < v, "the least power of two at least value");
}

void harness_bits_bswap16(void)
{
    u16 v = nondet_u16();
    u32 k = nondet_u32();
    __CPROVER_assume(k < 2u);
    u16 r = bits_bswap16(v);
    __CPROVER_assert(((r >> (8u * k)) & 0xFFu) == ((v >> (8u * (1u - k))) & 0xFFu), "byte k is value's byte 1 - k");
}

void harness_bits_bswap32(void)
{
    u32 v = nondet_u32(), k = nondet_u32();
    __CPROVER_assume(k < 4u);
    u32 r = bits_bswap32(v);
    __CPROVER_assert(((r >> (8u * k)) & 0xFFu) == ((v >> (8u * (3u - k))) & 0xFFu), "byte k is value's byte 3 - k");
}

void harness_bits_bswap64(void)
{
    u64 v = nondet_u64();
    u32 k = nondet_u32();
    __CPROVER_assume(k < 8u);
    u64 r = bits_bswap64(v);
    __CPROVER_assert(((r >> (8u * k)) & 0xFFu) == ((v >> (8u * (7u - k))) & 0xFFu), "byte k is value's byte 7 - k");
}

/* False: the highest 1 bit is bit 63 - clz, not 64 - clz. At 1, clz is 63,
 * and 1 >> 1 is 0. */
void control_false_claim(void)
{
    u64 v = nondet_u64();
    u32 r = bits_clz(v);
    __CPROVER_assume(v != 0u && r >= 1u);
    __CPROVER_assert((v >> (64u - r)) == 1u, "a false claim: the highest 1 bit is bit 64 - result");
}
