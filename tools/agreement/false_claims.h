/* false_claims.h -- statements that are false, of `&`, `~` and `%`, which no
 * prover may prove (VERIFY-438, VERIFY-440; tools/agreement/false_claims.py).
 *
 * What the contracts of ptr.h's alignment functions say, and what follows from
 * them, rests on what the provers make of a rest by a size that is no number
 * yet. Alt-Ergo 2.0.0, older than CI's, proved three of these: false_down,
 * false_low and false_rest. Each has its counterexample beside it; "check"
 * keeps one from being used for the next.
 */
#include "core/primitives/ptr.h"

/*@ check lemma false_down: \forall integer n, a;                   // n = 1, a = 3: 1, and 0
        0 <= n <= CANON_USIZE_MAX && 0 < a <= CANON_USIZE_MAX ==>
        (n & (usize)(~(a - 1))) == n - n % a;
    check lemma false_low: \forall integer n, a;                    // n = 1, a = 3: 0, and 1
        0 <= n <= CANON_USIZE_MAX && 0 < a <= CANON_USIZE_MAX ==>
        (n & (usize)(a - 1)) == n % a;
    check lemma false_pad: \forall integer n, a;                    // n = 2, a = 3: 2 + 2
        0 <= n <= CANON_USIZE_MAX && 0 < a <= CANON_USIZE_MAX ==>
        (n + ((usize)(-n) & (usize)(a - 1))) % a == 0;
    check lemma false_strict: \forall integer n, a;                 // n = 3, a = 4
        0 <= n <= CANON_USIZE_MAX && 1 < a <= CANON_USIZE_MAX && (a & (a - 1)) == 0 ==>
        (n & (usize)(a - 1)) < a - 1;
    check lemma false_rest: \forall integer n, a;                   // n = 3, a = 4
        0 <= n && 1 < a ==> (n + 1) % a == n % a + 1;
    check lemma false_whole: \forall integer n, a;                  // n = 4, a = 4
        0 <= n && 0 < a ==> n % a == n;
    check lemma false_itself: \false;
*/
