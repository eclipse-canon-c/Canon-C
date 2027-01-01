(* The bits of one word, counted in it and counted in the set. *)
match goal with |- (_ + L_bits_count ?w 64)%Z = _ => set (W := w) in * end.
match goal with V : (0 <= ?j)%Z |- (ONES (64 * ?j) + _)%Z = _ => set (I := j) in * end.
assert (PART : forall k, (0 <= k)%Z -> (k <= 64)%Z -> ONES (64 * I + k)%Z = (ONES (64 * I) + L_bits_count W k)%Z).
{ apply (natlike_ind (fun k => (k <= 64)%Z -> ONES (64 * I + k)%Z = (ONES (64 * I) + L_bits_count W k)%Z)).
  - intros _. destruct (L_bits_count_def W 0) as [D _]. cbv zeta in D. rewrite (D ltac:(lia)). rewrite !Z.add_0_r. reflexivity.
  - intros k Hk IH L. destruct (STEP (64 * I + k)%Z ltac:(lia)) as [S0 S1].
    assert (QK := Z.quot_rem' (64 * I + k) 64). assert (RK := Z.rem_bound_pos (64 * I + k) 64 ltac:(lia) ltac:(lia)).
    assert (ER : Z.rem (64 * I + k) 64 = k) by lia. assert (EQ : ((64 * I + k) ÷ 64)%Z = I) by lia. rewrite ER, EQ in S0, S1. fold W in S0, S1.
    destruct (L_bits_count_def W (Z.succ k)) as [_ D]. cbv zeta in D. assert (EX : (Z.opp 1 + Z.succ k)%Z = k) by lia. rewrite ?EX in D.
    destruct (D ltac:(lia)) as [D0 D1]. replace (64 * I + Z.succ k)%Z with (64 * I + k + 1)%Z by lia.
    assert (SW : land W (lsl 1 k) = land (lsl 1 k) W) by (rewrite !LAND; apply Z.land_comm). rewrite SW in D0, D1.
    destruct (Z.eq_dec (land (lsl 1 k) W) 0) as [Z0 | Z1]; [rewrite (S0 Z0), (D0 Z0) | rewrite (S1 Z1), (D1 Z1)]; rewrite IH by lia; lia. }
replace (64 * (1 + I))%Z with (64 * I + 64)%Z by lia. symmetry. apply PART; lia.
