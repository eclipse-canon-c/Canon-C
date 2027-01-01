(* The bits of the last word from the capacity on, by the place of each in the set. *)
intros. repeat match goal with v := _ |- _ => subst v end.
unfold P_bitset_pad_meaning, P_bitset_pad, P_bitset_bit_set, P_bitset_view, L_bitset_words_for in *. intros place Hi1 Hi2.
cbv zeta in *. repeat match goal with H : _ /\ _ |- _ => destruct H end.
match goal with V : ?m (shift ?b 2%Z) = Z.quot _ 64%Z |- _ => set (N := m (shift b 2%Z)) in *; set (C := m (shift b 1%Z)) in * end.
assert (QN := Z.quot_rem' (63 + C) 64). assert (RN := Z.rem_bound_pos (63 + C) 64 ltac:(lia) ltac:(lia)).
assert (QC := Z.quot_rem' C 64). assert (RC := Z.rem_bound_pos C 64 ltac:(lia) ltac:(lia)).
assert (QI := Z.quot_rem' place 64). assert (RI := Z.rem_bound_pos place 64 ltac:(lia) ltac:(lia)).
assert (EN : N = ((63 + C) ÷ 64)%Z) by (rewrite <- ?(Z.add_comm 63); assumption). rewrite <- EN in *.
set (R := Z.rem C 64) in *. set (K := Z.rem place 64) in *. set (I := (place ÷ 64)%Z) in *.
match goal with V : R = 0%Z \/ _ |- _ => destruct V as [V | V]; [exfalso; lia | ] end.
assert (EI : I = (N - 1)%Z) by lia. assert (RK : (R <= K)%Z) by lia.
match goal with V : lsr (?m (shift ?w ?j)) R = 0%Z |- _ =>
  replace j with I in V by lia; rewrite LSR in V by lia; set (X := m (shift w I)) in *;
  assert (WB : Z.testbit X K = false) by
    (replace K with (K - R + R)%Z by lia; rewrite <- Z.shiftr_spec by lia; rewrite V; apply Z.bits_0) end.
intro NN. apply NN. clear NN. rewrite LAND, LSL, Z.mul_1_l by lia. apply Z.bits_inj'. intros n Hn.
rewrite Z.land_spec, Z.bits_0. destruct (Z.eq_dec n K) as [-> | NK].
- rewrite WB. first [apply Bool.andb_false_r | reflexivity].
- rewrite (Z.pow2_bits_false K n) by lia. first [reflexivity | apply Bool.andb_false_r].
