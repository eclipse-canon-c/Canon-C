(* The bits of one word, counted in it and counted in the set. The goal may have the
   sum's terms, and its two sides, in either order. *)
try match goal with |- ONES _ = _ => symmetry end.
try match goal with |- (L_bits_count _ + _)%Z = _ => rewrite Z.add_comm end.
match goal with |- (_ + L_bits_count ?w)%Z = _ => set (W := w) in * end.
match goal with
| |- (ONES (64 * ?j) + _)%Z = _ => set (I := j) in *
| |- (ONES (?j * 64) + _)%Z = _ => set (I := j) in *
end.
pose (UPTO := fun n => ONES (64 * I + n)%Z).
assert (BIT : forall k m, m = (1 + k)%Z -> (0 <= k)%Z -> (k < 64)%Z -> UPTO m = (UPTO k + L_bits_one W k)%Z).
{ intros k m -> Hk L. unfold UPTO. destruct (STEP (64 * I + k)%Z ltac:(lia)) as [S0 S1].
  assert (QK := Z.quot_rem' (64 * I + k) 64). assert (RK := Z.rem_bound_pos (64 * I + k) 64 ltac:(lia) ltac:(lia)).
  assert (ER : Z.rem (64 * I + k) 64 = k) by lia. assert (EQ : ((64 * I + k) ÷ 64)%Z = I) by lia. rewrite ER, EQ in S0, S1. fold W in S0, S1.
  destruct (L_bits_one'def W k) as [D0 D1]. cbv zeta in D0, D1. replace (64 * I + (1 + k))%Z with (64 * I + k + 1)%Z by lia.
  assert (SW : land W (lsl 1 k) = land (lsl 1 k) W) by (rewrite !LAND; apply Z.land_comm). rewrite SW in D0, D1.
  destruct (Z.eq_dec (land (lsl 1 k) W) 0) as [Z0 | Z1]; [rewrite (S0 Z0), (D0 Z0) | rewrite (S1 Z1), (D1 Z1)]; lia. }
assert (BYTE : forall k m, m = (8 + k)%Z -> (0 <= k)%Z -> (k <= 56)%Z -> UPTO m = (UPTO k + L_bits_eight W k)%Z).
{ intros k m -> Hk L. unfold L_bits_eight.
  repeat match goal with |- context [L_bits_one W (k + ?c)%Z] => rewrite (Z.add_comm k c) end.
  assert (STEP0 := BIT k (1 + k)%Z eq_refl ltac:(lia) ltac:(lia)). assert (STEP1 := BIT (1 + k)%Z (2 + k)%Z ltac:(lia) ltac:(lia) ltac:(lia)).
  assert (STEP2 := BIT (2 + k)%Z (3 + k)%Z ltac:(lia) ltac:(lia) ltac:(lia)). assert (STEP3 := BIT (3 + k)%Z (4 + k)%Z ltac:(lia) ltac:(lia) ltac:(lia)).
  assert (STEP4 := BIT (4 + k)%Z (5 + k)%Z ltac:(lia) ltac:(lia) ltac:(lia)). assert (STEP5 := BIT (5 + k)%Z (6 + k)%Z ltac:(lia) ltac:(lia) ltac:(lia)).
  assert (STEP6 := BIT (6 + k)%Z (7 + k)%Z ltac:(lia) ltac:(lia) ltac:(lia)). assert (STEP7 := BIT (7 + k)%Z (8 + k)%Z ltac:(lia) ltac:(lia) ltac:(lia)).
  clearbody UPTO. lia. }
assert (PART0 := BYTE 0%Z 8%Z eq_refl ltac:(lia) ltac:(lia)). assert (PART1 := BYTE 8%Z 16%Z eq_refl ltac:(lia) ltac:(lia)).
assert (PART2 := BYTE 16%Z 24%Z eq_refl ltac:(lia) ltac:(lia)). assert (PART3 := BYTE 24%Z 32%Z eq_refl ltac:(lia) ltac:(lia)).
assert (PART4 := BYTE 32%Z 40%Z eq_refl ltac:(lia) ltac:(lia)). assert (PART5 := BYTE 40%Z 48%Z eq_refl ltac:(lia) ltac:(lia)).
assert (PART6 := BYTE 48%Z 56%Z eq_refl ltac:(lia) ltac:(lia)). assert (PART7 := BYTE 56%Z 64%Z eq_refl ltac:(lia) ltac:(lia)).
unfold L_bits_count.
match goal with |- (ONES ?a + _)%Z = ONES ?b =>
  replace (ONES a) with (UPTO 0%Z) by (unfold UPTO; f_equal; lia);
  replace (ONES b) with (UPTO 64%Z) by (unfold UPTO; f_equal; lia) end.
clearbody UPTO. lia.
