/* priority_queue_callers_verify.h -- what a program can prove of a priority
 * queue that it uses, from the contracts alone, at any size of the queue and of
 * its elements, and for any comparator that writes nothing and is an order.
 */
#include "vmacros/vdrivers/priority_queue_verify.h"

/* What priority_queue_facts_verify.h proves, without these axioms. */
/*@ axiomatic PqFacts {
      axiom pq_front_first{L}: \forall algo_cmp_fn cmp, char* base, integer n, size, j, char* ctx;
        algo_orders(cmp, ctx) && pq_from{L}(cmp, base, 0, n, size, ctx) && 0 <= j < n ==>
        algo_rank(cmp, algo_nth{L}(base, 0, size), algo_nth{L}(base, j, size), ctx) <= 0;
      axiom algo_count_some{L}: \forall char* base, integer lo, n, size, algo_elem v; 0 <= lo <= n && 0 < size ==>
        0 <= algo_count{L}(base, lo, n, size, v);
      axiom algo_count_there{L}: \forall char* base, integer lo, n, size, algo_elem v; 0 <= lo <= n && 0 < size &&
        algo_count{L}(base, lo, n, size, v) > 0 ==>
        \exists integer j; lo <= j < n && algo_nth{L}(base, j, size) == v;
    }
    // an element that is there is counted; and one that is counted does not come before the front
    lemma algo_count_of{L}: \forall char* base, integer n, j, size; 0 < size && 0 <= j < n ==>
      pq_count_one{L}(base, j, n, size, algo_nth{L}(base, j, size)) &&
      algo_count{L}(base, 0, n, size, algo_nth{L}(base, j, size)) > 0;
    lemma pq_front_first_of{L}: \forall algo_cmp_fn cmp, char* base, integer n, size, algo_elem v, char* ctx;
      algo_orders(cmp, ctx) && pq_from{L}(cmp, base, 0, n, size, ctx) && 0 < size && 0 <= n &&
      algo_count{L}(base, 0, n, size, v) > 0 ==>
      algo_rank(cmp, algo_nth{L}(base, 0, size), v, ctx) <= 0;
    // what a pop copies out is the front
    lemma pq_front_copied{L1, L2}: \forall char* base, char* out, integer size;
      algo_copied{L1, L2}(base, out, size) ==> algo_value{L2}(out, size) == algo_nth{L1}(base, 0, size);
 */
/*@ predicate pq_apart(PriorityQueue* pq, void* p) =
      \valid((char*)p + (0 .. pq->elem_size - 1)) &&
      \separated((char*)p + (0 .. pq->elem_size - 1), pq, (char*)pq->data + (0 .. pq->capacity * pq->elem_size - 1));
 */

/* What two pops give one after the other is in order. */
/*@ requires pq_wf(pq) && pq_orders(pq) && pq_heap{Here}(pq) && 2 <= pq->len;
    requires pq_apart(pq, a) && pq_apart(pq, b);
    requires \separated((char*)a + (0 .. pq->elem_size - 1), (char*)b + (0 .. pq->elem_size - 1));
    ensures in_order: algo_rank(pq->cmp, algo_value{Post}((char*)a, pq->elem_size), algo_value{Post}((char*)b, pq->elem_size), (char*)pq->ctx) <= 0;
 */
static void caller_pops_twice(PriorityQueue* pq, void* a, void* b)
{
    (void)pq_pop_raw(pq, a);
    /*@ assert out_a: algo_copied{Pre, Here}((char*)pq->data, (char*)a, pq->elem_size); */
    /*@ assert first: algo_value{Here}((char*)a, pq->elem_size) == algo_nth{Pre}((char*)pq->data, 0, pq->elem_size); */
    /*@ assert there: algo_count{Here}((char*)pq->data, 0, pq->len, pq->elem_size, algo_nth{Here}((char*)pq->data, 0, pq->elem_size)) > 0; */
    /*@ assert was: algo_count{Pre}((char*)pq->data, 0, pq->len + 1, pq->elem_size, algo_nth{Here}((char*)pq->data, 0, pq->elem_size)) > 0; */
    /*@ assert led: algo_rank(pq->cmp, algo_nth{Pre}((char*)pq->data, 0, pq->elem_size), algo_nth{Here}((char*)pq->data, 0, pq->elem_size), (char*)pq->ctx) <= 0; */
    /*@ ghost Second: ; */
    (void)pq_pop_raw(pq, b);
    /*@ assert kept: algo_copied{Second, Here}((char*)a, (char*)a, pq->elem_size); */
    /*@ assert out_b: algo_copied{Second, Here}((char*)pq->data, (char*)b, pq->elem_size); */
    /*@ assert second: algo_value{Here}((char*)b, pq->elem_size) == algo_nth{Second}((char*)pq->data, 0, pq->elem_size); */
}

/* What a pop gives does not come after what was pushed before it. */
/*@ requires pq_wf(pq) && pq_orders(pq) && pq_heap{Here}(pq) && pq->len < pq->capacity;
    requires pq_apart(pq, (void*)in) && pq_apart(pq, out);
    requires \separated((char*)in + (0 .. pq->elem_size - 1), (char*)out + (0 .. pq->elem_size - 1));
    ensures not_after: algo_rank(pq->cmp, algo_value{Post}((char*)out, pq->elem_size), algo_value{Pre}((char*)in, pq->elem_size), (char*)pq->ctx) <= 0;
 */
static void caller_pushes_and_pops(PriorityQueue* pq, const void* in, void* out)
{
    (void)pq_push_result(pq, in);
    /*@ assert some: 0 <= algo_count{Pre}((char*)pq->data, 0, pq->len - 1, pq->elem_size, algo_value{Pre}((char*)in, pq->elem_size)); */
    /*@ assert there: algo_count{Here}((char*)pq->data, 0, pq->len, pq->elem_size, algo_value{Pre}((char*)in, pq->elem_size)) > 0; */
    /*@ assert led: algo_rank(pq->cmp, algo_nth{Here}((char*)pq->data, 0, pq->elem_size), algo_value{Pre}((char*)in, pq->elem_size), (char*)pq->ctx) <= 0; */
    /*@ ghost Pushed: ; */
    (void)pq_pop_raw(pq, out);
    /*@ assert out: algo_copied{Pushed, Here}((char*)pq->data, (char*)out, pq->elem_size); */
    /*@ assert front: algo_value{Here}((char*)out, pq->elem_size) == algo_nth{Pushed}((char*)pq->data, 0, pq->elem_size); */
}

/* The front of a queue made of elements in any order comes after none of them. */
/*@ requires pq_wf(pq) && pq_orders(pq) && 0 < n <= pq->capacity;
    ensures \result == (char*)pq->data;
    ensures before_all: \forall integer j; 0 <= j < n ==>
      algo_rank(pq->cmp, algo_nth{Post}((char*)pq->data, 0, pq->elem_size), algo_nth{Pre}((char*)pq->data, j, pq->elem_size), (char*)pq->ctx) <= 0;
 */
static const void* caller_heapifies(PriorityQueue* pq, usize n)
{
    pq_heapify(pq, n);
    /*@ assert there: \forall integer j; 0 <= j < n ==> algo_count{Pre}((char*)pq->data, 0, n, pq->elem_size, algo_nth{Pre}((char*)pq->data, j, pq->elem_size)) > 0; */
    /*@ assert kept: \forall integer j; 0 <= j < n ==> algo_count{Here}((char*)pq->data, 0, n, pq->elem_size, algo_nth{Pre}((char*)pq->data, j, pq->elem_size)) > 0; */
    return pq_peek_raw(pq);
}
