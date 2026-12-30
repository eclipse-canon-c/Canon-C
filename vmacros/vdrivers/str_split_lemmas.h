/* str_split_lemmas.h -- a part that stays where it is stays what it is, for
 * str_split's driver. The predicates are str_split.h's; every lemma is proved.
 */
/*@
    lemma str_past_kept{L1, L2}: \forall str_t s, str_t* parts, integer j, n;
      0 <= j <= n && str_parts_kept{L1, L2}(parts, n) ==> str_past{L1}(s, parts, j) == str_past{L2}(s, parts, j);
    lemma str_next_kept{L1, L2}: \forall str_t s, str_t* parts, integer j, n;
      0 <= j <= n && str_parts_kept{L1, L2}(parts, n) ==> str_next{L1}(s, parts, j) == str_next{L2}(s, parts, j);
    lemma str_run_kept{L1, L2}: \forall str_t s, integer at, n, char delim;
      str_text_kept{L1, L2}(s) && 0 <= at && 0 <= n && at + n <= s.len ==>
      (str_run{L1}(s, at, n, delim) <==> str_run{L2}(s, at, n, delim));
    lemma str_delims_kept{L1, L2}: \forall str_t s, integer from, to, char delim;
      str_text_kept{L1, L2}(s) && 0 <= from && to <= s.len ==> (str_delims{L1}(s, from, to, delim) <==> str_delims{L2}(s, from, to, delim));
    lemma str_nth_run_kept{L1, L2}: \forall str_t s, str_t* parts, integer j, n, char delim;
      0 <= j < n && str_parts_kept{L1, L2}(parts, n) && str_text_kept{L1, L2}(s) ==>
      (str_nth_run{L1}(s, parts, j, delim) <==> str_nth_run{L2}(s, parts, j, delim));
    lemma str_nth_field_kept{L1, L2}: \forall str_t s, str_t* parts, integer j, n, char delim;
      0 <= j < n && str_parts_kept{L1, L2}(parts, n) && str_text_kept{L1, L2}(s) ==>
      (str_nth_field{L1}(s, parts, j, delim) <==> str_nth_field{L2}(s, parts, j, delim));
    lemma str_runs_kept{L1, L2}: \forall str_t s, str_t* parts, integer n, char delim;
      str_runs{L1}(s, parts, n, delim) && str_parts_kept{L1, L2}(parts, n) && str_text_kept{L1, L2}(s) ==> str_runs{L2}(s, parts, n, delim);
    lemma str_fields_kept{L1, L2}: \forall str_t s, str_t* parts, integer n, char delim;
      str_fields{L1}(s, parts, n, delim) && str_parts_kept{L1, L2}(parts, n) && str_text_kept{L1, L2}(s) ==> str_fields{L2}(s, parts, n, delim);
 */
