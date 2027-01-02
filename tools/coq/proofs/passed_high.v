(* A loop of the search from the highest bit: the w highest bits of v are clear, and v moves up by w. *)
assert (TOP : forall x d k, (0 <= d)%Z -> (0 <= k < 64)%Z -> Z.testbit ((x * 2 ^ d) mod 2 ^ 64) k = Z.testbit x (k - d)).
{ intros x d k Hd Hk. rewrite Z.mod_pow2_bits_low by lia. rewrite Z.mul_pow2_bits by exact Hd. reflexivity. }
assert (UP : forall x v d w, (0 < w <= 32)%Z -> P_bits_passed_high x v d -> Z.land v ((2 ^ w - 1) * 2 ^ (64 - w)) = 0%Z ->
          P_bits_passed_high x (to_uint64 (lsl v w)) (d + w)).
{ unfold P_bits_passed_high, P_bits_is_set. intros x v d w Hw H E.
  repeat match goal with V : _ /\ _ |- _ => destruct V end. rewrite ?U64, ?LSL in * by lia.
  match goal with V : ((x * 2 ^ d) mod 2 ^ 64)%Z = v |- _ => rename V into EV end.
  assert (RV : (0 <= v < 2 ^ 64)%Z) by (rewrite <- EV; apply Z.mod_pos_bound; lia).
  match goal with V : ~ v = 0%Z |- _ => rename V into N end.
  destruct (ANY v (2 ^ 64 - 1)%Z ltac:(lia)) as [j [J0 [J1 J2]]].
  { change (2 ^ 64 - 1)%Z with (Z.ones 64). rewrite Z.land_ones by lia. rewrite Z.mod_small by lia. exact N. }
  rewrite LOWEST in J2 by lia. apply Z.ltb_lt in J2.
  assert (CLR : forall i, (64 - w <= i < 64)%Z -> Z.testbit v i = false).
  { intros i Hi. apply (NONE v _ i E). rewrite HIGHEST by lia. apply Bool.andb_true_iff. split; [apply Z.leb_le | apply Z.ltb_lt]; lia. }
  assert (JW : (j < 64 - w)%Z).
  { destruct (Z.lt_ge_cases j (64 - w)) as [L | L]; [exact L | exfalso]. rewrite CLR in J1 by lia. discriminate. }
  assert (JD : (d <= j)%Z).
  { destruct (Z.lt_ge_cases j d) as [L | L]; [exfalso | exact L]. rewrite <- EV, TOP in J1 by lia. rewrite Z.testbit_neg_r in J1 by lia. discriminate. }
  assert (EW : ((v * 2 ^ w) mod 2 ^ 64 = (x * 2 ^ (d + w)) mod 2 ^ 64)%Z).
  { rewrite <- EV, Zmult_mod_idemp_l. f_equal. rewrite Z.pow_add_r by lia. ring. }
  assert (NZ : ((v * 2 ^ w) mod 2 ^ 64 <> 0)%Z).
  { intro Z0. assert (B := f_equal (fun t => Z.testbit t (j + w)) Z0). cbv beta in B.
    rewrite Z.bits_0, TOP in B by lia. replace (j + w - w)%Z with j in B by lia. rewrite J1 in B. discriminate. }
  assert (CL : forall i, (64 - (d + w) <= i < 64)%Z -> ~ ~ land x (lsl 1 i) = 0%Z).
  { intros i Hi. destruct (Z.lt_ge_cases i (64 - d)) as [L | L].
    - apply CLEAR; [lia | ]. replace i with (i + d - d)%Z by lia. rewrite <- TOP, EV by lia. apply CLR. lia.
    - match goal with V : forall i0, _ |- _ => apply V; lia end. }
  repeat split; try lia; try exact NZ; try (symmetry; exact EW); intros; apply CL; lia. }
assert (BIT63 : forall v, ~ bit_test v 63%Z -> Z.land v ((2 ^ 1 - 1) * 2 ^ (64 - 1)) = 0%Z).
{ intros v T. rewrite BT in T by lia. apply Z.bits_inj'. intros n Hn. rewrite Z.land_spec, Z.bits_0, HIGHEST by lia.
  destruct (Z.eq_dec n 63) as [-> | N]; [destruct (Z.testbit v 63); [exfalso; apply T; reflexivity | reflexivity] | ].
  destruct (Z.leb_spec (64 - 1) n), (Z.ltb_spec n 64); try lia; apply Bool.andb_false_r. }
intros. repeat match goal with v := _ |- _ => subst v end. unfold is_uint32, is_uint64 in *. rewrite ?LAND in *.
lazymatch goal with
| |- P_bits_passed_high ?x (to_uint64 (lsl ?v ?w)) ?e =>
  match goal with H : P_bits_passed_high x v ?d |- _ =>
    assert (D : (0 <= d <= 63)%Z) by (unfold P_bits_passed_high in H; lia);
    replace e with (d + w)%Z by (rewrite ?U32, ?Z.mod_small by lia; lia); apply UP; [lia | exact H | ] end;
  first [ assumption | rewrite Z.land_comm; assumption | apply BIT63; assumption ]
| |- P_bits_passed_high ?x _ _ =>
  unfold P_bits_passed_high; rewrite U64, LSL, Z.mul_1_r, Z.mod_small by lia; repeat split; lia
end.
