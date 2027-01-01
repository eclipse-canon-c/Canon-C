(* The goal: the last step, of two bits, of which the higher is clear. *)
intros. repeat match goal with v := _ |- _ => subst v end. unfold is_uint32 in *.
lazymatch goal with
| H : P_bits_high_from ?x ?v ?d 2%Z |- P_bits_is_set ?x _ =>
  assert (T : Z.testbit v 63 = false) by
    (match goal with
     | T : ~ bit_test v 63%Z |- _ => rewrite BT in T by lia; destruct (Z.testbit v 63); [exfalso; apply T; reflexivity | reflexivity]
     | T : land v ?m = 0%Z |- _ => rewrite LAND in T; exact (NONE v m 63%Z T eq_refl)
     | T : land ?m v = 0%Z |- _ => rewrite LAND, Z.land_comm in T; exact (NONE v m 63%Z T eq_refl) end);
  unfold P_bits_high_from in H; repeat match goal with V : _ /\ _ |- _ => destruct V end;
  rewrite ?U64, ?LSR, ?LSL in * by lia;
  match goal with V : ((x * 2 ^ d) mod 2 ^ 64)%Z = v |- _ => rename V into EV end;
  assert (RV : (0 <= v < 2 ^ 64)%Z) by (rewrite <- EV; apply Z.mod_pos_bound; lia);
  match goal with V : ~ Z.shiftr v ?s = 0%Z |- _ => replace s with 62%Z in V by reflexivity; rename V into N end;
  assert (B : Z.testbit v 62 = true) by
    (destruct (Z.testbit v 62) eqn:B2; [reflexivity | exfalso; apply N; apply Z.bits_inj'; intros n Hn;
      rewrite Z.shiftr_spec, Z.bits_0 by lia; destruct (Z.eq_dec n 0) as [Z0 | Z0]; [subst n; exact B2 | ];
      destruct (Z.eq_dec n 1) as [Z1 | Z1]; [subst n; exact T | apply HI; lia ]]);
  unfold P_bits_is_set; rewrite ?U32, ?Z.mod_small by lia; apply SET; [lia | ];
  rewrite <- EV, TOP in B by lia; match goal with |- Z.testbit x ?k = true => replace k with (62 - d)%Z by lia end; exact B
end.
