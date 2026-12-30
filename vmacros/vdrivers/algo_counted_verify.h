/* algo_counted_verify.h -- equal elements are counted alike, under WP: the one
 * fact on counts that algo_sorted_lemmas.h takes as an axiom, for it needs an
 * induction, proved here without it. The induction is a loop: k elements are
 * counted alike, so k + 1 are. The function is run by nobody; its contract is
 * the axiom, at any two states between which b's bytes changed in any way.
 */
#define CANON_WP_ALGO

#include "core/primitives/compare.h"
#include "algo/sort/sort.h"

/* Another state: any bytes in the n elements of b from y on, but that they have
 * the values of the n of a from x on. */
/*@ assigns b[y * size .. (y + n) * size - 1];
    ensures alike: \forall integer j; y <= j < y + n ==> algo_nth{Post}(b, j, size) == algo_nth{Pre}(a, j - y + x, size);
 */
extern void algo_another_state(char* a, char* b, usize x, usize y, usize n, usize size);

/*@ requires x + n <= CANON_USIZE_MAX && y + n <= CANON_USIZE_MAX;
    assigns b[y * size .. (y + n) * size - 1];
    ensures counted: \forall algo_elem v; algo_count{Post}(b, y, y + n, size, v) == algo_count{Pre}(a, x, x + n, size, v);
 */
static void algo_counted_alike(char* a, char* b, usize x, usize y, usize n, usize size)
{
    algo_another_state(a, b, x, y, n, size);
    /*@ loop invariant 0 <= k <= n;
        loop invariant counted: \forall algo_elem v; algo_tally{Here}(b, y + k, size, v) - algo_tally{Here}(b, y, size, v) == algo_tally{Pre}(a, x + k, size, v) - algo_tally{Pre}(a, x, size, v);
        loop assigns k;
        loop variant n - k;
     */
    for (usize k = 0; k < n; k++) {
        /*@ assert same: algo_nth{Here}(b, y + k, size) == algo_nth{Pre}(a, x + k, size); */
        /*@ assert next_b: \forall algo_elem v; algo_tally{Here}(b, (y + k) + 1, size, v) == algo_tally{Here}(b, y + k, size, v) + algo_one(algo_nth{Here}(b, y + k, size), v); */
        /*@ assert next_a: \forall algo_elem v; algo_tally{Pre}(a, (x + k) + 1, size, v) == algo_tally{Pre}(a, x + k, size, v) + algo_one(algo_nth{Pre}(a, x + k, size), v); */
    }
}
