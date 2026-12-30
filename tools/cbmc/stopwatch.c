/* stopwatch.c -- util/stopwatch.h's functions under CBMC, each against what the
 * header says (tools/cbmc/cbmc.py, VERIFY-389).
 *
 * One harness a function, harness_<function>. The clock is the harness's: a
 * clock_gettime that says a time chosen beforehand, any that is not before the
 * stopwatch's start, its seconds and its nanoseconds as POSIX has them. The
 * conversion of ticks, which Windows' counter needs, is held to the exact
 * quotient for rates of up to 16 ticks a second and counts below 256: two
 * divisions by any rate are more than the solvers do in minutes, and WP proves
 * it for every rate and count (vmacros/vdrivers/stopwatch_verify.h).
 *
 * control_false_claim states something false of stopwatch_elapsed_ns, and must
 * fail: a run in which CBMC finds nothing wrong there means nothing.
 */
#include "util/stopwatch.h"

u64 nondet_u64(void);
u32 nondet_u32(void);

#define SECOND 1000000000ULL

static u32 g_seconds, g_rest;   /* what the clock says */

static u64 now(void) { return (u64)g_seconds * SECOND + g_rest; }

static void any_time(void)
{
    g_seconds = nondet_u32();
    g_rest = nondet_u32();
    __CPROVER_assume(g_rest < SECOND);
}

int clock_gettime(clockid_t clock, struct timespec* ts)
{
    __CPROVER_assert(clock == CLOCK_MONOTONIC, "the clock that never goes back");
    ts->tv_sec = (time_t)g_seconds;
    ts->tv_nsec = (long)g_rest;
    return 0;
}

void harness_stopwatch_ticks_to_ns_(void)
{
    u64 ticks = nondet_u64(), freq = nondet_u64();
    __CPROVER_assume(freq >= 1u && freq <= 16u && ticks < 256u);
    u64 all = ticks * SECOND, r = stopwatch_ticks_to_ns_(ticks, freq);
    __CPROVER_assert(r * freq <= all && all < (r + 1u) * freq, "the ticks in nanoseconds, rounded down");
}

void harness_stopwatch_now_ns_(void)
{
    any_time();
    __CPROVER_assert(stopwatch_now_ns_() == now(), "the clock's time");
}

void harness_stopwatch_start(void)
{
    Stopwatch sw = {nondet_u64()};
    any_time();
    stopwatch_start(&sw);
    __CPROVER_assert(sw.start == now(), "the time it starts at, whatever it held");
}

/* A stopwatch started at a time not after now, or not started. */
static Stopwatch any_stopwatch(void)
{
    Stopwatch sw = {nondet_u64()};
    any_time();
    __CPROVER_assume(sw.start <= now());
    return sw;
}

/* The time that has passed since it was started: none where it was not. */
static u64 passed(Stopwatch sw) { return sw.start == 0u ? 0u : now() - sw.start; }

void harness_stopwatch_elapsed_ns(void)
{
    Stopwatch sw = any_stopwatch();
    const Stopwatch was = sw;
    __CPROVER_assert(stopwatch_elapsed_ns(&sw) == passed(was), "the time since the start; 0 where there was none");
}

void harness_stopwatch_elapsed_us(void)
{
    Stopwatch sw = any_stopwatch();
    const Stopwatch was = sw;
    __CPROVER_assert(stopwatch_elapsed_us(&sw) == passed(was) / 1000u, "the same in microseconds, cut off");
}

void harness_stopwatch_elapsed_ms(void)
{
    Stopwatch sw = any_stopwatch();
    const Stopwatch was = sw;
    __CPROVER_assert(stopwatch_elapsed_ms(&sw) == passed(was) / 1000000u, "the same in milliseconds, cut off");
}

/* The bits of x. Two divisions that the solver knows for one are alike in them;
 * of == it would have to find that neither is a NaN, which it does not in minutes. */
static u64 bits(f64 x)
{
    union { f64 value; u64 bits; } u;
    u.value = x;
    return u.bits;
}

/* At any time, from three starts, none among them: two divisions from any start are
 * more than the solvers do. That the start may be any is harness_stopwatch_elapsed_ns's. */
void harness_stopwatch_elapsed_sec(void)
{
    const u64 starts[3] = {0u, 1u, 86400u * SECOND + 1u};
    any_time();
    for (u32 i = 0u; i < 3u; i++) {
        Stopwatch sw = {starts[i]}, was = sw;
        if (was.start <= now())
            __CPROVER_assert(bits(stopwatch_elapsed_sec(&sw)) == bits((f64)passed(was) / 1e9), "the same in seconds");
    }
}

void control_false_claim(void)
{
    Stopwatch sw = any_stopwatch();
    __CPROVER_assert(stopwatch_elapsed_ns(&sw) == 0u, "FALSE: no time passes");
}
