/* algo_lemmas.h -- products, for the drivers of algo/'s modules that move
 * elements: filter, map, reverse, sort and unique (VERIFY-374).
 */
/*@
    // a product grows with its factor
    lemma algo_grows: \forall integer a, b, c; a <= b && 0 <= c ==> a * c <= b * c;
    lemma algo_before: \forall integer a, b, c; 0 <= c && a * c < b * c ==> a < b;
    // the i-th of n slots of size bytes ends where a later one, or the end, begins
    lemma algo_slot: \forall integer i, n, size; 0 <= i < n && 0 < size ==>
      0 <= i * size && i * size + size <= n * size;
 */
