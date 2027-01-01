/* priority_queue_lemmas.h -- the steps to the priority queue's order, and to its
 * elements' being kept, for its driver. The predicates are priority_queue.h's;
 * every lemma is proved.
 */
/*@
    // an element behind the first begins where the first ends, or later
    lemma pq_past_first: \forall integer j, size; 0 < j && 0 < size ==> size <= j * size;
    // the place above a place lies before it
    lemma pq_above_in: \forall integer j; 0 < j ==> 0 <= pq_above(j) < j;
    lemma pq_whole{L}: \forall algo_cmp_fn cmp, char* base, integer lo, n, i, size, char* ctx; 0 <= i < n &&
      pq_beside{L}(cmp, base, lo, n, i, size, ctx) && pq_over{L}(cmp, base, n, i, size, ctx) && pq_under{L}(cmp, base, lo, i, size, ctx) ==>
      pq_from{L}(cmp, base, lo, n, size, ctx);
    lemma pq_parts{L}: \forall algo_cmp_fn cmp, char* base, integer lo, n, i, size, char* ctx; algo_orders(cmp, ctx) && 0 <= i < n && lo <= i &&
      pq_from{L}(cmp, base, lo, n, size, ctx) ==>
      pq_beside{L}(cmp, base, lo, n, i, size, ctx) && pq_across{L}(cmp, base, lo, n, i, size, ctx) &&
      pq_over{L}(cmp, base, n, i, size, ctx) && pq_under{L}(cmp, base, lo, i, size, ctx);
    lemma pq_up_beside{L1, L2}: \forall algo_cmp_fn cmp, char* base, integer n, i, p, size, char* ctx; algo_orders(cmp, ctx) &&
      0 < i < n && p == pq_above(i) && pq_exchanged{L1, L2}(base, n, p, i, size) && pq_leads{L1}(cmp, base, i, p, size, ctx) &&
      pq_beside{L1}(cmp, base, 0, n, i, size, ctx) && pq_across{L1}(cmp, base, 0, n, i, size, ctx) ==>
      pq_beside{L2}(cmp, base, 0, n, p, size, ctx);
    lemma pq_up_across{L1, L2}: \forall algo_cmp_fn cmp, char* base, integer n, i, p, size, char* ctx; algo_orders(cmp, ctx) &&
      0 < i < n && p == pq_above(i) && pq_exchanged{L1, L2}(base, n, p, i, size) && pq_leads{L1}(cmp, base, i, p, size, ctx) &&
      pq_beside{L1}(cmp, base, 0, n, i, size, ctx) ==>
      pq_across{L2}(cmp, base, 0, n, p, size, ctx);
    lemma pq_up_over{L1, L2}: \forall algo_cmp_fn cmp, char* base, integer n, i, p, size, char* ctx; algo_orders(cmp, ctx) &&
      0 < i < n && p == pq_above(i) && pq_exchanged{L1, L2}(base, n, p, i, size) && pq_leads{L1}(cmp, base, i, p, size, ctx) &&
      pq_beside{L1}(cmp, base, 0, n, i, size, ctx) ==>
      pq_over{L2}(cmp, base, n, p, size, ctx);
    lemma pq_down_beside{L1, L2}: \forall algo_cmp_fn cmp, char* base, integer lo, n, i, c, size, char* ctx; algo_orders(cmp, ctx) &&
      0 <= i && lo <= i && pq_exchanged{L1, L2}(base, n, i, c, size) && pq_first_under{L1}(cmp, base, n, i, c, size, ctx) &&
      pq_beside{L1}(cmp, base, lo, n, i, size, ctx) && pq_across{L1}(cmp, base, lo, n, i, size, ctx) ==>
      pq_beside{L2}(cmp, base, lo, n, c, size, ctx);
    lemma pq_down_across{L1, L2}: \forall algo_cmp_fn cmp, char* base, integer lo, n, i, c, size, char* ctx; algo_orders(cmp, ctx) &&
      0 <= i && lo <= i && pq_exchanged{L1, L2}(base, n, i, c, size) && pq_first_under{L1}(cmp, base, n, i, c, size, ctx) &&
      pq_beside{L1}(cmp, base, lo, n, i, size, ctx) ==>
      pq_across{L2}(cmp, base, lo, n, c, size, ctx);
    lemma pq_down_under{L1, L2}: \forall algo_cmp_fn cmp, char* base, integer lo, n, i, c, size, char* ctx;
      0 <= i && lo <= i && pq_exchanged{L1, L2}(base, n, i, c, size) && pq_first_under{L1}(cmp, base, n, i, c, size, ctx) ==>
      pq_under{L2}(cmp, base, lo, c, size, ctx);

    // a count, taken apart at one place, and at two; and two places exchanged: as many as before
    lemma pq_count_one_of{L}: \forall char* base, integer a, n, size, algo_elem v; 0 <= a < n ==> pq_count_one{L}(base, a, n, size, v);
    lemma pq_count_two_of{L}: \forall char* base, integer a, b, n, size, algo_elem v; 0 <= a < b < n ==> pq_count_two{L}(base, a, b, n, size, v);
    // two places exchanged: as many as before. What a count of each value is, taken apart at both places, is
    // one fact about the elements, without a value in its name: so the provers find it where the places are named
    logic integer pq_two_parts{L}(char* base, integer a, integer b, integer n, integer size, algo_elem v) =
      algo_count{L}(base, 0, a, size, v) + algo_one(algo_nth{L}(base, a, size), v) + algo_count{L}(base, a + 1, b, size, v) +
      algo_one(algo_nth{L}(base, b, size), v) + algo_count{L}(base, b + 1, n, size, v);
    predicate pq_count_twos{L}(char* base, integer a, integer b, integer n, integer size) =
      \forall algo_elem v; algo_count{L}(base, 0, n, size, v) == pq_two_parts{L}(base, a, b, n, size, v);
    lemma pq_count_twos_of{L}: \forall char* base, integer a, b, n, size; 0 <= a < b < n ==> pq_count_twos{L}(base, a, b, n, size);
    lemma pq_exchanged_turned{L1, L2}: \forall char* base, integer n, a, b, size; pq_exchanged{L1, L2}(base, n, a, b, size) ==> pq_exchanged{L1, L2}(base, n, b, a, size);
    lemma pq_exchanged_held{L1, L2}: \forall char* base, integer n, a, b, size; 0 <= a < b < n && pq_exchanged{L1, L2}(base, n, a, b, size) ==>
      algo_held{L1, L2}(base, 0, a, size) && algo_held{L1, L2}(base, a + 1, b, size) && algo_held{L1, L2}(base, b + 1, n, size);
    lemma pq_exchanged_counts{L1, L2}: \forall char* base, integer n, a, b, size; 0 <= a < b < n && pq_exchanged{L1, L2}(base, n, a, b, size) ==>
      algo_shuffled{L1, L2}(base, 0, a, size) && algo_shuffled{L1, L2}(base, a + 1, b, size) && algo_shuffled{L1, L2}(base, b + 1, n, size);
    lemma pq_shuffled_by{L1, L2}: \forall char* base, integer n, a, b, size; 0 <= a < b < n && pq_exchanged{L1, L2}(base, n, a, b, size) &&
      pq_count_twos{L1}(base, a, b, n, size) && pq_count_twos{L2}(base, a, b, n, size) ==> algo_shuffled{L1, L2}(base, 0, n, size);
    lemma pq_shuffled_less{L1, L2}: \forall char* base, integer n, a, b, size; 0 <= a < b < n &&
      pq_exchanged{L1, L2}(base, n, a, b, size) ==> algo_shuffled{L1, L2}(base, 0, n, size);
    lemma pq_shuffled_exchanged{L1, L2}: \forall char* base, integer n, a, b, size; 0 <= a < n && 0 <= b < n && a != b &&
      pq_exchanged{L1, L2}(base, n, a, b, size) ==> algo_shuffled{L1, L2}(base, 0, n, size);
    // of m elements the last, by itself
    lemma pq_count_last_of{L}: \forall char* base, integer n, m, size; 0 <= n && m == n + 1 ==> pq_count_last{L}(base, n, m, size);
    // place i given to the element behind the last: the one that was there is gone, and no other
    lemma pq_count_moved{L1, L2}: \forall char* base, integer i, n, size, algo_elem v; 0 <= i < n &&
      pq_count_two{L1}(base, i, n, n + 1, size, v) && pq_count_one{L2}(base, i, n, size, v) &&
      algo_held{L1, L2}(base, 0, i, size) && algo_held{L1, L2}(base, i + 1, n, size) &&
      algo_nth{L2}(base, i, size) == algo_nth{L1}(base, n, size) ==>
      algo_count{L1}(base, 0, n + 1, size, v) == algo_count{L2}(base, 0, n, size, v) + algo_one(algo_nth{L1}(base, i, size), v);
    lemma pq_count_less{L1, L2}: \forall char* base, integer i, n, size, algo_elem v; 0 <= i <= n &&
      algo_held{L1, L2}(base, 0, i, size) && algo_held{L1, L2}(base, i + 1, n, size) &&
      (i < n ==> algo_nth{L2}(base, i, size) == algo_nth{L1}(base, n, size)) ==>
      algo_count{L1}(base, 0, n + 1, size, v) == algo_count{L2}(base, 0, n, size, v) + algo_one(algo_nth{L1}(base, i, size), v);
 */
