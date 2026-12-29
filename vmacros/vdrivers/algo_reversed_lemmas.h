/* algo_reversed_lemmas.h -- elements in the opposite order, for reverse's driver
 * (VERIFY-380). The predicates are compare.h's; every lemma is proved.
 */
/*@
    // a run of bytes and the run after it: across the two ways to name a byte
    lemma algo_place_one{L}: \forall char* b, char* q, integer x, i;
      algo_place(q, b, x) ==> \at(q[i], L) == \at(b[x + i], L);
    lemma algo_place_byte{L}: \forall char* b, char* q, integer x, k;
      algo_place(q, b, x) ==> \at(q[k - x], L) == \at(b[k], L);
    lemma algo_copied_byte{L1, L2}: \forall char* a, char* b, char* p, char* q, integer x, n, k;
      algo_place(p, a, x) && algo_place(q, b, x) && algo_copied{L1, L2}(p, q, n) && x <= k < x + n ==>
      \at(b[k], L2) == \at(a[k], L1);
    lemma algo_copied_join{L1, L2}: \forall char* a, char* b, char* p, char* q, integer x, n;
      0 <= x && 0 <= n && algo_place(p, a, x) && algo_place(q, b, x) &&
      algo_copied{L1, L2}(a, b, x) && algo_copied{L1, L2}(p, q, n) ==> algo_copied{L1, L2}(a, b, x + n);
    lemma algo_same_last{L1, L2}: \forall char* base, integer lo, hi, size;
      algo_same{L1, L2}(base, lo, hi + 1, size) && lo <= hi ==>
      algo_copied{L1, L2}(base + hi * size, base + hi * size, size);
    lemma algo_same_in{L1, L2}: \forall char* base, integer lo, hi, m, n, size;
      algo_same{L1, L2}(base, lo, hi, size) && lo <= m && n <= hi ==> algo_same{L1, L2}(base, m, n, size);
    lemma algo_reversed_then{L1, L2, L3}: \forall char* base, integer lo, hi, len, size;
      algo_reversed{L1, L2}(base, lo, hi, len, size) && algo_same{L2, L3}(base, lo, hi, size) ==>
      algo_reversed{L1, L3}(base, lo, hi, len, size);
    lemma algo_reversed_up{L1, L2}: \forall char* base, integer lo, hi, len, size;
      algo_reversed{L1, L2}(base, lo, hi, len, size) &&
      algo_copied{L1, L2}(base + (len - 1 - hi) * size, base + hi * size, size) ==>
      algo_reversed{L1, L2}(base, lo, hi + 1, len, size);
    lemma algo_reversed_down{L1, L2}: \forall char* base, integer lo, hi, len, size;
      algo_reversed{L1, L2}(base, lo + 1, hi, len, size) &&
      algo_copied{L1, L2}(base + (len - 1 - lo) * size, base + lo * size, size) ==>
      algo_reversed{L1, L2}(base, lo, hi, len, size);
    lemma algo_reversed_less{L1, L2}: \forall char* base, integer lo, m, hi, len, size;
      algo_reversed{L1, L2}(base, lo, hi, len, size) && lo <= m ==>
      algo_reversed{L1, L2}(base, m, hi, len, size);
    lemma algo_reversed_join{L1, L2}: \forall char* base, integer lo, mid, hi, len, size;
      algo_reversed{L1, L2}(base, lo, mid, len, size) && algo_reversed{L1, L2}(base, mid, hi, len, size) ==>
      algo_reversed{L1, L2}(base, lo, hi, len, size);
    // what a step leaves alone, and the steps before it left alone
    lemma algo_unchanged_then{L1, L2, L3}: \forall char* base, integer from, m, to;
      algo_unchanged{L1, L2}(base, from, to) && algo_unchanged{L2, L3}(base, m, to) && from <= m ==>
      algo_unchanged{L1, L3}(base, m, to);
 */
