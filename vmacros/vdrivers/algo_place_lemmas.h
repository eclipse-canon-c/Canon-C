/* algo_place_lemmas.h -- a byte of an array, named from a pointer into it, for
 * reverse's driver and sort's. The predicate is compare.h's; the lemma is proved.
 */
/*@
    lemma algo_place_one{L}: \forall char* b, char* q, integer x, i;
      algo_place(q, b, x) ==> \at(q[i], L) == \at(b[x + i], L);
 */
