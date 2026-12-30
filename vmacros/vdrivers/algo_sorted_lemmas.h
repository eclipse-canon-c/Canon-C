/* algo_sorted_lemmas.h -- elements in order, and each as many times as before,
 * for sort's driver. The predicates are sort_impl.h's; every lemma is proved.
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
/*@ // where elements lie, in bytes: by a name, which the provers find, where a product they find only as it is written
    lemma algo_within_of: \forall integer lo, i, hi, size; lo <= i < hi && 0 < size ==> algo_within(lo, i, hi, size);
    lemma algo_between_of: \forall integer lo, i, j, hi, size; lo <= i && j <= hi && 0 <= size ==> algo_between(lo, i, j, hi, size);
 */
/*@
    // a count: none of no elements, one more or as many with the next, and of two runs side by side the sum
    lemma algo_count_none{L}: \forall char* base, integer lo, size, algo_elem v; algo_count{L}(base, lo, lo, size, v) == 0;
    lemma algo_count_next{L}: \forall char* base, integer lo, hi, size, algo_elem v; 0 <= hi ==>
      algo_count{L}(base, lo, hi + 1, size, v) == algo_count{L}(base, lo, hi, size, v) + algo_one(algo_nth{L}(base, hi, size), v);
    lemma algo_count_sum{L}: \forall char* base, integer lo, mid, hi, size, algo_elem v;
      algo_count{L}(base, lo, hi, size, v) == algo_count{L}(base, lo, mid, size, v) + algo_count{L}(base, mid, hi, size, v);
    lemma algo_still_run{L1, L2}: \forall char* base, integer from, to, t, m;
      algo_still{L1, L2}(base, from, to) && from <= t && t + m <= to ==>
      algo_place(base + t, base, t) && algo_copied{L1, L2}(base + t, base + t, m);
    lemma algo_unchanged_still{L1, L2}: \forall char* base, integer from, to;
      algo_still{L1, L2}(base, from, to) ==> algo_unchanged{L1, L2}(base, from, to);
    // the elements in unchanged bytes have the values they had: byte by byte, an element, then each
    lemma algo_unchanged_one{L1, L2}: \forall char* base, integer from, to, t, m;
      algo_unchanged{L1, L2}(base, from, to) && from <= t && t + m <= to ==> algo_copied{L1, L2}(base + t, base + t, m);
    lemma algo_nth_kept{L1, L2}: \forall char* base, integer j, size;
      algo_copied{L1, L2}(algo_at(base, j, size), algo_at(base, j, size), size) ==>
      algo_nth{L2}(base, j, size) == algo_nth{L1}(base, j, size);
 */
#ifdef CANON_LEMMA_STEPS
/* Two steps to the lemma after them, for the family that proves the lemmas
 * (VERIFY-394). The sorts' does not read them: its provers have enough. */
/*@ lemma algo_held_in{L1, L2}: \forall char* base, integer lo, hi, j, size;
      algo_within(lo, j, hi, size) && algo_unchanged{L1, L2}(base, lo * size, hi * size) ==>
      algo_copied{L1, L2}(algo_at(base, j, size), algo_at(base, j, size), size);
    lemma algo_held_one{L1, L2}: \forall char* base, integer lo, hi, j, size;
      0 < size && lo <= j < hi && algo_unchanged{L1, L2}(base, lo * size, hi * size) ==>
      algo_within(lo, j, hi, size) && algo_nth{L2}(base, j, size) == algo_nth{L1}(base, j, size);
 */
#endif
/*@ lemma algo_held_bytes{L1, L2}: \forall char* base, integer lo, hi, size;
      0 < size && algo_unchanged{L1, L2}(base, lo * size, hi * size) ==>
      algo_held{L1, L2}(base, lo, hi, size);
    lemma algo_count_held{L1, L2}: \forall char* base, integer lo, hi, size, algo_elem v;
      0 <= lo <= hi && algo_held{L1, L2}(base, lo, hi, size) ==>
      algo_count{L2}(base, lo, hi, size, v) == algo_count{L1}(base, lo, hi, size, v);
    lemma algo_count_pair{L}: \forall char* base, integer lo, j, hi, size, algo_elem v;
      0 <= lo < j < hi ==> algo_count_parts{L}(base, lo, j, hi, size, v);
    // two neighbours exchanged
    lemma algo_count_turned{L1, L2}: \forall char* base, integer lo, j, hi, size, algo_elem v;
      algo_count_parts{L1}(base, lo, j, hi, size, v) && algo_count_parts{L2}(base, lo, j, hi, size, v) &&
      0 <= lo < j < hi && algo_held{L1, L2}(base, lo, j - 1, size) && algo_held{L1, L2}(base, j + 1, hi, size) &&
      algo_nth{L2}(base, j - 1, size) == algo_nth{L1}(base, j, size) &&
      algo_nth{L2}(base, j, size) == algo_nth{L1}(base, j - 1, size) ==>
      algo_count{L2}(base, lo, hi, size, v) == algo_count{L1}(base, lo, hi, size, v);
    lemma algo_shuffled_then{L1, L2, L3}: \forall char* base, integer lo, hi, size;
      algo_shuffled{L1, L2}(base, lo, hi, size) && algo_shuffled{L2, L3}(base, lo, hi, size) ==>
      algo_shuffled{L1, L3}(base, lo, hi, size);
    // a run of elements copied: its bytes in runs of any size, then element by element
    lemma algo_carried_of{L1, L2}: \forall char* a, char* b, char* q, integer y, n;
      algo_place(q, b, y) && algo_copied{L1, L2}(a, q, n) ==> algo_carried{L1, L2}(a, b, y, n);
    lemma algo_carried_one{L1, L2}: \forall char* a, char* b, integer y, n, s, t, m;
      algo_carried{L1, L2}(a, b, y, n) && y <= t && t + m <= y + n && s == t - y ==>
      algo_place(a + s, a, s) && algo_place(b + t, b, t) && algo_copied{L1, L2}(a + s, b + t, m);
    lemma algo_slots_carried{L1, L2}: \forall char* a, char* b, integer lo, hi, size;
      0 < size && algo_carried{L1, L2}(a, b, lo * size, (hi - lo) * size) ==> algo_slots{L1, L2}(a, b, lo, hi, size);
    lemma algo_brought_slots{L1, L2}: \forall char* a, char* b, integer lo, hi, size;
      algo_slots{L1, L2}(a, b, lo, hi, size) ==> algo_brought{L1, L2}(a, b, lo, hi, size);
    // one element more, that the last does not come after
    lemma algo_ordered_put{L1, L2, L3}: \forall algo_cmp_fn cmp, char* p, char* q, integer lo, k, x, hi, size, char* ctx;
      algo_ordered{L1}(cmp, p, lo, k, size, ctx) && algo_held{L1, L2}(p, lo, k, size) &&
      algo_meets{L1, L3}(cmp, p, lo, k, q, x, hi, size, ctx) && x < hi && algo_put{L3, L2}(q, x, p, k, size) ==>
      algo_ordered{L2}(cmp, p, lo, k + 1, size, ctx);
    // the last is then not after the one that followed it, nor after one that it leads
    lemma algo_meets_next{L2, L3}: \forall algo_cmp_fn cmp, char* p, char* q, integer from, lo, k, x, hi, size, char* ctx;
      algo_ordered{L3}(cmp, q, from, hi, size, ctx) && from <= x && algo_put{L3, L2}(q, x, p, k, size) ==>
      algo_meets{L2, L3}(cmp, p, lo, k + 1, q, x + 1, hi, size, ctx);
    lemma algo_meets_led{L2, L3}: \forall algo_cmp_fn cmp, char* p, char* q, char* r, integer lo, k, x, y, hi, size, char* ctx;
      algo_leads{L3}(cmp, q, x, r, y, size, ctx) && algo_put{L3, L2}(q, x, p, k, size) ==>
      algo_meets{L2, L3}(cmp, p, lo, k + 1, r, y, hi, size, ctx);
    lemma algo_ordered_brought{L1, L2}: \forall algo_cmp_fn cmp, char* a, char* b, integer lo, hi, size, char* ctx;
      algo_brought{L1, L2}(a, b, lo, hi, size) && algo_ordered{L1}(cmp, a, 0, hi - lo, size, ctx) ==>
      algo_ordered{L2}(cmp, b, lo, hi, size, ctx);
    lemma algo_count_brought{L1, L2}: \forall char* a, char* b, integer lo, hi, size, algo_elem v;
      0 <= lo <= hi && algo_brought{L1, L2}(a, b, lo, hi, size) ==>
      algo_count{L2}(b, lo, hi, size, v) == algo_count{L1}(a, 0, hi - lo, size, v);
    lemma algo_count_put{L1, L2}: \forall char* p, integer lo, k, size, algo_elem v;
      0 <= lo <= k && algo_held{L1, L2}(p, lo, k, size) ==>
      algo_count{L2}(p, lo, k + 1, size, v) == algo_count{L1}(p, lo, k, size, v) + algo_one(algo_nth{L2}(p, k, size), v);
    // whole numbers of steps
    lemma algo_from_next: \forall integer lo, w, m; algo_from(lo, w, m + 1) == algo_from(lo, w, m) + w;
    lemma algo_from_from: \forall integer lo, w, m, k; algo_from(algo_from(lo, w, m), w, k) == algo_from(lo, w, m + k);
    lemma algo_step_none: \forall integer lo, w; algo_from(lo, w, 0) == lo && algo_step(lo, w, lo);
    lemma algo_step_one: \forall integer lo, w, x; algo_step(lo, w, x) ==> algo_step(lo, w, x + w);
    lemma algo_step_then: \forall integer lo, w, x, y; algo_step(lo, w, x) && algo_step(x, w, y) ==> algo_step(lo, w, y);
    lemma algo_step_on: \forall integer lo, w, x; 0 <= w && algo_step(lo, w, x) ==> lo <= x;
    lemma algo_step_apart: \forall integer lo, w, x, y;
      0 < w && algo_step(lo, w, x) && algo_step(lo, w, y) && x < y ==> x + w <= y;
    // runs in order, one after another
    lemma algo_ordered_in{L1, L2}: \forall algo_cmp_fn cmp, char* base, integer lo, hi, m, n, size, char* ctx;
      algo_ordered{L1}(cmp, base, m, n, size, ctx) && algo_held{L1, L2}(base, lo, hi, size) && lo <= m && n <= hi ==>
      algo_ordered{L2}(cmp, base, m, n, size, ctx);
    lemma algo_runs_more{L1, L2}: \forall algo_cmp_fn cmp, char* base, integer from, w, x, e, n, hi, size, char* ctx;
      0 < w && algo_step(from, w, x) && n <= x + w && (x + w <= e || hi <= e) &&
      algo_runs{L1}(cmp, base, from, w, x, hi, size, ctx) && algo_held{L1, L2}(base, from, x, size) &&
      algo_ordered{L2}(cmp, base, x, e, size, ctx) ==>
      algo_runs{L2}(cmp, base, from, w, n, hi, size, ctx);
    lemma algo_runs_rest{L1, L2}: \forall algo_cmp_fn cmp, char* base, integer lo, w, x, hi, size, char* ctx;
      0 < w && algo_runs{L1}(cmp, base, lo, w, hi, hi, size, ctx) && (hi <= x || algo_step(lo, w, x)) &&
      algo_held{L1, L2}(base, x, hi, size) ==>
      algo_runs{L2}(cmp, base, x, w, hi, hi, size, ctx);
    lemma algo_runs_end{L}: \forall algo_cmp_fn cmp, char* base, integer from, w, x, hi, size, char* ctx;
      0 < w && (hi <= x || algo_step(from, 2 * w, x)) && hi - x <= w && algo_runs{L}(cmp, base, x, w, hi, hi, size, ctx) &&
      algo_runs{L}(cmp, base, from, 2 * w, x, hi, size, ctx) ==>
      algo_runs{L}(cmp, base, from, 2 * w, hi, hi, size, ctx);
    lemma algo_runs_one{L}: \forall algo_cmp_fn cmp, char* base, integer from, w, hi, size, char* ctx;
      0 < w && hi - from <= w && from < hi && algo_runs{L}(cmp, base, from, w, hi, hi, size, ctx) ==>
      algo_ordered{L}(cmp, base, from, hi, size, ctx);
    lemma algo_runs_whole{L}: \forall algo_cmp_fn cmp, char* base, integer from, w, hi, size, char* ctx;
      0 < w && hi - from <= w && algo_ordered{L}(cmp, base, from, hi, size, ctx) ==>
      algo_runs{L}(cmp, base, from, w, hi, hi, size, ctx);
    lemma algo_count_three{L}: \forall char* base, integer lo, m, n, hi, size;
      algo_count_split{L}(base, lo, m, n, hi, size);
    lemma algo_shuffled_in{L1, L2}: \forall char* base, integer lo, m, n, hi, size;
      algo_count_split{L1}(base, lo, m, n, hi, size) && algo_count_split{L2}(base, lo, m, n, hi, size) &&
      0 <= lo && lo <= m && m <= n && n <= hi && algo_held{L1, L2}(base, lo, m, size) && algo_held{L1, L2}(base, n, hi, size) &&
      algo_shuffled{L1, L2}(base, m, n, size) ==> algo_shuffled{L1, L2}(base, lo, hi, size);
    // what the public contract says of it, in the comparator's answers
    lemma algo_ordered_said{L}: \forall algo_cmp_fn cmp, char* base, integer hi, i, j, char* ctx;
      algo_ordered{L}(cmp, base, 0, hi, algo_any_size, ctx) && 0 <= i && algo_after(i, j) && j < hi ==>
      algo_order{L}(cmp, algo_at(base, i, algo_any_size), algo_at(base, j, algo_any_size), ctx) <= 0;
 */
