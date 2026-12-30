/* random.c -- util/random.h's functions under CBMC, each against what the
 * header says, for any generator that random_seed() can leave (tools/cbmc/
 * cbmc.py, VERIFY-389).
 *
 * One harness a function, harness_<function>. A generator's state is any, and its
 * inc any odd number. The numbers it is to give are made here from PCG32's
 * definition (O'Neill, "PCG: A Family of Simple Fast Space-Efficient
 * Statistically Good Algorithms for Random Number Generation", 2014): one step
 * of the multiplication, and a rotation, written a bit at a time.
 *
 * random_range() and the two that draw a float from a range throw a draw away and
 * draw again where it will not do, as often as it takes: no bound on that is known
 * but the generator's period. These harnesses hold them where the first draw will
 * do. A later one is taken from the same loop, in a state that is as any other.
 *
 * A generator and its copy have a declaration each: CPAchecker, which runs these
 * harnesses too, takes "Random r = any_generator(), was = r;" for a copy made
 * before the call (VERIFY-391, VERIFY-394).
 *
 * control_false_claim states something false of random_bool, and must fail: a run
 * in which CBMC finds nothing wrong there means nothing.
 */
#include "util/random.h"

u64 nondet_u64(void);
u32 nondet_u32(void);
i32 nondet_i32(void);
f32 nondet_f32(void);
f64 nondet_f64(void);

static Random any_generator(void)
{
    Random r;
    r.state = nondet_u64();
    r.inc = nondet_u64();
    __CPROVER_assume((r.inc & 1u) == 1u);
    return r;
}

/* The state after one draw from s. */
static u64 after(Random s) { return s.state * 6364136223846793005ULL + s.inc; }

/* The draw from s: 32 bits of it, turned right by its top five. */
static u32 draw(Random s)
{
    const u32 bits = (u32)(((s.state >> 18u) ^ s.state) >> 27u), turn = (u32)(s.state >> 59u);
    u32 out = 0u;
    for (u32 i = 0u; i < 32u; i++)
        out |= ((bits >> ((i + turn) & 31u)) & 1u) << i;
    return out;
}

/* The generator one draw on. */
static Random next(Random s) { s.state = after(s); return s; }

static bool same(Random a, Random b) { return a.state == b.state && a.inc == b.inc; }

void harness_random_u32(void)
{
    Random r = any_generator();
    const Random was = r;
    u32 v = random_u32(&r);
    __CPROVER_assert(v == draw(was), "PCG32's number");
    __CPROVER_assert(same(r, next(was)), "and its next state, the stream the same");
}

void harness_random_seed(void)
{
    Random r, want;
    u64 seed = nondet_u64(), seq = nondet_u64();
    random_seed(&r, seed, seq);
    __CPROVER_assert(r.inc == 2u * seq + 1u, "a stream for each seq of 63 bits, its number odd");
    want.state = 0u;
    want.inc = r.inc;
    want = next(want);
    want.state += seed;
    __CPROVER_assert(same(r, next(want)), "pcg32_srandom_r's state");
}

/* The draw from s, random_u32()'s own, which its harness holds: one that
 * random_range() keeps for the bound, at least 2^32 mod bound, so that each result
 * is left as many times. */
static u32 kept(Random s, u32 bound)
{
    u32 v = random_u32(&s);
    __CPROVER_assume(v >= (0u - bound) % bound);
    return v;
}

/* What is left of v by bound: below it, as C99 has it of every remainder (6.5.5),
 * and said again here for the solver, which does not see it in minutes. */
static u32 left(u32 v, u32 bound)
{
    u32 rest = v % bound;
    __CPROVER_assume(rest < bound);
    return rest;
}

void harness_random_range(void)
{
    Random r = any_generator();
    const Random was = r;
    u32 bound = nondet_u32();
    if (bound == 0u) {
        __CPROVER_assert(random_range(&r, bound) == 0u && same(r, was), "0 where the bound is, without a draw");
    } else {
        u32 want = left(kept(was, bound), bound), v = random_range(&r, bound);
        __CPROVER_assert(v < bound, "below the bound");
        __CPROVER_assert(v == want && r.inc == was.inc, "the draw's remainder, the stream the same");
    }
}

void harness_random_f64(void)
{
    Random r = any_generator();
    const Random was = r;
    f64 v = random_f64(&r);
    __CPROVER_assert(v >= 0.0 && v < 1.0, "in [0, 1)");
    __CPROVER_assert(v * 4294967296.0 == (f64)draw(was) && r.inc == was.inc, "a draw over 2^32, exactly");
}

void harness_random_bool(void)
{
    Random r = any_generator();
    const Random was = r;
    __CPROVER_assert(random_bool(&r) == ((draw(was) & 1u) == 1u) && r.inc == was.inc, "a draw's lowest bit");
}

void harness_random_i32_range(void)
{
    Random r = any_generator();
    const Random was = r;
    i32 min = nondet_i32(), max = nondet_i32();
    if (min >= max) {
        __CPROVER_assert(random_i32_range(&r, min, max) == min && same(r, was), "min where there is nothing between, without a draw");
    } else {
        const u32 span = (u32)max - (u32)min + 1u;      /* 0 for all of i32's 2^32 */
        Random one = was;
        const u32 by = span == 0u ? random_u32(&one) : left(kept(was, span), span);
        i32 v = random_i32_range(&r, min, max);
        __CPROVER_assert(v >= min && v <= max, "from min to max, both among them");
        __CPROVER_assert((u32)v - (u32)min == by, "as far above min as the draw says, any draw where all of i32 is asked for");
    }
}

/* The two that follow take a draw below 2^30, a place in the range's first quarter:
 * the sum is then below max, however it is rounded. From one further on the sum can
 * round to max, and is drawn again. */
void harness_random_f32_range(void)
{
    Random r = any_generator();
    const Random was = r;
    f32 min = nondet_f32(), max = nondet_f32();
    if (min < max && min >= -FLT_MAX && max <= FLT_MAX) {
        __CPROVER_assume(draw(was) < 0x40000000u);
        f32 v = random_f32_range(&r, min, max);
        __CPROVER_assert(v >= min && v < max, "from min, and below max");
    } else {
        f32 v = random_f32_range(&r, min, max);
        __CPROVER_assert((v == min || min != min) && same(r, was), "min where the range is empty or has no end, without a draw");
    }
}

void harness_random_f64_range(void)
{
    Random r = any_generator();
    const Random was = r;
    f64 min = nondet_f64(), max = nondet_f64();
    if (min < max && min >= -DBL_MAX && max <= DBL_MAX) {
        __CPROVER_assume(draw(was) < 0x40000000u);
        f64 v = random_f64_range(&r, min, max);
        __CPROVER_assert(v >= min && v < max, "from min, and below max");
    } else {
        f64 v = random_f64_range(&r, min, max);
        __CPROVER_assert((v == min || min != min) && same(r, was), "min where the range is empty or has no end, without a draw");
    }
}

void control_false_claim(void)
{
    Random r = any_generator();
    __CPROVER_assert(random_bool(&r), "FALSE: every draw is true");
}
