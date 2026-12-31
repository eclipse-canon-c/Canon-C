/* intern_alike_verify.h -- a text's hash is a function of its bytes, under WP:
 * the one fact that intern_lemmas.h takes as an axiom, for it needs an
 * induction, proved here without it. The induction is a loop: k bytes hash
 * alike, so k + 1 do, which the lemma says. The function is run by nobody; its
 * contract is the axiom, at any two states between which b's bytes changed in
 * any way.
 */
#define CANON_WP_STEPS
#include "util/str/intern.h"

/*@ lemma intern_fnv_one_more{L1, L2}: \forall char* a, char* b, integer n;
      0 <= n && intern_fnv{L1}(a, n) == intern_fnv{L2}(b, n) && \at(a[n], L1) == \at(b[n], L2) ==>
      intern_fnv{L1}(a, n + 1) == intern_fnv{L2}(b, n + 1);
 */

/* Another state: any bytes in b, but that they are a's of before. */
/*@ assigns b[0 .. n - 1];
    ensures alike: \forall integer k; 0 <= k < n ==> b[k] == \at(a[k], Pre);
 */
extern void intern_another_state(char* a, char* b, usize n);

/*@ assigns b[0 .. n - 1];
    ensures hashed: intern_fnv{Post}(b, n) == intern_fnv{Pre}(a, n);
 */
static void intern_hashed_alike(char* a, char* b, usize n)
{
    intern_another_state(a, b, n);
    /*@ loop invariant 0 <= k <= n;
        loop invariant hashed: intern_fnv{Pre}(a, k) == intern_fnv{Here}(b, k);
        loop assigns k;
        loop variant n - k;
     */
    for (usize k = 0; k < n; k++) {
        /*@ assert same: \at(a[\at(k, Here)], Pre) == b[k]; */
        /*@ assert next: intern_fnv{Pre}(a, k + 1) == intern_fnv{Here}(b, k + 1); */
    }
}
