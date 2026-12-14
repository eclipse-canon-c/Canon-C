/* hook_conditional.c -- VERIFY-254's third reproducer: a function's
 * result chosen by a conditional between a null pointer cast to the
 * result's type, a pointer to a function, and a second conditional between
 * two functions of that type, as tools/cbmc/region.c's any_hook chose a
 * hook until VERIFY-244, the hook then stored in a struct and called
 * through it, as region.h's region_end calls its hooks. Written as gcc -E
 * gives it: NULL is ((void *)0).
 *
 * CPAchecker 4.3 threw on each of region.c's runs that reached any_hook,
 * "Exception in thread "main" java.lang.UnsupportedOperationException",
 * with no message (VERIFY-242, VERIFY-243); an if for each choice, since
 * VERIFY-244, has region.c's control refuted. Nothing here can fail: a
 * CPAchecker that reads this program answers TRUE.
 */
typedef void (*Hook)(void *ctx);

struct cleanup {
    Hook fn;
    void *ctx;
};

extern unsigned int __VERIFIER_nondet_uint(void);
extern void abort(void);

static struct cleanup cleanups[2];
static unsigned int calls;

static void hook_record(void *ctx) { (void)ctx; calls++; }
static void hook_rearm(void *ctx) { hook_record(ctx); }

static Hook any_hook(void)
{
    const unsigned int which = __VERIFIER_nondet_uint();
    if (!(which < 3u)) {
        abort();
    }
    return which == 0u ? (Hook)((void *)0) : which == 1u ? hook_record : hook_rearm;
}

int main(void)
{
    for (unsigned int k = 0u; k < 2u; k++) {
        cleanups[k].fn = any_hook();
        cleanups[k].ctx = ((void *)0);
    }
    for (unsigned int k = 2u; k > 0u; k--) {
        if (cleanups[k - 1u].fn != ((Hook)((void *)0))) {
            cleanups[k - 1u].fn(cleanups[k - 1u].ctx);
        }
    }
    return 0;
}
