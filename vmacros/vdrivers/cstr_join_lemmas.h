/* cstr_join_lemmas.h -- a C string that is not written over keeps its length,
 * for cstr_join's driver. The predicate is str_join.h's.
 */
/*@
    lemma cstr_strlen_kept{L1, L2}: \forall char* s;
      0 <= strlen{L1}(s) && cstr_kept{L1, L2}(s) ==> strlen{L2}(s) == strlen{L1}(s);
 */
