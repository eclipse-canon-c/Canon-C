/* algo_kept_lemmas.h -- elements copied and elements left alone, for the drivers
 * of filter and unique, whose loops keep some elements and move them down
 * (VERIFY-379). The predicates are compare.h's; every lemma is proved.
 */
/*@
    // element by element
    lemma algo_copied_then{L1, L2, L3}: \forall char* a, char* b, integer size;
      algo_copied{L1, L2}(a, b, size) && algo_copied{L2, L3}(b, b, size) ==>
      algo_copied{L1, L3}(a, b, size);
    lemma algo_copied_from{L1, L2, L3}: \forall char* a, char* b, integer size;
      algo_copied{L1, L2}(a, a, size) && algo_copied{L2, L3}(a, b, size) ==>
      algo_copied{L1, L3}(a, b, size);
    lemma algo_same_at{L1, L2}: \forall char* base, integer lo, hi, j, size;
      algo_same{L1, L2}(base, lo, hi, size) && lo <= j < hi ==>
      algo_copied{L1, L2}(base + j * size, base + j * size, size);
    lemma algo_same_first{L1, L2}: \forall char* base, integer lo, hi, size;
      algo_same{L1, L2}(base, lo, hi, size) && lo < hi ==>
      algo_copied{L1, L2}(base + lo * size, base + lo * size, size);
    lemma algo_same_less{L1, L2}: \forall char* base, integer lo, hi, m, size;
      algo_same{L1, L2}(base, lo, hi, size) && lo <= m ==> algo_same{L1, L2}(base, m, hi, size);
    lemma algo_same_then{L1, L2, L3}: \forall char* base, integer lo, hi, size;
      algo_same{L1, L2}(base, lo, hi, size) && algo_same{L2, L3}(base, lo, hi, size) ==>
      algo_same{L1, L3}(base, lo, hi, size);
    lemma algo_kept_more{L1, L2}: \forall char* base, char* out, integer len, m, n, size;
      algo_kept{L1, L2}(base, len, out, n, size) && len <= m ==> algo_kept{L1, L2}(base, m, out, n, size);
    lemma algo_kept_then{L1, L2, L3}: \forall char* base, char* out, integer len, n, size;
      algo_kept{L1, L2}(base, len, out, n, size) && algo_same{L2, L3}(out, 0, n, size) ==>
      algo_kept{L1, L3}(base, len, out, n, size);
    lemma algo_kept_next{L1, L2}: \forall char* base, char* out, integer len, n, size;
      algo_kept{L1, L2}(base, len, out, n, size) && 0 <= n <= len &&
      algo_copied{L1, L2}(base + len * size, out + n * size, size) ==>
      algo_kept{L1, L2}(base, len + 1, out, n + 1, size);
    lemma algo_kept_all{L}: \forall char* base, integer len, size;
      algo_kept{L, L}(base, len, base, len, size);
    // a slot before another ends where that one begins, or earlier
    lemma algo_next: \forall integer i, j, size; i < j && 0 < size ==> i * size + size <= j * size;
    // the elements in unchanged bytes
    lemma algo_same_bytes{L1, L2}: \forall char* base, integer lo, hi, size;
      0 <= lo && 0 < size && algo_unchanged{L1, L2}(base, lo * size, hi * size) ==>
      algo_same{L1, L2}(base, lo, hi, size);
 */
