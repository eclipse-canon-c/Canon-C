(* The sum of a number's bits is what bits_count counts, and what the code gives. *)
assert (CNT0 : forall v m, (m <= 0)%Z -> L_bits_count v m = 0%Z) by (intros v m Hm; exact (proj1 (L_bits_count_def v m) Hm)).
assert (CNT : forall v m, (0 < m)%Z -> L_bits_count v m = (L_bits_count v (m - 1) + Z.b2z (Z.testbit v (m - 1)))%Z).
{ intros v m Hm. destruct (L_bits_count_def v m) as [_ HV]. specialize (HV ltac:(lia)). cbv zeta in HV.
  match type of HV with context [lsl 1%Z ?t] => replace t with (m - 1)%Z in HV by lia end. destruct HV as [HC HS].
  destruct (Z.testbit v (m - 1)) eqn:T.
  - apply HS. apply SET; [lia | exact T].
  - apply HC. destruct (Z.eq_dec (land v (lsl 1%Z (m - 1)%Z)) 0%Z) as [E | N]; [exact E | exfalso].
    apply SET in N; [ | lia]. rewrite T in N. discriminate. }
assert (COUNT : forall x n, L_bits_count x (Z.of_nat n) = SUM (BITS x 0 n)).
{ intros x n. induction n as [ | n IH]; [apply CNT0; lia | ].
  rewrite CNT by lia. replace (Z.of_nat (S n) - 1)%Z with (Z.of_nat n) by lia. rewrite IH.
  unfold BITS. rewrite seq_S, map_app, SUMAPP. f_equal. change (0 + n)%nat with n.
  change (SUM (map (fun i => Z.b2z (Z.testbit x (Z.of_nat i))) (n :: nil))) with (Z.b2z (Z.testbit x (Z.of_nat n)) + 0)%Z. ring. }
replace (L_bits_count X 64%Z) with (SUM l) by (symmetry; exact (COUNT X 64%nat)).
rewrite E4, S0, ?U32. first [reflexivity | apply Z.mod_small; lia | symmetry; apply Z.mod_small; lia].
