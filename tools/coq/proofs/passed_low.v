(* A loop of the search from the lowest bit: the w lowest bits of v are clear, and v moves down by w. *)
assert (DOWN : forall x v d w, (0 < w <= 32)%Z -> (0 <= x < 2 ^ 64)%Z -> P_bits_passed_low x v d -> Z.land v (2 ^ w - 1) = 0%Z ->
          P_bits_passed_low x (lsr v w) (d + w)).
{ unfold P_bits_passed_low, P_bits_is_set. intros x v d w Hw Hx H E.
  repeat match goal with V : _ /\ _ |- _ => destruct V end. rewrite ?LSR in * by lia.
  match goal with V : Z.shiftr x d = v |- _ => rename V into EV end.
  match goal with V : ~ v = 0%Z |- _ => rename V into N end.
  assert (RV : (0 <= v < 2 ^ 64)%Z).
  { rewrite <- EV, Z.shiftr_div_pow2 by lia. assert (0 < 2 ^ d)%Z by (apply Z.pow_pos_nonneg; lia). split.
    - apply Z.div_pos; lia.
    - apply Z.div_lt_upper_bound; [lia | ]. nia. }
  destruct (ANY v (2 ^ 64 - 1)%Z ltac:(lia)) as [j [J0 [J1 J2]]].
  { change (2 ^ 64 - 1)%Z with (Z.ones 64). rewrite Z.land_ones by lia. rewrite Z.mod_small by lia. exact N. }
  clear J2. assert (CLR : forall i, (0 <= i < w)%Z -> Z.testbit v i = false).
  { intros i Hi. apply (NONE v _ i E). rewrite LOWEST by lia. apply Z.ltb_lt. lia. }
  assert (JW : (w <= j)%Z).
  { destruct (Z.lt_ge_cases j w) as [L | L]; [exfalso | exact L]. rewrite CLR in J1 by lia. discriminate. }
  assert (JX : (j + d < 64)%Z).
  { destruct (Z.lt_ge_cases (j + d) 64) as [L | L]; [exact L | exfalso]. rewrite <- EV, Z.shiftr_spec in J1 by lia.
    rewrite <- (Z.mod_small x (2 ^ 64)) in J1 by lia. rewrite Z.mod_pow2_bits_high in J1 by lia. discriminate. }
  assert (EW : Z.shiftr x (d + w) = Z.shiftr v w) by (rewrite <- Z.shiftr_shiftr, EV by lia; reflexivity).
  assert (NZ : Z.shiftr v w <> 0%Z).
  { intro Z0. assert (B := f_equal (fun t => Z.testbit t (j - w)) Z0). cbv beta in B.
    rewrite Z.bits_0, Z.shiftr_spec in B by lia. replace (j - w + w)%Z with j in B by lia. rewrite J1 in B. discriminate. }
  assert (CL : forall i, (0 <= i < d + w)%Z -> ~ ~ land x (lsl 1 i) = 0%Z).
  { intros i Hi. destruct (Z.lt_ge_cases i d) as [L | L].
    - match goal with V : forall i0, _ |- _ => apply V; lia end.
    - apply CLEAR; [lia | ]. replace i with (i - d + d)%Z by lia. rewrite <- Z.shiftr_spec, EV by lia. apply CLR. lia. }
  repeat split; try lia; try exact NZ; try exact EW; intros; apply CL; lia. }
assert (BIT0 : forall v, ~ bit_test v 0%Z -> Z.land v (2 ^ 1 - 1) = 0%Z).
{ intros v T. rewrite BT in T by lia. apply Z.bits_inj'. intros n Hn. rewrite Z.land_spec, Z.bits_0, LOWEST by lia.
  destruct (Z.eq_dec n 0) as [-> | N]; [destruct (Z.testbit v 0); [exfalso; apply T; reflexivity | reflexivity] | ].
  destruct (Z.ltb_spec n 1); try lia; apply Bool.andb_false_r. }
intros. repeat match goal with v := _ |- _ => subst v end. unfold is_uint32, is_uint64 in *. rewrite ?LAND in *.
lazymatch goal with
| |- P_bits_passed_low ?x (lsr ?v ?w) ?e =>
  match goal with H : P_bits_passed_low x v ?d |- _ =>
    assert (D : (0 <= d <= 63)%Z) by (unfold P_bits_passed_low in H; lia);
    replace e with (d + w)%Z by (rewrite ?U32, ?Z.mod_small by lia; lia); apply DOWN; [lia | lia | exact H | ] end;
  first [ assumption | rewrite Z.land_comm; assumption | apply BIT0; assumption ]
| |- P_bits_passed_low ?x _ _ =>
  unfold P_bits_passed_low; rewrite LSR, Z.shiftr_0_r by lia; repeat split; lia
end.
