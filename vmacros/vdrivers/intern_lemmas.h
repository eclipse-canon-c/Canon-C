/* intern_lemmas.h -- what intern_string's proof is led by. One fact needs an
 * induction and is an axiom here: a text's hash is a function of its bytes. It
 * is proved, by a loop, in intern_alike_verify.h. The lemmas are proved.
 */
/*@ axiomatic InternAlike {
      axiom intern_fnv_alike{L1, L2}: \forall char* a, char* b, integer n; 0 <= n ==>
        (\forall integer k; 0 <= k < n ==> \at(a[k], L1) == \at(b[k], L2)) ==> intern_fnv{L1}(a, n) == intern_fnv{L2}(b, n);
    }

    // and of as many of them as there are: of none, the same number
    lemma intern_fnv_alike_any{L1, L2}: \forall char* a, char* b, integer n;
      (\forall integer k; 0 <= k < n ==> \at(a[k], L1) == \at(b[k], L2)) ==> intern_fnv{L1}(a, n) == intern_fnv{L2}(b, n);
    lemma intern_places_in: \forall integer h, i, cap; 0 <= h < cap && 0 <= i < cap ==>
      0 <= intern_places(h, i, cap) < cap && intern_after(h, intern_places(h, i, cap), cap) == i;
    lemma intern_after_in: \forall integer h, d, cap; 0 <= h < cap && 0 <= d < cap ==>
      0 <= intern_after(h, d, cap) < cap && intern_places(h, intern_after(h, d, cap), cap) == d;
    lemma intern_rest_in: \forall integer x, cap; 0 <= x && 0 < cap ==> 0 <= x % cap < cap;
    lemma intern_hashed_in{L}: \forall char* s, integer n; 0 < intern_hashed(s, n);
    lemma intern_home_in{L}: \forall char* s, integer n, cap; 0 < cap ==> 0 <= intern_home(s, n, cap) < cap;
    lemma intern_home_same{L}: \forall char* a, char* b, integer n, cap;
      str_same(a, b, n) ==> intern_home(a, n, cap) == intern_home(b, n, cap);

    // an empty slot on the way: the text is not in the table
    lemma intern_walked_empty{L}: \forall str_t* table, integer cap, char* s, integer n, integer probes;
      0 < cap && 0 <= n && 0 <= probes < cap && intern_reached(table, cap) && intern_walked(table, cap, s, n, probes) &&
      table[intern_after(intern_home(s, n, cap), probes, cap)].ptr == \null ==> intern_new(table, cap, s, n);
    // none, all the way round: no slot is empty, and none holds it
    lemma intern_walked_round{L}: \forall str_t* table, integer cap, char* s, integer n, i;
      0 < cap && 0 <= n && intern_walked(table, cap, s, n, cap) && 0 <= i < cap ==>
      i == intern_after(intern_home(s, n, cap), intern_places(intern_home(s, n, cap), i, cap), cap) && table[i].ptr != \null && !intern_holds(table, i, s, n);
    lemma intern_walked_full{L}: \forall str_t* table, integer cap, char* s, integer n;
      0 < cap && 0 <= n && intern_walked(table, cap, s, n, cap) ==> intern_full(table, cap) && intern_new(table, cap, s, n);

    // a text has one slot at the most
    lemma intern_same_both{L}: \forall char* a, char* b, char* s, integer n;
      str_same(a, s, n) && str_same(b, s, n) ==> str_same(a, b, n);
    lemma intern_holds_both{L}: \forall str_t* table, integer i, j, char* s, integer n;
      intern_holds(table, i, s, n) && intern_holds(table, j, s, n) ==> intern_holds(table, i, table[j].ptr, table[j].len);
    lemma intern_one_slot{L}: \forall str_t* table, integer cap, char* s, integer n, i, j;
      intern_once(table, cap) && 0 <= i < cap && 0 <= j < cap && intern_holds(table, i, s, n) && intern_holds(table, j, s, n) ==> i == j;

    // the byte that ends a text is where it was
    lemma intern_end_kept{L1, L2}: \forall char* s, integer n;
      0 <= n && intern_text_kept{L1, L2}(s, n) && \at(s[n], L1) == 0 ==> \at(s[n], L2) == 0;

    // whether two texts are the same does not change where neither does, nor where one is put elsewhere
    lemma intern_same_kept{L1, L2}: \forall char* a, char* b, integer n;
      intern_text_kept{L1, L2}(a, n) && intern_text_kept{L1, L2}(b, n) ==> (str_same{L2}(a, b, n) <==> str_same{L1}(a, b, n));
    lemma intern_same_put{L1, L2}: \forall char* a, char* s, char* t, integer n;
      intern_text_kept{L1, L2}(a, n) && intern_put{L1, L2}(s, t, n) ==> (str_same{L2}(a, t, n) <==> str_same{L1}(a, s, n));
    lemma intern_same_put_too{L1, L2}: \forall char* a, char* s, char* t, integer n;
      intern_text_kept{L1, L2}(a, n) && intern_put{L1, L2}(s, t, n) ==> (str_same{L2}(t, a, n) <==> str_same{L1}(a, s, n));
    // a slot that is not j, and the text in it
    lemma intern_slot_kept{L1, L2}: \forall str_t* table, integer cap, j, i;
      intern_rest_kept{L1, L2}(table, cap, j) && 0 <= i < cap && i != j ==>
      \at(table[i].ptr, L1) == \at(table[i].ptr, L2) && \at(table[i].len, L1) == \at(table[i].len, L2) &&
      (\at(table[i].ptr, L2) != \null ==> intern_text_kept{L1, L2}(\at(table[i].ptr, L2), \at(table[i].len, L2)));
    // what a slot holds afterwards it held before, or it is the new text
    lemma intern_holds_old{L1, L2}: \forall str_t* table, integer cap, j, char* s, integer n, i, k;
      intern_more{L1, L2}(table, cap, j, s, n) && 0 <= i < cap && 0 <= k < cap && i != j && k != j && \at(table[k].ptr, L2) != \null &&
      intern_holds{L2}(table, i, \at(table[k].ptr, L2), \at(table[k].len, L2)) ==>
      intern_holds{L1}(table, i, \at(table[k].ptr, L1), \at(table[k].len, L1));
    lemma intern_holds_new{L1, L2}: \forall str_t* table, integer cap, j, char* s, integer n, i;
      intern_more{L1, L2}(table, cap, j, s, n) && 0 <= i < cap && i != j &&
      intern_holds{L2}(table, i, \at(table[j].ptr, L2), \at(table[j].len, L2)) ==> intern_holds{L1}(table, i, s, n);
    lemma intern_holds_new_too{L1, L2}: \forall str_t* table, integer cap, j, char* s, integer n, k;
      intern_more{L1, L2}(table, cap, j, s, n) && 0 <= k < cap && k != j && \at(table[k].ptr, L2) != \null &&
      intern_holds{L2}(table, j, \at(table[k].ptr, L2), \at(table[k].len, L2)) ==> intern_holds{L1}(table, k, s, n);
    // where no slot and no text changes, the table is as good as it was
    lemma intern_holds_kept{L1, L2}: \forall str_t* table, integer cap, i, k;
      intern_rest_kept{L1, L2}(table, cap, -1) && 0 <= i < cap && 0 <= k < cap && \at(table[k].ptr, L2) != \null &&
      intern_holds{L2}(table, i, \at(table[k].ptr, L2), \at(table[k].len, L2)) ==>
      intern_holds{L1}(table, i, \at(table[k].ptr, L1), \at(table[k].len, L1));
    lemma intern_once_kept{L1, L2}: \forall str_t* table, integer cap;
      intern_rest_kept{L1, L2}(table, cap, -1) && intern_once{L1}(table, cap) ==> intern_once{L2}(table, cap);
    lemma intern_home_still{L1, L2}: \forall str_t* table, integer cap, i;
      intern_rest_kept{L1, L2}(table, cap, -1) && 0 <= i < cap && \at(table[i].ptr, L2) != \null ==>
      intern_home{L2}(\at(table[i].ptr, L2), \at(table[i].len, L2), cap) == intern_home{L1}(\at(table[i].ptr, L1), \at(table[i].len, L1), cap);
    lemma intern_reached_kept{L1, L2}: \forall str_t* table, integer cap;
      intern_rest_kept{L1, L2}(table, cap, -1) && intern_reached{L1}(table, cap) ==> intern_reached{L2}(table, cap);

    // two of the others differ as before,
    lemma intern_once_old{L1, L2}: \forall str_t* table, integer cap, j, char* s, integer n, i, k;
      intern_more{L1, L2}(table, cap, j, s, n) && intern_once{L1}(table, cap) &&
      0 <= i < cap && 0 <= k < cap && i != k && i != j && k != j && \at(table[k].ptr, L2) != \null ==>
      !intern_holds{L2}(table, i, \at(table[k].ptr, L2), \at(table[k].len, L2));
    // and the new one from each, for it was not there
    lemma intern_once_new{L1, L2}: \forall str_t* table, integer cap, j, char* s, integer n, i;
      intern_more{L1, L2}(table, cap, j, s, n) && intern_new{L1}(table, cap, s, n) &&
      0 <= i < cap && i != j ==> !intern_holds{L2}(table, i, \at(table[j].ptr, L2), \at(table[j].len, L2));
    lemma intern_once_new_other{L1, L2}: \forall str_t* table, integer cap, j, char* s, integer n, k;
      intern_more{L1, L2}(table, cap, j, s, n) && intern_new{L1}(table, cap, s, n) &&
      0 <= k < cap && k != j && \at(table[k].ptr, L2) != \null ==> !intern_holds{L2}(table, j, \at(table[k].ptr, L2), \at(table[k].len, L2));
    lemma intern_once_more{L1, L2}: \forall str_t* table, integer cap, j, char* s, integer n;
      intern_more{L1, L2}(table, cap, j, s, n) && intern_once{L1}(table, cap) &&
      intern_new{L1}(table, cap, s, n) ==> intern_once{L2}(table, cap);

    // each text is looked for from the same slot as before, and the new one from s's
    lemma intern_home_kept{L1, L2}: \forall str_t* table, integer cap, j, char* s, integer n, i;
      intern_more{L1, L2}(table, cap, j, s, n) && 0 <= i < cap && i != j && \at(table[i].ptr, L2) != \null ==>
      intern_home{L2}(\at(table[i].ptr, L2), \at(table[i].len, L2), cap) == intern_home{L1}(\at(table[i].ptr, L1), \at(table[i].len, L1), cap);
    lemma intern_home_new{L1, L2}: \forall str_t* table, integer cap, j, char* s, integer n;
      intern_more{L1, L2}(table, cap, j, s, n) ==> intern_home{L2}(\at(table[j].ptr, L2), \at(table[j].len, L2), cap) == intern_home{L1}(s, n, cap);
    lemma intern_used_kept{L1, L2}: \forall str_t* table, integer cap, j, char* s, integer n, i;
      intern_more{L1, L2}(table, cap, j, s, n) && 0 <= i < cap && \at(table[i].ptr, L1) != \null ==> \at(table[i].ptr, L2) != \null;
    lemma intern_reached_more{L1, L2}: \forall str_t* table, integer cap, j, char* s, integer n, integer probes;
      intern_more{L1, L2}(table, cap, j, s, n) && intern_reached{L1}(table, cap) &&
      0 <= probes < cap && j == intern_after(intern_home{L1}(s, n, cap), probes, cap) &&
      intern_walked{L1}(table, cap, s, n, probes) ==>
      intern_reached{L2}(table, cap);
 */
