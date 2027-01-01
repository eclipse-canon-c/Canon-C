/* priority_queue_facts_verify.h -- what a caller of the priority queue goes by,
 * each fact needing an induction, which the provers do not find. Proved here by
 * loops, in functions that nothing calls; priority_queue_callers_verify.h takes
 * them as axioms.
 */
#include "vmacros/vdrivers/priority_queue_verify.h"

/* No element comes before the front: place j is led by the one above it, which
 * the front leads already. */
/*@ requires pq_wf_read(pq) && pq_orders(pq) && pq_heap{Here}(pq);
    assigns \nothing;
    ensures first: \forall integer j; 0 <= j < pq->len ==>
      pq_leads{Post}(pq->cmp, (char*)pq->data, 0, j, pq->elem_size, (char*)pq->ctx);
 */
static void pq_front_first_by_steps(const PriorityQueue* pq)
{
    if (pq->len == 0u) { return; }
    /*@ loop invariant 1 <= j <= pq->len;
        loop invariant first: \forall integer k; 0 <= k < j ==>
          pq_leads{Here}(pq->cmp, (char*)pq->data, 0, k, pq->elem_size, (char*)pq->ctx);
        loop assigns j;
        loop variant pq->len - j;
     */
    for (usize j = 1u; j < pq->len; j++) {
        /*@ assert above: 0 <= pq_above(j) < j; */
        /*@ assert led: pq_leads{Here}(pq->cmp, (char*)pq->data, pq_above(j), j, pq->elem_size, (char*)pq->ctx); */
    }
}

/* A count is never below 0, and a value that is counted is some element's. */
/*@ requires 0 < size && lo <= n && n <= CANON_USIZE_MAX / size && \valid_read((char*)base + (0 .. n * size - 1));
    assigns \nothing;
    ensures some: \forall algo_elem v; 0 <= algo_count{Post}((char*)base, lo, n, size, v);
    ensures there: \forall algo_elem v; algo_count{Post}((char*)base, lo, n, size, v) > 0 ==>
      \exists integer j; lo <= j < n && algo_nth{Post}((char*)base, j, size) == v;
 */
static void algo_count_there_by_steps(const void* base, usize lo, usize n, usize size)
{
    /*@ loop invariant lo <= k <= n;
        loop invariant some: \forall algo_elem v; 0 <= algo_count{Here}((char*)base, lo, k, size, v);
        loop invariant there: \forall algo_elem v; algo_count{Here}((char*)base, lo, k, size, v) > 0 ==>
          \exists integer j; lo <= j < k && algo_nth{Here}((char*)base, j, size) == v;
        loop assigns k;
        loop variant n - k;
     */
    for (usize k = lo; k < n; k++) {
        /*@ assert next: \forall algo_elem v; algo_count{Here}((char*)base, lo, k + 1, size, v) ==
              algo_count{Here}((char*)base, lo, k, size, v) + algo_one(algo_nth{Here}((char*)base, k, size), v); */
    }
}
