/* atomic_init.c -- VERIFY-254's first reproducer: a local initialized by
 * a call of GCC's __atomic_fetch_add on a static local counter, as
 * lifetime.h's canon_lifetime_next_id_ makes it at its atomic levels:
 * directly on tools/cbmc/lifetime.c's gnu path, and through
 * <stdatomic.h>'s atomic_fetch_add_explicit on its c11 path, which GCC
 * expands to the same call. Written as gcc -E gives it: __ATOMIC_RELAXED
 * is 0.
 *
 * CPAchecker 4.3 stops building its model of lifetime.c's sources there,
 * "java.lang.ClassCastException: class
 * org.sosy_lab.cpachecker.cfa.ast.c.CFunctionCallExpression cannot be cast
 * to class org.sosy_lab.cpachecker.cfa.ast.c.CExpression" (VERIFY-241's
 * F8), where gcc and CBMC take the call. Nothing here can fail: a
 * CPAchecker that reads this program answers TRUE.
 */
typedef unsigned long u64;

static u64 next_id(void)
{
    static u64 counter = 1;
    const u64 c = __atomic_fetch_add(&counter, (u64)1, 0);
    return c;
}

int main(void)
{
    const u64 id = next_id();
    (void)id;
    return 0;
}
