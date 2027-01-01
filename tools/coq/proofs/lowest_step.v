(* A step of the search from the lowest bit, which halves the width, taken and not. *)
assert (LT : forall x v d w, (0 < w)%Z -> P_bits_low_from x v d (w + w) -> Z.land v (2 ^ w - 1) = 0%Z ->
          P_bits_low_from x (lsr v w) (d + w) w).
{ unfold P_bits_low_from, P_bits_is_set. intros x v d w Hw H E.
  repeat match goal with V : _ /\ _ |- _ => destruct V end.
  assert (M : (0 <= 2 ^ (w + w) - 1)%Z) by (assert (0 < 2 ^ (w + w))%Z by (apply Z.pow_pos_nonneg; lia); lia).
  rewrite ?LAND, ?LSR, ?LSL in * by lia. rewrite ?Z.mul_1_l in *.
  match goal with V : ~ Z.land v ?m = 0%Z |- _ =>
    replace m with (2 ^ (w + w) - 1)%Z in V by lia; destruct (ANY v _ M V) as [k [K0 [K1 K2]]] end.
  rewrite LOWEST in K2 by lia. apply Z.ltb_lt in K2.
  assert (KW : (w <= k)%Z).
  { destruct (Z.lt_ge_cases k w) as [L | L]; [exfalso | exact L].
    rewrite (NONE v _ k E) in K1; [discriminate | ]. rewrite LOWEST by lia. apply Z.ltb_lt. exact L. }
  match goal with V : Z.shiftr x d = v |- _ => rename V into EV end.
  assert (EW : Z.shiftr x (d + w) = Z.shiftr v w) by (rewrite <- Z.shiftr_shiftr, EV by lia; reflexivity).
  assert (NZ : Z.land (Z.shiftr v w) (2 ^ w - 1) <> 0%Z).
  { apply (SOME _ _ (k - w)%Z).
    - rewrite Z.shiftr_spec by lia. replace (k - w + w)%Z with k by lia. exact K1.
    - rewrite LOWEST by lia. apply Z.ltb_lt. lia. }
  assert (CL : forall i, (0 <= i < d + w)%Z -> ~ ~ land x (lsl 1 i) = 0%Z).
  { intros i Hi. destruct (Z.lt_ge_cases i d) as [L | L].
    - match goal with V : forall i0, _ |- _ => apply V; lia end.
    - apply CLEAR; [lia | ]. replace i with (i - d + d)%Z by lia. rewrite <- Z.shiftr_spec, EV by lia.
      apply (NONE v _ _ E). rewrite LOWEST by lia. apply Z.ltb_lt. lia. }
  repeat split; try lia; try (intros; apply CL; lia).
  match goal with |- context [Z.land _ ?m] => replace m with (2 ^ w - 1)%Z by lia end. exact NZ. }
assert (LN : forall x v d w, (0 < w)%Z -> P_bits_low_from x v d (w + w) -> ~ Z.land v (2 ^ w - 1) = 0%Z ->
          P_bits_low_from x v d w).
{ unfold P_bits_low_from, P_bits_is_set. intros x v d w Hw H E.
  repeat match goal with V : _ /\ _ |- _ => destruct V end. repeat split; try assumption; try lia.
  rewrite LAND, LSL, Z.mul_1_l by lia. match goal with |- context [Z.land _ ?m] => replace m with (2 ^ w - 1)%Z by lia end. exact E. }
assert (L0 : forall x, x <> 0%Z -> is_uint64 x -> P_bits_low_from x x 0 64).
{ unfold P_bits_low_from, P_bits_is_set, is_uint64. intros x Hx Hu. repeat split; try lia.
  - rewrite LSR by lia. apply Z.shiftr_0_r.
  - rewrite LAND, LSL by lia. match goal with |- context [Z.land _ ?m] => replace m with (Z.ones 64) by reflexivity end.
    rewrite Z.land_ones, Z.mod_small by lia. exact Hx. }
