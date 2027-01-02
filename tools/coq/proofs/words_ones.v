(* A set whose words are all ones: each bit below the capacity lies in one of them, and is set. *)
intros. repeat match goal with v := _ |- _ => subst v end.
unfold P_bitset_bit_set, P_bitset_mut, P_bitset_view, L_bitset_words_for in *. cbv zeta in *.
repeat match goal with H : _ /\ _ |- _ => destruct H end.
match goal with V : ?f (shift ?b 2%Z) = Z.quot _ 64%Z |- _ => set (N := f (shift b 2%Z)) in *; set (C := f (shift b 1%Z)) in * end.
match goal with |- context [?m (shift ?w (?i ÷ 64)%Z)] => set (I := i) in *;
  assert (QN := Z.quot_rem' (63 + C) 64); assert (RN := Z.rem_bound_pos (63 + C) 64 ltac:(lia) ltac:(lia));
  assert (QI := Z.quot_rem' I 64); assert (RI := Z.rem_bound_pos I 64 ltac:(lia) ltac:(lia));
  assert (EN : N = ((63 + C) ÷ 64)%Z) by (rewrite <- ?(Z.add_comm 63); assumption);
  match goal with V : forall k, _ -> _ -> m (shift w k) = _ |- _ => rewrite V by lia end end.
set (K := Z.rem I 64) in *. rewrite LAND, LSL, Z.mul_1_l by lia. intro E.
apply (f_equal (fun t => Z.testbit t K)) in E. cbv beta in E. revert E.
change 18446744073709551615%Z with (Z.ones 64).
rewrite Z.land_spec, Z.bits_0, Z.pow2_bits_true, Z.ones_spec_low by lia. discriminate.
