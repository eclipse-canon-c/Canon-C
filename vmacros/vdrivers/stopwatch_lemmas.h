/* stopwatch_lemmas.h -- the one step of the ticks' conversion that the provers do
 * not find by themselves, for stopwatch_ticks_to_ns_'s driver. The predicate is
 * stopwatch.h's.
 */
/*@
    lemma stopwatch_over_all: \forall integer a, b, f; 0 <= a && 0 <= b && 0 < f ==> stopwatch_over(a, b, f);
 */
