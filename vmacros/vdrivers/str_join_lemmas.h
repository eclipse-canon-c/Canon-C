/* str_join_lemmas.h -- a part that is not written over still stands, for
 * str_join's driver. The predicates are str_join.h's; every lemma is proved.
 */
/*@
    lemma str_copied_kept{L1, L2}: \forall char* q, char* dest, integer at, n, first;
      0 <= at && at + n <= first && str_first_kept{L1, L2}(dest, first) &&
      (\forall integer k; 0 <= k < n ==> \at(q[k], L2) == \at(q[k], L1)) ==>
      (str_copied{L1}(q, dest, at, n) <==> str_copied{L2}(q, dest, at, n));
    lemma str_nth_stands_kept{L1, L2}: \forall char* dest, str_t* parts, integer j, count, first, str_t sep;
      0 <= j < count && str_first_kept{L1, L2}(dest, first) && str_texts_kept{L1, L2}(parts, count, sep) &&
      \at(parts[j].ptr, L2) == \at(parts[j].ptr, L1) && \at(parts[j].len, L2) == \at(parts[j].len, L1) &&
      str_joined{L2}(parts, j, sep.len) == str_joined{L1}(parts, j, sep.len) &&
      0 <= str_joined{L1}(parts, j, sep.len) && str_begins{L1}(parts, j, sep.len) <= first &&
      str_begins{L1}(parts, j, sep.len) + \at(parts[j].len, L1) <= first ==>
      (str_nth_stands{L1}(dest, parts, j, sep) <==> str_nth_stands{L2}(dest, parts, j, sep));
 */
