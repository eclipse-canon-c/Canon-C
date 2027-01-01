/* algo_count_lemmas.h -- how often a value is there among elements, for the
 * drivers of the sort and of the priority queue. The predicates are compare.h's;
 * every lemma is proved.
 */
/* Equal elements are counted alike, whatever else changed. By induction on how
 * many, which the provers do not find: algo_counted_verify.h proves it, by a
 * loop, without this axiom. */
/*@ axiomatic AlgoCountedAlike {
      axiom algo_count_reads{L1, L2}: \forall char* a, char* b, integer x, xe, y, ye, size, algo_elem v;
        0 <= x <= xe && 0 <= y && xe - x == ye - y &&
        (\forall integer j; y <= j < ye ==> algo_nth{L2}(b, j, size) == algo_nth{L1}(a, j - y + x, size)) ==>
        algo_count{L2}(b, y, ye, size, v) == algo_count{L1}(a, x, xe, size, v);
    } */
/*@
    // a count: none of no elements, one more or as many with the next, and of two runs side by side the sum
    lemma algo_count_none{L}: \forall char* base, integer lo, size, algo_elem v; algo_count{L}(base, lo, lo, size, v) == 0;
    lemma algo_count_next{L}: \forall char* base, integer lo, hi, size, algo_elem v; 0 <= hi ==>
      algo_count{L}(base, lo, hi + 1, size, v) == algo_count{L}(base, lo, hi, size, v) + algo_one(algo_nth{L}(base, hi, size), v);
    lemma algo_count_sum{L}: \forall char* base, integer lo, mid, hi, size, algo_elem v;
      algo_count{L}(base, lo, hi, size, v) == algo_count{L}(base, lo, mid, size, v) + algo_count{L}(base, mid, hi, size, v);
    lemma algo_count_held{L1, L2}: \forall char* base, integer lo, hi, size, algo_elem v;
      0 <= lo <= hi && algo_held{L1, L2}(base, lo, hi, size) ==>
      algo_count{L2}(base, lo, hi, size, v) == algo_count{L1}(base, lo, hi, size, v);
    lemma algo_shuffled_then{L1, L2, L3}: \forall char* base, integer lo, hi, size;
      algo_shuffled{L1, L2}(base, lo, hi, size) && algo_shuffled{L2, L3}(base, lo, hi, size) ==>
      algo_shuffled{L1, L3}(base, lo, hi, size);
 */
