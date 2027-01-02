(* A set whose last word is 0: that word moved down is 0, and so no bit is set from the capacity on. *)
assert (SAMEA : forall (m : addr -> addr) p v, map.Map.set m p v p = v).
{ intros m p v. unfold map.Map.set. destruct (why_decidable_eq p p); [reflexivity | congruence]. }
assert (SAMEZ : forall (m : addr -> Z) p v, map.Map.set m p v p = v).
{ intros m p v. unfold map.Map.set. destruct (why_decidable_eq p p); [reflexivity | congruence]. }
intros. repeat match goal with v := _ |- _ => subst v end.
unfold P_bitset_pad, P_bitset_mut, P_bitset_view, L_bitset_words_for in *. cbv zeta in *.
rewrite ?SAMEA, ?SAMEZ in *. repeat match goal with H : _ /\ _ |- _ => destruct H end.
right. match goal with |- lsr (?m (shift ?w ?j)) _ = 0%Z =>
  match goal with V : m (shift w ?k) = 0%Z |- _ => replace j with k by lia; rewrite V end end.
rewrite LSR by (apply Z.rem_nonneg; lia). apply Z.shiftr_0_l.
