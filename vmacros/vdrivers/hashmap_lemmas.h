/* hashmap_lemmas.h -- what the proof of data/hashmap/ is led by: a ring of
 * slots, what one store into it changes, and why a search may stop. What needs
 * an induction is an axiom here: what leads from a key back to its home
 * (hashmap_way), and how many slots are used, after a change of one, in a
 * stretch of empty ones, and where one is empty. Each is proved, by a loop, in
 * hashmap_facts_verify.h. The lemmas are proved. For a map whose names begin
 * with hashmap_, and a program that says HASHMAP_KEY_HASH and HASHMAP_KEY_SAME.
 */
/*@ axiomatic HashmapFacts {
      // by induction on d
      axiom hashmap_way{L}: \forall hashmap_slot* s, integer cap, integer j, integer d;
        0 < cap && hashmap_led_(s, cap) && 0 <= j < cap && s[j].occupied && 0 <= d <= s[j].psl && s[j].psl < cap ==>
        s[hm_before(j, d, cap)].occupied && s[hm_before(j, d, cap)].psl + d >= s[j].psl;
      // by induction on cap
      axiom hashmap_used_changed{L1, L2}: \forall hashmap_slot* s, integer cap, integer p; 0 <= p < cap &&
        (\forall integer j; 0 <= j < cap && j != p ==> (\at(s[j].occupied, L2) <==> \at(s[j].occupied, L1))) ==>
        hashmap_used_{L2}(s, cap) == hashmap_used_{L1}(s, cap) + (\at(s[p].occupied, L2) ? 1 : 0) - (\at(s[p].occupied, L1) ? 1 : 0);
      axiom hashmap_used_in{L}: \forall hashmap_slot* s, integer cap; 0 <= cap ==> 0 <= hashmap_used_(s, cap) <= cap;
      axiom hashmap_used_empty{L}: \forall hashmap_slot* s, integer cap; 0 <= cap && (\forall integer j; 0 <= j < cap ==> !s[j].occupied) ==>
        hashmap_used_(s, cap) == 0;
      axiom hashmap_used_one{L}: \forall hashmap_slot* s, integer cap, integer j; 0 <= j < cap && s[j].occupied ==> 1 <= hashmap_used_(s, cap);
      axiom hashmap_used_free{L}: \forall hashmap_slot* s, integer cap, integer start; 0 <= start < cap && hashmap_used_(s, cap) < cap ==>
        hashmap_ahead_(s, cap, start, 0);
      axiom hashmap_used_full{L}: \forall hashmap_slot* s, integer cap; 0 <= cap && (\forall integer j; 0 <= j < cap ==> s[j].occupied) ==>
        hashmap_used_(s, cap) == cap;
      // by induction on to
      axiom hashmap_used_skip{L}: \forall hashmap_slot* s, integer from, integer to; 0 <= from <= to && (\forall integer j; from <= j < to ==> !s[j].occupied) ==>
        hashmap_used_(s, to) == hashmap_used_(s, from);
    }

    // the ring
    lemma hm_before_after: \forall integer h, integer d, integer i, integer cap; 0 <= h < cap && 0 <= i <= d < cap ==>
      hm_before(hm_after(h, d, cap), d - i, cap) == hm_after(h, i, cap);
    lemma hm_after_in: \forall integer h, integer d, integer cap; 0 <= h < cap && 0 <= d < cap ==> 0 <= hm_after(h, d, cap) < cap;
    lemma hm_after_next: \forall integer h, integer d, integer cap; 0 <= h < cap && 0 <= d < cap - 1 ==>
      hm_after(h, d + 1, cap) == hm_next_of(hm_after(h, d, cap), cap);
    lemma hm_after_prev: \forall integer h, integer d, integer cap; 0 <= h < cap && 0 < d < cap ==>
      hm_after(h, d - 1, cap) == hm_prev_of(hm_after(h, d, cap), cap);
    lemma hm_prev_next: \forall integer j, integer cap; 0 <= j < cap ==> hm_prev_of(hm_next_of(j, cap), cap) == j;
    lemma hm_next_prev: \forall integer j, integer cap; 0 <= j < cap ==> hm_next_of(hm_prev_of(j, cap), cap) == j;
    lemma hm_next_in: \forall integer j, integer cap; 0 <= j < cap ==> 0 <= hm_next_of(j, cap) < cap;

    // where a key is, if it is anywhere; and what leads there
    lemma hashmap_at{L}: \forall hashmap_slot* s, integer cap, hashmap_key_t k, integer j; hashmap_placed_(s, cap) && 0 <= j < cap && hashmap_holds_(s, j, k) ==>
      0 <= s[j].psl < cap && 0 <= hm_home_of(hm_kept(HASHMAP_KEY_HASH(k)), cap) < cap &&
      j == hm_after(hm_home_of(hm_kept(HASHMAP_KEY_HASH(k)), cap), s[j].psl, cap);
    lemma hashmap_led_there{L}: \forall hashmap_slot* s, integer cap, hashmap_key_t k, integer j, integer i; 0 < cap && hashmap_placed_(s, cap) && hashmap_led_(s, cap) &&
      0 <= j < cap && hashmap_holds_(s, j, k) && 0 <= i <= s[j].psl ==>
      s[hm_after(hm_home_of(hm_kept(HASHMAP_KEY_HASH(k)), cap), i, cap)].occupied &&
      s[hm_after(hm_home_of(hm_kept(HASHMAP_KEY_HASH(k)), cap), i, cap)].psl >= i;
    // the search has gone all the way round, or it stops before: the key is nowhere
    lemma hashmap_round{L}: \forall hashmap_slot* s, integer cap, hashmap_key_t k; 0 < cap && hashmap_placed_(s, cap) &&
      (\forall integer e; 0 <= e < cap ==> !hashmap_holds_(s, hm_after(hm_home_of(hm_kept(HASHMAP_KEY_HASH(k)), cap), e, cap), k)) ==> hashmap_none_(s, cap, k);
    lemma hashmap_stop{L}: \forall hashmap_slot* s, integer cap, hashmap_key_t k, integer i; 0 < cap && hashmap_placed_(s, cap) && hashmap_led_(s, cap) && 0 <= i < cap &&
      (!s[hm_after(hm_home_of(hm_kept(HASHMAP_KEY_HASH(k)), cap), i, cap)].occupied || s[hm_after(hm_home_of(hm_kept(HASHMAP_KEY_HASH(k)), cap), i, cap)].psl < i) &&
      (\forall integer e; 0 <= e < i ==> !hashmap_holds_(s, hm_after(hm_home_of(hm_kept(HASHMAP_KEY_HASH(k)), cap), e, cap), k)) ==> hashmap_none_(s, cap, k);

    // an element is put into a slot
    lemma hashmap_placed_put{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, integer h, integer psl, hashmap_key_t k, hashmap_val_t v;
      hashmap_put_at_{L1, L2}(s, cap, p, h, psl, k, v) && hashmap_placed_{L1}(s, cap) && psl < cap && hashmap_hand_{L1}(s, cap, h, psl, k, p) ==>
      hashmap_placed_{L2}(s, cap);
    lemma hashmap_led_put{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, integer h, integer psl, hashmap_key_t k, hashmap_val_t v;
      hashmap_put_at_{L1, L2}(s, cap, p, h, psl, k, v) && hashmap_led_{L1}(s, cap) && psl < cap && hashmap_hand_{L1}(s, cap, h, psl, k, p) &&
      (\at(s[p].occupied, L1) ==> psl >= \at(s[p].psl, L1)) ==> hashmap_led_{L2}(s, cap);
    lemma hashmap_one_slot{L}: \forall hashmap_slot* s, integer cap, hashmap_key_t k, integer i, integer j; hashmap_once_(s, cap) && 0 <= i < cap && 0 <= j < cap &&
      hashmap_holds_(s, i, k) && hashmap_holds_(s, j, k) ==> i == j;
    lemma hashmap_one_value{L}: \forall hashmap_slot* s, integer cap, hashmap_key_t k, hashmap_val_t v, hashmap_val_t w; hashmap_once_(s, cap) &&
      hashmap_some_(s, cap, k, v) && hashmap_some_(s, cap, k, w) ==> v == w;
    lemma hashmap_none_else{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, integer h, integer psl, hashmap_key_t k, hashmap_val_t v, integer j;
      hashmap_put_at_{L1, L2}(s, cap, p, h, psl, k, v) && hashmap_none_{L1}(s, cap, k) && 0 <= j < cap && j != p && \at(s[j].occupied, L2) ==>
      !HASHMAP_KEY_SAME(\at(s[j].key, L2), k);
    lemma hashmap_once_others{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, integer h, integer psl, hashmap_key_t k, hashmap_val_t v, integer i, integer j;
      hashmap_put_at_{L1, L2}(s, cap, p, h, psl, k, v) && hashmap_once_{L1}(s, cap) && 0 <= i < cap && 0 <= j < cap && i != j && i != p && j != p &&
      \at(s[i].occupied, L2) && \at(s[j].occupied, L2) ==> !HASHMAP_KEY_SAME(\at(s[i].key, L2), \at(s[j].key, L2));
    lemma hashmap_once_put{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, integer h, integer psl, hashmap_key_t k, hashmap_val_t v;
      hashmap_put_at_{L1, L2}(s, cap, p, h, psl, k, v) && hashmap_once_{L1}(s, cap) && hashmap_none_{L1}(s, cap, k) ==> hashmap_once_{L2}(s, cap);
    lemma hashmap_order_put{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, integer h, integer psl, hashmap_key_t k, hashmap_val_t v;
      hashmap_put_at_{L1, L2}(s, cap, p, h, psl, k, v) && hashmap_order_{L1}(s, cap) && hashmap_none_{L1}(s, cap, k) &&
      psl < cap && hashmap_hand_{L1}(s, cap, h, psl, k, p) && (\at(s[p].occupied, L1) ==> psl >= \at(s[p].psl, L1)) ==> hashmap_order_{L2}(s, cap);
    // what the slots hold then: one more, or the one that was there is in the hand
    lemma hashmap_some_into{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, integer h, integer psl, hashmap_key_t k, hashmap_val_t v, hashmap_key_t kk, hashmap_val_t vv;
      hashmap_put_at_{L1, L2}(s, cap, p, h, psl, k, v) && !\at(s[p].occupied, L1) ==>
      (hashmap_some_{L2}(s, cap, kk, vv) <==> hashmap_here_{L1}(s, cap, k, v, kk, vv));
    lemma hashmap_some_swap{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, integer h, integer psl, hashmap_key_t k, hashmap_val_t v, hashmap_key_t kk, hashmap_val_t vv;
      hashmap_put_at_{L1, L2}(s, cap, p, h, psl, k, v) && \at(s[p].occupied, L1) ==>
      (hashmap_here_{L2}(s, cap, \at(s[p].key, L1), \at(s[p].value, L1), kk, vv) <==> hashmap_here_{L1}(s, cap, k, v, kk, vv));
    lemma hashmap_none_swap{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, integer h, integer psl, hashmap_key_t k, hashmap_val_t v;
      hashmap_put_at_{L1, L2}(s, cap, p, h, psl, k, v) && \at(s[p].occupied, L1) && hashmap_once_{L1}(s, cap) && hashmap_none_{L1}(s, cap, k) ==>
      hashmap_none_{L2}(s, cap, \at(s[p].key, L1));
    lemma hashmap_ahead_more{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, integer h, integer psl, hashmap_key_t k, hashmap_val_t v, integer start, integer i;
      hashmap_put_at_{L1, L2}(s, cap, p, h, psl, k, v) && \at(s[p].occupied, L1) && 0 <= start < cap && 0 <= i < cap &&
      p == hm_after(start, i, cap) && hashmap_ahead_{L1}(s, cap, start, i) ==> hashmap_ahead_{L2}(s, cap, start, i + 1);
    lemma hashmap_ahead_next{L}: \forall hashmap_slot* s, integer cap, integer start, integer i;
      s[hm_after(start, i, cap)].occupied && hashmap_ahead_(s, cap, start, i) ==> hashmap_ahead_(s, cap, start, i + 1);

    // no slot changes
    lemma hashmap_order_kept{L1, L2}: \forall hashmap_slot* s, integer cap; hashmap_kept_{L1, L2}(s, cap) && hashmap_order_{L1}(s, cap) ==> hashmap_order_{L2}(s, cap);
    lemma hashmap_used_kept{L1, L2}: \forall hashmap_slot* s, integer cap; 0 < cap && hashmap_kept_{L1, L2}(s, cap) ==> hashmap_used_{L2}(s, cap) == hashmap_used_{L1}(s, cap);
    lemma hashmap_none_kept{L1, L2}: \forall hashmap_slot* s, integer cap, hashmap_key_t k; hashmap_kept_{L1, L2}(s, cap) && hashmap_none_{L1}(s, cap, k) ==> hashmap_none_{L2}(s, cap, k);
    lemma hashmap_some_kept{L1, L2}: \forall hashmap_slot* s, integer cap, hashmap_key_t k, hashmap_val_t v; hashmap_kept_{L1, L2}(s, cap) ==>
      (hashmap_some_{L2}(s, cap, k, v) <==> hashmap_some_{L1}(s, cap, k, v));
    // one value does
    lemma hashmap_order_renewed{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, hashmap_val_t n; hashmap_renewed_{L1, L2}(s, cap, p, n) && hashmap_order_{L1}(s, cap) ==>
      hashmap_order_{L2}(s, cap);
    lemma hashmap_used_renewed{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, hashmap_val_t n; hashmap_renewed_{L1, L2}(s, cap, p, n) ==>
      hashmap_used_{L2}(s, cap) == hashmap_used_{L1}(s, cap);
    lemma hashmap_some_renewed{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, hashmap_val_t n, hashmap_key_t k, hashmap_val_t v;
      hashmap_renewed_{L1, L2}(s, cap, p, n) && \at(s[p].occupied, L1) && !HASHMAP_KEY_SAME(\at(s[p].key, L1), k) ==>
      (hashmap_some_{L2}(s, cap, k, v) <==> hashmap_some_{L1}(s, cap, k, v));

    // the element of the next slot, one nearer to its home, goes into the hole, and the next slot is the hole
    lemma hashmap_placed_moved{L1, L2}: \forall hashmap_slot* s, integer cap, integer hole;
      hashmap_moved_{L1, L2}(s, cap, hole) && 1 < cap && hashmap_placed_{L1}(s, cap) ==> hashmap_placed_{L2}(s, cap);
    lemma hashmap_led_moved{L1, L2}: \forall hashmap_slot* s, integer cap, integer hole;
      hashmap_moved_{L1, L2}(s, cap, hole) && 1 < cap && hashmap_placed_{L1}(s, cap) && \at(s[hole].occupied, L1) && hashmap_led_{L1}(s, cap) ==> hashmap_led_{L2}(s, cap);
    lemma hashmap_once_moved{L1, L2}: \forall hashmap_slot* s, integer cap, integer hole;
      hashmap_moved_{L1, L2}(s, cap, hole) && 1 < cap && hashmap_once_but_{L1}(s, cap, hole) ==> hashmap_once_but_{L2}(s, cap, hm_next_of(hole, cap));
    lemma hashmap_none_moved{L1, L2}: \forall hashmap_slot* s, integer cap, integer hole, hashmap_key_t k;
      hashmap_moved_{L1, L2}(s, cap, hole) && 1 < cap && hashmap_none_but_{L1}(s, cap, hole, k) ==> hashmap_none_but_{L2}(s, cap, hm_next_of(hole, cap), k);
    lemma hashmap_some_moved{L1, L2}: \forall hashmap_slot* s, integer cap, integer hole, hashmap_key_t k, hashmap_val_t v;
      hashmap_moved_{L1, L2}(s, cap, hole) && 1 < cap ==>
      (hashmap_some_but_{L2}(s, cap, hm_next_of(hole, cap), k, v) <==> hashmap_some_but_{L1}(s, cap, hole, k, v));

    // and as many slots are used
    lemma hashmap_used_put{L1, L2}: \forall hashmap_slot* s, integer cap, integer p, integer h, integer psl, hashmap_key_t k, hashmap_val_t v;
      hashmap_put_at_{L1, L2}(s, cap, p, h, psl, k, v) ==> hashmap_used_{L2}(s, cap) == hashmap_used_{L1}(s, cap) + (\at(s[p].occupied, L1) ? 0 : 1);
    lemma hashmap_used_moved{L1, L2}: \forall hashmap_slot* s, integer cap, integer hole;
      hashmap_moved_{L1, L2}(s, cap, hole) && \at(s[hole].occupied, L1) ==> hashmap_used_{L2}(s, cap) == hashmap_used_{L1}(s, cap);

    // the hole is emptied
    lemma hashmap_used_emptied{L1, L2}: \forall hashmap_slot* s, integer cap, integer hole;
      hashmap_emptied_{L1, L2}(s, cap, hole) && \at(s[hole].occupied, L1) ==> hashmap_used_{L2}(s, cap) == hashmap_used_{L1}(s, cap) - 1;
    lemma hashmap_placed_emptied{L1, L2}: \forall hashmap_slot* s, integer cap, integer hole;
      hashmap_emptied_{L1, L2}(s, cap, hole) && hashmap_placed_{L1}(s, cap) ==> hashmap_placed_{L2}(s, cap);
    lemma hashmap_led_emptied{L1, L2}: \forall hashmap_slot* s, integer cap, integer hole;
      hashmap_emptied_{L1, L2}(s, cap, hole) && hashmap_led_{L1}(s, cap) &&
      (hm_next_of(hole, cap) != hole && \at(s[hm_next_of(hole, cap)].occupied, L1) ==> \at(s[hm_next_of(hole, cap)].psl, L1) == 0) ==> hashmap_led_{L2}(s, cap);
    lemma hashmap_once_emptied{L1, L2}: \forall hashmap_slot* s, integer cap, integer hole;
      hashmap_emptied_{L1, L2}(s, cap, hole) && hashmap_once_but_{L1}(s, cap, hole) ==> hashmap_once_{L2}(s, cap);
    lemma hashmap_none_emptied{L1, L2}: \forall hashmap_slot* s, integer cap, integer hole, hashmap_key_t k;
      hashmap_emptied_{L1, L2}(s, cap, hole) && hashmap_none_but_{L1}(s, cap, hole, k) ==> hashmap_none_{L2}(s, cap, k);
    lemma hashmap_some_emptied{L1, L2}: \forall hashmap_slot* s, integer cap, integer hole, hashmap_key_t k, hashmap_val_t v;
      hashmap_emptied_{L1, L2}(s, cap, hole) ==> (hashmap_some_{L2}(s, cap, k, v) <==> hashmap_some_but_{L1}(s, cap, hole, k, v));
    // at the start: the one that goes is the hole
    lemma hashmap_none_first{L}: \forall hashmap_slot* s, integer cap, integer p; hashmap_once_(s, cap) && 0 <= p < cap && s[p].occupied ==>
      hashmap_none_but_(s, cap, p, s[p].key);
    lemma hashmap_some_first{L}: \forall hashmap_slot* s, integer cap, integer p, hashmap_key_t k, hashmap_val_t v; hashmap_once_(s, cap) && 0 <= p < cap && s[p].occupied ==>
      (hashmap_some_but_(s, cap, p, k, v) <==> hashmap_some_(s, cap, k, v) && !HASHMAP_KEY_SAME(s[p].key, k));
 */
