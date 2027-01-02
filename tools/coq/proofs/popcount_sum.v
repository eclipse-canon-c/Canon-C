(* The sum of a number's bits is what bits_count says, one and one and then eight by eight, and what the code gives. *)
assert (ONE : forall v k, (0 <= k)%Z -> L_bits_one v k = Z.b2z (Z.testbit v k)).
{ intros v k Hk. destruct (L_bits_one_def v k) as [HC HS]. cbv zeta in HC, HS. destruct (Z.testbit v k) eqn:T.
  - apply HS. apply SET; [lia | exact T].
  - apply HC. destruct (Z.eq_dec (land v (lsl 1%Z k)) 0%Z) as [E | N]; [exact E | exfalso].
    apply SET in N; [ | lia]. rewrite T in N. discriminate. }
assert (OCT : forall v k n, k = Z.of_nat n -> L_bits_eight v k = SUM (BITS v n 8)).
{ intros v k n ->. unfold L_bits_eight. rewrite !ONE by lia. unfold BITS, SUM. cbn [seq map fold_right].
  rewrite Z.add_0_r, <- !Z.add_assoc. repeat (apply (f_equal2 Z.add); [do 2 f_equal; lia | ]). do 2 f_equal; lia. }
assert (COUNT : forall v, L_bits_count v = SUM (BITS v 0 64)).
{ intros v. unfold L_bits_count.
  rewrite (OCT v 0%Z 0%nat eq_refl), (OCT v 8%Z 8%nat eq_refl), (OCT v 16%Z 16%nat eq_refl), (OCT v 24%Z 24%nat eq_refl),
          (OCT v 32%Z 32%nat eq_refl), (OCT v 40%Z 40%nat eq_refl), (OCT v 48%Z 48%nat eq_refl), (OCT v 56%Z 56%nat eq_refl).
  assert (ALL : BITS v 0 64 = BITS v 0 8 ++ BITS v 8 8 ++ BITS v 16 8 ++ BITS v 24 8 ++ BITS v 32 8 ++ BITS v 40 8 ++ BITS v 48 8 ++ BITS v 56 8) by reflexivity.
  rewrite ALL, !SUMAPP. ring. }
replace (L_bits_count X) with (SUM l) by (symmetry; exact (COUNT X)).
rewrite E4, S0, ?U32. first [reflexivity | apply Z.mod_small; lia | symmetry; apply Z.mod_small; lia].
