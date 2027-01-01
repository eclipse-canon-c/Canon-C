(* A step of the search from the highest bit, which halves the width, taken and not. *)
assert (TOP : forall x d k, (0 <= d)%Z -> (0 <= k < 64)%Z -> Z.testbit ((x * 2 ^ d) mod 2 ^ 64) k = Z.testbit x (k - d)).
{ intros x d k Hd Hk. rewrite Z.mod_pow2_bits_low by lia. rewrite Z.mul_pow2_bits by exact Hd. reflexivity. }
assert (HT : forall x v d w, (0 < w <= 32)%Z -> P_bits_high_from x v d (w + w) -> Z.land v ((2 ^ w - 1) * 2 ^ (64 - w)) = 0%Z ->
          P_bits_high_from x (to_uint64 (lsl v w)) (d + w) w).
{ unfold P_bits_high_from, P_bits_is_set. intros x v d w Hw H E.
  repeat match goal with V : _ /\ _ |- _ => destruct V end. rewrite ?U64, ?LSR, ?LSL in * by lia.
  match goal with V : ((x * 2 ^ d) mod 2 ^ 64)%Z = v |- _ => rename V into EV end.
  assert (RV : (0 <= v < 2 ^ 64)%Z) by (rewrite <- EV; apply Z.mod_pos_bound; lia).
  match goal with V : ~ Z.shiftr v ?s = 0%Z |- _ => rename V into N; replace s with (64 - (w + w))%Z in N by lia end.
  destruct (ANY (Z.shiftr v (64 - (w + w))) (2 ^ 64 - 1)%Z ltac:(lia)) as [k [K0 [K1 K2]]].
  { change (2 ^ 64 - 1)%Z with (Z.ones 64). rewrite Z.land_ones by lia. rewrite Z.mod_small; [exact N | ]. rewrite Z.shiftr_div_pow2 by lia. split.
    - apply Z.div_pos; [lia | apply Z.pow_pos_nonneg; lia].
    - apply Z.div_lt_upper_bound; [apply Z.pow_pos_nonneg; lia | ].
      assert (1 <= 2 ^ (64 - (w + w)))%Z by (apply Z.lt_pred_le; apply Z.pow_pos_nonneg; lia). nia. }
  clear K2. rewrite Z.shiftr_spec in K1 by lia. set (j := (k + (64 - (w + w)))%Z) in *.
  assert (J64 : (j < 64)%Z) by (destruct (Z.lt_ge_cases j 64) as [L | L]; [exact L | rewrite HI in K1 by assumption; discriminate]).
  assert (UP : forall i, (64 - w <= i < 64)%Z -> Z.testbit v i = false).
  { intros i Hi. apply (NONE v _ i E). rewrite HIGHEST by lia. apply Bool.andb_true_iff. split; [apply Z.leb_le | apply Z.ltb_lt]; lia. }
  assert (JW : (j < 64 - w)%Z).
  { destruct (Z.lt_ge_cases j (64 - w)) as [L | L]; [exact L | exfalso]. rewrite UP in K1 by lia. discriminate. }
  assert (EW : ((v * 2 ^ w) mod 2 ^ 64 = (x * 2 ^ (d + w)) mod 2 ^ 64)%Z).
  { rewrite <- EV, Zmult_mod_idemp_l. f_equal. rewrite Z.pow_add_r by lia. ring. }
  assert (NZ : Z.shiftr ((v * 2 ^ w) mod 2 ^ 64) (64 - w) <> 0%Z).
  { intro Z0. assert (B := f_equal (fun t => Z.testbit t (j + w - (64 - w))) Z0). cbv beta in B.
    rewrite Z.shiftr_spec, Z.bits_0 in B by lia. replace (j + w - (64 - w) + (64 - w))%Z with (j + w)%Z in B by lia.
    rewrite TOP in B by lia. replace (j + w - w)%Z with j in B by lia. rewrite K1 in B. discriminate. }
  assert (CL : forall i, (64 - (d + w) <= i < 64)%Z -> ~ ~ land x (lsl 1 i) = 0%Z).
  { intros i Hi. destruct (Z.lt_ge_cases i (64 - d)) as [L | L].
    - apply CLEAR; [lia | ]. replace i with (i + d - d)%Z by lia. rewrite <- TOP, EV by lia. apply UP. lia.
    - match goal with V : forall i0, _ |- _ => apply V; lia end. }
  repeat split; try lia; try (intros; apply CL; lia).
  match goal with |- context [Z.shiftr _ ?s] => replace s with (64 - w)%Z by lia end. exact NZ. }
assert (HN : forall x v d w, (0 < w <= 32)%Z -> P_bits_high_from x v d (w + w) -> ~ Z.land v ((2 ^ w - 1) * 2 ^ (64 - w)) = 0%Z ->
          P_bits_high_from x v d w).
{ unfold P_bits_high_from. intros x v d w Hw H E.
  repeat match goal with V : _ /\ _ |- _ => destruct V end. repeat split; try assumption; try lia.
  assert (M : (0 <= (2 ^ w - 1) * 2 ^ (64 - w))%Z).
  { apply Z.mul_nonneg_nonneg; [assert (0 < 2 ^ w)%Z by (apply Z.pow_pos_nonneg; lia); lia | apply Z.pow_nonneg; lia]. }
  destruct (ANY v _ M E) as [k [K0 [K1 K2]]]. rewrite HIGHEST in K2 by lia. apply Bool.andb_true_iff in K2.
  destruct K2 as [K2 K3]. apply Z.leb_le in K2. apply Z.ltb_lt in K3. rewrite LSR by lia.
  match goal with |- context [Z.shiftr _ ?s] => replace s with (64 - w)%Z by lia end. intro Z0.
  assert (B := f_equal (fun t => Z.testbit t (k - (64 - w))) Z0). cbv beta in B.
  rewrite Z.shiftr_spec, Z.bits_0 in B by lia. replace (k - (64 - w) + (64 - w))%Z with k in B by lia. rewrite K1 in B. discriminate. }
assert (H0 : forall x, x <> 0%Z -> is_uint64 x -> P_bits_high_from x x 0 64).
{ unfold P_bits_high_from, is_uint64. intros x Hx Hu. repeat split; try lia.
  - rewrite U64, LSL by lia. rewrite Z.mul_1_r. apply Z.mod_small. lia.
  - rewrite LSR by lia. rewrite Z.shiftr_0_r. exact Hx. }
