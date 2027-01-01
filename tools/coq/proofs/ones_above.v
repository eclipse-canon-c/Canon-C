(* From the capacity on no bit is set, so that none is counted. *)
unfold P_bitset_pad_meaning, P_bitset_bit_set, P_bitset_view, L_bitset_words_for in *. cbv zeta in *.
repeat match goal with H : _ /\ _ |- _ => destruct H end.
match goal with V : ?m (shift ?b 2%Z) = Z.quot _ 64%Z |- _ => set (N := m (shift b 2%Z)) in *; set (C := m (shift b 1%Z)) in * end.
assert (QN := Z.quot_rem' (63 + C) 64). assert (RN := Z.rem_bound_pos (63 + C) 64 ltac:(lia) ltac:(lia)).
assert (EN : N = ((63 + C) ÷ 64)%Z) by (rewrite <- ?(Z.add_comm 63); assumption). rewrite <- EN in *.
assert (UP : forall k, (0 <= k)%Z -> (C + k <= 64 * N)%Z -> ONES (C + k)%Z = ONES C).
{ apply (natlike_ind (fun k => (C + k <= 64 * N)%Z -> ONES (C + k)%Z = ONES C)).
  - intros _. f_equal. lia.
  - intros k Hk IH L. destruct (STEP (C + k)%Z ltac:(lia)) as [S0 _].
    replace (C + Z.succ k)%Z with (C + k + 1)%Z by lia. rewrite S0; [apply IH; lia | ].
    match goal with M : _ |- _ => specialize (M (C + k)%Z ltac:(lia) ltac:(lia));
      match type of M with ~ (?u <> 0%Z) => destruct (Z.eq_dec u 0) as [Z0 | Z1] end;
      [exact Z0 | exfalso; exact (M Z1)] end. }
replace (64 * N)%Z with (C + (64 * N - C))%Z by lia. apply UP; lia.
