(* The goal: the last step, of two bits, of which the lower is clear. *)
intros. repeat match goal with v := _ |- _ => subst v end. unfold is_uint32 in *.
lazymatch goal with
| H : P_bits_low_from ?x ?v ?d 2%Z |- P_bits_is_set ?x _ =>
  assert (T : Z.testbit v 0 = false) by
    (match goal with
     | T : ~ bit_test v 0%Z |- _ => rewrite BT in T by lia; destruct (Z.testbit v 0); [exfalso; apply T; reflexivity | reflexivity]
     | T : land v ?m = 0%Z |- _ => rewrite LAND in T; exact (NONE v m 0%Z T eq_refl)
     | T : land ?m v = 0%Z |- _ => rewrite LAND, Z.land_comm in T; exact (NONE v m 0%Z T eq_refl) end);
  unfold P_bits_low_from in H; repeat match goal with V : _ /\ _ |- _ => destruct V end;
  rewrite ?LAND, ?LSR, ?LSL in * by lia;
  match goal with V : Z.shiftr x d = v |- _ => rename V into EV end;
  match goal with V : ~ Z.land v ?m = 0%Z |- _ =>
    replace m with 3%Z in V by reflexivity; destruct (ANY v 3%Z ltac:(lia) V) as [k [K0 [K1 K2]]] end;
  assert (K : k = 1%Z) by
    (destruct (Z.lt_ge_cases k 2) as [L | L];
     [ destruct (Z.eq_dec k 0) as [Z0 | Z0]; [subst k; congruence | lia]
     | exfalso; change 3%Z with (2 ^ 2 - 1)%Z in K2; rewrite (LOWEST 2%Z k) in K2 by lia; apply Z.ltb_lt in K2; lia ]);
  subst k; unfold P_bits_is_set; rewrite ?U32, ?Z.mod_small by lia; apply SET; [lia | ];
  rewrite <- EV in K1; rewrite Z.shiftr_spec in K1 by lia;
  match goal with |- Z.testbit x ?k = true => replace k with (1 + d)%Z by lia end; exact K1
end.
